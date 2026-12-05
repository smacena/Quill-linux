// Macros: gravar, tocar, salvar com nome e atalho (no formato <Macros> do shortcuts.xml do Notepad++).
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include "Paths.h"
#include "MainWindow.h"
#include "Translations.h"
#include "ScintillaEditBase.h"

#include <QComboBox>
#include <QLineEdit>
#include <QStatusBar>
#include <QFileInfo>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QFormLayout>
#include <QInputDialog>
#include <QKeySequenceEdit>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QDialogButtonBox>
#include <QRadioButton>
#include <QVBoxLayout>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>

#include "Scintilla.h"

namespace {

QString macroFile() { return quillConfigDir() + QStringLiteral("/macros.xml"); }

// Mensagens em que o lParam é um texto: o macro guarda uma cópia.
bool takesText(unsigned int m) {
    switch (m) {
        case SCI_REPLACESEL: case SCI_SEARCHNEXT: case SCI_SEARCHPREV: case SCI_REPLACETARGET: case SCI_REPLACETARGETRE:
        case SCI_ADDTEXT: case SCI_APPENDTEXT: case SCI_INSERTTEXT: case SCI_SETTEXT:
            return true;
        default:
            return false;
    }
}

// Pode ser repetida ao tocar? (as que usam ponteiros sem texto guardado, não)
bool replayable(const MacroAction& a) {
    if (a.type == 1) return true;
    switch (a.message) {
        case SCI_GETTEXT: case SCI_GETSELTEXT: case SCI_STARTRECORD: case SCI_STOPRECORD: return false;
        default: return !takesText(a.message);
    }
}

}  // namespace

// Chamado pelo sinal macroRecord do editor.
void MainWindow::recordMacroStep(unsigned int message, uintptr_t wParam, intptr_t lParam) {
    if (!recording_) return;
    MacroAction a{0, message, wParam, lParam, {}};
    if (takesText(message) && lParam != 0) {
        const char* text = reinterpret_cast<const char*>(lParam);
        a.type = 1;
        if (message == SCI_ADDTEXT || message == SCI_APPENDTEXT) a.text.assign(text, wParam);  // o wParam é o tamanho
        else a.text = text;
        if (message == SCI_ADDTEXT || message == SCI_APPENDTEXT) a.wParam = a.text.size();
        a.lParam = 0;
    }
    macro_.push_back(std::move(a));
}

void MainWindow::startRecording() {
    ScintillaEditBase* e = currentEditor();
    if (!e) return;
    macro_.clear();
    recording_ = true;
    e->send(SCI_STARTRECORD, 0, 0);
    statusBar()->showMessage(tr("Recording macro..."), 2000);
}

void MainWindow::stopRecording() {
    for (int pass = 0; pass < 2; ++pass) {
        QTabWidget* tabs = pass == 0 ? tabs_ : subTabs_;
        for (int i = 0; tabs && i < tabs->count(); ++i) {
            if (auto* e = qobject_cast<ScintillaEditBase*>(tabs->widget(i))) e->send(SCI_STOPRECORD, 0, 0);
        }
    }
    recording_ = false;
    savedMacro_ = macro_;
}

// Toca as ações no editor atual. times <= 0: até o fim do arquivo (para se o cursor deixar de andar).
bool MainWindow::playMacro(const std::vector<MacroAction>& actions, int times) {
    ScintillaEditBase* e = currentEditor();
    if (!e || actions.empty()) return false;
    const bool untilEnd = times <= 0;
    for (int round = 0; untilEnd ? round < 1000000 : round < times; ++round) {
        const intptr_t before = e->send(SCI_GETCURRENTPOS, 0, 0);
        e->send(SCI_BEGINUNDOACTION, 0, 0);
        for (const MacroAction& a : actions) {
            if (!replayable(a)) continue;
            e->send(a.message, a.wParam, a.type == 1 ? reinterpret_cast<intptr_t>(a.text.c_str()) : a.lParam);
        }
        e->send(SCI_ENDUNDOACTION, 0, 0);
        if (untilEnd) {
            const intptr_t after = e->send(SCI_GETCURRENTPOS, 0, 0);
            if (after == before || after >= e->send(SCI_GETLENGTH, 0, 0)) break;
        }
    }
    return true;
}

bool MainWindow::saveRecordedMacro(const QString& name, const QKeySequence& key) {
    if (savedMacro_.empty() || name.trimmed().isEmpty()) return false;
    for (Macro& m : macros_) {
        if (m.name == name) {  // mesmo nome: substitui
            m.actions = savedMacro_;
            m.key = key;
            saveMacros();
            rebuildMacroMenu();
            return true;
        }
    }
    macros_.push_back({name.trimmed(), savedMacro_, key});
    saveMacros();
    rebuildMacroMenu();
    return true;
}

bool MainWindow::runMacroNamed(const QString& name, int times) {
    for (const Macro& m : macros_) if (m.name == name) return playMacro(m.actions, times);
    return false;
}

QStringList MainWindow::macroNames() const {
    QStringList names;
    for (const Macro& m : macros_) names << m.name;
    return names;
}

void MainWindow::writeMacrosXml(QXmlStreamWriter& xml) const {
    xml.writeStartElement(QStringLiteral("Macros"));
    for (const Macro& m : macros_) {
        xml.writeStartElement(QStringLiteral("Macro"));
        xml.writeAttribute(QStringLiteral("name"), m.name);
        const QKeyCombination combo = m.key.isEmpty() ? QKeyCombination() : m.key[0];
        xml.writeAttribute(QStringLiteral("Ctrl"), combo.keyboardModifiers().testFlag(Qt::ControlModifier) ? "yes" : "no");
        xml.writeAttribute(QStringLiteral("Alt"), combo.keyboardModifiers().testFlag(Qt::AltModifier) ? "yes" : "no");
        xml.writeAttribute(QStringLiteral("Shift"), combo.keyboardModifiers().testFlag(Qt::ShiftModifier) ? "yes" : "no");
        xml.writeAttribute(QStringLiteral("Key"), QString::number(m.key.isEmpty() ? 0 : quillVkFromQt(combo.key())));
        for (const MacroAction& a : m.actions) {
            xml.writeEmptyElement(QStringLiteral("Action"));
            xml.writeAttribute(QStringLiteral("type"), QString::number(a.type));
            xml.writeAttribute(QStringLiteral("message"), QString::number(a.message));
            xml.writeAttribute(QStringLiteral("wParam"), QString::number(static_cast<qlonglong>(a.wParam)));
            xml.writeAttribute(QStringLiteral("lParam"), QString::number(static_cast<qlonglong>(a.lParam)));
            xml.writeAttribute(QStringLiteral("sParam"), QString::fromUtf8(a.text.c_str(), static_cast<int>(a.text.size())));
        }
        xml.writeEndElement();
    }
    xml.writeEndElement();
}

void MainWindow::saveMacros() {
    QDir().mkpath(QFileInfo(macroFile()).absolutePath());
    QFile file(macroFile());
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) return;
    QXmlStreamWriter xml(&file);
    xml.setAutoFormatting(true);
    xml.writeStartDocument();
    xml.writeStartElement(QStringLiteral("NotepadPlus"));
    writeMacrosXml(xml);
    xml.writeEndElement();
    xml.writeEndDocument();
}

void MainWindow::loadMacros(const QString& path) {
    QFile file(path.isEmpty() ? macroFile() : path);
    if (!file.open(QIODevice::ReadOnly)) return;
    QXmlStreamReader xml(&file);
    macros_.clear();
    while (!xml.atEnd()) {
        xml.readNext();
        if (!xml.isStartElement()) continue;
        const QXmlStreamAttributes a = xml.attributes();
        if (xml.name() == QLatin1String("Macro")) {
            Macro m;
            m.name = a.value(QLatin1String("name")).toString();
            const int key = quillQtFromVk(a.value(QLatin1String("Key")).toInt());
            if (key != 0) {
                int mods = 0;
                if (a.value(QLatin1String("Ctrl")) == QLatin1String("yes")) mods |= Qt::CTRL;
                if (a.value(QLatin1String("Alt")) == QLatin1String("yes")) mods |= Qt::ALT;
                if (a.value(QLatin1String("Shift")) == QLatin1String("yes")) mods |= Qt::SHIFT;
                m.key = QKeySequence(mods | key);
            }
            macros_.push_back(m);
        } else if (xml.name() == QLatin1String("Action") && !macros_.empty()) {
            MacroAction act;
            act.type = a.value(QLatin1String("type")).toInt();
            act.message = a.value(QLatin1String("message")).toUInt();
            act.wParam = static_cast<uintptr_t>(a.value(QLatin1String("wParam")).toLongLong());
            act.lParam = static_cast<intptr_t>(a.value(QLatin1String("lParam")).toLongLong());
            act.text = a.value(QLatin1String("sParam")).toString().toUtf8().toStdString();
            macros_.back().actions.push_back(act);
        }
    }
}

// Os itens do menu Macro: os fixos e depois um por macro salvo, com o atalho dele.
void MainWindow::rebuildMacroMenu() {
    if (!macroMenu_) return;
    macroMenu_->clear();
    auto act = [this](const QString& text, auto slot, const QKeySequence& key = QKeySequence()) {
        QAction* a = new QAction(text, macroMenu_);
        a->setShortcut(key);
        QObject::connect(a, &QAction::triggered, macroMenu_, slot);
        macroMenu_->addAction(a);
        return a;
    };
    act(tr("Start Recording"), [this]() { startRecording(); }, QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_R));
    act(tr("Stop Recording"), [this]() { stopRecording(); }, QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_R));
    macroMenu_->actions().last()->setShortcut(QKeySequence());  // o mesmo atalho alterna: fica no primeiro item
    act(tr("Playback"), [this]() { playMacro(savedMacro_, 1); }, QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_P));
    macroMenu_->addSeparator();
    act(tr("Save Currently Recorded Macro..."), [this]() {
        if (savedMacro_.empty()) {
            QMessageBox::information(this, tr("Macro"), tr("Record a macro first."));
            return;
        }
        QDialog dialog(this);
        dialog.setWindowTitle(tr("Save Currently Recorded Macro"));
        QFormLayout* form = new QFormLayout(&dialog);
        QLineEdit* name = new QLineEdit(&dialog);
        QKeySequenceEdit* key = new QKeySequenceEdit(&dialog);
        form->addRow(tr("Name:"), name);
        form->addRow(tr("Shortcut:"), key);
        QDialogButtonBox* box = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
        form->addRow(box);
        connect(box, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
        connect(box, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
        if (dialog.exec() == QDialog::Accepted) saveRecordedMacro(name->text(), key->keySequence());
    });
    act(tr("Run a Macro Multiple Times..."), [this]() {
        QDialog dialog(this);
        dialog.setWindowTitle(tr("Run a Macro Multiple Times"));
        QFormLayout* form = new QFormLayout(&dialog);
        QComboBox* which = new QComboBox(&dialog);
        which->addItem(tr("Current recorded macro"));
        for (const Macro& m : macros_) which->addItem(m.name);
        QSpinBox* times = new QSpinBox(&dialog);
        times->setRange(1, 1000000);
        QRadioButton* many = new QRadioButton(tr("Run"), &dialog);
        QRadioButton* toEnd = new QRadioButton(tr("Run until the end of file"), &dialog);
        many->setChecked(true);
        form->addRow(tr("Macro:"), which);
        form->addRow(many, times);
        form->addRow(toEnd);
        QDialogButtonBox* box = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
        form->addRow(box);
        connect(box, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
        connect(box, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
        if (dialog.exec() != QDialog::Accepted) return;
        const int count = toEnd->isChecked() ? 0 : times->value();
        if (which->currentIndex() == 0) playMacro(savedMacro_, count);
        else runMacroNamed(which->currentText(), count);
    });
    act(tr("Modify Shortcut/Delete Macro..."), [this]() {
        QDialog dialog(this);
        dialog.setWindowTitle(tr("Modify Shortcut/Delete Macro"));
        QVBoxLayout* layout = new QVBoxLayout(&dialog);
        QListWidget* list = new QListWidget(&dialog);
        for (const Macro& m : macros_) list->addItem(m.name + (m.key.isEmpty() ? QString() : "  (" + m.key.toString() + ")"));
        QPushButton* shortcut = new QPushButton(tr("Modify shortcut..."), &dialog);
        QPushButton* remove = new QPushButton(tr("Delete"), &dialog);
        QPushButton* close = new QPushButton(tr("Close"), &dialog);
        layout->addWidget(list);
        layout->addWidget(shortcut);
        layout->addWidget(remove);
        layout->addWidget(close);
        connect(close, &QPushButton::clicked, &dialog, &QDialog::accept);
        connect(remove, &QPushButton::clicked, &dialog, [this, list]() {
            const int row = list->currentRow();
            if (row < 0 || row >= static_cast<int>(macros_.size())) return;
            macros_.erase(macros_.begin() + row);
            delete list->takeItem(row);
            saveMacros();
            rebuildMacroMenu();
        });
        connect(shortcut, &QPushButton::clicked, &dialog, [this, list]() {
            const int row = list->currentRow();
            if (row < 0 || row >= static_cast<int>(macros_.size())) return;
            QDialog ask(this);
            QVBoxLayout* v = new QVBoxLayout(&ask);
            QKeySequenceEdit* edit = new QKeySequenceEdit(macros_[static_cast<size_t>(row)].key, &ask);
            QDialogButtonBox* box = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &ask);
            v->addWidget(edit);
            v->addWidget(box);
            connect(box, &QDialogButtonBox::accepted, &ask, &QDialog::accept);
            connect(box, &QDialogButtonBox::rejected, &ask, &QDialog::reject);
            if (ask.exec() != QDialog::Accepted) return;
            macros_[static_cast<size_t>(row)].key = edit->keySequence();
            saveMacros();
            rebuildMacroMenu();
        });
        dialog.exec();
    });
    if (!macros_.empty()) macroMenu_->addSeparator();
    for (const Macro& m : macros_) {
        const QString name = m.name;
        act(name, [this, name]() { runMacroNamed(name, 1); }, m.key);
    }
    rebindMenuIdms(macroMenu_, "Macro");
}

void MainWindow::createMacroMenu() {
    macroMenu_ = addTopMenu(menuBar(), "&Macro");
    loadMacros();
    rebuildMacroMenu();
}

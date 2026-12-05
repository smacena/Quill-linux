// Menu Executar: diálogo "Executar...", comandos salvos com atalho e variáveis do Notepad++.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include "Paths.h"
#include "MainWindow.h"
#include "ExternalOpen.h"
#include "Translations.h"
#include "ScintillaEditBase.h"
#include "Scintilla.h"

#include <QComboBox>
#include <QDesktopServices>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QKeySequenceEdit>
#include <QLabel>
#include <QCoreApplication>
#include <QLineEdit>
#include <QListWidget>
#include <QMenuBar>
#include <QProcess>
#include <QPushButton>
#include <QSettings>
#include <QStatusBar>
#include <QUrl>
#include <QVBoxLayout>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>

namespace {
QString runFile() { return quillConfigDir() + QStringLiteral("/runcommands.xml"); }
}  // namespace

// Variáveis: $(FULL_CURRENT_PATH) $(CURRENT_DIRECTORY) $(FILE_NAME) $(NAME_PART) $(EXT_PART)
// $(CURRENT_WORD) $(CURRENT_LINE) $(CURRENT_COLUMN) $(NPP_DIRECTORY) $(NPP_FULL_FILE_PATH) $(SYS_TEMP_DIR)
QString MainWindow::expandRunVariables(QString text) const {
    ScintillaEditBase* e = const_cast<MainWindow*>(this)->currentEditor();
    const Document* d = e ? documentFor(e) : nullptr;
    const QString path = d ? QString::fromStdString(d->path) : QString();
    const QFileInfo info(path);
    QString word;
    int line = 0, column = 0;
    if (e) {
        const intptr_t pos = e->send(SCI_GETCURRENTPOS, 0, 0);
        const intptr_t start = e->send(SCI_WORDSTARTPOSITION, pos, 1);
        const intptr_t end = e->send(SCI_WORDENDPOSITION, pos, 1);
        if (e->send(SCI_GETSELECTIONEMPTY, 0, 0) == 0) {
            const intptr_t s = e->send(SCI_GETSELECTIONSTART, 0, 0), t = e->send(SCI_GETSELECTIONEND, 0, 0);
            QByteArray buf(static_cast<int>(t - s) + 1, 0);  // +1: terminador do Scintilla
            Sci_TextRangeFull range{{s, t}, buf.data()};
            e->send(SCI_GETTEXTRANGEFULL, 0, reinterpret_cast<intptr_t>(&range));
            word = QString::fromUtf8(buf.constData());
        } else if (end > start) {
            QByteArray buf(static_cast<int>(end - start) + 1, 0);  // +1: terminador do Scintilla
            Sci_TextRangeFull range{{start, end}, buf.data()};
            e->send(SCI_GETTEXTRANGEFULL, 0, reinterpret_cast<intptr_t>(&range));
            word = QString::fromUtf8(buf.constData());
        }
        line = static_cast<int>(e->send(SCI_LINEFROMPOSITION, pos, 0)) + 1;
        column = static_cast<int>(e->send(SCI_GETCOLUMN, pos, 0)) + 1;
    }
    text.replace("$(FULL_CURRENT_PATH)", path);
    text.replace("$(CURRENT_DIRECTORY)", info.absolutePath());
    text.replace("$(FILE_NAME)", info.fileName());
    text.replace("$(NAME_PART)", info.completeBaseName());
    text.replace("$(EXT_PART)", info.suffix().isEmpty() ? QString() : "." + info.suffix());
    text.replace("$(CURRENT_WORD)", word);
    text.replace("$(CURRENT_LINE)", QString::number(line));
    text.replace("$(CURRENT_COLUMN)", QString::number(column));
    text.replace("$(NPP_DIRECTORY)", QCoreApplication::applicationDirPath());
    text.replace("$(NPP_FULL_FILE_PATH)", QCoreApplication::applicationFilePath());
    text.replace("$(SYS_TEMP_DIR)", QDir::tempPath());
    return text;
}

// Endereços e arquivos abrem pelo sistema; o resto roda no shell, na pasta do arquivo atual.
bool MainWindow::runCommandText(const QString& raw) {
    QString cmd = expandRunVariables(raw).trimmed();
    if (cmd.isEmpty()) return false;
    if (cmd.startsWith("http://") || cmd.startsWith("https://") || cmd.startsWith("file://")) return External::openUrl(QUrl::fromUserInput(cmd));
    ScintillaEditBase* e = currentEditor();
    const Document* d = e ? documentFor(e) : nullptr;
    QString dir = d && !d->path.empty() ? QFileInfo(QString::fromStdString(d->path)).absolutePath() : QDir::homePath();
    // Um arquivo existente abre no programa padrão (como o ShellExecute).
    if (QFileInfo::exists(cmd) && QFileInfo(cmd).isFile() && !QFileInfo(cmd).isExecutable()) return External::openUrl(QUrl::fromLocalFile(cmd));
    return QProcess::startDetached("/bin/sh", {"-c", cmd}, dir);
}

void MainWindow::writeRunCommandsXml(QXmlStreamWriter& xml) const {
    xml.writeStartElement("UserDefinedCommands");
    for (const RunCommand& c : runCommands_) {
        xml.writeStartElement("Command");
        xml.writeAttribute("name", c.name);
        const QKeyCombination combo = c.key.isEmpty() ? QKeyCombination() : c.key[0];
        xml.writeAttribute("Ctrl", combo.keyboardModifiers().testFlag(Qt::ControlModifier) ? "yes" : "no");
        xml.writeAttribute("Alt", combo.keyboardModifiers().testFlag(Qt::AltModifier) ? "yes" : "no");
        xml.writeAttribute("Shift", combo.keyboardModifiers().testFlag(Qt::ShiftModifier) ? "yes" : "no");
        xml.writeAttribute("Key", QString::number(c.key.isEmpty() ? 0 : quillVkFromQt(combo.key())));
        xml.writeCharacters(c.command);
        xml.writeEndElement();
    }
    xml.writeEndElement();
}

void MainWindow::saveRunCommands() {
    QDir().mkpath(QFileInfo(runFile()).absolutePath());
    QFile file(runFile());
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) return;
    QXmlStreamWriter xml(&file);
    xml.setAutoFormatting(true);
    xml.writeStartDocument();
    xml.writeStartElement("NotepadPlus");
    writeRunCommandsXml(xml);
    xml.writeEndElement();
    xml.writeEndDocument();
}

void MainWindow::loadRunCommands(const QString& path) {
    runCommands_.clear();
    QFile file(path.isEmpty() ? runFile() : path);
    if (file.open(QIODevice::ReadOnly)) {
        QXmlStreamReader xml(&file);
        while (!xml.atEnd()) {
            xml.readNext();
            if (xml.isStartElement() && xml.name() == QLatin1String("Command")) {
                RunCommand c;
                const auto a = xml.attributes();
                c.name = a.value("name").toString();
                const int key = quillQtFromVk(a.value("Key").toInt());
                if (key != 0) {
                    int mods = 0;
                    if (a.value("Ctrl") == QLatin1String("yes")) mods |= Qt::CTRL;
                    if (a.value("Alt") == QLatin1String("yes")) mods |= Qt::ALT;
                    if (a.value("Shift") == QLatin1String("yes")) mods |= Qt::SHIFT;
                    c.key = QKeySequence(mods | key);
                }
                c.command = xml.readElementText();
                runCommands_.push_back(c);
            }
        }
        return;
    }
    // Primeira vez: os comandos que o Notepad++ traz de fábrica.
    runCommands_ = {
        {QStringLiteral("Get PHP help"), QStringLiteral("https://www.php.net/$(CURRENT_WORD)"), QKeySequence(Qt::Key_F1 | Qt::ALT)},
        {QStringLiteral("Wikipedia Search"), QStringLiteral("https://en.wikipedia.org/wiki/Special:Search?search=$(CURRENT_WORD)"), QKeySequence(Qt::Key_F1 | Qt::CTRL | Qt::ALT | Qt::SHIFT)},
        {QStringLiteral("Open in Default Viewer"), QStringLiteral("$(FULL_CURRENT_PATH)"), QKeySequence()},
        {QStringLiteral("Launch in Firefox"), QStringLiteral("firefox \"$(FULL_CURRENT_PATH)\""), QKeySequence(Qt::Key_F6 | Qt::CTRL | Qt::ALT | Qt::SHIFT)},
        {QStringLiteral("Launch in Chrome"), QStringLiteral("google-chrome \"$(FULL_CURRENT_PATH)\""), QKeySequence(Qt::Key_F7 | Qt::CTRL | Qt::ALT | Qt::SHIFT)},
    };
}

void MainWindow::rebuildRunMenu() {
    if (!runMenu_) return;
    runMenu_->clear();
    QAction* run = runMenu_->addAction(tr("Run..."));
    run->setShortcut(QKeySequence(Qt::Key_F5));
    connect(run, &QAction::triggered, this, [this]() { showRunDialog(); });
    QAction* validate = runMenu_->addAction(tr("Validate shortcuts.xml"));
    connect(validate, &QAction::triggered, this, [this]() { triggerAction(tr("Validate shortcuts.xml...")); });
    runMenu_->addSeparator();
    for (const RunCommand& c : runCommands_) {
        QAction* a = runMenu_->addAction(c.name);
        a->setShortcut(c.key);
        const QString command = c.command;
        connect(a, &QAction::triggered, this, [this, command]() { runCommandText(command); });
    }
    if (!runCommands_.empty()) runMenu_->addSeparator();
    QAction* edit = runMenu_->addAction(tr("Modify Shortcut/Delete Command..."));
    connect(edit, &QAction::triggered, this, [this]() { showRunCommandsEditor(); });
    rebindMenuIdms(runMenu_, "Run");
}

void MainWindow::showRunDialog() {
    QDialog dialog(this);
    dialog.setWindowTitle(tr("Run"));
    QVBoxLayout* layout = new QVBoxLayout(&dialog);
    layout->addWidget(new QLabel(tr("The Program to Run:"), &dialog));
    QComboBox* combo = new QComboBox(&dialog);
    combo->setEditable(true);
    combo->setMinimumWidth(480);
    QSettings settings("Quill", "Quill");
    combo->addItems(settings.value("runHistory").toStringList());
    combo->setCurrentText(QString());
    QPushButton* browse = new QPushButton(tr("..."), &dialog);
    QHBoxLayout* row = new QHBoxLayout;
    row->addWidget(combo, 1);
    row->addWidget(browse);
    layout->addLayout(row);
    QLabel* help = new QLabel(tr("Variables: $(FULL_CURRENT_PATH) $(CURRENT_DIRECTORY) $(FILE_NAME) $(NAME_PART) $(EXT_PART) $(CURRENT_WORD) $(CURRENT_LINE) $(CURRENT_COLUMN) $(NPP_DIRECTORY)"), &dialog);
    help->setWordWrap(true);
    layout->addWidget(help);
    QDialogButtonBox* box = new QDialogButtonBox(&dialog);
    QPushButton* runButton = box->addButton(tr("Run"), QDialogButtonBox::AcceptRole);
    QPushButton* saveButton = box->addButton(tr("Save..."), QDialogButtonBox::ActionRole);
    box->addButton(QDialogButtonBox::Cancel);
    layout->addWidget(box);
    connect(box, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    connect(runButton, &QPushButton::clicked, &dialog, [&]() {
        const QString cmd = combo->currentText().trimmed();
        if (cmd.isEmpty()) return;
        QStringList history = settings.value("runHistory").toStringList();
        history.removeAll(cmd);
        history.prepend(cmd);
        while (history.size() > 20) history.removeLast();
        settings.setValue("runHistory", history);
        runCommandText(cmd);
        dialog.accept();
    });
    connect(browse, &QPushButton::clicked, &dialog, [&]() {
        const QString file = External::openFile(&dialog, tr("Run"), QDir::homePath());
        if (!file.isEmpty()) combo->setCurrentText("\"" + file + "\"");
    });
    connect(saveButton, &QPushButton::clicked, &dialog, [&]() {
        const QString cmd = combo->currentText().trimmed();
        if (cmd.isEmpty()) return;
        QDialog ask(&dialog);
        ask.setWindowTitle(tr("Save the command..."));
        QFormLayout* form = new QFormLayout(&ask);
        QLineEdit* name = new QLineEdit(&ask);
        QKeySequenceEdit* key = new QKeySequenceEdit(&ask);
        form->addRow(tr("Name:"), name);
        form->addRow(tr("Shortcut:"), key);
        QDialogButtonBox* b = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &ask);
        form->addRow(b);
        connect(b, &QDialogButtonBox::accepted, &ask, &QDialog::accept);
        connect(b, &QDialogButtonBox::rejected, &ask, &QDialog::reject);
        if (ask.exec() != QDialog::Accepted || name->text().trimmed().isEmpty()) return;
        addRunCommand(name->text().trimmed(), cmd, key->keySequence());
    });
    dialog.exec();
}

void MainWindow::addRunCommand(const QString& name, const QString& command, const QKeySequence& key) {
    for (RunCommand& c : runCommands_) {
        if (c.name == name) {
            c.command = command;
            c.key = key;
            saveRunCommands();
            rebuildRunMenu();
            return;
        }
    }
    runCommands_.push_back({name, command, key});
    saveRunCommands();
    rebuildRunMenu();
}

void MainWindow::showRunCommandsEditor() {
    QDialog dialog(this);
    dialog.setWindowTitle(tr("Modify Shortcut/Delete Command"));
    QVBoxLayout* layout = new QVBoxLayout(&dialog);
    QListWidget* list = new QListWidget(&dialog);
    auto fill = [this, list]() {
        list->clear();
        for (const RunCommand& c : runCommands_) list->addItem(c.name + (c.key.isEmpty() ? QString() : "  (" + c.key.toString() + ")") + "  -  " + c.command);
    };
    fill();
    QPushButton* shortcut = new QPushButton(tr("Modify shortcut..."), &dialog);
    QPushButton* remove = new QPushButton(tr("Delete"), &dialog);
    QPushButton* close = new QPushButton(tr("Close"), &dialog);
    layout->addWidget(list);
    layout->addWidget(shortcut);
    layout->addWidget(remove);
    layout->addWidget(close);
    connect(close, &QPushButton::clicked, &dialog, &QDialog::accept);
    connect(remove, &QPushButton::clicked, &dialog, [this, list, fill]() {
        const int row = list->currentRow();
        if (row < 0 || row >= static_cast<int>(runCommands_.size())) return;
        runCommands_.erase(runCommands_.begin() + row);
        saveRunCommands();
        rebuildRunMenu();
        fill();
    });
    connect(shortcut, &QPushButton::clicked, &dialog, [this, list, fill]() {
        const int row = list->currentRow();
        if (row < 0 || row >= static_cast<int>(runCommands_.size())) return;
        QDialog ask(this);
        QVBoxLayout* v = new QVBoxLayout(&ask);
        QKeySequenceEdit* edit = new QKeySequenceEdit(runCommands_[static_cast<size_t>(row)].key, &ask);
        QDialogButtonBox* b = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &ask);
        v->addWidget(edit);
        v->addWidget(b);
        connect(b, &QDialogButtonBox::accepted, &ask, &QDialog::accept);
        connect(b, &QDialogButtonBox::rejected, &ask, &QDialog::reject);
        if (ask.exec() != QDialog::Accepted) return;
        runCommands_[static_cast<size_t>(row)].key = edit->keySequence();
        saveRunCommands();
        rebuildRunMenu();
        fill();
    });
    dialog.exec();
}

void MainWindow::createRunMenu() {
    runMenu_ = addTopMenu(menuBar(), "&Run");
    loadRunCommands();
    rebuildRunMenu();
}

// Linguagem > Defina sua linguagem: a janela completa de linguagem definida pelo usuário
// (palavras, comentários, operadores, delimitadores, pastas e estilos; importar e exportar o XML do Notepad++).
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include "MainWindow.h"
#include "Udl.h"

#include <QCheckBox>
#include <QColorDialog>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QDir>
#include "ScintillaEditBase.h"
#include <QStatusBar>
#include <QTabWidget>
#include <QVBoxLayout>

namespace {

QString hex(unsigned rgb) { return QStringLiteral("#%1").arg(rgb, 6, 16, QLatin1Char('0')); }

// Botão que mostra e escolhe uma cor.
class ColorButton : public QPushButton {
public:
    explicit ColorButton(unsigned rgb) : rgb_(rgb) {
        setFixedWidth(60);
        paint();
        connect(this, &QPushButton::clicked, this, [this]() {
            const QColor c = QColorDialog::getColor(QColor(hex(rgb_)), this);
            if (!c.isValid()) return;
            rgb_ = (static_cast<unsigned>(c.red()) << 16) | (static_cast<unsigned>(c.green()) << 8) | static_cast<unsigned>(c.blue());
            paint();
        });
    }
    unsigned rgb() const { return rgb_; }
    void setRgb(unsigned v) { rgb_ = v; paint(); }

private:
    void paint() { setStyleSheet(QStringLiteral("background-color: %1").arg(hex(rgb_))); }
    unsigned rgb_;
};

std::string text(const QLineEdit* e) { return e->text().simplified().toUtf8().toStdString(); }

struct Form {
    QLineEdit* ext;
    QCheckBox* ignoreCase;
    QCheckBox* foldComments;
    std::array<QPlainTextEdit*, 8> keywords;
    std::array<QCheckBox*, 8> prefix;
    QLineEdit *lineOpen, *lineClose, *blockOpen, *blockClose, *ops1, *ops2;
    std::array<std::array<QLineEdit*, 3>, 8> delimiters;
    std::array<std::array<QLineEdit*, 3>, 3> folders;  // code1, code2, comment: open, middle, close
    std::array<ColorButton*, Udl::kStyleCount> fg, bg;
    std::array<std::array<QCheckBox*, 3>, Udl::kStyleCount> font;

    void load(const Udl::UserLanguage& l) {
        ext->setText(QString::fromUtf8(l.extensions.c_str()));
        ignoreCase->setChecked(l.ignoreCase);
        foldComments->setChecked(l.foldComments);
        for (size_t i = 0; i < 8; ++i) {
            keywords[i]->setPlainText(QString::fromUtf8(l.keywords[i].c_str()));
            prefix[i]->setChecked(l.prefix[i]);
            delimiters[i][0]->setText(QString::fromUtf8(l.delimiters[i].open.c_str()));
            delimiters[i][1]->setText(QString::fromUtf8(l.delimiters[i].escape.c_str()));
            delimiters[i][2]->setText(QString::fromUtf8(l.delimiters[i].close.c_str()));
        }
        lineOpen->setText(QString::fromUtf8(l.lineComment.c_str()));
        lineClose->setText(QString::fromUtf8(l.lineCommentClose.c_str()));
        blockOpen->setText(QString::fromUtf8(l.blockOpen.c_str()));
        blockClose->setText(QString::fromUtf8(l.blockClose.c_str()));
        ops1->setText(QString::fromUtf8(l.operators1.c_str()));
        ops2->setText(QString::fromUtf8(l.operators2.c_str()));
        const Udl::Folder* fl[3] = {&l.folderCode1, &l.folderCode2, &l.folderComment};
        for (int f = 0; f < 3; ++f) {
            folders[static_cast<size_t>(f)][0]->setText(QString::fromUtf8(fl[f]->open.c_str()));
            folders[static_cast<size_t>(f)][1]->setText(QString::fromUtf8(fl[f]->middle.c_str()));
            folders[static_cast<size_t>(f)][2]->setText(QString::fromUtf8(fl[f]->close.c_str()));
        }
        for (size_t s = 0; s < Udl::kStyleCount; ++s) {
            fg[s]->setRgb(l.styles[s].fg);
            bg[s]->setRgb(l.styles[s].bg);
            for (int b = 0; b < 3; ++b) font[s][static_cast<size_t>(b)]->setChecked((l.styles[s].fontStyle >> b) & 1);
        }
    }

    void store(Udl::UserLanguage& l) const {
        l.extensions = text(ext);
        l.ignoreCase = ignoreCase->isChecked();
        l.foldComments = foldComments->isChecked();
        for (size_t i = 0; i < 8; ++i) {
            l.keywords[i] = keywords[i]->toPlainText().simplified().toUtf8().toStdString();
            l.prefix[i] = prefix[i]->isChecked();
            l.delimiters[i] = {text(delimiters[i][0]), text(delimiters[i][1]), text(delimiters[i][2])};
        }
        l.lineComment = text(lineOpen);
        l.lineCommentClose = text(lineClose);
        l.blockOpen = text(blockOpen);
        l.blockClose = text(blockClose);
        l.operators1 = text(ops1);
        l.operators2 = text(ops2);
        Udl::Folder* fl[3] = {&l.folderCode1, &l.folderCode2, &l.folderComment};
        for (int f = 0; f < 3; ++f) *fl[f] = {text(folders[static_cast<size_t>(f)][0]), text(folders[static_cast<size_t>(f)][1]), text(folders[static_cast<size_t>(f)][2])};
        for (size_t s = 0; s < Udl::kStyleCount; ++s) {
            l.styles[s].fg = fg[s]->rgb();
            l.styles[s].bg = bg[s]->rgb();
            int style = 0;
            for (int b = 0; b < 3; ++b) if (font[s][static_cast<size_t>(b)]->isChecked()) style |= 1 << b;
            l.styles[s].fontStyle = style;
        }
    }
};

}  // namespace

void MainWindow::defineUserLanguage() {
    QDialog dialog(this);
    dialog.setWindowTitle(tr("User Defined Language"));
    dialog.resize(760, 560);
    QVBoxLayout* root = new QVBoxLayout(&dialog);

    // Linha de cima: escolher a linguagem, nova, salvar como, remover, renomear.
    QHBoxLayout* top = new QHBoxLayout;
    QComboBox* pick = new QComboBox(&dialog);
    pick->setMinimumWidth(220);
    QPushButton* create = new QPushButton(tr("Create New..."), &dialog);
    QPushButton* saveAs = new QPushButton(tr("Save As..."), &dialog);
    QPushButton* removeButton = new QPushButton(tr("Remove"), &dialog);
    QPushButton* rename = new QPushButton(tr("Rename"), &dialog);
    top->addWidget(new QLabel(tr("User language:"), &dialog));
    for (QWidget* w : std::initializer_list<QWidget*>{pick, create, saveAs, removeButton, rename}) top->addWidget(w);
    top->addStretch();
    root->addLayout(top);

    QLineEdit* extEdit = new QLineEdit(&dialog);
    Form form{};
    form.ext = extEdit;
    form.ignoreCase = new QCheckBox(tr("Ignore case"), &dialog);
    form.foldComments = new QCheckBox(tr("Allow folding of comments"), &dialog);
    QTabWidget* tabs = new QTabWidget(&dialog);
    tabs->tabBar()->setAccessibleName(tr("User language sections"));
    root->addWidget(tabs, 1);

    // Pasta/Extensão
    QWidget* general = new QWidget;
    QFormLayout* generalLayout = new QFormLayout(general);
    generalLayout->addRow(tr("Ext.:"), extEdit);
    generalLayout->addRow(form.ignoreCase);
    generalLayout->addRow(form.foldComments);
    tabs->addTab(general, tr("Language"));

    // Palavras-chave 1 a 8
    QWidget* kwPage = new QWidget;
    QGridLayout* kwLayout = new QGridLayout(kwPage);
    for (int i = 0; i < 8; ++i) {
        form.keywords[static_cast<size_t>(i)] = new QPlainTextEdit;
        form.keywords[static_cast<size_t>(i)]->setMaximumHeight(60);
        form.prefix[static_cast<size_t>(i)] = new QCheckBox(tr("Prefix mode"));
        kwLayout->addWidget(new QLabel(tr("Keywords %1").arg(i + 1)), i, 0);
        kwLayout->addWidget(form.keywords[static_cast<size_t>(i)], i, 1);
        kwLayout->addWidget(form.prefix[static_cast<size_t>(i)], i, 2);
    }
    tabs->addTab(kwPage, tr("Keyword Lists"));

    // Comentários e operadores
    QWidget* commentPage = new QWidget;
    QFormLayout* commentLayout = new QFormLayout(commentPage);
    form.lineOpen = new QLineEdit;
    form.lineClose = new QLineEdit;
    form.blockOpen = new QLineEdit;
    form.blockClose = new QLineEdit;
    form.ops1 = new QLineEdit;
    form.ops2 = new QLineEdit;
    commentLayout->addRow(tr("Line comment open:"), form.lineOpen);
    commentLayout->addRow(tr("Line comment close (empty: end of line):"), form.lineClose);
    commentLayout->addRow(tr("Block comment open:"), form.blockOpen);
    commentLayout->addRow(tr("Block comment close:"), form.blockClose);
    commentLayout->addRow(tr("Operators 1 (separated by spaces):"), form.ops1);
    commentLayout->addRow(tr("Operators 2 (separated by spaces):"), form.ops2);
    tabs->addTab(commentPage, tr("Comment && Operators"));

    // Delimitadores 1 a 8
    QWidget* delimPage = new QWidget;
    QGridLayout* delimLayout = new QGridLayout(delimPage);
    delimLayout->addWidget(new QLabel(tr("Open")), 0, 1);
    delimLayout->addWidget(new QLabel(tr("Escape")), 0, 2);
    delimLayout->addWidget(new QLabel(tr("Close ((EOL)) = end of line")), 0, 3);
    for (int i = 0; i < 8; ++i) {
        delimLayout->addWidget(new QLabel(tr("Delimiter %1").arg(i + 1)), i + 1, 0);
        for (int k = 0; k < 3; ++k) {
            form.delimiters[static_cast<size_t>(i)][static_cast<size_t>(k)] = new QLineEdit;
            delimLayout->addWidget(form.delimiters[static_cast<size_t>(i)][static_cast<size_t>(k)], i + 1, k + 1);
        }
    }
    tabs->addTab(delimPage, tr("Delimiters"));

    // Pastas
    QWidget* folderPage = new QWidget;
    QGridLayout* folderLayout = new QGridLayout(folderPage);
    const QString folderNames[3] = {tr("Folding in code 1"), tr("Folding in code 2"), tr("Folding in comment")};
    folderLayout->addWidget(new QLabel(tr("Open")), 0, 1);
    folderLayout->addWidget(new QLabel(tr("Middle")), 0, 2);
    folderLayout->addWidget(new QLabel(tr("Close")), 0, 3);
    for (int f = 0; f < 3; ++f) {
        folderLayout->addWidget(new QLabel(folderNames[f]), f + 1, 0);
        for (int k = 0; k < 3; ++k) {
            form.folders[static_cast<size_t>(f)][static_cast<size_t>(k)] = new QLineEdit;
            folderLayout->addWidget(form.folders[static_cast<size_t>(f)][static_cast<size_t>(k)], f + 1, k + 1);
        }
    }
    folderLayout->setRowStretch(4, 1);
    tabs->addTab(folderPage, tr("Folder && Default"));

    // Estilos
    const char* names[Udl::kStyleCount] = {"DEFAULT", "COMMENTS", "LINE COMMENTS", "NUMBERS", "KEYWORDS1", "KEYWORDS2", "KEYWORDS3",
        "KEYWORDS4", "KEYWORDS5", "KEYWORDS6", "KEYWORDS7", "KEYWORDS8", "OPERATORS", "FOLDER IN CODE1", "FOLDER IN CODE2",
        "FOLDER IN COMMENT", "DELIMITERS1", "DELIMITERS2", "DELIMITERS3", "DELIMITERS4", "DELIMITERS5", "DELIMITERS6",
        "DELIMITERS7", "DELIMITERS8"};
    QWidget* stylePage = new QWidget;
    QGridLayout* styleLayout = new QGridLayout(stylePage);
    styleLayout->addWidget(new QLabel(tr("Foreground")), 0, 1);
    styleLayout->addWidget(new QLabel(tr("Background")), 0, 2);
    styleLayout->addWidget(new QLabel(tr("Bold / Italic / Underline")), 0, 3, 1, 3);
    for (size_t s = 0; s < Udl::kStyleCount; ++s) {
        form.fg[s] = new ColorButton(0);
        form.bg[s] = new ColorButton(0xFFFFFF);
        styleLayout->addWidget(new QLabel(QString::fromLatin1(names[s])), static_cast<int>(s) + 1, 0);
        styleLayout->addWidget(form.fg[s], static_cast<int>(s) + 1, 1);
        styleLayout->addWidget(form.bg[s], static_cast<int>(s) + 1, 2);
        for (size_t b = 0; b < 3; ++b) {
            form.font[s][b] = new QCheckBox;
            styleLayout->addWidget(form.font[s][b], static_cast<int>(s) + 1, static_cast<int>(b) + 3);
        }
    }
    QScrollArea* scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setWidget(stylePage);
    tabs->addTab(scroll, tr("Styler"));

    // Botões de baixo
    QDialogButtonBox* buttons = new QDialogButtonBox(&dialog);
    QPushButton* importButton = buttons->addButton(tr("Import..."), QDialogButtonBox::ActionRole);
    QPushButton* exportButton = buttons->addButton(tr("Export..."), QDialogButtonBox::ActionRole);
    buttons->addButton(QDialogButtonBox::Save);
    buttons->addButton(QDialogButtonBox::Close);
    root->addWidget(buttons);

    std::vector<Udl::UserLanguage> languages = Udl::loadAll();
    std::string currentName;
    auto fillCombo = [&](const std::string& select) {
        pick->blockSignals(true);
        pick->clear();
        for (const Udl::UserLanguage& l : languages) pick->addItem(QString::fromUtf8(l.name.c_str()));
        const int at = pick->findText(QString::fromUtf8(select.c_str()));
        pick->setCurrentIndex(at < 0 ? 0 : at);
        pick->blockSignals(false);
    };
    auto showCurrent = [&]() {
        const Udl::UserLanguage* l = Udl::findByName(languages, pick->currentText().toUtf8().toStdString());
        currentName = l ? l->name : std::string();
        Udl::UserLanguage blank;
        form.load(l ? *l : blank);
        const bool has = l != nullptr;
        for (QWidget* w : std::initializer_list<QWidget*>{saveAs, removeButton, rename, exportButton}) w->setEnabled(has);
    };
    auto current = [&]() {
        Udl::UserLanguage l;
        const Udl::UserLanguage* old = Udl::findByName(languages, currentName);
        if (old) l = *old;
        l.name = currentName;
        form.store(l);
        return l;
    };
    auto commit = [&](const Udl::UserLanguage& l) {  // grava e atualiza a lista e o menu
        if (!Udl::save(l)) {
            QMessageBox::warning(&dialog, tr("User Defined Language"), tr("The language could not be saved."));
            return;
        }
        languages = Udl::loadAll();
        userLanguages_ = languages;
        rebuildUserLanguageMenu();
        for (int i = 0; i < tabCount(); ++i) {
            if (ScintillaEditBase* e = editorAt(i)) restyleUserLanguage(e);
        }
    };
    fillCombo(std::string());
    showCurrent();
    connect(pick, &QComboBox::currentIndexChanged, &dialog, [&]() { showCurrent(); });

    connect(create, &QPushButton::clicked, &dialog, [&]() {
        bool ok = false;
        const QString name = QInputDialog::getText(&dialog, tr("Create new language"), tr("Name:"), QLineEdit::Normal, QString(), &ok).trimmed();
        if (!ok || name.isEmpty()) return;
        Udl::UserLanguage l;
        l.name = name.toUtf8().toStdString();
        l.styles[Udl::kComments].fg = l.styles[Udl::kLineComments].fg = 0x008000;
        commit(l);
        fillCombo(l.name);
        showCurrent();
    });
    connect(saveAs, &QPushButton::clicked, &dialog, [&]() {
        bool ok = false;
        const QString name = QInputDialog::getText(&dialog, tr("Save As"), tr("Name:"), QLineEdit::Normal, QString(), &ok).trimmed();
        if (!ok || name.isEmpty()) return;
        Udl::UserLanguage l = current();
        l.name = name.toUtf8().toStdString();
        commit(l);
        fillCombo(l.name);
        showCurrent();
    });
    connect(rename, &QPushButton::clicked, &dialog, [&]() {
        bool ok = false;
        const QString name = QInputDialog::getText(&dialog, tr("Rename"), tr("Name:"), QLineEdit::Normal, QString::fromUtf8(currentName.c_str()), &ok).trimmed();
        if (!ok || name.isEmpty() || name.toUtf8().toStdString() == currentName) return;
        Udl::UserLanguage l = current();
        Udl::remove(currentName);
        l.name = name.toUtf8().toStdString();
        commit(l);
        fillCombo(l.name);
        showCurrent();
    });
    connect(removeButton, &QPushButton::clicked, &dialog, [&]() {
        if (currentName.empty()) return;
        if (QMessageBox::question(&dialog, tr("Remove"), tr("Remove the language %1?").arg(QString::fromUtf8(currentName.c_str()))) != QMessageBox::Yes) return;
        Udl::remove(currentName);
        languages = Udl::loadAll();
        userLanguages_ = languages;
        rebuildUserLanguageMenu();
        fillCombo(std::string());
        showCurrent();
    });
    connect(buttons, &QDialogButtonBox::accepted, &dialog, [&]() {  // Salvar
        if (currentName.empty()) return;
        commit(current());
        statusBar()->showMessage(tr("Language saved: %1").arg(QString::fromUtf8(currentName.c_str())), 5000);
    });
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::accept);
    connect(buttons->button(QDialogButtonBox::Save), &QPushButton::clicked, &dialog, [&]() {
        if (currentName.empty()) return;
        commit(current());
        statusBar()->showMessage(tr("Language saved: %1").arg(QString::fromUtf8(currentName.c_str())), 5000);
    });
    connect(buttons->button(QDialogButtonBox::Close), &QPushButton::clicked, &dialog, &QDialog::accept);
    connect(importButton, &QPushButton::clicked, &dialog, [&]() {
        const QString file = QFileDialog::getOpenFileName(&dialog, tr("Import User Defined Language"), QDir::homePath(), tr("XML (*.xml)"));
        if (file.isEmpty()) return;
        const std::vector<Udl::UserLanguage> imported = Udl::loadFile(file);
        if (imported.empty()) {
            QMessageBox::warning(&dialog, tr("Import"), tr("The file has no user defined language."));
            return;
        }
        for (const Udl::UserLanguage& l : imported) commit(l);
        fillCombo(imported.front().name);
        showCurrent();
        statusBar()->showMessage(tr("Languages imported: %1").arg(imported.size()), 5000);
    });
    connect(exportButton, &QPushButton::clicked, &dialog, [&]() {
        if (currentName.empty()) return;
        const QString file = QFileDialog::getSaveFileName(&dialog, tr("Export User Defined Language"),
                                                          QDir::homePath() + "/" + QString::fromUtf8(currentName.c_str()) + ".xml", tr("XML (*.xml)"));
        if (!file.isEmpty()) Udl::exportTo(current(), file);
    });
    dialog.exec();
}

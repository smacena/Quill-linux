// Comandos do menu Arquivo, Editar e lista de documentos que completam a janela principal.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include <QAction>
#include <QDebug>
#include <QXmlStreamReader>
#include <QClipboard>
#include <QRegularExpression>
#include <QMimeData>
#include <QDesktopServices>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QGuiApplication>
#include <QInputDialog>
#include <QMap>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPrintDialog>
#include <QPrinter>
#include <QStatusBar>
#include <QUrlQuery>
#include <QTabWidget>
#include <QTextDocument>
#include <QUrl>

#include <QButtonGroup>
#include <QCheckBox>
#include <QRegularExpressionValidator>
#include <QDockWidget>
#include <QLabel>
#include <QPushButton>
#include <QRadioButton>
#include <QDateTime>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QListWidget>
#include <QSpinBox>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QInputDialog>
#include <QMenu>
#include "Paths.h"
#include "PluginManager.h"
#include <QTabBar>
#include <cctype>
#include <string>
#include <vector>

#include <QComboBox>
#include <QPlainTextEdit>
#include <QDir>
#include <iterator>
#include <set>
#include <QLineEdit>
#include <QApplication>
#include <QSettings>
#include <QTimer>

namespace {

// Mecanismo de busca na web escolhido nas Preferências: endereço com $(CURRENT_SELECTION).
// IDM_EDIT_SEARCHONINTERNET (NppCommands.cpp): Google é o padrão; "Bing" cai no endereço do DuckDuckGo; o endereço próprio perde os
// espaços e só vale se começar por http:// ou https:// (senão volta ao Google). O texto vai no lugar de $(CURRENT_WORD).
// Parameters.h: enum SearchEngineChoice { se_custom = 0, se_duckDuckGo, se_google, se_bing, se_yahoo, se_stackoverflow }; padrão se_google.
// A chave é searchEngineChoice (numeração do Notepad++); a antiga "searchEngine" guardava a posição na caixa (Google, DuckDuckGo, Bing, Yahoo!, Stack Overflow, Custom).
int searchEngineChoice(const QSettings& settings) {
    if (settings.contains("searchEngineChoice")) return settings.value("searchEngineChoice").toInt();
    static const int fromCombo[6] = {2, 1, 3, 4, 5, 0};
    const int idx = settings.value("searchEngine", 0).toInt();
    return idx >= 0 && idx < 6 ? fromCombo[idx] : 2;
}

QString searchEngineTemplate() {
    QSettings settings("Quill", "Quill");
    switch (searchEngineChoice(settings)) {
        case 1:
        case 3: return QStringLiteral("https://duckduckgo.com/?q=$(CURRENT_WORD)");
        case 4: return QStringLiteral("https://search.yahoo.com/search?q=$(CURRENT_WORD)");
        case 5: return QStringLiteral("https://stackoverflow.com/search?q=$(CURRENT_WORD)");
        case 0: {
            QString custom = settings.value("searchEngineCustom").toString();
            custom.remove(QRegularExpression(QStringLiteral("\\s")));
            if (custom.startsWith(QStringLiteral("http://")) || custom.startsWith(QStringLiteral("https://"))) {
                custom.replace(QStringLiteral("$(CURRENT_SELECTION)"), QStringLiteral("$(CURRENT_WORD)"));
                return custom;
            }
            return QStringLiteral("https://www.google.com/search?q=$(CURRENT_WORD)");
        }
        default: return QStringLiteral("https://www.google.com/search?q=$(CURRENT_WORD)");
    }
}

}  // namespace

#include <QColorDialog>
#include <QSet>
#include "Languages.h"
#include <array>
#include <map>
#include "EditOps.h"
#include "LangKeywords.h"
#include "FileIO.h"
#include "MainWindow.h"
#include "ExternalOpen.h"
#include "WrapTabBar.h"
#include "Translations.h"
#include "Preferences.h"
#include "PluginInterface.h"
#include "ScintillaEditBase.h"

namespace {

std::string pathOf(const Document* d) { return d ? d->path : std::string(); }

}  // namespace

QMenu* MainWindow::findMenu(const QString& title) const {
    for (QAction* a : menuBar()->actions()) {
        if (QString(a->text()).remove('&') == title && a->menu()) return a->menu();
    }
    return nullptr;
}

std::string MainWindow::documentText(ScintillaEditBase* e) const {
    const intptr_t length = e->send(SCI_GETLENGTH, 0, 0);
    std::string text(static_cast<size_t>(length) + 1, '\0');
    e->send(SCI_GETTEXT, static_cast<uintptr_t>(length) + 1, reinterpret_cast<intptr_t>(text.data()));
    text.resize(static_cast<size_t>(length));
    return text;
}

bool MainWindow::writeCopy(ScintillaEditBase* e, const std::string& path) {
    auto it = docs_.find(e);
    if (it == docs_.end()) return false;
    TextFile out = it->second.format;
    out.utf8 = documentText(e);
    out.eol = static_cast<Eol>(0);
    switch (static_cast<int>(e->send(SCI_GETEOLMODE, 0, 0))) {
        case SC_EOL_CRLF: out.eol = Eol::Crlf; break;
        case SC_EOL_CR: out.eol = Eol::Cr; break;
        default: out.eol = Eol::Lf; break;
    }
    std::string error;
    if (!writeTextFile(path, out, error)) {
        QMessageBox::warning(this, tr("Quill"), QString::fromStdString(error));
        return false;
    }
    return true;
}

// Borda afundada em volta do editor (a opção do Notepad++ de borda extra).
bool MainWindow::setEditorBorderEdge(bool on) {
    ScintillaEditBase* e = currentEditor();
    if (!e) return false;
    e->setFrameShape(on ? QFrame::StyledPanel : QFrame::NoFrame);
    return true;
}

// Fonte suavizada nos documentos abertos (SCI_SETFONTQUALITY).
bool MainWindow::setSmoothFont(bool on) {
    smoothFont_ = on;
    for (int i = 0; i < tabs_->count(); ++i) {
        if (ScintillaEditBase* e = editorAt(i)) {
            e->send(SCI_SETFONTQUALITY, on ? SC_EFF_QUALITY_LCD_OPTIMIZED : SC_EFF_QUALITY_DEFAULT, 0);
        }
    }
    return true;
}

bool MainWindow::tabBarIsVertical() const {
    return tabs_->tabPosition() == QTabWidget::West;
}

bool MainWindow::tabBarExpanding() const {
    return tabs_->tabBar()->expanding();
}

// Fixar aba: a aba fixada não fecha com "Fechar todas, exceto fixadas".
void MainWindow::togglePinAt(int index) {
    if (!Prefs::flag("pinButton")) return;  // Preferências: recurso de fixar abas desligado
    ScintillaEditBase* e = editorAt(index);
    if (!e) return;
    if (!pinned_.erase(e)) pinned_.insert(e);
}

void MainWindow::closeAllButPinned() {
    for (int i = tabs_->count() - 1; i >= 0; --i) {
        ScintillaEditBase* e = editorAt(i);
        if (e && pinned_.count(e) == 0) closeTab(i);
    }
    if (tabs_->count() == 0) newDocument();
}

// Menu da aba (botão direito sobre a aba).
// Cola o HTML ou o RTF da área de transferência como texto (o código-fonte do conteúdo).
bool MainWindow::pasteClipboardMarkup(bool html) {
    ScintillaEditBase* e = currentEditor();
    const QMimeData* mime = QGuiApplication::clipboard()->mimeData();
    if (!e || !mime) return false;
    QByteArray bytes;
    if (html) {
        if (!mime->hasHtml()) return false;
        bytes = mime->html().toUtf8();
    } else {
        for (const char* type : {"text/rtf", "application/rtf", "text/richtext"}) {
            if (mime->hasFormat(QString::fromLatin1(type))) {
                bytes = mime->data(QString::fromLatin1(type));
                break;
            }
        }
    }
    if (bytes.isEmpty()) return false;
    e->send(SCI_REPLACESEL, 0, reinterpret_cast<intptr_t>(bytes.constData()));
    return true;
}

// Troca cada caractere selecionado por '*' (quebras de linha ficam). Devolve quantos caracteres foram trocados.
int MainWindow::redactSelection(bool dots) {
    ScintillaEditBase* e = currentEditor();
    if (!e) return 0;
    const intptr_t s = e->send(SCI_GETSELECTIONSTART, 0, 0);
    const intptr_t t = e->send(SCI_GETSELECTIONEND, 0, 0);
    if (t <= s) return 0;
    std::vector<char> buf(static_cast<size_t>(t - s) + 1, '\0');
    e->send(SCI_GETSELTEXT, 0, reinterpret_cast<intptr_t>(buf.data()));
    QString text = QString::fromUtf8(buf.data());
    int count = 0;
    for (QChar& c : text) {
        if (c != QLatin1Char('\n') && c != QLatin1Char('\r')) {
            c = dots ? QChar(0x25CF) : QChar(0x2588);  // █ (com Shift: ●), como o Notepad++
            ++count;
        }
    }
    const QByteArray out = text.toUtf8();
    e->send(SCI_REPLACESEL, 0, reinterpret_cast<intptr_t>(out.constData()));
    return count;
}

int MainWindow::tabColorId(int index) {
    ScintillaEditBase* e = index < 0 ? currentEditor() : editorAt(index);
    const auto it = e ? tabColorIds_.find(e) : tabColorIds_.end();
    return it == tabColorIds_.end() ? -1 : it->second;
}

// Cor do título da aba: 0 amarelo, 1 verde, 2 azul, 3 laranja, 4 rosa. Outro valor tira a cor.
bool MainWindow::setTabColorId(int index, int colorId) {
    ScintillaEditBase* e = index < 0 ? currentEditor() : editorAt(index);
    if (!e) return false;
    const int position = indexOf(e);
    static const QColor colors[5] = {QColor(190, 150, 0), QColor(0, 140, 0), QColor(0, 90, 200), QColor(220, 110, 0),
                                     QColor(210, 50, 140)};
    if (colorId < 0 || colorId > 4) {
        tabColorIds_.erase(e);
        tabs_->tabBar()->setTabTextColor(position, QColor());
    } else {
        tabColorIds_[e] = colorId;
        tabs_->tabBar()->setTabTextColor(position, colors[colorId]);
    }
    return true;
}

bool MainWindow::triggerTabBarContextMenu(int index) {
    if (index < 0 || index >= tabs_->count()) return false;
    activateIndex(index);
    showTabMenu(static_cast<WrapTabBar*>(tabs_->tabBar())->rectOf(index).center());
    return true;
}

void MainWindow::showTabMenu(const QPoint& pos) {
    const int index = static_cast<WrapTabBar*>(tabs_->tabBar())->indexAt(pos);
    if (index < 0) return;
    activateIndex(index);
    QMenu menu(this);
    // Os comandos que já existem nos menus; o nome do item é o do menu.
    auto addCommand = [&](QMenu* into, const QString& text) {
        QAction* a = into->addAction(text);
        connect(a, &QAction::triggered, this, [this, text]() { triggerAction(text); });
    };
    addCommand(&menu, tr("Close"));
    addCommand(&menu, tr("Close All But Current"));
    addCommand(&menu, tr("Close All to the Left"));
    addCommand(&menu, tr("Close All to the Right"));
    addCommand(&menu, tr("Close All Unchanged"));
    addCommand(&menu, tr("Close All But Pinned"));
    menu.addSeparator();
    addCommand(&menu, tr("Save"));
    addCommand(&menu, tr("Save As..."));
    addCommand(&menu, tr("Open Containing Folder"));
    addCommand(&menu, tr("Open in Default Viewer"));
    menu.addSeparator();
    addCommand(&menu, tr("Rename..."));
    addCommand(&menu, tr("Delete (Move to Trash)"));
    addCommand(&menu, tr("Reload from Disk"));
    addCommand(&menu, tr("Print..."));
    menu.addSeparator();
    QAction* readOnly = menu.addAction(tr("Read-Only"));
    connect(readOnly, &QAction::triggered, this, [this]() { triggerAction(tr("Read-Only")); });
    addCommand(&menu, tr("System Read-Only Toggle"));
    menu.addSeparator();
    QMenu* copy = menu.addMenu(tr("Copy to Clipboard"));
    addCommand(copy, tr("Current Full File Path"));
    addCommand(copy, tr("Current Filename"));
    addCommand(copy, tr("Current Dir. Path"));
    menu.addSeparator();
    QMenu* view = menu.addMenu(tr("Move/Clone to Other View"));
    addCommand(view, tr("Move to Other View"));
    addCommand(view, tr("Clone to Other View"));
    QAction* pin = menu.addAction(pinned_.count(editorAt(index)) ? tr("Unpin Tab") : tr("Pin Tab"));
    connect(pin, &QAction::triggered, this, [this, index]() { togglePinAt(index); });
    QMenu* colours = menu.addMenu(tr("Tab Colour"));
    QAction* colourActions[5] = {colours->addAction(tr("Yellow")), colours->addAction(tr("Green")),
                                 colours->addAction(tr("Blue")), colours->addAction(tr("Orange")),
                                 colours->addAction(tr("Pink"))};
    QAction* noColour = colours->addAction(tr("No Colour"));
    for (int c = 0; c < 5; ++c) connect(colourActions[c], &QAction::triggered, this, [this, index, c]() { setTabColorId(index, c); });
    connect(noColour, &QAction::triggered, this, [this, index]() { setTabColorId(index, -1); });
    menu.exec(tabs_->tabBar()->mapToGlobal(pos));
}

// Resumo do documento: caracteres, palavras, linhas e bytes.
void MainWindow::showSummary() {
    ScintillaEditBase* e = currentEditor();
    if (!e) return;
    const std::string text = documentText(e);
    long words = 0;
    bool inWord = false;
    for (const unsigned char c : text) {
        const bool space = std::isspace(c) != 0;
        if (!space && !inWord) ++words;
        inWord = !space;
    }
    const long chars = QString::fromUtf8(text.data(), static_cast<int>(text.size())).length();
    QMessageBox::information(this, tr("Summary"),
        tr("Characters: %1\nWords: %2\nLines: %3\nBytes (UTF-8): %4")
            .arg(chars)
            .arg(words)
            .arg(e->send(SCI_GETLINECOUNT, 0, 0))
            .arg(static_cast<qlonglong>(text.size())));
}

// Histórico de alterações: linhas alteradas desde a última limpeza, por documento.
int MainWindow::changeCount() const {
    ScintillaEditBase* e = currentEditor();
    const auto it = e ? changeLines_.find(e) : changeLines_.end();
    return it == changeLines_.end() ? 0 : static_cast<int>(it->second.size());
}

void MainWindow::clearChanges() {
    if (ScintillaEditBase* e = currentEditor()) clearChangeHistory(e);
}

// Esvazia o histórico de alterações e as marcas da margem de um documento.
void MainWindow::clearChangeHistory(ScintillaEditBase* e) {
    changeLines_.erase(e);
    e->send(SCI_MARKERDELETEALL, 25, 0);
    e->send(SCI_MARKERDELETEALL, 26, 0);
}

// Notepad_plus::changedHistoryGoTo (Notepad_plus.cpp): vai ao começo do PRÓXIMO (ou ANTERIOR) bloco de linhas alteradas, não à
// linha alterada seguinte: as linhas seguidas de um bloco contam como uma só parada. Dá a volta no documento. As marcas são as
// do histórico (aqui 25 = alterada e não salva, 26 = alterada e salva), que acompanham as linhas quando entra ou sai texto.
void MainWindow::gotoChange(bool next) {
    ScintillaEditBase* e = currentEditor();
    if (!e) return;
    const int mask = (1 << 25) | (1 << 26);
    intptr_t line = -1;
    intptr_t block = e->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(e->send(SCI_GETCURRENTPOS, 0, 0)), 0);
    const intptr_t lastLine = e->send(SCI_GETLINECOUNT, 0, 0);
    if (next) {
        const intptr_t current = block;
        for (intptr_t i = current; i < lastLine; ++i) {
            if (e->send(SCI_MARKERGET, static_cast<uintptr_t>(i), 0) & mask) {
                if (i != block) { line = i; break; }
                ++block;
            }
        }
        if (line == -1) {
            for (intptr_t i = 0; i < current + 1; ++i) {
                if (e->send(SCI_MARKERGET, static_cast<uintptr_t>(i), 0) & mask) { line = i; break; }
            }
        }
    } else {
        while (true) {
            line = e->send(SCI_MARKERPREVIOUS, static_cast<uintptr_t>(block), mask);
            if (line == -1 || line != block) break;
            --block;
        }
        if (line == -1) line = e->send(SCI_MARKERPREVIOUS, static_cast<uintptr_t>(lastLine - 1), mask);
    }
    if (line != -1) {
        e->send(SCI_ENSUREVISIBLEENFORCEPOLICY, static_cast<uintptr_t>(line), 0);
        e->send(SCI_GOTOLINE, static_cast<uintptr_t>(line), 0);
    } else {
        alertSound();  // changedHistoryGoTo: MessageBeep(MB_ICONEXCLAMATION) se muteSounds for "no"
    }
}

// muteSounds (Parameters.cpp, GUIConfig MISC, padrão "no"): sem ele, o aviso toca; com ele, fica em silêncio.
void MainWindow::alertSound() {
    if (QSettings("Quill", "Quill").value("muteSounds", false).toBool()) return;
    ++alertSounds_;
    QApplication::beep();
}

// Editor de colunas (IDD_COLUMNEDIT): texto fixo ou números em sequência, na coluna do cursor, nas linhas da seleção.
// Janela Ir para (GoToLineDlg do Notepad++): escolher Linha ou Posição (offset), ver onde está e o maior valor aceito, digitar o destino.
void MainWindow::showGoToDialog() {
    ScintillaEditBase* e = currentEditor();
    if (!e) return;
    QDialog dialog(this);
    dialog.setWindowTitle(tr("Go To"));
    QRadioButton* byLine = new QRadioButton(tr("Line"), &dialog);
    QRadioButton* byOffset = new QRadioButton(tr("Offset"), &dialog);
    byLine->setObjectName(QStringLiteral("gotoLine"));
    byOffset->setObjectName(QStringLiteral("gotoOffset"));
    QButtonGroup* group = new QButtonGroup(&dialog);
    group->addButton(byLine);
    group->addButton(byOffset);
    byLine->setChecked(true);
    QLabel* here = new QLabel(&dialog);
    QLabel* limit = new QLabel(&dialog);
    here->setObjectName(QStringLiteral("gotoHere"));
    limit->setObjectName(QStringLiteral("gotoLimit"));
    QLineEdit* target = new QLineEdit(&dialog);
    target->setObjectName(QStringLiteral("gotoValue"));
    target->setValidator(new QRegularExpressionValidator(QRegularExpression(QStringLiteral("[0-9]{0,18}")), target));
    QFormLayout* form = new QFormLayout;
    form->addRow(byLine, byOffset);
    form->addRow(tr("You are here:"), here);
    form->addRow(tr("You want to go:"), target);
    form->addRow(tr("Not longer than:"), limit);
    QDialogButtonBox* box = new QDialogButtonBox(&dialog);
    QPushButton* go = box->addButton(tr("Go"), QDialogButtonBox::AcceptRole);
    go->setDefault(true);
    box->addButton(QDialogButtonBox::Close);
    QVBoxLayout* root = new QVBoxLayout(&dialog);
    root->addLayout(form);
    root->addWidget(box);
    connect(box, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(box, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    auto refresh = [&]() {
        const intptr_t pos = e->send(SCI_GETCURRENTPOS, 0, 0);
        if (byLine->isChecked()) {
            here->setText(QString::number(e->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(pos), 0) + 1));
            limit->setText(QString::number(e->send(SCI_GETLINECOUNT, 0, 0)));
        } else {
            here->setText(QString::number(pos));
            limit->setText(QString::number(e->send(SCI_GETLENGTH, 0, 0)));
        }
    };
    connect(byLine, &QRadioButton::toggled, &dialog, refresh);
    refresh();
    target->setFocus();
    if (dialog.exec() != QDialog::Accepted || target->text().isEmpty()) return;
    const qlonglong value = target->text().toLongLong();
    if (byLine->isChecked()) {
        const qlonglong lines = e->send(SCI_GETLINECOUNT, 0, 0);
        e->send(SCI_GOTOLINE, static_cast<uintptr_t>(qBound<qlonglong>(1, value, lines) - 1), 0);
    } else {
        e->send(SCI_GOTOPOS, static_cast<uintptr_t>(qMin<qlonglong>(value, e->send(SCI_GETLENGTH, 0, 0))), 0);
    }
}

void MainWindow::showColumnEditor() {
    ScintillaEditBase* e = currentEditor();
    if (!e) return;
    QDialog dialog(this);
    dialog.setWindowTitle(tr("Column Editor"));
    QRadioButton* textMode = new QRadioButton(tr("Text to Insert"), &dialog);
    QRadioButton* numberMode = new QRadioButton(tr("Number to Insert"), &dialog);
    // Dois grupos exclusivos: sem eles os seis botões, filhos da mesma janela, formam UM grupo e marcar "Dec" desmarcava "Texto a inserir"
    // (o Editor de coluna inseria números 0, 1, 2... no lugar do texto digitado).
    QButtonGroup* modeGroup = new QButtonGroup(&dialog);
    modeGroup->addButton(textMode);
    modeGroup->addButton(numberMode);
    textMode->setChecked(true);
    QLineEdit* text = new QLineEdit(&dialog);
    QLineEdit* initial = new QLineEdit("0", &dialog);
    QLineEdit* step = new QLineEdit("1", &dialog);
    QSpinBox* repeat = new QSpinBox(&dialog);
    repeat->setRange(1, 1000000);
    QComboBox* leading = new QComboBox(&dialog);
    leading->addItems({tr("None"), tr("Zeros"), tr("Spaces")});
    QRadioButton* dec = new QRadioButton(tr("Dec"), &dialog);
    QRadioButton* oct = new QRadioButton(tr("Oct"), &dialog);
    QRadioButton* hex = new QRadioButton(tr("Hex"), &dialog);
    QRadioButton* bin = new QRadioButton(tr("Bin"), &dialog);
    QButtonGroup* baseGroup = new QButtonGroup(&dialog);
    for (QRadioButton* r : {dec, oct, hex, bin}) baseGroup->addButton(r);
    dec->setChecked(true);
    QWidget* numbers = new QWidget(&dialog);
    QFormLayout* nf = new QFormLayout(numbers);
    nf->addRow(tr("Initial number:"), initial);
    nf->addRow(tr("Increase by:"), step);
    nf->addRow(tr("Repeat:"), repeat);
    nf->addRow(tr("Leading:"), leading);
    QHBoxLayout* fmt = new QHBoxLayout;
    for (QRadioButton* r : {dec, oct, hex, bin}) fmt->addWidget(r);
    nf->addRow(tr("Format:"), fmt);
    numbers->setEnabled(false);
    connect(numberMode, &QRadioButton::toggled, numbers, &QWidget::setEnabled);
    connect(numberMode, &QRadioButton::toggled, text, [text](bool on) { text->setEnabled(!on); });
    QDialogButtonBox* box = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    connect(box, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(box, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    QVBoxLayout* root = new QVBoxLayout(&dialog);
    root->addWidget(textMode);
    root->addWidget(text);
    root->addWidget(numberMode);
    root->addWidget(numbers);
    root->addWidget(box);
    if (dialog.exec() != QDialog::Accepted) return;
    const intptr_t caret = e->send(SCI_GETCURRENTPOS, 0, 0);
    const int column = static_cast<int>(e->send(SCI_GETCOLUMN, static_cast<uintptr_t>(caret), 0));
    if (textMode->isChecked()) {
        if (!text->text().isEmpty()) FindOps::insertTextAtColumn(e, text->text().toUtf8().toStdString(), column);
    } else {
        const intptr_t s = e->send(SCI_GETSELECTIONSTART, 0, 0);
        const intptr_t t = e->send(SCI_GETSELECTIONEND, 0, 0);
        const int lines = static_cast<int>(e->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(t), 0) - e->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(s), 0)) + 1;
        const int base = oct->isChecked() ? 8 : hex->isChecked() ? 16 : bin->isChecked() ? 2 : 10;
        FindOps::insertTextsAtColumn(e, FindOps::numberSequence(initial->text().toLongLong(nullptr, base), step->text().toLongLong(nullptr, base),
                                                                 repeat->value(), base, leading->currentIndex(), lines), column);
    }
    updateStatus();
}

// Restaurar a sessão a partir da pasta de backup: cada cópia vira um documento novo, com alterações.
void MainWindow::restoreBackups(const QString& folder) {
    const QDir dir(folder.isEmpty() ? QDir::homePath() + QStringLiteral("/.local/share/quill/backup") : folder);
    for (const QString& name : dir.entryList({QStringLiteral("*.bak")}, QDir::Files, QDir::Name)) {
        QFile file(dir.filePath(name));
        if (!file.open(QIODevice::ReadOnly)) continue;
        const QByteArray bytes = file.readAll();
        ScintillaEditBase* e = newDocument();
        e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>(bytes.constData()));
        clearChangeHistory(e);
        notifyPlugins(NPPN_SNAPSHOTDIRTYFILELOADED, static_cast<uintptr_t>(indexOf(e)));
    }
    updateStatus();
}

// Marcar (Procurar > Marcar...): o texto pedido, com um dos cinco estilos de marca.
// Copiar ou recortar sem converter os fins de linha (fica numa área interna, não no sistema).
void MainWindow::copyBinary(bool cut) {
    ScintillaEditBase* e = currentEditor();
    if (!e) return;
    const intptr_t s = e->send(SCI_GETSELECTIONSTART, 0, 0);
    const intptr_t t = e->send(SCI_GETSELECTIONEND, 0, 0);
    if (s == t) return;
    binaryClip_ = textBetweenAt(indexOf(e), s, t);
    // Notepad++ (NppCommands.cpp, IDM_EDIT_COPY_BINARY/CUT_BINARY): o texto vai à área de transferência como CF_TEXT, que termina
    // no primeiro NUL, e o tamanho real vai num formato próprio (CF_NPPTEXTLEN). Aqui o tamanho é o próprio binaryClip_,
    // valendo só enquanto a área de transferência ainda tem aquele texto (qualquer outra cópia apaga o formato, como no Windows).
    binaryClipText_ = QString::fromUtf8(binaryClip_.c_str());
    QGuiApplication::clipboard()->setText(binaryClipText_);
    if (cut) e->send(SCI_REPLACESEL, 0, reinterpret_cast<intptr_t>(""));
    updateStatus();
}

// IDM_EDIT_PASTE_BINARY: com o formato de tamanho presente, troca a seleção pelo conteúdo inteiro (SCI_ADDTEXT, com os NUL);
// sem ele, cola o texto da área de transferência como um colar comum (SCI_REPLACESEL).
void MainWindow::pasteBinary() {
    ScintillaEditBase* e = currentEditor();
    if (!e) return;
    const QString clip = QGuiApplication::clipboard()->text();
    if (!binaryClip_.empty() && clip == binaryClipText_) {
        e->send(SCI_REPLACESEL, 0, reinterpret_cast<intptr_t>(""));
        e->send(SCI_ADDTEXT, binaryClip_.size(), reinterpret_cast<intptr_t>(binaryClip_.data()));
        return;
    }
    if (clip.isEmpty()) return;
    const QByteArray utf8 = clip.toUtf8();
    e->send(SCI_REPLACESEL, 0, reinterpret_cast<intptr_t>(utf8.constData()));
}

// Data e hora no formato guardado nas Preferências (Diversos), sem perguntar nada, como o Notepad++ (_dateTimeFormat).
void MainWindow::insertDateTimeCustom() {
    ScintillaEditBase* e = currentEditor();
    if (!e) return;
    const std::string text = customDateTime(Prefs::value("customizedFormat").toString());
    e->send(SCI_BEGINUNDOACTION, 0, 0);
    e->send(SCI_REPLACESEL, 0, reinterpret_cast<intptr_t>(""));
    e->send(SCI_ADDTEXT, text.size(), reinterpret_cast<intptr_t>(text.data()));
    e->send(SCI_ENDUNDOACTION, 0, 0);
}

// Dobra ou desdobra o bloco da linha do cursor.
void MainWindow::foldCurrentLine(bool expand) {
    ScintillaEditBase* e = currentEditor();
    if (!e) return;
    const auto line = e->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(e->send(SCI_GETCURRENTPOS, 0, 0)), 0);
    e->send(SCI_FOLDLINE, static_cast<uintptr_t>(line), expand ? SC_FOLDACTION_EXPAND : SC_FOLDACTION_CONTRACT);
}

// Notepad++ (Notepad_plus::pasteToMarkedLines): o texto INTEIRO da área de transferência substitui o conteúdo (sem o fim
// de linha) de cada linha marcada, de baixo para cima, numa só ação de desfazer. Sem texto na área de transferência, nada.
void MainWindow::pasteToMarkedLines() {
    ScintillaEditBase* e = currentEditor();
    if (!e) return;
    const QMimeData* mime = QGuiApplication::clipboard()->mimeData();
    if (!mime || !mime->hasText()) return;
    const QByteArray utf8 = QGuiApplication::clipboard()->text().toUtf8();
    const intptr_t count = e->send(SCI_GETLINECOUNT, 0, 0);
    e->send(SCI_BEGINUNDOACTION, 0, 0);
    for (intptr_t line = count - 1; line >= 0; --line) {
        if ((e->send(SCI_MARKERGET, static_cast<uintptr_t>(line), 0) & 2) == 0) continue;  // marcador 1
        const intptr_t start = e->send(SCI_POSITIONFROMLINE, static_cast<uintptr_t>(line), 0);
        const intptr_t end = e->send(SCI_GETLINEENDPOSITION, static_cast<uintptr_t>(line), 0);
        e->send(SCI_SETTARGETRANGE, static_cast<uintptr_t>(start), end);
        e->send(SCI_REPLACETARGET, static_cast<uintptr_t>(utf8.size()), reinterpret_cast<intptr_t>(utf8.constData()));
    }
    e->send(SCI_ENDUNDOACTION, 0, 0);
    updateStatus();
}

// Preferências: as páginas que o Quill já aplica (geral, edição, indentação, barra de abas e régua).
void MainWindow::showPreferences(const QString& page) {
    QDialog dialog(this);
    dialog.setWindowTitle(tr("Preferences"));
    QListWidget* pages = new QListWidget;
    pages->setMinimumWidth(190);  // cabe "Margin, Border and Edge" e "Recent Files History"
    QStackedWidget* stack = new QStackedWidget;
    auto addPage = [&](const QString& title, QWidget* page) {
        pages->addItem(title);
        stack->addWidget(page);
    };
    ScintillaEditBase* cur = currentEditor();
    auto value = [cur](unsigned int message, int fallback) {
        return cur ? static_cast<int>(cur->send(message, 0, 0)) : fallback;
    };

    QCheckBox* remember = new QCheckBox(tr("Remember last session"));
    remember->setChecked(sessionEnabled_);
    QWidget* general = new QWidget;
    QFormLayout* generalLayout = new QFormLayout(general);
    generalLayout->addRow(remember);
    QComboBox* uiLang = new QComboBox;
    uiLang->addItem(tr("Automatic (system language)"), QString());
    uiLang->addItem(QStringLiteral("English"), QStringLiteral("en"));
    uiLang->addItem(QStringLiteral("Português (Brasil)"), QStringLiteral("pt_BR"));
    for (const auto& language : nativeLanguages()) uiLang->addItem(language.second, QStringLiteral("npp:") + language.first);
    uiLang->setCurrentIndex(qMax(0, uiLang->findData(QSettings("Quill", "Quill").value("uiLanguage", QString()).toString())));
    generalLayout->addRow(tr("Interface language (applies on restart):"), uiLang);
    addPage(tr("General"), general);

    QSpinBox* tabWidth = new QSpinBox;
    tabWidth->setRange(1, 32);
    tabWidth->setValue(value(SCI_GETTABWIDTH, 4));
    QWidget* editing = new QWidget;
    QFormLayout* editingLayout = new QFormLayout(editing);
    editingLayout->addRow(tr("Tab width:"), tabWidth);
    addPage(tr("Editing"), editing);

    QCheckBox* useTabs = new QCheckBox(tr("Use tabs instead of spaces"));
    useTabs->setChecked(value(SCI_GETUSETABS, 0) != 0);
    QSpinBox* indent = new QSpinBox;
    indent->setRange(1, 32);
    indent->setValue(value(SCI_GETINDENT, 4) > 0 ? value(SCI_GETINDENT, 4) : 4);
    QWidget* indentation = new QWidget;
    QFormLayout* indentationLayout = new QFormLayout(indentation);
    indentationLayout->addRow(useTabs);
    indentationLayout->addRow(tr("Indentation width:"), indent);
    QComboBox* autoIndent = new QComboBox;
    autoIndent->addItems({tr("None"), tr("Basic"), tr("Advanced")});
    autoIndent->setCurrentIndex(QSettings("Quill", "Quill").value("autoIndent", 1).toInt());
    indentationLayout->addRow(tr("Auto-indent:"), autoIndent);
    addPage(tr("Indentation"), indentation);

    QWidget* tabBar = new QWidget;  // as opções da barra de abas vêm da tabela (Preferences.cpp)
    new QVBoxLayout(tabBar);
    addPage(tr("Tab Bar"), tabBar);

    QWidget* margin = new QWidget;  // idem: linha vertical, fold, números e preenchimento
    new QVBoxLayout(margin);
    addPage(tr("Margin, Border and Edge"), margin);

    // Novo documento, diretório padrão, histórico de recentes, backup, delimitadores, busca na web,
    // realce, barra de ferramentas e diversos. Os valores ficam em QSettings e valem na próxima abertura.
    QSettings settings("Quill", "Quill");
    QComboBox* newEol = new QComboBox;
    newEol->addItems({tr("Windows (CR LF)"), tr("Unix (LF)"), tr("Macintosh (CR)")});
    newEol->setCurrentIndex(settings.value("newEol", 1).toInt());
    QWidget* newDocument = new QWidget;
    QFormLayout* newDocumentLayout = new QFormLayout(newDocument);
    newDocumentLayout->addRow(tr("Line ending of new documents:"), newEol);
    QComboBox* newEncoding = new QComboBox;
    newEncoding->addItems({QStringLiteral("UTF-8"), QStringLiteral("UTF-8 BOM"), QStringLiteral("UTF-16 LE BOM"),
                           QStringLiteral("UTF-16 BE BOM")});
    newEncoding->setCurrentIndex(settings.value("newEncoding", 0).toInt());
    newDocumentLayout->addRow(tr("Encoding of new documents:"), newEncoding);
    addPage(tr("New Document"), newDocument);

    QLineEdit* defaultDir = new QLineEdit(settings.value("defaultDirPath", QDir::homePath()).toString());
    QWidget* directory = new QWidget;
    QFormLayout* directoryLayout = new QFormLayout(directory);
    directoryLayout->addRow(tr("Folder offered when opening files:"), defaultDir);
    addPage(tr("Default Directory"), directory);

    QSpinBox* recentMax = new QSpinBox;
    recentMax->setRange(1, 50);
    recentMax->setValue(settings.value("recentMax", 10).toInt());
    QWidget* recent = new QWidget;
    QFormLayout* recentLayout = new QFormLayout(recent);
    recentLayout->addRow(tr("Recent files to keep:"), recentMax);
    addPage(tr("Recent Files History"), recent);

    QSpinBox* backupSeconds = new QSpinBox;
    backupSeconds->setRange(1, 7200);
    backupSeconds->setValue(settings.value("backupSeconds", 7).toInt());
    QWidget* backup = new QWidget;
    QFormLayout* backupLayout = new QFormLayout(backup);
    backupLayout->addRow(tr("Save a copy of unsaved documents every (seconds):"), backupSeconds);
    addPage(tr("Backup"), backup);

    QLineEdit* wordChars = new QLineEdit(settings.value("wordChars", QString()).toString());
    wordChars->setPlaceholderText(tr("Empty: the default set"));
    QWidget* delimiters = new QWidget;
    QFormLayout* delimitersLayout = new QFormLayout(delimiters);
    delimitersLayout->addRow(tr("Characters that form a word:"), wordChars);
    addPage(tr("Delimiter"), delimiters);

    QComboBox* engine = new QComboBox;
    engine->addItems({QStringLiteral("Google"), QStringLiteral("DuckDuckGo"), QStringLiteral("Bing"), QStringLiteral("Yahoo!"),
                      QStringLiteral("Stack Overflow"), tr("Custom")});
    {
        static const int toCombo[6] = {5, 1, 0, 2, 3, 4};   // numeração do Notepad++ -> posição na caixa
        const int choice = searchEngineChoice(settings);
        engine->setCurrentIndex(choice >= 0 && choice < 6 ? toCombo[choice] : 0);
    }
    QLineEdit* customEngine = new QLineEdit(settings.value("searchEngineCustom").toString());
    customEngine->setPlaceholderText(QStringLiteral("https://example.com/search?q=$(CURRENT_SELECTION)"));
    customEngine->setEnabled(engine->currentIndex() == 5);
    QObject::connect(engine, &QComboBox::currentIndexChanged, customEngine, [customEngine](int i) { customEngine->setEnabled(i == 5); });
    QWidget* search = new QWidget;
    QFormLayout* searchLayout = new QFormLayout(search);
    searchLayout->addRow(tr("Search engine:"), engine);
    searchLayout->addRow(tr("Custom address ($(CURRENT_SELECTION) is the selected text):"), customEngine);
    addPage(tr("Search Engine"), search);

    QCheckBox* smart = new QCheckBox(tr("Highlight the occurrences of the selected word"));
    smart->setChecked(settings.value("smartHighlight", true).toBool());
    QCheckBox* braces = new QCheckBox(tr("Highlight matching braces"));
    braces->setChecked(settings.value("braceHighlight", true).toBool());
    QWidget* highlighting = new QWidget;
    QFormLayout* highlightingLayout = new QFormLayout(highlighting);
    highlightingLayout->addRow(smart);
    highlightingLayout->addRow(braces);
    addPage(tr("Highlighting"), highlighting);

    // Desempenho: acima deste tamanho, o documento abre sem cor de sintaxe e sem destaques (0: nunca).
    QSpinBox* highlightLimit = new QSpinBox;
    highlightLimit->setRange(0, 4096);
    highlightLimit->setSuffix(tr(" MB"));
    highlightLimit->setSpecialValueText(tr("Never"));
    highlightLimit->setValue(settings.value("fileSizeMB", settings.value("highlightLimitMB", 200)).toInt());
    QWidget* performance = new QWidget;
    QFormLayout* performanceLayout = new QFormLayout(performance);
    performanceLayout->addRow(tr("Disable highlighting for files larger than:"), highlightLimit);
    addPage(tr("Performance"), performance);

    // Multi-instância: uma segunda execução entrega os arquivos à janela aberta, ou abre outra janela.
    QRadioButton* singleInstance = new QRadioButton(tr("Default (single instance): open files in the window that is already open"));
    QRadioButton* multiInstance = new QRadioButton(tr("Always in multi-instance mode: every run opens its own window"));
    (settings.value("multiInstance", 0).toInt() == 2 ? multiInstance : singleInstance)->setChecked(true);
    QCheckBox* sessionNewInstance = new QCheckBox(tr("Open a session file in a new instance"));
    sessionNewInstance->setChecked(settings.value("sessionNewInstance", true).toBool());
    QWidget* instances = new QWidget;
    QVBoxLayout* instancesLayout = new QVBoxLayout(instances);
    instancesLayout->addWidget(singleInstance);
    instancesLayout->addWidget(multiInstance);
    instancesLayout->addWidget(sessionNewInstance);
    instancesLayout->addWidget(new QLabel(tr("Changes take effect the next time Quill starts.")));
    instancesLayout->addStretch();
    addPage(tr("Multi-instance"), instances);

    // Vinculação na nuvem: uma pasta sincronizada (Nextcloud, Dropbox...) guarda as configurações.
    QLineEdit* cloudPath = new QLineEdit(cloudFolder());
    QPushButton* cloudBrowse = new QPushButton(tr("Browse..."));
    connect(cloudBrowse, &QPushButton::clicked, cloudPath, [this, cloudPath]() {
        const QString chosen = QFileDialog::getExistingDirectory(this, tr("Folder"), cloudPath->text().isEmpty() ? QDir::homePath() : cloudPath->text());
        if (!chosen.isEmpty()) cloudPath->setText(chosen);
    });
    QWidget* cloud = new QWidget;
    QVBoxLayout* cloudLayout = new QVBoxLayout(cloud);
    cloudLayout->addWidget(new QLabel(tr("Settings folder in the cloud (empty: keep the settings on this computer):")));
    QHBoxLayout* cloudRow = new QHBoxLayout;
    cloudRow->addWidget(cloudPath, 1);
    cloudRow->addWidget(cloudBrowse);
    cloudLayout->addLayout(cloudRow);
    cloudLayout->addWidget(new QLabel(tr("The settings are kept in this folder from the next start. Changes take effect the next time Quill starts.")));
    cloudLayout->addStretch();
    addPage(tr("Cloud"), cloud);

    // Autocompletar: palavras do documento a partir de um número mínimo de letras (0: desligado).
    QSpinBox* autoMin = new QSpinBox;
    autoMin->setRange(0, 20);
    autoMin->setSpecialValueText(tr("Off"));
    autoMin->setValue(settings.value("autoCompleteMin", 0).toInt());
    QWidget* completion = new QWidget;
    QFormLayout* completionLayout = new QFormLayout(completion);
    completionLayout->addRow(tr("Minimum characters before suggesting:"), autoMin);
    QCheckBox* closeTags = new QCheckBox(tr("Close HTML and XML tags when '>' is typed"));
    closeTags->setChecked(settings.value("autoCloseTags", false).toBool());
    completionLayout->addRow(closeTags);
    QCheckBox* apiWords = new QCheckBox(tr("Suggest language functions and keywords"));
    apiWords->setChecked(settings.value("autoCompleteApi", true).toBool());
    completionLayout->addRow(apiWords);
    QCheckBox* callTips = new QCheckBox(tr("Show function parameter hints"));
    callTips->setChecked(settings.value("callTips", true).toBool());
    completionLayout->addRow(callTips);
    addPage(tr("Autocompletion"), completion);

    QCheckBox* toolbarOn = new QCheckBox(tr("Show the toolbar"));
    toolbarOn->setChecked(settings.value("toolbarVisible", true).toBool());
    QSpinBox* iconSize = new QSpinBox;
    iconSize->setRange(16, 48);
    iconSize->setValue(settings.value("toolbarIconSize", 24).toInt());
    QWidget* toolbar = new QWidget;
    QFormLayout* toolbarLayout = new QFormLayout(toolbar);
    toolbarLayout->addRow(toolbarOn);
    toolbarLayout->addRow(tr("Icon size:"), iconSize);
    addPage(tr("Toolbar"), toolbar);

    QCheckBox* statusOn = new QCheckBox(tr("Show the status bar"));
    statusOn->setChecked(!isStatusBarHidden());
    QWidget* misc = new QWidget;
    QFormLayout* miscLayout = new QFormLayout(misc);
    miscLayout->addRow(statusOn);
    QCheckBox* netWarn = new QCheckBox(tr("Warn when a file is on a network path"));
    netWarn->setChecked(QSettings("Quill", "Quill").value("networkWarning", true).toBool());
    miscLayout->addRow(netWarn);
    addPage(tr("Miscellaneous"), misc);

    QCheckBox* darkMode = new QCheckBox(tr("Dark colours for the interface (the editor colours come from the theme)"));
    darkMode->setChecked(settings.value("darkMode", false).toBool());
    QWidget* dark = new QWidget;
    QVBoxLayout* darkLayout = new QVBoxLayout(dark);
    darkLayout->addWidget(darkMode);
    QComboBox* darkTone = new QComboBox;
    darkTone->addItems({tr("Black"), tr("Red"), tr("Green"), tr("Blue"), tr("Purple"), tr("Cyan"), tr("Olive"), tr("Customized")});
    darkTone->setCurrentIndex(qBound(0, settings.value("darkTone", 0).toInt(), 7));
    QFormLayout* toneLayout = new QFormLayout;
    toneLayout->addRow(tr("Tone:"), darkTone);
    const QString colorNames[12] = {tr("Background"), tr("Softer background"), tr("Hot background"), tr("Pure background"),
                                    tr("Error background"), tr("Text"), tr("Darker text"), tr("Disabled text"), tr("Link text"),
                                    tr("Edge"), tr("Hot edge"), tr("Disabled edge")};
    const std::array<QColor, 12> currentColors = darkModeColors();
    auto* colorButtons = new std::array<QPushButton*, 12>();
    for (int i = 0; i < 12; ++i) {
        QPushButton* b = new QPushButton;
        b->setProperty("color", currentColors[static_cast<size_t>(i)].name());
        b->setStyleSheet(QStringLiteral("background-color: %1").arg(currentColors[static_cast<size_t>(i)].name()));
        b->setEnabled(darkTone->currentIndex() == 7);
        QObject::connect(b, &QPushButton::clicked, b, [b]() {
            const QColor chosen = QColorDialog::getColor(QColor(b->property("color").toString()), b);
            if (!chosen.isValid()) return;
            b->setProperty("color", chosen.name());
            b->setStyleSheet(QStringLiteral("background-color: %1").arg(chosen.name()));
        });
        (*colorButtons)[static_cast<size_t>(i)] = b;
        toneLayout->addRow(colorNames[i] + ":", b);
    }
    QObject::connect(darkTone, &QComboBox::currentIndexChanged, dark, [colorButtons](int i) {
        for (QPushButton* b : *colorButtons) b->setEnabled(i == 7);
    });
    darkLayout->addLayout(toneLayout);
    darkLayout->addStretch();
    addPage(tr("Dark Mode"), dark);

    // Linguagem: tabulação e substituição por espaços, por linguagem.
    QWidget* langTabs = new QWidget;
    QFormLayout* langTabsLayout = new QFormLayout(langTabs);
    QComboBox* langPick = new QComboBox;
    for (const LanguageDef& def : languageDefs()) langPick->addItem(QString::fromUtf8(def.label));
    QSpinBox* langWidth = new QSpinBox;
    langWidth->setRange(1, 32);
    QCheckBox* langSpaces = new QCheckBox(tr("Replace by space"));
    QCheckBox* langUseDefault = new QCheckBox(tr("Use the default (Editing page)"));
    auto* langEdits = new QMap<QString, QString>();  // alterações pendentes: linguagem -> "largura,espacos" ou ""
    auto loadLang = [=, &settings]() {
        const QString key = langPick->currentText();
        QString value = langEdits->contains(key) ? langEdits->value(key) : settings.value(QStringLiteral("langTab/") + key).toString();
        langUseDefault->setChecked(value.isEmpty());
        const QStringList parts = value.split(',');
        langWidth->setValue(parts.size() == 2 ? parts[0].toInt() : settings.value("tabWidth", 4).toInt());
        langSpaces->setChecked(parts.size() == 2 ? parts[1] == QLatin1String("1") : !settings.value("useTabs", true).toBool());
    };
    auto storeLang = [=]() {
        const QString key = langPick->property("last").toString();
        if (key.isEmpty()) return;
        langEdits->insert(key, langUseDefault->isChecked() ? QString()
                                                           : QStringLiteral("%1,%2").arg(langWidth->value()).arg(langSpaces->isChecked() ? 1 : 0));
    };
    QObject::connect(langPick, &QComboBox::currentTextChanged, langTabs, [=](const QString& now) {
        storeLang();
        langPick->setProperty("last", now);
        loadLang();
    });
    langPick->setProperty("last", langPick->currentText());
    loadLang();
    langTabsLayout->addRow(tr("Language:"), langPick);
    langTabsLayout->addRow(langUseDefault);
    langTabsLayout->addRow(tr("Tab size:"), langWidth);
    langTabsLayout->addRow(langSpaces);
    addPage(tr("Language Tab Size"), langTabs);

    // Associação de arquivos: extensões registradas no sistema (xdg-mime).
    QWidget* extAssoc = new QWidget;
    QHBoxLayout* assocLayout = new QHBoxLayout(extAssoc);
    QListWidget* supported = new QListWidget;
    QListWidget* registered = new QListWidget;
    supported->setSelectionMode(QAbstractItemView::ExtendedSelection);
    registered->setSelectionMode(QAbstractItemView::ExtendedSelection);
    {
        QSet<QString> reg = QSet<QString>(settings.value("registeredExts").toStringList().begin(), settings.value("registeredExts").toStringList().end());
        QStringList all;
        for (const LanguageDef& def : languageDefs()) {
            for (const QString& e : QString::fromUtf8(def.exts).split(' ', Qt::SkipEmptyParts)) if (!all.contains(e)) all << e;
        }
        all.sort();
        for (const QString& e : all) (reg.contains(e) ? registered : supported)->addItem(e);
    }
    QPushButton* toRegistered = new QPushButton(QStringLiteral(">"));
    QPushButton* toSupported = new QPushButton(QStringLiteral("<"));
    QObject::connect(toRegistered, &QPushButton::clicked, extAssoc, [=]() {
        for (QListWidgetItem* it : supported->selectedItems()) registered->addItem(supported->takeItem(supported->row(it)));
    });
    QObject::connect(toSupported, &QPushButton::clicked, extAssoc, [=]() {
        for (QListWidgetItem* it : registered->selectedItems()) supported->addItem(registered->takeItem(registered->row(it)));
    });
    QVBoxLayout* assocButtons = new QVBoxLayout;
    assocButtons->addStretch();
    assocButtons->addWidget(toRegistered);
    assocButtons->addWidget(toSupported);
    assocButtons->addStretch();
    QVBoxLayout* left = new QVBoxLayout;
    left->addWidget(new QLabel(tr("Supported extensions:")));
    left->addWidget(supported);
    QVBoxLayout* right = new QVBoxLayout;
    right->addWidget(new QLabel(tr("Registered extensions (open with Quill):")));
    right->addWidget(registered);
    assocLayout->addLayout(left);
    assocLayout->addLayout(assocButtons);
    assocLayout->addLayout(right);
    addPage(tr("File Association"), extAssoc);

    QCheckBox* fillFind = new QCheckBox(tr("Fill the Find field with the selected text (one line)"));
    fillFind->setChecked(settings.value("fillFindWithSelection", true).toBool());
    QWidget* searching = new QWidget;
    QVBoxLayout* searchingLayout = new QVBoxLayout(searching);
    searchingLayout->addWidget(fillFind);
    searchingLayout->addStretch();
    addPage(tr("Searching"), searching);

    // Linguagem: uma extensão por linha, com o nome do lexer (por exemplo "tpl html").
    QPlainTextEdit* assoc = new QPlainTextEdit;
    assoc->setPlaceholderText(tr("One per line: extension and language, for example: tpl html"));
    settings.beginGroup(QStringLiteral("langAssoc"));
    QStringList assocLines;
    for (const QString& key : settings.childKeys()) {
        assocLines << key + QLatin1Char(' ') + settings.value(key).toString();
    }
    settings.endGroup();
    assoc->setPlainText(assocLines.join(QLatin1Char('\n')));
    QWidget* language = new QWidget;
    QVBoxLayout* languageLayout = new QVBoxLayout(language);
    languageLayout->addWidget(assoc);
    addPage(tr("Language"), language);

    QCheckBox* printNumbers = new QCheckBox(tr("Print line numbers"));
    printNumbers->setChecked(settings.value("printLineNumbers", false).toBool());
    QWidget* printing = new QWidget;
    QVBoxLayout* printingLayout = new QVBoxLayout(printing);
    printingLayout->addWidget(printNumbers);
    printingLayout->addStretch();
    addPage(tr("Print"), printing);

    QDialogButtonBox* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    QHBoxLayout* top = new QHBoxLayout;
    top->addWidget(pages, 1);
    top->addWidget(stack, 3);
    QVBoxLayout* layout = new QVBoxLayout(&dialog);
    layout->addLayout(top);
    layout->addWidget(buttons);
    connect(pages, &QListWidget::currentRowChanged, stack, &QStackedWidget::setCurrentIndex);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    pages->setCurrentRow(0);
    const std::function<void()> commitTable = Prefs::buildInto(pages, stack);  // opções da tabela (Preferences.cpp)
    if (!page.isEmpty()) {   // a página pedida (por exemplo, "Mudar o buscador") vale depois de todas as páginas existirem
        for (int i = 0; i < pages->count(); ++i) {
            if (pages->item(i)->text() == page) pages->setCurrentRow(i);
        }
    }
    if (dialog.exec() != QDialog::Accepted) return;
    commitTable();

    sessionEnabled_ = remember->isChecked();
    for (int i = 0; i < tabs_->count(); ++i) {
        ScintillaEditBase* e = editorAt(i);
        if (!e) continue;
        e->send(SCI_SETTABWIDTH, tabWidth->value(), 0);
        e->send(SCI_SETUSETABS, useTabs->isChecked() ? 1 : 0, 0);
        e->send(SCI_SETINDENT, indent->value(), 0);
    }
    applyWindowPreferences();  // opções da tabela (Preferences.cpp) para a janela e os editores

    settings.setValue("newEol", newEol->currentIndex());
    settings.setValue("newEncoding", newEncoding->currentIndex());
    settings.setValue("defaultDirPath", defaultDir->text());
    settings.setValue("recentMax", recentMax->value());
    settings.setValue("backupSeconds", backupSeconds->value());
    if (backupTimer_) backupTimer_->setInterval(backupSeconds->value() * 1000);
    settings.setValue("wordChars", wordChars->text());
    for (int i = 0; i < tabs_->count(); ++i) {
        if (ScintillaEditBase* e = editorAt(i)) {
            if (!wordChars->text().isEmpty()) {
                const QByteArray chars = wordChars->text().toUtf8();
                e->send(SCI_SETWORDCHARS, 0, reinterpret_cast<intptr_t>(chars.constData()));
            }
        }
    }
    {
        static const int fromCombo[6] = {2, 1, 3, 4, 5, 0};
        settings.setValue("searchEngineChoice", fromCombo[qBound(0, engine->currentIndex(), 5)]);
        settings.remove("searchEngine");
    }
    settings.setValue("searchEngineCustom", customEngine->text());
    settings.setValue("smartHighlight", smart->isChecked());
    settings.setValue("braceHighlight", braces->isChecked());
    settings.setValue("fileSizeMB", highlightLimit->value());
    settings.remove("highlightLimitMB");
    settings.setValue("autoIndent", autoIndent->currentIndex());
    settings.setValue("tabWidth", tabWidth->value());  // valem também para os documentos abertos depois
    settings.setValue("useTabs", useTabs->isChecked());
    settings.setValue("indentWidth", indent->value());
    {   // vinculação na nuvem: o ponteiro fica na pasta padrão, porque as configurações é que mudam de lugar
        const QString folder = cloudPath->text().trimmed();
        if (folder.isEmpty()) {
            QFile::remove(cloudLinkFile());
        } else if (QDir(folder).exists()) {
            QDir().mkpath(QFileInfo(cloudLinkFile()).absolutePath());
            QFile link(cloudLinkFile());
            if (link.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) link.write(folder.toUtf8() + "\n");
        }
    }
    settings.setValue("multiInstance", multiInstance->isChecked() ? 2 : 0);
    settings.setValue("sessionNewInstance", sessionNewInstance->isChecked());
    settings.setValue("autoCompleteMin", autoMin->value());
    settings.setValue("autoCloseTags", closeTags->isChecked());
    settings.setValue("autoCompleteApi", apiWords->isChecked());
    settings.setValue("callTips", callTips->isChecked());
    settings.setValue("fillFindWithSelection", fillFind->isChecked());
    settings.setValue("printLineNumbers", printNumbers->isChecked());
    settings.remove(QStringLiteral("langAssoc"));
    for (const QString& line : assoc->toPlainText().split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
        const QStringList parts = line.simplified().split(QLatin1Char(' '));
        if (parts.size() == 2) {
            settings.setValue(QStringLiteral("langAssoc/") + parts[0].toLower(), parts[1].toLower());
        }
    }
    storeLang();
    for (auto it = langEdits->constBegin(); it != langEdits->constEnd(); ++it) {
        if (it.value().isEmpty()) settings.remove(QStringLiteral("langTab/") + it.key());
        else settings.setValue(QStringLiteral("langTab/") + it.key(), it.value());
    }
    {
        QStringList registeredList;
        for (int i = 0; i < registered->count(); ++i) registeredList << registered->item(i)->text();
        if (registeredList != settings.value("registeredExts").toStringList()) {
            settings.setValue("registeredExts", registeredList);
            associateExtensions(registeredList, false);
        }
    }
    settings.setValue("darkMode", darkMode->isChecked());
    settings.setValue("darkTone", darkTone->currentIndex());
    if (darkTone->currentIndex() == 7) {
        for (int i = 0; i < 12; ++i) settings.setValue(QStringLiteral("darkColor%1").arg(i), (*colorButtons)[static_cast<size_t>(i)]->property("color"));
    }
    applyDarkMode(darkMode->isChecked());
    settings.setValue("toolbarVisible", toolbarOn->isChecked());
    settings.setValue("toolbarIconSize", iconSize->value());
    setToolBarIconSize(iconSize->value());
    setToolBarHidden(!toolbarOn->isChecked());
    if (uiLang->currentData().toString() != settings.value("uiLanguage").toString()) setInterfaceLanguage(uiLang->currentData().toString());
    settings.setValue("networkWarning", netWarn->isChecked());
    settings.setValue("statusBarVisible", statusOn->isChecked());
    setStatusBarHidden(!statusOn->isChecked());
}

// Dividir linhas longas: cada linha da seleção (ou do documento) é quebrada no último espaço antes da régua.
void MainWindow::splitLongLines() {
    ScintillaEditBase* e = currentEditor();
    if (!e) return;
    const int edge = static_cast<int>(e->send(SCI_GETEDGECOLUMN, 0, 0));
    const size_t limit = static_cast<size_t>(edge > 0 ? edge : 80);
    const intptr_t s = e->send(SCI_GETSELECTIONSTART, 0, 0);
    const intptr_t t = e->send(SCI_GETSELECTIONEND, 0, 0);
    const intptr_t first = s == t ? 0 : e->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(s), 0);
    const intptr_t last = s == t ? e->send(SCI_GETLINECOUNT, 0, 0) - 1
                                 : e->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(t), 0);
    const int mode = static_cast<int>(e->send(SCI_GETEOLMODE, 0, 0));
    const char* eol = mode == SC_EOL_CRLF ? "\r\n" : (mode == SC_EOL_CR ? "\r" : "\n");
    const int index = indexOf(e);
    e->send(SCI_BEGINUNDOACTION, 0, 0);
    // De cima para baixo; depois de quebrar, o resto da linha passa a ser a linha seguinte e é conferido também.
    intptr_t line = first;
    intptr_t lastLine = last;
    while (line <= lastLine) {
        const intptr_t start = e->send(SCI_POSITIONFROMLINE, static_cast<uintptr_t>(line), 0);
        const intptr_t end = e->send(SCI_GETLINEENDPOSITION, static_cast<uintptr_t>(line), 0);
        const std::string text = textBetweenAt(index, start, end);
        const size_t cut = text.size() > limit ? text.rfind(' ', limit) : std::string::npos;
        if (cut == std::string::npos || cut == 0) {
            ++line;
            continue;
        }
        e->send(SCI_SETSEL, static_cast<uintptr_t>(start + static_cast<intptr_t>(cut)),
                start + static_cast<intptr_t>(cut) + 1);
        e->send(SCI_REPLACESEL, 0, reinterpret_cast<intptr_t>(eol));
        ++line;
        ++lastLine;
    }
    e->send(SCI_ENDUNDOACTION, 0, 0);
    updateStatus();
}

// Localizar caractere num intervalo: "a-f" ou "0-9" (um caractere de cada lado), a partir do cursor.
// Janela de Localizar caracteres no intervalo (FindCharsInRangeDlg do Notepad++): Não-ASCII (0x80-0xFF), ASCII (0x00-0x7F) ou Meu
// intervalo (dois números de 0 a 255), sentido para cima ou para baixo e "Dar a volta"; "Localizar" procura o próximo e a janela fica aberta.
void MainWindow::findCharacterInRange() {
    if (QDialog* open = findChild<QDialog*>(QStringLiteral("findCharsInRange"))) {
        open->show();
        open->raise();
        return;
    }
    QDialog* dialog = new QDialog(this);
    dialog->setObjectName(QStringLiteral("findCharsInRange"));
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setWindowTitle(tr("Find characters in range"));
    QVBoxLayout* root = new QVBoxLayout(dialog);
    QRadioButton* nonAscii = new QRadioButton(tr("Non-ASCII Characters (128-255)"), dialog);
    QRadioButton* ascii = new QRadioButton(tr("ASCII Characters (0-127)"), dialog);
    QRadioButton* mine = new QRadioButton(tr("My range:"), dialog);
    nonAscii->setObjectName(QStringLiteral("rangeNonAscii"));
    ascii->setObjectName(QStringLiteral("rangeAscii"));
    mine->setObjectName(QStringLiteral("rangeMine"));
    QButtonGroup* rangeGroup = new QButtonGroup(dialog);   // grupos exclusivos separados (senão os cinco botões viram um só)
    for (QRadioButton* r : {nonAscii, ascii, mine}) rangeGroup->addButton(r);
    nonAscii->setChecked(true);
    QSpinBox* from = new QSpinBox(dialog);
    QSpinBox* to = new QSpinBox(dialog);
    from->setObjectName(QStringLiteral("rangeFrom"));
    to->setObjectName(QStringLiteral("rangeTo"));
    from->setRange(0, 255);
    to->setRange(0, 255);
    to->setValue(255);
    from->setEnabled(false);
    to->setEnabled(false);
    connect(mine, &QRadioButton::toggled, from, &QWidget::setEnabled);
    connect(mine, &QRadioButton::toggled, to, &QWidget::setEnabled);
    QRadioButton* down = new QRadioButton(tr("Down"), dialog);
    QRadioButton* up = new QRadioButton(tr("Up"), dialog);
    down->setObjectName(QStringLiteral("rangeDown"));
    up->setObjectName(QStringLiteral("rangeUp"));
    QButtonGroup* directionGroup = new QButtonGroup(dialog);
    directionGroup->addButton(down);
    directionGroup->addButton(up);
    down->setChecked(true);
    QCheckBox* wrap = new QCheckBox(tr("Wrap around"), dialog);
    wrap->setObjectName(QStringLiteral("rangeWrap"));
    QPushButton* find = new QPushButton(tr("Find"), dialog);
    find->setObjectName(QStringLiteral("rangeFind"));
    find->setDefault(true);
    QPushButton* close = new QPushButton(tr("Close"), dialog);
    root->addWidget(nonAscii);
    root->addWidget(ascii);
    QHBoxLayout* mineRow = new QHBoxLayout;
    mineRow->addWidget(mine);
    mineRow->addWidget(from);
    mineRow->addWidget(new QLabel(QStringLiteral("-"), dialog));
    mineRow->addWidget(to);
    root->addLayout(mineRow);
    QHBoxLayout* dirRow = new QHBoxLayout;
    dirRow->addWidget(down);
    dirRow->addWidget(up);
    dirRow->addWidget(wrap);
    root->addLayout(dirRow);
    QHBoxLayout* buttons = new QHBoxLayout;
    buttons->addWidget(find);
    buttons->addWidget(close);
    root->addLayout(buttons);
    connect(close, &QPushButton::clicked, dialog, &QDialog::close);
    connect(find, &QPushButton::clicked, this, [this, nonAscii, ascii, from, to, down, wrap]() {
        ScintillaEditBase* e = currentEditor();
        if (!e) return;
        int lo = from->value(), hi = to->value();
        if (nonAscii->isChecked()) { lo = 128; hi = 255; }
        else if (ascii->isChecked()) { lo = 0; hi = 127; }
        if (!FindOps::findCharInRange(e, lo, hi, down->isChecked(), wrap->isChecked())) statusBar()->showMessage(tr("Find: Can't find the text"), 3000);
    });
    dialog->show();
}

void MainWindow::gotoLineColumn(int line, int column) {
    ScintillaEditBase* e = currentEditor();
    if (!e || line < 1) return;
    const intptr_t lines = e->send(SCI_GETLINECOUNT, 0, 0);
    const intptr_t target = std::min<intptr_t>(line - 1, lines - 1);
    const intptr_t start = e->send(SCI_POSITIONFROMLINE, static_cast<uintptr_t>(target), 0);
    const intptr_t end = e->send(SCI_GETLINEENDPOSITION, static_cast<uintptr_t>(target), 0);
    e->send(SCI_GOTOPOS, static_cast<uintptr_t>(std::min<intptr_t>(start + std::max(column, 1) - 1, end)), 0);
}

// Número de linhas: largura pelo maior número (dinâmica) ou fixa.
void MainWindow::setLineNumberWidthDynamic(bool dynamic) {
    lineNumDynamic_ = dynamic;
    for (int i = 0; i < tabs_->count(); ++i) {
        ScintillaEditBase* e = editorAt(i);
        if (!e || e->send(SCI_GETMARGINWIDTHN, 0, 0) == 0) continue;
        const std::string digits = std::to_string(e->send(SCI_GETLINECOUNT, 0, 0));
        const intptr_t width = dynamic ? e->send(SCI_TEXTWIDTH, STYLE_LINENUMBER,
                                                 reinterpret_cast<intptr_t>(("_" + digits).c_str())) + 6
                                       : 40;
        e->send(SCI_SETMARGINWIDTHN, 0, width);
    }
}

// Importar um plugin: copia o .so para a pasta de plugins do usuário (vale na próxima abertura).
void MainWindow::importPlugin() {
    const QString source = External::openFile(this, tr("Import Plugin"), QDir::homePath(), tr("Plugins (*.so)"));
    if (source.isEmpty()) return;
    const QString dir = QDir::homePath() + QStringLiteral("/.local/share/quill/plugins");
    QDir().mkpath(dir);
    const QString target = QDir(dir).filePath(QFileInfo(source).fileName());
    if (QFile::exists(target)) QFile::remove(target);
    if (!QFile::copy(source, target)) {
        QMessageBox::warning(this, tr("Quill"), tr("The plugin could not be copied."));
        return;
    }
    QMessageBox::information(this, tr("Quill"), tr("Plugin copied. Restart Quill to load it."));
}

// Menu de contexto do editor (botão direito).
// Procura no menu principal a ação de um menu (título do menu e texto do item, em inglês ou no idioma atual).
static QAction* findMenuAction(MainWindow* window, QMenuBar* bar, const QString& entry, const QString& item) {
    auto plain = [](QString t) { t.remove('&'); if (t.endsWith("...")) t.chop(3); return t.trimmed(); };
    std::function<QAction*(QMenu*)> search = [&](QMenu* menu) -> QAction* {
        for (QAction* a : menu->actions()) {
            if (a->menu()) {
                if (QAction* inner = search(a->menu())) return inner;
            } else if (plain(a->text()) == plain(item) || plain(a->text()) == plain(window->tr(item.toUtf8().constData()))) {
                return a;
            }
        }
        return nullptr;
    };
    for (QAction* top : bar->actions()) {
        if (!top->menu()) continue;
        const QString title = plain(top->text());
        if (title != plain(entry) && title != plain(window->tr(entry.toUtf8().constData()))) continue;
        if (QAction* found = search(top->menu())) return found;
    }
    return nullptr;
}

// Menu de contexto do editor: o contextMenu.xml do usuário (~/.config/quill), se houver; senão, o padrão.
QMenu* MainWindow::buildEditorMenu(ScintillaEditBase* e) {
    QMenu* menu = new QMenu(this);
    auto item = [menu, e](const QString& text, unsigned int message) {
        QAction* a = menu->addAction(text);
        QObject::connect(a, &QAction::triggered, menu, [e, message]() { e->send(message, 0, 0); });
    };
    QFile file(quillConfigDir() + QStringLiteral("/contextMenu.xml"));
    if (file.open(QIODevice::ReadOnly)) {
        QXmlStreamReader xml(&file);
        QMap<QString, QMenu*> folders;
        while (!xml.atEnd()) {
            xml.readNext();
            if (!xml.isStartElement() || xml.name() != QLatin1String("Item")) continue;
            const QXmlStreamAttributes attrs = xml.attributes();
            const QString folder = attrs.value(QLatin1String("FolderName")).toString();
            QMenu* target = menu;
            if (!folder.isEmpty()) {
                if (!folders.contains(folder)) folders[folder] = menu->addMenu(folder);
                target = folders[folder];
            }
            if (attrs.value(QLatin1String("id")) == QLatin1String("0")) {  // separador
                target->addSeparator();
                continue;
            }
            QAction* action = nullptr;
            if (attrs.hasAttribute(QLatin1String("MenuEntryName"))) {
                action = findMenuAction(this, menuBar(), attrs.value(QLatin1String("MenuEntryName")).toString(),
                                        attrs.value(QLatin1String("MenuItemName")).toString());
            } else if (attrs.hasAttribute(QLatin1String("PluginEntryName"))) {
                const QString pluginName = attrs.value(QLatin1String("PluginEntryName")).toString();
                const QString command = attrs.value(QLatin1String("PluginCommandItemName")).toString();
                if (pluginsMenu_) {
                    for (QAction* top : pluginsMenu_->actions()) {
                        if (!top->menu() || top->text().remove('&') != pluginName) continue;
                        for (QAction* a : top->menu()->actions()) if (a->text().remove('&') == command) action = a;
                    }
                }
            }
            if (action) target->addAction(action);
        }
        if (!menu->actions().isEmpty()) return menu;
        menu->clear();
    }
    item(tr("Undo"), SCI_UNDO);
    item(tr("Redo"), SCI_REDO);
    menu->addSeparator();
    item(tr("Cut"), SCI_CUT);
    item(tr("Copy"), SCI_COPY);
    item(tr("Paste"), SCI_PASTE);
    item(tr("Delete"), SCI_CLEAR);
    menu->addSeparator();
    item(tr("Select All"), SCI_SELECTALL);
    return menu;
}

void MainWindow::showEditorMenu(ScintillaEditBase* e, const QPoint& globalPos) {
    QMenu* menu = buildEditorMenu(e);
    menu->exec(globalPos);
    delete menu;
}

// Sessão: uma linha por arquivo aberto (só os que têm caminho).
bool MainWindow::saveSessionFile(const QString& path) { return writeSessionXml(path, QString()); }

// Texto para imprimir: com números de linha alinhados à direita, quando pedido.
QString MainWindow::printableText(const QString& text, bool lineNumbers) {
    if (!lineNumbers) return text;
    const QStringList lines = text.split(QLatin1Char('\n'));
    const int width = QString::number(lines.size()).size();
    QStringList numbered;
    for (int i = 0; i < lines.size(); ++i) {
        numbered << QStringLiteral("%1  %2").arg(i + 1, width).arg(lines.at(i));
    }
    return numbered.join(QLatin1Char('\n'));
}

// Caminhos de uma sessão: o formato do Quill (um por linha) ou a sessão XML do Notepad++ (elementos File).
// `valid` diz se o arquivo pôde ser lido.
QStringList MainWindow::sessionFilePaths(const QString& path, bool* valid) {
    QStringList paths;
    if (valid) *valid = false;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return paths;
    QXmlStreamReader xml(&file);
    while (!xml.atEnd()) {
        xml.readNext();
        if (xml.isStartElement() && xml.name().toString() == QLatin1String("File")) {
            paths << xml.attributes().value(QLatin1String("filename")).toString();
        }
    }
    if (xml.hasError()) {  // não é XML: lista de caminhos
        paths.clear();
        file.seek(0);
        while (!file.atEnd()) paths << QString::fromUtf8(file.readLine()).trimmed();
    }
    paths.removeAll(QString());
    if (valid) *valid = true;
    return paths;
}

bool MainWindow::loadSessionFile(const QString& path) {
    bool valid = false;
    const QStringList paths = sessionFilePaths(path, &valid);
    if (!valid) return false;
    // Atributos do session.xml (posição, seleção, linguagem) por arquivo, quando o arquivo é XML.
    QHash<QString, QXmlStreamAttributes> attrs;
    QFile file(path);
    if (file.open(QIODevice::ReadOnly)) {
        QXmlStreamReader xml(&file);
        while (!xml.atEnd()) {
            xml.readNext();
            if (xml.isStartElement() && xml.name().toString() == QLatin1String("File")) attrs.insert(xml.attributes().value(QLatin1String("filename")).toString(), xml.attributes());
        }
    }
    for (const QString& p : paths) {
        if (!QFileInfo::exists(p)) continue;  // arquivos que sumiram ficam de fora, sem aviso
        if (!openFile(p)) continue;
        ScintillaEditBase* e = currentEditor();
        if (!e || !attrs.contains(p)) continue;
        const QXmlStreamAttributes a = attrs.value(p);
        const QString lang = a.value(QLatin1String("lang")).toString();
        if (!lang.isEmpty() && docs_.count(e) && docs_[e].language != lang.toStdString()) {
            for (const LanguageDef& def : languageDefs()) {
                if (lang == QLatin1String(def.label)) { setLanguage(def.lexer, def.label); break; }
            }
        }
        e->send(SCI_SETSEL, static_cast<uintptr_t>(a.value(QLatin1String("startPos")).toLongLong()), a.value(QLatin1String("endPos")).toLongLong());
        e->send(SCI_SETFIRSTVISIBLELINE, static_cast<uintptr_t>(a.value(QLatin1String("firstVisibleLine")).toLongLong()), 0);
        applySessionTabState(e, a);
    }
    return true;
}

// Parameters.cpp (getSessionFromXmlTree): userReadOnly (getBoolAttribute) volta a somente leitura e tabColourId
// (intAttribute, padrão -1) volta a cor da aba. Usado pela sessão da saída e pelo Carregar sessão.
void MainWindow::applySessionTabState(ScintillaEditBase* e, const QXmlStreamAttributes& a) {
    if (!e) return;
    if (a.value(QLatin1String("userReadOnly")) == QLatin1String("yes")) e->send(SCI_SETREADONLY, 1, 0);
    // untitleTabRenamed (getBoolAttribute): documento sem arquivo volta com o nome dado à aba (o "filename" da sessão).
    const Document* d = documentFor(e);
    if (d && d->path.empty() && a.value(QLatin1String("untitleTabRenamed")) == QLatin1String("yes")) {
        const QString nome = a.value(QLatin1String("filename")).toString();
        if (!nome.isEmpty()) setUntitledName(indexOf(e), nome.toStdString());
    }
    bool corOk = false;
    const int cor = a.value(QLatin1String("tabColourId")).toInt(&corOk);
    if (corOk && cor >= 0 && cor <= 4) setTabColorId(indexOf(e), cor);
}

// Imprime o documento atual na impressora padrão, sem diálogo (-quickPrint).
bool MainWindow::printQuiet() {
    QPrinter printer;
    if (qEnvironmentVariableIsSet("QUILL_PRINT_PDF")) {  // sem impressora (testes e servidores): grava num PDF
        printer.setOutputFormat(QPrinter::PdfFormat);
        printer.setOutputFileName(QString::fromLocal8Bit(qgetenv("QUILL_PRINT_PDF")));
    }
    return printEditor(&printer, currentEditor());
}

void MainWindow::showPluginsList() {
    QStringList names;
    if (plugins_) {
        for (const PluginEntry& pe : plugins_->plugins()) names << QString::fromStdString(pe.name);
    }
    QMessageBox::information(this, tr("Plugins"),
                             names.isEmpty() ? tr("No plugins loaded.") : names.join(QLatin1Char('\n')));
}

// Texto marcado com um estilo (0: todos) para a área de transferência.
void MainWindow::copyMarkedText(int style) {
    ScintillaEditBase* e = currentEditor();
    if (!e) return;
    const std::string text = FindOps::markedText(e, style);
    if (!text.empty()) QGuiApplication::clipboard()->setText(QString::fromUtf8(text.c_str()));
}

bool MainWindow::reloadAt(int index) {
    ScintillaEditBase* e = editorAt(index);
    if (!e) return false;
    auto it = docs_.find(e);
    if (it == docs_.end() || it->second.dirty) return false;
    return reloadEditor(e);
}

// Início/Fim de seleção: a primeira chamada marca o início; a segunda seleciona até o cursor.
void MainWindow::beginEndSelect(bool columnMode) {
    ScintillaEditBase* e = currentEditor();
    if (!e) return;
    const intptr_t caret = e->send(SCI_GETCURRENTPOS, 0, 0);
    if (beginSelect_ < 0) {
        beginSelect_ = caret;
        return;
    }
    const intptr_t anchor = beginSelect_;
    beginSelect_ = -1;
    if (columnMode) {
        e->send(SCI_SETSELECTIONMODE, SC_SEL_RECTANGLE, 0);
        e->send(SCI_SETRECTANGULARSELECTIONANCHOR, static_cast<uintptr_t>(anchor), 0);
        e->send(SCI_SETRECTANGULARSELECTIONCARET, static_cast<uintptr_t>(caret), 0);
    } else {
        e->send(SCI_SETSEL, static_cast<uintptr_t>(anchor), caret);
    }
    updateStatus();
}

namespace {

// Marcadores de comentário por lexer do Lexilla. Linguagem fora da tabela não tem comentário.
struct CommentTokens {
    const char* line;   // comentário de linha, com o espaço depois ("" se não há)
    const char* open;   // comentário de bloco: abertura
    const char* close;  // comentário de bloco: fechamento
};

// Comentários da linguagem pelo langs.model.xml (commentLine, commentStart, commentEnd); a tabela abaixo cobre o resto.
CommentTokens commentTokensFor(const std::string& lexer, const std::string& label = std::string()) {
    static std::map<std::string, std::array<std::string, 3>> cache;
    for (const std::string& key : {LangKeywords::nameForLabel(label), lexer}) {
        if (key.empty()) continue;
        auto it = cache.find(key);
        if (it == cache.end()) {
            std::array<std::string, 3> t = {LangKeywords::words(key, "@commentLine"), LangKeywords::words(key, "@commentStart"), LangKeywords::words(key, "@commentEnd")};
            if (!t[0].empty()) t[0] += ' ';
            if (!t[1].empty()) t[1] += ' ';
            if (!t[2].empty()) t[2] = " " + t[2];
            it = cache.emplace(key, t).first;
        }
        if (!it->second[0].empty() || !it->second[1].empty()) return {it->second[0].c_str(), it->second[1].c_str(), it->second[2].c_str()};
    }
    if (lexer == "cpp" || lexer == "cppnocase") return {"// ", "/* ", " */"};
    if (lexer == "css") return {"", "/* ", " */"};
    if (lexer == "hypertext" || lexer == "xml") return {"", "<!-- ", " -->"};
    if (lexer == "lua" || lexer == "sql" || lexer == "vhdl" || lexer == "ada") return {"-- ", "", ""};
    if (lexer == "lisp" || lexer == "asm" || lexer == "au3") return {"; ", "", ""};
    if (lexer == "vb") return {"' ", "", ""};
    if (lexer == "batch") return {"REM ", "", ""};
    if (lexer == "python" || lexer == "bash" || lexer == "perl" || lexer == "ruby" || lexer == "props" ||
        lexer == "makefile" || lexer == "cmake" || lexer == "powershell" || lexer == "yaml" || lexer == "r" ||
        lexer == "toml") {
        return {"# ", "", ""};
    }
    return {"", "", ""};
}

std::string lexerNameOf(ScintillaEditBase* e) {
    char buf[64] = {0};
    e->send(SCI_GETLEXERLANGUAGE, 0, reinterpret_cast<intptr_t>(buf));
    return buf;
}

}  // namespace

// Comentário de linha em cada linha da seleção (ou na linha do cursor). Desfaz com a mesma ação.
void MainWindow::toggleLineComment() {
    ScintillaEditBase* e = currentEditor();
    if (!e) return;
    const CommentTokens t = commentTokensFor(lexerNameOf(e), docs_.count(e) ? docs_[e].language : std::string());
    if (t.line[0] == '\0') return;
    const std::string bare = std::string(t.line).substr(0, std::string(t.line).size() - 1);
    const intptr_t first = e->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(e->send(SCI_GETSELECTIONSTART, 0, 0)), 0);
    const intptr_t last = e->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(e->send(SCI_GETSELECTIONEND, 0, 0)), 0);
    const int index = indexOf(e);
    bool allCommented = true;
    bool any = false;
    for (intptr_t line = first; line <= last; ++line) {
        const std::string text = textBetweenAt(index, e->send(SCI_POSITIONFROMLINE, static_cast<uintptr_t>(line), 0),
                                               e->send(SCI_GETLINEENDPOSITION, static_cast<uintptr_t>(line), 0));
        const size_t p = text.find_first_not_of(" \t");
        if (p == std::string::npos) continue;  // linha em branco não decide
        any = true;
        if (text.compare(p, bare.size(), bare) != 0) { allCommented = false; break; }
    }
    commentLines(!(any && allCommented));
}

void MainWindow::commentLines(bool comment) {
    ScintillaEditBase* e = currentEditor();
    if (!e) return;
    const CommentTokens t = commentTokensFor(lexerNameOf(e), docs_.count(e) ? docs_[e].language : std::string());
    if (t.line[0] == '\0') return;
    const std::string token = t.line;                             // "// "
    const std::string bare = token.substr(0, token.size() - 1);  // "//"
    const int index = indexOf(e);
    const intptr_t s = e->send(SCI_GETSELECTIONSTART, 0, 0);
    const intptr_t en = e->send(SCI_GETSELECTIONEND, 0, 0);
    const intptr_t first = e->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(s), 0);
    const intptr_t last = e->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(en), 0);
    e->send(SCI_BEGINUNDOACTION, 0, 0);
    // De trás para a frente: inserir ou apagar numa linha não muda a posição das anteriores.
    for (intptr_t line = last; line >= first; --line) {
        const intptr_t start = e->send(SCI_POSITIONFROMLINE, static_cast<uintptr_t>(line), 0);
        if (comment) {
            e->send(SCI_INSERTTEXT, static_cast<uintptr_t>(start), reinterpret_cast<intptr_t>(token.c_str()));
            continue;
        }
        const intptr_t end = e->send(SCI_GETLINEENDPOSITION, static_cast<uintptr_t>(line), 0);
        const std::string text = textBetweenAt(index, start, end);
        const size_t p = text.find_first_not_of(" \t");
        if (p == std::string::npos || text.compare(p, bare.size(), bare) != 0) continue;
        size_t len = bare.size();
        if (p + len < text.size() && text[p + len] == ' ') ++len;
        e->send(SCI_DELETERANGE, static_cast<uintptr_t>(start + static_cast<intptr_t>(p)), static_cast<intptr_t>(len));
    }
    e->send(SCI_ENDUNDOACTION, 0, 0);
    updateStatus();
}

// Comentário de bloco em volta da seleção. Só desfaz se a seleção começa e termina com os marcadores.
// Editar > Definir comentário de bloco: abertura e fechamento para a linguagem do documento.
void MainWindow::setBlockComment() {
    ScintillaEditBase* e = currentEditor();
    if (!e) return;
    const std::string lexer = lexerNameOf(e);
    const CommentTokens current = commentTokensFor(lexer, docs_.count(e) ? docs_[e].language : std::string());
    bool ok = false;
    const QString open = QInputDialog::getText(this, tr("Block Comment"), tr("Block comment start:"),
                                               QLineEdit::Normal, QString::fromUtf8(current.open), &ok);
    if (!ok) return;
    const QString close = QInputDialog::getText(this, tr("Block Comment"), tr("Block comment end:"),
                                                QLineEdit::Normal, QString::fromUtf8(current.close), &ok);
    if (!ok) return;
    customComment_[lexer] = open.toStdString() + "\n" + close.toStdString();
}

void MainWindow::commentStream(bool comment) {
    ScintillaEditBase* e = currentEditor();
    if (!e) return;
    const std::string lexer = lexerNameOf(e);
    CommentTokens t = commentTokensFor(lexer, docs_.count(e) ? docs_[e].language : std::string());
    // Comentário de bloco definido pelo usuário: "abertura\nfechamento".
    std::string custom[2];
    if (const auto found = customComment_.find(lexer); found != customComment_.end()) {
        const size_t split = found->second.find('\n');
        custom[0] = found->second.substr(0, split);
        custom[1] = split == std::string::npos ? std::string() : found->second.substr(split + 1);
        t.open = custom[0].c_str();
        t.close = custom[1].c_str();
    }
    if (t.open[0] == '\0') return;
    const intptr_t s = e->send(SCI_GETSELECTIONSTART, 0, 0);
    const intptr_t en = e->send(SCI_GETSELECTIONEND, 0, 0);
    if (s == en) return;
    const std::string open = t.open;
    const std::string close = t.close;
    if (comment) {
        e->send(SCI_BEGINUNDOACTION, 0, 0);
        e->send(SCI_INSERTTEXT, static_cast<uintptr_t>(en), reinterpret_cast<intptr_t>(close.c_str()));
        e->send(SCI_INSERTTEXT, static_cast<uintptr_t>(s), reinterpret_cast<intptr_t>(open.c_str()));
        e->send(SCI_ENDUNDOACTION, 0, 0);
    } else {
        const std::string text = textBetweenAt(indexOf(e), s, en);
        const bool hasOpen = text.compare(0, open.size(), open) == 0;
        const bool hasClose = text.size() >= open.size() + close.size() &&
                              text.compare(text.size() - close.size(), close.size(), close) == 0;
        if (!hasOpen || !hasClose) return;
        e->send(SCI_BEGINUNDOACTION, 0, 0);
        e->send(SCI_DELETERANGE, static_cast<uintptr_t>(en - static_cast<intptr_t>(close.size())),
                static_cast<intptr_t>(close.size()));
        e->send(SCI_DELETERANGE, static_cast<uintptr_t>(s), static_cast<intptr_t>(open.size()));
        e->send(SCI_ENDUNDOACTION, 0, 0);
    }
    updateStatus();
}

// Linhas marcadas (bookmarks): copiar, recortar e apagar.
void MainWindow::copyBookmarkedLines(bool alsoDelete) {
    ScintillaEditBase* e = currentEditor();
    if (!e) return;
    const std::string text = FindOps::bookmarkedLines(e, true);
    if (text.empty()) return;
    QGuiApplication::clipboard()->setText(QString::fromUtf8(text.c_str()));
    if (alsoDelete) FindOps::deleteBookmarkedLines(e, true);
    updateStatus();
}

void MainWindow::deleteLinesByBookmark(bool marked) {
    if (ScintillaEditBase* e = currentEditor()) FindOps::deleteBookmarkedLines(e, marked);
    updateStatus();
}

bool MainWindow::reloadEditor(ScintillaEditBase* e) {
    auto it = docs_.find(e);
    if (it == docs_.end() || it->second.path.empty()) return false;
    if (it->second.dirty) {
        const auto answer = QMessageBox::question(this, tr("Quill"),
            tr("The file has unsaved changes. Discard them and reload?"));
        if (answer != QMessageBox::Yes) return false;
    }
    const int index = indexOf(e);
    if (index >= 0) notifyPlugins(NPPN_FILEBEFORELOAD, static_cast<uintptr_t>(index));
    TextFile file;
    std::string error;
    if (!readTextFile(it->second.path, file, error)) {
        QMessageBox::warning(this, tr("Quill"), QString::fromStdString(error));
        return false;
    }
    it->second.format = file;
    e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>(file.utf8.c_str()));
    clearChangeHistory(e);
    e->send(SCI_EMPTYUNDOBUFFER, 0, 0);
    e->send(SCI_SETEOLMODE, file.eol == Eol::Crlf ? SC_EOL_CRLF : file.eol == Eol::Cr ? SC_EOL_CR : SC_EOL_LF, 0);
    e->send(SCI_SETSAVEPOINT, 0, 0);
    updateTab(e);
    updateStatus();
    return true;
}

// Notepad++ (buf2Clipboard em Common.cpp): cada nome vai seguido de fim de linha, também o último; documento sem arquivo
// entra com o nome do buffer ("new 1"), como em "Copiar caminho do arquivo atual". Nada para copiar: a área não muda.
// Notepad++ (NppCommands.cpp IDM_DOCLIST_FILESCLOSE / IDM_DOCLIST_FILESCLOSEOTHERS): agem sobre os itens SELECIONADOS na lista de documentos;
// Fechar fecha esses; Fechar os outros fecha todos os que NÃO estão selecionados. Sem seleção na lista, nada acontece.
void MainWindow::closeDocListSelection(bool others) {
    if (!docListWidget_) return;
    QSet<int> chosen;
    for (QListWidgetItem* item : docListWidget_->selectedItems()) chosen.insert(docListWidget_->row(item));
    if (chosen.isEmpty()) return;
    QList<int> rows;  // de baixo para cima: fechar uma aba não muda o número das anteriores
    for (int i = tabs_->count() - 1; i >= 0; --i) if (chosen.contains(i) != others) rows.append(i);
    for (int row : rows) closeTab(row);
}

// onlySelectedInList (IDM_DOCLIST_COPYNAMES / COPYPATHS): só os documentos selecionados na lista de documentos, na ordem das abas.
void MainWindow::copyDocumentNames(bool fullPaths, bool onlySelectedInList) {
    QStringList items;
    QSet<int> chosen;
    if (onlySelectedInList) {
        if (!docListWidget_) return;
        for (QListWidgetItem* it : docListWidget_->selectedItems()) chosen.insert(docListWidget_->row(it));
        if (chosen.isEmpty()) return;
    }
    for (int i = 0; i < tabs_->count(); ++i) {
        if (onlySelectedInList && !chosen.contains(i)) continue;
        ScintillaEditBase* e = qobject_cast<ScintillaEditBase*>(tabs_->widget(i));
        const Document* d = documentFor(e);
        if (!d) continue;
        if (d->path.empty()) {
            items << tr("new %1").arg(d->untitled);
        } else {
            items << (fullPaths ? QString::fromStdString(d->path) : QFileInfo(QString::fromStdString(d->path)).fileName());
        }
    }
    if (items.isEmpty()) return;
    QGuiApplication::clipboard()->setText(items.join("\n") + QLatin1Char('\n'));
}

void MainWindow::createExtraMenus() {
    // ---- Arquivo
    if (QMenu* file = findMenu(tr("File"))) {
        auto add = [file](const QString& text, auto slot, const QKeySequence& key = QKeySequence()) {
            QAction* a = new QAction(text, file);
            a->setShortcut(key);
            QObject::connect(a, &QAction::triggered, file, slot);
            file->addAction(a);
            return a;
        };
        add(tr("Close All But Current"), [this]() {
            ScintillaEditBase* cur = currentEditor();
            for (int i = tabs_->count() - 1; i >= 0; --i) {
                if (tabs_->widget(i) != cur) closeTab(i);
            }
        });
        add(tr("Close All to the Left"), [this]() {
            const int cur = tabs_->currentIndex();
            for (int i = cur - 1; i >= 0; --i) closeTab(i);
        });
        add(tr("Close All to the Right"), [this]() {
            for (int i = tabs_->count() - 1; i > tabs_->currentIndex(); --i) closeTab(i);
        });
        add(tr("Close All Unchanged"), [this]() {
            for (int i = tabs_->count() - 1; i >= 0; --i) {
                ScintillaEditBase* e = qobject_cast<ScintillaEditBase*>(tabs_->widget(i));
                const Document* d = documentFor(e);
                if (d && !d->dirty) closeTab(i);
            }
        });
        file->addSeparator();
        add(tr("Save All"), [this]() {
            if (Prefs::flag("saveAllConfirm") &&
                QMessageBox::question(this, tr("Save All"), tr("Save all modified documents?")) != QMessageBox::Yes) return;
            for (int i = 0; i < tabs_->count(); ++i) {
                ScintillaEditBase* e = qobject_cast<ScintillaEditBase*>(tabs_->widget(i));
                const Document* d = documentFor(e);
                if (!d || !d->dirty) continue;
                tabs_->setCurrentIndex(i);
                if (d->path.empty()) saveCurrentAs(); else saveCurrent();
            }
        }, QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_L));
        add(tr("Save a Copy As..."), [this]() {
            ScintillaEditBase* e = currentEditor();
            if (!e) return;
            const QString path = External::saveFile(this, tr("Save a Copy As"));
            if (!path.isEmpty()) writeCopy(e, QFileInfo(path).absoluteFilePath().toStdString());
        });
        add(tr("Reload from Disk"), [this]() {
            if (ScintillaEditBase* e = currentEditor()) reloadEditor(e);
        });
        add(tr("Rename..."), [this]() {
            ScintillaEditBase* e = currentEditor();
            const Document* d = documentFor(e);
            if (!d || d->path.empty()) return;
            const QString newName = External::saveFile(this, tr("Rename"), QString::fromStdString(d->path));
            renameCurrentFile(newName);  // vazio: o usuário cancelou
        });
        add(tr("Delete (Move to Trash)"), [this]() { deleteCurrentFile(); });
        add(tr("Save Session As..."), [this]() {
            QString path = External::saveFile(this, tr("Save Session As"), QString(), tr("Session (*.%1)").arg(QSettings("Quill", "Quill").value("sessionExt", "xml").toString()));
            if (!path.isEmpty() && QFileInfo(path).suffix().isEmpty()) path += "." + QSettings("Quill", "Quill").value("sessionExt", "xml").toString();
            if (!path.isEmpty()) saveSessionFile(path);
        });
        add(tr("Load Session..."), [this]() {
            const QString path = External::openFile(this, tr("Load Session"));
            if (!path.isEmpty()) loadSessionFile(path);
        });
        add(tr("Open Folder as Workspace"), [this]() {
            const QString dir = External::openDirectory(this, tr("Open Folder as Workspace"));
            if (!dir.isEmpty()) openFolderAsWorkspace(dir);
        });
        add(tr("Containing Folder as Workspace"), [this]() {
            openFolderAsWorkspace(QString::fromStdString(documentDirectoryAt(tabs_->currentIndex())));
        });
        add(tr("Pin Tab"), [this]() { togglePinAt(tabs_->currentIndex()); });
        add(tr("Close All But Pinned"), [this]() { closeAllButPinned(); });
        add(tr("Restore Last Closed File"), [this]() {
            if (closedPaths_.empty()) return;
            const std::string path = closedPaths_.back();
            closedPaths_.pop_back();
            openFile(QString::fromStdString(path));
        });
        add(tr("Restore Session from Backup"), [this]() { restoreBackups(); });
        QMenu* viewIn = file->addMenu(tr("View Current File in"));
        QAction* firefox = viewIn->addAction(tr("Firefox"));
        connect(firefox, &QAction::triggered, this, [this]() { openInBrowser({QStringLiteral("firefox")}); });
        QAction* chrome = viewIn->addAction(tr("Chrome"));
        connect(chrome, &QAction::triggered, this, [this]() {
            openInBrowser({QStringLiteral("google-chrome"), QStringLiteral("google-chrome-stable"),
                           QStringLiteral("chromium"), QStringLiteral("chromium-browser")});
        });
        QAction* defaultBrowser = viewIn->addAction(tr("Default Browser"));  // no lugar do Internet Explorer do Windows
        connect(defaultBrowser, &QAction::triggered, this, [this]() {
            openInBrowser({QStringLiteral("sensible-browser"), QStringLiteral("x-www-browser"), QStringLiteral("www-browser"), QStringLiteral("xdg-open")});
        });
        QAction* edge = viewIn->addAction(tr("Edge"));
        connect(edge, &QAction::triggered, this, [this]() {
            openInBrowser({QStringLiteral("microsoft-edge"), QStringLiteral("microsoft-edge-stable")});
        });
        file->addSeparator();
        add(tr("Open in Default Viewer"), [this]() {
            const Document* d = documentFor(currentEditor());
            if (d && !d->path.empty()) External::openUrl(QUrl::fromLocalFile(QString::fromStdString(d->path)));
        });
        add(tr("Open Containing Folder"), [this]() {
            const Document* d = documentFor(currentEditor());
            if (d && !d->path.empty()) {
                External::openUrl(QUrl::fromLocalFile(QFileInfo(QString::fromStdString(d->path)).absolutePath()));
            }
        });
        add(tr("Print Now"), [this]() { printNow(); });
        add(tr("Print..."), [this]() {
            ScintillaEditBase* e = currentEditor();
            if (!e) return;
            QPrinter printer;
            if (qEnvironmentVariableIsSet("QUILL_PRINT_PDF")) {  // sem impressora (testes e servidores): sem diálogo, grava num PDF
                printer.setOutputFormat(QPrinter::PdfFormat);
                printer.setOutputFileName(QString::fromLocal8Bit(qgetenv("QUILL_PRINT_PDF")));
                printEditor(&printer, e);
                return;
            }
            QPrintDialog dialog(&printer, this);
            if (dialog.exec() != QDialog::Accepted) return;
            printEditor(&printer, e);
        });
    }

    // ---- Editar
    if (QMenu* edit = findMenu(tr("Edit"))) {
        auto add = [edit](const QString& text, auto slot) {
            QAction* a = new QAction(text, edit);
            QObject::connect(a, &QAction::triggered, edit, slot);
            edit->addAction(a);
            return a;
        };
        auto selected = [this]() -> std::string {
            ScintillaEditBase* e = currentEditor();
            if (!e) return {};
            const intptr_t s = e->send(SCI_GETSELECTIONSTART, 0, 0);
            const intptr_t t = e->send(SCI_GETSELECTIONEND, 0, 0);
            if (s == t) return {};
            std::string buf(static_cast<size_t>(t - s) + 1, '\0');
            e->send(SCI_GETSELTEXT, 0, reinterpret_cast<intptr_t>(buf.data()));
            buf.resize(static_cast<size_t>(t - s));
            return buf;
        };
        add(tr("Copy All File Names"), [this]() { copyDocumentNames(false); });
        add(tr("Copy All File Paths"), [this]() { copyDocumentNames(true); });
        add(tr("Copy Link"), [this]() {
            ScintillaEditBase* e = currentEditor();
            if (!e) return;
            const intptr_t pos = e->send(SCI_GETCURRENTPOS, 0, 0);
            const intptr_t line = e->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(pos), 0);
            const std::string text = documentText(e);
            const intptr_t start = e->send(SCI_POSITIONFROMLINE, static_cast<uintptr_t>(line), 0);
            const intptr_t end = e->send(SCI_GETLINEENDPOSITION, static_cast<uintptr_t>(line), 0);
            const std::string lineText = text.substr(static_cast<size_t>(start), static_cast<size_t>(end - start));
            for (const char* prefix : {"https://", "http://"}) {
                size_t at = lineText.find(prefix);
                while (at != std::string::npos) {
                    size_t stop = at;
                    while (stop < lineText.size() && !std::isspace(static_cast<unsigned char>(lineText[stop]))) ++stop;
                    const intptr_t abs = start + static_cast<intptr_t>(at);
                    if (pos >= abs && pos <= start + static_cast<intptr_t>(stop)) {
                        QGuiApplication::clipboard()->setText(QString::fromStdString(lineText.substr(at, stop - at)));
                        return;
                    }
                    at = lineText.find(prefix, at + 1);
                }
            }
        });
        add(tr("Open Selected File to Edit"), [this, selected]() {
            const std::string path = selected();
            if (!path.empty() && QFileInfo::exists(QString::fromStdString(path))) openFile(QString::fromStdString(path));
        });
        add(tr("Open Selected File's Folder"), [selected]() {
            const std::string path = selected();
            if (!path.empty()) {
                External::openUrl(QUrl::fromLocalFile(QFileInfo(QString::fromStdString(path)).absolutePath()));
            }
        });
        add(tr("Search on Internet"), [this]() {
            ScintillaEditBase* e = currentEditor();
            if (!e || e->send(SCI_GETSELECTIONS, 0, 0) != 1) return;  // várias seleções ou coluna: nada (NppCommands.cpp)
            intptr_t s = e->send(SCI_GETSELECTIONSTART, 0, 0), t = e->send(SCI_GETSELECTIONEND, 0, 0);
            if (s == t) {  // sem seleção: a palavra sob o cursor ($(CURRENT_WORD))
                s = e->send(SCI_WORDSTARTPOSITION, static_cast<uintptr_t>(s), 1);
                t = e->send(SCI_WORDENDPOSITION, static_cast<uintptr_t>(t), 1);
            }
            std::string text;
            if (t > s) {
                std::string buf(static_cast<size_t>(t - s) + 1, '\0');
                Sci_TextRangeFull range{};
                range.chrg.cpMin = static_cast<decltype(range.chrg.cpMin)>(s);
                range.chrg.cpMax = static_cast<decltype(range.chrg.cpMax)>(t);
                range.lpstrText = buf.data();
                e->send(SCI_GETTEXTRANGEFULL, 0, reinterpret_cast<intptr_t>(&range));
                text = buf.substr(0, static_cast<size_t>(t - s));
            }
            QString address = searchEngineTemplate();
            address.replace("$(CURRENT_WORD)", QString::fromUtf8(QUrl::toPercentEncoding(QString::fromStdString(text))));
            External::openUrl(QUrl::fromUserInput(address));
        });
        // Notepad++ (NppCommands.cpp, IDM_EDIT_TRIMALL): doTrim(lineBoth) e depois eol2ws(): corta as duas pontas de cada
        // linha e troca os fins de linha por espaço.
        add(tr("Trim All Spaces"), [this]() {
            ScintillaEditBase* e = currentEditor();
            if (!e) return;
            e->send(SCI_BEGINUNDOACTION, 0, 0);
            EditOps::transformLines(e, [](std::vector<std::string> l) { return trimBoth(std::move(l)); });
            triggerAction(tr("EOL to Space"));
            e->send(SCI_ENDUNDOACTION, 0, 0);
        });
        add(tr("EOL to Space"), [this]() {
            ScintillaEditBase* e = currentEditor();
            if (!e) return;
            std::string text = documentText(e);
            std::string out;
            for (char c : text) {
                if (c == '\r' || c == '\n') {
                    if (out.empty() || out.back() != ' ') out.push_back(' ');
                } else {
                    out.push_back(c);
                }
            }
            e->send(SCI_SETTARGETRANGE, 0, e->send(SCI_GETLENGTH, 0, 0));
            e->send(SCI_BEGINUNDOACTION, 0, 0);
            e->send(SCI_REPLACETARGET, static_cast<uintptr_t>(out.size()), reinterpret_cast<intptr_t>(out.c_str()));
            e->send(SCI_ENDUNDOACTION, 0, 0);
        });
        add(tr("Transpose Line"), [this]() {
            if (ScintillaEditBase* e = currentEditor()) e->send(SCI_LINETRANSPOSE, 0, 0);
        });
        add(tr("Blank Line Above Current"), [this]() {
            ScintillaEditBase* e = currentEditor();
            if (!e) return;
            const intptr_t line = e->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(e->send(SCI_GETCURRENTPOS, 0, 0)), 0);
            const intptr_t start = e->send(SCI_POSITIONFROMLINE, static_cast<uintptr_t>(line), 0);
            e->send(SCI_INSERTTEXT, static_cast<uintptr_t>(start), reinterpret_cast<intptr_t>("\n"));
        });
        add(tr("Blank Line Below Current"), [this]() {
            ScintillaEditBase* e = currentEditor();
            if (!e) return;
            const intptr_t line = e->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(e->send(SCI_GETCURRENTPOS, 0, 0)), 0);
            const intptr_t end = e->send(SCI_GETLINEENDPOSITION, static_cast<uintptr_t>(line), 0);
            e->send(SCI_INSERTTEXT, static_cast<uintptr_t>(end), reinterpret_cast<intptr_t>("\n"));
        });
        add(tr("System Read-Only Toggle"), [this]() {
            const Document* d = documentFor(currentEditor());
            if (!d || d->path.empty()) return;
            QFile f(QString::fromStdString(d->path));
            QFile::Permissions p = f.permissions();
            // Notepad++ (IDM_EDIT_TOGGLESYSTEMREADONLY): inverte o atributo do arquivo e o buffer passa a valer como só de leitura
            // (setFileReadOnly), então o texto também deixa de ser editável.
            const bool viraSoLeitura = (p & QFile::WriteOwner) != 0;  // WriteUser vem de access(W_OK): para o root é sempre verdadeiro
            // No Unix o Qt devolve e lê o bit de escrita do dono como WriteOwner e WriteUser juntos: limpar só um deixa o arquivo gravável.
            p.setFlag(QFile::WriteUser, !viraSoLeitura);
            p.setFlag(QFile::WriteOwner, !viraSoLeitura);
            if (!f.setPermissions(p)) return;
            if (ScintillaEditBase* e = currentEditor()) e->send(SCI_SETREADONLY, viraSoLeitura ? 1 : 0, 0);
            updateStatus();
        });
        add(tr("Set All Documents Read-Only"), [this]() {
            for (int i = 0; i < tabs_->count(); ++i) {
                if (auto* e = qobject_cast<ScintillaEditBase*>(tabs_->widget(i))) e->send(SCI_SETREADONLY, 1, 0);
            }
            updateStatus();
        });
        add(tr("Clear All Documents Read-Only"), [this]() {
            for (int i = 0; i < tabs_->count(); ++i) {
                if (auto* e = qobject_cast<ScintillaEditBase*>(tabs_->widget(i))) e->send(SCI_SETREADONLY, 0, 0);
            }
            updateStatus();
        });
        // Como o original (ScintillaEditView::changeTextDirection, que liga WS_EX_LAYOUTRTL), a janela
        // de edição inteira é espelhada: margens, barra de rolagem e alinhamento mudam de lado. O
        // SCI_SETBIDIRECTIONAL do Scintilla só vale onde há suporte, então não basta por si.
        add(tr("Left to Right"), [this]() {
            if (ScintillaEditBase* e = currentEditor()) {
                e->setLayoutDirection(Qt::LeftToRight);
                e->send(SCI_SETBIDIRECTIONAL, SC_BIDIRECTIONAL_L2R, 0);
                e->update();
            }
        });
        add(tr("Right to Left"), [this]() {
            if (ScintillaEditBase* e = currentEditor()) {
                e->setLayoutDirection(Qt::RightToLeft);
                e->send(SCI_SETBIDIRECTIONAL, SC_BIDIRECTIONAL_R2L, 0);
                e->update();
            }
        });
    }

    // ---- Janela (lista de documentos)
    QMenu* window = addTopMenu(menuBar(), "&Window");
    auto add = [window](const QString& text, auto slot) {
        QAction* a = new QAction(text, window);
        QObject::connect(a, &QAction::triggered, window, slot);
        window->addAction(a);
        return a;
    };
    // IDM_WINDOW_COPY_NAME / IDM_WINDOW_COPY_PATH (WindowsDlg.cpp, putItemsToClipboard -> buf2Clipboard em Common.cpp): copiam os
    // itens escolhidos, um por linha e com fim de linha também no último; sem lista aberta, o item é o documento atual (que vem
    // escolhido ao abrir a janela). Documento sem arquivo entra com o nome "new N" (getFileName/getFullPathName do Buffer).
    auto copyCurrentName = [this](bool fullPath) {
        const Document* d = documentFor(currentEditor());
        if (!d) return;
        QString item = d->path.empty() ? tr("new %1").arg(d->untitled)
                                       : (fullPath ? QString::fromStdString(d->path) : QFileInfo(QString::fromStdString(d->path)).fileName());
        QGuiApplication::clipboard()->setText(item + QLatin1Char('\n'));
    };
    add(tr("Copy Current File Name"), [copyCurrentName]() { copyCurrentName(false); });
    add(tr("Copy Current File Path"), [copyCurrentName]() { copyCurrentName(true); });
    window->addSeparator();
    add(tr("Windows..."), [this]() { showWindowsDialog(); });
    QMenu* sortMenu = window->addMenu(tr("Sort By"));
    struct SortItem { const char* text; int key; bool asc; };
    for (const SortItem& item : {SortItem{"Name A to Z", 0, true}, SortItem{"Name Z to A", 0, false}, SortItem{"Path A to Z", 1, true}, SortItem{"Path Z to A", 1, false},
                                 SortItem{"Type A to Z", 2, true}, SortItem{"Type Z to A", 2, false}, SortItem{"Content Length Ascending", 3, true},
                                 SortItem{"Content Length Descending", 3, false}, SortItem{"Modified Time Ascending", 4, true}, SortItem{"Modified Time Descending", 4, false}}) {
        QAction* a = sortMenu->addAction(tr(item.text));
        connect(a, &QAction::triggered, this, [this, item]() { sortTabs(item.key, item.asc); });
    }
    QAction* charPanel = window->addAction(tr("Character Panel"));
    charPanel->setCheckable(true);
    connect(charPanel, &QAction::toggled, this, [this](bool on) { charDock_->setVisible(on); });
    window->addSeparator();
    add(tr("Document List: Copy Selected Names"), [this]() { copyDocumentNames(false, true); });
    add(tr("Document List: Copy Selected Paths"), [this]() { copyDocumentNames(true, true); });
    add(tr("Document List: Close"), [this]() { closeDocListSelection(false); });
    add(tr("Document List: Close Others"), [this]() { closeDocListSelection(true); });
}

// Renomeia o arquivo do documento atual (nome vazio: cancelado). Avisa os plugins em cada etapa.
bool MainWindow::renameCurrentFile(const QString& newName) {
    ScintillaEditBase* e = currentEditor();
    const Document* d = documentFor(e);
    if (!d || d->path.empty()) return false;
    const int index = indexOf(e);
    if (newName.isEmpty()) {
        notifyPlugins(NPPN_FILERENAMECANCEL, static_cast<uintptr_t>(index));
        return false;
    }
    notifyPlugins(NPPN_FILEBEFORERENAME, static_cast<uintptr_t>(index));
    if (!QFile::rename(QString::fromStdString(d->path), newName)) return false;
    docs_[e].path = QFileInfo(newName).absoluteFilePath().toStdString();
    updateTab(e);
    notifyPlugins(NPPN_FILERENAMED, static_cast<uintptr_t>(index));
    return true;
}

// Move o arquivo do documento atual para a lixeira e fecha a aba.
bool MainWindow::deleteCurrentFile() {
    ScintillaEditBase* e = currentEditor();
    const Document* d = documentFor(e);
    if (!d || d->path.empty()) return false;
    const auto index = static_cast<uintptr_t>(indexOf(e));
    notifyPlugins(NPPN_FILEBEFOREDELETE, index);
    if (QFile::moveToTrash(QString::fromStdString(d->path))) {
        docs_[e].path.clear();
        docs_[e].dirty = false;
        e->send(SCI_SETSAVEPOINT, 0, 0);
        closeTab(tabs_->currentIndex());
        notifyPlugins(NPPN_FILEDELETED, index);
        return true;
    }
    notifyPlugins(NPPN_FILEDELETEFAILED, index);
    return false;
}

// Idioma da interface (Preferências): grava a escolha e avisa os plugins; vale ao reiniciar.
void MainWindow::setInterfaceLanguage(const QString& value) {
    if (value.isEmpty()) QSettings("Quill", "Quill").remove("uiLanguage");
    else QSettings("Quill", "Quill").setValue("uiLanguage", value);
    notifyPlugins(NPPN_NATIVELANGCHANGED);
}

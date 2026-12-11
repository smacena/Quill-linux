// Janela principal do Quill para Linux: abas, menus e barra de status.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include "MainWindow.h"
#include "ExternalOpen.h"
#include "Accessibility.h"
#include "Translations.h"
#include <algorithm>
#include <limits>
#include <QApplication>
#include <QDebug>
#include <QPainter>
#include "WrapTabBar.h"
#include <QToolTip>
#include <QCursor>
#include <QSplitter>
#include <QTabWidget>
#include "Preferences.h"
#include "Apis.h"
#include "ExternalLexers.h"
#include "LangKeywords.h"
#include "PluginsAdmin.h"
#include <set>

#include <QAction>
#include <QCloseEvent>
#include <QFileDialog>
#include <QDesktopServices>
#include <QDateTime>
#include <QFileInfo>
#include <QUrl>
#include <QFontDatabase>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QStatusBar>
#include <QStorageInfo>
#include <QSystemTrayIcon>
#include <QSettings>
#include <QTabBar>
#include <QTabWidget>

#include <cstdlib>
#include <QDir>

#include "Encodings.h"
#include "Languages.h"
#include "PluginManager.h"
#include "Themes.h"
#include "PluginInterface.h"
#include "ILexer.h"
#include "Lexilla.h"

#include <cctype>
#include "EditOps.h"
#include "FindDialog.h"
#include <QInputDialog>
#include "ScintillaEditBase.h"

namespace {

// Documento acima do limite de realce (Preferências > Desempenho): sem cor de sintaxe nem destaques.
bool isLargeDocument(ScintillaEditBase* e) {
    if (!Prefs::flag("largeRestriction")) return false;  // Preferências > Desempenho
    const qint64 limitMb = []{ QSettings q("Quill", "Quill"); return q.value("fileSizeMB", q.value("highlightLimitMB", 200)).toLongLong(); }();
    return limitMb > 0 && e->send(SCI_GETLENGTH, 0, 0) > limitMb * 1024 * 1024;
}

}  // namespace

#include <QClipboard>
#include <QDockWidget>
#include <QListWidget>
#include <QTimer>
#include <QGuiApplication>

MainWindow* g_hostInstance = nullptr;

namespace {

// Mapeamento do fim de linha do Quill para o modo do Scintilla.
int scintillaEolMode(Eol eol) {
    switch (eol) {
        case Eol::Crlf: return SC_EOL_CRLF;
        case Eol::Cr: return SC_EOL_CR;
        case Eol::Lf: return SC_EOL_LF;
    }
    return SC_EOL_LF;
}

Eol eolFromScintilla(int mode) {
    switch (mode) {
        case SC_EOL_CRLF: return Eol::Crlf;
        case SC_EOL_CR: return Eol::Cr;
        default: return Eol::Lf;
    }
}

QString encodingLabelFor(const TextFile& f) {
    if (f.encoding == "UTF-8") return f.bom ? "UTF-8 BOM" : "UTF-8";
    if (f.encoding == "UTF-16LE") return "UTF-16 LE BOM";
    if (f.encoding == "UTF-16BE") return "UTF-16 BE BOM";
    if (f.encoding == "WINDOWS-1252") return "ANSI";
    return QString::fromStdString(f.encoding);
}

QString eolLabelFor(Eol eol) {
    switch (eol) {
        case Eol::Crlf: return "Windows (CR LF)";
        case Eol::Cr: return "Macintosh (CR)";
        case Eol::Lf: return "Unix (LF)";
    }
    return "Unix (LF)";
}

}  // namespace

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent),
      tabs_(new WrapTabWidget(this)),
      posLabel_(new QLabel(this)),
      lengthLabel_(new QLabel(this)),
      eolLabel_(new QLabel(this)),
      encodingLabel_(new QLabel(this)),
      modeLabel_(new QLabel(this)) {
    setWindowTitle("Quill");
    resize(900, 600);

    tabs_->setObjectName(QStringLiteral("mainTabs"));
    tabs_->setTabsClosable(true);
    tabs_->setMovable(true);
    tabs_->setDocumentMode(true);
    split_ = new QSplitter(Qt::Horizontal, this);
    subTabs_ = new WrapTabWidget(split_);
    split_->insertWidget(0, tabs_);
    subTabs_->setTabsClosable(true);
    subTabs_->setMovable(true);
    subTabs_->setDocumentMode(true);
    subTabs_->hide();
    split_->setOrientation(QSettings("Quill", "Quill").value("splitOrientation", 0).toInt() == 1 ? Qt::Vertical : Qt::Horizontal);
    setCentralWidget(split_);
    connect(subTabs_, &QTabWidget::tabCloseRequested, this, [this](int index) { closeSubTab(index); });
    connect(subTabs_, &QTabWidget::currentChanged, this, [this](int) {
        updateStatus();
        refreshDocList();
    });
    connect(tabs_, &QTabWidget::tabCloseRequested, this, [this](int index) { closeTab(index); });
    connect(tabs_, &QTabWidget::currentChanged, this, [this](int index) {
        noteUsed(qobject_cast<ScintillaEditBase*>(tabs_->widget(index)));
        updateCloseButtons();
        updateStatus();
        refreshDocList();
        refreshFunctionList();
        syncDocumentMap();
        syncOtherView();
        if (index >= 0) notifyPlugins(NPPN_BUFFERACTIVATED, static_cast<uintptr_t>(index));
        // Como o Notepad++: trocar de aba (ou abrir) leva o teclado ao texto, para digitar e para o leitor de tela falar.
        // O foco só é movido quando está na barra de abas ou em outro editor, nunca de um painel, de uma caixa de busca ou de um diálogo.
        if (ScintillaEditBase* e = qobject_cast<ScintillaEditBase*>(tabs_->widget(index))) {
            QWidget* focused = QApplication::focusWidget();
            if (!focused || focused == tabs_->tabBar() || qobject_cast<ScintillaEditBase*>(focused)) e->setFocus();
        }
    });
    connect(tabs_->tabBar(), &QTabBar::tabMoved, this, [this](int, int) { notifyPlugins(NPPN_DOCORDERCHANGED); });
    tabs_->tabBar()->installEventFilter(this);
    tabs_->tabBar()->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(tabs_->tabBar(), &QWidget::customContextMenuRequested, this, [this](const QPoint& p) { showTabMenu(p); });

    languageLabel_ = new QLabel(this);
    for (QLabel* label : {posLabel_, lengthLabel_, eolLabel_, encodingLabel_, modeLabel_, languageLabel_}) {
        statusBar()->addPermanentWidget(label);
    }

    statusBar()->setVisible(QSettings("Quill", "Quill").value("statusBarVisible", true).toBool());  // Preferências: Diversos
    createMenus();
    newDocument();
}

void MainWindow::createMenus() {
    QMenu* file = addTopMenu(menuBar(), "&File");
    auto add = [](QMenu* menu, const QString& text, const QKeySequence& key, auto slot) {
        QAction* action = new QAction(text, menu);
        action->setShortcut(key);
        QObject::connect(action, &QAction::triggered, menu, slot);
        menu->addAction(action);
        return action;
    };
    add(file, tr("&New"), QKeySequence::New, [this]() { newDocument(); });
    add(file, tr("&Open..."), QKeySequence::Open, [this]() {
        const QStringList paths = External::openFiles(this, tr("Open"), startDirectory());
        if (!paths.isEmpty()) QSettings("Quill", "Quill").setValue("lastUsedDirPath", QFileInfo(paths.first()).absolutePath());
        for (const QString& p : paths) openFile(p);
    });
    add(file, tr("&Save"), QKeySequence::Save, [this]() { saveCurrent(); });
    add(file, tr("Save &As..."), QKeySequence::SaveAs, [this]() { saveCurrentAs(); });
    file->addSeparator();
    add(file, tr("&Close"), QKeySequence::Close, [this]() { closeTab(tabs_->currentIndex()); });
    add(file, tr("Close &All"), QKeySequence(), [this]() { closeAll(); });
    file->addSeparator();
    add(file, tr("&Quit"), QKeySequence::Quit, [this]() { close(); });

    QMenu* edit = addTopMenu(menuBar(), "&Edit");
    auto editCommand = [this](unsigned int message) {
        if (ScintillaEditBase* e = currentEditor()) e->send(message, 0, 0);
    };
    add(edit, tr("&Undo"), QKeySequence::Undo, [editCommand]() { editCommand(SCI_UNDO); });
    add(edit, tr("&Redo"), QKeySequence::Redo, [editCommand]() { editCommand(SCI_REDO); });
    edit->addSeparator();
    // Copiar e recortar sem seleção pegam a linha inteira (Preferências > Editando).
    auto lineAware = [this](unsigned int plain, unsigned int wholeLine) {
        ScintillaEditBase* e = currentEditor();
        if (!e) return;
        const bool nothingSelected = e->send(SCI_GETSELECTIONSTART, 0, 0) == e->send(SCI_GETSELECTIONEND, 0, 0);
        e->send(nothingSelected && Prefs::flag("lineCopyCutWithoutSelection") ? wholeLine : plain, 0, 0);
    };
    add(edit, tr("Cu&t"), QKeySequence::Cut, [lineAware]() { lineAware(SCI_CUT, SCI_LINECUT); });
    add(edit, tr("&Copy"), QKeySequence::Copy, [lineAware]() { lineAware(SCI_COPY, SCI_COPYALLOWLINE); });
    add(edit, tr("&Paste"), QKeySequence::Paste, [editCommand]() { editCommand(SCI_PASTE); });
    edit->addSeparator();
    add(edit, tr("Select &All"), QKeySequence::SelectAll, [editCommand]() { editCommand(SCI_SELECTALL); });
    edit->addSeparator();
    createEditSubmenus(edit);
    createSearchMenu();
    createViewMenu();
    createFormatMenu();
    createLanguageMenu();
    createDockPanels();
    createProjectPanels();
    createFunctionList();
    createDocumentMap();
    createOtherView();
    createExtraPanels();
    createCharacterPanel();
    createExtraMenus();
    createToolsAndMacroMenus();
    createHelpMenu();
    createMenuBarShortcuts();
    addPluginMenuItems();   // o menu Plugins nasce com o Administrador; loadPlugins o refaz com os plugins
    createToolBar();
    g_hostInstance = this;
    createViewExtras();
    applyNppMenuLayout();
    applyAccessibleNames();
    applySciKeys();
    applySavedShortcuts();  // depois dos menus: os atalhos guardados substituem os padrões
    {   // tema guardado; sem escolha, o padrão (claro) ou o do modo escuro
        const QString saved = QSettings("Quill", "Quill").value("theme").toString();
        if (!saved.isEmpty() && QFileInfo::exists(QString::fromStdString(Themes::pathFor(saved.toStdString())))) {
            themeChosen_ = true;
            applyTheme(Themes::pathFor(saved.toStdString()));
        }
    }
    {   // janela como ficou da última vez
        QSettings window("Quill", "Quill");
        if (window.contains("window/geometry")) restoreGeometry(window.value("window/geometry").toByteArray());
        if (window.contains("window/state")) restoreState(window.value("window/state").toByteArray());
    }
    {   // Modo escuro: ligado, desligado ou acompanhando o sistema (paleta do Qt escura)
        QSettings dm("Quill", "Quill");
        const bool follow = dm.value("darkFollowSystem", false).toBool();
        applyDarkMode(follow ? QApplication::palette().color(QPalette::Window).lightness() < 128 : dm.value("darkMode", false).toBool());
    }
    applyWindowPreferences();
    {   // F10 mostra e esconde o menu (Preferências > Geral)
        QAction* toggleMenu = new QAction(this);
        toggleMenu->setShortcut(QKeySequence(Qt::Key_F10));
        connect(toggleMenu, &QAction::triggered, this, [this]() {
            const bool hide = menuBar()->isVisible();
            QSettings("Quill", "Quill").setValue("menuHidden", hide);
            menuBar()->setVisible(!hide);
        });
        addAction(toggleMenu);
    }
    setAcceptDrops(true);
    watcher_ = new QFileSystemWatcher(this);
    connect(watcher_, &QFileSystemWatcher::fileChanged, this, &MainWindow::onFileChanged);
}

// ---------------------------------------------------------------- inicialização de plugins

void MainWindow::startPlugins() {
    const char* env = std::getenv("QUILL_PLUGIN_DIR");
    const QString dir = env ? QString::fromLocal8Bit(env) : QDir::homePath() + "/.local/share/quill/plugins";
    loadPlugins(dir.toStdString());
    if (!env) {  // plugins que acompanham o Quill: instalados em share/quill/plugins (ou ao lado do build)
        for (const char* relative : {"/../share/quill/plugins", "/../plugins-out"}) {
            const QString bundled = QCoreApplication::applicationDirPath() + QLatin1String(relative);
            if (QFileInfo(bundled).isDir()) loadPlugins(QFileInfo(bundled).absoluteFilePath().toStdString());
        }
    }
    notifyPlugins(NPPN_TBMODIFICATION);  // a barra de ferramentas já existe: plugins podem adicionar ícones
    notifyPlugins(NPPN_READY);
}

void MainWindow::createSearchMenu() {
    QMenu* search = addTopMenu(menuBar(), "&Search");
    auto act = [search](const QString& text, const QKeySequence& key, auto slot) {
        QAction* a = new QAction(text, search);
        a->setShortcut(key);
        QObject::connect(a, &QAction::triggered, search, slot);
        search->addAction(a);
        return a;
    };
    auto onEditor = [this](auto fn) {
        return [this, fn]() {
            if (ScintillaEditBase* e = currentEditor()) fn(e);
        };
    };

    act(tr("&Find..."), QKeySequence::Find, [this]() { showFindDialog(); });
    act(tr("Find &Next"), QKeySequence(Qt::Key_F3), [this]() { FindOps::findNext(currentEditor(), currentFindOptions()); });
    act(tr("Find &Previous"), QKeySequence(Qt::SHIFT | Qt::Key_F3), [this]() {
        const FindOptions o = currentFindOptions();
        if (o.regex && !Prefs::flag("regexBackward4PowerUser")) return;  // FindReplaceDlg.cpp: IDM_SEARCH_FINDPREV em regex não faz nada
        FindOps::findPrev(currentEditor(), o);
    });
    act(tr("&Replace..."), QKeySequence::Replace, [this]() { showFindDialog(1); });
    act(tr("Find in Projects..."), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::ALT | Qt::Key_F), [this]() { showFindDialog(3); });
    search->addSeparator();
    act(tr("&Go To..."), QKeySequence(Qt::CTRL | Qt::Key_G), [this]() { showGoToDialog(); });
    act(tr("Go to &Matching Brace"), QKeySequence(Qt::CTRL | Qt::Key_B), onEditor([](ScintillaEditBase* e) { FindOps::gotoMatchingBrace(e); }));
    act(tr("Select to Matching Brace"), QKeySequence(), onEditor([](ScintillaEditBase* e) { FindOps::selectMatchingBraces(e); }));
    search->addSeparator();

    // Localizar a seleção (sem mudar o termo, ou definindo-o).
    // ScintillaEditView::getSelectedTextToWChar(expand): sem seleção e com `expand`, a palavra sob o cursor passa a ser a seleção.
    auto selectionText = [this](bool expand) -> std::string {
        ScintillaEditBase* e = currentEditor();
        if (!e) return {};
        intptr_t s = e->send(SCI_GETSELECTIONSTART, 0, 0);
        intptr_t t = e->send(SCI_GETSELECTIONEND, 0, 0);
        if (s == t && expand) {
            s = e->send(SCI_WORDSTARTPOSITION, static_cast<uintptr_t>(s), 1);
            t = e->send(SCI_WORDENDPOSITION, static_cast<uintptr_t>(t), 1);
            if (s < t) e->send(SCI_SETSEL, static_cast<uintptr_t>(s), t);
        }
        if (s == t) return {};
        std::string buf(static_cast<size_t>(t - s) + 1, '\0');
        e->send(SCI_GETSELTEXT, 0, reinterpret_cast<intptr_t>(buf.data()));
        buf.resize(static_cast<size_t>(t - s));
        return buf;
    };
    // IDM_SEARCH_SETANDFINDNEXT/PREV (NppCommands.cpp): o termo vira a seleção (ou a palavra sob o cursor), a busca é normal
    // (sem expressão regular nem modo estendido, op._searchType = FindNormal) e a direção é a do comando.
    auto setAndFind = [this, selectionText](bool next) {
        const std::string sel = selectionText(true);
        if (sel.empty()) return;
        lastFind_.text = sel;
        if (findDialog_) findDialog_->setFindText(QString::fromStdString(sel));
        FindOptions opts = currentFindOptions();
        opts.regex = false;
        opts.extended = false;
        if (next) FindOps::findNext(currentEditor(), opts);
        else FindOps::findPrev(currentEditor(), opts);
    };
    act(tr("Select and Find Next"), QKeySequence(Qt::CTRL | Qt::Key_F3), [setAndFind]() { setAndFind(true); });
    act(tr("Select and Find Previous"), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_F3), [setAndFind]() { setAndFind(false); });
    // IDM_SEARCH_VOLATILE_FINDNEXT/PREV: só a seleção (não expande), sem mexer no termo da janela e com opções próprias:
    // sem diferenciar maiúsculas, sem palavra inteira, sem expressão regular, dando a volta no documento.
    auto volatileFind = [this, selectionText](bool next) {
        const std::string sel = selectionText(false);
        if (sel.empty()) return;
        FindOptions tmp;
        tmp.text = sel;
        tmp.matchCase = false;
        tmp.wholeWord = false;
        tmp.wrap = true;
        if (next) FindOps::findNext(currentEditor(), tmp);
        else FindOps::findPrev(currentEditor(), tmp);
    };
    act(tr("Volatile Find Next"), QKeySequence(), [volatileFind]() { volatileFind(true); });
    act(tr("Volatile Find Previous"), QKeySequence(), [volatileFind]() { volatileFind(false); });
    search->addSeparator();

    // Marcadores (bookmarks).
    act(tr("Toggle Bookmark"), QKeySequence(Qt::CTRL | Qt::Key_F2), onEditor([](ScintillaEditBase* e) { FindOps::toggleBookmark(e); }));
    act(tr("Next Bookmark"), QKeySequence(Qt::Key_F2), onEditor([](ScintillaEditBase* e) { FindOps::nextBookmark(e); }));
    act(tr("Previous Bookmark"), QKeySequence(Qt::SHIFT | Qt::Key_F2), onEditor([](ScintillaEditBase* e) { FindOps::prevBookmark(e); }));
    act(tr("Clear All Bookmarks"), QKeySequence(), onEditor([](ScintillaEditBase* e) { FindOps::clearBookmarks(e); }));
    act(tr("Copy Bookmarked Lines"), QKeySequence(), [this]() { copyBookmarkedLines(false); });
    act(tr("Cut Bookmarked Lines"), QKeySequence(), [this]() { copyBookmarkedLines(true); });
    act(tr("Delete Bookmarked Lines"), QKeySequence(), [this]() { deleteLinesByBookmark(true); });
    act(tr("Delete Unmarked Lines"), QKeySequence(), [this]() { deleteLinesByBookmark(false); });
    act(tr("Inverse Bookmark"), QKeySequence(), onEditor([](ScintillaEditBase* e) { FindOps::invertBookmarks(e); }));
    for (int style = 1; style <= 5; ++style) {
        act(tr("Copy Style %1 Text to Clipboard").arg(style), QKeySequence(), [this, style]() { copyMarkedText(style); });
    }
    act(tr("Copy All Styles Text to Clipboard"), QKeySequence(), [this]() { copyMarkedText(0); });
    // IDM_SEARCH_MARKEDTOCLIP (NppCommands.cpp): markedTextToClipboard(SCE_UNIVERSAL_FOUND_STYLE), só o "Find Mark Style" (estilo 31).
    act(tr("Copy Marked Text (Find Mark Style) to Clipboard"), QKeySequence(), [this]() { copyMarkedText(FindOps::kDefaultMarkStyle); });
    // IDM_SEARCH_GOTONEXTFOUND / GOTOPREVFOUND (NppCommands.cpp -> Finder::gotoNextFoundResult): saltam entre os achados da janela de
    // resultados (abrindo o arquivo e a linha), não fazem outra busca no documento.
    act(tr("Go to Next Found"), QKeySequence(), [this]() { resultsPanel_->gotoNextHit(1); });
    act(tr("Go to Previous Found"), QKeySequence(), [this]() { resultsPanel_->gotoNextHit(-1); });
    act(tr("Go to Next Mark (Default)"), QKeySequence(), [this]() {
        if (ScintillaEditBase* e = currentEditor()) FindOps::gotoMark(e, FindOps::kDefaultMarkStyle, true);
    });
    act(tr("Go to Previous Mark (Default)"), QKeySequence(), [this]() {
        if (ScintillaEditBase* e = currentEditor()) FindOps::gotoMark(e, FindOps::kDefaultMarkStyle, false);
    });
    act(tr("Paste to Marked Lines"), QKeySequence(), [this]() { pasteToMarkedLines(); });
    act(tr("Find in Files..."), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_F), [this]() { showFindDialog(2); });
    act(tr("Find Characters in Range..."), QKeySequence(), [this]() { findCharacterInRange(); });
    act(tr("Select All In-between {} [] or ()"), QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_B), [this]() {
        if (ScintillaEditBase* e = currentEditor()) FindOps::selectBetweenBraces(e);
    });
    act(tr("Mark..."), QKeySequence(Qt::CTRL | Qt::Key_M), [this]() { showFindDialog(4); });
    act(tr("Incremental Search"), QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_I), [this]() { showIncrementalSearch(); });
    act(tr("Focus on Found Results"), QKeySequence(), [this]() {
        resultsDock_->show();
        resultsDock_->raise();
        resultsPanel_->view()->setFocus();
    });
    QMenu* changeHistory = search->addMenu(tr("Change History"));
    QAction* nextChange = changeHistory->addAction(tr("Next Change"));
    connect(nextChange, &QAction::triggered, this, [this]() { gotoChange(true); });
    QAction* prevChange = changeHistory->addAction(tr("Previous Change"));
    connect(prevChange, &QAction::triggered, this, [this]() { gotoChange(false); });
    changeHistory->addSeparator();
    QAction* clearChange = changeHistory->addAction(tr("Clear Change History"));
    connect(clearChange, &QAction::triggered, this, [this]() { clearChanges(); });
    for (int style = 1; style <= 5; ++style) {
        act(tr("Go to Next Mark Style %1").arg(style), QKeySequence(), [this, style]() {
            if (ScintillaEditBase* e = currentEditor()) FindOps::gotoMark(e, style, true);
        });
        act(tr("Go to Previous Mark Style %1").arg(style), QKeySequence(), [this, style]() {
            if (ScintillaEditBase* e = currentEditor()) FindOps::gotoMark(e, style, false);
        });
    }
    search->addSeparator();

    // Marcação de ocorrências, cinco estilos.
    QMenu* markAll = search->addMenu(tr("Mark All"));
    QMenu* unmarkAll = search->addMenu(tr("Unmark All"));
    for (int style = 1; style <= 5; ++style) {
        QAction* m = new QAction(tr("Style %1").arg(style), markAll);
        QObject::connect(m, &QAction::triggered, markAll, [this, style]() {
            if (ScintillaEditBase* e = currentEditor()) FindOps::markSelectedWithStyle(e, style, Prefs::flag("MarkAll/matchCase"), Prefs::flag("MarkAll/wholeWordOnly"));
        });
        markAll->addAction(m);
        QAction* u = new QAction(tr("Style %1").arg(style), unmarkAll);
        QObject::connect(u, &QAction::triggered, unmarkAll, [this, style]() {
            if (ScintillaEditBase* e = currentEditor()) FindOps::unmarkAll(e, style);
        });
        unmarkAll->addAction(u);
    }
    act(tr("Clear All Marks"), QKeySequence(), onEditor([](ScintillaEditBase* e) { FindOps::clearAllMarks(e); }));
    for (int style = 1; style <= 5; ++style) {
        act(tr("Mark Word with Style %1").arg(style), QKeySequence(), [this, style]() {
            if (ScintillaEditBase* e = currentEditor()) FindOps::markWordWithStyle(e, style);
        });
    }
}

// Largura de tabulação usada pelas conversões de espaço e tabulação (definida antes de cada uso).
static int g_tabWidth = 4;

void MainWindow::createEditSubmenus(QMenu* edit) {
    auto action = [](QMenu* menu, const QString& text, auto slot) {
        QAction* a = new QAction(text, menu);
        QObject::connect(a, &QAction::triggered, menu, slot);
        menu->addAction(a);
        return a;
    };
    auto onEditor = [this](auto fn) {
        return [this, fn]() {
            if (ScintillaEditBase* e = currentEditor()) fn(e);
        };
    };
    auto lines = [this](std::vector<std::string> (*fn)(std::vector<std::string>)) {
        return [this, fn]() {
            if (ScintillaEditBase* e = currentEditor()) EditOps::transformLines(e, fn);
        };
    };
    auto selection = [this](std::string (*fn)(const std::string&)) {
        return [this, fn]() {
            if (ScintillaEditBase* e = currentEditor()) EditOps::transformSelection(e, fn);
        };
    };
    // Como o original (IDM_EDIT_FULLPATHTOCLIP e FILENAMETOCLIP): num documento sem título o "caminho"
    // é o nome do buffer, "new 1", e é isso que vai para a área de transferência. A pasta de "new 1"
    // é vazia, então esse comando não copia nada quando o documento não tem arquivo.
    auto copyToClipboard = [this](auto text, bool needsFile = false) {
        return [this, text, needsFile]() {
            const Document* doc = currentEditor() ? documentFor(currentEditor()) : nullptr;
            if (!doc) return;
            if (doc->path.empty() && needsFile) return;
            const QString p = doc->path.empty() ? tr("new %1").arg(doc->untitled) : QString::fromStdString(doc->path);
            QGuiApplication::clipboard()->setText(text(p));
        };
    };

    // Operações de linha.
    QMenu* lineOps = edit->addMenu(tr("Line Operations"));
    action(lineOps, tr("Duplicate Current Line"), onEditor([](ScintillaEditBase* e) { e->send(SCI_LINEDUPLICATE, 0, 0); }));
    action(lineOps, tr("Move Line Up"), onEditor([](ScintillaEditBase* e) { e->send(SCI_MOVESELECTEDLINESUP, 0, 0); }));
    action(lineOps, tr("Move Line Down"), onEditor([](ScintillaEditBase* e) { e->send(SCI_MOVESELECTEDLINESDOWN, 0, 0); }));
    // Como o original (IDM_EDIT_JOIN_LINES): junta as linhas da seleção, e nada acontece quando a
    // seleção fica numa linha só. O SCI_LINESJOIN age sobre o alvo, então o alvo tem que vir da
    // seleção; sem isso o comando juntava as linhas de um alvo antigo, não as selecionadas.
    action(lineOps, tr("Join Lines"), onEditor([](ScintillaEditBase* e) {
        const intptr_t inicio = e->send(SCI_GETSELECTIONSTART, 0, 0);
        const intptr_t fim = e->send(SCI_GETSELECTIONEND, 0, 0);
        intptr_t linha1 = e->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(inicio), 0);
        intptr_t linha2 = e->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(fim), 0);
        // Seleção que termina no começo de uma linha não inclui essa linha, como no Notepad++.
        if (linha1 != linha2 && e->send(SCI_POSITIONFROMLINE, static_cast<uintptr_t>(linha2), 0) == fim) --linha2;
        if (linha1 == linha2) return;
        const intptr_t de = e->send(SCI_POSITIONFROMLINE, static_cast<uintptr_t>(linha1), 0);
        const intptr_t ate = e->send(SCI_GETLINEENDPOSITION, static_cast<uintptr_t>(linha2), 0);
        e->send(SCI_SETSELECTION, static_cast<uintptr_t>(ate), de);
        e->send(SCI_TARGETFROMSELECTION, 0, 0);
        e->send(SCI_LINESJOIN, 0, 0);
    }));
    action(lineOps, tr("Delete"), onEditor([](ScintillaEditBase* e) { e->send(SCI_CLEAR, 0, 0); }));

    // Espaços em branco.
    QMenu* blank = edit->addMenu(tr("Blank Operations"));
    action(blank, tr("Trim Trailing Space"), lines([](std::vector<std::string> l) { return trimTrailing(std::move(l)); }));
    action(blank, tr("Trim Leading Space"), lines([](std::vector<std::string> l) { return trimLeading(std::move(l)); }));
    action(blank, tr("Trim Both"), lines([](std::vector<std::string> l) { return trimBoth(std::move(l)); }));
    action(blank, tr("Remove Empty Lines"), lines([](std::vector<std::string> l) { return removeEmptyLines(std::move(l), false); }));
    action(blank, tr("Remove Empty Lines (Containing Blank)"), lines([](std::vector<std::string> l) { return removeEmptyLines(std::move(l), true); }));

    // Duplicadas.
    QMenu* dups = edit->addMenu(tr("Duplicate Lines"));
    action(dups, tr("Remove Duplicate Lines"), lines([](std::vector<std::string> l) { return removeDuplicateLines(std::move(l), false); }));
    action(dups, tr("Remove Consecutive Duplicate Lines"), lines([](std::vector<std::string> l) { return removeDuplicateLines(std::move(l), true); }));

    // Ordenar.
    QMenu* sort = edit->addMenu(tr("Sort Lines"));
    action(sort, tr("Lexicographic Ascending"), lines([](std::vector<std::string> l) { return sortLines(std::move(l), SortMode::Lexicographic, true); }));
    action(sort, tr("Lexicographic Descending"), lines([](std::vector<std::string> l) { return sortLines(std::move(l), SortMode::Lexicographic, false); }));
    action(sort, tr("Case Insensitive Ascending"), lines([](std::vector<std::string> l) { return sortLines(std::move(l), SortMode::CaseInsensitive, true); }));
    action(sort, tr("Case Insensitive Descending"), lines([](std::vector<std::string> l) { return sortLines(std::move(l), SortMode::CaseInsensitive, false); }));
    action(sort, tr("Integer Ascending"), lines([](std::vector<std::string> l) { return sortLines(std::move(l), SortMode::Integer, true); }));
    action(sort, tr("Integer Descending"), lines([](std::vector<std::string> l) { return sortLines(std::move(l), SortMode::Integer, false); }));
    action(sort, tr("Length Ascending"), lines([](std::vector<std::string> l) { return sortLines(std::move(l), SortMode::Length, true); }));
    action(sort, tr("Length Descending"), lines([](std::vector<std::string> l) { return sortLines(std::move(l), SortMode::Length, false); }));
    action(sort, tr("Reverse Order"), lines([](std::vector<std::string> l) { return sortLines(std::move(l), SortMode::Reverse, true); }));
    action(sort, tr("Decimal Comma Ascending"), lines([](std::vector<std::string> l) { return sortLines(std::move(l), SortMode::DecimalComma, true); }));
    action(sort, tr("Decimal Comma Descending"), lines([](std::vector<std::string> l) { return sortLines(std::move(l), SortMode::DecimalComma, false); }));
    action(sort, tr("Decimal Dot Ascending"), lines([](std::vector<std::string> l) { return sortLines(std::move(l), SortMode::DecimalDot, true); }));
    action(sort, tr("Decimal Dot Descending"), lines([](std::vector<std::string> l) { return sortLines(std::move(l), SortMode::DecimalDot, false); }));
    action(sort, tr("Locale Ascending"), lines([](std::vector<std::string> l) { return sortLines(std::move(l), SortMode::Locale, true); }));
    action(sort, tr("Locale Descending"), lines([](std::vector<std::string> l) { return sortLines(std::move(l), SortMode::Locale, false); }));
    action(sort, tr("Randomly"), lines([](std::vector<std::string> l) { return sortLines(std::move(l), SortMode::Random, true); }));

    // Seleção múltipla.
    QMenu* multi = edit->addMenu(tr("Multi-Select"));
    auto multiItem = [this, multi](const QString& text, auto op) {
        QAction* a = multi->addAction(text);
        connect(a, &QAction::triggered, this, [this, op]() {
            if (ScintillaEditBase* e = currentEditor()) op(e);
        });
    };
    multiItem(tr("Multi-Select All"), [](ScintillaEditBase* e) { FindOps::multiSelectAll(e, false, false); });
    multiItem(tr("Multi-Select All (Match Case)"), [](ScintillaEditBase* e) { FindOps::multiSelectAll(e, true, false); });
    multiItem(tr("Multi-Select All (Whole Word)"), [](ScintillaEditBase* e) { FindOps::multiSelectAll(e, false, true); });
    multiItem(tr("Multi-Select All (Match Case, Whole Word)"), [](ScintillaEditBase* e) { FindOps::multiSelectAll(e, true, true); });
    multiItem(tr("Multi-Select Next"), [](ScintillaEditBase* e) { FindOps::multiSelectNext(e, false, false); });
    multiItem(tr("Multi-Select Next (Match Case)"), [](ScintillaEditBase* e) { FindOps::multiSelectNext(e, true, false); });
    multiItem(tr("Multi-Select Next (Whole Word)"), [](ScintillaEditBase* e) { FindOps::multiSelectNext(e, false, true); });
    multiItem(tr("Multi-Select Next (Match Case, Whole Word)"), [](ScintillaEditBase* e) { FindOps::multiSelectNext(e, true, true); });
    multiItem(tr("Multi-Select Skip"), [](ScintillaEditBase* e) { FindOps::multiSelectSkip(e, false, false); });
    multiItem(tr("Multi-Select Undo"), [](ScintillaEditBase* e) { FindOps::multiSelectUndo(e); });

    // Início e fim de seleção (normal e em modo coluna).
    QAction* beginEnd = edit->addAction(tr("Begin/End Select"));
    connect(beginEnd, &QAction::triggered, this, [this]() { beginEndSelect(false); });
    QAction* beginEndColumn = edit->addAction(tr("Begin/End Select in Column Mode"));
    connect(beginEndColumn, &QAction::triggered, this, [this]() { beginEndSelect(true); });
    QAction* columnEditor = edit->addAction(tr("Column Editor..."));
    connect(columnEditor, &QAction::triggered, this, [this]() { showColumnEditor(); });
    QAction* columnTip = edit->addAction(tr("Column Mode Tip..."));
    connect(columnTip, &QAction::triggered, this, [this]() {
        QMessageBox::information(this, tr("Column Mode Tip"),
                                 tr("Hold Alt and drag with the mouse to select a block, or use Begin/End Select in Column Mode."));
    });
    QAction* pasteHtml = edit->addAction(tr("Paste HTML Content"));
    connect(pasteHtml, &QAction::triggered, this, [this]() { pasteClipboardMarkup(true); });
    QAction* pasteRtf = edit->addAction(tr("Paste RTF Content"));
    connect(pasteRtf, &QAction::triggered, this, [this]() { pasteClipboardMarkup(false); });
    QAction* redact = edit->addAction(tr("Redact Selection"));
    connect(redact, &QAction::triggered, this, [this]() { redactSelection(QGuiApplication::keyboardModifiers().testFlag(Qt::ShiftModifier)); });

    // Comentários pelo marcador da linguagem (linhas e blocos).
    QAction* toggleComment = edit->addAction(tr("Toggle Single Line Comment"));
    toggleComment->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_Q));
    connect(toggleComment, &QAction::triggered, this, [this]() { toggleLineComment(); });
    QAction* lineComment = edit->addAction(tr("Single Line Comment"));
    lineComment->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_K));
    connect(lineComment, &QAction::triggered, this, [this]() { commentLines(true); });
    QAction* lineUncomment = edit->addAction(tr("Single Line Uncomment"));
    lineUncomment->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_K));
    connect(lineUncomment, &QAction::triggered, this, [this]() { commentLines(false); });
    // No Notepad++, "Block Comment" (Ctrl+Shift+Q) é o comentário de bloco /* */, não o de linha:
    // é o IDM_EDIT_STREAM_COMMENT. O comentário de linha são os itens "Single Line ...".
    QAction* blockComment = edit->addAction(tr("Block Comment"));
    connect(blockComment, &QAction::triggered, this, [this]() { commentStream(true); });
    QAction* blockUncomment = edit->addAction(tr("Block Uncomment"));
    connect(blockUncomment, &QAction::triggered, this, [this]() { commentStream(false); });
    QAction* setComment = edit->addAction(tr("Set Block Comment..."));
    connect(setComment, &QAction::triggered, this, [this]() { setBlockComment(); });
    QAction* changeEngine = edit->addAction(tr("Change Search Engine..."));
    connect(changeEngine, &QAction::triggered, this, [this]() { showPreferences(tr("Search Engine")); });
    QAction* streamCommentAction = edit->addAction(tr("Stream Comment"));
    connect(streamCommentAction, &QAction::triggered, this, [this]() { commentStream(true); });
    QAction* streamUncommentAction = edit->addAction(tr("Stream Uncomment"));
    connect(streamUncommentAction, &QAction::triggered, this, [this]() { commentStream(false); });
    QAction* copyBin = edit->addAction(tr("Copy Binary"));
    connect(copyBin, &QAction::triggered, this, [this]() { copyBinary(false); });
    QAction* cutBin = edit->addAction(tr("Cut Binary"));
    connect(cutBin, &QAction::triggered, this, [this]() { copyBinary(true); });
    QAction* pasteBin = edit->addAction(tr("Paste Binary"));
    connect(pasteBin, &QAction::triggered, this, [this]() { pasteBinary(); });
    QAction* dateCustom = edit->addAction(tr("Insert Date Time Customized..."));
    connect(dateCustom, &QAction::triggered, this, [this]() { insertDateTimeCustom(); });
    QAction* splitLines = edit->addAction(tr("Split Lines"));
    connect(splitLines, &QAction::triggered, this, [this]() { splitLongLines(); });
    QAction* autocomplete = edit->addAction(tr("Autocomplete Word"));
    autocomplete->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_Return));
    connect(autocomplete, &QAction::triggered, this, [this]() {
        if (ScintillaEditBase* e = currentEditor()) {
            const Apis::Api* api = docs_.count(e) ? Apis::load(Apis::keyForLanguage(docs_[e].language)) : nullptr;
            FindOps::autoCompleteWords(e, api);
        }
    });

    // Como no Notepad++, "Function Completion" é um comando próprio: completa só com os nomes da linguagem
    // (arquivos de API), sem as palavras do documento.
    QAction* functionCompletion = edit->addAction(tr("Function Completion"));
    connect(functionCompletion, &QAction::triggered, this, [this]() {
        if (ScintillaEditBase* e = currentEditor()) {
            const Apis::Api* api = docs_.count(e) ? Apis::load(Apis::keyForLanguage(docs_[e].language)) : nullptr;
            if (api) FindOps::autoCompleteWords(e, api, false);  // false: sem as palavras do documento
        }
    });

    QAction* hint = edit->addAction(tr("Function Parameters Hint"));
    hint->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Space));
    connect(hint, &QAction::triggered, this, [this]() { functionHint(0); });
    QAction* hintPrev = edit->addAction(tr("Function Parameters Previous Hint"));
    hintPrev->setShortcut(QKeySequence(Qt::ALT | Qt::Key_Comma));
    connect(hintPrev, &QAction::triggered, this, [this]() { functionHint(-1); });
    QAction* hintNext = edit->addAction(tr("Function Parameters Next Hint"));
    hintNext->setShortcut(QKeySequence(Qt::ALT | Qt::Key_Period));
    connect(hintNext, &QAction::triggered, this, [this]() { functionHint(1); });
    QAction* pathComplete = edit->addAction(tr("Path Completion"));
    pathComplete->setShortcut(QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_Space));
    connect(pathComplete, &QAction::triggered, this, [this]() { pathCompletion(); });

    // Maiúsculas e minúsculas.
    QMenu* caseMenu = edit->addMenu(tr("Convert Case To"));
    action(caseMenu, tr("UPPERCASE"), onEditor([](ScintillaEditBase* e) { e->send(SCI_UPPERCASE, 0, 0); }));
    action(caseMenu, tr("lowercase"), onEditor([](ScintillaEditBase* e) { e->send(SCI_LOWERCASE, 0, 0); }));
    action(caseMenu, tr("Invert Case"), selection([](const std::string& s) { return invertCase(s); }));
    action(caseMenu, tr("Proper Case (force)"), selection([](const std::string& s) { return properCase(s, true); }));
    action(caseMenu, tr("Proper Case (blend)"), selection([](const std::string& s) { return properCase(s, false); }));
    action(caseMenu, tr("Sentence case (force)"), selection([](const std::string& s) { return sentenceCase(s, true); }));
    action(caseMenu, tr("Sentence case (blend)"), selection([](const std::string& s) { return sentenceCase(s, false); }));
    action(caseMenu, tr("Random Case"), selection([](const std::string& s) { return randomCase(s); }));

    // Tabulação.
    QMenu* indent = edit->addMenu(tr("Indent"));
    action(indent, tr("Increase Indent"), onEditor([](ScintillaEditBase* e) { e->send(SCI_TAB, 0, 0); }));
    action(indent, tr("Decrease Indent"), onEditor([](ScintillaEditBase* e) { e->send(SCI_BACKTAB, 0, 0); }));

    QMenu* convert = edit->addMenu(tr("Line Ending and Tab Conversion"));
    action(convert, tr("TAB to Space"), [this]() {
        if (ScintillaEditBase* e = currentEditor()) {
            g_tabWidth = static_cast<int>(e->send(SCI_GETTABWIDTH, 0, 0));
            EditOps::transformLines(e, [](std::vector<std::string> l) {
                for (auto& s : l) s = tabsToSpaces(s, g_tabWidth);
                return l;
            });
        }
    });
    action(convert, tr("Leading Space to TAB"), [this]() {
        if (ScintillaEditBase* e = currentEditor()) {
            g_tabWidth = static_cast<int>(e->send(SCI_GETTABWIDTH, 0, 0));
            EditOps::transformLines(e, [](std::vector<std::string> l) {
                for (auto& s : l) s = spacesToTabsLeading(s, g_tabWidth);
                return l;
            });
        }
    });

    action(convert, tr("Space to TAB (All)"), [this]() {
        if (ScintillaEditBase* e = currentEditor()) {
            g_tabWidth = static_cast<int>(e->send(SCI_GETTABWIDTH, 0, 0));
            EditOps::transformLines(e, [](std::vector<std::string> l) {
                for (auto& s : l) s = spacesToTabsAll(s, g_tabWidth);
                return l;
            });
        }
    });

    // Data e hora.
    QMenu* dateTime = edit->addMenu(tr("Insert Date Time"));
    action(dateTime, tr("Short Format"), onEditor([](ScintillaEditBase* e) {
        const std::string t = currentDateTime(false);
        e->send(SCI_BEGINUNDOACTION, 0, 0);
        e->send(SCI_REPLACESEL, 0, reinterpret_cast<intptr_t>(""));
        e->send(SCI_ADDTEXT, t.size(), reinterpret_cast<intptr_t>(t.data()));
        e->send(SCI_ENDUNDOACTION, 0, 0);
    }));
    action(dateTime, tr("Long Format"), onEditor([](ScintillaEditBase* e) {
        const std::string t = currentDateTime(true);
        e->send(SCI_BEGINUNDOACTION, 0, 0);
        e->send(SCI_REPLACESEL, 0, reinterpret_cast<intptr_t>(""));
        e->send(SCI_ADDTEXT, t.size(), reinterpret_cast<intptr_t>(t.data()));
        e->send(SCI_ENDUNDOACTION, 0, 0);
    }));

    // Copiar para a área de transferência.
    QMenu* copy = edit->addMenu(tr("Copy to Clipboard"));
    action(copy, tr("Current Filename"), copyToClipboard([](QString p) { return QFileInfo(p).fileName(); }));
    action(copy, tr("Current Full File Path"), copyToClipboard([](QString p) { return p; }));
    action(copy, tr("Current Dir. Path"), copyToClipboard([](QString p) { return QFileInfo(p).absolutePath(); }, true));

    edit->addSeparator();
    QAction* readOnly = action(edit, tr("Read-Only"), [this]() {
        if (ScintillaEditBase* e = currentEditor()) {
            setReadOnlyCurrent(e->send(SCI_GETREADONLY, 0, 0) == 0);  // avisa os plugins e atualiza o título e a aba
            updateTab(e);
            setTitleSuffix(titleSuffix_);
        }
    });
    readOnly->setCheckable(true);
}

void MainWindow::connectEditor(ScintillaEditBase* editor) {
    connect(editor, &ScintillaEditBase::uriDropped, this, [this](const QString& uri) {
        const QUrl url(uri);
        if (url.isLocalFile()) QTimer::singleShot(0, this, [this, path = url.toLocalFile()]() { openDroppedPath(path); });
    });
    connect(editor, &ScintillaEditBase::savePointChanged, this, [this, editor](bool dirty) {
        auto it = docs_.find(editor);
        if (it == docs_.end()) return;
        it->second.dirty = dirty;
        updateTab(editor);
        updateStatus();
    });
    connect(editor, &ScintillaEditBase::updateUi, this, [this, editor](Scintilla::Update) {
        updateStatus();
        QSettings prefs("Quill", "Quill");  // Preferências: Realce
        syncScrollTo(editor);
        const bool large = isLargeDocument(editor);
        if ((!large || Prefs::flag("allowSmartHilite")) && prefs.value("smartHighlight", true).toBool()) {
            const bool useFind = Prefs::flag("smartUseFindSettings") && findDialog_;
            const bool matchCase = useFind ? findDialog_->matchCase() : Prefs::flag("smartMatchCase");
            const bool wholeWord = useFind ? findDialog_->wholeWord() : Prefs::flag("smartWholeWord");
            // SmartHighLight onAnotherView (Parameters.cpp; SmartHighlighter::highlightView e NppNotification.cpp, SCN_UPDATEUI da
            // vista sem foco): o texto selecionado na vista com foco também é destacado no documento visível da outra vista.
            ScintillaEditBase* focused = currentEditor();
            ScintillaEditBase* other = nullptr;
            if (Prefs::flag("SmartHighLight/onAnotherView") && subViewVisible()) {
                QTabWidget* mine = tabsOf(editor);
                other = qobject_cast<ScintillaEditBase*>((mine == tabs_ ? subTabs_ : tabs_)->currentWidget());
                if (other == editor) other = nullptr;
            }
            if (focused && focused != editor && other == focused) {
                FindOps::highlightText(editor, FindOps::smartHighlightNeedle(focused), matchCase, wholeWord);
            } else {
                const std::string needle = FindOps::smartHighlightNeedle(editor);
                FindOps::highlightText(editor, needle, matchCase, wholeWord);
                if (other && editor == focused) FindOps::highlightText(other, needle, matchCase, wholeWord);
            }
        }
        if ((!large || Prefs::flag("allowBraceMatch")) && prefs.value("braceHighlight", true).toBool()) FindOps::highlightBraces(editor);
        if (Prefs::flag("allowClickableLink") && !large) {
            std::vector<std::string> schemes = {"https?://", "ftp://", "file://", "mailto:"};
            for (const QString& custom : prefs.value("urlSchemes").toString().split(' ', Qt::SkipEmptyParts)) schemes.push_back(custom.toStdString());
            FindOps::markUrls(editor, schemes);
        }
        if (!large && prefs.value("tagHighlight", true).toBool() && docs_.count(editor)) {
            const std::string& lang = docs_[editor].language;
            if (lang == "HTML" || lang == "XML" || lang == "PHP" || lang == "ASP" || lang == "JSP") FindOps::highlightMatchingTags(editor);
        }
    });
    connect(editor, &ScintillaEditBase::macroRecord, this, [this](Scintilla::Message m, Scintilla::uptr_t w, Scintilla::sptr_t l) {
        recordMacroStep(static_cast<unsigned int>(m), static_cast<uintptr_t>(w), static_cast<intptr_t>(l));
    });
    editor->send(SCI_SETMOUSEDWELLTIME, 600, 0);
    QTimer::singleShot(0, this, [this]() { applySciKeys(); });
    if (!currentThemePath_.empty()) Themes::apply(editor, currentThemePath_);
    // Histórico de alterações (linhas) e autocompletar ao digitar (Preferências: Autocompletar).
    connect(editor, &ScintillaEditBase::notify, this, [this, editor](Scintilla::NotificationData* n) {
        QuillAccessibility::notify(editor, n);  // leitor de tela: texto, cursor e seleção
        // NppNotification.cpp (SCN_AUTOCSELECTION): com o auto-completar ligado, Enter ou Tab que não inserem o item escolhido
        // (insertSelectedItemUseENTER / insertSelectedItemUseTAB do Parameters.cpp, padrão sim) fecham a lista e fazem o próprio papel.
        if (static_cast<int>(n->nmhdr.code) == SCN_AUTOCSELECTION && Prefs::flag("autoCompleteEnable")) {
            const int method = static_cast<int>(n->listCompletionMethod);
            if (method == SC_AC_NEWLINE && !Prefs::flag("insertSelectedItemUseENTER")) {
                editor->send(SCI_AUTOCCANCEL, 0, 0);
                editor->send(SCI_NEWLINE, 0, 0);
            }
            if (method == SC_AC_TAB && !Prefs::flag("insertSelectedItemUseTAB")) {
                editor->send(SCI_AUTOCCANCEL, 0, 0);
                editor->send(SCI_TAB, 0, 0);
            }
        }
        if (plugins_) {  // plugins recebem as notificações do Scintilla (SCN_*)
            const int code = static_cast<int>(n->nmhdr.code);
            const bool modified = code == SCN_MODIFIED && (static_cast<unsigned long>(n->modificationType) & scnModifiedFlags_);
            if (modified || code == SCN_CHARADDED || code == SCN_UPDATEUI || code == SCN_SAVEPOINTREACHED ||
                code == SCN_SAVEPOINTLEFT || code == SCN_MARGINCLICK || code == SCN_DOUBLECLICK || code == SCN_ZOOM ||
                code == SCN_DWELLSTART || code == SCN_DWELLEND) {
                plugins_->notifyScintilla(n, editor == currentEditor() ? reinterpret_cast<void*>(0x1) : reinterpret_cast<void*>(0x2));
            }
        }
        // Dicas do mouse: o endereço sob o ponteiro e o significado das marcas da margem.
        if (static_cast<int>(n->nmhdr.code) == SCN_UPDATEUI && editor == currentEditor() && mapDock_ && mapDock_->isVisible()) updateMapOverlay();
        if (static_cast<int>(n->nmhdr.code) == SCN_DWELLSTART) {
            QString tip;
            const intptr_t line = editor->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(n->position), 0);
            const int mx = n->x;
            intptr_t marginsWidth = 0;
            for (int m = 0; m < 5; ++m) marginsWidth += editor->send(SCI_GETMARGINWIDTHN, static_cast<uintptr_t>(m), 0);
            if (n->position >= 0 && mx >= marginsWidth) {
                const std::string url = FindOps::urlAt(editor, n->position);
                if (!url.empty() && Prefs::flag("allowClickableLink")) tip = QString::fromStdString(url) + QStringLiteral("\n") + tr("Click to open");
            } else if (n->position >= 0) {
                const int marks = static_cast<int>(editor->send(SCI_MARKERGET, static_cast<uintptr_t>(line), 0));
                if (marks & 2) tip = tr("Bookmark");
                else if (marks & (1 << 25)) tip = tr("Line changed and not saved");
                else if (marks & (1 << 26)) tip = tr("Line changed and saved");
                else if (editor->send(SCI_GETFOLDLEVEL, static_cast<uintptr_t>(line), 0) & SC_FOLDLEVELHEADERFLAG) tip = tr("Fold: click to collapse or expand");
            }
            if (!tip.isEmpty()) QToolTip::showText(QCursor::pos(), tip, editor);
        } else if (static_cast<int>(n->nmhdr.code) == SCN_DWELLEND) {
            QToolTip::hideText();
        }
        if (static_cast<int>(n->nmhdr.code) == SCN_INDICATORRELEASE && Prefs::flag("allowClickableLink")) {
            const std::string url = FindOps::urlAt(editor, n->position);
            if (!url.empty()) External::openUrl(QUrl::fromUserInput(QString::fromStdString(url)));
        }
        if (static_cast<int>(n->nmhdr.code) == SCN_DOUBLECLICK && (static_cast<int>(n->modifiers) & SCMOD_CTRL)) {
            const QSettings p("Quill", "Quill");  // Ctrl + duplo clique: seleciona entre os delimitadores (Preferências > Delimitadores)
            FindOps::selectBetweenDelimiters(editor, n->position, p.value("leftmostDelimiter").toString().toStdString(), p.value("rightmostDelimiter").toString().toStdString(),
                                             p.value("delimiterSelectionOnEntireDocument", false).toBool());
        }
        if (static_cast<int>(n->nmhdr.code) == SCN_MODIFIED &&
            (static_cast<int>(n->modificationType) & (SC_MOD_INSERTTEXT | SC_MOD_DELETETEXT))) {
            auto& lines = changeLines_[editor];
            // A linha vem da posição: o campo 'line' do Scintilla não vale para toda inserção.
            const intptr_t line = editor->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(n->position), 0);
            if (lines.size() < 100000) lines.insert(line);
            if (n->linesAdded != 0) updateLineNumberWidth(editor);  // a margem de números acompanha os dígitos
            editor->send(SCI_MARKERADD, static_cast<uintptr_t>(line), 25);  // margem de alterações: amarelo
            if (docs_.count(editor) && !docs_[editor].userLanguage.empty()) {  // realce da UDL, depois da digitação
                QTimer::singleShot(0, this, [this, editor]() {
                    if (docs_.count(editor)) restyleUserLanguage(editor);
                });
            }
            if (funcTimer_ && funcDock_ && !funcDock_->isHidden()) funcTimer_->start();  // lista de funções
        } else if (static_cast<int>(n->nmhdr.code) == SCN_ZOOM) {
            syncZoomFrom(editor);
        } else if (static_cast<int>(n->nmhdr.code) == SCN_CHARADDED) {
            QSettings prefs("Quill", "Quill");
            const int autoIndent = prefs.value("autoIndent", 1).toInt();  // 0 nenhuma, 1 básica, 2 avançada
            if (autoIndent > 0) {
                const bool crMode = editor->send(SCI_GETEOLMODE, 0, 0) == SC_EOL_CR;
                if (n->ch == '\n' || (n->ch == '\r' && crMode)) FindOps::autoIndentNewLine(editor, autoIndent == 2);
                else if (n->ch == '}' && autoIndent == 2) FindOps::autoIndentCloseBrace(editor);
            }
            {   // fecha ( [ { ' " sozinho (Preferências > Autocompletar)
                const int closeMask = (prefs.value("autoClose.paren", false).toBool() ? 1 : 0) | (prefs.value("autoClose.bracket", false).toBool() ? 2 : 0) |
                                      (prefs.value("autoClose.brace", false).toBool() ? 4 : 0) | (prefs.value("autoClose.squote", false).toBool() ? 8 : 0) |
                                      (prefs.value("autoClose.dquote", false).toBool() ? 16 : 0);
                std::vector<std::pair<char, char>> custom;
                for (const char* index : {"1", "2", "3"}) {
                    const QString open = prefs.value(QStringLiteral("pair%1Open").arg(index)).toString();
                    const QString close = prefs.value(QStringLiteral("pair%1Close").arg(index)).toString();
                    if (open.size() == 1 && close.size() == 1 && open[0].unicode() < 128 && close[0].unicode() < 128) {
                        custom.push_back({static_cast<char>(open[0].unicode()), static_cast<char>(close[0].unicode())});
                    }
                }
                const int fullMask = closeMask | (custom.empty() ? 0 : (1 << 20));
                if (fullMask && n->ch < 128) FindOps::autoCloseChar(editor, static_cast<char>(n->ch), fullMask, custom);
            }
            const int minLen = prefs.value("autoCompleteMin", 1).toInt();
            const intptr_t pos = editor->send(SCI_GETCURRENTPOS, 0, 0);
            const intptr_t start = editor->send(SCI_WORDSTARTPOSITION, static_cast<uintptr_t>(pos), 1);
            const Apis::Api* api = nullptr;
            if (docs_.count(editor)) api = Apis::load(Apis::keyForLanguage(docs_[editor].language));
            const int mode = Prefs::number("autoCompleteMode");  // 0 funções, 1 palavras, 2 as duas
            const bool allowed = Prefs::flag("autoCompleteEnable") && (!isLargeDocument(editor) || Prefs::flag("allowAutoCompletion"));
            if (allowed && minLen > 0 && pos - start >= minLen) {
                FindOps::autoCompleteWords(editor, mode != 1 && prefs.value("autoCompleteApi", true).toBool() ? api : nullptr, mode != 0,
                                           Prefs::flag("autoCompleteIgnoreNumbers"), Prefs::flag("autoCBrief"));
            }
            if (api && prefs.value("callTips", true).toBool()) updateCallTip(editor, *api, static_cast<char>(n->ch));
            if (n->ch == '>' && QSettings("Quill", "Quill").value("autoCloseTags", false).toBool()) {
                FindOps::autoCloseTag(editor);  // Preferências > Autocompletar
            }
        }
    });
    const QString wordChars = QSettings("Quill", "Quill").value("wordChars").toString();
    if (!wordChars.isEmpty()) {
        const QByteArray chars = wordChars.toUtf8();
        editor->send(SCI_SETWORDCHARS, 0, reinterpret_cast<intptr_t>(chars.constData()));
    }
    configureChangeMargin(editor, QSettings("Quill", "Quill").value("changeMargin", false).toBool());
    editor->installEventFilter(this);  // menu de contexto do editor
    FindOps::setupBookmarks(editor);
    FindOps::setupMarkIndicators(editor);

    // Seleção: múltiplas seleções, modo retangular com Alt e espaço virtual.
    editor->send(SCI_SETMULTIPLESELECTION, 1, 0);
    editor->send(SCI_SETADDITIONALSELECTIONTYPING, 1, 0);
    editor->send(SCI_SETRECTANGULARSELECTIONMODIFIER, SCMOD_ALT, 0);
    editor->send(SCI_SETVIRTUALSPACEOPTIONS, SCVS_RECTANGULARSELECTION, 0);

    // Acessibilidade (AT-SPI): o leitor de tela anuncia o editor com um nome.
    editor->setAccessibleName(tr("Text editor"));
    editor->setAccessibleDescription(tr("Editing area of the document"));
    // Fonte de largura fixa do sistema, até um tema trazer a dele.
    {
        const QByteArray fixed = QFontDatabase::systemFont(QFontDatabase::FixedFont).family().toUtf8();
        editor->send(SCI_STYLESETFONT, STYLE_DEFAULT, reinterpret_cast<intptr_t>(fixed.constData()));
        editor->send(SCI_STYLESETSIZE, STYLE_DEFAULT, 10);
        editor->send(SCI_STYLECLEARALL, 0, 0);
    }
    // Tabulação e indentação (Preferências); o padrão é o do Notepad++: tabulação de 4 colunas.
    {
        QSettings tabPrefs("Quill", "Quill");
        editor->send(SCI_SETTABWIDTH, static_cast<uintptr_t>(tabPrefs.value("tabWidth", 4).toInt()), 0);
        editor->send(SCI_SETUSETABS, tabPrefs.value("useTabs", true).toBool() ? 1 : 0, 0);
        editor->send(SCI_SETINDENT, static_cast<uintptr_t>(tabPrefs.value("indentWidth", 0).toInt()), 0);  // 0: a largura da tabulação
    }
    // Margens: números de linha (0), marcadores (1) e dobras (2).
    editor->send(SCI_SETMARGINTYPEN, 0, SC_MARGIN_NUMBER);
    editor->send(SCI_SETMARGINWIDTHN, 0, 40);
    editor->send(SCI_SETMARGINTYPEN, 2, SC_MARGIN_SYMBOL);
    editor->send(SCI_SETMARGINMASKN, 2, SC_MASK_FOLDERS);
    editor->send(SCI_SETMARGINWIDTHN, 2, 16);
    // Dobras: clique na margem recolhe e expande; marcadores em caixa, como o padrão do Notepad++.
    editor->send(SCI_SETMARGINSENSITIVEN, 2, 1);
    editor->send(SCI_SETAUTOMATICFOLD, SC_AUTOMATICFOLD_SHOW | SC_AUTOMATICFOLD_CLICK | SC_AUTOMATICFOLD_CHANGE, 0);
    editor->send(SCI_SETFOLDFLAGS, SC_FOLDFLAG_LINEAFTER_CONTRACTED, 0);
    const int folderMarks[][2] = {{SC_MARKNUM_FOLDEROPEN, SC_MARK_BOXMINUS},  {SC_MARKNUM_FOLDER, SC_MARK_BOXPLUS},
                                  {SC_MARKNUM_FOLDERSUB, SC_MARK_VLINE},      {SC_MARKNUM_FOLDERTAIL, SC_MARK_LCORNER},
                                  {SC_MARKNUM_FOLDEREND, SC_MARK_BOXPLUSCONNECTED}, {SC_MARKNUM_FOLDEROPENMID, SC_MARK_BOXMINUSCONNECTED},
                                  {SC_MARKNUM_FOLDERMIDTAIL, SC_MARK_TCORNER}};
    for (const auto& mark : folderMarks) {
        editor->send(SCI_MARKERDEFINE, static_cast<uintptr_t>(mark[0]), mark[1]);
        editor->send(SCI_MARKERSETFORE, static_cast<uintptr_t>(mark[0]), 0xFFFFFF);
        editor->send(SCI_MARKERSETBACK, static_cast<uintptr_t>(mark[0]), 0x808080);
    }
    applyEditorPreferences(editor);  // Preferências: cursor, margens, dobras, edição
    // O tema por último: STYLECLEARALL (acima) devolve a margem dos números ao cinza padrão do Scintilla.
    if (!currentThemePath_.empty()) Themes::apply(editor, currentThemePath_);
}

ScintillaEditBase* MainWindow::newDocument() {
    ScintillaEditBase* editor = new ScintillaEditBase(tabs_);
    connectEditor(editor);

    Document doc;
    doc.untitled = ++untitledCounter_;
    doc.format.encoding = "UTF-8";
    doc.format.bom = false;
    // Preferências: fim de linha dos documentos novos (0 Windows, 1 Unix, 2 Macintosh).
    const int newEol = QSettings("Quill", "Quill").value("newEol", 1).toInt();
    doc.format.eol = newEol == 0 ? Eol::Crlf : (newEol == 2 ? Eol::Cr : Eol::Lf);
    // Preferências: codificação dos documentos novos (0 UTF-8, 1 UTF-8 com BOM, 2 UTF-16 LE, 3 UTF-16 BE).
    const int newEncoding = QSettings("Quill", "Quill").value("newEncoding", 0).toInt();
    if (newEncoding == 1) {
        doc.format.bom = true;
    } else if (newEncoding == 2 || newEncoding == 3) {
        doc.format.encoding = newEncoding == 2 ? "UTF-16LE" : "UTF-16BE";
        doc.format.bom = true;
    }
    docs_[editor] = doc;

    editor->send(SCI_SETCODEPAGE, SC_CP_UTF8, 0);
    editor->send(SCI_SETEOLMODE, scintillaEolMode(doc.format.eol), 0);
    tabs_->addTab(editor, "");
    tabs_->setCurrentWidget(editor);
    updateTab(editor);
    updateStatus();
    return editor;
}

// Buffer.cpp, loadFileData: bufferSizeRequested = fileSize + min(1 MiB, fileSize / 6); acima de INT_MAX (x64) avisa
// "Opening a huge file of 2GB+", a menos que suppress2GBWarning (Parameters.cpp, largeFileRestriction) seja "yes".
bool MainWindow::needsHugeFileWarning(qint64 fileSize) {
    const qint64 pedido = fileSize + std::min<qint64>(qint64(1) << 20, fileSize / 6);
    if (pedido <= std::numeric_limits<int>::max()) return false;
    return !QSettings("Quill", "Quill").value("suppress2GBWarning", false).toBool();
}

bool MainWindow::openFile(const QString& path) {
    const std::string utf8Path = QFileInfo(path).absoluteFilePath().toStdString();

    // Arquivo já aberto: só mostra a aba.
    for (const auto& [editor, doc] : docs_) {
        if (doc.path == utf8Path) {
            tabs_->setCurrentWidget(editor);
            return true;
        }
    }

    if (QSettings("Quill", "Quill").value("networkWarning", true).toBool() &&
        isNetworkFileSystem(QString::fromLatin1(QStorageInfo(QFileInfo(path).absolutePath()).fileSystemType()))) {
        statusBar()->showMessage(tr("This file is on a network path: opening and saving may be slow."), 8000);
    }
    notifyPlugins(NPPN_FILEBEFOREOPEN);
    // FileManager::loadFileData (Buffer.cpp): arquivo de 2 GB+ pergunta antes de abrir, salvo suppress2GBWarning.
    if (needsHugeFileWarning(QFileInfo(path).size())) {
        const bool sim = !qEnvironmentVariableIsSet("QUILL_HEADLESS") &&
            QMessageBox::question(this, tr("Opening huge file warning"),
                                  tr("Opening a huge file of 2GB+ could take several minutes.\nDo you want to open it?"),
                                  QMessageBox::Yes | QMessageBox::No) == QMessageBox::Yes;
        if (!sim) return false;
    }
    TextFile file;
    std::string error;
    if (!readTextFile(utf8Path, file, error)) {
        notifyPlugins(NPPN_FILELOADFAILED);
        statusBar()->showMessage(QString::fromStdString(error), 8000);
        if (!qEnvironmentVariableIsSet("QUILL_HEADLESS")) QMessageBox::warning(this, tr("Quill"), QString::fromStdString(error));
        return false;
    }

    ScintillaEditBase* editor = new ScintillaEditBase(tabs_);
    connectEditor(editor);

    Document doc;
    doc.path = utf8Path;
    doc.format = file;
    std::string label;
    std::string lexer = languageForPath(utf8Path, label);
    // Preferências > Linguagem: a extensão pode ser associada a outra linguagem (nome do lexer do Lexilla).
    const QString ext = QFileInfo(QString::fromStdString(utf8Path)).suffix().toLower();
    const std::string forced = QSettings("Quill", "Quill").value(QStringLiteral("langAssoc/") + ext).toString().toStdString();
    if (!forced.empty()) {
        lexer = forced;
        label = forced;
    }
    // Linguagem definida pelo usuário para a extensão: realce próprio, sem lexer do Lexilla.
    userLanguages_ = Udl::loadAll();
    std::string userLanguageName;
    if (const Udl::UserLanguage* udl = Udl::findByExtension(userLanguages_, ext.toStdString())) {
        lexer = "null";
        label = udl->name;
        userLanguageName = udl->name;
    }
    doc.language = label;
    docs_[editor] = doc;

    editor->send(SCI_SETCODEPAGE, SC_CP_UTF8, 0);
    editor->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>(file.utf8.c_str()));
    editor->send(SCI_EMPTYUNDOBUFFER, 0, 0);
    editor->send(SCI_SETEOLMODE, scintillaEolMode(file.eol), 0);
    editor->send(SCI_SETSAVEPOINT, 0, 0);
    clearChangeHistory(editor);  // carregar o texto não é alteração do usuário
    if (!userLanguageName.empty()) {
        docs_[editor].userLanguage = userLanguageName;
        restyleUserLanguage(editor);
    }
    if (lexer != "null" && !isLargeDocument(editor)) {
        Scintilla::ILexer5* lx = CreateLexer(lexer.c_str());
        editor->send(SCI_SETILEXER, 0, reinterpret_cast<intptr_t>(lx));
        LangKeywords::apply(editor, docs_[editor].language);  // listas de palavras-chave (langs.xml)
        applyLexerStyles(editor);
    }

    // Como no Notepad++: o único documento vazio e sem nome some quando um arquivo é aberto.
    ScintillaEditBase* emptyUntitled = nullptr;
    if (tabs_->count() == 1) {
        ScintillaEditBase* only = editorAt(0);
        const auto found = docs_.find(only);
        if (only && found != docs_.end() && found->second.path.empty() && !found->second.dirty && only->send(SCI_GETLENGTH, 0, 0) == 0) {
            emptyUntitled = only;
        }
    }
    tabs_->addTab(editor, "");
    tabs_->setCurrentWidget(editor);
    if (emptyUntitled) closeTab(indexOf(emptyUntitled));
    updateTab(editor);
    updateStatus();
    addRecent(utf8Path);
    watchPath(utf8Path);
    notifyPlugins(NPPN_FILEOPENED);
    return true;
}

bool MainWindow::saveEditor(ScintillaEditBase* editor, const std::string& path) {
    if (saveForbidden_) return false;  // -fullReadOnlySavingForbidden: nada é gravado
    auto it = docs_.find(editor);
    if (it == docs_.end()) return false;
    Document& doc = it->second;

    const intptr_t length = editor->send(SCI_GETLENGTH, 0, 0);
    std::string text(static_cast<size_t>(length) + 1, '\0');
    editor->send(SCI_GETTEXT, static_cast<uintptr_t>(length) + 1, reinterpret_cast<intptr_t>(text.data()));
    text.resize(static_cast<size_t>(length));

    TextFile out = doc.format;
    out.utf8 = text;
    out.eol = eolFromScintilla(static_cast<int>(editor->send(SCI_GETEOLMODE, 0, 0)));

    const int index = indexOf(editor);
    if (index >= 0) notifyPlugins(NPPN_FILEBEFORESAVE, static_cast<uintptr_t>(index));
    QDir().mkpath(QFileInfo(QString::fromStdString(path)).absolutePath());  // cria a pasta do destino, se faltar
    const int backupMode = Prefs::number("backupOnSave");  // 0 nada, 1 simples (.bak), 2 detalhada (com data)
    if (backupMode > 0 && QFileInfo::exists(QString::fromStdString(path))) {
        const QFileInfo info(QString::fromStdString(path));
        // NppIO.cpp (fileSaveBackup): a pasta personalizada só vale com _useDir (useCustumDir) e caminho não vazio.
        QString folder = Prefs::flag("useCustumDir") ? Prefs::value("backupDir").toString() : QString();
        if (folder.isEmpty()) folder = backupMode == 2 ? info.absolutePath() + QStringLiteral("/nppBackup") : info.absolutePath();
        QDir().mkpath(folder);
        const QString name = backupMode == 2 ? info.fileName() + QDateTime::currentDateTime().toString("_yyyy-MM-dd_hhmmss") + QStringLiteral(".bak")
                                             : info.fileName() + QStringLiteral(".bak");
        QFile::remove(folder + "/" + name);
        QFile::copy(info.absoluteFilePath(), folder + "/" + name);
    }
    std::string error;
    if (!writeTextFile(path, out, error)) {
        // Em teste não abre janela: um aviso modal travaria o autoteste (sistema só de leitura, disco cheio).
        if (!qEnvironmentVariableIsSet("QUILL_HEADLESS")) QMessageBox::warning(this, tr("Quill"), QString::fromStdString(error));
        return false;
    }
    const bool pathChanged = doc.path != path;
    doc.path = path;
    doc.format = out;
    editor->send(SCI_SETSAVEPOINT, 0, 0);
    if (pathChanged && editor == currentEditor()) {
        // Notepad++ (Buffer.cpp, Buffer::setFileName): ao mudar o nome do arquivo (Salvar como, Renomear), a linguagem é redetectada pela
        // extensão nova; se a extensão não é reconhecida, a linguagem atual fica.
        std::string label;
        const std::string lexer = languageForPath(path, label);
        if (label != "Normal text" && label != doc.language) setLanguage(lexer, label);
    }
    updateTab(editor);
    updateStatus();
    if (tray_ && tray_->isVisible()) tray_->showMessage(tr("Quill"), tr("Saved: %1").arg(QString::fromStdString(path)));
    markSavedChanges(editor);  // as alterações salvas passam a verde e continuam no histórico
    notifyPlugins(NPPN_FILESAVED, static_cast<uintptr_t>(indexOf(editor)));  // o ID do buffer é o índice da aba
    return true;
}

bool MainWindow::saveCurrent() {
    ScintillaEditBase* editor = currentEditor();
    if (!editor) return false;
    const Document& doc = docs_.at(editor);
    if (doc.path.empty()) return saveCurrentAs();
    return saveEditor(editor, doc.path);
}

bool MainWindow::saveCurrentAs() {
    const QString path = External::saveFile(this, tr("Save As"));
    if (path.isEmpty()) return false;
    return saveCurrentTo(path);
}

bool MainWindow::saveCurrentTo(const QString& path) {
    ScintillaEditBase* editor = currentEditor();
    if (!editor) return false;
    return saveEditor(editor, QFileInfo(path).absoluteFilePath().toStdString());
}

bool MainWindow::promptSaveIfDirty(ScintillaEditBase* editor) {
    auto it = docs_.find(editor);
    if (it == docs_.end() || !it->second.dirty) return true;
    if (sharesDocument(editor)) return true;  // outra vista ainda mostra o mesmo documento: nada se perde

    QMessageBox box(this);
    box.setWindowTitle(tr("Quill"));
    box.setText(tr("Save changes to this document?"));
    QPushButton* save = box.addButton(tr("&Save"), QMessageBox::AcceptRole);
    QPushButton* discard = box.addButton(tr("&Don't Save"), QMessageBox::DestructiveRole);
    box.addButton(QMessageBox::Cancel);
    box.exec();
    if (box.clickedButton() == save) {
        if (it->second.path.empty()) {
            const QString path = External::saveFile(this, tr("Save As"));
            if (path.isEmpty()) return false;
            return saveEditor(editor, QFileInfo(path).absoluteFilePath().toStdString());
        }
        return saveEditor(editor, it->second.path);
    }
    return box.clickedButton() == discard;
}

bool MainWindow::closeTab(int index) {
    if (index < 0) return false;
    ScintillaEditBase* editor = qobject_cast<ScintillaEditBase*>(tabs_->widget(index));
    if (!editor) return false;
    if (!promptSaveIfDirty(editor)) return false;

    if (!docs_.at(editor).path.empty()) closedPaths_.push_back(docs_.at(editor).path);
    notifyPlugins(NPPN_FILEBEFORECLOSE, static_cast<uintptr_t>(index));
    tabs_->removeTab(index);
    docs_.erase(editor);
    pinned_.erase(editor);
    changeLines_.erase(editor);
    tabColorIds_.erase(editor);
    editor->deleteLater();
    notifyPlugins(NPPN_FILECLOSED);
    if (tabs_->count() == 0 && !closingAll_) {  // a última aba: sai (Preferências) ou abre um documento novo, como o Notepad++
        if (Prefs::flag("tabExitOnLast") && !std::getenv("QUILL_HEADLESS")) QTimer::singleShot(0, this, [this]() { close(); });
        else newDocument();
    }
    updateStatus();
    return true;
}

bool MainWindow::closeAll() {
    while (subTabs_ && subTabs_->count() > 0) {
        if (!closeSubTab(subTabs_->count() - 1)) return false;
    }
    closingAll_ = true;
    while (tabs_->count() > 0) {
        if (!closeTab(tabs_->count() - 1)) {
            closingAll_ = false;
            return false;
        }
    }
    closingAll_ = false;
    newDocument();
    return true;
}

void MainWindow::closeEvent(QCloseEvent* event) {
    {   // tamanho, posição e painéis da janela para a próxima abertura
        QSettings window("Quill", "Quill");
        window.setValue("window/geometry", saveGeometry());
        window.setValue("window/state", saveState());
    }
    notifyPlugins(NPPN_BEFORESHUTDOWN);
    if (sessionEnabled_) saveSession();
    if (sessionEnabled_ && QSettings("Quill", "Quill").value("hotExit", true).toBool()) {
        // Com a sessão lembrada, os textos não salvos ficam na cópia da sessão e voltam na próxima abertura: sem perguntar.
        markAllSavedForTests();
        notifyPlugins(NPPN_SHUTDOWN);
        event->accept();
        return;
    }
    if (closeAll()) {
        notifyPlugins(NPPN_SHUTDOWN);
        event->accept();
    } else {
        notifyPlugins(NPPN_CANCELSHUTDOWN);  // o usuário cancelou o fechamento
        event->ignore();
    }
}

QString MainWindow::cloudLinkFile() { return QDir::homePath() + QStringLiteral("/.config/quill/cloudLink.txt"); }

QString MainWindow::cloudFolder() {
    QFile file(cloudLinkFile());
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return {};
    const QString folder = QString::fromUtf8(file.readLine()).trimmed();
    return QDir(folder).exists() ? folder : QString();
}

bool MainWindow::isScintillaHandle(void* handle) const {
    const auto h = reinterpret_cast<uintptr_t>(handle);
    if (h == 1 || h == 2) return true;
    for (ScintillaEditBase* e : pluginEditors_) if (e == handle) return true;
    return false;
}

intptr_t MainWindow::sendToScintilla(void* handle, unsigned int message, uintptr_t wParam, intptr_t lParam) {
    const auto h = reinterpret_cast<uintptr_t>(handle);
    ScintillaEditBase* target = nullptr;
    if (h == 1) target = currentEditor();
    else if (h == 2) target = otherView_ ? otherView_ : currentEditor();
    else for (ScintillaEditBase* e : pluginEditors_) if (e == handle) target = e;
    return target ? target->send(message, wParam, lParam) : 0;
}

void* MainWindow::createScintillaHandle() {
    ScintillaEditBase* editor = new ScintillaEditBase(this);
    editor->hide();
    pluginEditors_.push_back(editor);
    return editor;
}

void MainWindow::addScnModifiedFlags(unsigned long flags) {
    scnModifiedFlags_ |= flags;  // quais SCN_MODIFIED chegam aos plugins
}

void MainWindow::updateTab(ScintillaEditBase* editor) {
    QTabWidget* tabsHere = tabsOf(editor);
    const int index = tabsHere->indexOf(editor);
    if (index < 0) return;
    // docs_.at() lançaria exceção aqui e derrubaria o programa (core dump); um editor sem documento é um erro registrado.
    if (docs_.count(editor) == 0) {
        qWarning() << "updateTab: editor sem documento registrado";
        return;
    }
    const Document& doc = docs_.at(editor);
    QString name = !doc.path.empty()                ? QFileInfo(QString::fromStdString(doc.path)).fileName()
                   : !doc.untitledName.empty()      ? QString::fromStdString(doc.untitledName)
                                                    : tr("Untitled %1").arg(doc.untitled);
    if (doc.path.empty() && doc.untitledName.empty() && Prefs::flag("useContentAsTabName") && editor->send(SCI_GETLENGTH, 0, 0) > 0) {
        const intptr_t end = editor->send(SCI_GETLINEENDPOSITION, 0, 0);
        const int wanted = static_cast<int>(qMin<intptr_t>(end, 40));
        QByteArray first(wanted + 1, '\0');  // +1: o Scintilla grava o terminador no fim do intervalo pedido
        Sci_TextRangeFull range{};
        range.chrg.cpMin = 0;
        range.chrg.cpMax = wanted;
        range.lpstrText = first.data();
        editor->send(SCI_GETTEXTRANGEFULL, 0, reinterpret_cast<intptr_t>(&range));
        const QString line = QString::fromUtf8(first.constData()).trimmed();
        if (!line.isEmpty()) name = line;
    }
    if (doc.dirty) name += "*";
    const int maxLabel = Prefs::number("tabCompactLabelLen");  // Preferências: tamanho máximo do título da aba (0: sem limite)
    const QString full = name;
    if (maxLabel > 0 && name.size() > maxLabel) name = name.left(maxLabel - 1) + QStringLiteral("…");
    {   // Ícone de estado: disco azul (salvo), vermelho (alterado) e cadeado (somente leitura), como o Notepad++.
        static QIcon saved, modified, locked;
        if (saved.isNull()) {
            auto disk = [](const QColor& body) {
                QPixmap pm(16, 16);
                pm.fill(Qt::transparent);
                QPainter p(&pm);
                p.setRenderHint(QPainter::Antialiasing);
                p.setPen(QPen(body.darker(150), 1));
                p.setBrush(body);
                p.drawRoundedRect(QRectF(1.5, 1.5, 13, 13), 2, 2);
                p.setBrush(Qt::white);
                p.setPen(Qt::NoPen);
                p.drawRect(QRectF(4, 2.5, 8, 4.5));
                p.setBrush(body.darker(130));
                p.drawRect(QRectF(4, 9.5, 8, 4));
                return QIcon(pm);
            };
            saved = disk(QColor(40, 110, 220));
            modified = disk(QColor(220, 40, 40));
            QPixmap pm(16, 16);
            pm.fill(Qt::transparent);
            QPainter p(&pm);
            p.setRenderHint(QPainter::Antialiasing);
            p.setPen(QPen(QColor(90, 90, 90), 1.6));
            p.setBrush(Qt::NoBrush);
            p.drawArc(QRectF(4.5, 1.5, 7, 8), 0, 180 * 16);
            p.setPen(QPen(QColor(60, 60, 60), 1));
            p.setBrush(QColor(230, 190, 40));
            p.drawRoundedRect(QRectF(3, 7, 10, 7.5), 1.5, 1.5);
            locked = QIcon(pm);
        }
        const bool readOnly = editor->send(SCI_GETREADONLY, 0, 0) != 0;
        tabsHere->setTabIcon(index, Prefs::flag("tabNoIcons") ? QIcon() : (readOnly ? locked : (doc.dirty ? modified : saved)));
    }
    updateCloseButtons();
    tabsHere->setTabText(index, name);
    if (name != full) tabsHere->setTabToolTip(index, doc.path.empty() ? full : QString::fromStdString(doc.path));
    tabsHere->setTabToolTip(index, doc.path.empty() ? full : QString::fromStdString(doc.path));
}

void MainWindow::updateStatus() {
    ScintillaEditBase* editor = currentEditor();
    if (!editor) {
        posLabel_->clear();
        lengthLabel_->clear();
        eolLabel_->clear();
        encodingLabel_->clear();
        modeLabel_->clear();
        languageLabel_->clear();
        return;
    }
    const Document& doc = docs_.at(editor);
    const intptr_t pos = editor->send(SCI_GETCURRENTPOS, 0, 0);
    const intptr_t line = editor->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(pos), 0);
    const intptr_t col = pos - editor->send(SCI_POSITIONFROMLINE, static_cast<uintptr_t>(line), 0) + 1;
    const intptr_t length = editor->send(SCI_GETLENGTH, 0, 0);
    const intptr_t lines = editor->send(SCI_GETLINECOUNT, 0, 0);

    posLabel_->setText(tr("Ln : %1    Col : %2").arg(line + 1).arg(col));
    lengthLabel_->setText(tr("length : %1    lines : %2").arg(length).arg(lines));
    eolLabel_->setText(eolLabelFor(eolFromScintilla(static_cast<int>(editor->send(SCI_GETEOLMODE, 0, 0)))));
    languageLabel_->setText(QString::fromStdString(doc.language));
    for (const QPointer<QAction>& la : langActions_)  // o item da linguagem do documento fica marcado (tique)
        if (la) la->setChecked(la->property("langLabel").toString() == QString::fromStdString(doc.language));
    setTitleSuffix(titleSuffix_);  // o título acompanha o documento atual
    encodingLabel_->setText(encodingLabelFor(doc.format));
    modeLabel_->setText(editor->send(SCI_GETOVERTYPE, 0, 0) ? "OVR" : "INS");
}

ScintillaEditBase* MainWindow::currentEditor() const {
    if (activeSub_ && subViewVisible()) {
        if (auto* e = qobject_cast<ScintillaEditBase*>(subTabs_->currentWidget())) return e;
    }
    return qobject_cast<ScintillaEditBase*>(tabs_->currentWidget());
}

int MainWindow::tabCount() const {
    return tabs_->count();
}

const Document* MainWindow::documentFor(ScintillaEditBase* editor) const {
    auto it = docs_.find(editor);
    return it == docs_.end() ? nullptr : &it->second;
}

int MainWindow::indexOf(ScintillaEditBase* editor) const {
    return tabs_->indexOf(editor);
}

// ---------------------------------------------------------------- menu Exibir

// ScintillaEditView::foldLevel / foldIndentationBasedLevel / fold (ScintillaEditView.cpp). "level" é 1-based como o item de menu;
// o Notepad++ passa level-1. Linguagens de dobra por recuo (Python, YAML, VB, Haskell, Nim, CoffeeScript) contam a profundidade
// pela pilha de cabeçalhos, e os filhos de um cabeçalho do nível pedido são pulados.
void MainWindow::foldLine(ScintillaEditBase* e, intptr_t line, bool collapse) {
    if (e->send(SCI_GETENDSTYLED, 0, 0) < e->send(SCI_GETTEXTLENGTH, 0, 0)) e->send(SCI_COLOURISE, 0, -1);
    intptr_t header = line;
    if (!(e->send(SCI_GETFOLDLEVEL, static_cast<uintptr_t>(line), 0) & SC_FOLDLEVELHEADERFLAG)) {
        header = e->send(SCI_GETFOLDPARENT, static_cast<uintptr_t>(line), 0);
        if (header < 0) return;
    }
    const bool folded = e->send(SCI_GETFOLDEXPANDED, static_cast<uintptr_t>(header), 0) == 0;
    if (folded != collapse) e->send(SCI_TOGGLEFOLD, static_cast<uintptr_t>(header), 0);
}

void MainWindow::foldLevel(ScintillaEditBase* e, int level, bool expand) {
    const bool collapse = !expand;
    const intptr_t lines = e->send(SCI_GETLINECOUNT, 0, 0);
    char lexName[64] = {0};
    e->send(SCI_GETLEXERLANGUAGE, 0, reinterpret_cast<intptr_t>(lexName));
    const std::string lex = lexName;
    const bool byIndent = lex == "python" || lex == "coffeescript" || lex == "haskell" || lex == "nimrod" || lex == "vb" || lex == "yaml";
    if (byIndent) {
        std::vector<intptr_t> stack;
        for (intptr_t line = 0; line < lines; ++line) {
            intptr_t lvl = e->send(SCI_GETFOLDLEVEL, static_cast<uintptr_t>(line), 0);
            if (!(lvl & SC_FOLDLEVELHEADERFLAG)) continue;
            lvl &= SC_FOLDLEVELNUMBERMASK;
            while (!stack.empty() && lvl <= stack.back()) stack.pop_back();
            stack.push_back(lvl);
            if (static_cast<int>(stack.size()) == level) {
                foldLine(e, line, collapse);
                line = e->send(SCI_GETLASTCHILD, static_cast<uintptr_t>(line), -1);  // os filhos ficam de fora
            }
        }
        return;
    }
    for (intptr_t line = 0; line < lines; ++line) {
        const intptr_t lvl = e->send(SCI_GETFOLDLEVEL, static_cast<uintptr_t>(line), 0);
        if ((lvl & SC_FOLDLEVELHEADERFLAG) && ((lvl - SC_FOLDLEVELBASE) & SC_FOLDLEVELNUMBERMASK) == level - 1) foldLine(e, line, collapse);
    }
}

// Cor da aba atual: um só caminho (setTabColorId), o mesmo do menu da aba e da API de plugins (NPPM_GETTABCOLORID).
void MainWindow::setTabColour(int colour) {
    setTabColorId(-1, colour);
}

bool MainWindow::toggleTabBarOption(const char* which) {
    const std::string w = which;
    QSettings settings("Quill", "Quill");
    if (w == "topbar") {
        settings.setValue("tabBottom", !settings.value("tabBottom", false).toBool());
    } else if (w == "closebutton") {
        settings.setValue("tabCloseButton", !settings.value("tabCloseButton", true).toBool());
    }
    applyWindowPreferences();
    return true;
}

void MainWindow::createViewMenu() {
    QMenu* view = addTopMenu(menuBar(), "&View");
    auto act = [view](const QString& text, const QKeySequence& key, auto slot, bool checkable = false) {
        QAction* a = new QAction(text, view);
        a->setShortcut(key);
        a->setCheckable(checkable);
        QObject::connect(a, &QAction::triggered, view, slot);
        view->addAction(a);
        return a;
    };
    auto onEditor = [this](auto fn) {
        return [this, fn]() {
            if (ScintillaEditBase* e = currentEditor()) fn(e);
        };
    };

    // Zoom.
    act(tr("Zoom &In"), QKeySequence::ZoomIn, onEditor([](ScintillaEditBase* e) { e->send(SCI_ZOOMIN, 0, 0); }));
    act(tr("Zoom &Out"), QKeySequence::ZoomOut, onEditor([](ScintillaEditBase* e) { e->send(SCI_ZOOMOUT, 0, 0); }));
    act(tr("&Restore Default Zoom"), QKeySequence(Qt::CTRL | Qt::Key_0), onEditor([](ScintillaEditBase* e) { e->send(SCI_SETZOOM, 0, 0); }));
    view->addSeparator();

    // Caracteres e quebras.
    act(tr("Align Wrapped Lines"), QKeySequence(), onEditor([](ScintillaEditBase* e) {
        e->send(SCI_SETWRAPINDENTMODE, SC_WRAPINDENT_SAME, 0);
    }));
    act(tr("Default Wrapped Lines Indent"), QKeySequence(), onEditor([](ScintillaEditBase* e) {
        e->send(SCI_SETWRAPINDENTMODE, SC_WRAPINDENT_FIXED, 0);
    }));
    // Notepad++ (NppCommands.cpp, IDM_VIEW_ALL_CHARACTERS): o item está marcado quando espaço, fim de linha, não imprimíveis e
    // controles/EOL Unicode estão todos ligados; o comando liga os quatro, ou desliga os quatro se já estavam todos ligados.
    act(tr("Show All Characters"), QKeySequence(), [this]() {
        ScintillaEditBase* e = currentEditor();
        if (!e) return;
        const bool tudo = e->send(SCI_GETVIEWWS, 0, 0) != SCWS_INVISIBLE && e->send(SCI_GETVIEWEOL, 0, 0) != 0
                          && invisibleCharsFlag("npcShow", false) && invisibleCharsFlag("ccUniEolShow", true);
        const bool on = !tudo;
        setViewFlag("whiteSpaceShow", on);
        setViewFlag("eolShow", on);
        setInvisibleCharsFlag("npcShow", on);
        setInvisibleCharsFlag("ccUniEolShow", on);
    });
    act(tr("Show Space and Tab"), QKeySequence(), onEditor([this](ScintillaEditBase* e) {
        setViewFlag("whiteSpaceShow", e->send(SCI_GETVIEWWS, 0, 0) == SCWS_INVISIBLE);
    }), true);
    act(tr("Show End of Line"), QKeySequence(), onEditor([this](ScintillaEditBase* e) {
        setViewFlag("eolShow", e->send(SCI_GETVIEWEOL, 0, 0) == 0);
    }), true);
    act(tr("Word Wrap"), QKeySequence(), onEditor([](ScintillaEditBase* e) {
        e->send(SCI_SETWRAPMODE, e->send(SCI_GETWRAPMODE, 0, 0) == SC_WRAP_NONE ? SC_WRAP_WORD : SC_WRAP_NONE, 0);
    }), true);
    act(tr("Wrap Symbol"), QKeySequence(), onEditor([this](ScintillaEditBase* e) {
        setViewFlag("wrapSymbolShow", e->send(SCI_GETWRAPVISUALFLAGS, 0, 0) == 0);
    }), true);
    act(tr("Indent Guide"), QKeySequence(), onEditor([this](ScintillaEditBase* e) {
        setViewFlag("indentGuideLine", e->send(SCI_GETINDENTATIONGUIDES, 0, 0) == SC_IV_NONE);
    }), true);
    act(tr("Line Numbers"), QKeySequence(), onEditor([](ScintillaEditBase* e) {
        e->send(SCI_SETMARGINWIDTHN, 0, e->send(SCI_GETMARGINWIDTHN, 0, 0) ? 0 : 40);
    }), true);
    act(tr("Symbol Margin"), QKeySequence(), onEditor([](ScintillaEditBase* e) {
        e->send(SCI_SETMARGINWIDTHN, 1, e->send(SCI_GETMARGINWIDTHN, 1, 0) ? 0 : 16);
    }), true);
    act(tr("Fold Margin"), QKeySequence(), onEditor([](ScintillaEditBase* e) {
        e->send(SCI_SETMARGINWIDTHN, 2, e->send(SCI_GETMARGINWIDTHN, 2, 0) ? 0 : 16);
    }), true);
    act(tr("Current Line Highlighting"), QKeySequence(), onEditor([](ScintillaEditBase* e) {
        e->send(SCI_SETCARETLINEVISIBLE, e->send(SCI_GETCARETLINEVISIBLE, 0, 0) ? 0 : 1, 0);
    }), true);
    act(tr("Edge Line: None"), QKeySequence(), onEditor([](ScintillaEditBase* e) {
        e->send(SCI_SETEDGEMODE, EDGE_NONE, 0);
    }));
    view->addSeparator();

    // Dobras (precisam de um lexer com níveis de dobra; ver F4).
    QMenu* fold = view->addMenu(tr("Folding"));
    auto foldAct = [fold](const QString& text, auto slot) {
        QAction* a = new QAction(text, fold);
        QObject::connect(a, &QAction::triggered, fold, slot);
        fold->addAction(a);
    };
    // Fold/Unfold Current: ScintillaEditView::foldCurrentPos -> fold(linha atual): numa linha dentro do bloco, dobra o cabeçalho pai.
    // NppCommands.cpp: com _enableFoldCmdToggable os dois comandos alternam: o modo vem de isCurrentLineFolded (cabeçalho da linha, ou o pai dela).
    auto foldCurrent = [this](bool collapse) {
        ScintillaEditBase* e = currentEditor();
        if (!e) return;
        const intptr_t line = e->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(e->send(SCI_GETCURRENTPOS, 0, 0)), 0);
        if (Prefs::flag("enableFoldCmdToggable")) {
            if (e->send(SCI_GETENDSTYLED, 0, 0) < e->send(SCI_GETTEXTLENGTH, 0, 0)) e->send(SCI_COLOURISE, 0, -1);
            intptr_t header = line;
            bool folded = false;
            if (!(e->send(SCI_GETFOLDLEVEL, static_cast<uintptr_t>(line), 0) & SC_FOLDLEVELHEADERFLAG)) header = e->send(SCI_GETFOLDPARENT, static_cast<uintptr_t>(line), 0);
            if (header != -1) folded = e->send(SCI_GETFOLDEXPANDED, static_cast<uintptr_t>(header), 0) == 0;
            collapse = !folded;
        }
        foldLine(e, line, collapse);
    };
    foldAct(tr("Fold Current"), [foldCurrent]() { foldCurrent(true); });
    foldAct(tr("Unfold Current"), [foldCurrent]() { foldCurrent(false); });
    // Fold All: ScintillaEditView::foldAll -> SCI_FOLDALL com SC_FOLDACTION_CONTRACT_EVERY_LEVEL (dobra também os blocos de dentro);
    // desdobrar tudo mostra o cursor (SCI_SCROLLCARET).
    foldAct(tr("Fold All"), [this]() {
        if (auto* e = currentEditor()) e->send(SCI_FOLDALL, SC_FOLDACTION_CONTRACT | SC_FOLDACTION_CONTRACT_EVERY_LEVEL, 0);
    });
    foldAct(tr("Unfold All"), [this]() {
        if (auto* e = currentEditor()) {
            e->send(SCI_FOLDALL, SC_FOLDACTION_EXPAND | SC_FOLDACTION_CONTRACT_EVERY_LEVEL, 0);
            e->send(SCI_SCROLLCARET, 0, 0);
        }
    });
    fold->addSeparator();
    for (int level = 1; level <= 8; ++level) {
        foldAct(tr("Fold Level %1").arg(level), [this, level]() {
            if (auto* e = currentEditor()) foldLevel(e, level, false);
        });
    }
    fold->addSeparator();
    for (int level = 1; level <= 8; ++level) {
        foldAct(tr("Unfold Level %1").arg(level), [this, level]() {
            if (auto* e = currentEditor()) foldLevel(e, level, true);
        });
    }

    // Janela.
    view->addSeparator();
    // Notepad++ (NppCommands.cpp): tela cheia e Post-It só valem fora do modo sem distrações; o modo sem distrações só
    // entra ou sai quando tela cheia e Post-It estão os dois ligados ou os dois desligados.
    act(tr("Full Screen Toggle"), QKeySequence(Qt::Key_F11), [this]() {
        if (!distractionFree_) fullScreenToggle();
    });
    act(tr("Always on Top"), QKeySequence(), [this]() {
        setWindowFlag(Qt::WindowStaysOnTopHint, !(windowFlags() & Qt::WindowStaysOnTopHint));
        show();
    }, true);
    act(tr("Distraction Free Mode"), QKeySequence(), [this]() {
        if ((distractionFree_ && fullScreen_ && postIt_) || (!distractionFree_ && !fullScreen_ && !postIt_)) distractionFreeToggle();
    }, true);

    // Abas.
    view->addSeparator();
    act(tr("Next Tab"), QKeySequence(Qt::CTRL | Qt::Key_Tab), [this]() { switchTabByUse(true); });
    act(tr("Previous Tab"), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Tab), [this]() { switchTabByUse(false); });
    // Notepad++ (NppCommands.cpp, IDM_VIEW_GOTO_START -> _pDocTab->tabToStart()): MOVE a aba atual para a primeira posição.
    act(tr("Move to First Tab"), QKeySequence(), [this]() {
        const int i = tabs_->currentIndex();
        if (i > 0) tabs_->tabBar()->moveTab(i, 0);
    });
    // Como no Notepad++: "1st Tab".."9th Tab" vão para a aba daquele número; "First Tab" e "Last Tab" são comandos
    // à parte, que vão para a primeira e para a última, qualquer que seja a quantidade de abas.
    for (int i = 1; i <= 9; ++i) {
        act(tr("Switch to Tab %1").arg(i), QKeySequence(Qt::ALT | (Qt::Key_1 + i - 1)), [this, i]() {
            const int n = tabs_->count();
            if (n == 0) return;
            tabs_->setCurrentIndex(std::min(i - 1, n - 1));
        });
    }
    act(tr("Switch to First Tab"), QKeySequence(), [this]() { if (tabs_->count()) tabs_->setCurrentIndex(0); });
    act(tr("Switch to Last Tab"), QKeySequence(), [this]() { if (tabs_->count()) tabs_->setCurrentIndex(tabs_->count() - 1); });
    act(tr("Move Tab Forward"), QKeySequence(), [this]() {
        const int i = tabs_->currentIndex();
        if (i >= 0 && i + 1 < tabs_->count()) tabs_->tabBar()->moveTab(i, i + 1);
    });
    act(tr("Move Tab to End"), QKeySequence(), [this]() {
        const int i = tabs_->currentIndex();
        if (i >= 0 && i + 1 < tabs_->count()) tabs_->tabBar()->moveTab(i, tabs_->count() - 1);
    });
    act(tr("Move Tab Backward"), QKeySequence(), [this]() {
        const int i = tabs_->currentIndex();
        if (i > 0) tabs_->tabBar()->moveTab(i, i - 1);
    });
    QMenu* colours = view->addMenu(tr("Tab Colour"));
    const char* names[] = {"Colour 1", "Colour 2", "Colour 3", "Colour 4", "Colour 5"};
    for (int c = 0; c < 5; ++c) {
        QAction* a = new QAction(tr(names[c]), colours);
        QObject::connect(a, &QAction::triggered, colours, [this, c]() { setTabColour(c); });
        colours->addAction(a);
    }
    QAction* none = new QAction(tr("None"), colours);
    QObject::connect(none, &QAction::triggered, colours, [this]() { setTabColour(-1); });
    colours->addAction(none);
    act(tr("Tab Bar at Bottom"), QKeySequence(), [this]() { toggleTabBarOption("topbar"); }, true);
    act(tr("Tab Close Button"), QKeySequence(), [this]() { toggleTabBarOption("closebutton"); }, true);
}

bool MainWindow::triggerAction(const QString& text) {
    const QString wanted = QString(text).remove('&');
    for (QAction* action : findChildren<QAction*>()) {
        if (QString(action->text()).remove('&') == wanted || QString(commandKey(action)).remove('&') == wanted) {
            action->trigger();
            return true;
        }
    }
    return false;
}

// ---------------------------------------------------------------- menu Formatar

void MainWindow::setDocumentEncoding(const std::string& iconvName, bool bom) {
    ScintillaEditBase* e = currentEditor();
    if (!e) return;
    auto it = docs_.find(e);
    if (it == docs_.end()) return;
    it->second.format.encoding = iconvName;
    it->second.format.bom = bom;
    updateStatus();
}

// "Encode in": relê o arquivo com a codificação escolhida, sem converter o conteúdo. Documento sem arquivo ou com
// alterações só muda a codificação em que será salvo.
bool MainWindow::reopenWithEncoding(const std::string& iconvName, bool bom) {
    ScintillaEditBase* e = currentEditor();
    auto it = e ? docs_.find(e) : docs_.end();
    if (it == docs_.end()) return false;
    if (it->second.path.empty() || it->second.dirty) {
        setDocumentEncoding(iconvName, bom);
        return false;
    }
    TextFile file;
    std::string error;
    if (!readTextFileAs(it->second.path, iconvName, file, error)) return false;
    e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>(file.utf8.c_str()));
    e->send(SCI_EMPTYUNDOBUFFER, 0, 0);
    e->send(SCI_SETSAVEPOINT, 0, 0);
    clearChangeHistory(e);
    it->second.format = file;
    it->second.dirty = false;
    updateTab(e);
    updateStatus();
    return true;
}

void MainWindow::addEncodingActions(QMenu* menu, const std::vector<EncodingChoice>& list, bool reinterpret) {
    for (const EncodingChoice& choice : list) {
        QAction* a = new QAction(QString::fromUtf8(choice.label), menu);
        const std::string name = choice.iconv;
        const bool bom = choice.bom;
        QObject::connect(a, &QAction::triggered, menu, [this, name, bom, reinterpret]() {
            if (reinterpret) {
                reopenWithEncoding(name, bom);
            } else {
                setDocumentEncoding(name, bom);
            }
        });
        menu->addAction(a);
    }
}

void MainWindow::createFormatMenu() {
    QMenu* format = addTopMenu(menuBar(), "F&ormat");

    // Fim de linha.
    QMenu* eol = format->addMenu(tr("Line Ending"));
    auto eolAction = [this, eol](const QString& text, int mode) {
        QAction* a = new QAction(text, eol);
        QObject::connect(a, &QAction::triggered, eol, [this, mode]() {
            if (ScintillaEditBase* e = currentEditor()) {
                e->send(SCI_CONVERTEOLS, mode, 0);
                e->send(SCI_SETEOLMODE, mode, 0);
                updateStatus();
            }
        });
        eol->addAction(a);
    };
    eolAction(tr("Windows (CR LF)"), SC_EOL_CRLF);
    eolAction(tr("Unix (LF)"), SC_EOL_LF);
    eolAction(tr("Macintosh (CR)"), SC_EOL_CR);

    // Codificações (Codificar em), por família.
    QMenu* encode = format->addMenu(tr("Encode in"));
    const auto& all = encodingChoices();
    auto family = [&](const char* title, auto pred) {
        QMenu* sub = encode->addMenu(tr(title));
        std::vector<EncodingChoice> items;
        for (const auto& c : all) {
            if (pred(c.idm)) items.push_back(c);
        }
        addEncodingActions(sub, items, true);  // "Encode in" relê o arquivo
    };
    family("Windows", [](const char* n) { return std::string(n).find("WIN_") != std::string::npos; });
    family("ISO 8859", [](const char* n) { return std::string(n).find("ISO_8859") != std::string::npos; });
    family("OEM (DOS)", [](const char* n) { return std::string(n).find("DOS_") != std::string::npos; });
    family("Asian and Cyrillic", [](const char* n) {
        const std::string s = n;
        return s.find("BIG5") != std::string::npos || s.find("GB2312") != std::string::npos ||
               s.find("SHIFT_JIS") != std::string::npos || s.find("EUC_KR") != std::string::npos ||
               s.find("KOREAN") != std::string::npos || s.find("TIS_620") != std::string::npos ||
               s.find("KOI8") != std::string::npos || s.find("MAC_CYRILLIC") != std::string::npos;
    });
    family("Unicode and ANSI", [](const char* n) {
        const std::string s = n;
        return s == "IDM_FORMAT_UTF_8" || s == "IDM_FORMAT_AS_UTF_8" || s == "IDM_FORMAT_UTF_16LE" ||
               s == "IDM_FORMAT_UTF_16BE" || s == "IDM_FORMAT_ANSI";
    });

    QMenu* convert = format->addMenu(tr("Convert to"));
    addEncodingActions(convert, convertChoices());
}

// ---------------------------------------------------------------- menu Linguagem

void MainWindow::setLanguage(const std::string& lexer, const std::string& label) {
    ScintillaEditBase* e = currentEditor();
    if (!e) return;
    if (lexer == "null") {
        e->send(SCI_SETILEXER, 0, 0);
    } else {
        void* external = ExternalLexers::create(lexer);  // lexer de uma biblioteca em ~/.local/share/quill/lexers
        e->send(SCI_SETILEXER, 0, reinterpret_cast<intptr_t>(external ? external : CreateLexer(lexer.c_str())));
    }
    auto it = docs_.find(e);
    if (it != docs_.end()) {
        it->second.language = label;
        it->second.userLanguage.clear();  // uma linguagem do Lexilla substitui a definida pelo usuário
        if (lexer == "null" && Udl::findByName(userLanguages_, label)) it->second.userLanguage = label;  // definição interna
    }
    applyLanguageTabSettings(e, QString::fromStdString(label));
    if (lexer != "null") LangKeywords::apply(e, label);  // listas de palavras-chave (langs.xml)
    applyLexerStyles(e);
    e->send(SCI_COLOURISE, 0, -1);
    restyleUserLanguage(e);
    const int index = indexOf(e);
    if (index >= 0) {
        notifyPlugins(NPPN_LANGCHANGED, static_cast<uintptr_t>(index));
        if (lexer != "null" && ExternalLexers::create(lexer)) notifyPlugins(NPPN_EXTERNALLEXERBUFFER, static_cast<uintptr_t>(index));
    }
    updateStatus();
}

std::string MainWindow::languageForPath(const std::string& path, std::string& label) {
    const size_t dot = path.rfind('.');
    label = "Normal text";
    if (dot == std::string::npos) return "null";
    std::string ext = path.substr(dot + 1);
    for (auto& c : ext) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    for (const LanguageDef& def : languageDefs()) {
        const std::string exts = std::string(" ") + def.exts + " ";
        if (exts.find(" " + ext + " ") != std::string::npos && std::string(def.lexer) != "") {
            label = def.label;
            return def.lexer;
        }
    }
    return "null";
}

void MainWindow::createLanguageMenu() {
    QMenu* lang = addTopMenu(menuBar(), "&Language");
    langActions_.clear();
    createUserLanguageMenu(lang);
    // Como no Notepad++: "Normal text" em cima e as demais em submenus por letra inicial.
    std::map<QChar, QMenu*> letters;
    auto addDef = [&](const LanguageDef& def) {
        const QString text = QString::fromUtf8(def.label);
        QAction* a = new QAction(text, lang);
        a->setCheckable(true);
        a->setProperty("langLabel", text);
        langActions_.append(a);
        const std::string lexer = def.lexer;
        const std::string label = def.label;
        QObject::connect(a, &QAction::triggered, lang, [this, lexer, label]() { setLanguage(lexer, label); });
        if (text == QLatin1String("Normal text")) {
            lang->addAction(a);
            return;
        }
        if (!Prefs::flag("langMenuCompact")) {  // menu comprido: todas as linguagens soltas
            lang->addAction(a);
            return;
        }
        const QChar first = text.at(0).toUpper();
        QMenu*& menu = letters[first];
        if (!menu) menu = new QMenu(QString(first), lang);
        menu->addAction(a);
    };
    for (const LanguageDef& def : languageDefs()) addDef(def);
    lang->addSeparator();
    for (const auto& [letter, menu] : letters) {
        (void)letter;
        lang->addMenu(menu);
    }
    // Linguagens externas: bibliotecas .so no formato do Lexilla.
    ExternalLexers::loadFrom(ExternalLexers::userDirectory());
    if (const char* extra = std::getenv("QUILL_LEXER_DIR")) ExternalLexers::loadFrom(extra);
    const std::vector<std::string> external = ExternalLexers::names();
    QMenu* externalMenu = lang->addMenu(tr("External Languages"));
    externalMenu->menuAction()->setVisible(!external.empty());
    for (const std::string& name : external) {
        QAction* a = externalMenu->addAction(QString::fromStdString(name));
        QObject::connect(a, &QAction::triggered, externalMenu, [this, name]() { setLanguage(name, name); });
    }
    QAction* openLexers = lang->addAction(tr("Open External Lexers Folder"));
    connect(openLexers, &QAction::triggered, this, []() {
        QDir().mkpath(QString::fromStdString(ExternalLexers::userDirectory()));
        External::openUrl(QUrl::fromLocalFile(QString::fromStdString(ExternalLexers::userDirectory())));
    });
}

std::string MainWindow::encodingForTests() {
    ScintillaEditBase* e = currentEditor();
    auto it = e ? docs_.find(e) : docs_.end();
    if (it == docs_.end()) return "";
    return it->second.format.encoding + (it->second.format.bom ? "+BOM" : "");
}

void MainWindow::markAllSavedForTests() {
    for (int i = 0; i < tabs_->count(); ++i) {
        if (auto* e = qobject_cast<ScintillaEditBase*>(tabs_->widget(i))) {
            e->send(SCI_SETSAVEPOINT, 0, 0);
            auto it = docs_.find(e);
            if (it != docs_.end()) it->second.dirty = false;
            updateTab(e);
        }
    }
}

// ---------------------------------------------------------------- host de plugins

MainWindow* MainWindow::hostInstance() {
    return g_hostInstance;
}

void MainWindow::makeHostInstance() {
    g_hostInstance = this;
}

MainWindow::~MainWindow() {
    if (g_hostInstance == this) g_hostInstance = nullptr;
}

bool MainWindow::activateIndex(int index) {
    if (index < 0 || index >= tabs_->count()) return false;
    tabs_->setCurrentIndex(index);
    return true;
}

void MainWindow::setStatusMessage(const QString& text) {
    statusBar()->showMessage(text);
}

void MainWindow::setStatusBarHidden(bool hidden) {
    statusBar()->setVisible(!hidden);
}

bool MainWindow::isStatusBarHidden() const {
    return !statusBar()->isVisible();
}

std::string MainWindow::documentPathAt(int index) const {
    const Document* d = documentFor(qobject_cast<ScintillaEditBase*>(tabs_->widget(index)));
    return d ? d->path : std::string();
}

std::string MainWindow::documentDirectoryAt(int index) const {
    const std::string p = documentPathAt(index);
    return p.empty() ? std::string() : QFileInfo(QString::fromStdString(p)).absolutePath().toStdString();
}

std::string MainWindow::documentNameAt(int index) const {
    const std::string p = documentPathAt(index);
    if (p.empty()) return std::string();
    return QFileInfo(QString::fromStdString(p)).fileName().toStdString();
}

bool MainWindow::saveDocumentAt(int index) {
    if (index < 0 || index >= tabs_->count()) return false;
    // Um plugin não abre diálogos: documento sem nome não é salvo por aqui.
    if (documentPathAt(index).empty()) return false;
    tabs_->setCurrentIndex(index);
    return saveCurrent();
}

int MainWindow::languageIndexAt(int index) const {
    (void)index;
    return 0;  // L_TEXT: a correspondência com os tipos de linguagem do Notepad++ fica para o F4.
}

// Operações por aba para o host de plugins. O ID do buffer é o índice da aba.

ScintillaEditBase* MainWindow::editorAt(int index) const {
    if (index < 0 || index >= tabs_->count()) return nullptr;
    return qobject_cast<ScintillaEditBase*>(tabs_->widget(index));
}

const TextFile* MainWindow::formatAt(int index) const {
    ScintillaEditBase* e = editorAt(index);
    if (!e) return nullptr;
    auto it = docs_.find(e);
    return it == docs_.end() ? nullptr : &it->second.format;
}

bool MainWindow::setEncodingAt(int index, const std::string& iconvName, bool bom) {
    ScintillaEditBase* e = editorAt(index);
    if (!e) return false;
    auto it = docs_.find(e);
    if (it == docs_.end()) return false;
    // Só documento novo e sem alterações: trocar a codificação de um texto já editado não é permitido.
    if (it->second.dirty || e->send(SCI_GETLENGTH, 0, 0) != 0) return false;
    it->second.format.encoding = iconvName;
    it->second.format.bom = bom;
    updateStatus();
    return true;
}

int MainWindow::eolModeAt(int index) const {
    ScintillaEditBase* e = editorAt(index);
    return e ? static_cast<int>(e->send(SCI_GETEOLMODE, 0, 0)) : -1;
}

bool MainWindow::setEolModeAt(int index, int eolMode) {
    ScintillaEditBase* e = editorAt(index);
    if (!e || eolMode < SC_EOL_CRLF || eolMode > SC_EOL_LF) return false;
    e->send(SCI_CONVERTEOLS, static_cast<uintptr_t>(eolMode), 0);
    e->send(SCI_SETEOLMODE, static_cast<uintptr_t>(eolMode), 0);
    auto it = docs_.find(e);
    if (it != docs_.end()) it->second.format.eol = eolFromScintilla(eolMode);
    updateStatus();
    return true;
}

bool MainWindow::makeDirtyAt(int index) {
    ScintillaEditBase* e = editorAt(index);
    if (!e) return false;
    auto it = docs_.find(e);
    if (it == docs_.end()) return false;
    it->second.dirty = true;
    updateTab(e);
    updateStatus();
    return true;
}

int MainWindow::cursorLineAt(int index) const {
    ScintillaEditBase* e = editorAt(index);
    if (!e) return -1;
    const auto pos = e->send(SCI_GETCURRENTPOS, 0, 0);
    return static_cast<int>(e->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(pos), 0));
}

int MainWindow::cursorColumnAt(int index) const {
    ScintillaEditBase* e = editorAt(index);
    if (!e) return -1;
    const auto pos = e->send(SCI_GETCURRENTPOS, 0, 0);
    return static_cast<int>(e->send(SCI_GETCOLUMN, static_cast<uintptr_t>(pos), 0));
}

std::string MainWindow::textBetweenAt(int index, intptr_t from, intptr_t to) const {
    ScintillaEditBase* e = editorAt(index);
    if (!e || to <= from) return {};
    std::string buf(static_cast<size_t>(to - from) + 1, '\0');
    Sci_TextRangeFull range{};
    range.chrg.cpMin = static_cast<decltype(range.chrg.cpMin)>(from);
    range.chrg.cpMax = static_cast<decltype(range.chrg.cpMax)>(to);
    range.lpstrText = buf.data();
    e->send(SCI_GETTEXTRANGEFULL, 0, reinterpret_cast<intptr_t>(&range));
    buf.resize(static_cast<size_t>(to - from));
    return buf;
}

std::string MainWindow::wordAtCaretAt(int index) const {
    ScintillaEditBase* e = editorAt(index);
    if (!e) return {};
    const auto pos = static_cast<uintptr_t>(e->send(SCI_GETCURRENTPOS, 0, 0));
    const intptr_t s = e->send(SCI_WORDSTARTPOSITION, pos, 1);
    const intptr_t t = e->send(SCI_WORDENDPOSITION, pos, 1);
    return textBetweenAt(index, s, t);
}

std::string MainWindow::lineTextAt(int index) const {
    ScintillaEditBase* e = editorAt(index);
    if (!e) return {};
    const auto line = static_cast<uintptr_t>(e->send(SCI_LINEFROMPOSITION,
                                                     static_cast<uintptr_t>(e->send(SCI_GETCURRENTPOS, 0, 0)), 0));
    const intptr_t s = e->send(SCI_POSITIONFROMLINE, line, 0);
    const intptr_t t = e->send(SCI_GETLINEENDPOSITION, line, 0);  // sem o fim de linha
    return textBetweenAt(index, s, t);
}

bool MainWindow::saveCurrentPathAs(const std::string& path, bool asCopy) {
    ScintillaEditBase* editor = currentEditor();
    if (!editor) return false;
    return asCopy ? writeCopy(editor, path) : saveEditor(editor, path);
}

int MainWindow::defaultColorAt(int index, bool background) const {
    ScintillaEditBase* e = editorAt(index);
    if (!e) return -1;
    return static_cast<int>(e->send(background ? SCI_STYLEGETBACK : SCI_STYLEGETFORE, STYLE_DEFAULT, 0));
}

bool MainWindow::isTabBarHidden() const {
    return tabs_->tabBar()->isHidden();
}

void MainWindow::moveTabForTests(int from, int to) {
    tabs_->tabBar()->moveTab(from, to);
}

// ---------------------------------------------------------------- plugins

void MainWindow::loadPlugins(const std::string& directory) {
    if (!pluginsEnabled_) return;
    if (!plugins_) plugins_ = new PluginManager();
    std::set<std::string> disabled;
    for (const QString& file : PluginsAdmin::disabledPlugins()) disabled.insert(file.toStdString());
    plugins_->setDisabled(disabled);
    plugins_->loadFrom(directory, this, reinterpret_cast<void*>(0x1), reinterpret_cast<void*>(0x2));
    addPluginMenuItems();
}

void MainWindow::addPluginMenuItems() {
    // O menu Plugins existe sempre, com o Administrador de plugins (no Notepad++ também, mesmo com -noPlugin); os plugins carregados entram depois.
    if (!pluginsMenu_) {
        pluginsMenu_ = addTopMenu(menuBar(), "&Plugins");
        orderMenuBar();
    }
    pluginsMenu_->clear();
    pluginCmdActions_.clear();
    int nextCmd = 22000;  // faixa de comandos de plugin do Notepad++ (ID_PLUGINS_CMD)
    static const std::vector<PluginEntry> noPlugins;
    for (const PluginEntry& pe : plugins_ ? plugins_->plugins() : noPlugins) {
        QMenu* sub = pluginsMenu_->addMenu(QString::fromStdString(pe.name));
        for (int i = 0; i < pe.funcCount; ++i) {
            FuncItem* item = &pe.funcs[i];
            QString text;
            for (int c = 0; c < menuItemSize && item->_itemName[c]; ++c) text.append(QChar(static_cast<uint>(item->_itemName[c])));
            if (text == QLatin1String("-SEPARATOR-")) {  // a convenção do Notepad++ para a linha separadora
                sub->addSeparator();
                continue;
            }
            QAction* a = new QAction(text, sub);
            if (item->_init2Check) {
                a->setCheckable(true);
                a->setChecked(true);
            }
            if (item->_pShKey && item->_pShKey->_key != 0) {  // atalho: o código da tecla segue o do Windows (VK_)
                const unsigned char vk = item->_pShKey->_key;
                int key = 0;
                if ((vk >= 0x30 && vk <= 0x39) || (vk >= 0x41 && vk <= 0x5A)) key = vk;
                else if (vk >= 0x70 && vk <= 0x7B) key = Qt::Key_F1 + (vk - 0x70);
                if (key != 0) {
                    Qt::KeyboardModifiers mods;
                    if (item->_pShKey->_isCtrl) mods |= Qt::ControlModifier;
                    if (item->_pShKey->_isAlt) mods |= Qt::AltModifier;
                    if (item->_pShKey->_isShift) mods |= Qt::ShiftModifier;
                    a->setShortcut(QKeySequence(static_cast<int>(mods) | key));
                }
            }
            if (item->_cmdID == 0) item->_cmdID = nextCmd;  // o host numera os comandos que o plugin não numerou
            ++nextCmd;
            QObject::connect(a, &QAction::triggered, sub, [item]() {
                if (item->_pFunc) item->_pFunc();
            });
            sub->addAction(a);
            pluginCmdActions_[item->_cmdID] = a;
        }
    }
    pluginsMenu_->addSeparator();
    QAction* admin = pluginsMenu_->addAction(tr("Plugins Admin..."));
    bindPluginsAdminIdm(admin);
    connect(admin, &QAction::triggered, this, [this]() {
        QStringList loaded;
        if (plugins_) for (const PluginEntry& pe : plugins_->plugins()) loaded << QString::fromStdString(pe.name) + "\t" + QString::fromStdString(pe.file);
        PluginsAdmin::showDialog(this, loaded);
    });
}

QAction* MainWindow::pluginCommandAction(int cmdId) const {
    const auto it = pluginCmdActions_.find(cmdId);
    return it == pluginCmdActions_.end() ? nullptr : it->second.data();
}

void MainWindow::notifyPlugins(unsigned int code, uintptr_t idFrom) {
    if (recordNotifications_) recorded_.emplace_back(code, idFrom);
    if (plugins_) plugins_->notify(code, idFrom);
}

int MainWindow::pluginCount() const {
    return plugins_ ? static_cast<int>(plugins_->plugins().size()) : 0;
}

void MainWindow::setAlwaysOnTop(bool on) {
    setWindowFlag(Qt::WindowStaysOnTopHint, on);
    show();
}

void MainWindow::setTabBarHidden(bool hidden) {
    tabBarHiddenByCommand_ = hidden;
    tabs_->tabBar()->setVisible(!hidden && !Prefs::flag("tabHidden"));
}

void MainWindow::setTrayVisible(bool visible) {
    if (!tray_) tray_ = new QSystemTrayIcon(windowIcon(), this);
    if (!tray_->contextMenu()) {
        // Menu da bandeja: ativar, novo, novo e colar, abrir e fechar.
        QMenu* m = new QMenu(this);
        auto item = [this, m](const QString& text, auto fn) {
            QAction* a = m->addAction(text);
            connect(a, &QAction::triggered, this, fn);
        };
        item(tr("Activate"), [this]() {
            showNormal();
            raise();
            activateWindow();
        });
        item(tr("New Document"), [this]() { newDocument(); });
        item(tr("New and Paste"), [this]() {
            newDocument();
            if (ScintillaEditBase* e = currentEditor()) e->send(SCI_PASTE, 0, 0);
        });
        item(tr("Open File..."), [this]() {
            const QString p = External::openFile(this, tr("Open"));
            if (!p.isEmpty()) openFile(p);
        });
        item(tr("Close"), [this]() { close(); });
        tray_->setContextMenu(m);
    }
    if (visible) tray_->show(); else tray_->hide();
}

void MainWindow::setTitleSuffix(const QString& suffix) {
    titleSuffix_ = suffix;
    QString title = QStringLiteral("Quill");
    if (const Document* d = documentFor(currentEditor())) {
        const QString shown = !d->path.empty() ? (Prefs::flag("titleNameOnly") ? QFileInfo(QString::fromStdString(d->path)).fileName() : QString::fromStdString(d->path))
                                              : (d->untitledName.empty() ? tr("Untitled %1").arg(d->untitled) : QString::fromStdString(d->untitledName));
        // Como o Notepad++ (setTitle): o asterisco de alterado fica antes do caminho e não há sufixo de somente leitura
        // (a indicação de somente leitura fica no ícone da aba e no menu).
        title = (d->dirty ? QStringLiteral("*") : QString()) + shown + QStringLiteral(" - Quill");
    }
    setWindowTitle(titleSuffix_.isEmpty() ? title : title + QStringLiteral(" - ") + titleSuffix_);
}

bool MainWindow::activatePath(const std::string& path) {
    for (int i = 0; i < tabs_->count(); ++i) {
        if (documentPathAt(i) == path) {
            tabs_->setCurrentIndex(i);
            return true;
        }
    }
    return false;
}

bool MainWindow::reloadPath(const std::string& path) {
    for (auto& [editor, doc] : docs_) {
        if (doc.path == path) return reloadEditor(editor);
    }
    return false;
}

void MainWindow::setMenuHidden(bool hidden) {
    menuBar()->setVisible(!hidden);
}

bool MainWindow::isMenuHidden() const {
    return !menuBar()->isVisible();
}


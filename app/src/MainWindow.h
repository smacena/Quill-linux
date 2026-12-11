// Janela principal do Quill para Linux: abas, menus e barra de status.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QMainWindow>
#include <array>

#include <QColor>
#include <QAction>
#include <QHash>
#include <QPointer>
#include <QStringList>
#include <QFileSystemWatcher>
#include <QString>

#include <cstdint>
#include <QElapsedTimer>
#include <map>
#include "Udl.h"
#include "Apis.h"
#include "FindInFiles.h"
#include <set>
#include <utility>
#include <vector>
#include <string>

#include "FileIO.h"
#include "FindOps.h"

class ScintillaEditBase;
class QTabWidget;
class QLabel;
class QCloseEvent;
class QMenu;
class FindDialog;
class ProjectPanel;
class QXmlStreamWriter;
class QSystemTrayIcon;
class QDragEnterEvent;
class QDropEvent;
class PluginManager;
class QDockWidget;
class QToolBar;
class QTimer;
class QPoint;
class QListWidget;
class QTreeView;
class QFileSystemModel;
struct EncodingChoice;

// Estado de cada aba que não fica dentro do editor.
// Uma ação gravada: type 0 mensagem do Scintilla, 1 com texto (sParam), como no <Macro> do Notepad++.
struct MacroAction {
    int type = 0;
    unsigned int message = 0;
    uintptr_t wParam = 0;
    intptr_t lParam = 0;
    std::string text;
};
struct Macro {
    QString name;
    std::vector<MacroAction> actions;
    QKeySequence key;
};
int quillVkFromQt(int qtKey);  // tecla virtual do Windows (VK_) a partir da tecla do Qt, e o inverso
int quillQtFromVk(int vk);

struct RunCommand {
    QString name;
    QString command;
    QKeySequence key;
};

struct Document {
    std::string path;     // vazio enquanto o documento não tem nome
    TextFile format;      // codificação, BOM e fim de linha
    int untitled = 0;     // número de "Sem título N"
    std::string untitledName;  // nome dado por plugin (NPPM_SETUNTITLEDNAME); vazio: o padrão
    std::string userLanguage;  // linguagem definida pelo usuário (UDL); vazio: nenhuma
    bool dirty = false;   // há alterações não salvas
    std::string language = "Normal text";  // rótulo da linguagem na barra de status
};

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

    ScintillaEditBase* newDocument();
    bool openFile(const QString& path);
    bool saveCurrent();
    bool saveCurrentAs();
    bool saveCurrentTo(const QString& path);
    bool closeTab(int index);
    bool closeAll();
    // Marca todos os documentos como salvos, sem gravar nada. Usado pelo autoteste.
    void markAllSavedForTests();
    // Aviso sonoro do Notepad++ (::MessageBeep em FindReplaceDlg::setStatusbarMessage com FSNotFound e em
    // Notepad_plus::changedHistoryGoTo sem destino), calado pela opção muteSounds do Parameters.cpp (GUIConfig MISC).
    void alertSound();
    static bool needsHugeFileWarning(qint64 fileSize);  // aviso de 2 GB+ (Buffer.cpp), calado por suppress2GBWarning
    int alertSoundsForTests() const { return alertSounds_; }  // avisos que tocaram (o autoteste não ouve o som)
    // Codificação do documento atual ("WINDOWS-1251", "UTF-8+BOM"...). Usado pelo autoteste.
    std::string encodingForTests();
    // Dispara uma ação de menu pelo texto (sem &). Usado pelo autoteste.
    bool triggerAction(const QString& text);

    ScintillaEditBase* currentEditor() const;
    int tabCount() const;
    const Document* documentFor(ScintillaEditBase* editor) const;

protected:
    void closeEvent(QCloseEvent* event) override;
    void changeEvent(QEvent* event) override;  // modo escuro acompanhando o sistema

private:
    void createMenus();
    void createEditSubmenus(QMenu* edit);
    void createSearchMenu();
    void createViewMenu();
    void createFormatMenu();
    void createLanguageMenu();
    void createExtraMenus();
    void createToolsAndMacroMenus();
    void createViewExtras();
    void addRecent(const std::string& path);
    void rebuildRecentMenu();
    void saveSession();
    void restoreSession();
    void setReadOnlyCurrent(bool readOnly);
    void watchPath(const std::string& path);
    void onFileChanged(const QString& path);
    std::vector<MacroAction> macro_;       // o que está sendo gravado
    bool recording_ = false;
    std::vector<MacroAction> savedMacro_;  // a última gravação concluída
    std::vector<Macro> macros_;            // macros salvos com nome
    QMenu* macroMenu_ = nullptr;
    QMenu* runMenu_ = nullptr;
    std::vector<RunCommand> runCommands_;
    PluginManager* plugins_ = nullptr;
    QMenu* pluginsMenu_ = nullptr;
    std::map<ScintillaEditBase*, int> tabColorIds_;  // cor da aba, por documento
    std::map<int, QPointer<QAction>> pluginCmdActions_;  // cmdID do plugin (FuncItem::_cmdID) -> ação do menu (QPointer: o menu pode ser refeito)
    std::vector<Udl::UserLanguage> userLanguages_;  // definições da pasta do usuário (carregadas ao abrir arquivos)
    QMenu* userLangMenu_ = nullptr;                 // Linguagem > User Defined Language
    void createUserLanguageMenu(QMenu* lang);
    void rebuildUserLanguageMenu();
    void setUserLanguage(const std::string& name);
    void restyleUserLanguage(ScintillaEditBase* e);
    void defineUserLanguage();
    void addPluginMenuItems();
    QMenu* recentMenu_ = nullptr;
    QAction* recentClearAct_ = nullptr;    // criadas uma vez: o menu refeito não pode apagar o alvo do IDM_
    QAction* recentOpenAllAct_ = nullptr;
    QFileSystemWatcher* watcher_ = nullptr;
    QSystemTrayIcon* tray_ = nullptr;
    bool sessionEnabled_ = true;
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;
public:
    void setSessionEnabled(bool enabled) { sessionEnabled_ = enabled; }
    bool sessionEnabled() const { return sessionEnabled_; }
    const std::string& lastCallTipForTests() const { return lastCallTip_; }
    static std::string& lastPluginMessage();  // o último texto que um plugin mandou mostrar numa caixa de mensagem (os testes leem; em QUILL_HEADLESS a caixa não abre)
    void setMonitoring(bool on) { monitoring_ = on; }
    void loadPlugins(const std::string& directory);
    void startPlugins();
    int pluginCount() const;
    bool activatePath(const std::string& path);
    bool reloadPath(const std::string& path);
    void setMenuHidden(bool hidden);
    bool isMenuHidden() const;
    void setAlwaysOnTop(bool on);
    void setTabBarHidden(bool hidden);
    void setTrayVisible(bool visible);
    void setFullReadOnly(bool on) { fullReadOnly_ = on; }
    void setTitleSuffix(const QString& suffix);
    bool fullReadOnly_ = false;
    QString titleSuffix_;
    // Envia uma notificação NPPN_ a todos os plugins. idFrom é o ID do buffer (índice da aba), quando houver.
    void notifyPlugins(unsigned int code, uintptr_t idFrom = 0);
    // Autoteste: grava as notificações enviadas aos plugins, para conferir a ordem e o ID.
    void setRecordNotifications(bool on) { recordNotifications_ = on; }
    void clearRecordedNotifications() { recorded_.clear(); }
    const std::vector<std::pair<unsigned int, uintptr_t>>& recordedNotifications() const { return recorded_; }
    void moveTabForTests(int from, int to);
    void setPluginsEnabled(bool enabled) { pluginsEnabled_ = enabled; }
    bool pluginsEnabled_ = true;
    // Usado pelo host de plugins (quill_host_send_message).
    static MainWindow* hostInstance();
    void makeHostInstance();
    ~MainWindow() override;
    int activeIndex() const { return tabs_->currentIndex(); }
    int documentCount() const { return tabs_->count(); }
    bool activateIndex(int index);
    void setStatusMessage(const QString& text);
    void setStatusBarHidden(bool hidden);
    bool isStatusBarHidden() const;
    std::string documentPathAt(int index) const;
    std::string documentDirectoryAt(int index) const;
    std::string documentNameAt(int index) const;
    bool saveDocumentAt(int index);
    int languageIndexAt(int index) const;
    // Operações por aba para o host de plugins. O ID do buffer é o índice da aba.
    ScintillaEditBase* editorAt(int index) const;
    const TextFile* formatAt(int index) const;
    bool setEncodingAt(int index, const std::string& iconvName, bool bom);
    int eolModeAt(int index) const;              // SC_EOL_CRLF, SC_EOL_CR ou SC_EOL_LF; -1 se não existir
    bool setEolModeAt(int index, int eolMode);   // converte o texto do documento
    bool makeDirtyAt(int index);
    int cursorLineAt(int index) const;           // base 0; -1 se não existir
    int cursorColumnAt(int index) const;         // base 0; -1 se não existir
    bool isTabBarHidden() const;
    bool macroRecording() const { return recording_; }
    bool docListShown() const;      // painel Lista de documentos visível
    void setDocListVisible(bool on);  // mostra ou esconde a lista (também usado por NPPM_SHOWDOCLIST)
    void openFindInFiles();           // Localizar em arquivos (NPPM_LAUNCHFINDINFILESDLG)
    std::string lexerNameAt(int index);                                  // lexer do documento (-1: o atual)
    std::string languageLabelAt(int index);                              // rótulo da linguagem (-1: o atual)
    bool setUntitledName(int index, const std::string& name);            // nome de documento sem arquivo (-1: o atual)
    QAction* pluginCommandAction(int cmdId) const;
    bool pasteClipboardMarkup(bool html);          // cola o HTML (ou RTF) da área de transferência como texto
    int redactSelection(bool dots = false);                         // troca os caracteres selecionados por '*'; devolve quantos
    int tabColorId(int index);                     // 0 amarelo, 1 verde, 2 azul, 3 laranja, 4 rosa; -1 sem cor (-1: a atual)
    QString chromeStateForTests() const;  // menu, barras, aba, estado, por cima, tela cheia, segunda vista
    bool tabPinned(int index) { return pinned_.count(editorAt(index)) != 0; }  // aba fixada (-1: a atual)
    bool setTabColorId(int index, int colorId);    // fora de 0 a 4 tira a cor
    bool triggerTabBarContextMenu(int index);      // ativa a aba e abre o menu de contexto dela
    void notifyCommandLineMessage(const std::string& message);    // NPPN_CMDLINEPLUGINMSG (-pluginMessage=)
    bool setCurrentUserLanguage(const std::string& name);         // linguagem do usuário no documento atual (-udl=)
    bool printEditor(class QPrinter* printer, ScintillaEditBase* editor);  // com realce, cores, margens, cabeçalho e rodapé
    QString printHtml(ScintillaEditBase* editor) const;
    QString expandPrintVariables(QString text, ScintillaEditBase* editor, int page) const;
    bool printQuiet();                                            // imprime o documento atual na impressora padrão
    void ghostType(const QString& text, int speed);               // digita o texto num documento novo (-qt, -qf, -qSpeed)
    static QStringList expandRecursive(const QStringList& args);  // -r: pastas e curingas viram arquivos
    static QStringList sessionFilePaths(const QString& path, bool* valid = nullptr);  // sessão do Quill ou XML do Notepad++
    static bool isNetworkFileSystem(const QString& fsType);       // nfs, cifs, smb, sshfs...
    static QString locateMoved(const QString& missing, const QString& root);  // arquivo que mudou de pasta
    bool reopenWithEncoding(const std::string& iconvName, bool bom);          // relê o arquivo com outra codificação
    intptr_t relayToPlugin(const std::string& dest, unsigned int msg, uintptr_t wParam, intptr_t lParam);
    bool exportFunctionList(const QString& path);  // lista de funções do documento atual num arquivo (vazio: saída padrão)                       // ação do menu do plugin pelo cmdID
    int importNotepadConfig(const QString& path);    // histórico de recentes de um config.xml; devolve quantos (-1: erro)
    bool exportNotepadConfig(const QString& path);   // grava o histórico de recentes num config.xml do Notepad++
    static QString printableText(const QString& text, bool lineNumbers);  // texto para imprimir, com números opcionais
    // Plugins: mensagens SCI_ para as vistas (1 principal, 2 secundária) ou para um controle criado com NPPM_CREATESCINTILLAHANDLE.
    bool isScintillaHandle(void* handle) const;
    intptr_t sendToScintilla(void* handle, unsigned int message, uintptr_t wParam, intptr_t lParam);
    void* createScintillaHandle();
    unsigned long scnModifiedFlags() const { return scnModifiedFlags_; }
    void addScnModifiedFlags(unsigned long flags);
    QMenu* buildEditorMenu(ScintillaEditBase* editor);  // o chamador apaga; usa o contextMenu.xml do usuário, se houver
    static QString cloudLinkFile();   // ~/.config/quill/cloudLink.txt: a pasta sincronizada, uma linha
    static QString cloudFolder();     // vazio: sem vinculação
    bool isDarkMode() const { return darkMode_; }
    QStringList installFileManagerIntegration(const QString& home);  // "Editar com o Quill": Nautilus/Nemo/Caja e Dolphin
    void functionHint(int step);   // dica de parâmetros: 0 mostra, +1/-1 troca a sobrecarga
    void pathCompletion();         // completa caminhos de arquivo
    void printNow();               // imprime na impressora padrão, sem janela
    void applyAccessibleNames();   // nomes para leitores de tela nos painéis e barras
    bool writeSessionXml(const QString& path, const QString& backupDir);
    void applySessionTabState(ScintillaEditBase* e, const class QXmlStreamAttributes& a);  // userReadOnly e tabColourId
    QHash<int, QPointer<QAction>> idmActions_;  // QPointer: menus refeitos apagam ações, e o ponteiro não pode ficar pendurado
    bool pluginHideAll_ = false;
    QList<bool> pluginButtonHidden_;
    int pluginButtonCount_ = 0;
    bool systemNotification(const QString& title, const QString& text);
    void updateCloseButtons();
    int importConfigGuiSettings(const QString& path);
    void writeConfigGuiSettings(QXmlStreamWriter& xml) const;
    void applySciKeys();
    static int sciCommandId(const QString& name);
    bool runLanguageIdm(int idm);
    int langIdmByName(const std::string& idmName) const;  // "IDM_LANG_C" -> número do comando
    QAction* idmAction(int idm) const { return idmActions_.value(idm).data(); }  // comando IDM_ do Notepad++
    QList<int> idmList() const { return idmActions_.keys(); }  // todos os IDM_ ligados a um comando
    void orderMenuBar();           // File Edit Search View Encoding Language Settings Tools Macro Run Plugins Window ?
    void applyNppMenuLayout();                       // menus na estrutura e nos nomes do Notepad++
    static QString commandKey(const QAction* action);  // texto original do comando (antes dos nomes do Notepad++)
    ProjectPanel* projectPanelAt(int index) const { return index >= 0 && index < 3 ? projectPanel_[index] : nullptr; }
    bool openProjectWorkspace(int index, const QString& path);
    bool renameCurrentFile(const QString& newName);
    bool deleteCurrentFile();
    void setInterfaceLanguage(const QString& value);
    QStringList associateExtensions(const QStringList& extensions, bool dryRun);  // xdg-mime default quill.desktop <tipo>
    void applyLanguageTabSettings(ScintillaEditBase* e, const QString& label);
    std::array<QColor, 12> darkModeColors() const;  // 12 cores do modo escuro (tom escolhido ou personalizado)
    void setDocumentEncoding(const std::string& iconvName, bool bom);  // converte o documento atual (menu Formatar)
    void updateCallTip(ScintillaEditBase* editor, const Apis::Api& api, char typed, int overload = -1);  // dica de parâmetros da função
    std::string lastCallTip_;  // o último texto mostrado na dica de parâmetros (os testes leem)
    bool setLexerAt(int index, const std::string& lexer, const std::string& label);  // -1: o atual
    int docListRows() const;        // itens na Lista de documentos
    bool fileBrowserShown() const;  // painel Navegador de arquivos visível
    bool setEditorBorderEdge(bool on);
    bool setSmoothFont(bool on);
    bool tabBarIsVertical() const;   // a barra de abas está à esquerda
    bool tabBarExpanding() const;    // as abas ocupam a largura da barra
    // Salva o documento atual em outro caminho (Salvar como, ou Salvar uma cópia como).
    bool saveCurrentPathAs(const std::string& path, bool asCopy);
    // Cor padrão do editor (formato Scintilla/COLORREF), de fundo ou de texto.
    int defaultColorAt(int index, bool background) const;
    // Texto entre duas posições do documento, na aba `index`; e a palavra ou a linha do cursor dela.
    std::string textBetweenAt(int index, intptr_t from, intptr_t to) const;
    std::string wordAtCaretAt(int index) const;
    std::string lineTextAt(int index) const;
    // Recarrega a aba sem perguntar. Recusa se há alterações não salvas (o host não abre diálogos).
    bool reloadAt(int index);
    void restoreLastSession() { restoreSession(); }
    void saveSessionNow() { saveSession(); }
    // Painéis de plugins: o `client` é o QWidget* do plugin (no lugar do HWND do Windows).
    bool dockPluginWidget(QWidget* client, const QString& title, const QString& module, unsigned int mask);
    bool showPluginDock(QWidget* client, bool show);
    QWidget* pluginDockClient(const QString& title, const QString& module) const;  // título vazio: o primeiro do módulo
    QWidget* pluginDockClientByTitle(const QString& title) const;
    bool addPluginToolbarIcon(int cmdId, const QString& imagePath, const QString& darkImagePath);
    void* pluginMenuHandle(bool mainMenu);
    // Verificação de versão: compara o commit deste programa com o mais novo do repositório (sem versões publicadas).
    static QString latestReleaseFromJson(const QByteArray& json);  // versão da release mais nova, ou vazio
    static bool versionIsNewer(const QString& candidate, const QString& current);
    static QString latestCommitFromJson(const QByteArray& json);  // "sha" do commit mais novo, ou vazio
    void checkForUpdates();
    // Torna o Quill o editor padrão dos arquivos de texto. dryRun: só devolve os comandos.
    QStringList setAsDefaultEditor(bool dryRun);
    void setInvisibleCharsFlag(const char* key, bool on);  // "npcShow" ou "ccUniEolShow": guarda e refaz as representações de todas as abas
    bool invisibleCharsFlag(const char* key, bool def) const;
    void setViewFlag(const char* key, bool on);  // "whiteSpaceShow", "eolShow", "wrapSymbolShow", "indentGuideLine": vale para todas as abas e fica gravado
    void applyViewFlags(ScintillaEditBase* editor);
    void applyEditorPreferences(ScintillaEditBase* editor);  // opções das Preferências que valem para cada editor
    void applyWindowPreferences();                           // e as que valem para a janela
    void updateLineNumberWidth(ScintillaEditBase* editor);
    QString startDirectory();  // pasta inicial dos diálogos de abrir e salvar (Preferências > Pasta padrão)
    // Duas vistas (Exibir > Mover/Clonar para a outra vista)
    QTabWidget* tabsOf(ScintillaEditBase* editor) const;
    bool subViewVisible() const;
    bool sharesDocument(ScintillaEditBase* editor) const;
    bool moveToOtherView(bool clone);
    bool closeSubTab(int index);
    void focusOtherView();
    bool openInNewInstance(bool move);
    void setSubViewOrientation(Qt::Orientation orientation);
    int subTabCount() const { return subTabs_ ? subTabs_->count() : 0; }
    ScintillaEditBase* subEditorAt(int index) const;
    void sortTabs(int key, bool ascending);
    void showWindowsDialog();
    void createCharacterPanel();
    void switchTabByUse(bool forward);
    void noteUsed(ScintillaEditBase* editor);
    // Menu Executar
    QString expandRunVariables(QString text) const;
    bool runCommandText(const QString& command);
    void saveRunCommands();
    void loadRunCommands(const QString& path = QString());
    void writeRunCommandsXml(QXmlStreamWriter& xml) const;
    void writeMacrosXml(QXmlStreamWriter& xml) const;
    void rebuildRunMenu();
    void showRunDialog();
    void showRunCommandsEditor();
    void addRunCommand(const QString& name, const QString& command, const QKeySequence& key);
    void createRunMenu();
    QStringList runCommandNames() const { QStringList n; for (const RunCommand& c : runCommands_) n << c.name; return n; }
    // Macros
    void recordMacroStep(unsigned int message, uintptr_t wParam, intptr_t lParam);
    void startRecording();
    void stopRecording();
    bool playMacro(const std::vector<MacroAction>& actions, int times);  // times <= 0: até o fim do arquivo
    bool saveRecordedMacro(const QString& name, const QKeySequence& key);
    bool runMacroNamed(const QString& name, int times);
    QStringList macroNames() const;
    void saveMacros();
    void loadMacros(const QString& path = QString());
    void rebuildMacroMenu();
    void bindPluginsAdminIdm(QAction* admin);  // IDM_SETTING_PLUGINADM -> "Plugins Admin..." quando o menu Plugins é refeito (NppMenu.cpp)
    void rebindMenuIdms(QMenu* menu, const char* top);  // refaz IDM_ -> ação (e o atalho padrão do Notepad++) depois de um menu (Macro, Run) ser refeito (NppMenu.cpp)
    void createMacroMenu();
    bool isRecording() const { return recording_; }
    void toggleLineComment();  // comenta, ou descomenta se todas as linhas já estão comentadas
    void openFilesFromCommandLine(const QStringList& files, bool readOnly);
private:
    QMenu* findMenu(const QString& title) const;
    bool reloadEditor(ScintillaEditBase* editor);
    bool writeCopy(ScintillaEditBase* editor, const std::string& path);
    std::string documentText(ScintillaEditBase* editor) const;
    void copyDocumentNames(bool fullPaths, bool onlySelectedInList = false);
    void closeDocListSelection(bool others);  // IDM_DOCLIST_FILESCLOSE / FILESCLOSEOTHERS: fecha os selecionados na lista (ou todos os outros)
    void copyBookmarkedLines(bool alsoDelete);
    void togglePinAt(int index);
    void closeAllButPinned();
    void showTabMenu(const QPoint& pos);
    void showSummary();
    void createToolBar();
    void createDockPanels();
    void applyTheme(const std::string& path);
    void rebuildThemesMenu();
    void openRecent(const QString& path);
    void importStyleThemes();
    QMenu* themesMenu_ = nullptr;  // submenu Configurações > Themes
    void applyLexerStyles(ScintillaEditBase* e);
public:
    void gotoChange(bool next);
    void showShortcutMapper(const QString& menuTitle = QString());  // título de menu: só os comandos dele
    void applySavedShortcuts();
    bool openInBrowser(const QStringList& candidates);
    void showColumnEditor();
    void showGoToDialog();  // Pesquisar > Ir para...: por linha ou por posição (offset), como a janela do Notepad++
    void restoreBackups(const QString& dir = QString());
private:
    std::map<ScintillaEditBase*, std::set<intptr_t>> changeLines_;  // linhas alteradas, por documento
    std::map<std::string, std::string> customComment_;              // comentário de linha definido pelo usuário, por lexer
public:
    int changeCount() const;
    bool setActionShortcut(const QString& text, const QKeySequence& seq);
    bool editContextMenuFile();                           // abre o contextMenu.xml do usuário (cria o modelo se faltar)
    // Confere um shortcuts.xml: devolve quantos atalhos tem, ou -1 com a mensagem (linha e motivo) em `error`.
    static int validateShortcutsFile(const QString& path, QString& error);
    int importShortcutsFile(const QString& path);          // shortcuts.xml do Notepad++ (InternalCommands); devolve quantos atalhos mudou, -1 em erro
    bool exportShortcutsFile(const QString& path);        // grava os atalhos dos comandos conhecidos no formato do shortcuts.xml
    void clearChanges();
private:
    void createExtraPanels();
    void refreshTaskList();
    void backupDirtyDocuments();
    void showEditorMenu(ScintillaEditBase* editor, const QPoint& globalPos);
    QDockWidget* clipDock_ = nullptr;
    QListWidget* clipList_ = nullptr;
    QDockWidget* ansiDock_ = nullptr;
    QDockWidget* taskDock_ = nullptr;
    QListWidget* taskList_ = nullptr;
    QTimer* backupTimer_ = nullptr;
public:
    int taskRows() const;
    bool loadSessionFile(const QString& path);
    bool saveSessionFile(const QString& path);
    void openFolderAsWorkspace(const QString& dir);
    void showPluginsList();
    void gotoLineColumn(int line, int column);
    void setLineNumberWidthDynamic(bool dynamic);
    bool lineNumberWidthDynamic() const { return lineNumDynamic_; }
    void importPlugin();
    bool lineNumDynamic_ = false;
private:
    void findInFiles();
    void showPreferences(const QString& page = QString());  // página escolhida pelo título, se houver
    void setBlockComment();
    void applyDarkMode(bool on);
    void showIncrementalSearch();
    void createProjectPanels();
    void showProjectPanel(int index, bool on);
    void setChangeMargin(bool on);
    void configureChangeMargin(ScintillaEditBase* e, bool on);
    void markSavedChanges(ScintillaEditBase* e);
    void clearChangeHistory(ScintillaEditBase* e);
    void createFunctionList();
    void refreshFunctionList();
    void setFunctionListVisible(bool on);
    void createDocumentMap();
    void setDocumentMapVisible(bool on);
    void syncDocumentMap();
    void updateMapOverlay();            // retângulo da área visível sobre a miniatura
    QWidget* mapOverlay_ = nullptr;
    QDockWidget* funcDock_ = nullptr;
    QListWidget* funcList_ = nullptr;
    class QToolButton* funcSort_ = nullptr;  // "Sort" da lista de funções (o padrão vem de sortFunctionList)
    QTimer* funcTimer_ = nullptr;        // atualiza a lista depois de uma pausa na digitação
    QDockWidget* mapDock_ = nullptr;
    ScintillaEditBase* docMap_ = nullptr;  // miniatura do documento da aba atual (mesmo texto)
    std::vector<ScintillaEditBase*> pluginEditors_;  // criados por NPPM_CREATESCINTILLAHANDLE
    // SCN_MODIFIED repassados aos plugins: inserção, remoção, desfazer, refazer e dobras; NPPM_ADDSCNMODIFIEDFLAGS acrescenta.
    unsigned long scnModifiedFlags_ = 0x1 | 0x2 | 0x8 | 0x20 | 0x40;
    bool darkMode_ = false;
    bool applyingDarkMode_ = false;  // evita laço: applyDarkMode troca a paleta e isso volta como evento
    struct PluginDock { QDockWidget* dock; QString title; QString module; };
    std::map<QWidget*, PluginDock> pluginDocks_;
    class QDockWidget* charDock_ = nullptr;
    std::vector<ScintillaEditBase*> mru_;  // documentos por ordem de uso
    int mruCursor_ = 0;
    bool mruSwitching_ = false;
    QElapsedTimer mruTimer_;
    QTabWidget* subTabs_ = nullptr;   // a segunda vista
    class QSplitter* split_ = nullptr;
    intptr_t syncLine_ = 0;           // diferença de linha entre as vistas guardada ao ligar a rolagem sincronizada
    intptr_t syncColumn_ = 0;
    bool activeSub_ = false;          // o foco está na segunda vista
    bool closingAll_ = false;
    bool tabBarHiddenByCommand_ = false;  // -notabbar e NPPM_HIDETABBAR
    bool themeChosen_ = false;  // o usuário escolheu um tema; sem escolha, valem o padrão claro ou o escuro
    QDockWidget* otherDock_ = nullptr;     // segunda vista do documento (painel acoplado, editável)
    ScintillaEditBase* otherView_ = nullptr;
    bool syncZoom_ = false;                // Exibir > Synchronize Zoom
    bool syncScrollV_ = false;             // Exibir > Synchronize Vertical Scrolling
    bool syncScrollH_ = false;             // Exibir > Synchronize Horizontal Scrolling
    QWidget* dockManager_ = nullptr;       // Gerenciador de painéis acoplados (sem modo)
    void createOtherView();
    void setOtherViewVisible(bool on);
    void syncOtherView();
    void syncZoomFrom(ScintillaEditBase* from);
    void syncScrollTo(ScintillaEditBase* from);
    void resetSyncOffsets();
    void showDockingManager();
    void showHashFromText(int algorithm, const QString& name);   // Ferramentas > MD5/SHA > Gerar...
    void showHashFromFiles(int algorithm, const QString& name);  // Ferramentas > MD5/SHA > Gerar a partir de arquivos...
    QWidget* incBar_ = nullptr;   // barra de busca incremental (criada na primeira vez)
    intptr_t incStart_ = 0;       // onde a busca incremental começa
    void splitLongLines();
    void findCharacterInRange();
    QDockWidget* resultsDock_ = nullptr;
    FindInFiles::ResultsPanel* resultsPanel_ = nullptr;
    void copyBinary(bool cut);
    void pasteBinary();
    void insertDateTimeCustom();
    void foldCurrentLine(bool expand);
    void pasteToMarkedLines();
    QString binaryClipText_;  // o texto que a cópia binária deixou na área de transferência
    std::string binaryClip_;  // copiar/colar binário: texto com os fins de linha originais
    bool smoothFont_ = false;
    QToolBar* toolBar_ = nullptr;   // barra de ferramentas padrão
    bool saveForbidden_ = false;    // -fullReadOnlySavingForbidden: não grava nada
public:
    void setSaveForbidden(bool on) { saveForbidden_ = on; }
    void syncScrollForTests(ScintillaEditBase* from) { syncScrollTo(from); }  // o autoteste não pinta a janela: chama a sincronia como o aviso de rolagem chamaria
    bool toolBarHidden() const;
    void setToolBarHidden(bool hidden);
private:
    void setToolBarIconSize(int px);
    std::string currentThemePath_;  // tema de estilo escolhido (vazio: padrão do Qt)
    void refreshDocList();
    QDockWidget* docList_ = nullptr;
    QListWidget* docListWidget_ = nullptr;
    QDockWidget* fileBrowser_ = nullptr;
    QTreeView* fileTree_ = nullptr;
    QFileSystemModel* fileModel_ = nullptr;
    QDockWidget* projectDock_[3] = {};        // painéis de projeto 1 a 3 (cada um mostra uma pasta)
    QTreeView* projectTree_[3] = {};
    ProjectPanel* projectPanel_[3] = {};
    std::set<ScintillaEditBase*> pinned_;  // abas fixadas (Fixar aba)
    bool dblClickClose_ = false;           // duplo clique na aba fecha a aba
    bool eventFilter(QObject* watched, QEvent* event) override;
    void createHelpMenu();
    // Atalhos da direita da barra de menus do Notepad++ (＋ ▼ ✕); hideMenuRightShortcuts os esconde.
    void createMenuBarShortcuts();
    void fillDropList(QMenu* menu);
    static bool isMenuBarShortcut(const QAction* action);
    QAction* dropListPlaceholder_ = nullptr;
    QList<QAction*> dropListItems_;
    void commentLines(bool comment);
    void commentStream(bool comment);
    void deleteLinesByBookmark(bool marked);
    void copyMarkedText(int style);
    void beginEndSelect(bool columnMode);
    intptr_t beginSelect_ = -1;  // posição marcada por Início/Fim de seleção; -1 se nenhuma
    bool monitoring_ = false;    // monitoramento: vai ao fim do documento quando o arquivo muda no disco
    std::vector<std::string> closedPaths_;
    void setLanguage(const std::string& lexer, const std::string& label);
    std::string languageForPath(const std::string& path, std::string& label);
    void addEncodingActions(QMenu* menu, const std::vector<struct EncodingChoice>& list, bool reinterpret = false);
    void foldLevel(ScintillaEditBase* editor, int level, bool expand);
    void foldLine(ScintillaEditBase* editor, intptr_t line, bool collapse);
    void setTabColour(int colour);
    bool toggleTabBarOption(const char* which);
    FindOptions currentFindOptions();
    void showFindDialog(int tab = 0);  // 0 Localizar, 1 Substituir, 2 em arquivos, 3 em projetos, 4 Marcar
    void findAllIn(const QList<ScintillaEditBase*>& editors, const FindOptions& options);
    void replaceAllInOpened();
    int replaceAllIn(ScintillaEditBase* editor, const FindOptions& options, const std::string& replacement);
    void startFindInFiles(bool replace);
    void fillOpenTexts(FindInFiles::Options& options) const;  // FiF_ignoreunsavedChangesInOpenedFiles
    void startFindInProjects(bool replace);
    void runProjectSearchQueue();
    void connectEditor(ScintillaEditBase* editor);
    void updateTab(ScintillaEditBase* editor);
    void updateStatus();
    void openDroppedPath(const QString& local);
    QList<QPointer<QAction>> langActions_;  // itens do menu Linguagem: o da linguagem do documento atual fica marcado
    bool saveEditor(ScintillaEditBase* editor, const std::string& path);
    bool promptSaveIfDirty(ScintillaEditBase* editor);
    int indexOf(ScintillaEditBase* editor) const;

    QTabWidget* tabs_;
    QLabel* posLabel_;
    QLabel* lengthLabel_;
    QLabel* eolLabel_;
    QLabel* encodingLabel_;
    QLabel* modeLabel_;
    QLabel* languageLabel_ = nullptr;
    std::map<ScintillaEditBase*, Document> docs_;
    int untitledCounter_ = 0;
    FindDialog* findDialog_ = nullptr;
    int alertSounds_ = 0;
    bool distractionFree_ = false;
    bool fullScreen_ = false, postIt_ = false;
    struct SpecialView { bool menu = true, tool = true, tabbar = true, status = true, onTop = false, maximized = false, subView = false; std::vector<QWidget*> docks; } before_;
    void fullScreenToggle();
    void postItToggle();
    void distractionFreeToggle();
    void hideMenuAndToolbars();
    void showMenuAndToolbars();
    FindOptions lastFind_;
    intptr_t findRangeStart_ = -1;  // "Na seleção": o intervalo guardado
    intptr_t findRangeEnd_ = -1;
    FindInFiles::Runner* findRunner_ = nullptr;
    QList<QPair<FindInFiles::Options, bool>> projectQueue_;
    bool recordNotifications_ = false;
    std::vector<std::pair<unsigned int, uintptr_t>> recorded_;
};

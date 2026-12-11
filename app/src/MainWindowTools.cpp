// Menus Ferramentas, Macro, Executar, Configurações, Exibir (extras), lista de recentes,
// sessão, arrastar e soltar, monitoramento de arquivos e somente leitura.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include <QAction>
#include <QClipboard>
#include <QFontDatabase>
#include <QCryptographicHash>
#include <QDesktopServices>
#include <QDir>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QGuiApplication>
#include <QInputDialog>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QMouseEvent>
#include <QActionGroup>
#include <QContextMenuEvent>
#include <QDirIterator>
#include <QInputDialog>
#include <QListWidgetItem>
#include <QHeaderView>
#include <QListWidget>
#include <QSize>
#include <QTableWidget>
#include <QTimer>
#include <QStyle>
#include <QToolBar>
#include <QSplitter>
#include "Paths.h"
#include "Themes.h"
#include "Languages.h"
#include "menuCmdID.h"
#include "Preferences.h"
#include "ProjectPanel.h"
#include <QTreeWidget>
#include "FunctionList.h"
#include "LangKeywords.h"
#include "QuillDocking.h"
#include "StyleConfigurator.h"
#include <QDockWidget>
#include <QFileSystemModel>
#include <QListWidget>
#include <QTreeView>
#include <QMimeData>
#include <QProcess>
#include <QSettings>
#include <QSystemTrayIcon>
#include <QTabBar>
#include <QTabWidget>
#include <QAbstractItemView>
#include <QDialog>
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QToolButton>
#include <QVBoxLayout>
#include <QKeySequenceEdit>
#include <QPushButton>
#include <QSet>
#include <QJsonObject>
#include <QJsonDocument>
#include <QStandardPaths>
#include <QStatusBar>
#include <algorithm>
#include <cstdio>
#include <functional>
#include <memory>
#include <QCheckBox>
#include <QFormLayout>
#include <QPlainTextEdit>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>
#include <QEvent>
#include <QRegularExpression>
#include <QApplication>
#include <QLineEdit>
#include <QPalette>
#include <QShortcut>
#include <QStyleFactory>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include <QUrl>

#include <cctype>
#include <string>
#include <vector>

#include "FindOps.h"
#include "PluginManager.h"
#include "MainWindow.h"
#include "ExternalOpen.h"
#include "Translations.h"
#include <QThread>
#include <QSysInfo>
#include <QPainter>
#include <QPrinter>
#include "WrapTabBar.h"
#include <QMimeDatabase>
#include <QSet>
#include "PluginInterface.h"
#include "QuillSdkVersion.h"
#include "CommandLineHelp.h"
#include "ScintillaEditBase.h"

namespace {

// Retângulo da área visível, desenhado sobre a miniatura do documento.
class MapOverlay : public QWidget {
public:
    explicit MapOverlay(QWidget* parent) : QWidget(parent) { setAttribute(Qt::WA_TransparentForMouseEvents); }
    QRect area;

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.fillRect(area, QColor(80, 140, 255, 60));
        p.setPen(QColor(80, 140, 255, 180));
        p.drawRect(area.adjusted(0, 0, -1, -1));
    }
};

const int kMaxRecent = 10;

QString configDir() {
    return quillConfigDir();
}

// Scintilla usa ponteiro em algumas mensagens: essas não podem ser repetidas numa macro.
bool replayable(unsigned int msg) {
    switch (msg) {
        case SCI_INSERTTEXT: case SCI_REPLACESEL: case SCI_SETTEXT: case SCI_ADDTEXT:
        case SCI_APPENDTEXT: case SCI_REPLACETARGET: case SCI_SEARCHINTARGET:
        case SCI_SEARCHNEXT: case SCI_SEARCHPREV: case SCI_GETTEXT: case SCI_GETSELTEXT:
            return false;
        default:
            return true;
    }
}

QByteArray hashBytes(QCryptographicHash::Algorithm alg, const QByteArray& data) {
    return QCryptographicHash::hash(data, alg).toHex();
}

}  // namespace

// ---------------------------------------------------------------- busca: contar

// ---------------------------------------------------------------- arquivos recentes

// Histórico de arquivos recentes de um config.xml do Notepad++ (History/File e nbMaxFile). Devolve quantos entraram;
// -1 se o arquivo não pôde ser lido como XML. O restante do config.xml não é lido.
namespace {

// Preferências do config.xml do Notepad++ (<GUIConfigs><GUIConfig name="...">): elemento, atributo, chave nas configurações e tipo
// (Parameters.cpp, NppParameters::feedGUIParameters e feedScintillaParam: b yes/no (getBoolAttribute), h show/hide
// (STR_BOOL_SHOWHIDE), i número, s texto, e texto de uma lista (índice na lista), t texto do próprio elemento yes/no
// (getBoolChildTextNode), A autoCAction: 0 desligado, 1 função, 2 palavra, 3 as duas) e se o valor é invertido (dragAndDrop
// ligado = aba não travada).
struct ConfigMap {
    const char* element;
    const char* attribute;
    const char* key;
    char type;
    bool invert;
    const char* values = nullptr;  // tipo e: valores do Notepad++ separados por "|", na ordem das opções do Quill
};
const ConfigMap kConfigMap[] = {
    {"ScintillaPrimaryView", "lineNumberMargin", "lineNumbers", 'h', false}, {"ScintillaPrimaryView", "lineNumberDynamicWidth", "lineNumberDynamicWidth", 'b', false},
    {"ScintillaPrimaryView", "bookMarkMargin", "bookmarkMargin", 'h', false},
    {"ScintillaPrimaryView", "folderMarkStyle", "foldStyle", 'e', false, "simple|arrow|circle|box|none"},
    {"ScintillaPrimaryView", "lineWrapMethod", "wrapIndentMode", 'e', false, "default|aligned|indent"},
    {"ScintillaPrimaryView", "disableSelectedTextDragDrop", "disableSelectedTextDragDrop", 'b', false},
    {"MISC", "enableFoldCmdToggable", "enableFoldCmdToggable", 'b', false},
    {"MISC", "sortFunctionList", "sortFunctionList", 'b', false}, {"MISC", "muteSounds", "muteSounds", 'b', false},
    {"ScintillaPrimaryView", "scrollBeyondLastLine", "scrollBeyondLast", 'b', false}, {"ScintillaPrimaryView", "smoothFont", "smoothFont", 'b', false},
    {"ScintillaPrimaryView", "virtualSpace", "virtualSpace", 'b', false}, {"ScintillaPrimaryView", "multiSelection", "multiEdit", 'b', false},
    {"ScintillaPrimaryView", "columnSel2MultiEdit", "columnSel2MultiEdit", 'b', false},
    {"ScintillaPrimaryView", "lineCopyCutWithoutSelection", "lineCopyCutWithoutSelection", 'b', false},
    {"ScintillaPrimaryView", "currentLineIndicator", "currentLineIndicator", 'i', false},
    {"ScintillaPrimaryView", "currentLineFrameWidth", "currentLineFrameWidth", 'i', false},
    {"ScintillaPrimaryView", "paddingLeft", "paddingLeft", 'i', false}, {"ScintillaPrimaryView", "paddingRight", "paddingRight", 'i', false},
    {"ScintillaPrimaryView", "whiteSpaceShow", "whiteSpaceShow", 'h', false}, {"ScintillaPrimaryView", "eolShow", "eolShow", 'h', false},
    {"ScintillaPrimaryView", "wrapSymbolShow", "wrapSymbolShow", 'h', false}, {"ScintillaPrimaryView", "indentGuideLine", "indentGuideLine", 'h', false},
    {"Caret", "width", "caretWidth", 'i', false}, {"Caret", "blinkRate", "caretBlink", 'i', false},
    {"TabBar", "dragAndDrop", "tabLocked", 'b', true}, {"TabBar", "drawTopBar", "tabColoredBar", 'b', false},
    {"TabBar", "drawInactiveTab", "tabInactiveColor", 'b', false}, {"TabBar", "reduce", "tabReduce", 'b', false},
    {"TabBar", "closeButton", "tabCloseButton", 'b', false}, {"TabBar", "doubleClick2Close", "tabDblClose", 'b', false},
    {"TabBar", "vertical", "tabVertical", 'b', false}, {"TabBar", "multiLine", "tabMultiline", 'b', false},
    {"TabBar", "hide", "tabHidden", 'b', false}, {"TabBar", "quitOnEmpty", "tabExitOnLast", 'b', false},
    {"TabBar", "pinButton", "pinButton", 'b', false}, {"TabBar", "buttonsOninactiveTabs", "buttonsOninactiveTabs", 'b', false},
    {"TabBar", "tabCompactLabelLen", "tabCompactLabelLen", 'i', false},
    {"Backup", "action", "backupOnSave", 'i', false}, {"Backup", "dir", "backupDir", 's', false},
    {"Backup", "useCustumDir", "useCustumDir", 'b', false},
    {"MISC", "isFolderDroppedOpenFiles", "isFolderDroppedOpenFiles", 'b', false},
    {"MISC", "backSlashIsEscapeCharacterForSql", "backSlashIsEscapeCharacterForSql", 'b', false},
    {"openSaveDir", "value", "dirMode", 'i', false}, {"openSaveDir", "defaultDirPath", "defaultDirPath", 's', false},
    {"openSaveDir", "lastUsedDirPath", "lastUsedDirPath", 's', false},
    {"ScintillaPrimaryView", "selectedTextForegroundSingleColor", "selectedTextForegroundSingleColor", 'b', false},
    {"SaveAllConfirm", "", "saveAllConfirm", 't', false}, {"MRU", "", "docSwitcherMRU", 't', false},
    {"auto-completion", "autoCAction", "autoCompleteMode", 'A', false}, {"auto-completion", "autoCIgnoreNumbers", "autoCompleteIgnoreNumbers", 'b', false},
    {"auto-completion", "autoCBrief", "autoCBrief", 'b', false},
    {"auto-completion", "insertSelectedItemUseENTER", "insertSelectedItemUseENTER", 'b', false},
    {"auto-completion", "insertSelectedItemUseTAB", "insertSelectedItemUseTAB", 'b', false},
    {"ScintillaPrimaryView", "isEdgeBgMode", "edgeMode", 'G', false},  // com edgeMultiColumnPos: ver o tipo G
    {"Searching", "fillFindFieldWithSelected", "fillFindWithSelection", 'b', false}, {"Searching", "fillFindFieldSelectCaret", "selectWordUnderCaret", 'b', false},
    {"Searching", "monospacedFontFindDlg", "monospacedFontFindDlg", 'b', false}, {"Searching", "fillFindWhatThreshold", "fillFindWhatThreshold", 'i', false},
    {"Searching", "inSelectionAutocheckThreshold", "inSelectionAutocheckThreshold", 'i', false},
    {"FinderConfig", "FiF_ignoreunsavedChangesInOpenedFiles", "FiF_ignoreunsavedChangesInOpenedFiles", 'b', false},
    {"Searching", "fillDirFieldFromActiveDoc", "fillDirFieldFromActiveDoc", 'b', false},
    {"FinderConfig", "showOnlyOneEntryPerFoundLine", "showOnlyOneEntryPerFoundLine", 'b', false},
    {"NewDocDefaultSettings", "addNewDocumentOnStartup", "addNewDocumentOnStartup", 'b', false},
    {"NewDocDefaultSettings", "useContentAsTabName", "useContentAsTabName", 'b', false},
    {"searchEngine", "searchEngineChoice", "searchEngineChoice", 'i', false}, {"searchEngine", "searchEngineCustom", "searchEngineCustom", 's', false},
    {"largeFileRestriction", "fileSizeMB", "fileSizeMB", 'i', false}, {"largeFileRestriction", "suppress2GBWarning", "suppress2GBWarning", 'b', false},
    {"largeFileRestriction", "isEnabled", "largeRestriction", 'b', false}, {"largeFileRestriction", "allowBraceMatch", "allowBraceMatch", 'b', false},
    {"largeFileRestriction", "allowAutoCompletion", "allowAutoCompletion", 'b', false}, {"largeFileRestriction", "allowSmartHilite", "allowSmartHilite", 'b', false},
    {"largeFileRestriction", "allowClickableLink", "allowClickableLink", 'b', false}, {"largeFileRestriction", "deactivateWordWrap", "deactivateWordWrap", 'b', false},
    {"delimiterSelection", "delimiterSelectionOnEntireDocument", "delimiterSelectionOnEntireDocument", 'b', false},
    {"insertDateTime", "customizedFormat", "customizedFormat", 's', false}, {"insertDateTime", "reverseDefaultOrder", "dateTimeReverse", 'b', false},
    {"langsExcluded", "langMenuCompact", "langMenuCompact", 'b', false},
    {"GUIConfig:DarkMode", "enable", "darkMode", 'b', false}, {"GUIConfig:DarkMode", "colorTone", "darkTone", 'i', false},
    // <GUIConfig name="Print" ...> (Parameters.cpp): printOption 0 a 3 (as mesmas quatro cores do Quill), margens em milímetros (Printer.cpp:
    // marge*100 centésimos de milímetro), cabeçalho e rodapé, e headerFontStyle/footerFontStyle com FONTSTYLE_BOLD = 1 e FONTSTYLE_ITALIC = 2.
    {"ScintillaPrimaryView", "edgeMultiColumnPos", "edgeMultiColumnPos", 's', false},
    {"ScintillaPrimaryView", "isChangeHistoryEnabled", "changeMargin", 'C', false},  // 0 desligado; 1 margem, 2 indicador, 3 os dois (changeHistoryState)
    {"Backup", "isSnapshotMode", "hotExit", 'b', false},
    {"auto-completion", "triggerFromNbChar", "autoCompleteMin", 'i', false}, {"auto-completion", "funcParams", "callTips", 'b', false},
    {"auto-insert", "htmlXmlTag", "autoCloseTags", 'b', false}, {"auto-insert", "parentheses", "autoClose.paren", 'b', false},
    {"auto-insert", "brackets", "autoClose.bracket", 'b', false}, {"auto-insert", "curlyBrackets", "autoClose.brace", 'b', false},
    {"auto-insert", "quotes", "autoClose.squote", 'b', false}, {"auto-insert", "doubleQuotes", "autoClose.dquote", 'b', false},
    // wordCharList useDefault="yes" charsAdded="": com useDefault="yes" os caracteres extras não valem (Parameters.cpp: _isWordCharDefault).
    {"wordCharList", "charsAdded", "wordChars", 'W', false},
    {"MISC", "isFawSymlinkAllowed", "folderNoSymlinks", 'b', true},
    {"TagsMatchHighLight", "", "tagHighlight", 't', false},
    {"Print", "lineNumber", "printLineNumbers", 'b', false}, {"Print", "printOption", "printOption", 'i', false},
    {"Print", "headerLeft", "printHeaderLeft", 's', false}, {"Print", "headerMiddle", "printHeaderMiddle", 's', false},
    {"Print", "headerRight", "printHeaderRight", 's', false}, {"Print", "footerLeft", "printFooterLeft", 's', false},
    {"Print", "footerMiddle", "printFooterMiddle", 's', false}, {"Print", "footerRight", "printFooterRight", 's', false},
    {"Print", "headerFontStyle", "printHeaderBold", 'S', false, "printHeaderItalic"}, {"Print", "footerFontStyle", "printFooterBold", 'S', false, "printFooterItalic"},
    {"Print", "headerFontName", "headerFontName", 's', false}, {"Print", "headerFontSize", "headerFontSize", 'i', false},
    {"Print", "footerFontName", "footerFontName", 's', false}, {"Print", "footerFontSize", "footerFontSize", 'i', false},
    {"Print", "margeLeft", "margeLeft", 'i', false}, {"Print", "margeTop", "margeTop", 'i', false},
    {"Print", "margeRight", "margeRight", 'i', false}, {"Print", "margeBottom", "margeBottom", 'i', false},
    // Elemento <FindHistory ...> (fora de GUIConfigs; Parameters.cpp, feedFindHistoryParameters), com as chaves "find/..." da janela Localizar.
    {"FindHistory", "nbMaxFindHistoryPath", "find/nbMaxFindHistoryPath", 'i', false}, {"FindHistory", "nbMaxFindHistoryFilter", "find/nbMaxFindHistoryFilter", 'i', false},
    {"FindHistory", "nbMaxFindHistoryFind", "find/nbMaxFindHistoryFind", 'i', false}, {"FindHistory", "nbMaxFindHistoryReplace", "find/nbMaxFindHistoryReplace", 'i', false},
    {"FindHistory", "transparencyMode", "find/transparencyMode", 'i', false}, {"FindHistory", "transparency", "find/transparency", 'i', false},
    {"FinderConfig", "purgeBeforeEverySearch", "find/purge", 'b', false},
    {"TabSetting", "replaceBySpace", "useTabs", 'b', true},
    {"FindHistory", "regexBackward4PowerUser", "regexBackward4PowerUser", 'b', false},
    {"FindHistory", "matchWord", "find/matchWord", 'b', false}, {"FindHistory", "matchCase", "find/matchCase", 'b', false},
    {"FindHistory", "wrap", "find/wrap", 'b', false}, {"FindHistory", "fifRecuisive", "find/fifRecuisive", 'b', false},
    {"FindHistory", "fifInHiddenFolder", "find/fifInHiddenFolder", 'b', false}, {"FindHistory", "dotMatchesNewline", "find/dotNewline", 'b', false},
    {"FindHistory", "incrementalCount", "find/incrementalCount", 'b', false}, {"FindHistory", "incrementalHighlightAll", "find/incrementalHighlightAll", 'b', false},
    {"FindHistory", "incrementalMatchCase", "find/incrementalMatchCase", 'b', false},
    {"FindHistory", "incrementalSearchBarAtTop", "find/incrementalSearchBarAtTop", 'b', false},
    // NewDocDefaultSettings openAnsiAsUTF8: Parameters.cpp o força a "no" quando a página de código do sistema é UTF-8 (sempre no Linux)
    // e o preferenceDlg.cpp desliga a caixa; arquivo só com ASCII abre como UTF-8 (FileIO.cpp, isValidUtf8), como lá nesse caso.
    {"NewDocDefaultSettings", "openAnsiAsUTF8", "openAnsiAsUTF8", 'b', false},
    {"FindHistory", "directionDown", "find/directionDown", 'b', false}, {"FindHistory", "fifFilterFollowsDoc", "find/fifFilterFollowsDoc", 'b', false},
    {"FindHistory", "fifProjectPanel1", "find/fifProjectPanel1", 'b', false}, {"FindHistory", "fifProjectPanel2", "find/fifProjectPanel2", 'b', false},
    {"FindHistory", "fifProjectPanel3", "find/fifProjectPanel3", 'b', false},
    // <GUIConfig name="MarkAll" matchCase="no" wholeWordOnly="yes" /> e
    // <GUIConfig name="SmartHighLight" matchCase="no" wholeWordOnly="yes" useFindSettings="no" onAnotherView="no">yes</GUIConfig> (Parameters.cpp).
    {"MarkAll", "matchCase", "MarkAll/matchCase", 'b', false}, {"MarkAll", "wholeWordOnly", "MarkAll/wholeWordOnly", 'b', false},
    {"SmartHighLight", "", "smartHighlight", 't', false}, {"SmartHighLight", "matchCase", "smartMatchCase", 'b', false},
    {"SmartHighLight", "wholeWordOnly", "smartWholeWord", 'b', false}, {"SmartHighLight", "useFindSettings", "smartUseFindSettings", 'b', false},
    {"SmartHighLight", "onAnotherView", "SmartHighLight/onAnotherView", 'b', false},
    {"TagsMatchHighLight", "HighLightNonHtmlZone", "HighLightNonHtmlZone", 'b', false},
};

QString configElementOf(const ConfigMap& m) {
    const QString e = QString::fromLatin1(m.element);
    return e.startsWith(QLatin1String("GUIConfig:")) ? e.mid(10) : e;
}

}  // namespace

// Lê as preferências de um config.xml do Notepad++ para as configurações do Quill. Devolve quantas valeram.
int MainWindow::importConfigGuiSettings(const QString& path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return -1;
    QXmlStreamReader xml(&file);
    QSettings settings("Quill", "Quill");
    int applied = 0;
    while (!xml.atEnd()) {
        xml.readNext();
        if (!xml.isStartElement()) continue;
        const bool findHistory = xml.name() == QLatin1String("FindHistory");
        if (!findHistory && xml.name() != QLatin1String("GUIConfig")) continue;
        const QXmlStreamAttributes attrs = xml.attributes();
        const QString name = findHistory ? QStringLiteral("FindHistory") : attrs.value(QLatin1String("name")).toString();
        bool textRead = false;
        QString text;
        for (const ConfigMap& m : kConfigMap) {
            if (name != configElementOf(m)) continue;
            if (m.type == 't') {
                if (!textRead) { text = xml.readElementText().trimmed(); textRead = true; }
                if (text != QLatin1String("yes") && text != QLatin1String("no")) continue;
                settings.setValue(m.key, text == QLatin1String("yes"));
                ++applied;
                continue;
            }
            if (!attrs.hasAttribute(QLatin1String(m.attribute))) continue;
            const QString v = attrs.value(QLatin1String(m.attribute)).toString();
            if (m.type == 'b') settings.setValue(m.key, (v == QLatin1String("yes")) != m.invert);
            else if (m.type == 'h') settings.setValue(m.key, v == QLatin1String("show"));
            else if (m.type == 'C') settings.setValue(m.key, v.toInt() != 0);
            else if (m.type == 'G') {
                // NppBigSwitch.cpp (NPPM_INTERNAL_EDGEMULTISETSIZE): nenhuma coluna em edgeMultiColumnPos = sem linha; uma coluna com
                // isEdgeBgMode = fundo (EDGE_BACKGROUND) nela; senão linhas (EDGE_MULTILINE). No Quill: edgeMode 0, 2 ou 1 e edgeColumn.
                const QStringList cols = attrs.value(QLatin1String("edgeMultiColumnPos")).toString().split(QLatin1Char(' '), Qt::SkipEmptyParts);
                settings.setValue(m.key, cols.isEmpty() ? 0 : (cols.size() == 1 && v == QLatin1String("yes") ? 2 : 1));
                if (!cols.isEmpty() && cols.first().toInt() > 0) settings.setValue("edgeColumn", cols.first().toInt());
            }
            else if (m.type == 'W') settings.setValue(m.key, attrs.value(QLatin1String("useDefault")).toString() == QLatin1String("yes") ? QString() : v);
            else if (m.type == 'i') settings.setValue(m.key, v.toInt());
            else if (m.type == 'S') {  // estilo da fonte: bit 1 negrito (a chave), bit 2 itálico (a chave em `values`)
                settings.setValue(m.key, (v.toInt() & 1) != 0);
                settings.setValue(m.values, (v.toInt() & 2) != 0);
            } else if (m.type == 'e') {
                const int index = QString::fromLatin1(m.values).split(QLatin1Char('|')).indexOf(v);
                if (index < 0) continue;
                settings.setValue(m.key, index);
            } else if (m.type == 'A') {
                const int action = qBound(0, v.toInt(), 3);
                settings.setValue("autoCompleteEnable", action != 0);
                if (action != 0) settings.setValue(m.key, action - 1);
            } else settings.setValue(m.key, v);
            ++applied;
        }
    }
    return xml.hasError() ? -1 : applied;
}

void MainWindow::writeConfigGuiSettings(QXmlStreamWriter& xml) const {
    QSettings settings("Quill", "Quill");
    xml.writeStartElement(QStringLiteral("GUIConfigs"));
    QStringList order;
    for (const ConfigMap& m : kConfigMap) {
        if (configElementOf(m) != QLatin1String("FindHistory") && !order.contains(configElementOf(m))) order << configElementOf(m);
    }
    for (const QString& element : order) {
        xml.writeStartElement(QStringLiteral("GUIConfig"));
        xml.writeAttribute(QStringLiteral("name"), element);
        QString text;
        for (const ConfigMap& m : kConfigMap) {
            if (configElementOf(m) != element || !settings.contains(m.key)) continue;
            const QVariant v = settings.value(m.key);
            if (m.type == 't') text = v.toBool() ? QStringLiteral("yes") : QStringLiteral("no");
            else if (m.type == 'b') xml.writeAttribute(QString::fromLatin1(m.attribute), (v.toBool() != m.invert) ? "yes" : "no");
            else if (m.type == 'h') xml.writeAttribute(QString::fromLatin1(m.attribute), v.toBool() ? "show" : "hide");
            else if (m.type == 'C') xml.writeAttribute(QString::fromLatin1(m.attribute), v.toBool() ? "1" : "0");
            else if (m.type == 'G') xml.writeAttribute(QString::fromLatin1(m.attribute), v.toInt() == 2 ? "yes" : "no");
            else if (m.type == 'W') {
                xml.writeAttribute(QStringLiteral("useDefault"), v.toString().isEmpty() ? "yes" : "no");
                xml.writeAttribute(QString::fromLatin1(m.attribute), v.toString());
            }
            else if (m.type == 'S') xml.writeAttribute(QString::fromLatin1(m.attribute), QString::number((v.toBool() ? 1 : 0) | (settings.value(m.values, false).toBool() ? 2 : 0)));
            else if (m.type == 'e') {
                const QStringList list = QString::fromLatin1(m.values).split(QLatin1Char('|'));
                const int index = v.toInt();
                if (index >= 0 && index < list.size()) xml.writeAttribute(QString::fromLatin1(m.attribute), list.at(index));
            } else if (m.type == 'A') {
                xml.writeAttribute(QString::fromLatin1(m.attribute), QString::number(settings.value("autoCompleteEnable", true).toBool() ? v.toInt() + 1 : 0));
            } else xml.writeAttribute(QString::fromLatin1(m.attribute), v.toString());
        }
        if (!text.isEmpty()) xml.writeCharacters(text);
        xml.writeEndElement();
    }
    xml.writeEndElement();  // GUIConfigs
    xml.writeStartElement(QStringLiteral("FindHistory"));
    for (const ConfigMap& m : kConfigMap) {
        if (configElementOf(m) != QLatin1String("FindHistory") || !settings.contains(m.key)) continue;
        const QVariant v = settings.value(m.key);
        xml.writeAttribute(QString::fromLatin1(m.attribute), m.type == 'b' ? (v.toBool() ? "yes" : "no") : v.toString());
    }
    xml.writeEndElement();
}

int MainWindow::importNotepadConfig(const QString& path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return -1;
    QXmlStreamReader xml(&file);
    QStringList files;
    int maxFiles = 0;
    bool inHistory = false;
    while (!xml.atEnd()) {
        xml.readNext();
        if (xml.isStartElement() && xml.name() == QLatin1String("History")) {
            inHistory = true;
            maxFiles = xml.attributes().value(QLatin1String("nbMaxFile")).toInt();
        } else if (xml.isEndElement() && xml.name() == QLatin1String("History")) {
            inHistory = false;
        } else if (inHistory && xml.isStartElement() && xml.name() == QLatin1String("File")) {
            files << xml.attributes().value(QLatin1String("filename")).toString();
        }
    }
    if (xml.hasError()) return -1;
    importConfigGuiSettings(path);  // as demais preferências do config.xml
    if (maxFiles > 0 && maxFiles <= 50) QSettings("Quill", "Quill").setValue("recentMax", maxFiles);
    for (auto it = files.crbegin(); it != files.crend(); ++it) {  // addRecent põe na frente: do mais antigo ao recente
        if (!it->isEmpty()) addRecent(it->toUtf8().toStdString());
    }
    return static_cast<int>(files.size());
}

// Grava o histórico de arquivos recentes num config.xml no formato do Notepad++ (History/File).
bool MainWindow::exportNotepadConfig(const QString& path) {
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) return false;
    QSettings settings("Quill", "Quill");
    QXmlStreamWriter xml(&file);
    xml.setAutoFormatting(true);
    xml.writeStartDocument();
    xml.writeStartElement(QStringLiteral("NotepadPlus"));
    xml.writeStartElement(QStringLiteral("History"));
    xml.writeAttribute(QStringLiteral("nbMaxFile"), QString::number(settings.value("recentMax", kMaxRecent).toInt()));
    for (const QString& p : settings.value("recentFiles").toStringList()) {
        xml.writeEmptyElement(QStringLiteral("File"));
        xml.writeAttribute(QStringLiteral("filename"), p);
    }
    xml.writeEndElement();  // History
    writeConfigGuiSettings(xml);
    xml.writeEndElement();  // NotepadPlus
    xml.writeEndDocument();
    return true;
}

void MainWindow::addRecent(const std::string& path) {
    QSettings settings("Quill", "Quill");
    QStringList list = settings.value("recentFiles").toStringList();
    const QString p = QString::fromStdString(path);
    list.removeAll(p);
    list.prepend(p);
    const int maxRecent = settings.value("recentMax", kMaxRecent).toInt();  // Preferências: Histórico de arquivos
    while (list.size() > maxRecent) list.removeLast();
    settings.setValue("recentFiles", list);
    rebuildRecentMenu();
}

void MainWindow::rebuildRecentMenu() {
    if (!recentMenu_) return;
    // "Limpar" e "Abrir todos" são criados uma vez e só tirados e postos de volta: o QMenu::clear() apagaria as duas ações,
    // e o comando IDM_CLEAN_RECENT_FILE_LIST / IDM_OPEN_ALL_RECENT_FILE (atalho, plugin) ficaria sem ação depois do primeiro arquivo aberto.
    for (QAction* old : recentMenu_->actions()) {
        recentMenu_->removeAction(old);
        if (old != recentClearAct_ && old != recentOpenAllAct_) old->deleteLater();
    }
    QSettings settings("Quill", "Quill");
    const QStringList list = settings.value("recentFiles").toStringList();
    const int display = Prefs::number("recentDisplay");  // 0 só o nome, 1 caminho todo, 2 caminho com tamanho máximo
    for (const QString& p : list) {
        QString shown = p;
        if (display == 0) shown = QFileInfo(p).fileName();
        else if (display == 2 && p.size() > Prefs::number("recentMaxLength")) {
            const int keep = Prefs::number("recentMaxLength");
            shown = p.left(keep / 3) + QStringLiteral("…") + p.right(keep - keep / 3 - 1);
        }
        QAction* a = new QAction(shown, recentMenu_);
        a->setToolTip(p);
        QObject::connect(a, &QAction::triggered, recentMenu_, [this, p]() { openRecent(p); });
        recentMenu_->addAction(a);
    }
    if (!list.isEmpty()) recentMenu_->addSeparator();
    if (!recentClearAct_) {
        recentClearAct_ = new QAction(tr("Clear Recent Files"), this);
        QObject::connect(recentClearAct_, &QAction::triggered, this, [this]() {
            QSettings s("Quill", "Quill");
            s.remove("recentFiles");
            rebuildRecentMenu();
        });
    }
    recentMenu_->addAction(recentClearAct_);
    if (!recentOpenAllAct_) {
        recentOpenAllAct_ = new QAction(tr("Open All Recent Files"), this);
        QObject::connect(recentOpenAllAct_, &QAction::triggered, this, [this]() {
            const QStringList paths = QSettings("Quill", "Quill").value("recentFiles").toStringList();
            for (const QString& p : paths) {
                if (QFileInfo::exists(p)) openFile(p);  // arquivos que sumiram ficam de fora, sem aviso
            }
        });
    }
    recentMenu_->addAction(recentOpenAllAct_);
}

// ---------------------------------------------------------------- sessão

// Sessão no formato do Notepad++ (session.xml), com os textos não salvos em ~/.local/share/quill/backup/session (hot exit).
void MainWindow::saveSession() {
    QDir().mkpath(configDir());
    const QString backupDir = QDir::homePath() + QStringLiteral("/.local/share/quill/backup/session");
    QDir old(backupDir);
    for (const QString& f : old.entryList(QDir::Files)) old.remove(f);  // a sessão anterior sai
    QDir().mkpath(backupDir);
    writeSessionXml(configDir() + "/session.xml", backupDir);
}

// Grava a sessão no formato session.xml do Notepad++. Com backupDir, os textos não salvos também vão para lá;
// sem ele (Salvar sessão como), só entram os arquivos que existem no disco.
bool MainWindow::writeSessionXml(const QString& path, const QString& backupDir) {
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) return false;
    QXmlStreamWriter xml(&f);
    xml.setAutoFormatting(true);
    xml.writeStartDocument();
    xml.writeStartElement(QStringLiteral("NotepadPlus"));
    xml.writeStartElement(QStringLiteral("Session"));
    xml.writeAttribute(QStringLiteral("activeView"), QStringLiteral("0"));
    xml.writeStartElement(QStringLiteral("mainView"));
    xml.writeAttribute(QStringLiteral("activeIndex"), QString::number(tabs_->currentIndex()));
    auto writeTab = [&](ScintillaEditBase* e, int i) {
        const Document* d = documentFor(e);
        if (!e || !d) return;
        const bool hasPath = !d->path.empty();
        const bool hasText = e->send(SCI_GETLENGTH, 0, 0) > 0;
        if (!hasPath && !hasText) return;  // documento novo e vazio não entra
        if (backupDir.isEmpty() && !hasPath) return;
        xml.writeEmptyElement(QStringLiteral("File"));
        xml.writeAttribute(QStringLiteral("firstVisibleLine"), QString::number(e->send(SCI_GETFIRSTVISIBLELINE, 0, 0)));
        xml.writeAttribute(QStringLiteral("xOffset"), QString::number(e->send(SCI_GETXOFFSET, 0, 0)));
        xml.writeAttribute(QStringLiteral("scrollWidth"), QString::number(e->send(SCI_GETSCROLLWIDTH, 0, 0)));
        xml.writeAttribute(QStringLiteral("startPos"), QString::number(e->send(SCI_GETSELECTIONSTART, 0, 0)));
        xml.writeAttribute(QStringLiteral("endPos"), QString::number(e->send(SCI_GETSELECTIONEND, 0, 0)));
        xml.writeAttribute(QStringLiteral("selMode"), QString::number(e->send(SCI_GETSELECTIONMODE, 0, 0)));
        xml.writeAttribute(QStringLiteral("lang"), QString::fromStdString(d->language));
        xml.writeAttribute(QStringLiteral("encoding"), QString::fromStdString(d->format.encoding));
        // Parameters.cpp (writeSession): userReadOnly = somente leitura do usuário e sem monitoramento; tabColourId = cor da aba (-1 sem).
        xml.writeAttribute(QStringLiteral("userReadOnly"), e->send(SCI_GETREADONLY, 0, 0) != 0 && !monitoring_ ? QStringLiteral("yes") : QStringLiteral("no"));
        {
            const auto cor = tabColorIds_.find(e);
            xml.writeAttribute(QStringLiteral("tabColourId"), QString::number(cor == tabColorIds_.end() ? -1 : cor->second));
        }
        // Parameters.cpp (writeSession): aba sem título renomeada grava o nome dado e untitleTabRenamed="yes".
        const bool renomeada = !hasPath && !d->untitledName.empty();
        xml.writeAttribute(QStringLiteral("filename"), hasPath ? QString::fromStdString(d->path)
                                                       : renomeada ? QString::fromStdString(d->untitledName) : QStringLiteral("new %1").arg(d->untitled));
        if (renomeada) xml.writeAttribute(QStringLiteral("untitleTabRenamed"), QStringLiteral("yes"));
        if (!backupDir.isEmpty() && (d->dirty || !hasPath)) {
            const QString name = QStringLiteral("%1@%2").arg(hasPath ? QFileInfo(QString::fromStdString(d->path)).fileName() : QStringLiteral("new%1").arg(d->untitled)).arg(i);
            QFile backup(QDir(backupDir).filePath(name));
            if (backup.open(QIODevice::WriteOnly)) {
                const std::string text = documentText(e);
                backup.write(text.data(), static_cast<qint64>(text.size()));
                xml.writeAttribute(QStringLiteral("backupFilePath"), backup.fileName());
            }
        }
    };
    for (int i = 0; i < tabs_->count(); ++i) writeTab(editorAt(i), i);
    xml.writeEndElement();  // mainView
    xml.writeStartElement(QStringLiteral("subView"));
    xml.writeAttribute(QStringLiteral("activeIndex"), QString::number(subTabs_ ? subTabs_->currentIndex() : 0));
    for (int i = 0; subTabs_ && i < subTabs_->count(); ++i) writeTab(subEditorAt(i), 1000 + i);
    xml.writeEndElement();  // subView
    xml.writeEndElement();  // Session
    xml.writeEndElement();  // NotepadPlus
    xml.writeEndDocument();
    return true;
}

void MainWindow::restoreSession() {
    QFile f(configDir() + "/session.xml");
    if (!f.open(QIODevice::ReadOnly)) {  // sessão antiga: uma linha por arquivo
        QFile old(configDir() + "/session.txt");
        if (!old.open(QIODevice::ReadOnly | QIODevice::Text)) return;
        while (!old.atEnd()) {
            const QString line = QString::fromUtf8(old.readLine()).trimmed();
            if (!line.isEmpty() && QFileInfo::exists(line)) openFile(line);
        }
        return;
    }
    // O documento vazio que a janela cria ao abrir: some quando a sessão traz documentos, como no Notepad++.
    ScintillaEditBase* blank = nullptr;
    if (tabs_->count() == 1) {
        if (ScintillaEditBase* e = currentEditor()) {
            const Document* d = documentFor(e);
            if (d && d->path.empty() && !d->dirty && e->send(SCI_GETLENGTH, 0, 0) == 0) blank = e;
        }
    }
    QXmlStreamReader xml(&f);
    int active = 0;
    int subActive = 0;
    bool inSub = false;
    int restored = 0;
    while (!xml.atEnd()) {
        xml.readNext();
        if (!xml.isStartElement()) continue;
        if (xml.name() == QLatin1String("mainView")) { active = xml.attributes().value(QLatin1String("activeIndex")).toInt(); inSub = false; }
        if (xml.name() == QLatin1String("subView")) { subActive = xml.attributes().value(QLatin1String("activeIndex")).toInt(); inSub = true; }
        if (xml.name() != QLatin1String("File")) continue;
        const QXmlStreamAttributes a = xml.attributes();
        const QString filename = a.value(QLatin1String("filename")).toString();
        const QString backupPath = a.value(QLatin1String("backupFilePath")).toString();
        const bool real = QFileInfo(filename).isAbsolute();
        ScintillaEditBase* e = nullptr;
        if (real && QFileInfo::exists(filename)) {
            if (!openFile(filename)) continue;
            e = currentEditor();
        } else if (!backupPath.isEmpty() && QFileInfo::exists(backupPath)) {
            e = newDocument();
            const std::string enc = a.value(QLatin1String("encoding")).toString().toStdString();
            if (!enc.empty()) docs_[e].format.encoding = enc;
            if (real) docs_[e].path = filename.toStdString();  // o arquivo sumiu: o texto volta com o nome antigo
        } else {
            continue;
        }
        if (!backupPath.isEmpty()) {  // texto não salvo da sessão anterior
            QFile backup(backupPath);
            if (backup.open(QIODevice::ReadOnly)) {
                const QByteArray text = backup.readAll();
                e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>(text.constData()));
                e->send(SCI_EMPTYUNDOBUFFER, 0, 0);
            }
        }
        const QString lang = a.value(QLatin1String("lang")).toString();
        if (!lang.isEmpty() && lang != QLatin1String("Normal text")) {
            for (const LanguageDef& def : languageDefs()) {
                if (lang == QLatin1String(def.label)) { setLexerAt(indexOf(e), def.lexer, def.label); break; }
            }
        }
        const intptr_t pos = a.value(QLatin1String("startPos")).toLongLong();
        e->send(SCI_GOTOPOS, static_cast<uintptr_t>(qMin<intptr_t>(pos, e->send(SCI_GETLENGTH, 0, 0))), 0);
        e->send(SCI_SETFIRSTVISIBLELINE, static_cast<uintptr_t>(a.value(QLatin1String("firstVisibleLine")).toLongLong()), 0);
        applySessionTabState(e, a);
        updateTab(e);
        if (inSub) moveToOtherView(false);  // este documento ficava na segunda vista
        ++restored;
    }
    if (restored > 0 && blank) {
        const int at = indexOf(blank);
        const Document* d = documentFor(blank);
        if (at >= 0 && d && d->path.empty() && !d->dirty && blank->send(SCI_GETLENGTH, 0, 0) == 0) closeTab(at);
    }
    if (restored > 0 && active >= 0 && active < tabs_->count()) tabs_->setCurrentIndex(active);
    if (subTabs_ && subActive >= 0 && subActive < subTabs_->count()) subTabs_->setCurrentIndex(subActive);
}

void MainWindow::openFilesFromCommandLine(const QStringList& files, bool readOnly) {
    for (const QString& f : files) {
        if (openFile(f) && readOnly) setReadOnlyCurrent(true);
    }
}

void MainWindow::setReadOnlyCurrent(bool readOnly) {
    if (ScintillaEditBase* e = currentEditor()) {
        e->send(SCI_SETREADONLY, readOnly ? 1 : 0, 0);
        const int index = indexOf(e);
        if (index >= 0) notifyPlugins(NPPN_READONLYCHANGED, static_cast<uintptr_t>(index));
    }
    updateStatus();
}

// ---------------------------------------------------------------- monitoramento do arquivo

void MainWindow::watchPath(const std::string& path) {
    if (watcher_ && !path.empty()) watcher_->addPath(QString::fromStdString(path));
}

void MainWindow::onFileChanged(const QString& path) {
    if (Prefs::number("fileAutoDetect") == 1) return;  // Preferências > Diversos: sem detecção de mudanças
    for (auto& [editor, doc] : docs_) {
        if (QString::fromStdString(doc.path) == path) {
            notifyPlugins(NPPN_GLOBALMODIFIED, static_cast<uintptr_t>(indexOf(editor)));
            if (doc.dirty && !qEnvironmentVariableIsSet("QUILL_HEADLESS")) {  // alterado aqui e no disco: o usuário decide
                const QString question = tr("%1\n\nThis file has been modified by another program, and it also has unsaved changes here. Reload it and lose the changes?").arg(path);
                if (QMessageBox::question(this, tr("Quill"), question) != QMessageBox::Yes) {
                    if (QFileInfo::exists(path)) watcher_->addPath(path);
                    break;
                }
            }
            reloadEditor(editor);
            if (!isActiveWindow()) systemNotification(tr("File updated"), tr("%1 was changed on disk and reloaded.").arg(QFileInfo(path).fileName()));
            if (monitoring_ || Prefs::flag("scrollAfterUpdate")) editor->send(SCI_GOTOPOS, static_cast<uintptr_t>(editor->send(SCI_GETLENGTH, 0, 0)), 0);
            if (QFileInfo::exists(path)) watcher_->addPath(path);
            break;
        }
    }
}

// ---------------------------------------------------------------- painéis extras

void MainWindow::createExtraPanels() {
    // Histórico da área de transferência: duplo clique cola no cursor.
    clipDock_ = new QDockWidget(tr("Clipboard History"), this);
    clipDock_->setObjectName(QStringLiteral("clipboardHistory"));
    clipList_ = new QListWidget(clipDock_);
    clipDock_->setWidget(clipList_);
    addDockWidget(Qt::RightDockWidgetArea, clipDock_);
    clipDock_->hide();
    connect(QGuiApplication::clipboard(), &QClipboard::dataChanged, this, [this]() {
        const QString text = QGuiApplication::clipboard()->text();
        if (text.isEmpty() || (clipList_->count() > 0 && clipList_->item(0)->text() == text)) return;
        clipList_->insertItem(0, text);
        while (clipList_->count() > 20) delete clipList_->takeItem(clipList_->count() - 1);
    });
    connect(clipList_, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem* item) {
        if (ScintillaEditBase* e = currentEditor()) {
            const QByteArray utf8 = item->text().toUtf8();
            e->send(SCI_REPLACESEL, 0, reinterpret_cast<intptr_t>(utf8.constData()));
        }
    });

    // Caracteres ANSI (32 a 255): duplo clique insere o caractere no cursor.
    ansiDock_ = new QDockWidget(tr("ANSI Characters"), this);
    ansiDock_->setObjectName(QStringLiteral("ansiCharacters"));
    QTableWidget* grid = new QTableWidget(16, 16, ansiDock_);
    grid->horizontalHeader()->hide();
    grid->verticalHeader()->hide();
    for (int r = 0; r < 16; ++r) {
        for (int c = 0; c < 16; ++c) {
            const int code = 0x20 + r * 16 + c;
            grid->setItem(r, c, new QTableWidgetItem(code <= 0xFF ? QString(QChar(code)) : QString()));
        }
    }
    grid->resizeColumnsToContents();
    grid->resizeRowsToContents();
    connect(grid, &QTableWidget::itemDoubleClicked, this, [this](QTableWidgetItem* item) {
        if (item->text().isEmpty()) return;
        if (ScintillaEditBase* e = currentEditor()) {
            const QByteArray utf8 = item->text().toUtf8();
            e->send(SCI_REPLACESEL, 0, reinterpret_cast<intptr_t>(utf8.constData()));
        }
    });
    ansiDock_->setWidget(grid);
    addDockWidget(Qt::RightDockWidgetArea, ansiDock_);
    ansiDock_->hide();

    // Lista de tarefas: linhas com TODO ou FIXME em todos os documentos. Duplo clique vai à linha.
    taskDock_ = new QDockWidget(tr("Task List"), this);
    taskDock_->setObjectName(QStringLiteral("taskList"));
    taskList_ = new QListWidget(taskDock_);
    taskDock_->setWidget(taskList_);
    addDockWidget(Qt::BottomDockWidgetArea, taskDock_);
    taskDock_->hide();
    connect(taskList_, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem* item) {
        const QString path = item->data(Qt::UserRole).toString();
        const int line = item->data(Qt::UserRole + 1).toInt();
        if (!activatePath(path.toStdString()) && !openFile(path)) return;
        if (ScintillaEditBase* e = currentEditor()) e->send(SCI_GOTOLINE, static_cast<uintptr_t>(line - 1), 0);
    });

    // Resultados de Localizar em arquivos: duplo clique abre o arquivo na linha.
    resultsDock_ = new QDockWidget(tr("Find in Files"), this);
    resultsDock_->setObjectName(QStringLiteral("findInFiles"));
    resultsPanel_ = new FindInFiles::ResultsPanel(resultsDock_);
    resultsDock_->setWidget(resultsPanel_);
    addDockWidget(Qt::BottomDockWidgetArea, resultsDock_);
    resultsDock_->hide();
    connect(resultsPanel_, &FindInFiles::ResultsPanel::openRequested, this, [this](const QString& path, int line, int start, int length) {
        if (!activatePath(path.toStdString()) && !openFile(path)) return;
        ScintillaEditBase* e = currentEditor();
        if (!e) return;
        // O achado vem em posições do texto (UTF-16); o editor conta bytes UTF-8.
        const intptr_t lineStart = e->send(SCI_POSITIONFROMLINE, static_cast<uintptr_t>(line - 1), 0);
        const intptr_t lineEnd = e->send(SCI_GETLINEENDPOSITION, static_cast<uintptr_t>(line - 1), 0);
        QByteArray bytes(static_cast<int>(lineEnd - lineStart) + 1, '\0');  // +1: terminador do Scintilla
        Sci_TextRangeFull range{};
        range.chrg.cpMin = lineStart;
        range.chrg.cpMax = lineEnd;
        range.lpstrText = bytes.data();
        e->send(SCI_GETTEXTRANGEFULL, 0, reinterpret_cast<intptr_t>(&range));
        const QString text = QString::fromUtf8(bytes.constData());
        const intptr_t from = lineStart + text.left(start).toUtf8().size();
        const intptr_t to = from + text.mid(start, length).toUtf8().size();
        e->send(SCI_SETSEL, static_cast<uintptr_t>(from), to);
        e->send(SCI_SCROLLCARET, 0, 0);
    });

    // Backup, como o instantâneo do Notepad++: a cada 7 segundos (snapshotBackupTiming="7000"), os documentos com alterações
    // não salvas vão para ~/.local/share/quill/backup; depois de uma queda o texto volta ao abrir o programa.
    backupTimer_ = new QTimer(this);
    backupTimer_->setInterval(QSettings("Quill", "Quill").value("backupSeconds", 7).toInt() * 1000);
    connect(backupTimer_, &QTimer::timeout, this, [this]() {
        backupDirtyDocuments();
        if (sessionEnabled_) saveSession();  // a sessão também sobrevive a uma queda
    });
    backupTimer_->start();
}

void MainWindow::refreshTaskList() {
    if (!taskList_ || taskDock_->isHidden()) return;
    taskList_->clear();
    for (int i = 0; i < tabs_->count(); ++i) {
        ScintillaEditBase* e = editorAt(i);
        if (!e) continue;
        const std::string path = documentPathAt(i);
        const QString name = tabs_->tabText(i);
        const std::string text = documentText(e);
        int line = 1;
        size_t start = 0;
        while (true) {
            size_t end = text.find('\n', start);
            if (end == std::string::npos) end = text.size();
            const std::string row = text.substr(start, end - start);
            if (row.find("TODO") != std::string::npos || row.find("FIXME") != std::string::npos) {
                const QString shown = QStringLiteral("%1:%2: %3")
                                          .arg(name)
                                          .arg(line)
                                          .arg(QString::fromUtf8(row.data(), static_cast<int>(row.size())).trimmed());
                auto* item = new QListWidgetItem(shown);
                item->setData(Qt::UserRole, QString::fromStdString(path));
                item->setData(Qt::UserRole + 1, line);
                taskList_->addItem(item);
            }
            if (end == text.size()) break;
            start = end + 1;
            ++line;
        }
    }
}

int MainWindow::taskRows() const {
    return taskList_ ? taskList_->count() : 0;
}

void MainWindow::backupDirtyDocuments() {
    const QString dir = QDir::homePath() + QStringLiteral("/.local/share/quill/backup");
    QDir().mkpath(dir);
    for (int i = 0; i < tabs_->count(); ++i) {
        ScintillaEditBase* e = editorAt(i);
        const Document* d = documentFor(e);
        if (!e || !d || !d->dirty || d->path.empty()) continue;
        const QString name = QFileInfo(QString::fromStdString(d->path)).fileName() + QStringLiteral(".") +
                             QString::number(i) + QStringLiteral(".bak");
        QFile file(QDir(dir).filePath(name));
        if (file.open(QIODevice::WriteOnly)) {
            const std::string text = documentText(e);
            file.write(text.data(), static_cast<qint64>(text.size()));
        }
    }
}

void MainWindow::openFolderAsWorkspace(const QString& dir) {
    if (!fileModel_ || !fileTree_ || !QFileInfo(dir).isDir()) return;
    fileTree_->setRootIndex(fileModel_->index(dir));
    fileBrowser_->show();
}

// ---------------------------------------------------------------- temas de estilo

// Aplica o tema a todos os documentos abertos e aos próximos.
void MainWindow::applyTheme(const std::string& path) {
    currentThemePath_ = path;
    for (int i = 0; i < tabs_->count(); ++i) {
        if (ScintillaEditBase* e = editorAt(i)) {
            Themes::apply(e, path);
            applyLexerStyles(e);
        }
    }
    if (resultsPanel_) resultsPanel_->applyTheme(path);
    notifyPlugins(NPPN_WORDSTYLESUPDATED);
}

// Estilos da linguagem do documento, vindos do tema escolhido (se o tema tem essa linguagem).
void MainWindow::applyLexerStyles(ScintillaEditBase* e) {
    if (currentThemePath_.empty()) return;
    char name[64] = {0};
    e->send(SCI_GETLEXERLANGUAGE, 0, reinterpret_cast<intptr_t>(name));
    if (name[0] != '\0') Themes::applyLexerStyles(e, currentThemePath_, name);
}

// ---------------------------------------------------------------- painéis acoplados

void MainWindow::createDockPanels() {
    docList_ = new QDockWidget(tr("Document List"), this);
    docList_->setObjectName(QStringLiteral("documentList"));
    docListWidget_ = new QListWidget(docList_);
    docList_->setWidget(docListWidget_);
    addDockWidget(Qt::LeftDockWidgetArea, docList_);
    docList_->hide();
    connect(docListWidget_, &QListWidget::itemClicked, this,
            [this](QListWidgetItem* item) { activateIndex(docListWidget_->row(item)); });
    docListWidget_->setSelectionMode(QAbstractItemView::ExtendedSelection);
    docListWidget_->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(docListWidget_, &QWidget::customContextMenuRequested, this, [this](const QPoint& pos) {
        if (!docListWidget_->itemAt(pos)) return;
        QMenu menu(docListWidget_);
        QAction* close = menu.addAction(tr("Close"));
        if (menu.exec(docListWidget_->mapToGlobal(pos)) != close) return;
        closeDocListSelection(false);
    });

    fileBrowser_ = new QDockWidget(tr("File Browser"), this);
    fileBrowser_->setObjectName(QStringLiteral("fileBrowser"));
    fileModel_ = new QFileSystemModel(fileBrowser_);
    if (Prefs::flag("folderNoSymlinks")) fileModel_->setFilter(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::NoSymLinks);
    fileModel_->setRootPath(QDir::rootPath());
    fileTree_ = new QTreeView(fileBrowser_);
    fileTree_->setModel(fileModel_);
    fileTree_->setRootIndex(fileModel_->index(QDir::homePath()));
    fileTree_->setHeaderHidden(true);
    for (int c = 1; c < 4; ++c) fileTree_->hideColumn(c);
    connect(fileTree_, &QTreeView::activated, this, [this](const QModelIndex& index) {
        const QString path = fileModel_->filePath(index);
        if (QFileInfo(path).isFile()) openFile(path);  // pastas só são percorridas
    });
    fileBrowser_->setWidget(fileTree_);
    addDockWidget(Qt::LeftDockWidgetArea, fileBrowser_);
    fileBrowser_->hide();
}

bool MainWindow::docListShown() const {
    return docList_ && !docList_->isHidden();
}

void MainWindow::openFindInFiles() {
    findInFiles();
}

// Nome de um documento sem arquivo (NPPM_SETUNTITLEDNAME). Documento com arquivo mantém o nome do arquivo.
bool MainWindow::setUntitledName(int index, const std::string& name) {
    ScintillaEditBase* e = index < 0 ? currentEditor() : editorAt(index);
    const auto it = e ? docs_.find(e) : docs_.end();
    if (it == docs_.end() || !it->second.path.empty()) return false;
    it->second.untitledName = name;
    updateTab(e);
    return true;
}

// Rótulo da linguagem do documento da aba (-1: a atual), como o Quill mostra. Vazio se não há.
std::string MainWindow::languageLabelAt(int index) {
    ScintillaEditBase* e = index < 0 ? currentEditor() : editorAt(index);
    const auto it = e ? docs_.find(e) : docs_.end();
    return it == docs_.end() ? std::string() : it->second.language;
}

// Lexer do documento da aba (-1: a atual). Vazio se não há documento.
std::string MainWindow::lexerNameAt(int index) {
    ScintillaEditBase* e = index < 0 ? currentEditor() : editorAt(index);
    if (!e) return std::string();
    char buf[64] = {0};
    e->send(SCI_GETLEXERLANGUAGE, 0, reinterpret_cast<intptr_t>(buf));
    return buf;
}

// Troca a linguagem do documento da aba (-1: a atual); a aba escolhida passa a ser a ativa.
bool MainWindow::setLexerAt(int index, const std::string& lexer, const std::string& label) {
    if (index >= 0) {
        if (!editorAt(index)) return false;
        activateIndex(index);
    } else if (!currentEditor()) {
        return false;
    }
    setLanguage(lexer, label);
    return true;
}

void MainWindow::setDocListVisible(bool on) {
    if (!docList_) return;
    docList_->setVisible(on);
    refreshDocList();
}

int MainWindow::docListRows() const {
    return docListWidget_ ? docListWidget_->count() : 0;
}

bool MainWindow::fileBrowserShown() const {
    return fileBrowser_ && !fileBrowser_->isHidden();
}

// Mantém a lista igual às abas. Só trabalha quando o painel está visível.
void MainWindow::refreshDocList() {
    if (!docListWidget_ || docList_->isHidden()) return;
    docListWidget_->clear();
    for (int i = 0; i < tabs_->count(); ++i) docListWidget_->addItem(tabs_->tabText(i));
    if (activeIndex() >= 0) docListWidget_->setCurrentRow(activeIndex());
}

// ---------------------------------------------------------------- barra de ferramentas e eventos

// Barra padrão com os comandos que já existem nos menus (sem personalização).
bool MainWindow::toolBarHidden() const {
    return toolBar_ ? toolBar_->isHidden() : true;
}

// Notepad++ (Notepad_plus::fullScreenToggle / postItToggle / distractionFreeToggle, Notepad_plus.cpp): a tela cheia esconde o menu e as
// barras de ferramentas; o Post-It esconde barra de abas e de estado e põe a janela por cima de tudo, e esconde o menu e as barras só se
// a tela cheia não o fez; o modo sem distrações liga os dois, esconde a segunda vista e os painéis acopláveis e põe margens laterais de 1/4
// da largura (getDistractionFreePadding). Ao sair, cada um devolve só o que escondeu.
void MainWindow::hideMenuAndToolbars() {
    before_.menu = !menuBar()->isHidden();
    before_.tool = toolBar_ && !toolBar_->isHidden();
    menuBar()->hide();
    if (toolBar_) toolBar_->hide();
}

void MainWindow::showMenuAndToolbars() {
    if (before_.menu) menuBar()->show();
    if (toolBar_ && before_.tool) toolBar_->show();
}

void MainWindow::fullScreenToggle() {
    if (!fullScreen_) {
        before_.maximized = isMaximized();
        if (!postIt_) hideMenuAndToolbars();
        showFullScreen();
    } else {
        if (!postIt_) showMenuAndToolbars();
        if (!postIt_) {
            if (before_.maximized) showMaximized(); else showNormal();
        }
    }
    fullScreen_ = !fullScreen_;
}

void MainWindow::postItToggle() {
    if (!postIt_) {
        before_.onTop = (windowFlags() & Qt::WindowStaysOnTopHint) != 0;
        before_.tabbar = !tabs_->tabBar()->isHidden() && !tabBarHiddenByCommand_;
        before_.status = !statusBar()->isHidden();
        statusBar()->hide();
        if (before_.tabbar) setTabBarHidden(true);
        if (!before_.onTop) setAlwaysOnTop(true);
        if (!fullScreen_) {
            before_.maximized = isMaximized();
            hideMenuAndToolbars();
            showFullScreen();
        }
    } else {
        if (before_.status) statusBar()->show();
        if (before_.tabbar) setTabBarHidden(false);
        if (!before_.onTop) setAlwaysOnTop(false);
        if (!fullScreen_) {
            showMenuAndToolbars();
            if (before_.maximized) showMaximized(); else showNormal();
        }
    }
    postIt_ = !postIt_;
}

void MainWindow::distractionFreeToggle() {
    fullScreenToggle();
    postItToggle();
    int padding = 0;
    if (distractionFree_) {
        if (before_.subView && subTabs_) subTabs_->show();
        for (QWidget* d : before_.docks) if (d) d->show();
        before_.docks.clear();
        padding = static_cast<int>(Prefs::number("paddingLeft"));
    } else {
        before_.subView = subViewVisible();
        if (before_.subView) subTabs_->hide();
        before_.docks.clear();
        for (QDockWidget* d : findChildren<QDockWidget*>()) {
            if (!d->isHidden()) { before_.docks.push_back(d); d->hide(); }
        }
        const int w = split_ ? split_->width() : width();
        padding = w / 4 > 0 ? w / 4 : 0;
    }
    distractionFree_ = !distractionFree_;
    if (ScintillaEditBase* e = currentEditor()) {
        e->send(SCI_SETMARGINLEFT, 0, padding);
        e->send(SCI_SETMARGINRIGHT, 0, distractionFree_ ? padding : static_cast<int>(Prefs::number("paddingRight")));
    }
}

QString MainWindow::chromeStateForTests() const {
    return QStringLiteral("menu=%1 tool=%2 tab=%3 status=%4 top=%5 full=%6 sub=%7 docks=%8")
        .arg(!menuBar()->isHidden()).arg(toolBar_ && !toolBar_->isHidden()).arg(!tabs_->tabBar()->isHidden())
        .arg(!statusBar()->isHidden()).arg((windowFlags() & Qt::WindowStaysOnTopHint) != 0)
        // No Wayland o compositor confirma a tela cheia depois, em outro momento, e a confirmação atrasada reescreve o estado da janela:
        // lá vale o que o programa pediu.
        .arg(QGuiApplication::platformName() == QLatin1String("wayland") ? (fullScreen_ || postIt_) : isFullScreen())
        .arg(subTabs_ && !subTabs_->isHidden())
        .arg([this]() { int n = 0; for (QDockWidget* d : findChildren<QDockWidget*>()) n += d->isHidden() ? 0 : 1; return n; }());
}

void MainWindow::setToolBarHidden(bool hidden) {
    if (toolBar_) toolBar_->setVisible(!hidden);
}

void MainWindow::setToolBarIconSize(int px) {
    if (toolBar_) toolBar_->setIconSize(QSize(px, px));
    notifyPlugins(NPPN_TOOLBARICONSETCHANGED, static_cast<uintptr_t>(px));
}

void MainWindow::createToolBar() {
    QToolBar* bar = addToolBar(tr("Standard"));
    toolBar_ = bar;
    bar->setObjectName(QStringLiteral("standardToolBar"));  // o Qt precisa do nome para guardar o estado da janela
    bar->setAccessibleName(tr("Toolbar"));
    bar->setMovable(false);
    QSettings prefs("Quill", "Quill");  // Preferências: Barra de ferramentas
    bar->setIconSize(QSize(prefs.value("toolbarIconSize", 24).toInt(), prefs.value("toolbarIconSize", 24).toInt()));
    bar->setVisible(prefs.value("toolbarVisible", true).toBool());
    // Botões na ordem do Notepad++ (o índice vale para o toolbarButtonsConf.xml). O texto é o do menu no código-fonte,
    // com o &; ícone do tema do sistema e, sem ele, o ícone padrão do estilo. text nulo: separador.
    struct Button { int index; const char* text; const char* icon; QStyle::StandardPixmap fallback; };
    const Button buttons[] = {
        {0, "&New", "document-new", QStyle::SP_FileIcon},
        {1, "&Open...", "document-open", QStyle::SP_DirOpenIcon},
        {2, "&Save", "document-save", QStyle::SP_DialogSaveButton},
        {3, "Save All", "document-save-all", QStyle::SP_DialogSaveButton},
        {4, "&Close", "window-close", QStyle::SP_DialogCloseButton},
        {5, "Close &All", "window-close", QStyle::SP_DialogDiscardButton},
        {6, "Print...", "document-print", QStyle::SP_FileDialogDetailedView},
        {7, nullptr, nullptr, QStyle::SP_FileIcon},
        {8, "Cu&t", "edit-cut", QStyle::SP_TitleBarNormalButton},
        {9, "&Copy", "edit-copy", QStyle::SP_TitleBarNormalButton},
        {10, "&Paste", "edit-paste", QStyle::SP_TitleBarNormalButton},
        {11, nullptr, nullptr, QStyle::SP_FileIcon},
        {12, "&Undo", "edit-undo", QStyle::SP_ArrowBack},
        {13, "&Redo", "edit-redo", QStyle::SP_ArrowForward},
        {14, nullptr, nullptr, QStyle::SP_FileIcon},
        {15, "&Find...", "edit-find", QStyle::SP_FileDialogContentsView},
        {16, "&Replace...", "edit-find-replace", QStyle::SP_FileDialogContentsView},
        {17, nullptr, nullptr, QStyle::SP_FileIcon},
        {18, "Zoom &In", "zoom-in", QStyle::SP_ArrowUp},
        {19, "Zoom &Out", "zoom-out", QStyle::SP_ArrowDown},
        {20, nullptr, nullptr, QStyle::SP_FileIcon},
        {21, "Synchronize Vertical Scrolling", "go-down", QStyle::SP_ArrowDown},
        {22, "Synchronize Horizontal Scrolling", "go-next", QStyle::SP_ArrowRight},
        {23, nullptr, nullptr, QStyle::SP_FileIcon},
        {24, "Word Wrap", "format-justify-fill", QStyle::SP_FileDialogDetailedView},
        {25, "Show All Characters", "format-text-direction-ltr", QStyle::SP_FileDialogInfoView},
        {26, "Indent Guide", "format-indent-more", QStyle::SP_FileDialogInfoView},
        {27, nullptr, nullptr, QStyle::SP_FileIcon},
        {28, "Define your language...", "preferences-desktop-font", QStyle::SP_FileDialogListView},
        {29, "Document Map", "view-fullscreen", QStyle::SP_FileDialogContentsView},
        {30, "Document List", "view-list-text", QStyle::SP_FileDialogListView},
        {31, "Function List", "view-list-tree", QStyle::SP_FileDialogListView},
        {32, "Open Folder as Workspace", "folder-open", QStyle::SP_DirIcon},
        {33, nullptr, nullptr, QStyle::SP_FileIcon},
        {34, "Monitoring (tail -f)", "media-playback-start", QStyle::SP_MediaPlay},
        {35, nullptr, nullptr, QStyle::SP_FileIcon},
        {36, "Start Recording", "media-record", QStyle::SP_MediaPlay},
        {37, "Stop Recording", "media-playback-stop", QStyle::SP_MediaStop},
    };
    // toolbarButtonsConf.xml (~/.config/quill): esconde botões pelo índice do Notepad++ (hide="yes") ou todos (hideAll="yes").
    QSet<int> hidden;
    bool hideAll = false;
    QString iconFolder;
    bool haveIconSet = false;
    pluginButtonCount_ = 0;
    {
        QFile file(quillConfigDir() + QStringLiteral("/toolbarButtonsConf.xml"));
        if (file.open(QIODevice::ReadOnly)) {
            QXmlStreamReader xml(&file);
            bool inStandard = false;
            bool inPlugin = false;
            while (!xml.atEnd()) {
                xml.readNext();
                if (xml.isStartElement() && xml.name() == QLatin1String("Standard")) {
                    inStandard = true;
                    hideAll = xml.attributes().value(QLatin1String("hideAll")) == QLatin1String("yes");
                } else if (xml.isEndElement() && xml.name() == QLatin1String("Standard")) {
                    inStandard = false;
                } else if (inStandard && xml.isStartElement() && xml.name() == QLatin1String("Button") &&
                           xml.attributes().value(QLatin1String("hide")) == QLatin1String("yes")) {
                    hidden.insert(xml.attributes().value(QLatin1String("index")).toInt());
                } else if (xml.isStartElement() && xml.name() == QLatin1String("Plugin")) {  // botões de plugins, pela ordem
                    pluginHideAll_ = xml.attributes().value(QLatin1String("hideAll")) == QLatin1String("yes");
                    pluginButtonHidden_.clear();
                    inPlugin = true;
                } else if (xml.isEndElement() && xml.name() == QLatin1String("Plugin")) {
                    inPlugin = false;
                } else if (inPlugin && xml.isStartElement() && xml.name() == QLatin1String("Button")) {
                    pluginButtonHidden_.append(xml.attributes().value(QLatin1String("hide")) == QLatin1String("yes"));
                } else if (xml.isStartElement() && xml.name() == QLatin1String("ToolBarIcons")) {  // conjunto de ícones próprio
                    iconFolder = xml.attributes().value(QLatin1String("icoFolderName")).toString();
                    haveIconSet = true;
                }
            }
        }
    }
    // Nomes dos arquivos de ícone do Notepad++, por índice do botão (toolbarIcons/<pasta>/<nome>.ico|.png|.svg).
    static const char* const kIconFiles[] = {"new", "open", "save", "save-all", "close", "close-all", "print", nullptr, "cut", "copy", "paste", nullptr,
                                             "undo", "redo", nullptr, "find", "replace", nullptr, "zoom-in", "zoom-out", nullptr, "sync-vertical",
                                             "sync-horizontal", nullptr, "word-wrap", "all-chars", "indent-guide", nullptr, "udl-dlg", "doc-map",
                                             "doc-list", "function-list", "folder-as-workspace", nullptr, "monitoring", nullptr, "record", "stop-record",
                                             "playback", "playback-multiple", "save-macro"};
    // Conjuntos do Notepad++ que acompanham o Quill (Fluent, Fluent cheio e padrão): app/icons/<conjunto>/<nome>.png.
    static const struct { int index; const char* fluent; const char* standard; } kPackIcons[] = {
        {0, "new", "newFile"}, {1, "open", "openFile"}, {2, "save", "saveFile"}, {3, "saveall", "saveAll"}, {4, "close", "closeFile"},
        {5, "closeall", "closeAll"}, {6, "print", "print"}, {8, "cut", "cut"}, {9, "copy", "copy"}, {10, "paste", "paste"}, {12, "undo", "undo"},
        {13, "redo", "redo"}, {15, "find", "find"}, {16, "findrep", "findReplace"}, {18, "zoomIn", "zoomIn"}, {19, "zoomOut", "zoomOut"},
        {21, "syncV", "syncV"}, {22, "syncH", "syncH"}, {24, "wrap", "wrap"}, {25, "allChars", "allChars"}, {26, "indentGuide", "indentGuide"},
        {28, "udl", "udl"}, {29, "docMap", "docMap"}, {30, "docList", "docList"}, {31, "funcList", "funcList"}, {32, "fileBrowser", "fileBrowser"},
        {34, "monitoring", "monitoring"}, {36, "startrecord", "startRecord"}, {37, "stoprecord", "stopRecord"}, {38, "playrecord", "playRecord"},
        {39, "playrecord_m", "playRecord_m"}, {40, "saverecord", "saveRecord"}};
    const int iconSet = Prefs::number("toolbarIconSet");
    auto packIcon = [&](int index) {
        if (iconSet == 0) return QIcon();
        const QString installed = QCoreApplication::applicationDirPath() + QStringLiteral("/../share/quill/icons");
        const QString root = QFileInfo(installed).isDir() ? installed : QStringLiteral(QUILL_ICONS_DIR);
        const QString dir = root + "/" + (iconSet == 3 ? QStringLiteral("standard") : QString(iconSet == 1 ? "fluent-" : "filled-") + (darkMode_ ? "dark" : "light"));
        for (const auto& row : kPackIcons) {
            if (row.index != index) continue;
            const QString name = iconSet == 3 ? QString::fromLatin1(row.standard) : QString::fromLatin1(row.fluent);
            QIcon icon(dir + "/" + name + ".png");
            if (QFileInfo::exists(dir + "/" + name + "-disabled.png")) icon.addFile(dir + "/" + name + "-disabled.png", QSize(), QIcon::Disabled);
            return icon;
        }
        return QIcon();
    };
    auto customIcon = [&](int index) {
        const QIcon pack = packIcon(index);
        if (!pack.isNull() && !haveIconSet) return pack;
        if (!haveIconSet || index < 0 || index >= static_cast<int>(sizeof kIconFiles / sizeof *kIconFiles) || !kIconFiles[index]) return QIcon();
        const QString base = quillConfigDir() + QStringLiteral("/toolbarIcons/") + (iconFolder.isEmpty() ? QStringLiteral("default") : iconFolder) + "/" + kIconFiles[index];
        for (const char* ext : {".png", ".svg", ".ico"}) {
            if (QFileInfo::exists(base + ext)) return QIcon(base + ext);
        }
        return QIcon();
    };
    bar->setToolButtonStyle(Qt::ToolButtonIconOnly);
    if (!hideAll) {
        bool lastWasSeparator = true;
        for (const Button& button : buttons) {
            if (hidden.contains(button.index)) continue;
            if (!button.text) {
                if (!lastWasSeparator) bar->addSeparator();
                lastWasSeparator = true;
                continue;
            }
            const QString wanted = tr(button.text);  // o texto no idioma atual, como o menu o mostra
            for (QAction* a : findChildren<QAction*>()) {
                if (commandKey(a) != wanted || a->menu() != nullptr) continue;
                const QIcon custom = customIcon(button.index);
                const QIcon themed = QIcon::fromTheme(button.icon);
                a->setIcon(!custom.isNull() ? custom : themed.isNull() ? style()->standardIcon(button.fallback) : themed);
                a->setToolTip(QString(a->text()).remove('&'));
                bar->addAction(a);
                lastWasSeparator = false;
                break;
            }
        }
    }
    bar->setVisible(prefs.value("toolbarVisible", true).toBool() && !hideAll);
}

// Duplo clique numa aba fecha a aba (quando a opção está ligada).
bool MainWindow::eventFilter(QObject* watched, QEvent* event) {
    if (event->type() == QEvent::FocusIn) {
        if (auto* editor = qobject_cast<ScintillaEditBase*>(watched)) {
            const bool inSub = subTabs_ && subTabs_->indexOf(editor) >= 0;
            if (inSub != activeSub_ && docs_.count(editor)) {
                activeSub_ = inSub;  // a vista com o foco é a atual
                updateStatus();
            }
        }
    }
    if (event->type() == QEvent::ContextMenu) {
        if (auto* editor = qobject_cast<ScintillaEditBase*>(watched)) {
            showEditorMenu(editor, static_cast<QContextMenuEvent*>(event)->globalPos());
            return true;
        }
    }
    if (watched == tabs_->tabBar() && dblClickClose_ && event->type() == QEvent::MouseButtonDblClick) {
        const auto* mouse = static_cast<QMouseEvent*>(event);
        const int index = static_cast<WrapTabBar*>(tabs_->tabBar())->indexAt(mouse->position().toPoint());
        if (index >= 0) {
            closeTab(index);
            return true;
        }
    }
    return QMainWindow::eventFilter(watched, event);
}

// ---------------------------------------------------------------- menu Ajuda

void MainWindow::createHelpMenu() {
    QMenu* help = addTopMenu(menuBar(), "&Help");
    const QString repo = QStringLiteral("https://github.com/smacena/Quill-linux");
    QAction* about = help->addAction(tr("About Quill"));
    connect(about, &QAction::triggered, this, [this]() {
        QMessageBox::about(this, tr("About Quill"),
            tr("Quill %1 (API de plugins %2)\nEditor de texto e código para Linux.\nLicença: GPL-3.0-or-later.")
                .arg(QStringLiteral(QUILL_SDK_VERSION_STRING))
                .arg(QUILL_SDK_API_VERSION));
    });
    QAction* project = help->addAction(tr("Quill Project Page"));
    connect(project, &QAction::triggered, this, [repo]() { External::openUrl(QUrl(repo)); });
    QAction* updates = help->addAction(tr("Check for Updates..."));
    connect(updates, &QAction::triggered, this, [this]() { checkForUpdates(); });
    QAction* updaterProxy = help->addAction(tr("Set Updater Proxy..."));
    connect(updaterProxy, &QAction::triggered, this, [this]() {
        bool ok = false;
        QSettings prefs("Quill", "Quill");
        const QString proxy = QInputDialog::getText(this, tr("Set Updater Proxy"), tr("Proxy (http://host:port, empty for none):"), QLineEdit::Normal,
                                                    prefs.value("updaterProxy").toString(), &ok);
        if (ok) prefs.setValue("updaterProxy", proxy.trimmed());
    });
    QAction* helpPage = help->addAction(tr("Help"));
    connect(helpPage, &QAction::triggered, this, [repo]() { External::openUrl(QUrl(repo + "#readme")); });
    QAction* support = help->addAction(tr("Online Support"));
    connect(support, &QAction::triggered, this, [repo]() { External::openUrl(QUrl(repo + "/issues")); });
    QAction* pluginsHome = help->addAction(tr("Plugins Home"));
    connect(pluginsHome, &QAction::triggered, this,
            [repo]() { External::openUrl(QUrl(repo + "/tree/main/sdk/docs")); });
    QAction* forum = help->addAction(tr("Community Forum"));
    connect(forum, &QAction::triggered, this, [repo]() { External::openUrl(QUrl(repo + "/discussions")); });
    QAction* wiki = help->addAction(tr("Wiki / FAQ"));
    connect(wiki, &QAction::triggered, this, [repo]() { External::openUrl(QUrl(repo + "/wiki")); });
    help->addSeparator();
    QAction* args = help->addAction(tr("Command Line Arguments"));
    connect(args, &QAction::triggered, this, [this]() {
        QMessageBox mb(QMessageBox::Information, tr("Quill"), QString::fromUtf8(commandLineHelpText()), QMessageBox::Ok, this);
        mb.setTextFormat(Qt::PlainText);   // as opções têm "<" e ">"; texto puro mostra tudo como está
        mb.exec();
    });
    QAction* debug = help->addAction(tr("Debug Info"));
    connect(debug, &QAction::triggered, this, [this]() {
        QMessageBox::information(this, tr("Quill"),
            tr("Quill %1\nPlugin API %2\nQt %3\nOS: %4\nCPU: %5 (%6 cores)\nLocale: %7\nSettings: %8\nPlugins loaded: %9\n%10")
                .arg(QStringLiteral(QUILL_SDK_VERSION_STRING))
                .arg(QUILL_SDK_API_VERSION)
                .arg(QString::fromLatin1(qVersion()))
                .arg(QSysInfo::prettyProductName())
                .arg(QSysInfo::currentCpuArchitecture())
                .arg(QThread::idealThreadCount())
                .arg(QLocale().name())
                .arg(QSettings("Quill", "Quill").fileName())
                .arg(pluginCount())
                .arg(plugins_ ? [this]() { QStringList n; for (const PluginEntry& pe : plugins_->plugins()) n << QString::fromStdString(pe.name); return n.join(", "); }() : QString()));
    });
}

// ---------------------------------------------------------------- segunda vista, sincronização e painéis

// Segunda vista do documento da aba atual, num painel acoplado (embaixo). Editável; zoom e rolagem podem
// acompanhar a vista principal (Exibir > Synchronize ...).
void MainWindow::createOtherView() {
    otherDock_ = new QDockWidget(tr("Other View"), this);
    otherDock_->setObjectName(QStringLiteral("otherView"));
    otherView_ = new ScintillaEditBase(otherDock_);
    otherView_->send(SCI_SETMARGINTYPEN, 0, SC_MARGIN_NUMBER);
    otherView_->send(SCI_SETMARGINWIDTHN, 0, 40);
    otherDock_->setWidget(otherView_);
    addDockWidget(Qt::BottomDockWidgetArea, otherDock_);
    otherDock_->hide();
    connect(otherView_, &ScintillaEditBase::notify, this, [this](Scintilla::NotificationData* n) {
        if (static_cast<int>(n->nmhdr.code) == SCN_ZOOM) syncZoomFrom(otherView_);
    });
}

void MainWindow::setOtherViewVisible(bool on) {
    if (!otherDock_) return;
    otherDock_->setVisible(on);
    if (on) syncOtherView();
}

// A segunda vista mostra o documento da aba atual, com o tema escolhido.
void MainWindow::syncOtherView() {
    if (!otherView_ || !otherDock_ || otherDock_->isHidden()) return;
    ScintillaEditBase* e = currentEditor();
    if (!e) return;
    otherView_->send(SCI_SETDOCPOINTER, 0, e->send(SCI_GETDOCPOINTER, 0, 0));
    if (!currentThemePath_.empty()) Themes::apply(otherView_, currentThemePath_);
    applyLexerStyles(otherView_);
}

// Zoom da vista de origem vai para a outra (só quando Synchronize Zoom está ligado).
void MainWindow::syncZoomFrom(ScintillaEditBase* from) {
    if (!syncZoom_ || !otherView_ || !from) return;
    if (from != otherView_ && from != currentEditor()) return;  // só a aba atual sincroniza
    ScintillaEditBase* to = from == otherView_ ? currentEditor() : otherView_;
    if (!to || to == from) return;
    const intptr_t zoom = from->send(SCI_GETZOOM, 0, 0);
    if (to->send(SCI_GETZOOM, 0, 0) != zoom) to->send(SCI_SETZOOM, static_cast<uintptr_t>(zoom), 0);
}

namespace {
// Coluna do primeiro caractere visível: SCI_GETXOFFSET dividido pela largura de "P" (Notepad_plus::getSyncInfo / NppCommands.cpp).
intptr_t firstColumn(ScintillaEditBase* v) {
    const intptr_t pixel = v->send(SCI_TEXTWIDTH, STYLE_DEFAULT, reinterpret_cast<intptr_t>("P"));
    return pixel > 0 ? v->send(SCI_GETXOFFSET, 0, 0) / pixel : 0;
}
}  // namespace

// IDM_VIEW_SYNSCROLLV / SYNSCROLLH (NppCommands.cpp): ao ligar, guarda a diferença entre as duas vistas (linha e coluna do primeiro
// ponto visível); dali em diante a rolagem de uma vista move a outra para manter essa diferença.
void MainWindow::resetSyncOffsets() {
    if (!subTabs_) return;
    auto* mainE = qobject_cast<ScintillaEditBase*>(tabs_->currentWidget());
    auto* subE = qobject_cast<ScintillaEditBase*>(subTabs_->currentWidget());
    if (!mainE || !subE) return;
    if (syncScrollV_) syncLine_ = mainE->send(SCI_GETFIRSTVISIBLELINE, 0, 0) - subE->send(SCI_GETFIRSTVISIBLELINE, 0, 0);
    if (syncScrollH_) syncColumn_ = firstColumn(mainE) - firstColumn(subE);
}

// Rolagem da aba atual vai para a outra vista (Notepad_plus::synchronizeScroll em Notepad_plus.cpp): com a segunda vista aberta,
// a diferença guardada ao ligar é mantida; sem ela, o espelho do painel "Outra vista" (mesmo documento) acompanha a posição.
void MainWindow::syncScrollTo(ScintillaEditBase* from) {
    if (!syncScrollV_ && !syncScrollH_) return;
    if (subViewVisible()) {
        auto* mainE = qobject_cast<ScintillaEditBase*>(tabs_->currentWidget());
        auto* subE = qobject_cast<ScintillaEditBase*>(subTabs_->currentWidget());
        if (!mainE || !subE || (from != mainE && from != subE)) return;
        const bool fromMain = from == mainE;
        intptr_t line = 0, column = 0;
        if (syncScrollV_) {
            const intptr_t m = mainE->send(SCI_GETFIRSTVISIBLELINE, 0, 0), sb = subE->send(SCI_GETFIRSTVISIBLELINE, 0, 0);
            line = fromMain ? m - syncLine_ - sb : sb + syncLine_ - m;
        }
        if (syncScrollH_) {
            const intptr_t m = firstColumn(mainE), sb = firstColumn(subE);
            column = fromMain ? m - syncColumn_ - sb : sb + syncColumn_ - m;
        }
        if (line != 0 || column != 0) (fromMain ? subE : mainE)->send(SCI_LINESCROLL, static_cast<uintptr_t>(column), line);
        return;
    }
    if (!otherView_ || !otherDock_ || otherDock_->isHidden()) return;
    if (from != currentEditor()) return;
    if (syncScrollV_) otherView_->send(SCI_SETFIRSTVISIBLELINE, from->send(SCI_GETFIRSTVISIBLELINE, 0, 0), 0);
    if (syncScrollH_) otherView_->send(SCI_SETXOFFSET, from->send(SCI_GETXOFFSET, 0, 0), 0);
}

// Gerenciador de painéis acoplados: lista os painéis e mostra ou esconde cada um. Não é modal.
void MainWindow::showDockingManager() {
    if (!dockManager_) {
        QDialog* dialog = new QDialog(this);
        dialog->setObjectName(QStringLiteral("dockingManager"));
        dialog->setWindowTitle(tr("Docking Manager"));
        dialog->resize(340, 380);
        QVBoxLayout* layout = new QVBoxLayout(dialog);
        QListWidget* list = new QListWidget(dialog);
        layout->addWidget(list);
        QDialogButtonBox* buttons = new QDialogButtonBox(QDialogButtonBox::Close, dialog);
        layout->addWidget(buttons);
        QObject::connect(buttons, &QDialogButtonBox::rejected, dialog, &QDialog::hide);
        QObject::connect(list, &QListWidget::itemChanged, this, [this](QListWidgetItem* item) {
            if (QDockWidget* dock = findChild<QDockWidget*>(item->data(Qt::UserRole).toString())) {
                dock->setVisible(item->checkState() == Qt::Checked);
            }
        });
        dockManager_ = dialog;
    }
    QListWidget* list = dockManager_->findChild<QListWidget*>();
    list->blockSignals(true);
    list->clear();
    for (QDockWidget* dock : findChildren<QDockWidget*>()) {
        if (dock->objectName().isEmpty()) continue;
        QListWidgetItem* item = new QListWidgetItem(dock->windowTitle(), list);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(dock->isHidden() ? Qt::Unchecked : Qt::Checked);
        item->setData(Qt::UserRole, dock->objectName());
    }
    list->blockSignals(false);
    dockManager_->show();
    dockManager_->raise();
}

// ---------------------------------------------------------------- lista de funções e mapa do documento

namespace {

// Filtro da miniatura: o clique leva a linha clicada para o documento principal.
class MapClickFilter : public QObject {
public:
    MapClickFilter(std::function<void(const QPoint&)> onClick, QObject* parent)
        : QObject(parent), onClick_(std::move(onClick)) {}

protected:
    bool eventFilter(QObject* watched, QEvent* event) override {
        if (event->type() == QEvent::MouseButtonPress) onClick_(static_cast<QMouseEvent*>(event)->pos());
        return QObject::eventFilter(watched, event);
    }

private:
    std::function<void(const QPoint&)> onClick_;
};

}  // namespace

void MainWindow::createFunctionList() {
    funcDock_ = new QDockWidget(tr("Function List"), this);
    funcDock_->setObjectName(QStringLiteral("functionList"));
    // Barra do painel (functionListPanel.cpp): "Sort" alterna a ordem alfabética (A a Z) e o menu de preferências tem
    // "Sort functions (A to Z) by default" (sortFunctionList do Parameters.cpp), que vale como estado inicial do "Sort".
    QWidget* funcBox = new QWidget(funcDock_);
    QVBoxLayout* funcLayout = new QVBoxLayout(funcBox);
    funcLayout->setContentsMargins(0, 0, 0, 0);
    funcLayout->setSpacing(0);
    QHBoxLayout* funcBar = new QHBoxLayout;
    funcSort_ = new QToolButton(funcBox);
    funcSort_->setText(tr("Sort"));
    funcSort_->setToolTip(tr("Sort"));
    funcSort_->setCheckable(true);
    funcSort_->setChecked(QSettings("Quill", "Quill").value("sortFunctionList", false).toBool());
    connect(funcSort_, &QToolButton::toggled, this, [this]() { refreshFunctionList(); });
    QToolButton* funcPrefs = new QToolButton(funcBox);
    funcPrefs->setText(tr("Preferences"));
    funcPrefs->setPopupMode(QToolButton::InstantPopup);
    QMenu* funcPrefsMenu = new QMenu(funcPrefs);
    QAction* initialSort = funcPrefsMenu->addAction(tr("Sort functions (A to Z) by default"));
    initialSort->setObjectName(QStringLiteral("sortFunctionList"));
    initialSort->setCheckable(true);
    connect(funcPrefsMenu, &QMenu::aboutToShow, initialSort, [initialSort]() { initialSort->setChecked(QSettings("Quill", "Quill").value("sortFunctionList", false).toBool()); });
    connect(initialSort, &QAction::triggered, this, [](bool on) { QSettings("Quill", "Quill").setValue("sortFunctionList", on); });
    funcPrefs->setMenu(funcPrefsMenu);
    funcBar->addWidget(funcSort_);
    funcBar->addStretch();
    funcBar->addWidget(funcPrefs);
    funcLayout->addLayout(funcBar);
    funcList_ = new QListWidget(funcBox);
    funcLayout->addWidget(funcList_);
    funcDock_->setWidget(funcBox);
    addDockWidget(Qt::RightDockWidgetArea, funcDock_);
    funcDock_->hide();
    funcTimer_ = new QTimer(this);
    funcTimer_->setSingleShot(true);
    funcTimer_->setInterval(400);
    connect(funcTimer_, &QTimer::timeout, this, [this]() { refreshFunctionList(); });
    connect(funcList_, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem* item) {
        ScintillaEditBase* e = currentEditor();
        if (!e || !item->data(Qt::UserRole).isValid()) return;
        e->send(SCI_GOTOLINE, static_cast<uintptr_t>(item->data(Qt::UserRole).toInt()), 0);
        e->setFocus();
    });
}

void MainWindow::setFunctionListVisible(bool on) {
    if (!funcDock_) return;
    funcDock_->setVisible(on);
    refreshFunctionList();
}

// Refaz a lista com as funções do documento da aba atual (documentos grandes não têm lista).
void MainWindow::refreshFunctionList() {
    if (!funcDock_ || funcDock_->isHidden() || !funcList_) return;
    funcList_->clear();
    ScintillaEditBase* e = currentEditor();
    if (!e) return;
    if (e->send(SCI_GETLENGTH, 0, 0) > 5 * 1024 * 1024) {
        funcList_->addItem(tr("The document is too large for the function list."));
        return;
    }
    const Document* d = documentFor(e);
    const std::vector<FunctionList::Found> found = FunctionList::parse(e, FunctionList::parserFor(d ? LangKeywords::nameForLabel(d->language) : std::string()));
    if (found.empty()) {
        funcList_->addItem(tr("No functions found (or no function list for this language)."));
        return;
    }
    std::vector<FunctionList::Found> shown = found;
    if (funcSort_ && funcSort_->isChecked()) {
        // TreeView::sort (recursivo): os nós da raiz (funções soltas e classes) e as funções de cada classe em ordem alfabética.
        auto key = [](const FunctionList::Found& f) { return QString::fromUtf8((f.className.empty() ? f.name : f.className).c_str()); };
        std::stable_sort(shown.begin(), shown.end(), [&key](const FunctionList::Found& a, const FunctionList::Found& b) {
            const int c = key(a).compare(key(b), Qt::CaseInsensitive);
            if (c != 0) return c < 0;
            if (a.className.empty() != b.className.empty()) return a.className.empty();
            return QString::fromUtf8(a.name.c_str()).compare(QString::fromUtf8(b.name.c_str()), Qt::CaseInsensitive) < 0;
        });
    }
    QString lastClass;
    for (const FunctionList::Found& f : shown) {
        const QString cls = QString::fromUtf8(f.className.c_str());
        if (!cls.isEmpty() && cls != lastClass) {  // cabeçalho da classe, como a árvore do Notepad++
            QListWidgetItem* header = new QListWidgetItem(cls);
            QFont bold = header->font();
            bold.setBold(true);
            header->setFont(bold);
            header->setData(Qt::UserRole, f.line);
            funcList_->addItem(header);
        }
        lastClass = cls;
        QListWidgetItem* item = new QListWidgetItem(QStringLiteral("%1%2  (%3)").arg(cls.isEmpty() ? QString() : QStringLiteral("    "), QString::fromUtf8(f.name.c_str()).simplified()).arg(f.line + 1));
        item->setData(Qt::UserRole, f.line);
        funcList_->addItem(item);
    }
}

// Grava a lista de funções do documento atual (nome, tabulação e linha), um por linha. Caminho vazio: saída padrão.
bool MainWindow::exportFunctionList(const QString& path) {
    ScintillaEditBase* e = currentEditor();
    if (!e) return false;
    const Document* d = documentFor(e);
    QString out;
    for (const FunctionList::Found& f : FunctionList::parse(e, FunctionList::parserFor(d ? LangKeywords::nameForLabel(d->language) : std::string()))) {
        out += QStringLiteral("%1\t%2\n").arg(QString::fromUtf8(f.name.c_str()).simplified()).arg(f.line + 1);
    }
    if (path.isEmpty()) {
        std::fputs(out.toUtf8().constData(), stdout);
        return true;
    }
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) return false;
    file.write(out.toUtf8());
    return true;
}

// Miniatura do documento (Exibir > Document Map). Compartilha o texto da aba atual; clique leva à linha.
void MainWindow::createDocumentMap() {
    mapDock_ = new QDockWidget(tr("Document Map"), this);
    mapDock_->setObjectName(QStringLiteral("documentMap"));
    docMap_ = new ScintillaEditBase(mapDock_);
    for (int margin = 0; margin < 3; ++margin) docMap_->send(SCI_SETMARGINWIDTHN, static_cast<uintptr_t>(margin), 0);
    docMap_->send(SCI_SETZOOM, static_cast<uintptr_t>(-10), 0);  // miniatura: fonte bem menor
    docMap_->send(SCI_SETREADONLY, 1, 0);
    mapDock_->setWidget(docMap_);
    addDockWidget(Qt::RightDockWidgetArea, mapDock_);
    mapDock_->hide();
    auto onClick = [this](const QPoint& p) {
        ScintillaEditBase* main = currentEditor();
        if (!main || !docMap_) return;
        const intptr_t pos = docMap_->send(SCI_POSITIONFROMPOINT, static_cast<uintptr_t>(p.x()), p.y());
        const intptr_t line = docMap_->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(pos), 0);
        main->send(SCI_GOTOLINE, static_cast<uintptr_t>(line), 0);
    };
    auto* filter = new MapClickFilter(onClick, docMap_);
    docMap_->installEventFilter(filter);
    docMap_->viewport()->installEventFilter(filter);
    // Retângulo translúcido da área que o editor mostra, que acompanha a rolagem.
    mapOverlay_ = new MapOverlay(docMap_);
    mapOverlay_->show();
}

void MainWindow::updateMapOverlay() {
    ScintillaEditBase* main = currentEditor();
    if (!docMap_ || !mapOverlay_ || !main || !mapDock_ || !mapDock_->isVisible()) return;
    const intptr_t firstVisible = main->send(SCI_GETFIRSTVISIBLELINE, 0, 0);
    const intptr_t onScreen = main->send(SCI_LINESONSCREEN, 0, 0);
    auto yOf = [this, main](intptr_t visibleLine) {
        const intptr_t docLine = main->send(SCI_DOCLINEFROMVISIBLE, static_cast<uintptr_t>(visibleLine), 0);
        const intptr_t pos = docMap_->send(SCI_POSITIONFROMLINE, static_cast<uintptr_t>(docLine), 0);
        return static_cast<int>(docMap_->send(SCI_POINTYFROMPOSITION, 0, pos));
    };
    const int y1 = yOf(firstVisible);
    const int y2 = yOf(firstVisible + onScreen);
    mapOverlay_->setGeometry(docMap_->rect());
    static_cast<MapOverlay*>(mapOverlay_)->area = QRect(0, y1, docMap_->width(), qMax(6, y2 - y1));
    mapOverlay_->update();
}

void MainWindow::setDocumentMapVisible(bool on) {
    if (!mapDock_) return;
    mapDock_->setVisible(on);
    if (on) syncDocumentMap();
}

// A miniatura mostra o documento da aba atual (o mesmo texto, com o estilo próprio da miniatura).
void MainWindow::syncDocumentMap() {
    if (!docMap_) return;
    ScintillaEditBase* e = currentEditor();
    if (!e) return;
    docMap_->send(SCI_SETDOCPOINTER, 0, e->send(SCI_GETDOCPOINTER, 0, 0));
    updateMapOverlay();
}

// ---------------------------------------------------------------- painéis de projeto e margem de alterações

// Três painéis de pasta (Exibir > Project Panel 1 a 3). Cada um mostra a pasta escolhida no menu de contexto.
void MainWindow::createProjectPanels() {
    for (int i = 0; i < 3; ++i) {
        const QString key = QStringLiteral("projectPanel%1").arg(i + 1);
        QDockWidget* dock = new QDockWidget(tr("Project Panel %1").arg(i + 1), this);
        dock->setObjectName(key);
        ProjectPanel* panel = new ProjectPanel(dock);
        dock->setWidget(panel);
        addDockWidget(Qt::LeftDockWidgetArea, dock);
        dock->hide();
        projectDock_[i] = dock;
        projectTree_[i] = static_cast<QTreeView*>(static_cast<QAbstractItemView*>(panel->tree()));
        projectPanel_[i] = panel;
        connect(panel, &ProjectPanel::openRequested, this, [this](const QString& path) { openFile(path); });
        connect(panel, &ProjectPanel::workspaceChanged, this, [i, panel, dock, key]() {
            QSettings("Quill", "Quill").setValue(key, panel->workspacePath());
            dock->setWindowTitle(QObject::tr("Project Panel %1").arg(i + 1) + (panel->workspacePath().isEmpty() ? QString() : ": " + QFileInfo(panel->workspacePath()).fileName()));
        });
        const QString saved = QSettings("Quill", "Quill").value(key).toString();
        if (!saved.isEmpty() && QFileInfo(saved).isFile()) panel->openWorkspace(saved);
    }
}

// Abre o espaço de trabalho (XML do Notepad++) num painel de projeto.
bool MainWindow::openProjectWorkspace(int index, const QString& path) {
    if (index < 0 || index > 2 || !projectPanel_[index]) return false;
    return projectPanel_[index]->openWorkspace(path);
}

void MainWindow::showProjectPanel(int index, bool on) {
    if (index < 0 || index > 2 || !projectDock_[index]) return;
    projectDock_[index]->setVisible(on);
}

// Exibir > Document Change Margin: faixa amarela nas linhas alteradas e verde nas já salvas.
void MainWindow::setChangeMargin(bool on) {
    QSettings(QStringLiteral("Quill"), QStringLiteral("Quill")).setValue(QStringLiteral("changeMargin"), on);
    for (int i = 0; i < tabs_->count(); ++i) {
        if (ScintillaEditBase* e = editorAt(i)) configureChangeMargin(e, on);
    }
}

void MainWindow::configureChangeMargin(ScintillaEditBase* e, bool on) {
    constexpr int kMargin = 3;      // margens 0 a 2 já são de números, marcadores e dobras
    constexpr int kChanged = 25;    // marcas de alteração (fora da faixa dos plugins)
    constexpr int kSaved = 26;
    e->send(SCI_MARKERDEFINE, kChanged, SC_MARK_FULLRECT);
    e->send(SCI_MARKERSETBACK, kChanged, 0x00C8FF);  // amarelo (BBGGRR)
    e->send(SCI_MARKERDEFINE, kSaved, SC_MARK_FULLRECT);
    e->send(SCI_MARKERSETBACK, kSaved, 0x00C800);    // verde (BBGGRR)
    e->send(SCI_SETMARGINTYPEN, kMargin, SC_MARGIN_SYMBOL);
    e->send(SCI_SETMARGINMASKN, kMargin, (1 << kChanged) | (1 << kSaved));
    e->send(SCI_SETMARGINWIDTHN, kMargin, on ? 4 : 0);
}

// Ao salvar, as alterações passam de amarelo a verde (continuam no histórico).
void MainWindow::markSavedChanges(ScintillaEditBase* e) {
    constexpr int kChanged = 25;
    constexpr int kSaved = 26;
    intptr_t line = e->send(SCI_MARKERNEXT, 0, 1 << kChanged);
    while (line >= 0) {
        e->send(SCI_MARKERDELETE, static_cast<uintptr_t>(line), kChanged);
        e->send(SCI_MARKERADD, static_cast<uintptr_t>(line), kSaved);
        line = e->send(SCI_MARKERNEXT, static_cast<uintptr_t>(line + 1), 1 << kChanged);
    }
}

// ---------------------------------------------------------------- linha de comando, rede e mensagens entre plugins

void MainWindow::notifyCommandLineMessage(const std::string& message) {
    notifyPlugins(NPPN_CMDLINEPLUGINMSG, reinterpret_cast<uintptr_t>(message.c_str()));  // vale durante a chamada
}

bool MainWindow::setCurrentUserLanguage(const std::string& name) {
    userLanguages_ = Udl::loadAll();
    if (!Udl::findByName(userLanguages_, name)) return false;
    setUserLanguage(name);
    return true;
}

intptr_t MainWindow::relayToPlugin(const std::string& dest, unsigned int msg, uintptr_t wParam, intptr_t lParam) {
    return plugins_ ? plugins_->relay(dest, msg, wParam, lParam) : 0;
}

// Digita o texto aos poucos num documento novo. Velocidade: 1 lenta, 2 média, 3 rápida.
// Dica de parâmetros: aparece ao digitar o caractere de início da função, avança a cada separador e some no fim.
void MainWindow::updateCallTip(ScintillaEditBase* editor, const Apis::Api& api, char typed, int overload) {
    const std::string start = api.startFunc.empty() ? "(" : api.startFunc;
    const std::string stop = api.stopFunc.empty() ? ")" : api.stopFunc;
    if (std::string(1, typed) == stop) {
        editor->send(SCI_CALLTIPCANCEL, 0, 0);
        return;
    }
    if (std::string(1, typed) != start && std::string(1, typed) != api.paramSeparator) return;
    // Procura para trás o início da chamada aberta e conta os separadores até o cursor.
    const intptr_t caret = editor->send(SCI_GETCURRENTPOS, 0, 0);
    const intptr_t line = editor->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(caret), 0);
    const intptr_t lineStart = editor->send(SCI_POSITIONFROMLINE, static_cast<uintptr_t>(line), 0);
    std::string text(static_cast<size_t>(caret - lineStart) + 1, '\0');  // +1: terminador do Scintilla
    Sci_TextRangeFull range{};
    range.chrg.cpMin = lineStart;
    range.chrg.cpMax = caret;
    range.lpstrText = text.data();
    editor->send(SCI_GETTEXTRANGEFULL, 0, reinterpret_cast<intptr_t>(&range));
    text.resize(static_cast<size_t>(caret - lineStart));
    int depth = 0;
    int param = 0;
    size_t open = std::string::npos;
    for (size_t i = text.size(); i-- > 0;) {
        const char c = text[i];
        if (std::string(1, c) == stop) ++depth;
        else if (std::string(1, c) == start) {
            if (depth == 0) { open = i; break; }
            --depth;
        } else if (depth == 0 && std::string(1, c) == api.paramSeparator) ++param;
    }
    if (open == std::string::npos) return;
    size_t nameEnd = open;
    size_t nameStart = nameEnd;
    while (nameStart > 0 && (std::isalnum(static_cast<unsigned char>(text[nameStart - 1])) || text[nameStart - 1] == '_' ||
                             api.extraWordChars.find(text[nameStart - 1]) != std::string::npos)) {
        --nameStart;
    }
    const std::string tip = Apis::callTip(api, text.substr(nameStart, nameEnd - nameStart), param, overload);
    if (tip.empty()) return;
    lastCallTip_ = tip;
    editor->send(SCI_CALLTIPSHOW, static_cast<uintptr_t>(caret), reinterpret_cast<intptr_t>(tip.c_str()));
}

void MainWindow::ghostType(const QString& text, int speed) {
    ScintillaEditBase* e = newDocument();
    QTimer* timer = new QTimer(this);
    auto position = std::make_shared<int>(0);
    connect(timer, &QTimer::timeout, this, [this, e, timer, text, position]() {
        if (!docs_.count(e) || *position >= text.size()) {
            timer->stop();
            timer->deleteLater();
            return;
        }
        const QByteArray piece = QString(text.at(*position)).toUtf8();
        e->send(SCI_ADDTEXT, static_cast<uintptr_t>(piece.size()), reinterpret_cast<intptr_t>(piece.constData()));
        ++*position;
    });
    timer->start(speed <= 1 ? 90 : (speed >= 3 ? 15 : 40));
}

// -r: pastas e nomes com curinga (* ou ?) viram os arquivos que contêm, em todas as subpastas (até 2000).
QStringList MainWindow::expandRecursive(const QStringList& args) {
    QStringList out;
    constexpr int kMax = 2000;
    for (const QString& arg : args) {
        const QFileInfo info(arg);
        if (info.isDir()) {
            QDirIterator it(arg, QDir::Files, QDirIterator::Subdirectories);
            while (it.hasNext() && out.size() < kMax) out << it.next();
        } else if (info.fileName().contains(QLatin1Char('*')) || info.fileName().contains(QLatin1Char('?'))) {
            QDirIterator it(info.path(), {info.fileName()}, QDir::Files, QDirIterator::Subdirectories);
            while (it.hasNext() && out.size() < kMax) out << it.next();
        } else {
            out << arg;
        }
    }
    return out;
}

bool MainWindow::isNetworkFileSystem(const QString& fsType) {
    static const QStringList kinds = {QStringLiteral("nfs"),  QStringLiteral("nfs4"),       QStringLiteral("cifs"),
                                      QStringLiteral("smb"),  QStringLiteral("smb2"),       QStringLiteral("smb3"),
                                      QStringLiteral("smbfs"), QStringLiteral("sshfs"),     QStringLiteral("fuse.sshfs"),
                                      QStringLiteral("9p"),   QStringLiteral("afs"),        QStringLiteral("davfs"),
                                      QStringLiteral("fuse.davfs"), QStringLiteral("ceph"), QStringLiteral("glusterfs")};
    return kinds.contains(fsType.toLower());
}

// Procura em `root` (e nas subpastas) outro arquivo com o mesmo nome do que sumiu.
QString MainWindow::locateMoved(const QString& missing, const QString& root) {
    const QString name = QFileInfo(missing).fileName();
    if (name.isEmpty() || !QDir(root).exists()) return QString();
    QDirIterator it(root, {name}, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString found = it.next();
        if (QFileInfo(found).absoluteFilePath() != QFileInfo(missing).absoluteFilePath()) return found;
    }
    return QString();
}

// Arquivo recente que sumiu: procura o que mudou de pasta ao lado; sem achar, pergunta onde ele está.
void MainWindow::openRecent(const QString& path) {
    if (QFileInfo::exists(path)) {
        openFile(path);
        return;
    }
    QDir root(QFileInfo(path).absolutePath());
    while (!root.exists() && root.cdUp()) {
    }
    root.cdUp();  // a pasta de cima: acha arquivos movidos para uma pasta irmã
    QString found = locateMoved(path, root.absolutePath());
    if (found.isEmpty()) {
        found = External::openFile(this, tr("File not found: locate it"), root.absolutePath(),
                                             QFileInfo(path).fileName());
    }
    if (found.isEmpty()) return;
    QSettings settings("Quill", "Quill");
    QStringList list = settings.value("recentFiles").toStringList();
    list.removeAll(path);
    settings.setValue("recentFiles", list);
    openFile(found);
}

// ---------------------------------------------------------------- linguagens definidas pelo usuário

// Linguagem > User Defined Language, com os comandos para definir uma linguagem, abrir a pasta e a coleção.
void MainWindow::createUserLanguageMenu(QMenu* lang) {
    userLanguages_ = Udl::loadAll();
    userLangMenu_ = lang->addMenu(tr("User Defined Language"));
    rebuildUserLanguageMenu();
    QAction* define = lang->addAction(tr("Define your language..."));
    connect(define, &QAction::triggered, this, [this]() { defineUserLanguage(); });
    QAction* folder = lang->addAction(tr("Open user defined languages folder"));
    connect(folder, &QAction::triggered, this, [this]() {
        QDir().mkpath(Udl::directory());
        External::openUrl(QUrl::fromLocalFile(Udl::directory()));
    });
    QAction* site = lang->addAction(tr("User Defined Language Collection Site"));
    connect(site, &QAction::triggered, this, [this]() {
        External::openUrl(QUrl(QStringLiteral("https://github.com/notepad-plus-plus/userDefinedLanguages")));
    });
    lang->addSeparator();
}

void MainWindow::rebuildUserLanguageMenu() {
    if (!userLangMenu_) return;
    userLangMenu_->clear();
    if (userLanguages_.empty()) {
        userLangMenu_->addAction(tr("None"))->setEnabled(false);
        return;
    }
    for (const Udl::UserLanguage& lang : userLanguages_) {
        const std::string name = lang.name;
        QAction* item = userLangMenu_->addAction(QString::fromUtf8(name.c_str()));
        connect(item, &QAction::triggered, this, [this, name]() { setUserLanguage(name); });
    }
}

// Aplica a definição ao documento atual: sem lexer do Lexilla, com o realce da definição.
void MainWindow::setUserLanguage(const std::string& name) {
    ScintillaEditBase* e = currentEditor();
    const Udl::UserLanguage* lang = Udl::findByName(userLanguages_, name);
    if (!e || !lang) return;
    e->send(SCI_SETILEXER, 0, 0);
    auto it = docs_.find(e);
    if (it != docs_.end()) {
        it->second.language = lang->name;
        it->second.userLanguage = lang->name;
    }
    restyleUserLanguage(e);
    updateStatus();
}

void MainWindow::restyleUserLanguage(ScintillaEditBase* e) {
    const auto it = docs_.find(e);
    if (it == docs_.end() || it->second.userLanguage.empty()) return;
    if (const Udl::UserLanguage* lang = Udl::findByName(userLanguages_, it->second.userLanguage)) {
        Udl::applyStyles(e, *lang);
    }
}

// ---------------------------------------------------------------- aparência e busca incremental

// As 12 cores do NppDarkMode::Colors: fundo, fundo suave, fundo ao passar o mouse, fundo puro, fundo de erro, texto,
// texto escuro, texto desabilitado, link, borda, borda ao passar o mouse, borda desabilitada. Tons: preto, vermelho,
// verde, azul, roxo, ciano, oliva e personalizado (settings darkTone e darkColor0..11).
std::array<QColor, 12> MainWindow::darkModeColors() const {
    const unsigned base[12] = {0x202020, 0x383838, 0x454545, 0x202020, 0xB00000, 0xE0E0E0, 0xC0C0C0, 0x808080, 0xFFFF00, 0x646464, 0x9B9B9B, 0x484848};
    const unsigned offsets[7] = {0x000000, 0x100000, 0x001000, 0x000020, 0x100020, 0x001020, 0x101000};
    QSettings settings("Quill", "Quill");
    const int tone = settings.value("darkTone", 0).toInt();
    std::array<QColor, 12> out;
    for (int i = 0; i < 12; ++i) {
        if (tone == 7) {
            out[static_cast<size_t>(i)] = QColor(settings.value(QStringLiteral("darkColor%1").arg(i), QColor(base[i] | 0xFF000000u).name()).toString());
            continue;
        }
        unsigned v = base[i];
        const bool shifts = i <= 3 || i >= 9;  // fundos e bordas acompanham o tom; texto, erro e link não
        if (shifts && tone >= 1 && tone <= 6) {
            if (i == 9) v += 0x1C1C1C;
            v += offsets[tone];
        }
        out[static_cast<size_t>(i)] = QColor((v >> 16) & 0xFF, (v >> 8) & 0xFF, v & 0xFF);
    }
    return out;
}

// O sistema trocou de tema (claro <-> escuro): com "acompanhar o sistema" ligado, o Quill troca junto, sem reiniciar,
// como o Notepad++ faz no Windows. Os plugins recebem NPPN_DARKMODECHANGED por dentro de applyDarkMode.
void MainWindow::changeEvent(QEvent* event) {
    QMainWindow::changeEvent(event);
    const bool paletteEvent = event->type() == QEvent::PaletteChange || event->type() == QEvent::ApplicationPaletteChange;
    if (!paletteEvent || applyingDarkMode_) return;
    if (!QSettings("Quill", "Quill").value("darkFollowSystem", false).toBool()) return;
    const bool dark = QApplication::palette().color(QPalette::Window).lightness() < 128;
    if (dark != darkMode_) applyDarkMode(dark);
}

// Cores escuras da interface (Preferências > Modo escuro). As cores do editor continuam vindo do tema.
void MainWindow::applyDarkMode(bool on) {
    darkMode_ = on;
    applyingDarkMode_ = true;
    struct Guard { bool* flag; ~Guard() { *flag = false; } } guard{&applyingDarkMode_};
    auto autoTheme = [this](const char* name) {  // sem tema escolhido: o padrão do modo
        const std::string path = Themes::pathFor(name);
        if (!themeChosen_ && QFileInfo::exists(QString::fromStdString(path))) applyTheme(path);
    };
    if (!on) {
        QApplication::setPalette(QPalette());
        autoTheme("Default (stylers.xml)");
        notifyPlugins(NPPN_DARKMODECHANGED);
        return;
    }
    QApplication::setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
    const std::array<QColor, 12> c = darkModeColors();
    QPalette p;
    p.setColor(QPalette::Window, c[3]);
    p.setColor(QPalette::WindowText, c[5]);
    p.setColor(QPalette::Base, c[1]);
    p.setColor(QPalette::AlternateBase, c[0]);
    p.setColor(QPalette::Text, c[5]);
    p.setColor(QPalette::Button, c[1]);
    p.setColor(QPalette::ButtonText, c[5]);
    p.setColor(QPalette::ToolTipBase, c[2]);
    p.setColor(QPalette::ToolTipText, c[5]);
    p.setColor(QPalette::Link, c[8]);
    p.setColor(QPalette::Mid, c[9]);
    p.setColor(QPalette::Dark, c[9]);
    p.setColor(QPalette::Midlight, c[10]);
    p.setColor(QPalette::BrightText, c[4]);
    p.setColor(QPalette::PlaceholderText, c[7]);
    p.setColor(QPalette::Highlight, QColor(38, 79, 120));
    p.setColor(QPalette::HighlightedText, Qt::white);
    p.setColor(QPalette::Disabled, QPalette::Text, c[7]);
    p.setColor(QPalette::Disabled, QPalette::ButtonText, c[7]);
    p.setColor(QPalette::Disabled, QPalette::WindowText, c[7]);
    QApplication::setPalette(p);
    autoTheme("DarkModeDefault");  // sem tema escolhido, o escuro padrão
    notifyPlugins(NPPN_DARKMODECHANGED);
}

// Busca incremental: a barra procura enquanto o texto é digitado. Enter: próximo; Shift+Enter: anterior; Esc: fecha.
void MainWindow::showIncrementalSearch() {
    if (!incBar_) {
        QToolBar* bar = new QToolBar(tr("Incremental Search Bar"), this);
        bar->setObjectName(QStringLiteral("incrementalSearch"));
        bar->setMovable(false);
        QLineEdit* edit = new QLineEdit(bar);
        edit->setPlaceholderText(tr("Incremental search"));
        bar->addWidget(edit);
        // Parameters.cpp (FindHistory e GUIConfig Searching): incrementalHighlightAll, incrementalMatchCase e incrementalSearchBarAtTop.
        QSettings cfg("Quill", "Quill");
        QCheckBox* highlightAll = new QCheckBox(tr("Highlight all"), bar);
        highlightAll->setChecked(cfg.value("find/incrementalHighlightAll", false).toBool());
        QCheckBox* matchCase = new QCheckBox(tr("Match case"), bar);
        matchCase->setChecked(cfg.value("find/incrementalMatchCase", false).toBool());
        // incrementalCount (FindHistory, padrão sim): a caixa "Count" e o "n/total" ao lado (FindIncrementDlg::setFindStatus).
        QCheckBox* countBox = new QCheckBox(tr("Count"), bar);
        countBox->setChecked(cfg.value("find/incrementalCount", true).toBool());
        QLabel* status = new QLabel(bar);
        status->setObjectName(QStringLiteral("incrementalStatus"));
        bar->addWidget(highlightAll);
        bar->addWidget(matchCase);
        bar->addWidget(countBox);
        bar->addWidget(status);
        addToolBar(cfg.value("find/incrementalSearchBarAtTop", false).toBool() ? Qt::TopToolBarArea : Qt::BottomToolBarArea, bar);
        incBar_ = bar;
        auto options = [edit, matchCase]() {
            FindOptions opts;
            opts.text = edit->text().toUtf8().toStdString();
            opts.matchCase = matchCase->isChecked();
            return opts;
        };
        // FindIncrementDlg::setFindStatus: "Phrase not found"; com "Count", "n/total" (commafyInt) e, se a busca deu a volta,
        // " - Reached end of page, continued from top" (para trás: "Reached top of page, continued from bottom").
        auto showStatus = [this, edit, countBox, status, options](ScintillaEditBase* e, bool found, bool forward, intptr_t from) {
            if (edit->text().isEmpty()) { status->clear(); return; }
            if (!found) { status->setText(tr("Phrase not found")); return; }
            const intptr_t a = e->send(SCI_GETSELECTIONSTART, 0, 0), b = e->send(SCI_GETSELECTIONEND, 0, 0);
            QString text;
            if (countBox->isChecked()) {
                const auto matches = FindOps::allMatches(e, options());
                int nth = 0;
                for (size_t i = 0; i < matches.size(); ++i) if (matches[i].first == a && matches[i].second == b) { nth = static_cast<int>(i) + 1; break; }
                auto commafy = [](long long n) {
                    QString digits = QString::number(n);
                    for (int i = digits.size() - 3; i > 0; i -= 3) digits.insert(i, QLatin1Char(','));
                    return digits;
                };
                if (!matches.empty()) text = commafy(nth) + QLatin1Char('/') + commafy(static_cast<long long>(matches.size()));
            }
            const bool wrapped = forward ? a < from : a > from;
            if (wrapped) {
                const QString note = forward ? tr("Reached end of page, continued from top") : tr("Reached top of page, continued from bottom");
                text = text.isEmpty() ? note : text + QStringLiteral(" - ") + note;
            }
            status->setText(text);
        };
        auto refresh = [this, edit, highlightAll, options, showStatus]() {
            ScintillaEditBase* e = currentEditor();
            if (!e) return;
            e->send(SCI_SETSEL, static_cast<uintptr_t>(incStart_), incStart_);  // a busca recomeça do ponto inicial
            showStatus(e, FindOps::findNext(e, options()), true, incStart_);
            if (highlightAll->isChecked() && incBar_ && !incBar_->isHidden()) FindOps::markIncremental(e, options());
            else FindOps::unmarkIncremental(e);
        };
        connect(edit, &QLineEdit::textChanged, this, refresh);
        connect(highlightAll, &QCheckBox::toggled, this, [refresh](bool on) {
            QSettings("Quill", "Quill").setValue("find/incrementalHighlightAll", on);
            refresh();
        });
        connect(matchCase, &QCheckBox::toggled, this, [refresh](bool on) {
            QSettings("Quill", "Quill").setValue("find/incrementalMatchCase", on);
            refresh();
        });
        connect(countBox, &QCheckBox::toggled, this, [refresh](bool on) {
            QSettings("Quill", "Quill").setValue("find/incrementalCount", on);
            refresh();
        });
        connect(bar, &QToolBar::visibilityChanged, this, [this](bool visible) {
            if (!visible) if (ScintillaEditBase* e = currentEditor()) FindOps::unmarkIncremental(e);
        });
        connect(edit, &QLineEdit::returnPressed, this, [this, options, showStatus]() {
            ScintillaEditBase* e = currentEditor();
            if (!e) return;
            const intptr_t from = e->send(SCI_GETSELECTIONSTART, 0, 0);
            if (QGuiApplication::keyboardModifiers() & Qt::ShiftModifier) {
                showStatus(e, FindOps::findPrev(e, options()), false, from);
            } else {
                showStatus(e, FindOps::findNext(e, options()), true, from);
            }
        });
        QShortcut* close = new QShortcut(QKeySequence(Qt::Key_Escape), edit);
        close->setContext(Qt::WidgetShortcut);
        connect(close, &QShortcut::activated, bar, [this, bar]() {
            if (ScintillaEditBase* e = currentEditor()) FindOps::unmarkIncremental(e);
            bar->hide();
        });
    }
    if (ScintillaEditBase* e = currentEditor()) incStart_ = e->send(SCI_GETSELECTIONSTART, 0, 0);
    incBar_->show();
    QLineEdit* edit = incBar_->findChild<QLineEdit*>();
    edit->setFocus();
    edit->selectAll();
}

// ---------------------------------------------------------------- temas de estilo

// Refaz o submenu de temas: um item por tema (do sistema e do usuário), um marcado por vez.
void MainWindow::rebuildThemesMenu() {
    if (!themesMenu_) return;
    for (QAction* action : themesMenu_->actions()) delete action;
    themesMenu_->clear();
    for (QActionGroup* old : themesMenu_->findChildren<QActionGroup*>(QString(), Qt::FindDirectChildrenOnly)) delete old;
    QActionGroup* group = new QActionGroup(themesMenu_);
    group->setExclusive(true);
    for (const std::string& theme : Themes::names()) {
        QAction* item = themesMenu_->addAction(QString::fromStdString(theme));
        item->setCheckable(true);
        group->addAction(item);
        const std::string path = Themes::pathFor(theme);
        connect(item, &QAction::triggered, themesMenu_, [this, path, theme]() {
            themeChosen_ = true;
            QSettings("Quill", "Quill").setValue("theme", QString::fromStdString(theme));  // vale na próxima abertura
            applyTheme(path);
        });
    }
}

// Copia tema(s) XML escolhido(s) para ~/.local/share/quill/themes e atualiza o menu.
void MainWindow::importStyleThemes() {
    const QStringList files = External::openFiles(this, tr("Import Style Theme"), QDir::homePath(),
                                                            tr("Style themes (*.xml)"));
    if (files.isEmpty()) return;
    const QString folder = QDir::homePath() + QStringLiteral("/.local/share/quill/themes");
    QDir().mkpath(folder);
    for (const QString& file : files) {
        const QString target = QDir(folder).filePath(QFileInfo(file).fileName());
        if (QFileInfo(file).absoluteFilePath() == QFileInfo(target).absoluteFilePath()) continue;
        QFile::remove(target);  // substitui o tema anterior de mesmo nome
        QFile::copy(file, target);
    }
    rebuildThemesMenu();
}

// ---------------------------------------------------------------- atalhos e navegadores

namespace {

// Comandos com nome (sem separadores, sem menus, um por nome).
QList<QAction*> commandsUnder(QObject* root) {
    QList<QAction*> out;
    QSet<QString> seen;
    for (QAction* action : root->findChildren<QAction*>()) {
        const QString name = QString(action->text()).remove('&');
        if (action->isSeparator() || action->menu() || name.isEmpty() || seen.contains(name)) continue;
        seen.insert(name);
        out.append(action);
    }
    return out;
}

QAction* commandNamed(QObject* root, const QString& name) {
    for (QAction* action : commandsUnder(root)) {
        if (QString(action->text()).remove('&') == name || QString(MainWindow::commandKey(action)).remove('&') == name) return action;
    }
    return nullptr;
}

// Chave de QSettings: o nome do comando em hexadecimal (sem '/' nem outros caracteres especiais).
QString shortcutKey(const QString& name) {
    return QStringLiteral("shortcuts/") + QString::fromLatin1(name.toUtf8().toHex());
}

}  // namespace

namespace {

// Comandos do Notepad++ (id do menuCmdID.h) e o texto do item correspondente no Quill.
struct NppCommand { int id; const char* text; };
const NppCommand kNppCommands[] = {
    {IDM_FILE_NEW, "&New"}, {IDM_FILE_OPEN, "&Open..."}, {IDM_FILE_SAVE, "&Save"}, {IDM_FILE_SAVEAS, "Save &As..."},
    {IDM_FILE_SAVEALL, "Save All"}, {IDM_FILE_CLOSE, "&Close"}, {IDM_FILE_CLOSEALL, "Close &All"}, {IDM_FILE_PRINT, "Print..."},
    {IDM_FILE_EXIT, "Quit"}, {IDM_FILE_RELOAD, "Reload from Disk"},
    {IDM_EDIT_UNDO, "&Undo"}, {IDM_EDIT_REDO, "&Redo"}, {IDM_EDIT_CUT, "Cu&t"}, {IDM_EDIT_COPY, "&Copy"}, {IDM_EDIT_PASTE, "&Paste"},
    {IDM_EDIT_SELECTALL, "Select &All"}, {IDM_EDIT_AUTOCOMPLETE, "Autocomplete Word"}, {IDM_EDIT_DUP_LINE, "Duplicate Current Line"},
    {IDM_EDIT_JOIN_LINES, "Join Lines"}, {IDM_EDIT_UPPERCASE, "UPPERCASE"}, {IDM_EDIT_LOWERCASE, "lowercase"},
    {IDM_EDIT_BEGINENDSELECT, "Begin/End Select"}, {IDM_EDIT_TRIMTRAILING, "Trim Trailing Space"},
    {IDM_EDIT_BLOCK_COMMENT, "Block Comment"}, {IDM_EDIT_BLOCK_UNCOMMENT, "Block Uncomment"},
    {IDM_EDIT_STREAM_COMMENT, "Stream Comment"},
    {IDM_SEARCH_FIND, "&Find..."}, {IDM_SEARCH_FINDNEXT, "Find &Next"}, {IDM_SEARCH_FINDPREV, "Find &Previous"},
    {IDM_SEARCH_REPLACE, "&Replace..."}, {IDM_SEARCH_GOTOLINE, "&Go To..."}, {IDM_SEARCH_GOTOMATCHINGBRACE, "Go to Matching Brace"},
    {IDM_SEARCH_TOGGLE_BOOKMARK, "Toggle Bookmark"}, {IDM_SEARCH_NEXT_BOOKMARK, "Next Bookmark"},
    {IDM_SEARCH_PREV_BOOKMARK, "Previous Bookmark"}, {IDM_SEARCH_CLEAR_BOOKMARKS, "Clear All Bookmarks"},
    {IDM_SEARCH_FINDINFILES, "Find in Files..."},
    {IDM_VIEW_ZOOMIN, "Zoom &In"}, {IDM_VIEW_ZOOMOUT, "Zoom &Out"}, {IDM_VIEW_ZOOMRESTORE, "&Restore Default Zoom"},
    {IDM_VIEW_WRAP, "Word Wrap"}, {IDM_VIEW_FULLSCREENTOGGLE, "Full Screen Toggle"}, {IDM_VIEW_ALWAYSONTOP, "Always on Top"},
    {IDM_VIEW_TAB_NEXT, "Next Tab"}, {IDM_VIEW_TAB_PREV, "Previous Tab"}, {IDM_VIEW_DISTRACTIONFREE, "Distraction Free Mode"},
};

// Código de tecla virtual do Windows (VK_) <-> tecla do Qt.
int qtKeyFromVk(int vk) {
    if ((vk >= 0x30 && vk <= 0x39) || (vk >= 0x41 && vk <= 0x5A)) return vk;
    if (vk >= 0x70 && vk <= 0x87) return Qt::Key_F1 + (vk - 0x70);
    switch (vk) {
        case 0x08: return Qt::Key_Backspace; case 0x09: return Qt::Key_Tab; case 0x0D: return Qt::Key_Return;
        case 0x1B: return Qt::Key_Escape; case 0x20: return Qt::Key_Space; case 0x21: return Qt::Key_PageUp;
        case 0x22: return Qt::Key_PageDown; case 0x23: return Qt::Key_End; case 0x24: return Qt::Key_Home;
        case 0x25: return Qt::Key_Left; case 0x26: return Qt::Key_Up; case 0x27: return Qt::Key_Right;
        case 0x28: return Qt::Key_Down; case 0x2D: return Qt::Key_Insert; case 0x2E: return Qt::Key_Delete;
        case 0x6B: case 0xBB: return Qt::Key_Plus; case 0x6D: case 0xBD: return Qt::Key_Minus;
        case 0xBC: return Qt::Key_Comma; case 0xBE: return Qt::Key_Period; case 0xBF: return Qt::Key_Slash;
        case 0xC0: return Qt::Key_QuoteLeft; case 0xDB: return Qt::Key_BracketLeft; case 0xDC: return Qt::Key_Backslash;
        case 0xDD: return Qt::Key_BracketRight; case 0xDE: return Qt::Key_Apostrophe;
        default: return 0;
    }
}

int vkFromQtKey(int key) {
    if ((key >= 0x30 && key <= 0x39) || (key >= 0x41 && key <= 0x5A)) return key;
    if (key >= Qt::Key_F1 && key <= Qt::Key_F24) return 0x70 + (key - Qt::Key_F1);
    switch (key) {
        case Qt::Key_Backspace: return 0x08; case Qt::Key_Tab: return 0x09; case Qt::Key_Return: case Qt::Key_Enter: return 0x0D;
        case Qt::Key_Escape: return 0x1B; case Qt::Key_Space: return 0x20; case Qt::Key_PageUp: return 0x21;
        case Qt::Key_PageDown: return 0x22; case Qt::Key_End: return 0x23; case Qt::Key_Home: return 0x24;
        case Qt::Key_Left: return 0x25; case Qt::Key_Up: return 0x26; case Qt::Key_Right: return 0x27;
        case Qt::Key_Down: return 0x28; case Qt::Key_Insert: return 0x2D; case Qt::Key_Delete: return 0x2E;
        case Qt::Key_Plus: return 0xBB; case Qt::Key_Minus: return 0xBD; case Qt::Key_Comma: return 0xBC;
        case Qt::Key_Period: return 0xBE; case Qt::Key_Slash: return 0xBF; case Qt::Key_QuoteLeft: return 0xC0;
        case Qt::Key_BracketLeft: return 0xDB; case Qt::Key_Backslash: return 0xDC; case Qt::Key_BracketRight: return 0xDD;
        case Qt::Key_Apostrophe: return 0xDE;
        default: return 0;
    }
}

}  // namespace

int quillVkFromQt(int qtKey) { return vkFromQtKey(qtKey); }
int quillQtFromVk(int vk) { return qtKeyFromVk(vk); }

int MainWindow::validateShortcutsFile(const QString& path, QString& error) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        error = tr("The file could not be opened.");
        return -1;
    }
    QXmlStreamReader xml(&file);
    int count = 0;
    bool sawRoot = false;
    while (!xml.atEnd()) {
        xml.readNext();
        if (!xml.isStartElement()) continue;
        if (!sawRoot) {
            sawRoot = true;
            if (xml.name() != QLatin1String("NotepadPlus")) {
                error = tr("Line %1: the root element must be NotepadPlus.").arg(xml.lineNumber());
                return -1;
            }
        } else if (xml.name() == QLatin1String("Shortcut") || xml.name() == QLatin1String("Macro") || xml.name() == QLatin1String("Command")) {
            const QXmlStreamAttributes a = xml.attributes();
            bool ok = true;
            if (xml.name() == QLatin1String("Shortcut")) {
                a.value(QLatin1String("id")).toInt(&ok);
                if (!ok) {
                    error = tr("Line %1: a Shortcut needs a numeric id.").arg(xml.lineNumber());
                    return -1;
                }
            }
            a.value(QLatin1String("Key")).toInt(&ok);
            if (!ok) {
                error = tr("Line %1: the Key must be a number (virtual key code).").arg(xml.lineNumber());
                return -1;
            }
            ++count;
        }
    }
    if (xml.hasError()) {
        error = tr("Line %1: %2").arg(xml.lineNumber()).arg(xml.errorString());
        return -1;
    }
    if (!sawRoot) {
        error = tr("The file is empty.");
        return -1;
    }
    return count;
}

bool MainWindow::editContextMenuFile() {
    const QString path = quillConfigDir() + QStringLiteral("/contextMenu.xml");
    if (!QFileInfo::exists(path)) {
        QDir().mkpath(QFileInfo(path).absolutePath());
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) return false;
        file.write(
            "<?xml version=\"1.0\" encoding=\"UTF-8\" ?>\n"
            "<!-- Menu de contexto do editor. Cada Item aponta um comando pelo nome do menu e do item (como aparecem em inglês),\n"
            "     ou de um plugin (PluginEntryName e PluginCommandItemName). id=\"0\" é um separador; FolderName agrupa num submenu. -->\n"
            "<NotepadPlus>\n"
            "    <ScintillaContextMenu>\n"
            "        <Item MenuEntryName=\"Edit\" MenuItemName=\"Cut\"/>\n"
            "        <Item MenuEntryName=\"Edit\" MenuItemName=\"Copy\"/>\n"
            "        <Item MenuEntryName=\"Edit\" MenuItemName=\"Paste\"/>\n"
            "        <Item id=\"0\"/>\n"
            "        <Item MenuEntryName=\"Edit\" MenuItemName=\"Select All\"/>\n"
            "        <Item id=\"0\"/>\n"
            "        <Item MenuEntryName=\"Search\" MenuItemName=\"Find...\"/>\n"
            "    </ScintillaContextMenu>\n"
            "</NotepadPlus>\n");
    }
    return openFile(path);
}

int MainWindow::importShortcutsFile(const QString& path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return -1;
    QXmlStreamReader xml(&file);
    int changed = 0;
    bool inInternal = false;
    while (!xml.atEnd()) {
        xml.readNext();
        if (xml.isStartElement() && xml.name() == QLatin1String("InternalCommands")) inInternal = true;
        else if (xml.isEndElement() && xml.name() == QLatin1String("InternalCommands")) inInternal = false;
        else if (inInternal && xml.isStartElement() && xml.name() == QLatin1String("Shortcut")) {
            const QXmlStreamAttributes a = xml.attributes();
            const int id = a.value(QLatin1String("id")).toInt();
            const int key = qtKeyFromVk(a.value(QLatin1String("Key")).toInt());
            if (key == 0) continue;
            int mods = 0;
            if (a.value(QLatin1String("Ctrl")) == QLatin1String("yes")) mods |= Qt::CTRL;
            if (a.value(QLatin1String("Alt")) == QLatin1String("yes")) mods |= Qt::ALT;
            if (a.value(QLatin1String("Shift")) == QLatin1String("yes")) mods |= Qt::SHIFT;
            for (const NppCommand& command : kNppCommands) {
                if (command.id == id && setActionShortcut(tr(command.text), QKeySequence(mods | key))) ++changed;
            }
        }
    }
    if (xml.hasError()) return -1;
    // Macros e comandos do menu Executar do mesmo arquivo.
    const size_t macrosBefore = macros_.size();
    std::vector<Macro> keep = macros_;
    loadMacros(path);
    if (macros_.size() != macrosBefore || !keep.empty()) changed += static_cast<int>(macros_.size());
    if (!macros_.empty()) { saveMacros(); rebuildMacroMenu(); }
    else macros_ = keep;
    QFile again(path);
    if (again.open(QIODevice::ReadOnly) && QString::fromUtf8(again.readAll()).contains("<UserDefinedCommands")) {
        loadRunCommands(path);
        changed += static_cast<int>(runCommands_.size());
        saveRunCommands();
        rebuildRunMenu();
    }
    return changed;
}

bool MainWindow::exportShortcutsFile(const QString& path) {
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) return false;
    QXmlStreamWriter xml(&file);
    xml.setAutoFormatting(true);
    xml.writeStartDocument();
    xml.writeStartElement(QStringLiteral("NotepadPlus"));
    xml.writeStartElement(QStringLiteral("InternalCommands"));
    for (const NppCommand& command : kNppCommands) {
        QAction* action = commandNamed(this, QString(tr(command.text)).remove('&'));
        if (!action || action->shortcut().isEmpty()) continue;
        const QKeyCombination combo = action->shortcut()[0];
        const int vk = vkFromQtKey(combo.key());
        if (vk == 0) continue;
        xml.writeEmptyElement(QStringLiteral("Shortcut"));
        xml.writeAttribute(QStringLiteral("id"), QString::number(command.id));
        xml.writeAttribute(QStringLiteral("Ctrl"), combo.keyboardModifiers().testFlag(Qt::ControlModifier) ? "yes" : "no");
        xml.writeAttribute(QStringLiteral("Alt"), combo.keyboardModifiers().testFlag(Qt::AltModifier) ? "yes" : "no");
        xml.writeAttribute(QStringLiteral("Shift"), combo.keyboardModifiers().testFlag(Qt::ShiftModifier) ? "yes" : "no");
        xml.writeAttribute(QStringLiteral("Key"), QString::number(vk));
    }
    xml.writeEndElement();
    writeMacrosXml(xml);
    writeRunCommandsXml(xml);
    xml.writeEndElement();
    xml.writeEndDocument();
    return true;
}

// Atribui um atalho (vazio remove) e guarda a escolha para a próxima abertura.
bool MainWindow::setActionShortcut(const QString& text, const QKeySequence& seq) {
    QAction* action = commandNamed(this, QString(text).remove('&'));
    if (!action) return false;
    action->setShortcut(seq);
    QSettings(QStringLiteral("Quill"), QStringLiteral("Quill"))
        .setValue(shortcutKey(QString(text).remove('&')), seq.toString(QKeySequence::PortableText));
    notifyPlugins(NPPN_SHORTCUTREMAPPED, 0);
    return true;
}

// Reaplica os atalhos guardados. Chamado depois que os menus existem.
void MainWindow::applySavedShortcuts() {
    QSettings settings(QStringLiteral("Quill"), QStringLiteral("Quill"));
    settings.beginGroup(QStringLiteral("shortcuts"));
    const QStringList keys = settings.childKeys();
    for (const QString& key : keys) {
        const QString name = QString::fromUtf8(QByteArray::fromHex(key.toLatin1()));
        const QKeySequence seq = QKeySequence::fromString(settings.value(key).toString(), QKeySequence::PortableText);
        if (QAction* action = commandNamed(this, name)) action->setShortcut(seq);
    }
}

// Mapeador de atalhos (Configurações). Avisa quando o atalho já é de outro comando.
void MainWindow::showShortcutMapper(const QString& menuTitle) {
    QDialog dialog(this);
    dialog.setWindowTitle(tr("Shortcut Mapper"));
    dialog.resize(640, 480);
    QVBoxLayout* layout = new QVBoxLayout(&dialog);
    QTabWidget* tabs = new QTabWidget(&dialog);
    tabs->tabBar()->setAccessibleName(tr("Shortcut categories"));
    layout->addWidget(tabs, 1);
    QHBoxLayout* row = new QHBoxLayout;
    QKeySequenceEdit* keyEdit = new QKeySequenceEdit(&dialog);
    QPushButton* assign = new QPushButton(tr("Assign"), &dialog);
    QPushButton* remove = new QPushButton(tr("Remove"), &dialog);
    row->addWidget(keyEdit, 1);
    row->addWidget(assign);
    row->addWidget(remove);
    layout->addLayout(row);
    QDialogButtonBox* buttons = new QDialogButtonBox(QDialogButtonBox::Close, &dialog);
    layout->addWidget(buttons);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::accept);

    // Cada aba: os nomes, o atalho atual de um nome e como atribuir.
    struct Page {
        QTableWidget* table;
        std::function<QList<QPair<QString, QKeySequence>>()> items;
        std::function<bool(const QString&, const QKeySequence&)> assign;
        std::function<QString(const QKeySequence&, const QString&)> conflict;  // nome que já usa o atalho
    };
    auto pages = std::make_shared<QList<Page>>();
    auto makeTable = [&]() {
        QTableWidget* table = new QTableWidget;
        table->setColumnCount(2);
        table->setHorizontalHeaderLabels({tr("Command"), tr("Shortcut")});
        table->setSelectionBehavior(QAbstractItemView::SelectRows);
        table->setSelectionMode(QAbstractItemView::SingleSelection);
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        table->horizontalHeader()->setStretchLastSection(true);
        table->setColumnWidth(0, 340);
        table->verticalHeader()->setVisible(false);
        return table;
    };
    auto menuItems = [this](const QStringList& include, const QStringList& exclude) {
        QList<QPair<QString, QKeySequence>> out;
        for (QAction* top : menuBar()->actions()) {
            const QString title = QString(top->text()).remove('&');
            if (!top->menu() || (!include.isEmpty() && !include.contains(title)) || exclude.contains(title)) continue;
            for (QAction* a : commandsUnder(top->menu())) {
                if (a->text().isEmpty()) continue;
                out.append({QString(a->text()).remove('&'), a->shortcut()});
            }
        }
        return out;
    };
    auto allKeys = [this]() {
        QList<QPair<QString, QKeySequence>> all;
        for (QAction* a : commandsUnder(this)) all.append({QString(a->text()).remove('&'), a->shortcut()});
        for (const Macro& m : macros_) all.append({m.name, m.key});
        for (const RunCommand& c : runCommands_) all.append({c.name, c.key});
        return all;
    };
    auto conflictOf = [allKeys](const QKeySequence& seq, const QString& self) -> QString {
        if (seq.isEmpty()) return QString();
        for (const auto& item : allKeys()) if (item.second == seq && item.first != self) return item.first;
        return QString();
    };
    auto add = [&](const QString& title, Page page) {
        page.table = makeTable();
        page.conflict = conflictOf;
        pages->append(page);
        tabs->addTab(page.table, title);
    };
    // Menu principal e comandos de plugins: as ações dos menus.
    add(tr("Main menu"), {nullptr, [=]() { return menuItems({}, {"Macro", "Run", "Plugins"}); },
                          [this](const QString& n, const QKeySequence& k) { return setActionShortcut(n, k); }, nullptr});
    add(tr("Macros"), {nullptr, [this]() {
                           QList<QPair<QString, QKeySequence>> out;
                           for (const Macro& m : macros_) out.append({m.name, m.key});
                           return out;
                       },
                       [this](const QString& n, const QKeySequence& k) {
                           for (Macro& m : macros_) if (m.name == n) { m.key = k; saveMacros(); rebuildMacroMenu(); return true; }
                           return false;
                       }, nullptr});
    add(tr("Run commands"), {nullptr, [this]() {
                                 QList<QPair<QString, QKeySequence>> out;
                                 for (const RunCommand& c : runCommands_) out.append({c.name, c.key});
                                 return out;
                             },
                             [this](const QString& n, const QKeySequence& k) {
                                 for (RunCommand& c : runCommands_) if (c.name == n) { c.key = k; saveRunCommands(); rebuildRunMenu(); return true; }
                                 return false;
                             }, nullptr});
    add(tr("Plugin commands"), {nullptr, [=]() { return menuItems({"Plugins"}, {}); },
                                [this](const QString& n, const QKeySequence& k) { return setActionShortcut(n, k); }, nullptr});
    // Comandos do Scintilla: teclas do editor (SCI_ASSIGNCMDKEY), guardadas nas configurações.
    struct SciCommand { const char* name; int id; };
    static const SciCommand kSci[] = {
        {"SCI_LINEDOWN", SCI_LINEDOWN}, {"SCI_LINEUP", SCI_LINEUP}, {"SCI_CHARLEFT", SCI_CHARLEFT}, {"SCI_CHARRIGHT", SCI_CHARRIGHT},
        {"SCI_WORDLEFT", SCI_WORDLEFT}, {"SCI_WORDRIGHT", SCI_WORDRIGHT}, {"SCI_HOME", SCI_HOME}, {"SCI_LINEEND", SCI_LINEEND},
        {"SCI_DOCUMENTSTART", SCI_DOCUMENTSTART}, {"SCI_DOCUMENTEND", SCI_DOCUMENTEND}, {"SCI_PAGEUP", SCI_PAGEUP}, {"SCI_PAGEDOWN", SCI_PAGEDOWN},
        {"SCI_DELETEBACK", SCI_DELETEBACK}, {"SCI_DELWORDLEFT", SCI_DELWORDLEFT}, {"SCI_DELWORDRIGHT", SCI_DELWORDRIGHT},
        {"SCI_LINEDELETE", SCI_LINEDELETE}, {"SCI_LINECUT", SCI_LINECUT}, {"SCI_LINECOPY", SCI_LINECOPY}, {"SCI_LINETRANSPOSE", SCI_LINETRANSPOSE},
        {"SCI_LINEDUPLICATE", SCI_LINEDUPLICATE}, {"SCI_SELECTIONDUPLICATE", SCI_SELECTIONDUPLICATE}, {"SCI_LOWERCASE", SCI_LOWERCASE},
        {"SCI_UPPERCASE", SCI_UPPERCASE}, {"SCI_LINESCROLLDOWN", SCI_LINESCROLLDOWN}, {"SCI_LINESCROLLUP", SCI_LINESCROLLUP},
        {"SCI_PARADOWN", SCI_PARADOWN}, {"SCI_PARAUP", SCI_PARAUP}, {"SCI_WORDPARTLEFT", SCI_WORDPARTLEFT}, {"SCI_WORDPARTRIGHT", SCI_WORDPARTRIGHT},
        {"SCI_STUTTEREDPAGEUP", SCI_STUTTEREDPAGEUP}, {"SCI_STUTTEREDPAGEDOWN", SCI_STUTTEREDPAGEDOWN}, {"SCI_EDITTOGGLEOVERTYPE", SCI_EDITTOGGLEOVERTYPE},
        {"SCI_NEWLINE", SCI_NEWLINE}, {"SCI_TAB", SCI_TAB}, {"SCI_BACKTAB", SCI_BACKTAB}, {"SCI_CANCEL", SCI_CANCEL}};
    add(tr("Scintilla commands"),
        {nullptr,
         [this]() {
             QSettings s("Quill", "Quill");
             QList<QPair<QString, QKeySequence>> out;
             for (const SciCommand& c : kSci) out.append({QString::fromLatin1(c.name), QKeySequence(s.value(QStringLiteral("sciKeys/") + c.name).toString())});
             return out;
         },
         [this](const QString& n, const QKeySequence& k) {
             for (const SciCommand& c : kSci) {
                 if (n != QLatin1String(c.name)) continue;
                 QSettings("Quill", "Quill").setValue(QStringLiteral("sciKeys/") + n, k.toString(QKeySequence::PortableText));
                 applySciKeys();
                 return true;
             }
             return false;
         },
         nullptr});

    auto fill = [pages, tabs]() {
        for (const Page& page : *pages) {
            const int current = page.table->currentRow();
            page.table->setRowCount(0);
            for (const auto& item : page.items()) {
                const int r = page.table->rowCount();
                page.table->insertRow(r);
                page.table->setItem(r, 0, new QTableWidgetItem(item.first));
                page.table->setItem(r, 1, new QTableWidgetItem(item.second.toString(QKeySequence::NativeText)));
            }
            if (current >= 0 && current < page.table->rowCount()) page.table->selectRow(current);
        }
        Q_UNUSED(tabs);
    };
    fill();
    if (menuTitle == tr("Macro")) tabs->setCurrentIndex(1);
    else if (menuTitle == tr("Run")) tabs->setCurrentIndex(2);

    auto selectedName = [pages, tabs]() -> QString {
        const Page& page = (*pages)[tabs->currentIndex()];
        const int r = page.table->currentRow();
        return r < 0 ? QString() : page.table->item(r, 0)->text();
    };
    for (const Page& page : *pages) {
        QObject::connect(page.table, &QTableWidget::itemSelectionChanged, &dialog, [pages, tabs, keyEdit, selectedName]() {
            const QString name = selectedName();
            const Page& p = (*pages)[tabs->currentIndex()];
            for (const auto& item : p.items()) if (item.first == name) keyEdit->setKeySequence(item.second);
        });
    }
    QObject::connect(tabs, &QTabWidget::currentChanged, &dialog, [keyEdit]() { keyEdit->clear(); });
    QObject::connect(assign, &QPushButton::clicked, &dialog, [this, pages, tabs, keyEdit, fill, selectedName, &dialog]() {
        const QString name = selectedName();
        const QKeySequence seq = keyEdit->keySequence();
        if (name.isEmpty()) return;
        const Page& page = (*pages)[tabs->currentIndex()];
        const QString other = page.conflict ? page.conflict(seq, name) : QString();
        if (!other.isEmpty()) {
            if (QMessageBox::question(&dialog, tr("Shortcut Mapper"), tr("%1 already uses this shortcut. Assign it anyway?").arg(other)) != QMessageBox::Yes) return;
            for (const Page& p : *pages) if (p.assign(other, QKeySequence())) break;
        }
        page.assign(name, seq);
        fill();
    });
    QObject::connect(remove, &QPushButton::clicked, &dialog, [pages, tabs, keyEdit, fill, selectedName]() {
        const QString name = selectedName();
        if (name.isEmpty()) return;
        (*pages)[tabs->currentIndex()].assign(name, QKeySequence());
        keyEdit->clear();
        fill();
    });
    dialog.exec();
}

// Teclas do Scintilla escolhidas no mapeador, aplicadas a todos os editores.
void MainWindow::applySciKeys() {
    QSettings s("Quill", "Quill");
    s.beginGroup(QStringLiteral("sciKeys"));
    const QStringList names = s.childKeys();
    for (int pass = 0; pass < 2; ++pass) {
        QTabWidget* t = pass == 0 ? tabs_ : subTabs_;
        for (int i = 0; t && i < t->count(); ++i) {
            auto* e = qobject_cast<ScintillaEditBase*>(t->widget(i));
            if (!e) continue;
            for (const QString& name : names) {
                const QKeySequence seq(s.value(name).toString(), QKeySequence::PortableText);
                if (seq.isEmpty()) continue;
                const int vk = quillVkFromQt(seq[0].key());
                if (vk == 0) continue;
                int mods = 0;
                if (seq[0].keyboardModifiers().testFlag(Qt::ShiftModifier)) mods |= SCMOD_SHIFT;
                if (seq[0].keyboardModifiers().testFlag(Qt::ControlModifier)) mods |= SCMOD_CTRL;
                if (seq[0].keyboardModifiers().testFlag(Qt::AltModifier)) mods |= SCMOD_ALT;
                // O Scintilla usa o código da tecla na mesma numeração do Windows (VK_) para teclas especiais e a letra em maiúscula.
                const QByteArray ascii = name.toLatin1();
                Q_UNUSED(ascii);
                e->send(SCI_ASSIGNCMDKEY, static_cast<uintptr_t>(vk | (mods << 16)), sciCommandId(name));
            }
        }
    }
}

int MainWindow::sciCommandId(const QString& name) {
    static const QHash<QString, int> ids = {
        {"SCI_LINEDOWN", SCI_LINEDOWN}, {"SCI_LINEUP", SCI_LINEUP}, {"SCI_CHARLEFT", SCI_CHARLEFT}, {"SCI_CHARRIGHT", SCI_CHARRIGHT},
        {"SCI_WORDLEFT", SCI_WORDLEFT}, {"SCI_WORDRIGHT", SCI_WORDRIGHT}, {"SCI_HOME", SCI_HOME}, {"SCI_LINEEND", SCI_LINEEND},
        {"SCI_DOCUMENTSTART", SCI_DOCUMENTSTART}, {"SCI_DOCUMENTEND", SCI_DOCUMENTEND}, {"SCI_PAGEUP", SCI_PAGEUP}, {"SCI_PAGEDOWN", SCI_PAGEDOWN},
        {"SCI_DELETEBACK", SCI_DELETEBACK}, {"SCI_DELWORDLEFT", SCI_DELWORDLEFT}, {"SCI_DELWORDRIGHT", SCI_DELWORDRIGHT},
        {"SCI_LINEDELETE", SCI_LINEDELETE}, {"SCI_LINECUT", SCI_LINECUT}, {"SCI_LINECOPY", SCI_LINECOPY}, {"SCI_LINETRANSPOSE", SCI_LINETRANSPOSE},
        {"SCI_LINEDUPLICATE", SCI_LINEDUPLICATE}, {"SCI_SELECTIONDUPLICATE", SCI_SELECTIONDUPLICATE}, {"SCI_LOWERCASE", SCI_LOWERCASE},
        {"SCI_UPPERCASE", SCI_UPPERCASE}, {"SCI_LINESCROLLDOWN", SCI_LINESCROLLDOWN}, {"SCI_LINESCROLLUP", SCI_LINESCROLLUP},
        {"SCI_PARADOWN", SCI_PARADOWN}, {"SCI_PARAUP", SCI_PARAUP}, {"SCI_WORDPARTLEFT", SCI_WORDPARTLEFT}, {"SCI_WORDPARTRIGHT", SCI_WORDPARTRIGHT},
        {"SCI_STUTTEREDPAGEUP", SCI_STUTTEREDPAGEUP}, {"SCI_STUTTEREDPAGEDOWN", SCI_STUTTEREDPAGEDOWN}, {"SCI_EDITTOGGLEOVERTYPE", SCI_EDITTOGGLEOVERTYPE},
        {"SCI_NEWLINE", SCI_NEWLINE}, {"SCI_TAB", SCI_TAB}, {"SCI_BACKTAB", SCI_BACKTAB}, {"SCI_CANCEL", SCI_CANCEL}};
    return ids.value(name, 0);
}

// Abre o arquivo atual no primeiro navegador encontrado. Sem arquivo salvo ou sem navegador, só avisa na barra.
bool MainWindow::openInBrowser(const QStringList& candidates) {
    ScintillaEditBase* e = currentEditor();
    const Document* d = e ? documentFor(e) : nullptr;
    if (!d || d->path.empty()) {
        statusBar()->showMessage(tr("Save the file before viewing it in a browser."), 5000);
        return false;
    }
    for (const QString& name : candidates) {
        const QString exe = QStandardPaths::findExecutable(name);
        if (!exe.isEmpty()) return QProcess::startDetached(exe, {QString::fromStdString(d->path)});
    }
    statusBar()->showMessage(tr("No browser found (%1).").arg(candidates.join(", ")), 5000);
    return false;
}

// ---------------------------------------------------------------- arrastar e soltar

void MainWindow::dragEnterEvent(QDragEnterEvent* event) {
    if (event->mimeData()->hasUrls()) event->acceptProposedAction();
}

// Um arquivo ou pasta solto na janela. O editor (Scintilla) aceita o soltar de URLs sozinho e só emite uriDropped,
// por isso o soltar em cima do texto também chega aqui.
void MainWindow::openDroppedPath(const QString& local) {
    if (QFileInfo(local).isDir()) {
        if (Prefs::flag("isFolderDroppedOpenFiles")) {  // abre todos os arquivos da pasta
            for (const QFileInfo& f : QDir(local).entryInfoList(QDir::Files, QDir::Name)) openFile(f.absoluteFilePath());
        } else {
            openFolderAsWorkspace(local);
        }
        return;
    }
    openFile(local);
}

void MainWindow::dropEvent(QDropEvent* event) {
    for (const QUrl& url : event->mimeData()->urls()) {
        if (url.isLocalFile()) openDroppedPath(url.toLocalFile());
    }
    event->acceptProposedAction();
}

// ---------------------------------------------------------------- menus novos

// Ferramentas > MD5/SHA > Gerar... (md5Dlgs.cpp, HashFromTextDlg): janela com um campo de texto e o resultado, que se atualiza a cada
// letra digitada; "Tratar cada linha como um texto separado" gera um resumo por linha (linha vazia dá linha vazia); o resumo é do
// texto em UTF-8, em minúsculas. "Copiar para a área de transferência" copia o resultado.
void MainWindow::showHashFromText(int algorithm, const QString& name) {
    const auto alg = static_cast<QCryptographicHash::Algorithm>(algorithm);
    QDialog* dlg = new QDialog(this);
    dlg->setObjectName(QStringLiteral("hashFromText"));
    dlg->setAttribute(Qt::WA_DeleteOnClose);
    dlg->setWindowTitle(tr("Generate %1 digest").arg(name));
    auto* input = new QPlainTextEdit(dlg);
    input->setObjectName(QStringLiteral("hashInput"));
    auto* each = new QCheckBox(tr("Treat each line as a separate string"), dlg);
    each->setObjectName(QStringLiteral("hashEachLine"));
    auto* result = new QPlainTextEdit(dlg);
    result->setObjectName(QStringLiteral("hashResult"));
    result->setReadOnly(true);
    result->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    auto* copy = new QPushButton(tr("Copy to Clipboard"), dlg);
    copy->setObjectName(QStringLiteral("hashCopy"));
    auto* layout = new QVBoxLayout(dlg);
    layout->addWidget(input);
    layout->addWidget(each);
    layout->addWidget(result);
    layout->addWidget(copy);
    auto refresh = [alg, input, each, result]() {
        const QString text = input->toPlainText();
        if (text.isEmpty()) {
            result->setPlainText(QString());
            return;
        }
        if (!each->isChecked()) {
            result->setPlainText(QString::fromLatin1(hashBytes(alg, text.toUtf8())));
            return;
        }
        QString out;
        const QStringList lines = text.split(QLatin1Char('\n'));
        for (int i = 0; i < lines.size(); ++i) {
            if (i == lines.size() - 1 && lines[i].isEmpty()) break;  // o fim de linha do fim não abre uma linha a mais
            QString line = lines[i];
            if (line.endsWith(QLatin1Char('\r'))) line.chop(1);
            if (!line.isEmpty()) out += QString::fromLatin1(hashBytes(alg, line.toUtf8()));
            out += QLatin1Char('\n');
        }
        result->setPlainText(out);
    };
    connect(input, &QPlainTextEdit::textChanged, dlg, refresh);
    connect(each, &QCheckBox::toggled, dlg, refresh);
    connect(copy, &QPushButton::clicked, dlg, [result]() {
        if (!result->toPlainText().isEmpty()) QGuiApplication::clipboard()->setText(result->toPlainText());
    });
    dlg->resize(520, 360);
    dlg->show();
}

// Ferramentas > MD5/SHA > Gerar a partir de arquivos (HashFromFilesDlg): "Escolher arquivos" abre a janela de arquivos (vários), e a
// janela lista os caminhos e, em outro campo, "resumo  nome" por arquivo (dois espaços); o resumo é dos bytes do arquivo.
void MainWindow::showHashFromFiles(int algorithm, const QString& name) {
    const auto alg = static_cast<QCryptographicHash::Algorithm>(algorithm);
    QDialog* dlg = new QDialog(this);
    dlg->setObjectName(QStringLiteral("hashFromFiles"));
    dlg->setAttribute(Qt::WA_DeleteOnClose);
    dlg->setWindowTitle(tr("Generate %1 digest from files").arg(name));
    auto* choose = new QPushButton(tr("Choose files to generate %1...").arg(name), dlg);
    choose->setObjectName(QStringLiteral("hashChoose"));
    auto* paths = new QPlainTextEdit(dlg);
    paths->setObjectName(QStringLiteral("hashPaths"));
    paths->setReadOnly(true);
    auto* result = new QPlainTextEdit(dlg);
    result->setObjectName(QStringLiteral("hashResult"));
    result->setReadOnly(true);
    result->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    auto* copy = new QPushButton(tr("Copy to Clipboard"), dlg);
    copy->setObjectName(QStringLiteral("hashCopy"));
    auto* layout = new QVBoxLayout(dlg);
    layout->addWidget(choose);
    layout->addWidget(paths);
    layout->addWidget(result);
    layout->addWidget(copy);
    connect(choose, &QPushButton::clicked, dlg, [dlg, alg, paths, result]() {
        const QStringList files = External::openFiles(dlg, tr("Open"));
        QString list, digests;
        for (const QString& path : files) {
            QFile file(path);
            if (!file.open(QIODevice::ReadOnly)) continue;
            list += path + QLatin1Char('\n');
            digests += QString::fromLatin1(hashBytes(alg, file.readAll())) + QStringLiteral("  ") + QFileInfo(path).fileName() + QLatin1Char('\n');
        }
        if (!list.isEmpty()) {  // sem escolha (cancelou), os campos ficam como estavam
            paths->setPlainText(list);
            result->setPlainText(digests);
        }
    });
    connect(copy, &QPushButton::clicked, dlg, [result]() {
        if (!result->toPlainText().isEmpty()) QGuiApplication::clipboard()->setText(result->toPlainText());
    });
    dlg->resize(560, 360);
    dlg->show();
}

void MainWindow::createToolsAndMacroMenus() {
    // Arquivo: lista de recentes, terminal.
    if (QMenu* file = findMenu(tr("File"))) {
        recentMenu_ = new QMenu(tr("Recent Files"), file);
        file->addMenu(recentMenu_);
        rebuildRecentMenu();
        auto add = [file](const QString& text, auto slot) {
            QAction* a = new QAction(text, file);
            QObject::connect(a, &QAction::triggered, file, slot);
            file->addAction(a);
        };
        auto openTerminal = [this]() {
            const Document* d = documentFor(currentEditor());
            const QString dir = (d && !d->path.empty()) ? QFileInfo(QString::fromStdString(d->path)).absolutePath()
                                                         : QDir::homePath();
            for (const char* term : {"x-terminal-emulator", "gnome-terminal", "konsole", "xterm"}) {
                if (QProcess::startDetached(term, {}, dir)) return;
            }
            QMessageBox::warning(this, tr("Quill"), tr("No terminal emulator was found."));
        };
        add(tr("Open Command Prompt Here"), openTerminal);
        add(tr("Open PowerShell Here"), openTerminal);
    }

    // Ferramentas: hash de texto, de arquivo e para a área de transferência.
    QMenu* tools = addTopMenu(menuBar(), "&Tools");
    struct Alg { const char* name; QCryptographicHash::Algorithm alg; };
    const Alg algs[] = {{"MD5", QCryptographicHash::Md5}, {"SHA-1", QCryptographicHash::Sha1},
                        {"SHA-256", QCryptographicHash::Sha256}, {"SHA-512", QCryptographicHash::Sha512}};
    auto selectedOrAll = [this]() -> QByteArray {
        ScintillaEditBase* e = currentEditor();
        if (!e) return {};
        const intptr_t s = e->send(SCI_GETSELECTIONSTART, 0, 0);
        const intptr_t t = e->send(SCI_GETSELECTIONEND, 0, 0);
        if (s == t) return QByteArray::fromStdString(documentText(e));
        std::string buf(static_cast<size_t>(t - s) + 1, '\0');
        e->send(SCI_GETSELTEXT, 0, reinterpret_cast<intptr_t>(buf.data()));
        buf.resize(static_cast<size_t>(t - s));
        return QByteArray::fromStdString(buf);
    };
    for (const Alg& a : algs) {
        const QString n = QString::fromUtf8(a.name);
        QAction* g = new QAction(tr("%1 Generate").arg(n), tools);
        QObject::connect(g, &QAction::triggered, tools, [this, a, n]() { showHashFromText(a.alg, n); });
        tools->addAction(g);
        QAction* f = new QAction(tr("%1 Generate from File").arg(n), tools);
        QObject::connect(f, &QAction::triggered, tools, [this, a, n]() { showHashFromFiles(a.alg, n); });
        tools->addAction(f);
        QAction* c = new QAction(tr("%1 Generate into Clipboard").arg(n), tools);
        QObject::connect(c, &QAction::triggered, tools, [selectedOrAll, a]() {
            QGuiApplication::clipboard()->setText(QString::fromLatin1(hashBytes(a.alg, selectedOrAll())));
        });
        tools->addAction(c);
        if (&a != &algs[3]) tools->addSeparator();
    }

    // Macro: gravar, tocar, salvar com nome e atalho (Macros.cpp).
    createMacroMenu();

    // Executar: diálogo, comandos salvos e variáveis (RunCommands.cpp).
    createRunMenu();

    // Configurações: ícone na bandeja.
    QMenu* settings = addTopMenu(menuBar(), "&Settings");
    QAction* prefs = settings->addAction(tr("Preferences..."));
    connect(prefs, &QAction::triggered, this, [this]() { showPreferences(); });
    QAction* styleConfig = settings->addAction(tr("Style Configurator..."));
    connect(styleConfig, &QAction::triggered, this, [this]() {
        StyleConfigurator::showDialog(this, currentThemePath_, [this](const std::string& path) {
            themeChosen_ = true;
            QSettings("Quill", "Quill").setValue("theme", QFileInfo(QString::fromStdString(path)).completeBaseName());
            applyTheme(path);
        });
    });
    QAction* shortcutMapper = settings->addAction(tr("Shortcut Mapper..."));
    connect(shortcutMapper, &QAction::triggered, this, [this]() { showShortcutMapper(); });
    QAction* mapperMacro = settings->addAction(tr("Shortcut Mapper (Macros)..."));
    connect(mapperMacro, &QAction::triggered, this, [this]() { showShortcutMapper(tr("Macro")); });
    QAction* mapperRun = settings->addAction(tr("Shortcut Mapper (Run Commands)..."));
    connect(mapperRun, &QAction::triggered, this, [this]() { showShortcutMapper(tr("Run")); });
    QAction* importShortcuts = settings->addAction(tr("Import Shortcuts (shortcuts.xml)..."));
    connect(importShortcuts, &QAction::triggered, this, [this]() {
        const QString file = External::openFile(this, tr("Import Shortcuts"), QDir::homePath(), tr("XML (*.xml)"));
        if (file.isEmpty()) return;
        const int count = importShortcutsFile(file);
        statusBar()->showMessage(count < 0 ? tr("The shortcuts file could not be read.") : tr("Shortcuts imported: %1").arg(count), 5000);
    });
    QAction* exportShortcuts = settings->addAction(tr("Export Shortcuts (shortcuts.xml)..."));
    connect(exportShortcuts, &QAction::triggered, this, [this]() {
        const QString file = External::saveFile(this, tr("Export Shortcuts"), QDir::homePath() + QStringLiteral("/shortcuts.xml"), tr("XML (*.xml)"));
        if (!file.isEmpty()) exportShortcutsFile(file);
    });
    QAction* defaultEditor = settings->addAction(tr("Set Quill as the Default Text Editor"));
    connect(defaultEditor, &QAction::triggered, this, [this]() {
        setAsDefaultEditor(false);
        statusBar()->showMessage(tr("Quill is now the default editor for text files."), 5000);
    });
    QAction* fileManager = settings->addAction(tr("Add \"Edit with Quill\" to the File Manager Menu"));
    connect(fileManager, &QAction::triggered, this, [this]() {
        const QStringList files = installFileManagerIntegration(QDir::homePath());
        statusBar()->showMessage(tr("File manager integration installed: %1 file(s).").arg(files.size()), 5000);
    });
    QAction* validateShortcuts = settings->addAction(tr("Validate shortcuts.xml..."));
    connect(validateShortcuts, &QAction::triggered, this, [this]() {
        const QString file = External::openFile(this, tr("Validate shortcuts.xml"), QDir::homePath(), tr("XML (*.xml)"));
        if (file.isEmpty()) return;
        QString error;
        const int count = validateShortcutsFile(file, error);
        if (count < 0) QMessageBox::warning(this, tr("Validate shortcuts.xml"), error);
        else QMessageBox::information(this, tr("Validate shortcuts.xml"), tr("The file is valid: %1 shortcut(s).").arg(count));
    });
    QAction* editContext = settings->addAction(tr("Edit Popup ContextMenu"));
    connect(editContext, &QAction::triggered, this, [this]() { editContextMenuFile(); });
    QAction* importNpp = settings->addAction(tr("Import Notepad++ Settings..."));
    connect(importNpp, &QAction::triggered, this, [this]() {
        const QString file = External::openFile(this, tr("Import Notepad++ Settings"), QDir::homePath(),
                                                          tr("Notepad++ settings (config.xml)"));
        if (file.isEmpty()) return;
        const int count = importNotepadConfig(file);
        statusBar()->showMessage(count < 0 ? tr("The settings file could not be read.")
                                           : tr("Recent files imported: %1").arg(count), 5000);
    });
    QAction* exportCfg = settings->addAction(tr("Export Settings as XML..."));
    connect(exportCfg, &QAction::triggered, this, [this]() {
        const QString file = External::saveFile(this, tr("Export Settings as XML"),
                                                          QDir::homePath() + QStringLiteral("/config.xml"), tr("XML (*.xml)"));
        if (!file.isEmpty()) exportNotepadConfig(file);
    });
    QAction* importPluginAction = settings->addAction(tr("Import Plugin..."));
    connect(importPluginAction, &QAction::triggered, this, [this]() { importPlugin(); });
    QAction* pluginsAdmin = settings->addAction(tr("Plugins..."));
    connect(pluginsAdmin, &QAction::triggered, this, [this]() { showPluginsList(); });

    // Temas de estilo (cores globais). Um por vez; os importados ficam na pasta do usuário.
    themesMenu_ = settings->addMenu(tr("Themes"));
    rebuildThemesMenu();
    QAction* importTheme = settings->addAction(tr("Import Style Theme..."));
    connect(importTheme, &QAction::triggered, this, [this]() { importStyleThemes(); });
    QAction* remember = new QAction(tr("Remember Last Session"), settings);
    remember->setCheckable(true);
    remember->setChecked(sessionEnabled_);
    QObject::connect(remember, &QAction::toggled, settings, [this](bool on) { sessionEnabled_ = on; });
    settings->addAction(remember);
    QAction* pluginsFolder = new QAction(tr("Open Plugins Folder"), settings);
    QObject::connect(pluginsFolder, &QAction::triggered, settings, [this]() {
        External::openUrl(QUrl::fromLocalFile(QDir::homePath() + "/.local/share/quill/plugins"));
    });
    settings->addAction(pluginsFolder);
    QAction* tray = new QAction(tr("System Tray Icon"), settings);
    tray->setCheckable(true);
    QObject::connect(tray, &QAction::toggled, settings, [this](bool on) {
        if (on) {
            if (!tray_) {
                tray_ = new QSystemTrayIcon(windowIcon(), this);
            }
            tray_->show();
        } else if (tray_) {
            tray_->hide();
        }
    });
    settings->addAction(tray);
}

void MainWindow::createViewExtras() {
    QMenu* view = findMenu(tr("View"));
    if (!view) return;
    auto act = [view](const QString& text, auto slot, bool checkable = false) {
        QAction* a = new QAction(text, view);
        a->setCheckable(checkable);
        QObject::connect(a, &QAction::triggered, view, slot);
        view->addAction(a);
    };
    // Os dois itens acompanham o estado guardado (Notepad++: checkMenuItem); setInvisibleCharsFlag() mantém a marca em dia.
    act(tr("Show Non-Printing Characters"), [this]() { setInvisibleCharsFlag("npcShow", !invisibleCharsFlag("npcShow", false)); }, true);
    view->actions().last()->setObjectName(QStringLiteral("viewNpcShow"));
    view->actions().last()->setChecked(invisibleCharsFlag("npcShow", false));
    {
        QMenu* colours = view->addMenu(tr("Apply Colour to Tab"));
        const QString names[5] = {tr("Colour 1 (Yellow)"), tr("Colour 2 (Green)"), tr("Colour 3 (Blue)"), tr("Colour 4 (Orange)"), tr("Colour 5 (Pink)")};
        for (int c = 0; c < 5; ++c) QObject::connect(colours->addAction(names[c]), &QAction::triggered, this, [this, c]() { setTabColorId(-1, c); });
        QObject::connect(colours->addAction(tr("Remove Colour")), &QAction::triggered, this, [this]() { setTabColorId(-1, -1); });
    }
    act(tr("Refresh Tab Bar"), [this]() { tabs_->tabBar()->update(); }, false);
    act(tr("Monitoring (tail -f)"), [this]() { monitoring_ = !monitoring_; }, true);
    // Itens marcáveis: o valor novo vem no sinal triggered(bool).
    act(tr("Vertical Tab Bar"), [this](bool on) { QSettings("Quill", "Quill").setValue("tabVertical", on); applyWindowPreferences(); }, true);
    if (QSettings("Quill", "Quill").value("tabMultiline", false).toBool()) {
        QTimer::singleShot(0, this, [this]() { triggerAction(tr("Multi-line Tab Bar")); });
    }
    act(tr("Multi-line Tab Bar"), [this](bool on) {
        static_cast<WrapTabBar*>(tabs_->tabBar())->setMultiLine(on);
        static_cast<WrapTabBar*>(subTabs_->tabBar())->setMultiLine(on);
        QSettings("Quill", "Quill").setValue("tabMultiline", on);
    }, true);
    act(tr("Reduce Tab Bar Width"), [this](bool on) { QSettings("Quill", "Quill").setValue("tabReduce", on); tabs_->tabBar()->setExpanding(!on); applyWindowPreferences(); }, true);
    act(tr("Double-Click to Close Tab"), [this](bool on) { dblClickClose_ = on; QSettings("Quill", "Quill").setValue("tabDblClose", on); }, true);
    act(tr("Post-It Mode"), [this]() {
        if (!distractionFree_) postItToggle();
    }, true);
    act(tr("Hide Selected Lines"), [this]() {
        if (ScintillaEditBase* e = currentEditor()) FindOps::hideSelectedLines(e, true);
    }, false);
    act(tr("Show All Lines"), [this]() {
        if (ScintillaEditBase* e = currentEditor()) FindOps::hideSelectedLines(e, false);
    }, false);
    act(tr("Summary..."), [this]() { showSummary(); }, false);
    act(tr("Fold Current Line"), [this]() { foldCurrentLine(false); }, false);
    act(tr("Unfold Current Line"), [this]() { foldCurrentLine(true); }, false);
    act(tr("Show Control Characters and Unicode EOL"), [this]() { setInvisibleCharsFlag("ccUniEolShow", !invisibleCharsFlag("ccUniEolShow", true)); }, true);
    view->actions().last()->setObjectName(QStringLiteral("viewCcUniEolShow"));
    view->actions().last()->setChecked(invisibleCharsFlag("ccUniEolShow", true));
    act(tr("Clipboard History"), [this](bool on) { clipDock_->setVisible(on); }, true);
    act(tr("ANSI Characters"), [this](bool on) { ansiDock_->setVisible(on); }, true);
    act(tr("Task List"), [this](bool on) {
        taskDock_->setVisible(on);
        refreshTaskList();
    }, true);
    act(tr("Hide Toolbar"), [this](bool on) { setToolBarHidden(on); }, true);
    act(tr("Enlarge Toolbar Icons"), [this]() { setToolBarIconSize(32); }, false);
    act(tr("Enlarge Toolbar Icons (Set 2)"), [this]() { setToolBarIconSize(48); }, false);
    act(tr("Reduce Toolbar Icons"), [this]() { setToolBarIconSize(16); }, false);
    act(tr("Standard Toolbar Icons"), [this]() { setToolBarIconSize(24); }, false);
    act(tr("Document List"), [this](bool on) { setDocListVisible(on); }, true);
    act(tr("Switch to Document List"), [this]() {
        docList_->show();
        docList_->raise();
        docListWidget_->setFocus();
    }, false);
    for (int i = 0; i < 3; ++i) {
        act(tr("Project Panel %1").arg(i + 1), [this, i](bool on) { showProjectPanel(i, on); }, true);
    }
    for (int i = 0; i < 3; ++i) {
        act(tr("Switch to Project Panel %1").arg(i + 1), [this, i]() {
            showProjectPanel(i, true);
            projectTree_[i]->setFocus();
        }, false);
    }
    QAction* changeMargin = view->addAction(tr("Document Change Margin"));
    changeMargin->setCheckable(true);
    changeMargin->setChecked(QSettings("Quill", "Quill").value("changeMargin", false).toBool());
    connect(changeMargin, &QAction::toggled, this, [this](bool on) { setChangeMargin(on); });
    QAction* functionList = view->addAction(tr("Function List"));
    functionList->setCheckable(true);
    connect(functionList, &QAction::toggled, this, [this](bool on) { setFunctionListVisible(on); });
    QAction* switchFunctions = view->addAction(tr("Switch to Function List"));
    connect(switchFunctions, &QAction::triggered, this, [this]() {
        setFunctionListVisible(true);
        funcList_->setFocus();
    });
    QAction* documentMap = view->addAction(tr("Document Map"));
    documentMap->setCheckable(true);
    connect(documentMap, &QAction::toggled, this, [this](bool on) { setDocumentMapVisible(on); });
    QAction* otherView = view->addAction(tr("Other View"));
    otherView->setCheckable(true);
    connect(otherView, &QAction::toggled, this, [this](bool on) { setOtherViewVisible(on); });
    QAction* switchOther = view->addAction(tr("Switch to Other View"));
    connect(switchOther, &QAction::triggered, this, [this]() {
        setOtherViewVisible(true);
        otherView_->setFocus();
    });
    QMenu* moveClone = view->addMenu(tr("Move/Clone Current Document"));
    connect(moveClone->addAction(tr("Move to Other View")), &QAction::triggered, this, [this]() { moveToOtherView(false); });
    connect(moveClone->addAction(tr("Clone to Other View")), &QAction::triggered, this, [this]() { moveToOtherView(true); });
    connect(moveClone->addAction(tr("Move to New Instance")), &QAction::triggered, this, [this]() { openInNewInstance(true); });
    connect(moveClone->addAction(tr("Open in New Instance")), &QAction::triggered, this, [this]() { openInNewInstance(false); });
    QAction* focusOther = view->addAction(tr("Focus on Another View"));
    focusOther->setShortcut(QKeySequence(Qt::Key_F8));
    connect(focusOther, &QAction::triggered, this, [this]() { focusOtherView(); });
    QAction* orientation = view->addAction(tr("Switch Split Orientation"));
    connect(orientation, &QAction::triggered, this, [this]() { setSubViewOrientation(split_->orientation() == Qt::Horizontal ? Qt::Vertical : Qt::Horizontal); });
    QAction* syncV = view->addAction(tr("Synchronize Vertical Scrolling"));
    syncV->setCheckable(true);
    connect(syncV, &QAction::toggled, this, [this](bool on) { syncScrollV_ = on; if (on) resetSyncOffsets(); });
    QAction* syncH = view->addAction(tr("Synchronize Horizontal Scrolling"));
    syncH->setCheckable(true);
    connect(syncH, &QAction::toggled, this, [this](bool on) { syncScrollH_ = on; if (on) resetSyncOffsets(); });
    QAction* syncZ = view->addAction(tr("Synchronize Zoom"));
    syncZ->setCheckable(true);
    connect(syncZ, &QAction::toggled, this, [this](bool on) { syncZoom_ = on; });
    act(tr("Docking Manager..."), [this]() { showDockingManager(); }, false);
    QAction* dimInactive = view->addAction(tr("Dim Inactive Tabs"));
    dimInactive->setCheckable(true);
    connect(dimInactive, &QAction::toggled, this, [this](bool on) {
        tabs_->tabBar()->setStyleSheet(on ? QStringLiteral("QTabBar::tab:!selected { color: gray; }") : QString());
    });
    act(tr("File Browser"), [this](bool on) { fileBrowser_->setVisible(on); }, true);
    act(tr("Switch to File Browser"), [this]() {
        fileBrowser_->show();
        fileBrowser_->raise();
        fileTree_->setFocus();
    }, false);
    act(tr("Lock Tab Bar"), [this]() { QSettings("Quill", "Quill").setValue("tabLocked", tabs_->isMovable()); applyWindowPreferences(); }, true);
    // Marcadores de dobra (estilo da margem de dobra).
    struct FoldStyle { const char* name; int open; int closed; };
    const FoldStyle styles[] = {{"Simple", SC_MARK_MINUS, SC_MARK_PLUS},
                                {"Arrow", SC_MARK_ARROWDOWN, SC_MARK_ARROW},
                                {"Box", SC_MARK_BOXMINUS, SC_MARK_BOXPLUS},
                                {"Circle", SC_MARK_CIRCLEMINUS, SC_MARK_CIRCLEPLUS}};
    for (const FoldStyle& fs : styles) {
        act(tr("Folder Margin: %1").arg(tr(fs.name)), [this, fs]() {
            ScintillaEditBase* e = currentEditor();
            if (!e) return;
            e->send(SCI_MARKERDEFINE, SC_MARKNUM_FOLDER, fs.closed);
            e->send(SCI_MARKERDEFINE, SC_MARKNUM_FOLDEROPEN, fs.open);
        });
    }
}


// ---------------------------------------------------------------- painéis e ícones de plugins

bool MainWindow::dockPluginWidget(QWidget* client, const QString& title, const QString& module, unsigned int mask) {
    if (!client || pluginDocks_.count(client)) return client != nullptr;
    QDockWidget* dock = new QDockWidget(title, this);
    dock->setObjectName(QStringLiteral("pluginDock_") + module + QStringLiteral("_") + title);
    dock->setWidget(client);
    const unsigned int side = (mask >> 28) & 3u;
    const Qt::DockWidgetArea area = side == CONT_RIGHT ? Qt::RightDockWidgetArea : side == CONT_TOP ? Qt::TopDockWidgetArea
                                    : side == CONT_BOTTOM ? Qt::BottomDockWidgetArea : Qt::LeftDockWidgetArea;
    addDockWidget(area, dock);
    if (mask & DWS_DF_FLOATING) dock->setFloating(true);
    dock->hide();  // o plugin chama NPPM_DMMSHOW quando quiser mostrar
    pluginDocks_[client] = {dock, title, module};
    return true;
}

bool MainWindow::showPluginDock(QWidget* client, bool show) {
    const auto it = pluginDocks_.find(client);
    if (it == pluginDocks_.end()) return false;
    it->second.dock->setVisible(show);
    if (show) it->second.dock->raise();
    return true;
}

QWidget* MainWindow::pluginDockClient(const QString& title, const QString& module) const {
    for (const auto& [client, info] : pluginDocks_) {
        if (info.module == module && (title.isEmpty() || info.title == title)) return client;
    }
    return nullptr;
}

QWidget* MainWindow::pluginDockClientByTitle(const QString& title) const {
    for (const auto& [client, info] : pluginDocks_) if (info.title == title) return client;
    return nullptr;
}

bool MainWindow::addPluginToolbarIcon(int cmdId, const QString& imagePath, const QString& darkImagePath) {
    QAction* action = pluginCommandAction(cmdId);
    if (!action || !toolBar_) return false;
    const QString use = darkMode_ && !darkImagePath.isEmpty() ? darkImagePath : imagePath;
    QIcon icon(use);
    if (icon.isNull()) return false;
    action->setIcon(icon);
    action->setToolTip(QString(action->text()).remove('&'));
    const int order = pluginButtonCount_++;  // posição entre os botões de plugins, para o hide do toolbarButtonsConf.xml
    if (pluginHideAll_ || (order < pluginButtonHidden_.size() && pluginButtonHidden_[order])) return true;
    toolBar_->addAction(action);
    return true;
}

void* MainWindow::pluginMenuHandle(bool mainMenu) {
    return mainMenu ? static_cast<void*>(menuBar()) : static_cast<void*>(pluginsMenu_);
}


// ---------------------------------------------------------------- verificar atualizações e editor padrão

QString MainWindow::latestCommitFromJson(const QByteArray& json) {
    const QJsonDocument doc = QJsonDocument::fromJson(json);
    return doc.isObject() ? doc.object().value(QStringLiteral("sha")).toString() : QString();
}

// Versão da release mais nova ("linux-v0.2.0" -> "0.2.0") do JSON da API do GitHub, ou vazio.
QString MainWindow::latestReleaseFromJson(const QByteArray& json) {
    const QJsonDocument doc = QJsonDocument::fromJson(json);
    QString tag = doc.isObject() ? doc.object().value(QStringLiteral("tag_name")).toString() : QString();
    if (tag.startsWith(QLatin1String("linux-v"))) tag = tag.mid(7);
    else if (tag.startsWith('v')) tag = tag.mid(1);
    return tag;
}

// Compara versões numéricas separadas por ponto.
bool MainWindow::versionIsNewer(const QString& candidate, const QString& current) {
    const QStringList a = candidate.split('.'), b = current.split('.');
    for (int i = 0; i < qMax(a.size(), b.size()); ++i) {
        const int x = i < a.size() ? a[i].toInt() : 0, y = i < b.size() ? b[i].toInt() : 0;
        if (x != y) return x > y;
    }
    return false;
}

void MainWindow::checkForUpdates() {
    const QString curl = QStandardPaths::findExecutable(QStringLiteral("curl"));
    if (curl.isEmpty()) {
        QMessageBox::warning(this, tr("Check for Updates"), tr("The 'curl' program is needed to check for updates."));
        return;
    }
    QStringList args = {QStringLiteral("-sS"), QStringLiteral("--connect-timeout"), QStringLiteral("15"), QStringLiteral("-m"), QStringLiteral("30"),
                        QStringLiteral("-H"), QStringLiteral("Accept: application/vnd.github+json")};
    const QString proxy = QSettings("Quill", "Quill").value("updaterProxy").toString();
    if (!proxy.isEmpty()) args << QStringLiteral("-x") << proxy;
    args << QStringLiteral("https://api.github.com/repos/smacena/Quill-linux/releases/latest");
    QProcess* process = new QProcess(this);
    connect(process, &QProcess::finished, this, [this, process](int code, QProcess::ExitStatus) {
        const QString latest = latestReleaseFromJson(process->readAllStandardOutput());
        process->deleteLater();
        if (code != 0 || latest.isEmpty()) {
            QMessageBox::warning(this, tr("Check for Updates"), tr("Could not check for updates."));
        } else if (!versionIsNewer(latest, QStringLiteral(QUILL_SDK_VERSION_STRING))) {
            QMessageBox::information(this, tr("Check for Updates"), tr("You have the latest version (%1).").arg(QStringLiteral(QUILL_SDK_VERSION_STRING)));
        } else if (QMessageBox::question(this, tr("Check for Updates"), tr("Quill %1 is available (you have %2). Open the download page?")
                                                                           .arg(latest, QStringLiteral(QUILL_SDK_VERSION_STRING))) == QMessageBox::Yes) {
            External::openUrl(QUrl(QStringLiteral("https://github.com/smacena/Quill-linux/releases/latest")));
        }
    });
    process->start(curl, args);
}

QStringList MainWindow::setAsDefaultEditor(bool dryRun) {
    QStringList commands;
    for (const char* mime : {"text/plain", "text/x-csrc", "text/x-c++src", "text/x-python", "text/x-shellscript", "text/markdown", "application/json", "application/xml"}) {
        commands << QStringLiteral("xdg-mime default quill.desktop %1").arg(QLatin1String(mime));
    }
    if (!dryRun) {
        for (const QString& command : commands) {
            const QStringList parts = command.split(' ');
            QProcess::execute(parts.first(), parts.mid(1));
        }
    }
    return commands;
}

// Tabulação por linguagem (Preferências > Linguagem): "largura,espacos" em langTab/<linguagem>. Sem entrada, vale a global.
void MainWindow::applyLanguageTabSettings(ScintillaEditBase* e, const QString& label) {
    QSettings settings("Quill", "Quill");
    const QString key = QStringLiteral("langTab/") + label;
    if (settings.contains(key)) {
        const QStringList parts = settings.value(key).toString().split(',');
        if (parts.size() == 2) {
            e->send(SCI_SETTABWIDTH, static_cast<uintptr_t>(qBound(1, parts[0].toInt(), 32)), 0);
            e->send(SCI_SETUSETABS, parts[1] == QLatin1String("1") ? 0 : 1, 0);
            return;
        }
    }
    e->send(SCI_SETTABWIDTH, static_cast<uintptr_t>(settings.value("tabWidth", 4).toInt()), 0);
    e->send(SCI_SETUSETABS, settings.value("useTabs", true).toBool() ? 1 : 0, 0);
}

// Associa extensões ao Quill pelo tipo MIME de cada uma (xdg-mime). Devolve os comandos.
QStringList MainWindow::associateExtensions(const QStringList& extensions, bool dryRun) {
    QStringList commands;
    QSet<QString> seen;
    QMimeDatabase db;
    for (QString ext : extensions) {
        ext.remove('.');
        if (ext.isEmpty()) continue;
        const QString mime = db.mimeTypeForFile(QStringLiteral("x.") + ext, QMimeDatabase::MatchExtension).name();
        if (mime == QLatin1String("application/octet-stream") || seen.contains(mime)) continue;
        seen.insert(mime);
        commands << QStringLiteral("xdg-mime default quill.desktop %1").arg(mime);
    }
    if (!dryRun) {
        for (const QString& command : commands) {
            const QStringList parts = command.split(' ');
            QProcess::execute(parts.first(), parts.mid(1));
        }
    }
    return commands;
}

// Equivalente da extensão de menu de contexto do Windows (IDD_REGEXT): o item "Editar com o Quill" nos
// gerenciadores de arquivos. Nautilus, Nemo e Caja usam scripts; o Dolphin usa um serviço do KDE.
QStringList MainWindow::installFileManagerIntegration(const QString& home) {
    QStringList written;
    auto write = [&](const QString& path, const QByteArray& content, bool executable) {
        QDir().mkpath(QFileInfo(path).absolutePath());
        QFile f(path);
        if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) return;
        f.write(content);
        f.close();
        if (executable) f.setPermissions(f.permissions() | QFile::ExeOwner | QFile::ExeGroup | QFile::ExeOther);
        written << path;
    };
    const QByteArray script = "#!/bin/sh\n# Abre os arquivos selecionados no Quill.\nIFS='\n'\nexec quill $NAUTILUS_SCRIPT_SELECTED_FILE_PATHS $NEMO_SCRIPT_SELECTED_FILE_PATHS $CAJA_SCRIPT_SELECTED_FILE_PATHS\n";
    write(home + "/.local/share/nautilus/scripts/Edit with Quill", script, true);
    write(home + "/.local/share/nemo/scripts/Edit with Quill", script, true);
    write(home + "/.config/caja/scripts/Edit with Quill", script, true);
    write(home + "/.local/share/kio/servicemenus/quill-edit.desktop",
          "[Desktop Entry]\nType=Service\nServiceTypes=KonqPopupMenu/Plugin\nMimeType=all/allfiles;\nActions=editWithQuill;\n"
          "X-KDE-Priority=TopLevel\n\n[Desktop Action editWithQuill]\nName=Edit with Quill\nIcon=quill\nExec=quill %F\n", true);
    return written;
}

// Edit > Auto-Completion > Function Parameters Hint / Previous / Next.
void MainWindow::functionHint(int step) {
    ScintillaEditBase* e = currentEditor();
    if (!e || !docs_.count(e)) return;
    const Apis::Api* api = Apis::load(Apis::keyForLanguage(docs_[e].language));
    if (!api) return;
    static int overload = 0;
    overload = step == 0 ? 0 : qMax(0, overload + step);
    updateCallTip(e, *api, (api->startFunc.empty() ? "(" : api->startFunc)[0], step == 0 ? -1 : overload);
}

// Edit > Auto-Completion > Path Completion: a lista de arquivos e pastas a partir do trecho antes do cursor.
void MainWindow::pathCompletion() {
    ScintillaEditBase* e = currentEditor();
    if (!e) return;
    const intptr_t caret = e->send(SCI_GETCURRENTPOS, 0, 0);
    const intptr_t line = e->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(caret), 0);
    const intptr_t lineStart = e->send(SCI_POSITIONFROMLINE, static_cast<uintptr_t>(line), 0);
    std::string text(static_cast<size_t>(caret - lineStart) + 1, '\0');  // +1: terminador do Scintilla
    Sci_TextRangeFull range{};
    range.chrg.cpMin = lineStart;
    range.chrg.cpMax = caret;
    range.lpstrText = text.data();
    e->send(SCI_GETTEXTRANGEFULL, 0, reinterpret_cast<intptr_t>(&range));
    text.resize(static_cast<size_t>(caret - lineStart));
    size_t start = text.size();
    while (start > 0 && !std::isspace(static_cast<unsigned char>(text[start - 1])) && text[start - 1] != '"' && text[start - 1] != '\'' &&
           text[start - 1] != '<' && text[start - 1] != '(') {
        --start;
    }
    const QString typed = QString::fromUtf8(text.substr(start).c_str());
    if (typed.isEmpty()) return;
    const int slash = typed.lastIndexOf('/');
    QString dirPart = slash >= 0 ? typed.left(slash + 1) : QString();
    const QString prefix = slash >= 0 ? typed.mid(slash + 1) : typed;
    QString base = dirPart;
    if (base.startsWith("~")) base.replace(0, 1, QDir::homePath());
    if (!QDir::isAbsolutePath(base)) {
        const Document* d = documentFor(e);
        const QString current = d && !d->path.empty() ? QFileInfo(QString::fromStdString(d->path)).absolutePath() : QDir::currentPath();
        base = current + "/" + base;
    }
    const QDir dir(base);
    QStringList names;
    for (const QFileInfo& info : dir.entryInfoList(QDir::AllEntries | QDir::NoDotAndDotDot, QDir::DirsFirst | QDir::Name)) {
        if (info.fileName().startsWith(prefix, Qt::CaseSensitive)) names << info.fileName() + (info.isDir() ? "/" : "");
    }
    if (names.isEmpty()) return;
    const QByteArray list = names.join(' ').toUtf8();
    e->send(SCI_AUTOCSETSEPARATOR, ' ', 0);
    e->send(SCI_AUTOCSETCHOOSESINGLE, 1, 0);
    e->send(SCI_AUTOCSHOW, static_cast<uintptr_t>(prefix.toUtf8().size()), reinterpret_cast<intptr_t>(list.constData()));
}

void MainWindow::printNow() {
    ScintillaEditBase* e = currentEditor();
    if (!e) return;
    QPrinter printer;
    if (qEnvironmentVariableIsSet("QUILL_PRINT_PDF")) {  // sem impressora (testes e servidores): grava num PDF, como printQuiet
        printer.setOutputFormat(QPrinter::PdfFormat);
        printer.setOutputFileName(QString::fromLocal8Bit(qgetenv("QUILL_PRINT_PDF")));
    }
    printEditor(&printer, e);
}

// Notificação do sistema: o notify-send (libnotify) quando existe; senão a mensagem do ícone da bandeja. Devolve se enviou.
bool MainWindow::systemNotification(const QString& title, const QString& text) {
    if (qEnvironmentVariableIsSet("QUILL_HEADLESS")) return false;
    const QString exe = QStandardPaths::findExecutable(QStringLiteral("notify-send"));
    if (!exe.isEmpty()) return QProcess::startDetached(exe, {QStringLiteral("-a"), QStringLiteral("Quill"), title, text});
    if (tray_) {
        tray_->showMessage(title, text);
        return true;
    }
    return false;
}

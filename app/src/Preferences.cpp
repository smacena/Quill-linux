// Opções das Preferências guiadas por tabela, e a aplicação delas ao editor e à janela.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include "Preferences.h"
#include "WrapTabBar.h"

#include "FindOps.h"
#include "MainWindow.h"
#include "ScintillaEditBase.h"

#include <QApplication>
#include <QCheckBox>
#include <QDir>
#include <QFileInfo>
#include <QComboBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QLineEdit>
#include <QMenuBar>
#include <QStatusBar>
#include <QTabWidget>
#include <cstring>
#include <memory>
#include <QSettings>
#include <QSpinBox>
#include <QTabBar>
#include <QToolBar>
#include <QVBoxLayout>

#include "Scintilla.h"

namespace Prefs {

const std::vector<Opt>& options() {
    static const std::vector<Opt> table = {
        // ---- General
        {"General", "menuHidden", "Hide the &menu bar (use Alt or F10 key to toggle)", 'b', false},
        {"General", "hideMenuRightShortcuts", "Hide &right shortcuts \uFF0B \u25BC \u2715", 'b', false},
        {"General", "statusBarHidden", "Hide the &status bar", 'b', false},
        {"General", "dialogFontName", "Dialog font (needs a restart) - name:", 's', QString()},
        {"General", "dialogFontSize", "Dialog font size:", 'i', 0, 0, 40},
        // ---- Toolbar
        {"Toolbar", "toolbarIconSet", "Toolbar icon set", 'c', 0, 0, 0, {"Quill default", "Fluent UI (regular)", "Filled Fluent UI", "Standard icons"}},
        {"Toolbar", "toolbarTextMode", "Toolbar buttons show", 'c', 0, 0, 0, {"Icons only", "Text beside the icon", "Text under the icon"}},
        // ---- Tab Bar
        {"Tab Bar", "tabLocked", "Lock (no drag and drop)", 'b', false},
        {"Tab Bar", "tabHidden", "Hide the tab bar", 'b', false},
        {"Tab Bar", "tabVertical", "Vertical tab bar", 'b', false},
        {"Tab Bar", "tabReduce", "Reduce tab bar width", 'b', false},
        {"Tab Bar", "tabColoredBar", "Draw a colored bar on active tab", 'b', true},
        {"Tab Bar", "tabInactiveColor", "Change inactive tab color", 'b', false},
        {"Tab Bar", "tabExitOnLast", "Exit on close the last tab", 'b', false},
        {"Tab Bar", "tabNoIcons", "Hide the status icons (saved, modified, read-only) in tabs", 'b', false},
        {"Tab Bar", "tabDblClose", "Double click to close a tab", 'b', false},
        {"Tab Bar", "tabMultiline", "Multi-line tab bar", 'b', false},
        {"Tab Bar", "tabCloseButton", "Show the close button on each tab", 'b', true},
        {"Tab Bar", "tabBottom", "Show the tab bar at the bottom", 'b', false},
        {"Tab Bar", "buttonsOninactiveTabs", "Show buttons on inactive tabs", 'b', true},
        {"Tab Bar", "tabBarColor", "Color of the bar on the active tab", 'c', 0, 0, 0, {"Orange", "Purple", "Olive", "Blue", "Green", "Red", "System accent"}},
        {"Tab Bar", "tabCompactLabelLen", "Max. tab label length:", 'i', 0, 0, 200},
        // ---- Editing
        {"Editing", "caretWidth", "Caret Settings Width:", 'i', 1, 1, 3},
        {"Editing", "caretBlink", "Blink rate (ms, 0 = no blinking):", 'i', 500, 0, 2500},
        {"Editing", "smoothFont", "Enable smooth font", 'b', true},
        {"Editing", "scrollBeyondLast", "Enable scrolling beyond last line", 'b', false},
        {"Editing", "virtualSpace", "Enable virtual space", 'b', false},
        {"Editing", "disableSelectedTextDragDrop", "Disable drag and drop of selected text", 'b', false},
        {"Editing", "lineCopyCutWithoutSelection", "Enable Copy/Cut Line without selection", 'b', true},
        {"Editing", "wrapDefault", "Enable word wrap by default for each document", 'b', false},
        {"Editing", "wrapIndentMode", "Line Wrap indent", 'c', 0, 0, 0, {"Default", "Aligned", "Indent"}},
        {"Editing", "currentLineIndicator", "Current Line Indicator", 'c', 1, 0, 0, {"None", "Highlight Background", "Frame"}},
        {"Editing", "currentLineFrameWidth", "Current line frame Width:", 'i', 1, 1, 6},
        {"Editing", "multiEdit", "Enable Multi-Editing (Ctrl+Mouse click/selection)", 'b', true},
        {"Editing", "columnSel2MultiEdit", "Enable Column Selection to Multi-Editing", 'b', true},
        // ---- Indentation
        {"Indentation", "backspaceUnindents", "Backspace key unindents instead of removing single space", 'b', false},
        // ---- Margin, Border and Edge
        {"Margin, Border and Edge", "foldStyle", "Fold Margin Style", 'c', 3, 0, 0, {"Simple", "Arrow", "Circle tree", "Box tree", "None"}},
        {"Margin, Border and Edge", "lineNumbers", "Line Number Display", 'b', true},
        {"Margin, Border and Edge", "lineNumberDynamicWidth", "Dynamic width", 'b', true},
        {"Margin, Border and Edge", "bookmarkMargin", "Display bookmark", 'b', true},
        {"Margin, Border and Edge", "paddingLeft", "Padding Left", 'i', 0, 0, 30},
        {"Margin, Border and Edge", "paddingRight", "Padding Right", 'i', 0, 0, 30},
        // ---- New Document
        {"New Document", "useContentAsTabName", "Use the first line of document as untitled tab name", 'b', false},
        {"New Document", "addNewDocumentOnStartup", "Always open a new document in addition at startup", 'b', false},
        // ---- Default Directory
        {"Default Directory", "dirMode", "Default Open/Save file Directory", 'c', 0, 0, 0, {"Follow current document", "Remember last used directory", "Use the folder above"}},
        {"Default Directory", "isFolderDroppedOpenFiles", "Open all files of folder instead of launching Folder as Workspace on folder dropping", 'b', false},
        // ---- Searching
        {"Searching", "selectWordUnderCaret", "Select Word Under Caret when Nothing Selected", 'b', false},
        {"Searching", "fillFindWhatThreshold", "Max Characters to Auto-Fill Find Field from Selection:", 'i', 200, 10, 2000},
        {"Searching", "monospacedFontFindDlg", "Use monospaced font in Find dialog (needs a restart)", 'b', false},
        {"Searching", "fillDirFieldFromActiveDoc", "Fill Find in Files Directory Field Based On Active Document", 'b', true},
        // ---- Recent Files History
        {"Recent Files History", "recentDisplay", "Display", 'c', 2, 0, 0, {"Only File Name", "Full File Name Path", "Customize Maximum Length"}},
        {"Recent Files History", "recentMaxLength", "Customize Maximum Length:", 'i', 60, 10, 400},
        // ---- Backup
        {"Backup", "backupOnSave", "Backup on save", 'c', 0, 0, 0, {"None", "Simple backup", "Verbose backup"}},
        {"Backup", "useCustumDir", "Custom Backup Directory", 'b', false},
        {"Backup", "backupDir", "Custom Backup Directory:", 's', QString()},
        // ---- Autocompletion
        {"Autocompletion", "autoCompleteEnable", "Enable auto-completion on each input", 'b', true},
        {"Autocompletion", "autoCompleteMode", "Auto-Completion source", 'c', 2, 0, 0, {"Function completion", "Word completion", "Function and word completion"}},
        {"Autocompletion", "autoCompleteIgnoreNumbers", "Ignore numbers", 'b', false},
        {"Autocompletion", "insertSelectedItemUseENTER", "Insert Selection: ENTER", 'b', true},
        {"Autocompletion", "insertSelectedItemUseTAB", "Insert Selection: TAB", 'b', true},
        {"Autocompletion", "autoCBrief", "Make auto-completion list brief", 'b', false},
        {"Autocompletion", "pair1Open", "Auto-Insert Matched pair 1: Open", 's', QString()},
        {"Autocompletion", "pair1Close", "Matched pair 1: Close", 's', QString()},
        {"Autocompletion", "pair2Open", "Matched pair 2: Open", 's', QString()},
        {"Autocompletion", "pair2Close", "Matched pair 2: Close", 's', QString()},
        {"Autocompletion", "pair3Open", "Matched pair 3: Open", 's', QString()},
        {"Autocompletion", "pair3Close", "Matched pair 3: Close", 's', QString()},
        // ---- Delimiter
        {"Delimiter", "leftmostDelimiter", "Delimiter selection settings (Ctrl + Mouse double click) Open", 's', QString()},
        {"Delimiter", "rightmostDelimiter", "Delimiter selection settings Close", 's', QString()},
        {"Delimiter", "delimiterSelectionOnEntireDocument", "Allow on several lines", 'b', false},
        // ---- Performance
        {"Performance", "largeRestriction", "Enable Large File Restriction (no syntax highlighting)", 'b', true},
        {"Performance", "allowBraceMatch", "Allow Brace Match", 'b', false},
        {"Performance", "allowAutoCompletion", "Allow Auto-Completion", 'b', false},
        {"Performance", "allowSmartHilite", "Allow Smart Highlighting", 'b', false},
        {"Performance", "deactivateWordWrap", "Deactivate Word Wrap globally", 'b', false},
        {"Performance", "allowClickableLink", "Allow URL Clickable Link", 'b', true},
        {"Performance", "urlSchemes", "URI customized schemes:", 's', QString()},
        // ---- Miscellaneous
        {"Miscellaneous", "fileAutoDetect", "File Status Auto-Detection", 'c', 0, 0, 0, {"Enable for all opened files", "Disable"}},
        {"Miscellaneous", "titleNameOnly", "Show only filename in title bar", 'b', false},
        {"Miscellaneous", "docSwitcherMRU", "Enable MRU behaviour (Document Switcher Ctrl+TAB)", 'b', false},
        {"Miscellaneous", "saveAllConfirm", "Enable Save All confirm dialog", 'b', false},
        // ---- Print
        {"Print", "printOption", "Color Options", 'c', 0, 0, 0, {"WYSIWYG", "Invert", "Black on white", "No background color"}},
        {"Print", "margeLeft", "Margin Settings (Unit:mm) Left", 'i', 15, 0, 60},
        {"Print", "margeTop", "Margin Top", 'i', 15, 0, 60},
        {"Print", "margeRight", "Margin Right", 'i', 15, 0, 60},
        {"Print", "margeBottom", "Margin Bottom", 'i', 15, 0, 60},
        {"Print", "printHeaderLeft", "Header Left part", 's', QString()},
        {"Print", "printHeaderMiddle", "Header Middle part", 's', QString()},
        {"Print", "printHeaderRight", "Header Right part", 's', QString()},
        {"Print", "headerFontName", "Header font name (empty: Arial)", 's', QString()},
        {"Print", "headerFontSize", "Header font size (0: 9)", 'i', 0, 0, 72},
        {"Print", "footerFontName", "Footer font name (empty: Arial)", 's', QString()},
        {"Print", "footerFontSize", "Footer font size (0: 9)", 'i', 0, 0, 72},
        {"Print", "printHeaderBold", "Header Bold", 'b', false},
        {"Print", "printHeaderItalic", "Header Italic", 'b', false},
        {"Print", "printFooterLeft", "Footer Left part", 's', QString()},
        {"Print", "printFooterMiddle", "Footer Middle part", 's', QString()},
        {"Print", "printFooterRight", "Footer Right part", 's', QString("Page $(CURRENT_PRINTING_PAGE)")},
        {"Print", "printFooterBold", "Footer Bold", 'b', false},
        {"Print", "printFooterItalic", "Footer Italic", 'b', false},
        // ---- Editing (aparência e seleção)
        {"Editing", "selectedTextForegroundSingleColor", "Apply custom color to selected text foreground", 'b', false},
        {"Editing", "selForeColor", "Selected text foreground color (#RRGGBB):", 's', QStringLiteral("#FFFFFF")},
        {"Editing", "ctrlCharMode", "Control characters (C0) shown as", 'c', 0, 0, 0, {"Abbreviation", "Codepoint"}},
        {"Editing", "ctrlCharPlain", "Show control characters as plain text (no box)", 'b', false},
        {"Editing", "ctrlCharCustomColor", "Custom color for control characters (#RRGGBB, empty: default):", 's', QString()},
        // ---- Margin, Border and Edge
        {"Margin, Border and Edge", "edgeMode", "Vertical edge", 'c', 0, 0, 0, {"No edge", "Line", "Background"}},
        {"Margin, Border and Edge", "edgeMultiColumnPos", "Multiple vertical edges (columns separated by spaces; empty: only the column above)", 's', QString()},
        {"Margin, Border and Edge", "edgeColumn", "Vertical edge column:", 'i', 80, 1, 400},
        // ---- Searching (janela Localizar)
        {"Searching", "findDlgAlwaysVisible", "Find dialog remains open after search that outputs to results window", 'b', false},
        {"Searching", "inSelectionAutocheckThreshold", "Minimum size for auto-checking \"In selection\" (0: never):", 'i', 1024, 0, 100000},
        {"Searching", "showOnlyOneEntryPerFoundLine", "Search results window: show only one entry per found line", 'b', false},
        {"Searching", "regexBackward4PowerUser", "Allow backward search with regular expressions (power users)", 'b', false},
        {"Searching", "confirmReplaceInAllOpenDocs", "Confirm Replace All in All Opened Documents", 'b', true},
        {"Searching", "replaceStopsWithoutFindingNext", "Replace: Don't move to the following occurrence", 'b', false},
        {"Searching", "resultsMaxEntries", "Max. number of entries in the results (0: no limit):", 'i', 0, 0, 1000000},
        {"Searching", "FiF_ignoreunsavedChangesInOpenedFiles", "Find in Files: Prefer on-disk file content over open buffers", 'b', false},
        // ---- Miscellaneous
        {"Miscellaneous", "enableFoldCmdToggable", "Fold Current / Unfold Current toggle the fold of the current line", 'b', false},
        {"Miscellaneous", "scrollAfterUpdate", "Scroll to the last line after the file is updated", 'b', false},
        {"Miscellaneous", "dateTimeReverse", "Reverse default date time order (short and long formats)", 'b', false},
        {"Miscellaneous", "customizedFormat", "Date Time (customized) format:", 's', QStringLiteral("yyyy-MM-dd HH:mm:ss")},
        {"Miscellaneous", "backSlashIsEscapeCharacterForSql", "SQL: backslash is an escape character in strings", 'b', true},
        {"Miscellaneous", "pinButton", "Enable pin tab feature", 'b', true},
        {"Miscellaneous", "folderNoSymlinks", "Do not follow symlinks in Folder as Workspace panel", 'b', false},
        {"Miscellaneous", "langMenuCompact", "Make language menu compact (submenus by letter)", 'b', true},
        {"Miscellaneous", "sessionExt", "Session file ext.:", 's', QStringLiteral("xml")},
        {"Miscellaneous", "workspaceExt", "Workspace file ext.:", 's', QStringLiteral("xml")},
        {"Dark Mode", "darkFollowSystem", "Follow the system (dark when the system palette is dark; applies on restart)", 'b', false},
        // ---- Highlighting
        {"Highlighting", "smartUseFindSettings", "Smart Highlighting: use the Find dialog settings (match case, whole word)", 'b', false},
        {"Highlighting", "smartMatchCase", "Smart Highlighting: Match case", 'b', false},
        {"Highlighting", "smartWholeWord", "Smart Highlighting: Match whole word only", 'b', true},
        {"Highlighting", "SmartHighLight/onAnotherView", "Smart Highlighting: Highlight another view", 'b', false},
        {"Highlighting", "MarkAll/matchCase", "Mark All (Style token): Match case", 'b', false},
        {"Highlighting", "MarkAll/wholeWordOnly", "Mark All (Style token): Match whole word only", 'b', true},
        {"Highlighting", "tagHighlight", "Highlight Matching Tags Enable", 'b', true},
        // Parameters.cpp lê e grava HighLightNonHtmlZone e a página Realce do preferenceDlg.cpp tem a caixa, mas nenhum outro código do
        // Notepad++ usa _enableHiliteNonHTMLZone: a opção existe e é guardada, sem efeito no realce, como lá.
        {"Highlighting", "HighLightNonHtmlZone", "Highlight comment/php/asp zone", 'b', false},
    };
    return table;
}

QVariant value(const char* key) {
    for (const Opt& o : options()) {
        if (std::strcmp(o.key, key) == 0) return QSettings("Quill", "Quill").value(key, o.def);
    }
    return QSettings("Quill", "Quill").value(key);
}
bool flag(const char* key) { return value(key).toBool(); }
int number(const char* key) { return value(key).toInt(); }

std::function<void()> buildInto(QListWidget* pages, QStackedWidget* stack) {
    QSettings settings("Quill", "Quill");
    auto commits = std::make_shared<std::vector<std::function<void()>>>();
    for (int row = 0; row < pages->count(); ++row) {
        const QString title = pages->item(row)->text();
        QWidget* page = stack->widget(row);
        QFormLayout* form = nullptr;
        for (const Opt& o : options()) {
            if (QObject::tr(o.page) != title && title != QLatin1String(o.page)) continue;
            if (!form) {
                // Opções novas ficam num grupo no fim da página, qualquer que seja o layout dela.
                QGroupBox* box = new QGroupBox(QObject::tr("More options"));
                form = new QFormLayout(box);
                if (auto* v = qobject_cast<QVBoxLayout*>(page->layout())) v->addWidget(box);
                else if (auto* f = qobject_cast<QFormLayout*>(page->layout())) f->addRow(box);
                else if (page->layout()) page->layout()->addWidget(box);
                else { QVBoxLayout* v2 = new QVBoxLayout(page); v2->addWidget(box); }
            }
            const QString key = QString::fromLatin1(o.key);
            const QString label = QObject::tr(o.label);
            const QVariant current = settings.value(key, o.def);
            if (o.type == 'b') {
                QCheckBox* box = new QCheckBox(label);
                box->setChecked(current.toBool());
                form->addRow(box);
                commits->push_back([box, key]() { QSettings("Quill", "Quill").setValue(key, box->isChecked()); });
            } else if (o.type == 'i') {
                QSpinBox* spin = new QSpinBox;
                spin->setRange(o.min, o.max);
                spin->setValue(current.toInt());
                form->addRow(label, spin);
                commits->push_back([spin, key]() { QSettings("Quill", "Quill").setValue(key, spin->value()); });
            } else if (o.type == 's') {
                QLineEdit* edit = new QLineEdit(current.toString());
                form->addRow(label, edit);
                commits->push_back([edit, key]() { QSettings("Quill", "Quill").setValue(key, edit->text()); });
            } else if (o.type == 'c') {
                QComboBox* combo = new QComboBox;
                for (const QString& c : o.choices) combo->addItem(QObject::tr(c.toUtf8().constData()));
                combo->setCurrentIndex(qBound(0, current.toInt(), combo->count() - 1));
                form->addRow(label, combo);
                commits->push_back([combo, key]() { QSettings("Quill", "Quill").setValue(key, combo->currentIndex()); });
            }
        }
    }
    return [commits]() { for (auto& c : *commits) c(); };
}

}  // namespace Prefs

// ---------------------------------------------------------------- aplicação das opções

QString MainWindow::startDirectory() {
    QSettings s("Quill", "Quill");
    const int mode = Prefs::number("dirMode");  // 0 acompanha o documento, 1 lembra a última, 2 pasta fixa
    if (mode == 0) {
        const Document* d = documentFor(currentEditor());
        if (d && !d->path.empty()) return QFileInfo(QString::fromStdString(d->path)).absolutePath();
    } else if (mode == 1 && s.contains("lastUsedDirPath")) {
        return s.value("lastUsedDirPath").toString();
    }
    return s.value("defaultDirPath", QDir::homePath()).toString();
}

namespace {
#include "NppInvisibleChars.inc"

QByteArray utf8Of(unsigned cp) {
    return QString::fromUcs4(reinterpret_cast<const char32_t*>(&cp), 1).toUtf8();
}

// Notepad++ (ScintillaEditView::showNpc e showCcUniEol): com "Mostrar caracteres não imprimíveis" ligado, os espaços e
// marcas invisíveis (g_nonPrintingChars) viram um bloco com a abreviação (modo padrão); desligado, voltam ao desenho normal.
// Com "Mostrar caracteres de controle e fim de linha Unicode" ligado (padrão), os controles C0, C1, LS e PS (g_ccUniEolChars)
// viram bloco com a abreviação; desligado, viram um espaço de largura zero (g_ZWSP) sem desenho.
void applyInvisibleChars(ScintillaEditBase* e) {
    QSettings cfg("Quill", "Quill");
    const bool npc = cfg.value("npcShow", false).toBool();
    const bool cc = cfg.value("ccUniEolShow", true).toBool();
    const bool codepoint = Prefs::number("ctrlCharMode") == 1;
    for (const NpcChar& c : kCcUniEolChars) {
        if (c.cp == 0 || c.cp == 9 || c.cp == 10 || c.cp == 13) continue;  // NUL não cabe em texto C; tabulação e fim de linha têm tratamento próprio
        const QByteArray key = utf8Of(c.cp);
        if (cc) {
            if (c.cp < 0x20) continue;  // os C0 já saíram do laço das Preferências (aparência, cor, modo)
            const QByteArray name = codepoint ? QByteArray("U+") + QByteArray::number(c.cp, 16).rightJustified(4, '0').toUpper() : QByteArray(c.abbr);
            e->send(SCI_SETREPRESENTATION, reinterpret_cast<uintptr_t>(key.constData()), reinterpret_cast<intptr_t>(name.constData()));
            e->send(SCI_SETREPRESENTATIONAPPEARANCE, reinterpret_cast<uintptr_t>(key.constData()), SC_REPRESENTATION_BLOB);
        } else {
            e->send(SCI_SETREPRESENTATION, reinterpret_cast<uintptr_t>(key.constData()), reinterpret_cast<intptr_t>("\xE2\x80\x8B"));
            e->send(SCI_SETREPRESENTATIONAPPEARANCE, reinterpret_cast<uintptr_t>(key.constData()), SC_REPRESENTATION_PLAIN);
        }
    }
    for (const NpcChar& c : kNonPrintingChars) {
        const QByteArray key = utf8Of(c.cp);
        if (npc) {
            const QByteArray name = codepoint ? QByteArray("U+") + QByteArray::number(c.cp, 16).rightJustified(4, '0').toUpper() : QByteArray(c.abbr);
            e->send(SCI_SETREPRESENTATION, reinterpret_cast<uintptr_t>(key.constData()), reinterpret_cast<intptr_t>(name.constData()));
            e->send(SCI_SETREPRESENTATIONAPPEARANCE, reinterpret_cast<uintptr_t>(key.constData()), SC_REPRESENTATION_BLOB);
        } else {
            e->send(SCI_CLEARREPRESENTATION, reinterpret_cast<uintptr_t>(key.constData()), 0);
        }
    }
}
}  // namespace

// Notepad++ (Parameters.cpp, ScintillaViewParams: whiteSpaceShow, eolShow, wrapSymbolShow, indentGuideLine; NppCommands.cpp
// IDM_VIEW_TAB_SPACE etc. -> ::SendMessage(.., SCI_SETVIEWWS) nas DUAS vistas + _pEditView->showWSAndTab): as quatro exibições
// valem para todos os documentos, são gravadas na configuração e um documento novo já abre com elas.
void MainWindow::applyViewFlags(ScintillaEditBase* e) {
    QSettings cfg("Quill", "Quill");
    e->send(SCI_SETVIEWWS, cfg.value("whiteSpaceShow", false).toBool() ? SCWS_VISIBLEALWAYS : SCWS_INVISIBLE, 0);
    e->send(SCI_SETVIEWEOL, cfg.value("eolShow", false).toBool() ? 1 : 0, 0);
    e->send(SCI_SETWRAPVISUALFLAGS, cfg.value("wrapSymbolShow", false).toBool() ? SC_WRAPVISUALFLAG_END : 0, 0);
    e->send(SCI_SETINDENTATIONGUIDES, cfg.value("indentGuideLine", false).toBool() ? SC_IV_LOOKBOTH : SC_IV_NONE, 0);
}

void MainWindow::setViewFlag(const char* key, bool on) {
    QSettings("Quill", "Quill").setValue(key, on);
    for (int i = 0; i < tabs_->count(); ++i) {
        if (ScintillaEditBase* e = editorAt(i)) {
            applyViewFlags(e);
            e->update();
        }
    }
}

void MainWindow::applyEditorPreferences(ScintillaEditBase* e) {
    using namespace Prefs;
    applyViewFlags(e);
    // ScintillaEditView.h (setSqlLexer): sql.backslash.escapes recebe "1" ou "0" de _backSlashIsEscapeCharacterForSql.
    e->send(SCI_SETPROPERTY, reinterpret_cast<uintptr_t>("sql.backslash.escapes"), reinterpret_cast<intptr_t>(flag("backSlashIsEscapeCharacterForSql") ? "1" : "0"));
    e->send(SCI_SETCARETWIDTH, static_cast<uintptr_t>(number("caretWidth")), 0);
    // NppBigSwitch.cpp: SCI_SETDRAGDROPENABLED, !_disableSelectedTextDragDrop.
    e->send(SCI_SETDRAGDROPENABLED, flag("disableSelectedTextDragDrop") ? 0 : 1, 0);
    {   // Cor do texto selecionado, aparência dos caracteres de controle e linha vertical.
        const QColor sel(value("selForeColor").toString());
        if (flag("selectedTextForegroundSingleColor") && sel.isValid()) e->send(SCI_SETSELFORE, 1, sel.red() | (sel.green() << 8) | (sel.blue() << 16));
        else if (!flag("selectedTextForegroundSingleColor")) e->send(SCI_SETSELFORE, 0, 0);
        const bool codepoint = number("ctrlCharMode") == 1;
        const QColor custom(value("ctrlCharCustomColor").toString());
        static const char* const abbreviations[32] = {"NUL","SOH","STX","ETX","EOT","ENQ","ACK","BEL","BS","HT","LF","VT","FF","CR","SO","SI",
                                                      "DLE","DC1","DC2","DC3","DC4","NAK","SYN","ETB","CAN","EM","SUB","ESC","FS","GS","RS","US"};
        for (int c = 0; c < 32; ++c) {
            if (c == 9 || c == 10 || c == 13) continue;  // tabulação e fim de linha têm tratamento próprio
            const char key[2] = {static_cast<char>(c ? c : 0x01), 0};
            if (c == 0) continue;  // NUL não cabe em texto C
            const QByteArray name = codepoint ? QByteArray("U+00") + QByteArray::number(c, 16).rightJustified(2, '0').toUpper() : QByteArray(abbreviations[c]);
            e->send(SCI_SETREPRESENTATION, reinterpret_cast<uintptr_t>(key), reinterpret_cast<intptr_t>(name.constData()));
            e->send(SCI_SETREPRESENTATIONAPPEARANCE, reinterpret_cast<uintptr_t>(key), flag("ctrlCharPlain") ? SC_REPRESENTATION_PLAIN : SC_REPRESENTATION_BLOB);
            if (custom.isValid()) e->send(SCI_SETREPRESENTATIONCOLOUR, reinterpret_cast<uintptr_t>(key), custom.red() | (custom.green() << 8) | (custom.blue() << 16));
        }
        applyInvisibleChars(e);
        const int edge = number("edgeMode");
        e->send(SCI_SETEDGEMODE, edge == 0 ? EDGE_NONE : edge == 1 ? EDGE_LINE : EDGE_BACKGROUND, 0);
        e->send(SCI_SETEDGECOLUMN, static_cast<uintptr_t>(number("edgeColumn")), 0);
        // Parameters.cpp (edgeMultiColumnPos): lista de colunas separadas por espaço; mais de uma coluna vira EDGE_MULTILINE.
        e->send(SCI_MULTIEDGECLEARALL, 0, 0);
        if (edge == 1) {
            const QStringList columns = value("edgeMultiColumnPos").toString().split(QLatin1Char(' '), Qt::SkipEmptyParts);
            const intptr_t color = e->send(SCI_GETEDGECOLOUR, 0, 0);
            bool any = false;
            for (const QString& c : columns) {
                const int n = c.toInt();
                if (n > 0) { e->send(SCI_MULTIEDGEADDLINE, static_cast<uintptr_t>(n), color); any = true; }
            }
            if (any) e->send(SCI_SETEDGEMODE, EDGE_MULTILINE, 0);
        }
    }
    e->send(SCI_SETCARETPERIOD, static_cast<uintptr_t>(number("caretBlink")), 0);
    e->send(SCI_SETFONTLOCALE, 0, 0);
    e->send(SCI_SETFONTQUALITY, flag("smoothFont") ? SC_EFF_QUALITY_LCD_OPTIMIZED : SC_EFF_QUALITY_NON_ANTIALIASED, 0);
    e->send(SCI_SETENDATLASTLINE, flag("scrollBeyondLast") ? 0 : 1, 0);
    e->send(SCI_SETVIRTUALSPACEOPTIONS, SCVS_RECTANGULARSELECTION | (flag("virtualSpace") ? SCVS_USERACCESSIBLE : 0), 0);
    e->send(SCI_SETBACKSPACEUNINDENTS, flag("backspaceUnindents") ? 1 : 0, 0);
    e->send(SCI_SETWRAPINDENTMODE, static_cast<uintptr_t>(number("wrapIndentMode")), 0);
    const int line = number("currentLineIndicator");
    e->send(SCI_SETCARETLINEVISIBLE, line == 0 ? 0 : 1, 0);
    e->send(SCI_SETCARETLINEFRAME, line == 2 ? static_cast<uintptr_t>(number("currentLineFrameWidth")) : 0, 0);
    e->send(SCI_SETMULTIPLESELECTION, flag("multiEdit") ? 1 : 0, 0);
    e->send(SCI_SETADDITIONALSELECTIONTYPING, flag("columnSel2MultiEdit") ? 1 : 0, 0);
    e->send(SCI_SETMARGINLEFT, 0, number("paddingLeft"));
    e->send(SCI_SETMARGINRIGHT, 0, number("paddingRight"));
    // Margens: números de linha (0), marcadores (1) e dobras (2).
    if (!flag("lineNumbers")) e->send(SCI_SETMARGINWIDTHN, 0, 0);
    else updateLineNumberWidth(e);
    e->send(SCI_SETMARGINWIDTHN, 1, flag("bookmarkMargin") ? 16 : 0);
    const int fold = number("foldStyle");
    e->send(SCI_SETMARGINWIDTHN, 2, fold == 4 ? 0 : 16);
    struct Style { int open, closed; };
    static const Style styles[] = {{SC_MARK_MINUS, SC_MARK_PLUS}, {SC_MARK_ARROWDOWN, SC_MARK_ARROW},
                                   {SC_MARK_CIRCLEMINUS, SC_MARK_CIRCLEPLUS}, {SC_MARK_BOXMINUS, SC_MARK_BOXPLUS}};
    if (fold >= 0 && fold < 4) {
        e->send(SCI_MARKERDEFINE, SC_MARKNUM_FOLDEROPEN, styles[fold].open);
        e->send(SCI_MARKERDEFINE, SC_MARKNUM_FOLDER, styles[fold].closed);
        const bool tree = fold >= 2;  // as árvores usam linhas de ligação
        e->send(SCI_MARKERDEFINE, SC_MARKNUM_FOLDERSUB, tree ? SC_MARK_VLINE : SC_MARK_EMPTY);
        e->send(SCI_MARKERDEFINE, SC_MARKNUM_FOLDERTAIL, tree ? SC_MARK_LCORNER : SC_MARK_EMPTY);
        e->send(SCI_MARKERDEFINE, SC_MARKNUM_FOLDEREND, fold == 3 ? SC_MARK_BOXPLUSCONNECTED : fold == 2 ? SC_MARK_CIRCLEPLUSCONNECTED : styles[fold].closed);
        e->send(SCI_MARKERDEFINE, SC_MARKNUM_FOLDEROPENMID, fold == 3 ? SC_MARK_BOXMINUSCONNECTED : fold == 2 ? SC_MARK_CIRCLEMINUSCONNECTED : styles[fold].open);
        e->send(SCI_MARKERDEFINE, SC_MARKNUM_FOLDERMIDTAIL, tree ? SC_MARK_TCORNER : SC_MARK_EMPTY);
    }
    if (flag("wrapDefault") && e->send(SCI_GETLENGTH, 0, 0) == 0) e->send(SCI_SETWRAPMODE, SC_WRAP_WORD, 0);
    if (flag("deactivateWordWrap")) e->send(SCI_SETWRAPMODE, SC_WRAP_NONE, 0);
}

// Largura da margem de números: cabe os dígitos (dinâmica) ou fica fixa em 5 dígitos.
void MainWindow::updateLineNumberWidth(ScintillaEditBase* e) {
    if (!Prefs::flag("lineNumbers")) return;
    const int lines = static_cast<int>(e->send(SCI_GETLINECOUNT, 0, 0));
    int digits = Prefs::flag("lineNumberDynamicWidth") ? 1 : 5;
    for (int n = lines; n >= 10; n /= 10) ++digits;
    if (Prefs::flag("lineNumberDynamicWidth") && digits < 3) digits = 3;
    if (!Prefs::flag("lineNumberDynamicWidth") && digits < 5) digits = 5;
    const std::string sample(static_cast<size_t>(digits), '9');
    const intptr_t width = e->send(SCI_TEXTWIDTH, STYLE_LINENUMBER, reinterpret_cast<intptr_t>(sample.c_str())) + 8;
    if (e->send(SCI_GETMARGINWIDTHN, 0, 0) != width) e->send(SCI_SETMARGINWIDTHN, 0, width);
}

void MainWindow::applyWindowPreferences() {
    using namespace Prefs;
    menuBar()->setVisible(!flag("menuHidden"));
    // Parameters.cpp: hideMenuRightShortcuts (NPPM_INTERNAL_HIDEMENURIGHTSHORTCUTS tira ＋ ▼ ✕ da barra de menus).
    for (QAction* a : menuBar()->actions()) if (isMenuBarShortcut(a)) a->setVisible(!flag("hideMenuRightShortcuts"));
    statusBar()->setVisible(!flag("statusBarHidden"));
    tabs_->setMovable(!flag("tabLocked"));
    tabs_->tabBar()->setVisible(!flag("tabHidden") && !tabBarHiddenByCommand_);
    dblClickClose_ = flag("tabDblClose") || dblClickClose_;
    tabs_->setTabsClosable(flag("tabCloseButton"));
    if (WrapTabWidget* wt = dynamic_cast<WrapTabWidget*>(tabs_)) wt->wrapBar()->setMultiLine(flag("tabMultiline"));
    tabs_->setTabPosition(flag("tabVertical") ? QTabWidget::West : flag("tabBottom") ? QTabWidget::South : QTabWidget::North);
    QString sheet;
    if (flag("tabReduce")) sheet += "QTabBar::tab { padding: 2px 6px; }";
    if (flag("tabColoredBar")) {
        static const char* const colors[] = {"#f08000", "#8040c0", "#808000", "#2060d0", "#30a030", "#d03030"};
        const int c = number("tabBarColor");
        const QString color = c >= 0 && c < 6 ? QString::fromLatin1(colors[c]) : QApplication::palette().color(QPalette::Highlight).name();
        sheet += "QTabBar::tab:selected { border-top: 3px solid " + color + "; }";
    }
    if (flag("tabInactiveColor")) sheet += "QTabBar::tab:!selected { color: gray; }";
    tabs_->tabBar()->setStyleSheet(sheet);
    updateCloseButtons();
    if (toolBar_) {
        const int mode = number("toolbarTextMode");
        toolBar_->setToolButtonStyle(mode == 1 ? Qt::ToolButtonTextBesideIcon : mode == 2 ? Qt::ToolButtonTextUnderIcon : Qt::ToolButtonIconOnly);
    }
    for (int i = 0; i < tabs_->count(); ++i) {
        if (ScintillaEditBase* e = editorAt(i)) {
            applyEditorPreferences(e);
            updateTab(e);
        }
    }
}

// "Show buttons on inactive tabs" desligado: só a aba ativa mostra o botão de fechar.
void MainWindow::updateCloseButtons() {
    const bool all = Prefs::flag("buttonsOninactiveTabs");
    for (QTabWidget* t : {tabs_, subTabs_}) {
        if (!t) continue;
        for (int i = 0; i < t->count(); ++i) {
            for (QTabBar::ButtonPosition side : {QTabBar::RightSide, QTabBar::LeftSide}) {
                if (QWidget* b = t->tabBar()->tabButton(i, side)) b->setVisible(all || i == t->currentIndex());
            }
        }
    }
}

// Exibir > Mostrar símbolo: os dois estados valem para todas as abas (no Notepad++, para as duas vistas).
void MainWindow::setInvisibleCharsFlag(const char* key, bool on) {
    QSettings("Quill", "Quill").setValue(key, on);
    const QString acao = std::strcmp(key, "npcShow") == 0 ? QStringLiteral("viewNpcShow") : QStringLiteral("viewCcUniEolShow");
    for (QAction* a : findChildren<QAction*>(acao)) a->setChecked(on);
    for (int i = 0; i < tabs_->count(); ++i) {
        if (ScintillaEditBase* e = editorAt(i)) {
            applyEditorPreferences(e);
            e->update();
        }
    }
}
bool MainWindow::invisibleCharsFlag(const char* key, bool def) const { return QSettings("Quill", "Quill").value(key, def).toBool(); }

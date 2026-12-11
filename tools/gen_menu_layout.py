#!/usr/bin/env python3
"""Gera app/src/NppMenuLayout.inc: a estrutura de menus do Notepad++ (Notepad_plus.rc) com o caminho da ação
equivalente no Quill (lista de caminhos vinda de QUILL_DUMP_MENUS=1). Uso: gen_menu_layout.py <rc> <dump> <saida>"""
import re, sys, difflib

rc_path, dump_path, out_path = sys.argv[1:4]
norm = lambda t: re.sub(r'\s+', ' ', t.replace('&', '').replace('...', '').replace('…', '')).strip().lower()

# ---- árvore do rc
rc = open(rc_path, encoding='utf-8', errors='ignore').read().split('\n')
start = [k for k, l in enumerate(rc) if l.startswith('IDR_M30_MENU')][0]
tree = []  # (depth, kind, text, idm)
depth = 0
for l in rc[start + 1:]:
    l = l.strip()
    m = re.match(r'POPUP\s+"([^"]*)"', l)
    if m: tree.append((depth, 'P', m.group(1), '')); continue
    if l == 'BEGIN': depth += 1; continue
    if l == 'END':
        depth -= 1
        if depth <= 0: break
        continue
    if l.startswith('MENUITEM SEPARATOR'): tree.append((depth, 'S', '', '')); continue
    m = re.match(r'MENUITEM\s+"([^"]*)"\s*,\s*(\w+)', l)
    if m and m.group(1).strip(): tree.append((depth, 'I', m.group(1), m.group(2)))

quill = [l.split('\t')[0] for l in open(dump_path).read().split('\n') if l.strip() and '/' in l.split('\t')[0]]
quill = [p for p in quill if not p.startswith('File/Recent Files//') and not p.startswith('Plugins/')]
quill_set = set(quill)
quill_set.add('Plugins/Plugins Admin...')   # o menu Plugins fica fora do mapa por nome, mas o Administrador de plugins tem o IDM_SETTING_PLUGINADM (existe sempre; MainWindow::addPluginMenuItems)

O = {}  # idm -> caminho no Quill
def o(idm, path): O[idm] = path
# IDM_ sem item no menu do rc (o Notepad++ os monta em código) ou com outro nome no Quill: só para NPPM_MENUCOMMAND
EXTRA_IDM = {
 'IDM_VIEW_LINENUMBER':'View/Line Numbers','IDM_VIEW_SYMBOLMARGIN':'View/Symbol Margin','IDM_VIEW_FOLDERMARGIN':'View/Fold Margin',
 'IDM_VIEW_FOLDERMARGIN_SIMPLE':'View/Folder Margin: Simple','IDM_VIEW_FOLDERMARGIN_ARROW':'View/Folder Margin: Arrow',
 'IDM_VIEW_FOLDERMARGIN_CIRCLE':'View/Folder Margin: Circle','IDM_VIEW_FOLDERMARGIN_BOX':'View/Folder Margin: Box',
 'IDM_VIEW_CURLINE_HILITING':'View/Current Line Highlighting','IDM_VIEW_EDGENONE':'View/Edge Line: None','IDM_VIEW_FOLD':'View/Folding/Fold Current',
 'IDM_VIEW_UNFOLD':'View/Folding/Unfold Current','IDM_VIEW_DOCCHANGEMARGIN':'View/Document Change Margin','IDM_VIEW_LWDEF':'View/Default Wrapped Lines Indent',
 'IDM_VIEW_LWALIGN':'View/Align Wrapped Lines','IDM_VIEW_DRAWTABBAR_TOPBAR':'View/Tab Bar at Bottom','IDM_VIEW_DRAWTABBAR_CLOSEBOTTUN':'View/Tab Close Button',
 'IDM_VIEW_DRAWTABBAR_DBCLK2CLOSE':'View/Double-Click to Close Tab','IDM_VIEW_DRAWTABBAR_INACTIVETAB':'View/Dim Inactive Tabs',
 'IDM_VIEW_DRAWTABBAR_MULTILINE':'View/Multi-line Tab Bar','IDM_VIEW_DRAWTABBAR_VERTICAL':'View/Vertical Tab Bar','IDM_VIEW_REDUCETABBAR':'View/Reduce Tab Bar Width',
 'IDM_VIEW_LOCKTABBAR':'View/Lock Tab Bar','IDM_VIEW_REFRESHTABAR':'View/Refresh Tab Bar','IDM_VIEW_SWITCHTO_DOCLIST':'View/Switch to Document List',
 'IDM_VIEW_SWITCHTO_FILEBROWSER':'View/Switch to File Browser','IDM_VIEW_SWITCHTO_FUNC_LIST':'View/Switch to Function List',
 'IDM_VIEW_SWITCHTO_PROJECT_PANEL_1':'View/Switch to Project Panel 1','IDM_VIEW_SWITCHTO_PROJECT_PANEL_2':'View/Switch to Project Panel 2',
 'IDM_VIEW_SWITCHTO_PROJECT_PANEL_3':'View/Switch to Project Panel 3','IDM_VIEW_TOOLBAR_ENLARGE':'View/Enlarge Toolbar Icons',
 'IDM_VIEW_TOOLBAR_ENLARGE_SET2':'View/Enlarge Toolbar Icons (Set 2)','IDM_VIEW_TOOLBAR_REDUCE':'View/Reduce Toolbar Icons',
 'IDM_VIEW_TOOLBAR_STANDARD':'View/Standard Toolbar Icons','IDM_VIEW_TOOLBAR_HIDE':'View/Hide Toolbar',
 'IDM_WINDOW_COPY_NAME':'Window/Copy Current File Name','IDM_WINDOW_COPY_PATH':'Window/Copy Current File Path',
 'IDM_DOCLIST_COPYNAMES':'Window/Document List: Copy Selected Names','IDM_DOCLIST_COPYPATHS':'Window/Document List: Copy Selected Paths',
 'IDM_DOCLIST_FILESCLOSEOTHERS':'Window/Document List: Close Others','IDM_DOCLIST_FILESCLOSE':'Window/Document List: Close',
 'IDM_EDIT_COPY_LINK':'Edit/Copy Link','IDM_EDIT_TRANSPOSE_LINE':'Edit/Transpose Line','IDM_FILE_RESTORELASTCLOSEDFILE':'File/Restore Last Closed File',
 'IDM_OPEN_ALL_RECENT_FILE':'File/Recent Files/Open All Recent Files','IDM_CLEAN_RECENT_FILE_LIST':'File/Recent Files/Clear Recent Files','IDM_PINTAB':'File/Pin Tab',
 'IDM_SEARCH_MARKEDTOCLIP':'Search/Copy Marked Text (Find Mark Style) to Clipboard','IDM_SETTING_PLUGINADM':'Plugins/Plugins Admin...',
 'IDM_SETTING_SHORTCUT_MAPPER_MACRO':'Settings/Shortcut Mapper (Macros)...','IDM_SETTING_SHORTCUT_MAPPER_RUN':'Settings/Shortcut Mapper (Run Commands)...',
 'IDM_SETTING_TRAYICON':'Settings/System Tray Icon','IDM_SETTING_REMEMBER_LAST_SESSION':'Settings/Remember Last Session',
 'IDM_ONLINESUPPORT':'Help/Online Support','IDM_WIKIFAQ':'Help/Wiki / FAQ','IDM_LANG_UDLCOLLECTION_PROJECT_SITE':'Language/User Defined Language Collection Site',
 'IDM_FORMAT_ISO_8859_10':'Format/Encode in/ISO 8859/ISO 8859-10','IDM_FORMAT_ISO_8859_11':'Format/Encode in/ISO 8859/ISO 8859-11','IDM_FORMAT_ISO_8859_16':'Format/Encode in/ISO 8859/ISO 8859-16',
}
# Arquivo
o('IDM_FILE_OPEN_FOLDER', 'File/Open Containing Folder'); o('IDM_FILE_OPEN_CMD', 'File/Open Command Prompt Here')
o('IDM_FILE_OPEN_POWERSHELL', 'File/Open PowerShell Here'); o('IDM_FILE_CONTAININGFOLDERASWORKSPACE', 'File/Containing Folder as Workspace')
o('IDM_FILE_CLOSEALL_BUT_CURRENT', 'File/Close All But Current'); o('IDM_FILE_CLOSEALL_BUT_PINNED', 'File/Close All But Pinned')
o('IDM_FILE_DELETE', 'File/Delete (Move to Trash)'); o('IDM_FILE_LOADSESSION', 'File/Load Session...'); o('IDM_FILE_SAVESESSION', 'File/Save Session As...')
o('IDM_FILE_EXIT', 'File/Quit'); o('IDM_FILE_OPEN_DEFAULT_VIEWER', 'File/Open in Default Viewer'); o('IDM_FILE_OPENFOLDERASWORKSPACE', 'File/Open Folder as Workspace')
o('IDM_FILE_RELOAD', 'File/Reload from Disk'); o('IDM_FILE_CLOSEALL_TOLEFT', 'File/Close All to the Left'); o('IDM_FILE_CLOSEALL_TORIGHT', 'File/Close All to the Right')
o('IDM_FILE_CLOSEALL_UNCHANGED', 'File/Close All Unchanged')
# Editar
o('IDM_EDIT_BEGINENDSELECT', 'Edit/Begin/End Select'); o('IDM_EDIT_BEGINENDSELECT_COLUMNMODE', 'Edit/Begin/End Select in Column Mode')
o('IDM_EDIT_INSERT_DATETIME_SHORT', 'Edit/Insert Date Time/Short Format'); o('IDM_EDIT_INSERT_DATETIME_LONG', 'Edit/Insert Date Time/Long Format')
o('IDM_EDIT_INSERT_DATETIME_CUSTOMIZED', 'Edit/Insert Date Time Customized...')
o('IDM_EDIT_FULLPATHTOCLIP', 'Edit/Copy to Clipboard/Current Full File Path'); o('IDM_EDIT_FILENAMETOCLIP', 'Edit/Copy to Clipboard/Current Filename')
o('IDM_EDIT_CURRENTDIRTOCLIP', 'Edit/Copy to Clipboard/Current Dir. Path'); o('IDM_EDIT_COPY_ALL_NAMES', 'Edit/Copy All File Names'); o('IDM_EDIT_COPY_ALL_PATHS', 'Edit/Copy All File Paths')
o('IDM_EDIT_INS_TAB', 'Edit/Indent/Increase Indent'); o('IDM_EDIT_RMV_TAB', 'Edit/Indent/Decrease Indent')
o('IDM_EDIT_UPPERCASE', 'Edit/Convert Case To/UPPERCASE'); o('IDM_EDIT_LOWERCASE', 'Edit/Convert Case To/lowercase')
o('IDM_EDIT_PROPERCASE_FORCE', 'Edit/Convert Case To/Proper Case (force)'); o('IDM_EDIT_PROPERCASE_BLEND', 'Edit/Convert Case To/Proper Case (blend)')
o('IDM_EDIT_SENTENCECASE_FORCE', 'Edit/Convert Case To/Sentence case (force)'); o('IDM_EDIT_SENTENCECASE_BLEND', 'Edit/Convert Case To/Sentence case (blend)')
o('IDM_EDIT_INVERTCASE', 'Edit/Convert Case To/Invert Case'); o('IDM_EDIT_RANDOMCASE', 'Edit/Convert Case To/Random Case')
o('IDM_EDIT_DUP_LINE', 'Edit/Line Operations/Duplicate Current Line'); o('IDM_EDIT_REMOVE_ANY_DUP_LINES', 'Edit/Duplicate Lines/Remove Duplicate Lines')
o('IDM_EDIT_REMOVE_CONSECUTIVE_DUP_LINES', 'Edit/Duplicate Lines/Remove Consecutive Duplicate Lines'); o('IDM_EDIT_SPLIT_LINES', 'Edit/Split Lines')
o('IDM_EDIT_JOIN_LINES', 'Edit/Line Operations/Join Lines'); o('IDM_EDIT_LINE_UP', 'Edit/Line Operations/Move Line Up'); o('IDM_EDIT_LINE_DOWN', 'Edit/Line Operations/Move Line Down')
o('IDM_EDIT_BLANKLINEABOVECURRENT', 'Edit/Blank Line Above Current'); o('IDM_EDIT_BLANKLINEBELOWCURRENT', 'Edit/Blank Line Below Current')
o('IDM_EDIT_REMOVEEMPTYLINES', 'Edit/Blank Operations/Remove Empty Lines'); o('IDM_EDIT_REMOVEEMPTYLINESWITHBLANK', 'Edit/Blank Operations/Remove Empty Lines (Containing Blank)')
o('IDM_EDIT_LINE_REVERSE', 'Edit/Sort Lines/Reverse Order'); o('IDM_EDIT_RANDOMIZELINES', 'Edit/Sort Lines/Randomly')
sorts = {'LEXICO': 'Lexicographic', 'LEXICASE': 'Case Insensitive', 'LOCALE': 'Locale', 'INTEGER': 'Integer', 'DECIMALCOMMA': 'Decimal Comma', 'DECIMALDOT': 'Decimal Dot', 'LENGTH': 'Length'}
SORT_FAMILY = [('Lexicographically Ascending', 'Lexicographic Ascending'), ('Lex. Ascending Ignoring Case', 'Case Insensitive Ascending'),
               ('In Locale Order Ascending', 'Locale Ascending'), ('As Integers Ascending', 'Integer Ascending'),
               ('As Decimals (Comma) Ascending', 'Decimal Comma Ascending'), ('As Decimals (Dot) Ascending', 'Decimal Dot Ascending'),
               ('By Length Ascending', 'Length Ascending'), ('Lexicographically Descending', 'Lexicographic Descending'),
               ('Lex. Descending Ignoring Case', 'Case Insensitive Descending'), ('In Locale Order Descending', 'Locale Descending'),
               ('As Integers Descending', 'Integer Descending'), ('As Decimals (Comma) Descending', 'Decimal Comma Descending'),
               ('As Decimals (Dot) Descending', 'Decimal Dot Descending'), ('By Length Descending', 'Length Descending')]
BY_TEXT = {}  # (norm de texto, norm do menu pai) -> caminho
for a, b in SORT_FAMILY: BY_TEXT[('sort lines ' + a.lower(), 'line operations')] = 'Edit/Sort Lines/' + b
BY_TEXT.update({
 ('word completion', 'auto-completion'): 'Edit/Autocomplete Word',
 ('windows (cr lf)', 'eol conversion'): 'Format/Line Ending/Windows (CR LF)', ('unix (lf)', 'eol conversion'): 'Format/Line Ending/Unix (LF)',
 ('macintosh (cr)', 'eol conversion'): 'Format/Line Ending/Macintosh (CR)',
 ('trim leading and trailing space', 'blank operations'): 'Edit/Blank Operations/Trim Both', ('trim trailing space', 'blank operations'): 'Edit/Blank Operations/Trim Trailing Space',
 ('trim leading space', 'blank operations'): 'Edit/Blank Operations/Trim Leading Space', ('eol to space', 'blank operations'): 'Edit/EOL to Space',
 ('tab to space', 'blank operations'): 'Edit/Line Ending and Tab Conversion/TAB to Space', ('space to tab (all)', 'blank operations'): 'Edit/Line Ending and Tab Conversion/Space to TAB (All)',
 ('space to tab (leading)', 'blank operations'): 'Edit/Line Ending and Tab Conversion/Leading Space to TAB',
 ('paste html content', 'paste special'): 'Edit/Paste HTML Content', ('paste rtf content', 'paste special'): 'Edit/Paste RTF Content',
 ('copy binary content', 'paste special'): 'Edit/Copy Binary', ('cut binary content', 'paste special'): 'Edit/Cut Binary', ('paste binary content', 'paste special'): 'Edit/Paste Binary',
 ('open file', 'on selection'): 'Edit/Open Selected File to Edit', ('open containing folder in explorer', 'on selection'): "Edit/Open Selected File's Folder",
 ('search on internet', 'on selection'): 'Edit/Search on Internet', ('change search engine', 'on selection'): 'Edit/Change Search Engine...',
 ('ignore case whole word', 'multi-select all'): 'Edit/Multi-Select/Multi-Select All', ('match case only', 'multi-select all'): 'Edit/Multi-Select/Multi-Select All (Match Case)',
 ('match whole word only', 'multi-select all'): 'Edit/Multi-Select/Multi-Select All (Whole Word)', ('match case whole word', 'multi-select all'): 'Edit/Multi-Select/Multi-Select All (Match Case, Whole Word)',
 ('ignore case whole word', 'multi-select next'): 'Edit/Multi-Select/Multi-Select Next', ('match case only', 'multi-select next'): 'Edit/Multi-Select/Multi-Select Next (Match Case)',
 ('match whole word only', 'multi-select next'): 'Edit/Multi-Select/Multi-Select Next (Whole Word)', ('match case whole word', 'multi-select next'): 'Edit/Multi-Select/Multi-Select Next (Match Case, Whole Word)',
 ('undo the latest added multi-select', 'edit'): 'Edit/Multi-Select/Multi-Select Undo', ('skip current go to next multi-select', 'edit'): 'Edit/Multi-Select/Multi-Select Skip',
 ('column mode', 'edit'): 'Edit/Column Mode Tip...', ('character panel', 'edit'): 'View/ANSI Characters', ('clipboard history', 'edit'): 'View/Clipboard History',
 ('read-only on current document', 'read-only in notepad++'): 'Edit/Read-Only', ('read-only for all documents', 'read-only in notepad++'): 'Edit/Set All Documents Read-Only',
 ('clear read-only for all documents', 'read-only in notepad++'): 'Edit/Clear All Documents Read-Only', ('read-only attribute in windows', 'edit'): 'Edit/System Read-Only Toggle',
 ('text direction rtl', 'view'): 'Edit/Right to Left', ('text direction ltr', 'view'): 'Edit/Left to Right',
 ('find (volatile) next', 'search'): 'Search/Volatile Find Next', ('find (volatile) previous', 'search'): 'Search/Volatile Find Previous',
 ('search results window', 'search'): 'Search/Focus on Found Results', ('next search result', 'search'): 'Search/Go to Next Found', ('previous search result', 'search'): 'Search/Go to Previous Found',
 ('go to next change', 'change history'): 'Search/Change History/Next Change', ('go to previous change', 'change history'): 'Search/Change History/Previous Change',
 ('paste to (replace) bookmarked lines', 'bookmark'): 'Search/Paste to Marked Lines', ('remove bookmarked lines', 'bookmark'): 'Search/Delete Bookmarked Lines',
 ('remove non-bookmarked lines', 'bookmark'): 'Search/Delete Unmarked Lines',
 ('toggle full screen mode', 'view'): 'View/Full Screen Toggle', ('post-it', 'view'): 'View/Post-It Mode',
 ('firefox', 'view current file in'): 'File/View Current File in/Firefox', ('chrome', 'view current file in'): 'File/View Current File in/Chrome',
 ('edge', 'view current file in'): 'File/View Current File in/Edge', ('ie', 'view current file in'): 'File/View Current File in/Default Browser',
 ('zoom in (ctrl+mouse wheel up)', 'zoom'): 'View/Zoom In', ('zoom out (ctrl+mouse wheel down)', 'zoom'): 'View/Zoom Out', ('synchronize across views', 'zoom'): 'View/Synchronize Zoom',
 ('show indent guide', 'show symbol'): 'View/Indent Guide', ('show wrap symbol', 'show symbol'): 'View/Wrap Symbol',
 ('hide lines', 'view'): 'View/Hide Selected Lines', ('fold current level', 'view'): 'View/Folding/Fold Current', ('unfold current level', 'view'): 'View/Folding/Unfold Current',
 ('first tab', 'tab'): 'View/Switch to First Tab', ('last tab', 'tab'): 'View/Switch to Last Tab', ('move to start', 'tab'): 'View/Move to First Tab',
 ('convert to ansi', 'encoding'): 'Format/Convert to/ANSI', ('convert to utf-8', 'encoding'): 'Format/Convert to/UTF-8',
 ('convert to utf-8-bom', 'encoding'): 'Format/Convert to/UTF-8 BOM', ('convert to utf-16 be bom', 'encoding'): 'Format/Convert to/UTF-16 BE BOM',
 ('convert to utf-16 le bom', 'encoding'): 'Format/Convert to/UTF-16 LE BOM',
 ('ansi', 'encoding'): 'Format/Encode in/Unicode and ANSI/ANSI', ('utf-8', 'encoding'): 'Format/Encode in/Unicode and ANSI/UTF-8', ('utf-8-bom', 'encoding'): 'Format/Encode in/Unicode and ANSI/UTF-8 BOM',
 ('utf-16 be bom', 'encoding'): 'Format/Encode in/Unicode and ANSI/UTF-16 BE BOM', ('utf-16 le bom', 'encoding'): 'Format/Encode in/Unicode and ANSI/UTF-16 LE BOM',
 ('import plugin(s)', 'import'): 'Settings/Import Plugin...',
 ('notepad++ home', '?'): 'Help/Plugins Home', ('notepad++ project page', '?'): 'Help/Quill Project Page', ('notepad++ online user manual', '?'): 'Help/Help',
 ('notepad++ community (forum)', '?'): 'Help/Community Forum', ('update notepad++', '?'): 'Help/Check for Updates...', ('about notepad++', '?'): 'Help/About Quill',
 ('summary', 'view'): 'View/Summary...',
 ('function parameters hint', 'auto-completion'): 'Edit/Function Parameters Hint', ('function parameters previous hint', 'auto-completion'): 'Edit/Function Parameters Previous Hint',
 ('function parameters next hint', 'auto-completion'): 'Edit/Function Parameters Next Hint', ('path completion', 'auto-completion'): 'Edit/Path Completion',
 ('print now', 'file'): 'File/Print Now', ('move to end', 'tab'): 'View/Move Tab to End',
 ('reverse line order', 'line operations'): 'Edit/Sort Lines/Reverse Order', ('randomize line order', 'line operations'): 'Edit/Sort Lines/Randomly',
 ('function completion', 'auto-completion'): 'Edit/Function Completion', ('trim both and eol to space', 'blank operations'): 'Edit/Trim All Spaces',
 ('redact selection \u2588 (shift: \u25cf)', 'on selection'): 'Edit/Redact Selection',
 ('find mark style', 'jump up'): 'Search/Go to Previous Mark (Default)', ('find mark style', 'jump down'): 'Search/Go to Next Mark (Default)',
 ('folder as workspace', 'view'): 'View/File Browser',
 ('macintosh', 'cyrillic'): 'Format/Encode in/Asian and Cyrillic/x-mac-cyrillic', ('big5 (traditional)', 'chinese'): 'Format/Encode in/Asian and Cyrillic/Big5',
 ('gb2312 (simplified)', 'chinese'): 'Format/Encode in/Asian and Cyrillic/GB2312', ('shift-jis', 'japanese'): 'Format/Encode in/Asian and Cyrillic/Shift_JIS',
 ('windows 949', 'korean'): 'Format/Encode in/Asian and Cyrillic/Windows-949', ('oem 861 : icelandic', 'north european'): 'Format/Encode in/OEM (DOS)/OEM 861',
 ('oem 865 : nordic', 'north european'): 'Format/Encode in/OEM (DOS)/OEM 865', ('oem 860 : portuguese', 'western european'): 'Format/Encode in/OEM (DOS)/OEM 860',
 ('oem 863 : french', 'western european'): 'Format/Encode in/OEM (DOS)/OEM 863', ('oem-us : cp437', 'western european'): 'Format/Encode in/OEM (DOS)/OEM 437',
})
# famílias por ordinal
ORD = {'1st': 1, '2nd': 2, '3rd': 3, '4th': 4, '5th': 5}
def family(parent, text):
    t = norm(text)
    n = ORD.get(t.replace('using ', '').replace('clear ', '').replace(' style', '').strip())
    if parent == 'style all occurrences of token' and n: return 'Search/Mark All/Style %d' % n
    if parent == 'style one token' and n: return 'Search/Mark Word with Style %d' % n
    if parent == 'clear style' and n: return 'Search/Unmark All/Style %d' % n
    if parent == 'clear style' and t == 'clear all styles': return 'Search/Clear All Marks'
    if parent == 'jump up' and n: return 'Search/Go to Previous Mark Style %d' % n
    if parent == 'jump down' and n: return 'Search/Go to Next Mark Style %d' % n
    if parent == 'copy styled text' and n: return 'Search/Copy Style %d Text to Clipboard' % n
    if parent == 'copy styled text' and t == 'all styles': return 'Search/Copy All Styles Text to Clipboard'
    if parent == 'copy styled text' and t == 'find mark style': return 'Search/Copy Marked Text (Find Mark Style) to Clipboard'
    # atalhos da direita da barra de menus (fim do IDR_M30_MENU): "＋" é IDM_FILE_NEW e "✕" é IDM_FILE_CLOSE
    if parent == '' and t == '\uff0b': return 'File/New'
    if parent == '' and t == '\u2715': return 'File/Close'
    if parent == 'tab' and t.endswith(' tab') and ORD.get(t[:-4]): n2 = ORD[t[:-4]]; return 'View/Switch to Tab %d' % n2
    if parent == 'tab' and t in ('6th tab','7th tab','8th tab'): return 'View/Switch to Tab %s' % t[0]
    if parent == 'tab' and t == '9th tab': return 'View/Switch to Tab 9'
    if parent == 'tab' and n: return 'View/Switch to Tab %d' % n if n <= 8 else None
    if parent == 'tab' and t.startswith('apply color '): return 'View/Tab Colour/Colour %s' % t[-1]
    if parent == 'fold level' and t.isdigit(): return 'View/Folding/Fold Level %s' % t
    if parent == 'unfold level' and t.isdigit(): return 'View/Folding/Unfold Level %s' % t
    for h in ('md5', 'sha-1', 'sha-256', 'sha-512'):
        if parent == h:
            base = h.upper()
            if t == 'generate': return 'Tools/%s Generate' % base
            if t == 'generate from files': return 'Tools/%s Generate from File' % base
            if t.startswith('generate from selection'): return 'Tools/%s Generate into Clipboard' % base
    return None

def match(path_stack, kind_text, idm):
    parent = norm(path_stack[-1]) if path_stack else ''
    if idm in O: return O[idm]
    f = family(parent, kind_text)
    if f: return f if f in quill_set else None
    k = (norm(kind_text), parent)
    if k in BY_TEXT: return BY_TEXT[k] if BY_TEXT[k] in quill_set else None
    # exato no mesmo caminho lógico, depois aproximado com limite alto
    best, bp = 0, None
    for p in quill:
        last = p.split('/')[-1]
        sc = difflib.SequenceMatcher(None, norm(kind_text), norm(last)).ratio()
        if len(p.split('/')) > 2 and parent == norm(p.split('/')[-2]): sc += 0.1
        if sc > best: best, bp = sc, p
    return bp if best >= 0.92 else None

TOP_SKIP = {'language', 'plugins', 'window'}
lines = []; unmatched = []; used = set(); IDM_ACTIONS = []
stack = []
skip_top = False
for d, kind, text, idm in tree:
    if kind == 'P':
        stack = stack[:d - 1] + [text]
        if d == 1: skip_top = norm(text) in TOP_SKIP
        if skip_top: continue
        lines.append((d, 'P', text, ''))
    elif kind == 'S':
        if not skip_top: lines.append((d, 'S', '', ''))
    else:
        if skip_top:  # menus de montagem própria: só para o mapa IDM_ -> ação
            p = match(stack[:d - 1], text, idm)
            if p: IDM_ACTIONS.append((idm, p))
            continue
        p = match(stack[:d - 1], text, idm)
        if p is None: unmatched.append('/'.join(norm(x) for x in stack[:d - 1]) + ' | ' + text + ' [' + idm + ']'); continue
        used.add(p)
        IDM_ACTIONS.append((idm, p))
        if text.replace('&', '') == 'IE': text = '&Default Browser'  # sem Internet Explorer no Linux: o navegador padrão
        lines.append((d, 'I', text, p))

def esc(s): return s.replace('\\', '\\\\').replace('"', '\\"')
with open(out_path, 'w') as f:
    f.write('// Gerado por tools/gen_menu_layout.py a partir do Notepad_plus.rc. Não editar à mão.\n')
    f.write('// { profundidade, tipo (P submenu, I item, S separador), texto do Notepad++, caminho da ação no Quill }\n')
    for d, k, t, p in lines:
        f.write('{%d, \'%s\', "%s", "%s"},\n' % (d, k, esc(t), esc(p)))
sys.stderr.write('itens ligados: %d; sem equivalente: %d; ações do Quill usadas: %d de %d\n' % (sum(1 for l in lines if l[1] == 'I'), len(unmatched), len(used), len(quill)))
open(out_path + '.unmatched.txt', 'w').write('\n'.join(unmatched))
# IDM_ -> caminho da ação, para NPPM_MENUCOMMAND (só os IDM que o menuCmdID.h do SDK define)
import os
header = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'sdk', 'include', 'menuCmdID.h')
defined = set(re.findall(r'^\s*#define\s+(IDM_\w+)', open(header).read(), re.M)) if os.path.exists(header) else set()
for idm, path in EXTRA_IDM.items():
    if path in quill_set and idm in defined and idm not in dict(IDM_ACTIONS): IDM_ACTIONS.append((idm, path))
with open(os.path.splitext(out_path)[0] + 'Commands.inc', 'w') as f:
    f.write('// Gerado por tools/gen_menu_layout.py: comando do Notepad++ (IDM_) -> caminho da ação no Quill.\n')
    seen = set()
    for idm, path in IDM_ACTIONS:
        # IDM_DROPLIST_LIST é o item "Recent Window" desligado do menu "▼", trocado pela lista dos documentos
        # (WindowsDlg.cpp, WindowsMenu::initPopupMenu); não é comando (nenhum case em NppCommands.cpp), como em depara.py.
        if idm in defined and idm not in seen and idm != 'IDM_DROPLIST_LIST':
            seen.add(idm)
            f.write('{%s, "%s"},\n' % (idm, esc(path)))

// Host de plugins do Quill: atende as mensagens NPPM_ que os plugins enviam com SendMessage.
// Só as mensagens listadas em docs/PARITY.md (seção 12a) são tratadas.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include <QApplication>
#include <QColor>
#include <QPalette>
#include <QCoreApplication>
#include <QFile>
#include <QLocale>
#include <QSettings>
#include <algorithm>
#include <QXmlStreamReader>
#include <QFileInfo>
#include <QDir>
#include <QMessageBox>
#include <cstdlib>
#include <cstring>

#include <string>

#include "Paths.h"
#include "ILexer.h"
#include "Lexilla.h"
#include "MainWindow.h"
#include <array>
#include "ScintillaEditBase.h"
#include <QAction>
#include <QKeySequence>
#include "PluginInterface.h"
#include "menuCmdID.h"
#include "QuillDocking.h"
#include "QuillPluginKit.h"

namespace {

// Próximos números livres para os plugins. Menus começam longe dos IDs do Quill; marcadores 0 e 1
// e indicadores 8 a 14 são do editor, então os plugins recebem a partir de 2 e de 15.
int g_nextCmdId = 40000;
int g_nextMarker = 2;
int g_nextIndicator = 16;  // 15 é dos endereços clicáveis (FindOps::kUrlIndicator)

// Reserva `n` números consecutivos a partir de `next`. Devolve FALSE se não couberem até `limit`.
LRESULT allocateRange(LPARAM out, WPARAM n, int& next, int limit) {
    if (out == 0 || n == 0 || next + static_cast<int>(n) > limit) return FALSE;
    *reinterpret_cast<int*>(out) = next;
    next += static_cast<int>(n);
    return TRUE;
}

// Copia um texto UTF-8 para um buffer wchar_t do plugin, respeitando o tamanho informado.
LRESULT copyToPlugin(const std::string& text, WPARAM capacity, LPARAM buffer) {
    if (buffer == 0) return 0;
    const std::wstring wide = quill::utf8_to_wide(text);
    wchar_t* dst = reinterpret_cast<wchar_t*>(buffer);
    const size_t cap = capacity > 0 ? static_cast<size_t>(capacity) : wide.size() + 1;
    return static_cast<LRESULT>(quill::copy_wide(dst, cap, wide));
}

// Como copyToPlugin, mas devolve TRUE/FALSE: falha se o buffer for nulo ou pequeno demais.
LRESULT copyBool(const std::string& text, WPARAM capacity, LPARAM buffer) {
    if (buffer == 0 || quill::utf8_to_wide(text).size() + 1 > static_cast<size_t>(capacity)) return FALSE;
    copyToPlugin(text, capacity, buffer);
    return TRUE;
}

// ID do buffer no Quill é o índice da aba. Devolve -1 se o buffer não existir.
int bufferIndex(MainWindow* w, WPARAM bufferId) {
    return bufferId < static_cast<WPARAM>(w->documentCount()) ? static_cast<int>(bufferId) : -1;
}

// UniMode de NPPM_GETBUFFERENCODING: 0 ANSI, 1 UTF-8 com BOM, 2 UTF-16BE com BOM, 3 UTF-16LE com BOM,
// 4 UTF-8 sem BOM, 6 UTF-16BE sem BOM, 7 UTF-16LE sem BOM.
int unimodeFor(const TextFile& f) {
    if (f.encoding == "UTF-8") return f.bom ? 1 : 4;
    if (f.encoding == "UTF-16BE") return f.bom ? 2 : 6;
    if (f.encoding == "UTF-16LE") return f.bom ? 3 : 7;
    return 0;  // ANSI: qualquer codificação de byte único do menu Formatar
}

// Inverso de unimodeFor. UniMode 5 (uni7Bit) não é gravado pelo Quill.
bool encodingFromUnimode(int mode, std::string& iconvName, bool& bom) {
    switch (mode) {
        case 0: iconvName = "WINDOWS-1252"; bom = false; return true;
        case 1: iconvName = "UTF-8"; bom = true; return true;
        case 2: iconvName = "UTF-16BE"; bom = true; return true;
        case 3: iconvName = "UTF-16LE"; bom = true; return true;
        case 4: iconvName = "UTF-8"; bom = false; return true;
        case 6: iconvName = "UTF-16BE"; bom = false; return true;
        case 7: iconvName = "UTF-16LE"; bom = false; return true;
        default: return false;
    }
}

// Arquivos de uma sessão do Notepad++ (XML, elementos File). valid diz se o arquivo é XML lido sem erro.
int sessionFileCount(const QString& path, bool& valid) {
    valid = false;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return 0;
    QXmlStreamReader reader(&file);
    int count = 0;
    while (!reader.atEnd()) {
        reader.readNext();
        if (reader.isStartElement() && reader.name().toString() == QLatin1String("File")) ++count;
    }
    valid = !reader.hasError();
    return valid ? count : 0;
}

// Tipos de linguagem (LangType) que o Quill conhece: nome e descrição do Notepad++, o rótulo que o Quill
// mostra (o mesmo de Languages.cpp) e o lexer do Lexilla ("null": sem lexer).
struct LangEntry {
    int type;
    const char* name;
    const char* desc;
    const char* label;
    const char* lexer;
};

// Java, C# e JavaScript usam o lexer do C++: o rótulo diferencia. Sem rótulo conhecido, o lexer decide,
// e o primeiro da lista vence (C++ antes de C, props antes de INI).
const LangEntry kLangEntries[] = {
    {L_TEXT, "normal", "Normal text file", "", "null"},
    {L_CPP, "cpp", "C++ source file", "C++", "cpp"},
    {L_C, "c", "C source file", "C", "cpp"},
    {L_CS, "cs", "C# source file", "C#", "cpp"},
    {L_JAVA, "java", "Java source file", "Java", "cpp"},
    {L_HTML, "html", "Hyper Text Markup Language file", "HTML", "hypertext"},
    {L_XML, "xml", "eXtensible Markup Language file", "XML", "xml"},
    {L_MAKEFILE, "makefile", "Makefile", "Makefile", "makefile"},
    {L_BATCH, "batch", "Batch file", "Batch", "batch"},
    {L_PROPS, "props", "Properties file", "Properties", "props"},
    {L_INI, "ini", "MS ini file", "INI", "props"},
    {L_SQL, "sql", "Structured Query Language file", "SQL", "sql"},
    {L_VB, "vb", "Visual Basic file", "Visual Basic", "vb"},
    {L_JAVASCRIPT, "javascript", "JavaScript file", "JavaScript", "cpp"},
    {L_CSS, "css", "Cascade Style Sheets File", "CSS", "css"},
    {L_PERL, "perl", "Perl source file", "Perl", "perl"},
    {L_PYTHON, "python", "Python file", "Python", "python"},
    {L_LUA, "lua", "Lua source file", "Lua", "lua"},
    {L_BASH, "bash", "Bourne Again shell", "Bash", "bash"},
    {L_RUBY, "ruby", "Ruby file", "Ruby", "ruby"},
    {L_YAML, "yaml", "YAML Ain't Markup Language", "YAML", "yaml"},
    {L_JSON, "json", "JSON file", "JSON", "json"},
    {L_CMAKE, "cmake", "CMake file", "CMake", "cmake"},
};

const LangEntry* langEntry(int type) {
    for (const LangEntry& entry : kLangEntries) {
        if (entry.type == type) return &entry;
    }
    return nullptr;
}

// Tipo do documento: pelo rótulo que o Quill mostra; sem rótulo conhecido, pelo lexer.
int langTypeOf(const std::string& label, const std::string& lexer) {
    for (const LangEntry& entry : kLangEntries) {
        if (label == entry.label) return entry.type;
    }
    for (const LangEntry& entry : kLangEntries) {
        if (lexer == entry.lexer) return entry.type;
    }
    return L_TEXT;
}

// Nome ou descrição do tipo, copiados para o buffer (se houver). Devolve o tamanho; 0 se o tipo não é conhecido.
LRESULT langTypeText(int type, bool description, LPARAM buffer) {
    const LangEntry* entry = langEntry(type);
    if (!entry) return 0;
    const char* text = description ? entry->desc : entry->name;
    const size_t length = std::strlen(text);
    if (buffer) std::memcpy(reinterpret_cast<char*>(buffer), text, length + 1);
    return static_cast<LRESULT>(length);
}

// Código de tecla do Windows (VK_*) do ShortcutKey do SDK; 0 quando a tecla não tem equivalente.
UCHAR virtualKeyOf(int key) {
    if (key >= Qt::Key_A && key <= Qt::Key_Z) return static_cast<UCHAR>('A' + (key - Qt::Key_A));
    if (key >= Qt::Key_0 && key <= Qt::Key_9) return static_cast<UCHAR>('0' + (key - Qt::Key_0));
    if (key >= Qt::Key_F1 && key <= Qt::Key_F12) return static_cast<UCHAR>(0x70 + (key - Qt::Key_F1));
    switch (key) {
        case Qt::Key_Backspace: return 0x08;
        case Qt::Key_Tab: return 0x09;
        case Qt::Key_Return:
        case Qt::Key_Enter: return 0x0D;
        case Qt::Key_Escape: return 0x1B;
        case Qt::Key_Space: return 0x20;
        case Qt::Key_PageUp: return 0x21;
        case Qt::Key_PageDown: return 0x22;
        case Qt::Key_End: return 0x23;
        case Qt::Key_Home: return 0x24;
        case Qt::Key_Left: return 0x25;
        case Qt::Key_Up: return 0x26;
        case Qt::Key_Right: return 0x27;
        case Qt::Key_Down: return 0x28;
        case Qt::Key_Insert: return 0x2D;
        case Qt::Key_Delete: return 0x2E;
        default: return 0;
    }
}

}  // namespace

static LRESULT noThemeTexture(HWND, UINT) { return 0; }

extern "C" QUILL_EXPORT LRESULT quill_host_send_message(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    MainWindow* w = MainWindow::hostInstance();
    if (!w) return 0;
    // Mensagens SCI_ vão para a vista (handle 1 ou 2) ou para um controle criado pelo plugin.
    if (w->isScintillaHandle(hwnd)) return w->sendToScintilla(hwnd, message, wParam, lParam);
    const int current = w->activeIndex();

    switch (message) {
        case NPPM_GETCURRENTSCINTILLA:
            if (lParam) *reinterpret_cast<int*>(lParam) = 0;  // visão principal
            return TRUE;
        case NPPM_GETFULLCURRENTPATH:
            return copyToPlugin(w->documentPathAt(current), wParam, lParam);
        case NPPM_GETFILENAME:
            return copyToPlugin(w->documentNameAt(current), wParam, lParam);
        case NPPM_GETCURRENTDIRECTORY:
            return copyToPlugin(w->documentDirectoryAt(current), wParam, lParam);
        case NPPM_GETNBOPENFILES:
            return w->documentCount();
        case NPPM_GETCURRENTDOCINDEX:
            if (lParam) *reinterpret_cast<int*>(lParam) = current;
            return current;
        case NPPM_ACTIVATEDOC:
            return w->activateIndex(static_cast<int>(lParam)) ? TRUE : FALSE;
        case NPPM_SAVECURRENTFILE:
            return w->saveDocumentAt(current) ? TRUE : FALSE;
        case NPPM_SAVEALLFILES: {
            bool all = true;
            for (int i = 0; i < w->documentCount(); ++i) all = w->saveDocumentAt(i) && all;
            return all ? TRUE : FALSE;
        }
        case NPPM_HIDESTATUSBAR:
            w->setStatusBarHidden(wParam != 0);
            return TRUE;
        case NPPM_ISSTATUSBARHIDDEN:
            return w->isStatusBarHidden() ? TRUE : FALSE;
        case NPPM_SETSTATUSBAR:
            if (lParam) w->setStatusMessage(QString::fromStdWString(reinterpret_cast<const wchar_t*>(lParam)));
            return TRUE;
        case NPPM_GETCURRENTLANGTYPE:
            if (lParam) *reinterpret_cast<int*>(lParam) = w->languageIndexAt(current);
            return TRUE;
        case NPPM_GETCURRENTBUFFERID:
            return current;
        case NPPM_GETNBUSERLANG:
            return 0;
        case NPPM_GETCURRENTNATIVELANGENCODING:
            return 1252;
        case NPPM_HIDEMENU:
            w->setMenuHidden(wParam != 0);
            return TRUE;
        case NPPM_ISMENUHIDDEN:
            return w->isMenuHidden() ? TRUE : FALSE;
        case NPPM_SWITCHTOFILE:
            return w->activatePath(quill::wide_to_utf8(reinterpret_cast<const wchar_t*>(lParam))) ? TRUE : FALSE;
        case NPPM_RELOADFILE:
            return w->reloadPath(quill::wide_to_utf8(reinterpret_cast<const wchar_t*>(lParam))) ? TRUE : FALSE;
        case NPPM_GETNPPVERSION:
            return (0 << 16) | 1;  // versão da API do Quill 0.1 (não é a versão do Notepad++)
        case NPPM_GETNPPDIRECTORY:
            return copyToPlugin(quillConfigDir().toStdString(), wParam, lParam);
        case NPPM_GETPLUGINSCONFIGDIR:
            return copyToPlugin((quillConfigDir() + "/plugins/Config").toStdString(), wParam, lParam);  // como plugins/Config do Notepad++
        case NPPM_GETCURRENTLINE:
            return w->cursorLineAt(current);  // base 0, como o Scintilla
        case NPPM_GETCURRENTCOLUMN:
            return w->cursorColumnAt(current);  // base 0, como o Scintilla
        case NPPM_GETCURRENTVIEW:
            return 0;  // só a visão principal existe no Quill (0 = principal)
        case NPPM_MAKECURRENTBUFFERDIRTY:
            return w->makeDirtyAt(current) ? TRUE : FALSE;
        case NPPM_ISTABBARHIDDEN:
            return w->isTabBarHidden() ? TRUE : FALSE;
        case NPPM_HIDETABBAR: {
            const bool wasHidden = w->isTabBarHidden();
            w->setTabBarHidden(lParam != 0);
            return wasHidden ? TRUE : FALSE;  // devolve o estado anterior, como no Notepad++
        }
        case NPPM_GETBUFFERIDFROMPOS: {
            // wParam: índice da aba; lParam: visão (0 = principal). Só a visão principal existe.
            if (lParam != 0) return -1;
            const int index = static_cast<int>(wParam);
            return index >= 0 && index < w->documentCount() ? index : -1;
        }
        case NPPM_GETPOSFROMBUFFERID: {
            const int index = bufferIndex(w, wParam);
            constexpr int kMainView = 0;  // visão nos 2 bits altos; índice nos 30 bits baixos
            return index < 0 ? -1 : (kMainView << 30) | index;
        }
        case NPPM_GETFULLPATHFROMBUFFERID: {
            const int index = bufferIndex(w, wParam);
            if (index < 0) return -1;
            const std::string path = w->documentPathAt(index);
            if (lParam == 0) return static_cast<LRESULT>(quill::utf8_to_wide(path).size());
            return copyToPlugin(path, 0, lParam);
        }
        case NPPM_GETBUFFERENCODING: {
            const int index = bufferIndex(w, wParam);
            const TextFile* f = index < 0 ? nullptr : w->formatAt(index);
            return f ? unimodeFor(*f) : -1;
        }
        case NPPM_SETBUFFERENCODING: {
            const int index = bufferIndex(w, wParam);
            std::string iconvName;
            bool bom = false;
            if (index < 0 || !encodingFromUnimode(static_cast<int>(lParam), iconvName, bom)) return FALSE;
            return w->setEncodingAt(index, iconvName, bom) ? TRUE : FALSE;
        }
        case NPPM_GETBUFFERFORMAT:
            // Valores de SC_EOL_* batem com EolType do Notepad++: 0 CRLF, 1 CR, 2 LF.
            return w->eolModeAt(bufferIndex(w, wParam));
        case NPPM_SETBUFFERFORMAT: {
            const int index = bufferIndex(w, wParam);
            return (index >= 0 && w->setEolModeAt(index, static_cast<int>(lParam))) ? TRUE : FALSE;
        }
        case NPPM_DOOPEN: {
            const std::string path = quill::wide_to_utf8(reinterpret_cast<const wchar_t*>(lParam));
            if (!QFileInfo::exists(QString::fromStdString(path))) return FALSE;  // sem diálogo de erro
            return w->openFile(QString::fromStdString(path)) ? TRUE : FALSE;
        }
        case NPPM_SAVEFILE: {
            const std::string path = quill::wide_to_utf8(reinterpret_cast<const wchar_t*>(lParam));
            if (!w->activatePath(path)) return FALSE;  // só salva arquivos já abertos
            return w->saveCurrent() ? TRUE : FALSE;
        }
        case NPPM_RELOADBUFFERID: {
            const int index = bufferIndex(w, wParam);
            return index >= 0 && w->reloadAt(index) ? TRUE : FALSE;
        }
        case NPPM_GETNPPFULLFILEPATH:
            return copyToPlugin(QCoreApplication::applicationFilePath().toStdString(), wParam, lParam) > 0 ? TRUE : FALSE;
        case NPPM_GETCURRENTWORD: {
            const std::string word = w->wordAtCaretAt(current);
            if (lParam == 0 || quill::utf8_to_wide(word).size() + 1 > static_cast<size_t>(wParam)) return FALSE;
            copyToPlugin(word, wParam, lParam);
            return TRUE;
        }
        case NPPM_GETCURRENTLINESTR: {
            const std::string line = w->lineTextAt(current);
            if (lParam == 0 || quill::utf8_to_wide(line).size() + 1 > static_cast<size_t>(wParam)) return FALSE;
            copyToPlugin(line, wParam, lParam);
            return TRUE;
        }
        case NPPM_GETNPPSETTINGSDIRPATH:
            return copyBool(quillConfigDir().toStdString(), wParam, lParam);
        case NPPM_GETPLUGINHOMEPATH:
            return copyBool(QDir::homePath().append("/.local/share/quill/plugins").toStdString(), wParam, lParam);
        case NPPM_GETNAMEPART:
            return copyBool(QFileInfo(QString::fromStdString(w->documentNameAt(current))).completeBaseName().toStdString(),
                            wParam, lParam);
        case NPPM_GETEXTPART: {
            const QString suffix = QFileInfo(QString::fromStdString(w->documentNameAt(current))).suffix();
            return copyBool(suffix.isEmpty() ? std::string() : "." + suffix.toStdString(), wParam, lParam);
        }
        case NPPM_GETAPPDATAPLUGINSALLOWED:
        case NPPM_DISABLEAUTOUPDATE:
            return TRUE;  // plugins da pasta do usuário são aceitos; o Quill não se atualiza sozinho
        case NPPM_ISDARKMODEENABLED:
            return w->isDarkMode() ? TRUE : FALSE;
        case NPPM_GETDARKMODECOLORS: {
            // NppDarkMode::Colors: 12 COLORREF (0x00BBGGRR). Modo claro: as cores atuais da paleta.
            if (wParam != 12 * sizeof(uint32_t) || lParam == 0) return FALSE;
            auto rgb = [](const QColor& c) { return static_cast<uint32_t>(c.red() | (c.green() << 8) | (c.blue() << 16)); };
            const QPalette pal = QApplication::palette();
            uint32_t* out = reinterpret_cast<uint32_t*>(lParam);
            if (w->isDarkMode()) {
                const std::array<QColor, 12> dark = w->darkModeColors();
                for (size_t i = 0; i < 12; ++i) out[i] = rgb(dark[i]);
            } else {
                const uint32_t light[12] = {rgb(pal.color(QPalette::Window)), rgb(pal.color(QPalette::AlternateBase)),
                                            rgb(pal.color(QPalette::Midlight)), rgb(pal.color(QPalette::Base)),
                                            0x0000FF, rgb(pal.color(QPalette::WindowText)),
                                            rgb(pal.color(QPalette::Dark)), rgb(pal.color(QPalette::Mid)),
                                            rgb(pal.color(QPalette::Link)), rgb(pal.color(QPalette::Dark)),
                                            rgb(pal.color(QPalette::Highlight)), rgb(pal.color(QPalette::Mid))};
                for (int i = 0; i < 12; ++i) out[i] = light[i];
            }
            return TRUE;
        }
        case NPPM_ENCODESCI:    // buffer passa para UTF-8 (sem BOM); devolve o novo UniMode
        case NPPM_DECODESCI: {  // buffer passa para ANSI; devolve o UniMode anterior
            const TextFile* f = w->formatAt(current);
            if (!f) return -1;
            const int before = unimodeFor(*f);
            w->setDocumentEncoding(message == NPPM_ENCODESCI ? "UTF-8" : "WINDOWS-1252", false);  // como o menu Formatar
            return message == NPPM_ENCODESCI ? 4 : before;
        }
        case NPPM_DMMREGASDCKDLG: {  // hClient é um QWidget* do plugin
            const tTbData* data = reinterpret_cast<const tTbData*>(lParam);
            if (!data || !data->hClient) return FALSE;
            const QString title = data->pszName ? QString::fromStdString(quill::wide_to_utf8(data->pszName)) : QString();
            const QString module = data->pszModuleName ? QString::fromStdString(quill::wide_to_utf8(data->pszModuleName)) : QString();
            return w->dockPluginWidget(static_cast<QWidget*>(data->hClient), title, module, data->uMask) ? TRUE : FALSE;
        }
        case NPPM_DMMSHOW:
            return w->showPluginDock(static_cast<QWidget*>(reinterpret_cast<void*>(lParam)), true) ? TRUE : FALSE;
        case NPPM_DMMHIDE:
            return w->showPluginDock(static_cast<QWidget*>(reinterpret_cast<void*>(lParam)), false) ? TRUE : FALSE;
        case NPPM_DMMUPDATEDISPINFO: {
            QWidget* client = static_cast<QWidget*>(reinterpret_cast<void*>(lParam));
            if (!client) return FALSE;
            client->update();
            return TRUE;
        }
        case NPPM_DMMVIEWOTHERTAB: {
            const QString title = QString::fromStdString(quill::wide_to_utf8(reinterpret_cast<const wchar_t*>(lParam)));
            QWidget* client = w->pluginDockClientByTitle(title);
            return client && w->showPluginDock(client, true) ? TRUE : FALSE;
        }
        case NPPM_DMMGETPLUGINHWNDBYNAME: {
            if (!lParam) return 0;
            const QString title = wParam ? QString::fromStdString(quill::wide_to_utf8(reinterpret_cast<const wchar_t*>(wParam))) : QString();
            const QString module = QString::fromStdString(quill::wide_to_utf8(reinterpret_cast<const wchar_t*>(lParam)));
            return reinterpret_cast<LRESULT>(w->pluginDockClient(title, module));
        }
        case NPPM_DARKMODESUBCLASSANDTHEME: {  // wParam: flags; lParam: QWidget* do plugin. A paleta do aplicativo já vale para ele.
            QWidget* client = static_cast<QWidget*>(reinterpret_cast<void*>(lParam));
            if (!client) return FALSE;
            client->setPalette(QApplication::palette());
            client->update();
            return TRUE;
        }
        case NPPM_ADDTOOLBARICON_DEPRECATED:
        case NPPM_ADDTOOLBARICON_FORDARKMODE: {  // os campos da estrutura são caminhos de imagem (const char*)
            if (!lParam) return FALSE;
            const toolbarIconsWithDarkMode* icons = reinterpret_cast<const toolbarIconsWithDarkMode*>(lParam);
            const char* normal = message == NPPM_ADDTOOLBARICON_FORDARKMODE ? static_cast<const char*>(icons->hToolbarIcon)
                                                                           : static_cast<const char*>(reinterpret_cast<const toolbarIcons*>(lParam)->hToolbarIcon);
            const char* dark = message == NPPM_ADDTOOLBARICON_FORDARKMODE ? static_cast<const char*>(icons->hToolbarIconDarkMode) : nullptr;
            if (!normal) return FALSE;
            return w->addPluginToolbarIcon(static_cast<int>(wParam), QString::fromUtf8(normal), dark ? QString::fromUtf8(dark) : QString()) ? TRUE : FALSE;
        }
        case NPPM_GETMENUHANDLE:
            return reinterpret_cast<LRESULT>(w->pluginMenuHandle(wParam == NPPMAINMENU));  // QMenu* (plugin) ou QMenuBar* (principal)
        case NPPM_GETWINDOWSVERSION:
            return WV_UNKNOWN;  // não é Windows
        case NPPM_MODELESSDIALOG:
            return TRUE;  // o Qt já cuida do teclado dos diálogos
        case NPPM_ALLOCATESUPPORTED_DEPRECATED:
            return TRUE;  // NPPM_ALLOCATECMDID existe
        case NPPM_DESTROYSCINTILLAHANDLE_DEPRECATED:
            return TRUE;  // como no Notepad++ atual: não faz nada; o plugin destrói o próprio widget
        case NPPM_GETENABLETHEMETEXTUREFUNC_DEPRECATED:
            return reinterpret_cast<LRESULT>(&noThemeTexture);  // função que não faz nada: o Qt não precisa dela
        case NPPM_GETEXTERNALLEXERAUTOINDENTMODE: {  // wParam: nome da linguagem; lParam: int* com 0 padrão, 1 estilo C, 2 do plugin
            if (!wParam || !lParam) return FALSE;
            const QString key = "externalLexerIndent/" + QString::fromStdString(quill::wide_to_utf8(reinterpret_cast<const wchar_t*>(wParam)));
            *reinterpret_cast<int*>(lParam) = QSettings("Quill", "Quill").value(key, 0).toInt();
            return TRUE;
        }
        case NPPM_SETEXTERNALLEXERAUTOINDENTMODE: {
            if (!wParam) return FALSE;
            const QString key = "externalLexerIndent/" + QString::fromStdString(quill::wide_to_utf8(reinterpret_cast<const wchar_t*>(wParam)));
            QSettings("Quill", "Quill").setValue(key, static_cast<int>(lParam));
            return TRUE;
        }
        case NPPM_DOCLISTDISABLEEXTCOLUMN:   // a lista de documentos do Quill não tem essas colunas: já estão desligadas
        case NPPM_DOCLISTDISABLEPATHCOLUMN:
            return TRUE;
        case NPPM_ADDSCNMODIFIEDFLAGS:
            w->addScnModifiedFlags(static_cast<unsigned long>(lParam));
            return TRUE;
        case NPPM_CREATESCINTILLAHANDLE:
            return reinterpret_cast<LRESULT>(w->createScintillaHandle());
        case NPPM_SAVECURRENTFILEAS: {
            const std::string path = quill::wide_to_utf8(reinterpret_cast<const wchar_t*>(lParam));
            return w->saveCurrentPathAs(path, wParam != 0) ? TRUE : FALSE;
        }
        case NPPM_GETEDITORDEFAULTBACKGROUNDCOLOR:
            return w->defaultColorAt(current, true);
        case NPPM_GETEDITORDEFAULTFOREGROUNDCOLOR:
            return w->defaultColorAt(current, false);
        case NPPM_GETBOOKMARKID:
            return 1;  // marcador usado pelos marcadores (bookmarks) do Quill
        case NPPM_ALLOCATECMDID:
            return allocateRange(lParam, wParam, g_nextCmdId, 60000);
        case NPPM_ALLOCATEMARKER:
            return allocateRange(lParam, wParam, g_nextMarker, 32);
        case NPPM_ALLOCATEINDICATOR:
            return allocateRange(lParam, wParam, g_nextIndicator, 32);
        case NPPM_GETCURRENTMACROSTATUS:
            return w->macroRecording() ? 1 : 0;  // 1: gravando; o Quill ainda não reproduz por plugin
        case NPPM_SETEDITORBORDEREDGE:
            return w->setEditorBorderEdge(lParam != 0) ? TRUE : FALSE;
        case NPPM_SETSMOOTHFONT:
            return w->setSmoothFont(lParam != 0) ? TRUE : FALSE;
        case NPPM_ISDOCLISTSHOWN:
            return w->docListShown() ? TRUE : FALSE;
        case NPPM_SHOWDOCLIST:
            w->setDocListVisible(lParam != 0);
            return TRUE;
        case NPPM_CREATELEXER:  // o lexer do Lexilla pelo nome (UTF-8); o plugin o aplica com SCI_SETILEXER
            return reinterpret_cast<intptr_t>(CreateLexer(reinterpret_cast<const char*>(lParam)));
        case NPPM_LAUNCHFINDINFILESDLG:
            w->openFindInFiles();
            return TRUE;
        case NPPM_GETLANGUAGENAME:  // nome do tipo de linguagem; com buffer nulo, devolve só o tamanho
            return langTypeText(static_cast<int>(wParam), false, lParam);
        case NPPM_GETLANGUAGEDESC:
            return langTypeText(static_cast<int>(wParam), true, lParam);
        case NPPM_GETBUFFERLANGTYPE:  // tipo (LangType) do documento pelo bufferID (índice da aba)
            return w ? langTypeOf(w->languageLabelAt(static_cast<int>(wParam)),
                                  w->lexerNameAt(static_cast<int>(wParam))) : L_TEXT;
        case NPPM_SETBUFFERLANGTYPE: {
            const LangEntry* entry = langEntry(static_cast<int>(lParam));
            return w && entry && w->setLexerAt(static_cast<int>(wParam), entry->lexer, entry->label) ? TRUE : FALSE;
        }
        case NPPM_SETCURRENTLANGTYPE: {
            const LangEntry* entry = langEntry(static_cast<int>(lParam));
            return w && entry && w->setLexerAt(-1, entry->lexer, entry->label) ? TRUE : FALSE;
        }
        case NPPM_SETUNTITLEDNAME:  // nome de uma aba sem arquivo (bufferID; -1: a atual)
            return w && w->setUntitledName(static_cast<int>(wParam), reinterpret_cast<const char*>(lParam)) ? TRUE : FALSE;
        case NPPM_GETNBSESSIONFILES: {  // arquivos de uma sessão do Notepad++; *pbIsValidXML (wParam) diz se leu
            bool valid = false;
            const int count = sessionFileCount(QString::fromUtf8(reinterpret_cast<const char*>(lParam)), valid);
            if (wParam) *reinterpret_cast<BOOL*>(wParam) = valid ? TRUE : FALSE;
            return count;
        }
        case NPPM_SETMENUITEMCHECK: {  // marca (TRUE) ou desmarca um item de menu do plugin, pelo cmdID
            QAction* action = w ? w->pluginCommandAction(static_cast<int>(wParam)) : nullptr;
            if (!action) return FALSE;
            action->setCheckable(true);
            action->setChecked(lParam != 0);
            return TRUE;
        }
        case NPPM_GETSHORTCUTBYCMDID: {  // atalho atual do comando do plugin, no ShortcutKey de lParam
            QAction* action = w ? w->pluginCommandAction(static_cast<int>(wParam)) : nullptr;
            if (!action || action->shortcut().isEmpty() || !lParam) return FALSE;
            const QKeyCombination combo = action->shortcut()[0];
            ShortcutKey* sk = reinterpret_cast<ShortcutKey*>(lParam);
            sk->_isCtrl = combo.keyboardModifiers().testFlag(Qt::ControlModifier);
            sk->_isAlt = combo.keyboardModifiers().testFlag(Qt::AltModifier);
            sk->_isShift = combo.keyboardModifiers().testFlag(Qt::ShiftModifier);
            sk->_key = virtualKeyOf(combo.key());
            return TRUE;
        }
        case NPPM_REMOVESHORTCUTBYCMDID: {  // tira o atalho do comando do plugin
            QAction* action = w ? w->pluginCommandAction(static_cast<int>(wParam)) : nullptr;
            if (!action) return FALSE;
            action->setShortcut(QKeySequence());
            return TRUE;
        }
        case NPPM_GETOPENFILENAMES_DEPRECATED:
        case NPPM_GETOPENFILENAMESPRIMARY_DEPRECATED:
        case NPPM_GETOPENFILENAMESSECOND_DEPRECATED: {  // wParam: char** com buffers de MAX_PATH; lParam: quantos
            char** names = reinterpret_cast<char**>(wParam);
            if (!w || !names) return FALSE;
            if (message == NPPM_GETOPENFILENAMESSECOND_DEPRECATED) return TRUE;  // só existe uma vista
            const int count = std::min<int>(static_cast<int>(lParam), w->tabCount());
            for (int i = 0; i < count; ++i) {
                const std::string path = w->documentPathAt(i);
                const size_t length = std::min<size_t>(path.size(), 259);
                std::memcpy(names[i], path.data(), length);
                names[i][length] = '\0';
            }
            return TRUE;
        }
        case NPPM_MENUCOMMAND: {  // comandos básicos do Notepad++ (IDM_) e comandos de plugin pelo cmdID
            switch (lParam) {
                case IDM_FILE_NEW: w->newDocument(); return TRUE;
                case IDM_SYSTRAYPOPUP_ACTIVATE: w->showNormal(); w->raise(); w->activateWindow(); return TRUE;
                case IDM_SYSTRAYPOPUP_NEWDOC: w->showNormal(); w->raise(); w->newDocument(); return TRUE;
                case IDM_SYSTRAYPOPUP_NEW_AND_PASTE: {
                    w->showNormal();
                    w->raise();
                    if (ScintillaEditBase* e = w->newDocument()) e->send(SCI_PASTE, 0, 0);
                    return TRUE;
                }
                case IDM_SYSTRAYPOPUP_OPENFILE: {
                    w->showNormal();
                    w->raise();
                    QAction* open = w->idmAction(IDM_FILE_OPEN);
                    if (!open) return FALSE;
                    open->trigger();
                    return TRUE;
                }
                case IDM_SYSTRAYPOPUP_CLOSE: w->close(); return TRUE;
                case IDM_FILE_CLOSE: return w->closeTab(current) ? TRUE : FALSE;
                case IDM_FILE_SAVE: return w->saveDocumentAt(current) ? TRUE : FALSE;
                case IDM_FILE_SAVEALL: {
                    bool all = true;
                    for (int i = 0; i < w->documentCount(); ++i) all = w->saveDocumentAt(i) && all;
                    return all ? TRUE : FALSE;
                }
                case IDM_EDIT_UNDO: case IDM_EDIT_REDO: case IDM_EDIT_CUT: case IDM_EDIT_COPY:
                case IDM_EDIT_PASTE: case IDM_EDIT_SELECTALL: {
                    ScintillaEditBase* e = w->currentEditor();
                    if (!e) return FALSE;
                    const int sci = lParam == IDM_EDIT_UNDO ? SCI_UNDO : lParam == IDM_EDIT_REDO ? SCI_REDO
                                  : lParam == IDM_EDIT_CUT ? SCI_CUT : lParam == IDM_EDIT_COPY ? SCI_COPY
                                  : lParam == IDM_EDIT_PASTE ? SCI_PASTE : SCI_SELECTALL;
                    e->send(sci, 0, 0);
                    return TRUE;
                }
                default: break;
            }
            if (w && w->runLanguageIdm(static_cast<int>(lParam))) return TRUE;
            QAction* action = w ? w->idmAction(static_cast<int>(lParam)) : nullptr;  // qualquer comando de menu do Notepad++
            if (!action && w) action = w->pluginCommandAction(static_cast<int>(lParam));
            if (!action || !action->isEnabled()) return FALSE;
            action->trigger();
            return TRUE;
        }
        case NPPM_TRIGGERTABBARCONTEXTMENU:  // wParam: vista (o Quill tem uma); lParam: índice da aba
            return w && w->triggerTabBarContextMenu(static_cast<int>(lParam)) ? TRUE : FALSE;
        case NPPM_GETTABCOLORID:  // lParam: índice da aba (-1: a atual); 0 amarelo ... 4 rosa, -1 sem cor
            return w ? w->tabColorId(static_cast<int>(lParam)) : -1;
        case NPPM_GETTOOLBARICONSETCHOICE:
            return 4;  // só existem os ícones padrão
        case NPPM_GETNATIVELANGFILENAME: {  // arquivo de idioma do Notepad++ em uso (inglês: 0)
            const QString chosen = QSettings(QStringLiteral("Quill"), QStringLiteral("Quill")).value(QStringLiteral("uiLanguage")).toString();
            QByteArray name;
            if (chosen.startsWith(QLatin1String("npp:"))) name = (chosen.mid(4) + QStringLiteral(".xml")).toUtf8();
            else if (chosen == QLatin1String("pt_BR") || (chosen.isEmpty() && QLocale().name().startsWith(QLatin1String("pt")))) name = "brazilian_portuguese.xml";
            if (name.isEmpty()) return 0;
            const size_t length = static_cast<size_t>(name.size());
            if (lParam && wParam > length) std::memcpy(reinterpret_cast<char*>(lParam), name.constData(), length + 1);
            return static_cast<LRESULT>(length);
        }
        case NPPM_GETSESSIONFILES: {  // wParam: char** com buffers de MAX_PATH; lParam: caminho da sessão (UTF-8)
            char** array = reinterpret_cast<char**>(wParam);
            bool valid = false;
            const QStringList paths = MainWindow::sessionFilePaths(QString::fromUtf8(reinterpret_cast<const char*>(lParam)), &valid);
            if (!array || !valid) return FALSE;
            for (int i = 0; i < paths.size(); ++i) {
                const QByteArray bytes = paths.at(i).toUtf8();
                const size_t length = std::min<size_t>(static_cast<size_t>(bytes.size()), 259);  // cabe em MAX_PATH
                std::memcpy(array[i], bytes.constData(), length);
                array[i][length] = '\0';
            }
            return TRUE;
        }
        case NPPM_SAVESESSION: {  // sessionInfo do SDK (wchar_t): grava os arquivos listados; devolve o caminho ou 0
            const sessionInfo* info = reinterpret_cast<const sessionInfo*>(lParam);
            if (!info || !info->sessionFilePathName) return 0;
            QFile file(QString::fromWCharArray(info->sessionFilePathName));
            if (!file.open(QIODevice::WriteOnly)) return 0;
            for (int i = 0; i < info->nbFile; ++i) {
                if (info->files && info->files[i]) file.write(QString::fromWCharArray(info->files[i]).toUtf8() + '\n');
            }
            return reinterpret_cast<LRESULT>(info->sessionFilePathName);
        }
        case NPPM_MSGTOPLUGIN:  // wParam: nome do plugin de destino (UTF-8); entrega ao messageProc dele
            return w && wParam ? w->relayToPlugin(quill::wide_to_utf8(reinterpret_cast<const wchar_t*>(wParam)), NPPM_MSGTOPLUGIN, wParam, lParam) : FALSE;  // wParam: wchar_t* (nome do módulo)
        case NPPM_SAVECURRENTSESSION:  // grava as abas abertas no caminho dado; devolve o caminho ou 0
            return w->saveSessionFile(QString::fromUtf8(reinterpret_cast<const char*>(lParam))) ? lParam : 0;
        case NPPM_LOADSESSION:  // arquivo de sessão pelo caminho (UTF-8)
            return w->loadSessionFile(QString::fromUtf8(reinterpret_cast<const char*>(lParam))) ? TRUE : FALSE;
        case NPPM_SETLINENUMBERWIDTHMODE:
            w->setLineNumberWidthDynamic(lParam == LINENUMWIDTH_DYNAMIC);
            return TRUE;
        case NPPM_GETLINENUMBERWIDTHMODE:
            return w->lineNumberWidthDynamic() ? LINENUMWIDTH_DYNAMIC : LINENUMWIDTH_CONSTANT;
        case NPPM_HIDETOOLBAR: {
            const bool wasHidden = w->toolBarHidden();
            w->setToolBarHidden(lParam != 0);
            return wasHidden ? TRUE : FALSE;  // devolve o estado anterior
        }
        case NPPM_ISTOOLBARHIDDEN:
            return w->toolBarHidden() ? TRUE : FALSE;
        case NPPM_ISAUTOINDENTON:
            return TRUE;  // o Scintilla mantém a indentação da linha anterior ao quebrar a linha
        case NPPM_GETCURRENTCMDLINE:
            return copyBool(QCoreApplication::arguments().join(QLatin1Char(' ')).toStdString(), wParam, lParam);
        case NPPM_GETFILENAMEATCURSOR: {
            const std::string word = w->wordAtCaretAt(current);
            if (word.empty()) return FALSE;
            return copyBool(word, wParam, lParam);
        }
        case NPPM_GETSETTINGSONCLOUDPATH:
            return copyToPlugin(MainWindow::cloudFolder().toStdString(), wParam, lParam);  // vazio: sem vinculação
        default:
            return 0;  // mensagem ainda não tratada: devolve 0 (ver sdk/docs/UNSUPPORTED.md)
    }
}

std::string& MainWindow::lastPluginMessage() {
    static std::string last;
    return last;
}

// Caixa de mensagem para plugins. Com QUILL_HEADLESS definido (testes), não mostra janela.
extern "C" QUILL_EXPORT int quill_host_message_box(HWND, const wchar_t* text, const wchar_t* caption, UINT) {
    MainWindow::lastPluginMessage() = QString::fromStdWString(text).toStdString();
    if (std::getenv("QUILL_HEADLESS") != nullptr) return IDOK;
    MainWindow* w = MainWindow::hostInstance();
    QMessageBox::information(w, QString::fromStdWString(caption), QString::fromStdWString(text));
    return IDOK;
}


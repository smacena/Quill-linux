// Linguagens definidas pelo usuário (UDL): formato XML do Notepad++, realce por estilos do Scintilla.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include "Udl.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <vector>

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QFile>
#include <QStringList>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>

#include "Scintilla.h"
#include "ScintillaEditBase.h"

namespace Udl {

namespace {

constexpr intptr_t kMaxStyledBytes = 2 * 1024 * 1024;

bool isWordChar(unsigned char c) { return std::isalnum(c) || c == '_' || c >= 0x80; }

std::string lowered(std::string text) {
    for (char& c : text) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return text;
}

std::vector<std::string> splitTokens(const std::string& text) {
    std::vector<std::string> out;
    for (const QString& p : QString::fromUtf8(text.c_str()).simplified().split(QLatin1Char(' '), Qt::SkipEmptyParts)) out.push_back(p.toUtf8().toStdString());
    return out;
}

QString fileNameFor(const std::string& name) {
    QString out;
    for (const QChar c : QString::fromUtf8(name.c_str())) out += (c.isLetterOrNumber() || c == QLatin1Char('-') || c == QLatin1Char('_')) ? c : QLatin1Char('_');
    return out.isEmpty() ? QStringLiteral("linguagem") : out;
}

QString q(const std::string& s) { return QString::fromUtf8(s.c_str()); }
std::string u(const QString& s) { return s.toUtf8().toStdString(); }

// "00abc 01 02def" -> código (00..99) -> texto separado por espaço
std::map<int, std::string> codedTokens(const QString& text) {
    std::map<int, std::string> out;
    for (const QString& token : text.simplified().split(QLatin1Char(' '), Qt::SkipEmptyParts)) {
        if (token.size() < 2 || !token[0].isDigit() || !token[1].isDigit()) continue;
        std::string& slot = out[token.left(2).toInt()];
        if (!slot.empty()) slot += ' ';
        slot += u(token.mid(2));
    }
    return out;
}

// O oposto: junta os campos com o código de dois dígitos na frente de cada texto.
std::string codedJoin(const std::vector<std::pair<int, std::string>>& fields) {
    std::string out;
    for (const auto& f : fields) {
        char code[4];
        std::snprintf(code, sizeof code, "%02d", f.first);
        const std::vector<std::string> parts = splitTokens(f.second);
        if (parts.empty()) {
            if (!out.empty()) out += ' ';
            out += code;
        }
        for (const std::string& p : parts) {
            if (!out.empty()) out += ' ';
            out += code + p;
        }
    }
    return out;
}

const char* kStyleNames[kStyleCount] = {"DEFAULT", "COMMENTS", "LINE COMMENTS", "NUMBERS", "KEYWORDS1", "KEYWORDS2", "KEYWORDS3",
    "KEYWORDS4", "KEYWORDS5", "KEYWORDS6", "KEYWORDS7", "KEYWORDS8", "OPERATORS", "FOLDER IN CODE1", "FOLDER IN CODE2",
    "FOLDER IN COMMENT", "DELIMITERS1", "DELIMITERS2", "DELIMITERS3", "DELIMITERS4", "DELIMITERS5", "DELIMITERS6",
    "DELIMITERS7", "DELIMITERS8"};

unsigned hexColor(const QString& s, unsigned fallback) {
    bool ok = false;
    const unsigned v = s.toUInt(&ok, 16);
    return ok ? v : fallback;
}

void defaultStyles(UserLanguage& lang) {
    static const unsigned kw[8] = {0xC80000, 0x800080, 0x000080, 0x0080FF, 0x008080, 0x804000, 0x4040FF, 0x808000};
    // O Notepad++ usa 0xBBGGRR nos nomes? Aqui os valores são RRGGBB.
    lang.styles[kComments].fg = 0x008000;
    lang.styles[kLineComments].fg = 0x008000;
    lang.styles[kNumbers].fg = 0x800080;
    for (int i = 0; i < 8; ++i) {
        lang.styles[static_cast<size_t>(kKeywords1 + i)].fg = (kw[i] >> 16 & 0xFF) | (kw[i] & 0xFF00) | ((kw[i] & 0xFF) << 16);
        lang.styles[static_cast<size_t>(kKeywords1 + i)].fontStyle = i == 0 ? 1 : 0;
    }
    lang.styles[kOperators].fg = 0x804000;
    for (int i = 0; i < 8; ++i) lang.styles[static_cast<size_t>(kDelimiters1 + i)].fg = 0xA31515;
}

UserLanguage readUserLang(QXmlStreamReader& xml) {
    UserLanguage lang;
    defaultStyles(lang);
    const QXmlStreamAttributes a = xml.attributes();
    lang.name = u(a.value(QLatin1String("name")).toString());
    lang.extensions = u(a.value(QLatin1String("ext")).toString());
    // Formato antigo do Quill: atributos soltos.
    if (a.hasAttribute(QLatin1String("quotes")) || a.hasAttribute(QLatin1String("blockOpen"))) {
        lang.ignoreCase = a.value(QLatin1String("ignoreCase")) == QLatin1String("yes");
        lang.lineComment = u(a.value(QLatin1String("lineComment")).toString());
        lang.blockOpen = u(a.value(QLatin1String("blockOpen")).toString());
        lang.blockClose = u(a.value(QLatin1String("blockClose")).toString());
        const std::string quotes = u(a.value(QLatin1String("quotes")).toString());
        for (size_t i = 0; i < quotes.size() && i < 8; ++i) lang.delimiters[i].open = lang.delimiters[i].close = std::string(1, quotes[i]);
        std::string ops;
        for (char c : u(a.value(QLatin1String("operators")).toString())) { if (!ops.empty()) ops += ' '; ops += c; }
        lang.operators1 = ops;
    }
    while (!xml.atEnd()) {
        xml.readNext();
        if (xml.isEndElement() && xml.name() == QLatin1String("UserLang")) break;
        if (!xml.isStartElement()) continue;
        const QXmlStreamAttributes at = xml.attributes();
        if (xml.name() == QLatin1String("Global")) {
            lang.ignoreCase = at.value(QLatin1String("caseIgnored")) == QLatin1String("yes");
            lang.foldComments = at.value(QLatin1String("allowFoldOfComments")) == QLatin1String("yes");
        } else if (xml.name() == QLatin1String("Prefix")) {
            for (int i = 0; i < 8; ++i) lang.prefix[static_cast<size_t>(i)] = at.value(QStringLiteral("Keywords%1").arg(i + 1)) == QLatin1String("yes");
        } else if (xml.name() == QLatin1String("Keywords")) {
            const QString name = at.value(QLatin1String("name")).toString();
            const QString text = xml.readElementText();
            if (name == QLatin1String("Comments")) {
                const auto c = codedTokens(text);
                auto get = [&c](int k) { auto it = c.find(k); return it == c.end() ? std::string() : it->second; };
                lang.lineComment = get(0);
                lang.lineCommentClose = get(2);
                lang.blockOpen = get(3);
                lang.blockClose = get(4);
            } else if (name == QLatin1String("Delimiters")) {
                const auto c = codedTokens(text);
                for (int i = 0; i < 8; ++i) {
                    auto get = [&c](int k) { auto it = c.find(k); return it == c.end() ? std::string() : it->second; };
                    lang.delimiters[static_cast<size_t>(i)] = {get(i * 3), get(i * 3 + 1), get(i * 3 + 2)};
                }
            } else if (name == QLatin1String("Operators1")) lang.operators1 = u(text.simplified());
            else if (name == QLatin1String("Operators2")) lang.operators2 = u(text.simplified());
            else if (name == QLatin1String("Folders in code1, open")) lang.folderCode1.open = u(text.simplified());
            else if (name == QLatin1String("Folders in code1, middle")) lang.folderCode1.middle = u(text.simplified());
            else if (name == QLatin1String("Folders in code1, close")) lang.folderCode1.close = u(text.simplified());
            else if (name == QLatin1String("Folders in code2, open")) lang.folderCode2.open = u(text.simplified());
            else if (name == QLatin1String("Folders in code2, middle")) lang.folderCode2.middle = u(text.simplified());
            else if (name == QLatin1String("Folders in code2, close")) lang.folderCode2.close = u(text.simplified());
            else if (name == QLatin1String("Folders in comment, open")) lang.folderComment.open = u(text.simplified());
            else if (name == QLatin1String("Folders in comment, middle")) lang.folderComment.middle = u(text.simplified());
            else if (name == QLatin1String("Folders in comment, close")) lang.folderComment.close = u(text.simplified());
            else if (name.startsWith(QLatin1String("Keywords")) && name.size() == 9) {
                const int idx = name.mid(8).toInt() - 1;
                if (idx >= 0 && idx < 8) lang.keywords[static_cast<size_t>(idx)] = u(text.simplified());
            } else if (name == QLatin1String("Keywords")) {  // formato antigo
                lang.keywords[0] = u(text.simplified());
            }
        } else if (xml.name() == QLatin1String("WordsStyle")) {
            const QString name = at.value(QLatin1String("name")).toString();
            for (int i = 0; i < kStyleCount; ++i) {
                if (name != QLatin1String(kStyleNames[i])) continue;
                StyleDef& st = lang.styles[static_cast<size_t>(i)];
                st.fg = hexColor(at.value(QLatin1String("fgColor")).toString(), st.fg);
                st.bg = hexColor(at.value(QLatin1String("bgColor")).toString(), st.bg);
                st.fontStyle = at.value(QLatin1String("fontStyle")).toInt();
                st.fontName = u(at.value(QLatin1String("fontName")).toString());
            }
        }
    }
    return lang;
}

void writeUserLang(QXmlStreamWriter& xml, const UserLanguage& lang) {
    xml.writeStartElement(QStringLiteral("UserLang"));
    xml.writeAttribute(QStringLiteral("name"), q(lang.name));
    xml.writeAttribute(QStringLiteral("ext"), q(lang.extensions));
    xml.writeAttribute(QStringLiteral("udlVersion"), QStringLiteral("2.1"));
    xml.writeStartElement(QStringLiteral("Settings"));
    xml.writeEmptyElement(QStringLiteral("Global"));
    xml.writeAttribute(QStringLiteral("caseIgnored"), lang.ignoreCase ? "yes" : "no");
    xml.writeAttribute(QStringLiteral("allowFoldOfComments"), lang.foldComments ? "yes" : "no");
    xml.writeAttribute(QStringLiteral("foldCompact"), QStringLiteral("no"));
    xml.writeAttribute(QStringLiteral("forcePureLC"), QStringLiteral("0"));
    xml.writeAttribute(QStringLiteral("decimalSeparator"), QStringLiteral("0"));
    xml.writeEmptyElement(QStringLiteral("Prefix"));
    for (int i = 0; i < 8; ++i) xml.writeAttribute(QStringLiteral("Keywords%1").arg(i + 1), lang.prefix[static_cast<size_t>(i)] ? "yes" : "no");
    xml.writeEndElement();  // Settings
    xml.writeStartElement(QStringLiteral("KeywordLists"));
    auto kw = [&xml](const QString& name, const std::string& text) {
        xml.writeStartElement(QStringLiteral("Keywords"));
        xml.writeAttribute(QStringLiteral("name"), name);
        xml.writeCharacters(q(text));
        xml.writeEndElement();
    };
    kw("Comments", codedJoin({{0, lang.lineComment}, {1, ""}, {2, lang.lineCommentClose}, {3, lang.blockOpen}, {4, lang.blockClose}}));
    for (const char* n : {"Numbers, prefix1", "Numbers, prefix2", "Numbers, extras1", "Numbers, extras2", "Numbers, suffix1", "Numbers, suffix2", "Numbers, range"}) kw(n, "");
    kw("Operators1", lang.operators1);
    kw("Operators2", lang.operators2);
    kw("Folders in code1, open", lang.folderCode1.open);
    kw("Folders in code1, middle", lang.folderCode1.middle);
    kw("Folders in code1, close", lang.folderCode1.close);
    kw("Folders in code2, open", lang.folderCode2.open);
    kw("Folders in code2, middle", lang.folderCode2.middle);
    kw("Folders in code2, close", lang.folderCode2.close);
    kw("Folders in comment, open", lang.folderComment.open);
    kw("Folders in comment, middle", lang.folderComment.middle);
    kw("Folders in comment, close", lang.folderComment.close);
    for (int i = 0; i < 8; ++i) kw(QStringLiteral("Keywords%1").arg(i + 1), lang.keywords[static_cast<size_t>(i)]);
    std::vector<std::pair<int, std::string>> fields;
    for (int i = 0; i < 8; ++i) {
        const Delimiter& d = lang.delimiters[static_cast<size_t>(i)];
        fields.push_back({i * 3, d.open});
        fields.push_back({i * 3 + 1, d.escape});
        fields.push_back({i * 3 + 2, d.close});
    }
    kw("Delimiters", codedJoin(fields));
    xml.writeEndElement();  // KeywordLists
    xml.writeStartElement(QStringLiteral("Styles"));
    for (int i = 0; i < kStyleCount; ++i) {
        const StyleDef& st = lang.styles[static_cast<size_t>(i)];
        xml.writeEmptyElement(QStringLiteral("WordsStyle"));
        xml.writeAttribute(QStringLiteral("name"), QLatin1String(kStyleNames[i]));
        xml.writeAttribute(QStringLiteral("fgColor"), QStringLiteral("%1").arg(st.fg, 6, 16, QLatin1Char('0')).toUpper());
        xml.writeAttribute(QStringLiteral("bgColor"), QStringLiteral("%1").arg(st.bg, 6, 16, QLatin1Char('0')).toUpper());
        xml.writeAttribute(QStringLiteral("colorStyle"), QStringLiteral("1"));
        xml.writeAttribute(QStringLiteral("fontName"), q(st.fontName));
        xml.writeAttribute(QStringLiteral("fontStyle"), QString::number(st.fontStyle));
        xml.writeAttribute(QStringLiteral("nesting"), QStringLiteral("0"));
    }
    xml.writeEndElement();  // Styles
    xml.writeEndElement();  // UserLang
}

}  // namespace

namespace {

// Definições que acompanham o Quill, para linguagens sem lexer do Lexilla. Um arquivo do usuário com o mesmo nome prevalece.
std::vector<UserLanguage> builtinLanguages() {
    std::vector<UserLanguage> out;
    auto add = [&out](const char* name, const char* ext, const char* keywords, bool ignoreCase, const char* line,
                      const char* open, const char* close, const char* quotes) {
        UserLanguage lang;
        lang.name = name;
        lang.extensions = ext;
        lang.keywords[0] = keywords;
        lang.ignoreCase = ignoreCase;
        lang.lineComment = line;
        lang.blockOpen = open;
        lang.blockClose = close;
        int n = 0;
        for (const char* q = quotes; *q && n < 8; ++q, ++n) {
            lang.delimiters[static_cast<size_t>(n)].open = std::string(1, *q);
            lang.delimiters[static_cast<size_t>(n)].close = std::string(1, *q);
        }
        lang.operators1 = "+ - * / % & | ^ < > = ! : . , ; ( ) [ ] { }";
        out.push_back(lang);
    };
    add("Go", "go",
        "break default func interface select case defer go map struct chan else goto package switch const fallthrough "
        "if range type continue for import return var true false nil iota string int int8 int16 int32 int64 uint uint8 "
        "uint16 uint32 uint64 uintptr float32 float64 complex64 complex128 bool byte rune error any append cap close "
        "copy delete len make new panic print println recover",
        false, "//", "/*", "*/", "\"'`");
    add("Swift", "swift",
        "associatedtype class deinit enum extension fileprivate func import init inout internal let open operator "
        "private protocol public rethrows static struct subscript typealias var break case continue default defer do "
        "else fallthrough for guard if in repeat return switch where while as Any catch false is nil super self Self "
        "throw throws true try Int String Bool Double Float Array Dictionary Set Optional",
        false, "//", "/*", "*/", "\"");
    add("RC", "rc rc2",
        "ACCELERATORS AUTOCHECKBOX AUTORADIOBUTTON BEGIN BITMAP CAPTION CHARACTERISTICS CHECKBOX CLASS COMBOBOX "
        "CONTROL CTEXT CURSOR DEFPUSHBUTTON DIALOG DIALOGEX DISCARDABLE EDITTEXT END EXSTYLE FILEFLAGS FILEFLAGSMASK "
        "FILEOS FILESUBTYPE FILETYPE FILEVERSION FONT GROUPBOX HTML ICON LANGUAGE LISTBOX LOADONCALL LTEXT MENU "
        "MENUITEM MESSAGETABLE MOVEABLE POPUP PRELOAD PRODUCTVERSION PUSHBUTTON RADIOBUTTON RCDATA RTEXT SCROLLBAR "
        "SEPARATOR STATE3 STRINGTABLE STYLE TEXTINCLUDE VALUE VERSIONINFO VIRTKEY",
        true, "//", "/*", "*/", "\"");
    add("fcST", "st fcst",
        "IF THEN ELSIF ELSE END_IF CASE OF END_CASE FOR TO BY DO END_FOR WHILE END_WHILE REPEAT UNTIL END_REPEAT EXIT "
        "RETURN FUNCTION END_FUNCTION FUNCTION_BLOCK END_FUNCTION_BLOCK PROGRAM END_PROGRAM VAR VAR_INPUT VAR_OUTPUT "
        "VAR_IN_OUT VAR_GLOBAL VAR_TEMP END_VAR TYPE END_TYPE STRUCT END_STRUCT BOOL BYTE WORD DWORD INT DINT SINT "
        "UINT UDINT REAL LREAL STRING TIME DATE TRUE FALSE AND OR XOR NOT MOD",
        true, "//", "(*", "*)", "\"'");
    return out;
}

}  // namespace

QString directory() {
    return QDir::homePath() + QStringLiteral("/.local/share/quill/udl");
}

std::vector<UserLanguage> loadFile(const QString& path) {
    std::vector<UserLanguage> out;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return out;
    QXmlStreamReader xml(&f);
    while (!xml.atEnd()) {
        xml.readNext();
        if (xml.isStartElement() && xml.name() == QLatin1String("UserLang")) {
            UserLanguage lang = readUserLang(xml);
            if (!lang.name.empty()) out.push_back(lang);
        }
    }
    if (xml.hasError()) out.clear();
    return out;
}

std::vector<UserLanguage> loadAll() {
    std::vector<UserLanguage> out;
    const QDir dir(directory());
    for (const QString& file : dir.entryList({QStringLiteral("*.xml")}, QDir::Files, QDir::Name)) {
        for (const UserLanguage& lang : loadFile(dir.filePath(file))) out.push_back(lang);
    }
    // userDefineLang.xml e a pasta userDefineLangs da configuração (como no Notepad++), e as que acompanham o Quill.
    const QString config = QDir::homePath() + QStringLiteral("/.config/quill");
    QStringList more = {config + QStringLiteral("/userDefineLang.xml")};
    for (const QString& file : QDir(config + QStringLiteral("/userDefineLangs")).entryList({QStringLiteral("*.xml")}, QDir::Files, QDir::Name)) more << config + QStringLiteral("/userDefineLangs/") + file;
    const QString installed = QCoreApplication::applicationDirPath() + QStringLiteral("/../share/quill/udl");
    const QString udlDir = QFileInfo(installed).isDir() ? installed : QStringLiteral(QUILL_UDL_DIR);
    for (const QString& file : QDir(udlDir).entryList({QStringLiteral("*.xml")}, QDir::Files, QDir::Name)) more << udlDir + QStringLiteral("/") + file;
    for (const QString& file : more) {
        for (const UserLanguage& lang : loadFile(file)) {
            bool exists = false;
            for (const UserLanguage& have : out) exists = exists || have.name == lang.name;
            if (!exists) out.push_back(lang);
        }
    }
    for (const UserLanguage& builtin : builtinLanguages()) {
        bool overridden = false;
        for (const UserLanguage& user : out) overridden = overridden || user.name == builtin.name;
        if (!overridden) {
            UserLanguage lang = builtin;
            defaultStyles(lang);
            out.push_back(lang);
        }
    }
    return out;
}

bool exportTo(const UserLanguage& lang, const QString& path) {
    if (lang.name.empty()) return false;
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) return false;
    QXmlStreamWriter xml(&file);
    xml.setAutoFormatting(true);
    xml.writeStartDocument();
    xml.writeStartElement(QStringLiteral("NotepadPlus"));
    writeUserLang(xml, lang);
    xml.writeEndElement();
    xml.writeEndDocument();
    return true;
}

bool save(const UserLanguage& lang) {
    if (lang.name.empty()) return false;
    QDir().mkpath(directory());
    return exportTo(lang, QDir(directory()).filePath(fileNameFor(lang.name) + QStringLiteral(".xml")));
}

bool remove(const std::string& name) {
    return QFile::remove(QDir(directory()).filePath(fileNameFor(name) + QStringLiteral(".xml")));
}

const UserLanguage* findByName(const std::vector<UserLanguage>& all, const std::string& name) {
    for (const UserLanguage& lang : all) if (lang.name == name) return &lang;
    return nullptr;
}

const UserLanguage* findByExtension(const std::vector<UserLanguage>& all, const std::string& extension) {
    const std::string wanted = lowered(extension);
    for (const UserLanguage& lang : all) {
        for (const std::string& e : splitTokens(lang.extensions)) if (lowered(e) == wanted) return &lang;
    }
    return nullptr;
}

namespace {

struct Entry {
    std::string text;
    int style;
    bool prefix;
};

// Fim de um texto delimitado a partir de 'from': respeita o escape; "((EOL))" fecha no fim da linha.
size_t delimitedEnd(const std::string& text, size_t from, const std::vector<std::string>& closes, const std::vector<std::string>& escapes) {
    const size_t n = text.size();
    size_t k = from;
    while (k < n) {
        for (const std::string& esc : escapes) {
            if (!esc.empty() && text.compare(k, esc.size(), esc) == 0 && k + esc.size() < n) { k += esc.size() + 1; goto next; }
        }
        for (const std::string& close : closes) {
            if (close.rfind("((EOL", 0) == 0) {
                if (text[k] == '\n' || text[k] == '\r') return k;
                const size_t sp = close.find(' ');
                std::string tail = close.size() > 7 ? close.substr(6, close.size() - 8) : std::string();
                (void)sp;
                if (!tail.empty() && text.compare(k, tail.size(), tail) == 0) return k + tail.size();
            } else if (!close.empty() && text.compare(k, close.size(), close) == 0) {
                return k + close.size();
            }
        }
        ++k;
        next:;
    }
    return n;
}

}  // namespace

void applyStyles(ScintillaEditBase* e, const UserLanguage& lang) {
    const intptr_t length = e->send(SCI_GETLENGTH, 0, 0);
    if (length <= 0 || length > kMaxStyledBytes) return;
    std::vector<char> buf(static_cast<size_t>(length) + 1, '\0');
    e->send(SCI_GETTEXT, static_cast<uintptr_t>(length) + 1, reinterpret_cast<intptr_t>(buf.data()));
    const std::string text(buf.data(), static_cast<size_t>(length));
    const size_t n = text.size();

    // Palavras: por primeira letra para a busca ser rápida. Entradas só com letras valem como palavra inteira.
    std::vector<Entry> entries;
    for (int g = 0; g < 8; ++g) {
        for (const std::string& w : splitTokens(lang.keywords[static_cast<size_t>(g)])) entries.push_back({lang.ignoreCase ? lowered(w) : w, kKeywords1 + g, lang.prefix[static_cast<size_t>(g)]});
    }
    for (const std::string& w : splitTokens(lang.folderCode1.open + " " + lang.folderCode1.middle + " " + lang.folderCode1.close)) entries.push_back({lang.ignoreCase ? lowered(w) : w, kFolderCode1, false});
    for (const std::string& w : splitTokens(lang.folderCode2.open + " " + lang.folderCode2.middle + " " + lang.folderCode2.close)) entries.push_back({lang.ignoreCase ? lowered(w) : w, kFolderCode2, false});
    for (const std::string& w : splitTokens(lang.operators1 + " " + lang.operators2)) entries.push_back({w, kOperators, false});
    std::map<unsigned char, std::vector<size_t>> byFirst;
    for (size_t i = 0; i < entries.size(); ++i) {
        if (!entries[i].text.empty()) byFirst[static_cast<unsigned char>(entries[i].text[0])].push_back(i);
    }
    for (auto& kv : byFirst) {
        std::stable_sort(kv.second.begin(), kv.second.end(), [&entries](size_t a, size_t b) { return entries[a].text.size() > entries[b].text.size(); });
    }
    std::array<std::vector<std::string>, 8> dOpen, dEsc, dClose;
    for (size_t d = 0; d < 8; ++d) {
        dOpen[d] = splitTokens(lang.delimiters[d].open);
        dEsc[d] = splitTokens(lang.delimiters[d].escape);
        dClose[d] = splitTokens(lang.delimiters[d].close);
    }
    const std::vector<std::string> lineOpen = splitTokens(lang.lineComment), blockOpen = splitTokens(lang.blockOpen), blockClose = splitTokens(lang.blockClose);
    const std::vector<std::string> lineClose = splitTokens(lang.lineCommentClose);

    auto startsWith = [&](size_t i, const std::string& s) { return !s.empty() && text.compare(i, s.size(), s) == 0; };
    std::vector<unsigned char> style(n, kDefault);
    std::vector<int> foldDelta(static_cast<size_t>(e->send(SCI_GETLINECOUNT, 0, 0)) + 1, 0);
    const std::set<std::string> opens1(splitTokens(lang.folderCode1.open).begin(), splitTokens(lang.folderCode1.open).end());
    const std::vector<std::string> fOpen = splitTokens(lang.folderCode1.open + " " + lang.folderCode2.open + " " + lang.folderComment.open);
    const std::vector<std::string> fClose = splitTokens(lang.folderCode1.close + " " + lang.folderCode2.close + " " + lang.folderComment.close);
    (void)opens1;
    size_t line = 0;
    size_t i = 0;
    while (i < n) {
        const unsigned char c = static_cast<unsigned char>(text[i]);
        size_t end = i + 1;
        unsigned char st = kDefault;
        bool matched = false;
        for (const std::string& o : blockOpen) {
            if (!startsWith(i, o)) continue;
            end = delimitedEnd(text, i + o.size(), blockClose, {});
            st = kComments;
            matched = true;
            break;
        }
        if (!matched) for (const std::string& o : lineOpen) {
            if (!startsWith(i, o)) continue;
            std::vector<std::string> closes = lineClose.empty() ? std::vector<std::string>{"((EOL))"} : lineClose;
            end = delimitedEnd(text, i + o.size(), closes, {});
            st = kLineComments;
            matched = true;
            break;
        }
        for (size_t d = 0; d < 8 && !matched; ++d) {
            for (const std::string& o : dOpen[d]) {
                if (!startsWith(i, o)) continue;
                end = delimitedEnd(text, i + o.size(), dClose[d].empty() ? std::vector<std::string>{"((EOL))"} : dClose[d], dEsc[d]);
                st = static_cast<unsigned char>(kDelimiters1 + static_cast<int>(d));
                matched = true;
                break;
            }
        }
        if (!matched) {
            // Palavra, operador ou pasta: a entrada mais longa que começa aqui.
            const bool atWordStart = i == 0 || !isWordChar(static_cast<unsigned char>(text[i - 1]));
            auto it = byFirst.find(lang.ignoreCase ? static_cast<unsigned char>(std::tolower(c)) : c);
            if (it != byFirst.end()) {
                for (size_t idx : it->second) {
                    const Entry& en = entries[idx];
                    const std::string slice = lang.ignoreCase ? lowered(text.substr(i, en.text.size())) : text.substr(i, en.text.size());
                    if (slice != en.text) continue;
                    const bool wordy = isWordChar(static_cast<unsigned char>(en.text[0]));
                    if (wordy && !atWordStart) continue;
                    size_t k = i + en.text.size();
                    if (en.prefix) {
                        while (k < n && !std::isspace(static_cast<unsigned char>(text[k]))) ++k;
                    } else if (wordy && k < n && isWordChar(static_cast<unsigned char>(text[k])) && isWordChar(static_cast<unsigned char>(en.text.back()))) {
                        continue;
                    }
                    end = k;
                    st = static_cast<unsigned char>(en.style);
                    matched = true;
                    break;
                }
            }
        }
        if (!matched && std::isdigit(c) && (i == 0 || !isWordChar(static_cast<unsigned char>(text[i - 1])))) {
            size_t k = i;
            while (k < n && (std::isalnum(static_cast<unsigned char>(text[k])) || text[k] == '.')) ++k;
            end = k;
            st = kNumbers;
            matched = true;
        }
        if (!matched && isWordChar(c)) {
            size_t k = i;
            while (k < n && isWordChar(static_cast<unsigned char>(text[k]))) ++k;
            end = k;
        }
        // Dobras: abertura e fechamento de pasta contam por linha.
        if (matched && (st == kFolderCode1 || st == kFolderCode2 || st == kComments || st == kFolderComment)) {
            const std::string word = lang.ignoreCase ? lowered(text.substr(i, end - i)) : text.substr(i, end - i);
            if (line < foldDelta.size()) {
                if (std::find(fOpen.begin(), fOpen.end(), word) != fOpen.end()) ++foldDelta[line];
                else if (std::find(fClose.begin(), fClose.end(), word) != fClose.end()) --foldDelta[line];
            }
        }
        for (size_t k = i; k < end && k < n; ++k) {
            style[k] = st;
            if (text[k] == '\n') ++line;
        }
        if (end <= i) end = i + 1;
        i = end;
    }

    for (int s = 1; s < kStyleCount; ++s) {
        const StyleDef& d = lang.styles[static_cast<size_t>(s)];
        auto bgr = [](unsigned rgb) { return static_cast<intptr_t>(((rgb & 0xFF) << 16) | (rgb & 0xFF00) | ((rgb >> 16) & 0xFF)); };
        e->send(SCI_STYLESETFORE, static_cast<uintptr_t>(s), bgr(d.fg));
        e->send(SCI_STYLESETBOLD, static_cast<uintptr_t>(s), (d.fontStyle & 1) ? 1 : 0);
        e->send(SCI_STYLESETITALIC, static_cast<uintptr_t>(s), (d.fontStyle & 2) ? 1 : 0);
        e->send(SCI_STYLESETUNDERLINE, static_cast<uintptr_t>(s), (d.fontStyle & 4) ? 1 : 0);
    }
    size_t start = 0;
    while (start < n) {
        size_t stop = start;
        while (stop < n && style[stop] == style[start]) ++stop;
        e->send(SCI_STARTSTYLING, static_cast<uintptr_t>(start), 0x1F);
        e->send(SCI_SETSTYLING, static_cast<uintptr_t>(stop - start), style[start]);
        start = stop;
    }
    // Níveis de dobra a partir dos deltas por linha.
    int level = 0;
    const size_t lines = static_cast<size_t>(e->send(SCI_GETLINECOUNT, 0, 0));
    for (size_t l = 0; l < lines && l < foldDelta.size(); ++l) {
        const int d = foldDelta[l];
        int flags = SC_FOLDLEVELBASE + std::max(0, level);
        if (d > 0) flags |= SC_FOLDLEVELHEADERFLAG;
        e->send(SCI_SETFOLDLEVEL, l, flags);
        level += d;
    }
}

}  // namespace Udl


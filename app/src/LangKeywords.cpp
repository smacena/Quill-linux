// Listas de palavras-chave das linguagens.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include "LangKeywords.h"
#include "Preferences.h"

#include "ScintillaEditBase.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>

#include <pugixml.hpp>

#include <algorithm>
#include <map>

#include "Scintilla.h"

#ifndef QUILL_LANGS_DIR
#define QUILL_LANGS_DIR "langs"
#endif

namespace LangKeywords {

namespace {

using Classes = std::map<std::string, std::string>;

const std::map<std::string, Classes>& database() {
    static const std::map<std::string, Classes> data = [] {
        std::map<std::string, Classes> result;
        for (const std::string& path : {modelPath(), userPath()}) {  // o arquivo do usuário vale mais
            pugi::xml_document doc;
            if (!doc.load_file(path.c_str())) continue;
            for (const pugi::xml_node lang : doc.child("NotepadPlus").child("Languages").children("Language")) {
                Classes& classes = result[lang.attribute("name").as_string()];
                for (const pugi::xml_node kw : lang.children("Keywords")) classes[kw.attribute("name").as_string()] = kw.text().as_string();
                classes["@commentLine"] = lang.attribute("commentLine").as_string();
                classes["@commentStart"] = lang.attribute("commentStart").as_string();
                classes["@commentEnd"] = lang.attribute("commentEnd").as_string();
            }
        }
        return result;
    }();
    return data;
}

// Índice do conjunto do Scintilla para cada classe, nos lexers comuns (o LANG_INDEX_ do Notepad++).
int indexOfClass(const std::string& keywordClass) {
    static const char* order[] = {"instre1", "instre2", "type1", "type2", "type3", "type4", "type5", "type6", "type7"};
    for (int i = 0; i < 9; ++i) if (keywordClass == order[i]) return i;
    return -1;
}

const char* classAtIndex(int index) {
    static const char* order[] = {"instre1", "instre2", "type1", "type2", "type3", "type4", "type5", "type6", "type7"};
    return order[index];
}

// Conjuntos usados por cada linguagem comum (bit n: o conjunto n). Vem de ScintillaEditView.h do Notepad++.
int maskFor(const std::string& name) {
    static const std::map<std::string, int> masks = {
        {"css", 83}, {"lua", 255}, {"sql", 19}, {"mssql", 63}, {"vb", 1}, {"pascal", 1}, {"perl", 1}, {"python", 3}, {"gdscript", 3},
        {"batch", 1}, {"nsis", 15}, {"fortran", 7}, {"fortran77", 7}, {"lisp", 3}, {"scheme", 3}, {"asm", 255}, {"postscript", 15},
        {"ruby", 1}, {"smalltalk", 1}, {"vhdl", 127}, {"kix", 7}, {"autoit", 127}, {"caml", 7}, {"ada", 1}, {"verilog", 3},
        {"matlab", 1}, {"haskell", 1}, {"inno", 63}, {"cmake", 7}, {"yaml", 1}, {"cobol", 7}, {"gui4cli", 31}, {"d", 127},
        {"powershell", 63}, {"r", 7}, {"coffeescript", 15}, {"baanc", 511}, {"asn1", 15}, {"avs", 63}, {"blitzbasic", 15},
        {"purebasic", 15}, {"freebasic", 15}, {"csound", 7}, {"erlang", 63}, {"escript", 7}, {"forth", 63}, {"mmixal", 7},
        {"nim", 1}, {"nncrontab", 7}, {"oscript", 63}, {"rebol", 127}, {"rust", 127}, {"spice", 7}, {"visualprolog", 15},
        {"hollywood", 15}, {"raku", 127}, {"toml", 1}, {"sas", 15}, {"fcST", 63}, {"bash", 1}};
    const auto it = masks.find(name);
    return it == masks.end() ? 0 : it->second;
}

}  // namespace

std::string modelPath() {
    const QString installed = QCoreApplication::applicationDirPath() + QStringLiteral("/../share/quill/langs.model.xml");
    if (QFileInfo::exists(installed)) return QFileInfo(installed).absoluteFilePath().toStdString();
    return (QStringLiteral(QUILL_LANGS_DIR) + QStringLiteral("/langs.model.xml")).toStdString();
}

std::string userPath() { return (QDir::homePath() + QStringLiteral("/.local/share/quill/langs.xml")).toStdString(); }

std::string nameForLabel(const std::string& label) {
    std::string key = label;
    for (char& c : key) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    static const std::map<std::string, std::string> names = {
        {"normal text", "normal"}, {"php", "php"}, {"c", "c"}, {"c++", "cpp"}, {"c#", "cs"}, {"objective-c", "objc"}, {"objc", "objc"},
        {"java", "java"}, {"rc", "rc"}, {"resource", "rc"}, {"html", "html"}, {"xml", "xml"}, {"makefile", "makefile"}, {"pascal", "pascal"},
        {"batch", "batch"}, {"ini", "ini"}, {"asp", "asp"}, {"sql", "sql"}, {"visual basic", "vb"}, {"css", "css"}, {"perl", "perl"},
        {"python", "python"}, {"lua", "lua"}, {"tex", "tex"}, {"fortran", "fortran"}, {"fortran free form", "fortran"},
        {"fortran fixed form", "fortran77"}, {"fortran 77", "fortran77"}, {"shell", "bash"}, {"bash", "bash"}, {"actionscript", "actionscript"},
        {"nsis", "nsis"}, {"tcl", "tcl"}, {"lisp", "lisp"}, {"scheme", "scheme"}, {"assembly", "asm"}, {"assembler", "asm"}, {"diff", "diff"},
        {"properties file", "props"}, {"properties", "props"}, {"postscript", "postscript"}, {"ruby", "ruby"}, {"smalltalk", "smalltalk"},
        {"vhdl", "vhdl"}, {"kixtart", "kix"}, {"autoit", "autoit"}, {"caml", "caml"}, {"ada", "ada"}, {"verilog", "verilog"},
        {"matlab", "matlab"}, {"haskell", "haskell"}, {"inno setup", "inno"}, {"cmake", "cmake"}, {"yaml", "yaml"}, {"cobol", "cobol"},
        {"gui4cli", "gui4cli"}, {"d", "d"}, {"powershell", "powershell"}, {"r", "r"}, {"jsp", "jsp"}, {"coffeescript", "coffeescript"},
        {"json", "json"}, {"json5", "json5"}, {"javascript", "javascript.js"}, {"baanc", "baanc"}, {"srec", "srec"}, {"s-record", "srec"},
        {"ihex", "ihex"}, {"intel hex", "ihex"}, {"tehex", "tehex"}, {"swift", "swift"}, {"asn.1", "asn1"}, {"avs", "avs"}, {"aviSynth", "avs"},
        {"blitzbasic", "blitzbasic"}, {"purebasic", "purebasic"}, {"freebasic", "freebasic"}, {"csound", "csound"}, {"erlang", "erlang"},
        {"escript", "escript"}, {"forth", "forth"}, {"latex", "latex"}, {"mmixal", "mmixal"}, {"nim", "nim"}, {"nncrontab", "nncrontab"},
        {"oscript", "oscript"}, {"rebol", "rebol"}, {"registry", "registry"}, {"rust", "rust"}, {"spice", "spice"}, {"txt2tags", "txt2tags"},
        {"visual prolog", "visualprolog"}, {"visualprolog", "visualprolog"}, {"typescript", "typescript"}, {"mssql", "mssql"},
        {"gdscript", "gdscript"}, {"hollywood", "hollywood"}, {"go", "go"}, {"raku", "raku"}, {"toml", "toml"}, {"sas", "sas"},
        {"errorlist", "errorlist"}, {"escseq", "escseq"}, {"structured text", "fcST"}};
    const auto it = names.find(key);
    return it == names.end() ? std::string() : it->second;
}

std::string words(const std::string& name, const std::string& keywordClass) {
    const auto lang = database().find(name);
    if (lang == database().end()) return {};
    const auto it = lang->second.find(keywordClass);
    return it == lang->second.end() ? std::string() : it->second;
}

void apply(ScintillaEditBase* e, const std::string& label) {
    const std::string name = nameForLabel(label);
    if (name.empty() || !e) return;
    // Propriedades do lexer (as do Notepad++): dobras ligadas, sem compactar as linhas em branco.
    auto property = [e](const char* key, const char* value) {
        e->send(SCI_SETPROPERTY, reinterpret_cast<uintptr_t>(key), reinterpret_cast<intptr_t>(value));
    };
    property("fold", "1");
    property("fold.compact", "0");
    property("fold.comment", "1");
    property("fold.preprocessor", "1");
    if (name == "html" || name == "php" || name == "asp" || name == "jsp" || name == "xml") {
        property("fold.html", "1");
        property("fold.hypertext.comment", "1");
    }
    if (name == "python" || name == "gdscript") {
        property("fold.quotes.python", "1");
        property("lexer.python.decorator.attributes", "1");
    }
    if (name == "xml") property("lexer.xml.allow.scripts", "0");
    // ScintillaEditView.h (setSqlLexer): ao escolher SQL, sql.backslash.escapes recebe o valor de backSlashIsEscapeCharacterForSql.
    if (name == "sql") property("sql.backslash.escapes", Prefs::flag("backSlashIsEscapeCharacterForSql") ? "1" : "0");
    auto set = [e](int index, const std::string& list) {
        e->send(SCI_SETKEYWORDS, static_cast<uintptr_t>(index), reinterpret_cast<intptr_t>(list.c_str()));
    };
    if (name == "c" || name == "cpp" || name == "java" || name == "rc" || name == "cs" || name == "actionscript" || name == "swift" || name == "go") {
        set(0, words(name, "instre1"));
        set(1, words(name, "type1"));
        set(3, words(name, "instre2"));
        if (name != "rc") set(2, words("cpp", "type2"));  // palavras de documentação (doxygen)
        if (name == "go") e->send(SCI_SETPROPERTY, reinterpret_cast<uintptr_t>("lexer.cpp.backquoted.strings"), reinterpret_cast<intptr_t>("1"));
    } else if (name == "javascript.js") {
        set(0, words(name, "instre1"));
        set(1, words(name, "type1"));
        set(2, words("cpp", "type2"));
        set(3, words(name, "instre2"));
    } else if (name == "typescript") {
        set(0, words(name, "instre1"));
        set(1, words(name, "type1"));
        set(2, words("cpp", "type2"));
    } else if (name == "objc") {
        set(0, words(name, "instre1"));
        set(1, words(name, "type1"));
        set(2, words("cpp", "type2"));
        set(3, words(name, "instre2"));
        set(4, words(name, "type2"));
    } else if (name == "tcl") {
        set(0, words(name, "instre1"));
        set(1, words(name, "type1"));
        set(2, words(name, "instre2"));
        set(3, words(name, "type2"));
        set(4, words(name, "type3"));
        set(5, words(name, "type4"));
        set(6, words(name, "type5"));
        set(7, words(name, "type6"));
        set(8, words(name, "type7"));
    } else if (name == "xml") {
        set(5, words(name, "instre1"));
    } else if (name == "html" || name == "php" || name == "asp" || name == "jsp") {
        set(0, words("html", "instre1"));
        set(5, words("html", "instre2"));
        set(1, words("javascript", "instre1"));  // JavaScript embutido
        set(2, words("vb", "instre1"));          // VBScript embutido
        set(4, words("php", "instre1"));
    } else if (name == "json" || name == "json5") {
        set(0, words("json", "instre1"));
        set(1, words("json", "instre2"));
    } else if (name == "tex") {
        for (int i = 0; i < 4; ++i) set(i, std::string());
    } else {
        const int mask = maskFor(name);
        for (int i = 0; i < 9; ++i) {
            if (mask & (1 << i)) set(i, words(name, classAtIndex(i)));
        }
    }
}

}  // namespace LangKeywords

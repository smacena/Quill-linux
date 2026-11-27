// Listas de autocompletar por linguagem.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include "Apis.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>

#include <pugixml.hpp>

#include <algorithm>
#include <cctype>
#include <map>

#ifndef QUILL_APIS_DIR
#define QUILL_APIS_DIR "apis"
#endif

namespace Apis {

namespace {

std::string lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

}  // namespace

std::string keyForLanguage(const std::string& label) {
    static const std::map<std::string, std::string> table = {
        {"c", "c"}, {"c++", "cpp"}, {"c#", "cs"}, {"java", "java"}, {"javascript", "javascript"},
        {"typescript", "typescript"}, {"css", "css"}, {"html", "html"}, {"php", "php"}, {"xml", "xml"},
        {"python", "python"}, {"lua", "lua"}, {"perl", "perl"}, {"raku", "raku"}, {"rust", "rust"},
        {"go", "go"}, {"d", "d"}, {"sql", "sql"}, {"mssql", "sql"}, {"batch", "batch"}, {"cmake", "cmake"},
        {"cobol", "cobol"}, {"coffeescript", "coffee"}, {"gdscript", "gdscript"}, {"lisp", "lisp"},
        {"nsis", "nsis"}, {"powershell", "powershell"}, {"resource", "rc"}, {"sas", "sas"}, {"tex", "tex"},
        {"latex", "tex"}, {"visual basic", "vb"}, {"vhdl", "vhdl"}, {"autoit", "autoit"}, {"baanc", "BaanC"},
        {"actionscript", "actionscript"}, {"asp", "vb"}, {"jsp", "java"}};
    const auto it = table.find(lower(label));
    return it == table.end() ? std::string() : it->second;
}

std::string userDirectory() {
    return (QDir::homePath() + QStringLiteral("/.local/share/quill/autoComplete")).toStdString();
}

std::string directory() {
    const QString installed = QCoreApplication::applicationDirPath() + QStringLiteral("/../share/quill/autoComplete");
    if (QFileInfo(installed).isDir()) return QFileInfo(installed).absoluteFilePath().toStdString();
    return QStringLiteral(QUILL_APIS_DIR).toStdString();
}

bool parseFile(const std::string& path, Api& out) {
    pugi::xml_document doc;
    if (!doc.load_file(path.c_str())) return false;
    const pugi::xml_node root = doc.child("NotepadPlus").child("AutoComplete");
    if (!root) return false;
    const pugi::xml_node env = root.child("Environment");
    if (env) {
        out.ignoreCase = std::string(env.attribute("ignoreCase").as_string("no")) == "yes";
        out.startFunc = env.attribute("startFunc").as_string("(");
        out.stopFunc = env.attribute("stopFunc").as_string(")");
        out.paramSeparator = env.attribute("paramSeparator").as_string(",");
        out.extraWordChars = env.attribute("additionalWordChar").as_string("");
    }
    for (const pugi::xml_node kw : root.children("KeyWord")) {
        Entry entry;
        entry.name = kw.attribute("name").as_string();
        if (entry.name.empty()) continue;
        entry.isFunction = std::string(kw.attribute("func").as_string("no")) == "yes";
        for (const pugi::xml_node ov : kw.children("Overload")) {
            Overload o;
            o.returnType = ov.attribute("retVal").as_string();
            o.description = ov.attribute("descr").as_string();
            for (const pugi::xml_node p : ov.children("Param")) o.params.push_back(p.attribute("name").as_string());
            entry.overloads.push_back(std::move(o));
        }
        out.entries.push_back(std::move(entry));
    }
    const bool ic = out.ignoreCase;
    std::stable_sort(out.entries.begin(), out.entries.end(), [ic](const Entry& a, const Entry& b) {
        return ic ? lower(a.name) < lower(b.name) : a.name < b.name;
    });
    return true;
}

const Api* load(const std::string& key) {
    if (key.empty()) return nullptr;
    static std::map<std::string, Api> cache;
    static std::map<std::string, bool> missing;
    const auto found = cache.find(key);
    if (found != cache.end()) return &found->second;
    if (missing.count(key)) return nullptr;
    for (const std::string& folder : {userDirectory(), directory()}) {  // a pasta do usuário tem prioridade
        Api api;
        if (parseFile(folder + "/" + key + ".xml", api)) return &(cache[key] = std::move(api));
    }
    missing[key] = true;
    return nullptr;
}

std::string completions(const Api& api, const std::string& prefix) {
    std::string result;
    const std::string wanted = api.ignoreCase ? lower(prefix) : prefix;
    std::string last;
    for (const Entry& e : api.entries) {
        const std::string name = api.ignoreCase ? lower(e.name) : e.name;
        if (name.size() < wanted.size() || name.compare(0, wanted.size(), wanted) != 0) continue;
        if (e.name == last || e.name.find(' ') != std::string::npos) continue;
        last = e.name;
        if (!result.empty()) result += ' ';
        result += e.name;
    }
    return result;
}

std::string callTip(const Api& api, const std::string& name, int activeParam, int overload) {
    std::string tip;
    for (const Entry& e : api.entries) {
        const bool same = api.ignoreCase ? lower(e.name) == lower(name) : e.name == name;
        if (!same || !e.isFunction) continue;
        const int count = static_cast<int>(e.overloads.size());
        for (int oi = 0; oi < count; ++oi) {
            const Overload& o = e.overloads[static_cast<size_t>(oi)];
            if (overload >= 0 && oi != overload % count) continue;
            if (overload >= 0 && count > 1) tip += "(" + std::to_string(oi + 1) + "/" + std::to_string(count) + ") ";
            if (!tip.empty() && overload < 0) tip += '\n';
            if (!o.returnType.empty()) tip += o.returnType + ' ';
            tip += e.name + api.startFunc;
            for (size_t i = 0; i < o.params.size(); ++i) {
                if (i) tip += api.paramSeparator + ' ';
                const bool active = static_cast<int>(i) == activeParam;
                tip += (active ? "[" : "") + o.params[i] + (active ? "]" : "");
            }
            tip += api.stopFunc;
            if (!o.description.empty()) tip += "\n  " + o.description;
        }
    }
    return tip;
}

}  // namespace Apis

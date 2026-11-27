// Lista de funções (porte do functionParser.cpp do Notepad++ para o editor Qt).
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include "FunctionList.h"

#include "ScintillaEditBase.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>

#include <pugixml.hpp>

#include <cstdio>
#include <cstdlib>
#include <map>
#include <memory>

#include "Scintilla.h"
#include "BoostRegexSearch.h"

#ifndef QUILL_FUNCLIST_DIR
#define QUILL_FUNCLIST_DIR "functionList"
#endif

namespace FunctionList {

namespace {

using Zones = std::vector<std::pair<size_t, size_t>>;

struct Info {
    std::string data, data2;
    intptr_t pos = -1, pos2 = -1;
};

struct Rules {
    std::string commentExpr;
    // classRange
    bool hasZone = false;
    std::string zoneExpr, openSymbol, closeSymbol;
    std::vector<std::string> zoneClassNames;
    std::string zoneFunctionExpr;
    std::vector<std::string> zoneFunctionNames;
    // function (fora de classes)
    bool hasUnit = false;
    std::string unitExpr;
    std::vector<std::string> unitFunctionNames, unitClassNames;
};

constexpr int kFlags = SCFIND_REGEXP | 0x00400000 /* SCFIND_POSIX */ | SCFIND_REGEXP_DOTMATCHESNL;

intptr_t searchIn(ScintillaEditBase* e, const std::string& expr, size_t begin, size_t end) {
    e->send(SCI_SETSEARCHFLAGS, kFlags, 0);
    e->send(SCI_SETTARGETRANGE, begin, static_cast<intptr_t>(end));
    const intptr_t r = e->send(SCI_SEARCHINTARGET, expr.size(), reinterpret_cast<intptr_t>(expr.c_str()));
    if (r < -1 && std::getenv("QUILL_DEBUG_FUNC")) std::fprintf(stderr, "regex falhou (%ld): %.80s\n", static_cast<long>(r), expr.c_str());
    return r;
}

std::string textOf(ScintillaEditBase* e, intptr_t from, intptr_t to) {
    if (to <= from || to - from > 4096) return {};
    std::string s(static_cast<size_t>(to - from) + 1, '\0');
    Sci_TextRangeFull range{};
    range.chrg.cpMin = from;
    range.chrg.cpMax = to;
    range.lpstrText = s.data();
    e->send(SCI_GETTEXTRANGEFULL, 0, reinterpret_cast<intptr_t>(&range));
    s.resize(static_cast<size_t>(to - from));
    return s;
}

// Aplica as expressões em sequência: cada uma procura dentro do achado da anterior.
std::string parseSubLevel(ScintillaEditBase* e, size_t begin, size_t end, std::vector<std::string> exprs, intptr_t& foundPos) {
    if (begin >= end) {
        foundPos = -1;
        return {};
    }
    if (exprs.empty()) return {};
    const intptr_t start = searchIn(e, exprs[0], begin, end);
    if (start < 0) {
        foundPos = -1;
        return {};
    }
    const intptr_t stop = e->send(SCI_GETTARGETEND, 0, 0);
    if (exprs.size() >= 2) {
        exprs.erase(exprs.begin());
        return parseSubLevel(e, static_cast<size_t>(start), static_cast<size_t>(stop), exprs, foundPos);
    }
    foundPos = start;
    return textOf(e, start, stop);
}

bool inZones(size_t pos, const Zones& zones) {
    for (const auto& z : zones) if (pos >= z.first && pos < z.second) return true;
    return false;
}

void commentZones(ScintillaEditBase* e, const std::string& expr, size_t begin, size_t end, Zones& out) {
    if (begin >= end || expr.empty()) return;
    intptr_t start = searchIn(e, expr, begin, end);
    while (start >= 0) {
        start = e->send(SCI_GETTARGETSTART, 0, 0);
        const intptr_t stop = e->send(SCI_GETTARGETEND, 0, 0);
        if (stop > static_cast<intptr_t>(end)) break;
        out.push_back({static_cast<size_t>(start), static_cast<size_t>(stop)});
        if (stop == static_cast<intptr_t>(end) || stop <= start) break;
        begin = static_cast<size_t>(stop);
        start = searchIn(e, expr, begin, end);
    }
}

void invertZones(Zones& dest, const Zones& source, size_t begin, size_t end) {
    if (source.empty()) {
        dest.push_back({begin, end});
        return;
    }
    if (begin < source[0].first) dest.push_back({begin, source[0].first - 1});
    size_t i = 0;
    for (; i + 1 < source.size(); ++i) {
        const size_t nb = source[i].second + 1, ne = source[i + 1].first - 1;
        if (nb < ne) dest.push_back({nb, ne});
    }
    const size_t lastBegin = source[i].second + 1;
    if (lastBegin < end) dest.push_back({lastBegin, end});
}

// Procura as funções num trecho. exprs de nome: sequência; className: nome da classe que envolve (se houver).
void funcParse(ScintillaEditBase* e, std::vector<Info>& found, size_t begin, size_t end, const std::string& functionExpr,
               const std::vector<std::string>& nameExprs, const std::vector<std::string>& classExprs, const std::string& classStruct, const Zones* comments) {
    if (begin >= end || functionExpr.empty()) return;
    intptr_t start = searchIn(e, functionExpr, begin, end);
    while (start >= 0) {
        start = e->send(SCI_GETTARGETSTART, 0, 0);
        const intptr_t stop = e->send(SCI_GETTARGETEND, 0, 0);
        if (stop > static_cast<intptr_t>(end)) break;
        const size_t len = static_cast<size_t>(stop - start);
        if (static_cast<size_t>(start) + len == end) break;
        Info fi;
        if (nameExprs.empty() && classExprs.empty()) {
            fi.data = textOf(e, start, stop);
            fi.pos = start;
        } else {
            intptr_t pos = -1;
            if (!nameExprs.empty()) {
                fi.data = parseSubLevel(e, static_cast<size_t>(start), static_cast<size_t>(stop), nameExprs, pos);
                fi.pos = pos;
            }
            if (!classStruct.empty()) {
                fi.data2 = classStruct;
                fi.pos2 = -1;
            } else if (!classExprs.empty()) {
                fi.data2 = parseSubLevel(e, static_cast<size_t>(start), static_cast<size_t>(stop), classExprs, pos);
                fi.pos2 = pos;
            }
        }
        if (fi.pos != -1 || fi.pos2 != -1) {
            if (!comments || (!inZones(static_cast<size_t>(std::max<intptr_t>(fi.pos, 0)), *comments) && !inZones(static_cast<size_t>(std::max<intptr_t>(fi.pos2, 0)), *comments))) found.push_back(fi);
        }
        begin = static_cast<size_t>(start) + len;
        start = searchIn(e, functionExpr, begin, end);
    }
}

size_t bodyClosePos(ScintillaEditBase* e, size_t begin, const std::string& open, const std::string& close, const Zones& comments) {
    size_t depth = 1;
    const size_t docLen = static_cast<size_t>(e->send(SCI_GETLENGTH, 0, 0));
    if (begin >= docLen) return docLen;
    const std::string expr = "(" + open + "|" + close + ")";
    intptr_t start = searchIn(e, expr, begin, docLen);
    intptr_t stop = 0;
    do {
        if (start >= 0) {
            stop = e->send(SCI_GETTARGETEND, 0, 0);
            if (!inZones(static_cast<size_t>(start), comments)) {
                const intptr_t tmp = searchIn(e, open, static_cast<size_t>(start), static_cast<size_t>(stop));
                if (tmp >= 0) ++depth;
                else --depth;
            }
        } else {
            depth = 0;
            stop = static_cast<intptr_t>(begin);
        }
        start = searchIn(e, expr, static_cast<size_t>(stop), docLen);
    } while (depth);
    return static_cast<size_t>(stop);
}

void classParse(ScintillaEditBase* e, const Rules& r, std::vector<Info>& found, Zones& scanned, const Zones& comments, size_t begin, size_t end) {
    if (begin >= end) return;
    intptr_t start = searchIn(e, r.zoneExpr, begin, end);
    while (start >= 0) {
        intptr_t stop = e->send(SCI_GETTARGETEND, 0, 0);
        intptr_t pos = 0;
        const std::string className = parseSubLevel(e, static_cast<size_t>(start), static_cast<size_t>(stop), r.zoneClassNames, pos);
        if (!r.openSymbol.empty() && !r.closeSymbol.empty()) stop = static_cast<intptr_t>(bodyClosePos(e, static_cast<size_t>(stop), r.openSymbol, r.closeSymbol, comments));
        if (stop > static_cast<intptr_t>(end)) break;
        scanned.push_back({static_cast<size_t>(start), static_cast<size_t>(stop)});
        if (static_cast<size_t>(start) + static_cast<size_t>(stop - start) == end) break;
        if (!inZones(static_cast<size_t>(start), comments)) {
            funcParse(e, found, static_cast<size_t>(start), static_cast<size_t>(stop), r.zoneFunctionExpr, r.zoneFunctionNames, {}, className, &comments);
        }
        begin = static_cast<size_t>(stop);
        start = searchIn(e, r.zoneExpr, begin, end);
    }
}

bool load(const std::string& id, Rules& r) {
    for (const std::string& folder : {userDirectory(), directory()}) {
        pugi::xml_document doc;
        if (!doc.load_file((folder + "/" + id + ".xml").c_str(), pugi::parse_default & ~pugi::parse_wconv_attribute)) continue;  // as quebras de linha dos atributos ficam (comentários do (?x))
        const pugi::xml_node parser = doc.child("NotepadPlus").child("functionList").child("parser");
        if (!parser) continue;
        r.commentExpr = parser.attribute("commentExpr").as_string();
        const pugi::xml_node zone = parser.child("classRange");
        if (zone && zone.attribute("mainExpr").as_string()[0]) {
            const pugi::xml_node fn = zone.child("function");
            if (fn && fn.attribute("mainExpr").as_string()[0]) {
                r.hasZone = true;
                r.zoneExpr = zone.attribute("mainExpr").as_string();
                r.openSymbol = zone.attribute("openSymbole").as_string();
                r.closeSymbol = zone.attribute("closeSymbole").as_string();
                for (const pugi::xml_node n : zone.child("className").children("nameExpr")) if (n.attribute("expr").as_string()[0]) r.zoneClassNames.push_back(n.attribute("expr").as_string());
                r.zoneFunctionExpr = fn.attribute("mainExpr").as_string();
                for (const pugi::xml_node n : fn.child("functionName").children("funcNameExpr")) if (n.attribute("expr").as_string()[0]) r.zoneFunctionNames.push_back(n.attribute("expr").as_string());
            }
        }
        const pugi::xml_node unit = parser.child("function");
        if (unit && unit.attribute("mainExpr").as_string()[0]) {
            r.hasUnit = true;
            r.unitExpr = unit.attribute("mainExpr").as_string();
            for (const pugi::xml_node n : unit.child("functionName").children("nameExpr")) if (n.attribute("expr").as_string()[0]) r.unitFunctionNames.push_back(n.attribute("expr").as_string());
            for (const pugi::xml_node n : unit.child("className").children("nameExpr")) if (n.attribute("expr").as_string()[0]) r.unitClassNames.push_back(n.attribute("expr").as_string());
        }
        return r.hasZone || r.hasUnit;
    }
    return false;
}

}  // namespace

std::string directory() {
    const QString installed = QCoreApplication::applicationDirPath() + QStringLiteral("/../share/quill/functionList");
    if (QFileInfo(installed).isDir()) return QFileInfo(installed).absoluteFilePath().toStdString();
    return QStringLiteral(QUILL_FUNCLIST_DIR).toStdString();
}

std::string userDirectory() { return (QDir::homePath() + QStringLiteral("/.local/share/quill/functionList")).toStdString(); }

std::string parserFor(const std::string& name) {
    static const std::map<std::string, std::string> special = {{"php", "php"}, {"cobol", "cobol-free"}, {"nim", "nim"}, {"html", "xml"}, {"javascript.js", "javascript.js"}};
    std::vector<std::string> candidates;
    const auto it = special.find(name);
    if (it != special.end()) candidates.push_back(it->second);
    candidates.push_back(name);
    for (const std::string& c : candidates) {
        for (const std::string& folder : {userDirectory(), directory()}) {
            if (QFileInfo::exists(QString::fromStdString(folder + "/" + c + ".xml"))) return c;
        }
    }
    return {};
}

std::vector<Found> parse(ScintillaEditBase* e, const std::string& parserId) {
    std::vector<Found> out;
    Rules r;
    if (parserId.empty() || !load(parserId, r)) return out;
    const size_t docLen = static_cast<size_t>(e->send(SCI_GETLENGTH, 0, 0));
    std::vector<Info> found;
    Zones comments, scanned, nonScanned;
    commentZones(e, r.commentExpr, 0, docLen, comments);
    if (r.hasZone) {
        classParse(e, r, found, scanned, comments, 0, docLen);
        for (size_t i = 0, n = scanned.size(); i < n; ++i) {  // segundo nível
            Zones temp;
            classParse(e, r, found, temp, comments, scanned[i].first, scanned[i].second);
        }
        invertZones(nonScanned, scanned, 0, docLen);
        if (r.hasUnit) {
            for (const auto& z : nonScanned) funcParse(e, found, z.first, z.second, r.unitExpr, r.unitFunctionNames, r.unitClassNames, {}, &comments);
        }
    } else if (r.hasUnit) {
        Zones nonComment;
        invertZones(nonComment, comments, 0, docLen);
        for (const auto& z : nonComment) funcParse(e, found, z.first, z.second, r.unitExpr, r.unitFunctionNames, r.unitClassNames, {}, nullptr);
    }
    for (const Info& fi : found) {
        Found f;
        f.name = fi.data;
        f.className = fi.data2;
        f.position = fi.pos >= 0 ? fi.pos : fi.pos2;
        f.line = static_cast<int>(e->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(std::max<long long>(f.position, 0)), 0));
        if (!f.name.empty() || !f.className.empty()) out.push_back(f);
    }
    std::stable_sort(out.begin(), out.end(), [](const Found& a, const Found& b) { return a.position < b.position; });
    return out;
}

}  // namespace FunctionList

// XML Tools para o Quill: formatar, compactar, verificar a sintaxe e consultar com XPath.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include <QInputDialog>

#include <pugixml.hpp>

#include <sstream>
#include <string>

#include "../common/PluginHelpers.h"

namespace {

NppData g_nppData;
constexpr int kCount = 9;
FuncItem g_funcs[kCount];

constexpr unsigned kParse = pugi::parse_full & ~pugi::parse_ws_pcdata;

std::string source(HWND view, bool& selection) {
    selection = qp::hasSelection(view);
    return selection ? qp::selectedText(view) : qp::allText(view);
}

// Mostra o erro de sintaxe e leva o cursor até ele.
void reportError(HWND view, const pugi::xml_parse_result& result, bool selection, const char* title) {
    const size_t base = selection ? static_cast<size_t>(qp::sci(view, SCI_GETSELECTIONSTART)) : 0;
    const size_t pos = base + static_cast<size_t>(result.offset);
    qp::sci(view, SCI_GOTOPOS, pos);
    const LRESULT line = qp::sci(view, SCI_LINEFROMPOSITION, pos);
    const LRESULT col = static_cast<LRESULT>(pos) - qp::sci(view, SCI_POSITIONFROMLINE, static_cast<WPARAM>(line));
    qp::message(g_nppData, std::string("XML error at line ") + std::to_string(line + 1) + ", column " + std::to_string(col + 1) + ":\n" +
                               result.description(), title);
}

void rewrite(const char* indent, unsigned flags, const char* title) {
    HWND view = qp::currentView(g_nppData);
    bool selection = false;
    const std::string text = source(view, selection);
    pugi::xml_document doc;
    const pugi::xml_parse_result result = doc.load_buffer(text.data(), text.size(), kParse);
    if (!result) {
        reportError(view, result, selection, title);
        return;
    }
    std::ostringstream out;
    doc.save(out, indent, flags | pugi::format_no_declaration);  // só mantém a declaração que o texto já tinha
    std::string xml = out.str();
    while (!xml.empty() && (xml.back() == '\n' || xml.back() == '\r')) xml.pop_back();
    if (selection) qp::replaceSelection(view, xml);
    else qp::sci(view, SCI_SETTEXT, 0, reinterpret_cast<LPARAM>(xml.c_str()));
}

void prettyPrint() { rewrite("    ", pugi::format_indent, "Pretty print"); }
void linearize() { rewrite("", pugi::format_raw, "Linearize"); }

void checkSyntax() {
    HWND view = qp::currentView(g_nppData);
    bool selection = false;
    const std::string text = source(view, selection);
    pugi::xml_document doc;
    const pugi::xml_parse_result result = doc.load_buffer(text.data(), text.size(), kParse);
    if (result) qp::message(g_nppData, "No error detected.", "XML Tools");
    else reportError(view, result, selection, "XML Tools");
}

void evaluateXPath() {
    HWND view = qp::currentView(g_nppData);
    const std::string text = qp::allText(view);
    pugi::xml_document doc;
    const pugi::xml_parse_result result = doc.load_buffer(text.data(), text.size(), kParse);
    if (!result) {
        reportError(view, result, false, "XPath");
        return;
    }
    bool ok = false;
    const QString expression = QInputDialog::getText(nullptr, "XPath", "XPath expression:", QLineEdit::Normal, "//*", &ok);
    if (!ok || expression.isEmpty()) return;
    try {
        const pugi::xpath_node_set nodes = doc.select_nodes(expression.toUtf8().constData());
        std::string out;
        for (const pugi::xpath_node& n : nodes) {
            if (n.node()) {
                std::ostringstream s;
                n.node().print(s, "    ", pugi::format_indent);
                out += s.str();
            } else {
                out += std::string(n.attribute().name()) + "=\"" + n.attribute().value() + "\"\n";
            }
        }
        qp::newDocumentWithText(g_nppData, out.empty() ? "(no result)\n" : out);
    } catch (const pugi::xpath_exception& e) {
        qp::message(g_nppData, e.what(), "XPath");
    }
}

// Caminho do elemento sob o cursor: /raiz/filho/neto.
void currentPath() {
    HWND view = qp::currentView(g_nppData);
    const std::string text = qp::allText(view);
    const size_t caret = static_cast<size_t>(qp::sci(view, SCI_GETCURRENTPOS));
    std::vector<std::string> stack;
    size_t i = 0;
    while (i < caret && i < text.size()) {
        if (text[i] != '<') { ++i; continue; }
        if (text.compare(i, 4, "<!--") == 0) { const size_t e = text.find("-->", i); i = e == std::string::npos ? text.size() : e + 3; continue; }
        if (text.compare(i, 9, "<![CDATA[") == 0) { const size_t e = text.find("]]>", i); i = e == std::string::npos ? text.size() : e + 3; continue; }
        const size_t end = text.find('>', i);
        if (end == std::string::npos) break;
        if (i + 1 < text.size() && (text[i + 1] == '?' || text[i + 1] == '!')) { i = end + 1; continue; }
        if (text[i + 1] == '/') { if (!stack.empty()) stack.pop_back(); }
        else {
            size_t n = i + 1;
            while (n < end && !std::isspace(static_cast<unsigned char>(text[n])) && text[n] != '/' && text[n] != '>') ++n;
            if (end >= i && text[end - 1] != '/') stack.push_back(text.substr(i + 1, n - i - 1));
        }
        i = end + 1;
    }
    std::string path;
    for (const std::string& s : stack) path += "/" + s;
    qp::message(g_nppData, path.empty() ? "/" : path, "XML path");
}

void about() {
    qp::message(g_nppData, "XML Tools\nFormatar, compactar, verificar a sintaxe e consultar com XPath.", "XML Tools");
}

FuncItem* funcs() {
    static bool ready = false;
    if (!ready) {
        const struct { const wchar_t* name; PFUNCPLUGINCMD func; } items[kCount] = {
            {L"Pretty print (XML only)", prettyPrint}, {L"Linearize XML", linearize}, {L"Check XML syntax now", checkSyntax},
            {L"-SEPARATOR-", nullptr}, {L"Evaluate XPath...", evaluateXPath}, {L"Current XML path", currentPath},
            {L"-SEPARATOR-", nullptr}, {L"About", about}, {L"-SEPARATOR-", nullptr}};
        for (int i = 0; i < kCount; ++i) qp::setItem(g_funcs[i], items[i].name, items[i].func);
        ready = true;
    }
    return g_funcs;
}

}  // namespace

QUILL_PLUGIN_BASE_EXPORTS(L"XML Tools", kCount - 1, funcs)

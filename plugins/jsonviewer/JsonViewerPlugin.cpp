// JSON Viewer para o Quill: formatar, compactar, validar e navegar em árvore.
//
// A ordem das chaves é mantida (o leitor é próprio, não usa QJsonDocument, que ordena as chaves).
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include <QDialog>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLineEdit>
#include <QPointer>
#include <QTreeWidget>
#include <QVBoxLayout>

#include <cctype>
#include <cstdlib>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "../common/PluginHelpers.h"

namespace {

NppData g_nppData;
constexpr int kCount = 7;
FuncItem g_funcs[kCount];

struct Node {
    enum Type { Object, Array, String, Number, Bool, Null } type = Null;
    std::string key;      // nome da chave (vazio em elementos de matriz)
    std::string text;     // texto original do valor, para string (já com escapes), número e bool
    std::vector<Node> children;
};

struct ParseError {
    size_t offset = 0;
    std::string message;
};

class Parser {
public:
    explicit Parser(const std::string& s) : s_(s) {}

    bool parse(Node& out, ParseError& err) {
        skip();
        if (!value(out, err)) return false;
        skip();
        if (i_ != s_.size()) return fail(err, "Unexpected text after the JSON value");
        return true;
    }

private:
    bool fail(ParseError& err, const char* msg) {
        err.offset = i_;
        err.message = msg;
        return false;
    }
    void skip() {
        while (i_ < s_.size() && (s_[i_] == ' ' || s_[i_] == '\t' || s_[i_] == '\n' || s_[i_] == '\r')) ++i_;
    }
    bool literal(const char* word) {
        const size_t n = std::char_traits<char>::length(word);
        if (s_.compare(i_, n, word) != 0) return false;
        i_ += n;
        return true;
    }
    bool stringBody(std::string& raw, ParseError& err) {  // guarda o texto com os escapes, sem as aspas
        ++i_;  // "
        const size_t start = i_;
        while (i_ < s_.size() && s_[i_] != '"') {
            if (static_cast<unsigned char>(s_[i_]) < 0x20) return fail(err, "Control character in string");
            if (s_[i_] == '\\') {
                ++i_;
                if (i_ >= s_.size()) return fail(err, "Unterminated string");
            }
            ++i_;
        }
        if (i_ >= s_.size()) return fail(err, "Unterminated string");
        raw = s_.substr(start, i_ - start);
        ++i_;
        return true;
    }
    bool value(Node& n, ParseError& err) {
        if (i_ >= s_.size()) return fail(err, "Unexpected end of text");
        const char c = s_[i_];
        if (c == '{') {
            n.type = Node::Object;
            ++i_;
            skip();
            if (i_ < s_.size() && s_[i_] == '}') return ++i_, true;
            for (;;) {
                skip();
                if (i_ >= s_.size() || s_[i_] != '"') return fail(err, "Expected a string key");
                Node child;
                if (!stringBody(child.key, err)) return false;
                skip();
                if (i_ >= s_.size() || s_[i_] != ':') return fail(err, "Expected ':'");
                ++i_;
                skip();
                if (!value(child, err)) return false;
                n.children.push_back(std::move(child));
                skip();
                if (i_ < s_.size() && s_[i_] == ',') { ++i_; continue; }
                if (i_ < s_.size() && s_[i_] == '}') return ++i_, true;
                return fail(err, "Expected ',' or '}'");
            }
        }
        if (c == '[') {
            n.type = Node::Array;
            ++i_;
            skip();
            if (i_ < s_.size() && s_[i_] == ']') return ++i_, true;
            for (;;) {
                skip();
                Node child;
                if (!value(child, err)) return false;
                n.children.push_back(std::move(child));
                skip();
                if (i_ < s_.size() && s_[i_] == ',') { ++i_; continue; }
                if (i_ < s_.size() && s_[i_] == ']') return ++i_, true;
                return fail(err, "Expected ',' or ']'");
            }
        }
        if (c == '"') {
            n.type = Node::String;
            return stringBody(n.text, err);
        }
        if (literal("true")) { n.type = Node::Bool; n.text = "true"; return true; }
        if (literal("false")) { n.type = Node::Bool; n.text = "false"; return true; }
        if (literal("null")) { n.type = Node::Null; n.text = "null"; return true; }
        if (c == '-' || (c >= '0' && c <= '9')) {
            const size_t start = i_;
            if (s_[i_] == '-') ++i_;
            while (i_ < s_.size() && (std::isdigit(static_cast<unsigned char>(s_[i_])) || s_[i_] == '.' || s_[i_] == 'e' ||
                                      s_[i_] == 'E' || s_[i_] == '+' || s_[i_] == '-')) ++i_;
            n.type = Node::Number;
            n.text = s_.substr(start, i_ - start);
            char* end = nullptr;
            std::strtod(n.text.c_str(), &end);
            if (n.text == "-" || (end && *end != '\0')) { i_ = start; return fail(err, "Invalid number"); }
            return true;
        }
        return fail(err, "Unexpected character");
    }

    const std::string& s_;
    size_t i_ = 0;
};

std::string scalar(const Node& n) {
    switch (n.type) {
        case Node::String: return "\"" + n.text + "\"";
        default: return n.text;
    }
}

void write(const Node& n, std::string& out, bool pretty, int depth, const std::string& indent) {
    auto line = [&](int d) {
        if (!pretty) return;
        out += '\n';
        for (int i = 0; i < d; ++i) out += indent;
    };
    if (n.type == Node::Object || n.type == Node::Array) {
        const char open = n.type == Node::Object ? '{' : '[';
        const char close = n.type == Node::Object ? '}' : ']';
        out += open;
        if (n.children.empty()) { out += close; return; }
        for (size_t i = 0; i < n.children.size(); ++i) {
            if (i) out += ',';
            line(depth + 1);
            if (n.type == Node::Object) out += "\"" + n.children[i].key + (pretty ? "\": " : "\":");
            write(n.children[i], out, pretty, depth + 1, indent);
        }
        line(depth);
        out += close;
    } else {
        out += scalar(n);
    }
}

std::string render(const Node& n, bool pretty) {
    std::string out;
    write(n, out, pretty, 0, "    ");
    return out;
}

// Texto a trabalhar: a seleção, ou o documento inteiro quando nada está selecionado.
std::string source(HWND view, bool& selection) {
    selection = qp::hasSelection(view);
    return selection ? qp::selectedText(view) : qp::allText(view);
}

bool load(Node& root, std::string& text, bool& selection, bool report) {
    HWND view = qp::currentView(g_nppData);
    text = source(view, selection);
    ParseError err;
    if (Parser(text).parse(root, err)) return true;
    if (report) {
        const size_t base = selection ? static_cast<size_t>(qp::sci(view, SCI_GETSELECTIONSTART)) : 0;
        const size_t pos = base + err.offset;
        qp::sci(view, SCI_GOTOPOS, pos);
        const LRESULT line = qp::sci(view, SCI_LINEFROMPOSITION, pos);
        const LRESULT col = static_cast<LRESULT>(pos) - qp::sci(view, SCI_POSITIONFROMLINE, static_cast<WPARAM>(line));
        qp::message(g_nppData, "Invalid JSON at line " + std::to_string(line + 1) + ", column " + std::to_string(col + 1) + ":\n" + err.message,
                    "JSON Viewer");
    }
    return false;
}

void replaceSource(HWND view, bool selection, const std::string& text) {
    if (selection) {
        qp::replaceSelection(view, text);
    } else {
        qp::sci(view, SCI_SETTEXT, 0, reinterpret_cast<LPARAM>(text.c_str()));
    }
}

void formatJson() {
    Node root; std::string text; bool selection = false;
    if (!load(root, text, selection, true)) return;
    replaceSource(qp::currentView(g_nppData), selection, render(root, true));
}

void minifyJson() {
    Node root; std::string text; bool selection = false;
    if (!load(root, text, selection, true)) return;
    replaceSource(qp::currentView(g_nppData), selection, render(root, false));
}

void validateJson() {
    Node root; std::string text; bool selection = false;
    if (load(root, text, selection, true)) qp::message(g_nppData, "The JSON is valid.", "JSON Viewer");
}

void fillTree(QTreeWidgetItem* parent, const Node& n) {
    for (const Node& child : n.children) {
        QTreeWidgetItem* item = new QTreeWidgetItem(parent);
        const QString key = QString::fromUtf8(child.key.c_str());
        QString label;
        switch (child.type) {
            case Node::Object: label = QString("{ } %1 (%2)").arg(key.isEmpty() ? "object" : key).arg(child.children.size()); break;
            case Node::Array: label = QString("[ ] %1 (%2)").arg(key.isEmpty() ? "array" : key).arg(child.children.size()); break;
            default: label = (key.isEmpty() ? QString() : key + ": ") + QString::fromUtf8(scalar(child).c_str()); break;
        }
        item->setText(0, label);
        fillTree(item, child);
    }
}

QPointer<QDialog> g_tree;

void showTree() {
    Node root; std::string text; bool selection = false;
    if (!load(root, text, selection, true)) return;
    if (!g_tree) {
        g_tree = new QDialog(nullptr);
        g_tree->setWindowTitle("JSON Viewer");
        g_tree->resize(480, 560);
        QVBoxLayout* layout = new QVBoxLayout(g_tree);
        QLineEdit* filter = new QLineEdit(g_tree);
        filter->setPlaceholderText("Filter");
        QTreeWidget* tree = new QTreeWidget(g_tree);
        tree->setObjectName("jsonTree");
        tree->setHeaderHidden(true);
        layout->addWidget(filter);
        layout->addWidget(tree);
        QObject::connect(filter, &QLineEdit::textChanged, tree, [tree](const QString& t) {
            std::function<bool(QTreeWidgetItem*)> apply = [&](QTreeWidgetItem* item) {
                bool any = t.isEmpty() || item->text(0).contains(t, Qt::CaseInsensitive);
                for (int i = 0; i < item->childCount(); ++i) any = apply(item->child(i)) || any;
                item->setHidden(!any);
                return any;
            };
            for (int i = 0; i < tree->topLevelItemCount(); ++i) apply(tree->topLevelItem(i));
        });
    }
    QTreeWidget* tree = g_tree->findChild<QTreeWidget*>("jsonTree");
    tree->clear();
    QTreeWidgetItem* top = new QTreeWidgetItem(tree);
    top->setText(0, root.type == Node::Array ? "[ ] root" : root.type == Node::Object ? "{ } root" : QString::fromUtf8(scalar(root).c_str()));
    fillTree(top, root);
    tree->expandToDepth(1);
    g_tree->show();
    g_tree->raise();
}

void copyPath() {  // caminho da chave sob o cursor, como $.a.b[0]
    HWND view = qp::currentView(g_nppData);
    const std::string all = qp::allText(view);
    const size_t caret = static_cast<size_t>(qp::sci(view, SCI_GETCURRENTPOS));
    std::vector<std::string> path;  // pilha de contêineres: ".chave" ou "[n]"
    std::vector<int> counters;
    std::string pendingKey;
    bool inString = false;
    std::string current;
    for (size_t i = 0; i < caret && i < all.size(); ++i) {
        const char c = all[i];
        if (inString) {
            if (c == '\\') { ++i; continue; }
            if (c == '"') inString = false; else current += c;
            continue;
        }
        if (c == '"') { inString = true; current.clear(); }
        else if (c == ':') { pendingKey = current; if (!path.empty()) path.back() = "." + pendingKey; }
        else if (c == '{') { path.push_back(""); counters.push_back(-1); }
        else if (c == '[') { path.push_back("[0]"); counters.push_back(0); }
        else if (c == '}' || c == ']') { if (!path.empty()) { path.pop_back(); counters.pop_back(); } }
        else if (c == ',' && !path.empty() && counters.back() >= 0) { counters.back()++; path.back() = "[" + std::to_string(counters.back()) + "]"; }
    }
    std::string result = "$";
    for (const std::string& p : path) result += p;
    qp::message(g_nppData, result, "JSON path");
}

void about() {
    qp::message(g_nppData, "JSON Viewer\nFormatar, compactar, validar e navegar em árvore, mantendo a ordem das chaves.", "JSON Viewer");
}

FuncItem* funcs() {
    static bool ready = false;
    if (!ready) {
        const struct { const wchar_t* name; PFUNCPLUGINCMD func; } items[kCount] = {
            {L"Format JSON", formatJson}, {L"Minify JSON", minifyJson}, {L"Validate JSON", validateJson},
            {L"Show tree", showTree}, {L"Show path at cursor", copyPath}, {L"-SEPARATOR-", nullptr}, {L"About", about}};
        for (int i = 0; i < kCount; ++i) qp::setItem(g_funcs[i], items[i].name, items[i].func);
        ready = true;
    }
    return g_funcs;
}

}  // namespace

QUILL_PLUGIN_BASE_EXPORTS(L"JSON Viewer", kCount, funcs)

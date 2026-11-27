// Compare para o Quill: diferenças por linha entre dois documentos abertos, ou entre o documento e o arquivo no disco.
//
// Marca em verde as linhas só do segundo texto, em vermelho as só do primeiro e em amarelo as que mudaram.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include <QFile>
#include <QInputDialog>
#include <QStringList>

#include <algorithm>
#include <string>
#include <unordered_map>
#include <vector>

#include "../common/PluginHelpers.h"

namespace {

NppData g_nppData;
constexpr int kCount = 8;
FuncItem g_funcs[kCount];

int g_markerAdded = -1;
int g_markerRemoved = -1;
int g_markerChanged = -1;

std::vector<std::string> splitLines(const std::string& text) {
    std::vector<std::string> lines;
    size_t pos = 0;
    while (pos <= text.size()) {
        size_t end = text.find('\n', pos);
        if (end == std::string::npos) end = text.size();
        std::string line = text.substr(pos, end - pos);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        lines.push_back(std::move(line));
        pos = end + 1;
    }
    if (!lines.empty() && lines.back().empty() && !text.empty() && text.back() == '\n') lines.pop_back();
    if (text.empty()) lines.clear();
    return lines;
}

struct Hunk {
    int aStart, aCount;  // linhas do primeiro texto (base 0)
    int bStart, bCount;  // linhas do segundo
};

// Diferenças por linha: o que sobra depois do prefixo e do sufixo iguais passa por uma tabela de maior subsequência comum.
std::vector<Hunk> diffLines(const std::vector<std::string>& a, const std::vector<std::string>& b) {
    std::vector<Hunk> hunks;
    int prefix = 0;
    while (prefix < static_cast<int>(a.size()) && prefix < static_cast<int>(b.size()) && a[static_cast<size_t>(prefix)] == b[static_cast<size_t>(prefix)]) ++prefix;
    int suffix = 0;
    while (suffix < static_cast<int>(a.size()) - prefix && suffix < static_cast<int>(b.size()) - prefix &&
           a[a.size() - 1 - static_cast<size_t>(suffix)] == b[b.size() - 1 - static_cast<size_t>(suffix)]) ++suffix;
    const int n = static_cast<int>(a.size()) - prefix - suffix;
    const int m = static_cast<int>(b.size()) - prefix - suffix;
    if (n == 0 && m == 0) return hunks;
    if (n == 0 || m == 0 || static_cast<long long>(n) * m > 6000000LL) {  // vazio de um lado, ou grande demais para a tabela
        hunks.push_back({prefix, n, prefix, m});
        return hunks;
    }
    std::vector<unsigned> table(static_cast<size_t>(n + 1) * static_cast<size_t>(m + 1), 0);
    auto at = [&](int i, int j) -> unsigned& { return table[static_cast<size_t>(i) * static_cast<size_t>(m + 1) + static_cast<size_t>(j)]; };
    for (int i = n - 1; i >= 0; --i) {
        for (int j = m - 1; j >= 0; --j) {
            at(i, j) = a[static_cast<size_t>(prefix + i)] == b[static_cast<size_t>(prefix + j)] ? at(i + 1, j + 1) + 1
                                                                                                 : std::max(at(i + 1, j), at(i, j + 1));
        }
    }
    int i = 0, j = 0;
    while (i < n || j < m) {
        if (i < n && j < m && a[static_cast<size_t>(prefix + i)] == b[static_cast<size_t>(prefix + j)]) {
            ++i;
            ++j;
            continue;
        }
        Hunk h{prefix + i, 0, prefix + j, 0};
        while ((i < n || j < m) && !(i < n && j < m && a[static_cast<size_t>(prefix + i)] == b[static_cast<size_t>(prefix + j)])) {
            if (j >= m || (i < n && at(i + 1, j) >= at(i, j + 1))) {
                ++i;
                ++h.aCount;
            } else {
                ++j;
                ++h.bCount;
            }
        }
        hunks.push_back(h);
    }
    return hunks;
}

void ensureMarkers() {
    if (g_markerAdded >= 0) return;
    int first = 0;
    SendMessage(g_nppData._nppHandle, NPPM_ALLOCATEMARKER, 3, reinterpret_cast<LPARAM>(&first));
    g_markerAdded = first;
    g_markerRemoved = first + 1;
    g_markerChanged = first + 2;
}

void defineMarkers(HWND view) {
    ensureMarkers();
    const int ids[] = {g_markerAdded, g_markerRemoved, g_markerChanged};
    const int colors[] = {0xC8F0C8, 0xC8C8FF, 0xAAF0FF};  // verde, vermelho e amarelo claros (0xBBGGRR)
    for (int k = 0; k < 3; ++k) {
        qp::sci(view, SCI_MARKERDEFINE, static_cast<WPARAM>(ids[k]), SC_MARK_BACKGROUND);
        qp::sci(view, SCI_MARKERSETBACK, static_cast<WPARAM>(ids[k]), colors[k]);
    }
}

int markerMask() { return (1 << g_markerAdded) | (1 << g_markerRemoved) | (1 << g_markerChanged); }

void clearMarks(HWND view) {
    if (g_markerAdded < 0) return;
    for (int id : {g_markerAdded, g_markerRemoved, g_markerChanged}) qp::sci(view, SCI_MARKERDELETEALL, static_cast<WPARAM>(id));
}

int openCount() { return static_cast<int>(SendMessage(g_nppData._nppHandle, NPPM_GETNBOPENFILES, 0, 0)); }
int currentIndex() { return static_cast<int>(SendMessage(g_nppData._nppHandle, NPPM_GETCURRENTDOCINDEX, 0, 0)); }
void activate(int index) { SendMessage(g_nppData._nppHandle, NPPM_ACTIVATEDOC, 0, index); }

std::string titleOf(int index) {
    wchar_t buffer[4096] = {};
    SendMessage(g_nppData._nppHandle, NPPM_GETFULLPATHFROMBUFFERID, static_cast<WPARAM>(index), reinterpret_cast<LPARAM>(buffer));
    const std::string path = quill::wide_to_utf8(buffer);
    return path.empty() ? "Untitled " + std::to_string(index + 1) : path;
}

void report(const std::vector<Hunk>& hunks) {
    if (hunks.empty()) qp::message(g_nppData, "The texts are identical.", "Compare");
    else qp::message(g_nppData, std::to_string(hunks.size()) + " difference block(s) found.", "Compare");
}

// Compara o documento atual com outro aberto (o único outro, ou o que o usuário escolher).
void compareWithOpen() {
    const int total = openCount();
    if (total < 2) {
        qp::message(g_nppData, "Open a second document to compare.", "Compare");
        return;
    }
    const int first = currentIndex();
    int second = -1;
    if (total == 2) {
        second = 1 - first;
    } else {
        QStringList names;
        std::vector<int> indices;
        for (int i = 0; i < total; ++i) {
            if (i == first) continue;
            names << QString::fromStdString(titleOf(i));
            indices.push_back(i);
        }
        bool ok = false;
        const QString choice = QInputDialog::getItem(nullptr, "Compare", "Compare the current document with:", names, 0, false, &ok);
        if (!ok) return;
        second = indices[static_cast<size_t>(names.indexOf(choice))];
    }
    HWND view = qp::currentView(g_nppData);
    const std::string textA = qp::allText(view);
    activate(second);
    const std::string textB = qp::allText(view);
    const std::vector<Hunk> hunks = diffLines(splitLines(textA), splitLines(textB));
    defineMarkers(view);
    clearMarks(view);
    // O segundo documento (ativo agora) recebe as marcas de "só no segundo" e "alterado".
    for (const Hunk& h : hunks) {
        const bool changed = h.aCount > 0 && h.bCount > 0;
        for (int k = 0; k < h.bCount; ++k) qp::sci(view, SCI_MARKERADD, static_cast<WPARAM>(h.bStart + k), changed ? g_markerChanged : g_markerAdded);
    }
    activate(first);
    defineMarkers(view);
    clearMarks(view);
    for (const Hunk& h : hunks) {
        const bool changed = h.aCount > 0 && h.bCount > 0;
        for (int k = 0; k < h.aCount; ++k) qp::sci(view, SCI_MARKERADD, static_cast<WPARAM>(h.aStart + k), changed ? g_markerChanged : g_markerRemoved);
    }
    report(hunks);
}

// Compara o texto do editor com o que está salvo no arquivo.
void compareWithDisk() {
    const std::string path = qp::currentPath(g_nppData);
    if (path.empty()) {
        qp::message(g_nppData, "Save the document first: there is no file on disk to compare with.", "Compare");
        return;
    }
    QFile file(QString::fromStdString(path));
    if (!file.open(QIODevice::ReadOnly)) {
        qp::message(g_nppData, "Could not read " + path, "Compare");
        return;
    }
    const std::string disk = file.readAll().toStdString();
    HWND view = qp::currentView(g_nppData);
    const std::vector<Hunk> hunks = diffLines(splitLines(disk), splitLines(qp::allText(view)));
    defineMarkers(view);
    clearMarks(view);
    // Aqui o "primeiro texto" é o disco: as linhas só do editor são as novas (verde), as só do disco não existem no editor.
    for (const Hunk& h : hunks) {
        const bool changed = h.aCount > 0 && h.bCount > 0;
        for (int k = 0; k < h.bCount; ++k) qp::sci(view, SCI_MARKERADD, static_cast<WPARAM>(h.bStart + k), changed ? g_markerChanged : g_markerAdded);
    }
    report(hunks);
}

void clearCompare() {
    const int total = openCount();
    const int back = currentIndex();
    HWND view = qp::currentView(g_nppData);
    for (int i = 0; i < total; ++i) {
        activate(i);
        clearMarks(view);
    }
    activate(back);
}

void jump(bool forward) {
    if (g_markerAdded < 0) return;
    HWND view = qp::currentView(g_nppData);
    const int mask = markerMask();
    LRESULT line = qp::sci(view, SCI_LINEFROMPOSITION, static_cast<WPARAM>(qp::sci(view, SCI_GETCURRENTPOS)));
    const LRESULT lines = qp::sci(view, SCI_GETLINECOUNT);
    auto marked = [&](LRESULT l) { return l >= 0 && l < lines && (qp::sci(view, SCI_MARKERGET, static_cast<WPARAM>(l)) & mask) != 0; };
    if (forward) {
        while (marked(line)) ++line;  // sai do bloco atual
        const LRESULT next = qp::sci(view, SCI_MARKERNEXT, static_cast<WPARAM>(line), mask);
        if (next >= 0) qp::sci(view, SCI_GOTOLINE, static_cast<WPARAM>(next));
    } else {
        while (marked(line)) --line;
        const LRESULT prev = line < 0 ? -1 : qp::sci(view, SCI_MARKERPREVIOUS, static_cast<WPARAM>(line), mask);
        if (prev >= 0) {
            LRESULT start = prev;
            while (marked(start - 1)) --start;  // início do bloco
            qp::sci(view, SCI_GOTOLINE, static_cast<WPARAM>(start));
        }
    }
}

void nextDiff() { jump(true); }
void prevDiff() { jump(false); }

void about() {
    qp::message(g_nppData, "Compare\nDiferenças por linha entre dois documentos ou entre o documento e o arquivo salvo.", "Compare");
}

FuncItem* funcs() {
    static bool ready = false;
    if (!ready) {
        const struct { const wchar_t* name; PFUNCPLUGINCMD func; } items[kCount] = {
            {L"Compare with another document", compareWithOpen}, {L"Compare with the saved file", compareWithDisk},
            {L"Next difference", nextDiff}, {L"Previous difference", prevDiff}, {L"Clear compare", clearCompare},
            {L"-SEPARATOR-", nullptr}, {L"About", about}, {L"-SEPARATOR-", nullptr}};
        for (int i = 0; i < kCount; ++i) qp::setItem(g_funcs[i], items[i].name, items[i].func);
        ready = true;
    }
    return g_funcs;
}

}  // namespace

QUILL_PLUGIN_BASE_EXPORTS(L"Compare", kCount - 1, funcs)

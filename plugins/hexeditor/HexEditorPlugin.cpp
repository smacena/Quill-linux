// Editor hexadecimal para o Quill: mostra o documento em hexadecimal e converte de volta.
//
// "View in HEX" abre um documento novo com o despejo: deslocamento, 16 bytes em hexadecimal e o texto ao lado.
// Os bytes de um dígito podem ser editados ali; "HEX to text" abre um documento novo com o resultado.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include <QFile>
#include <QFileDialog>
#include <QInputDialog>

#include <cstdio>
#include <string>

#include "../common/PluginHelpers.h"

namespace {

NppData g_nppData;
constexpr int kCount = 7;
FuncItem g_funcs[kCount];
std::string g_lastSource;  // arquivo de onde veio o último despejo

std::string dump(const std::string& bytes) {
    std::string out;
    char buf[32];
    for (size_t offset = 0; offset < bytes.size(); offset += 16) {
        std::snprintf(buf, sizeof buf, "%08zX  ", offset);
        out += buf;
        for (size_t i = 0; i < 16; ++i) {
            if (offset + i < bytes.size()) {
                std::snprintf(buf, sizeof buf, "%02X ", static_cast<unsigned char>(bytes[offset + i]));
                out += buf;
            } else {
                out += "   ";
            }
            if (i == 7) out += ' ';
        }
        out += " |";
        for (size_t i = 0; i < 16 && offset + i < bytes.size(); ++i) {
            const unsigned char c = static_cast<unsigned char>(bytes[offset + i]);
            out += (c >= 0x20 && c < 0x7F) ? static_cast<char>(c) : '.';
        }
        out += "|\n";
    }
    return out;
}

int hexDigit(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

// Lê o despejo: a coluna do deslocamento e a do texto (depois de '|') são ignoradas.
bool parseDump(const std::string& text, std::string& bytes) {
    size_t pos = 0;
    while (pos < text.size()) {
        size_t end = text.find('\n', pos);
        if (end == std::string::npos) end = text.size();
        std::string line = text.substr(pos, end - pos);
        pos = end + 1;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        const size_t bar = line.find('|');
        if (bar != std::string::npos) line.resize(bar);
        const size_t gap = line.find("  ");  // depois do deslocamento
        if (gap == std::string::npos) return false;
        for (size_t i = gap; i < line.size();) {
            if (line[i] == ' ') { ++i; continue; }
            const int hi = hexDigit(line[i]);
            const int lo = i + 1 < line.size() ? hexDigit(line[i + 1]) : -1;
            if (hi < 0 || lo < 0) return false;
            bytes.push_back(static_cast<char>(hi * 16 + lo));
            i += 2;
        }
    }
    return true;
}

// Sem seleção e com o documento salvo e sem alterações, o despejo vem dos bytes do arquivo (não do texto decodificado).
void viewInHex() {
    HWND view = qp::currentView(g_nppData);
    std::string bytes;
    const std::string path = qp::currentPath(g_nppData);
    const bool modified = SendMessage(g_nppData._nppHandle, NPPM_GETCURRENTDOCINDEX, 0, 0) >= 0 && qp::sci(view, SCI_GETMODIFY) != 0;
    if (!qp::hasSelection(view) && !path.empty() && !modified) {
        QFile file(QString::fromStdString(path));
        if (file.open(QIODevice::ReadOnly)) bytes = file.readAll().toStdString();
        else bytes = qp::allText(view);
        g_lastSource = path;
    } else {
        bytes = qp::hasSelection(view) ? qp::selectedText(view) : qp::allText(view);
    }
    qp::newDocumentWithText(g_nppData, dump(bytes));
}

// Grava os bytes do despejo num arquivo (por padrão, o de onde ele veio): edição direta dos bytes.
void hexToFile() {
    HWND view = qp::currentView(g_nppData);
    const std::string text = qp::hasSelection(view) ? qp::selectedText(view) : qp::allText(view);
    std::string bytes;
    if (!parseDump(text, bytes)) {
        qp::message(g_nppData, "This is not a hex dump made by \"View in HEX\".", "Hex Editor");
        return;
    }
    QString target = QString::fromLocal8Bit(qgetenv("QUILL_HEXEDITOR_FILE"));
    if (target.isEmpty()) target = QFileDialog::getSaveFileName(nullptr, "Write the bytes to", QString::fromStdString(g_lastSource));
    if (target.isEmpty()) return;
    QFile out(target);
    if (!out.open(QIODevice::WriteOnly | QIODevice::Truncate) || out.write(bytes.data(), static_cast<qint64>(bytes.size())) != static_cast<qint64>(bytes.size())) {
        qp::message(g_nppData, "Could not write " + target.toStdString(), "Hex Editor");
        return;
    }
    if (qgetenv("QUILL_HEXEDITOR_FILE").isEmpty()) qp::message(g_nppData, std::to_string(bytes.size()) + " byte(s) written to " + target.toStdString(), "Hex Editor");
}

void hexToText() {
    HWND view = qp::currentView(g_nppData);
    const std::string text = qp::hasSelection(view) ? qp::selectedText(view) : qp::allText(view);
    std::string bytes;
    if (!parseDump(text, bytes)) {
        qp::message(g_nppData, "This is not a hex dump made by \"View in HEX\".", "Hex Editor");
        return;
    }
    qp::newDocumentWithText(g_nppData, bytes);
}

// Vai até um deslocamento (hexadecimal) do despejo: põe o cursor sobre o byte.
void gotoOffset() {
    bool ok = false;
    const QString value = QInputDialog::getText(nullptr, "Go to offset", "Offset (hex):", QLineEdit::Normal, "0", &ok);
    if (!ok) return;
    const unsigned long long offset = value.toULongLong(&ok, 16);
    if (!ok) return;
    HWND view = qp::currentView(g_nppData);
    const LRESULT line = static_cast<LRESULT>(offset / 16);
    const LRESULT start = qp::sci(view, SCI_POSITIONFROMLINE, static_cast<WPARAM>(line));
    const size_t column = 10 + (offset % 16) * 3 + (offset % 16 >= 8 ? 1 : 0);
    qp::sci(view, SCI_GOTOPOS, static_cast<WPARAM>(start) + column);
}

void about() {
    qp::message(g_nppData, "Hex Editor\nMostra o texto em hexadecimal e converte de volta.", "Hex Editor");
}

FuncItem* funcs() {
    static bool ready = false;
    if (!ready) {
        const struct { const wchar_t* name; PFUNCPLUGINCMD func; } items[kCount] = {
            {L"View in HEX", viewInHex}, {L"HEX to text (new document)", hexToText}, {L"Write HEX bytes to a file...", hexToFile}, {L"Go to offset...", gotoOffset},
            {L"-SEPARATOR-", nullptr}, {L"About", about}, {L"-SEPARATOR-", nullptr}};
        for (int i = 0; i < kCount; ++i) qp::setItem(g_funcs[i], items[i].name, items[i].func);
        ready = true;
    }
    return g_funcs;
}

}  // namespace

QUILL_PLUGIN_BASE_EXPORTS(L"Hex Editor", kCount - 1, funcs)

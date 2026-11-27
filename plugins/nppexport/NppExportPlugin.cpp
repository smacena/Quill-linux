// NppExport para o Quill: exporta o texto com o realce de sintaxe para HTML e RTF, em arquivo ou na área de transferência.
//
// Equivalente do plugin NppExport do Notepad++ (https://github.com/chcg/NPP_ExportPlugin, GPL): o mesmo conjunto de
// comandos, reescrito sobre o Scintilla e o Qt. Exporta a seleção, ou o documento inteiro quando não há seleção.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include <QApplication>
#include <QClipboard>
#include <QColor>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QMimeData>
#include <QString>

#include <map>
#include <set>
#include <string>

#include <QSettings>
#include "../common/PluginHelpers.h"

namespace {

NppData g_nppData;
constexpr int kCount = 10;
FuncItem g_funcs[kCount];

// Opções (como as do NppExport): guardadas nas configurações do Quill.
bool option(const char* key, bool def) { return QSettings("Quill", "Quill").value(QString("nppexport/") + key, def).toBool(); }
void toggleOption(const char* key, bool def) { QSettings("Quill", "Quill").setValue(QString("nppexport/") + key, !option(key, def)); }
void toggleLineNumbers() { toggleOption("lineNumbers", false); }
void toggleIgnoreSelection() { toggleOption("ignoreSelection", false); }

struct StyleInfo {
    int fore = 0;  // 0xBBGGRR do Scintilla
    int back = 0xFFFFFF;
    bool bold = false, italic = false, underline = false;
    std::string font;
    int size = 10;
};

// Texto (selecionado ou todo) com o estilo de cada byte.
struct Snapshot {
    std::string text;
    std::string styles;
    std::map<int, StyleInfo> info;
    int tabSize = 4;
};

QColor toColor(int bgr) { return QColor(bgr & 0xFF, (bgr >> 8) & 0xFF, (bgr >> 16) & 0xFF); }

Snapshot capture() {
    Snapshot snap;
    HWND view = qp::currentView(g_nppData);
    const bool selection = qp::hasSelection(view) && !option("ignoreSelection", false);
    LRESULT start = 0, end = qp::sci(view, SCI_GETLENGTH);
    if (selection) {
        start = qp::sci(view, SCI_GETSELECTIONSTART);
        end = qp::sci(view, SCI_GETSELECTIONEND);
        if (end < start) std::swap(start, end);
    }
    const std::string all = qp::allText(view);
    snap.text = all.substr(static_cast<size_t>(start), static_cast<size_t>(end - start));
    snap.tabSize = static_cast<int>(qp::sci(view, SCI_GETTABWIDTH));
    std::set<int> used;
    snap.styles.resize(snap.text.size());
    for (size_t i = 0; i < snap.text.size(); ++i) {
        const int style = static_cast<int>(qp::sci(view, SCI_GETSTYLEAT, static_cast<WPARAM>(start) + i));
        snap.styles[i] = static_cast<char>(style);
        used.insert(style);
    }
    used.insert(STYLE_DEFAULT);
    for (int style : used) {
        StyleInfo si;
        si.fore = static_cast<int>(qp::sci(view, SCI_STYLEGETFORE, static_cast<WPARAM>(style)));
        si.back = static_cast<int>(qp::sci(view, SCI_STYLEGETBACK, static_cast<WPARAM>(style)));
        si.bold = qp::sci(view, SCI_STYLEGETBOLD, static_cast<WPARAM>(style)) != 0;
        si.italic = qp::sci(view, SCI_STYLEGETITALIC, static_cast<WPARAM>(style)) != 0;
        si.underline = qp::sci(view, SCI_STYLEGETUNDERLINE, static_cast<WPARAM>(style)) != 0;
        si.size = static_cast<int>(qp::sci(view, SCI_STYLEGETSIZE, static_cast<WPARAM>(style)));
        char font[128] = {};
        qp::sci(view, SCI_STYLEGETFONT, static_cast<WPARAM>(style), reinterpret_cast<LPARAM>(font));
        si.font = font;
        snap.info[style] = si;
    }
    return snap;
}

QString htmlEscape(const QString& s) {
    QString out;
    for (const QChar c : s) {
        if (c == '<') out += "&lt;";
        else if (c == '>') out += "&gt;";
        else if (c == '&') out += "&amp;";
        else out += c;
    }
    return out;
}

QString buildHtml(const Snapshot& snap) {
    const StyleInfo& def = snap.info.at(STYLE_DEFAULT);
    QString css;
    for (const auto& [style, si] : snap.info) {
        css += QString(".s%1 { color: %2; background-color: %3;%4%5%6 }\n")
                   .arg(style).arg(toColor(si.fore).name()).arg(toColor(si.back).name())
                   .arg(si.bold ? " font-weight: bold;" : "").arg(si.italic ? " font-style: italic;" : "")
                   .arg(si.underline ? " text-decoration: underline;" : "");
    }
    QString body;
    size_t i = 0;
    while (i < snap.text.size()) {
        size_t j = i;
        while (j < snap.text.size() && snap.styles[j] == snap.styles[i]) ++j;
        const int style = static_cast<unsigned char>(snap.styles[i]);
        body += QString("<span class=\"s%1\">%2</span>").arg(style).arg(htmlEscape(QString::fromUtf8(snap.text.data() + i, static_cast<int>(j - i))));
        i = j;
    }
    if (option("lineNumbers", false)) {  // número antes de cada linha
        const QStringList lines = body.split('\n');
        QString numbered;
        const int width = QString::number(lines.size()).size();
        for (int n = 0; n < lines.size(); ++n) numbered += QString("<span class=\"ln\">%1 </span>").arg(n + 1, width) + lines[n] + (n + 1 < lines.size() ? "\n" : "");
        body = numbered;
        css += ".ln { color: #808080; }\n";
    }
    return QString("<!DOCTYPE html>\n<html>\n<head>\n<meta http-equiv=\"Content-Type\" content=\"text/html; charset=UTF-8\">\n"
                   "<title>Exported from Quill</title>\n<style type=\"text/css\">\n"
                   "pre { font-family: '%1'; font-size: %2pt; margin: 0; tab-size: %3; }\n%4</style>\n</head>\n<body>\n"
                   "<pre class=\"s%5\">%6</pre>\n</body>\n</html>\n")
        .arg(QString::fromStdString(def.font.empty() ? "monospace" : def.font)).arg(def.size).arg(snap.tabSize).arg(css)
        .arg(STYLE_DEFAULT).arg(body);
}

QString rtfEscape(const QString& s, const Snapshot& snap) {
    QString out;
    for (const QChar c : s) {
        const ushort u = c.unicode();
        if (u == '\\' || u == '{' || u == '}') out += QString("\\") + c;
        else if (u == '\n') out += "\\par\n";
        else if (u == '\r') continue;
        else if (u == '\t') out += QString("\\tab ");
        else if (u < 0x80 && u >= 0x20) out += c;
        else if (u >= 0x80) out += QString("\\u%1?").arg(static_cast<short>(u));
    }
    (void)snap;
    return out;
}

QString buildRtf(const Snapshot& snap) {
    // Tabela de fontes e de cores: a cor 0 é a automática; cada estilo usa duas (texto e fundo).
    std::map<std::string, int> fonts;
    std::vector<QColor> colors;
    auto colorIndex = [&colors](const QColor& c) {
        for (size_t i = 0; i < colors.size(); ++i) if (colors[i] == c) return static_cast<int>(i) + 1;
        colors.push_back(c);
        return static_cast<int>(colors.size());
    };
    for (const auto& [style, si] : snap.info) {
        (void)style;
        if (!fonts.count(si.font)) fonts[si.font] = static_cast<int>(fonts.size());
        colorIndex(toColor(si.fore));
        colorIndex(toColor(si.back));
    }
    QString out = "{\\rtf1\\ansi\\deff0\n{\\fonttbl";
    for (const auto& [name, id] : fonts) out += QString("{\\f%1\\fmodern %2;}").arg(id).arg(QString::fromStdString(name.empty() ? "Courier New" : name));
    out += "}\n{\\colortbl;";
    for (const QColor& c : colors) out += QString("\\red%1\\green%2\\blue%3;").arg(c.red()).arg(c.green()).arg(c.blue());
    out += "}\n";
    size_t i = 0;
    while (i < snap.text.size()) {
        size_t j = i;
        while (j < snap.text.size() && snap.styles[j] == snap.styles[i]) ++j;
        const StyleInfo& si = snap.info.at(static_cast<unsigned char>(snap.styles[i]));
        out += QString("\\f%1\\fs%2\\cf%3\\highlight%4%5%6%7 ").arg(fonts[si.font]).arg(si.size * 2).arg(colorIndex(toColor(si.fore)))
                   .arg(colorIndex(toColor(si.back))).arg(si.bold ? "\\b" : "\\b0").arg(si.italic ? "\\i" : "\\i0")
                   .arg(si.underline ? "\\ul" : "\\ulnone");
        out += rtfEscape(QString::fromUtf8(snap.text.data() + i, static_cast<int>(j - i)), snap);
        i = j;
    }
    out += "}\n";
    return out;
}

// Caminho do arquivo exportado: ao lado do documento; sem nome, pergunta onde salvar.
QString targetPath(const char* extension) {
    const std::string path = qp::currentPath(g_nppData);
    if (!path.empty()) return QString::fromStdString(path) + extension;
    if (std::getenv("QUILL_HEADLESS")) return {};
    return QFileDialog::getSaveFileName(nullptr, "Export", QString("untitled") + extension);
}

void exportFile(bool html) {
    const Snapshot snap = capture();
    if (snap.text.empty()) return;
    const QString path = targetPath(html ? ".html" : ".rtf");
    if (path.isEmpty()) return;
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        qp::message(g_nppData, "Could not write " + path.toStdString(), "NppExport");
        return;
    }
    file.write((html ? buildHtml(snap) : buildRtf(snap)).toUtf8());
    qp::message(g_nppData, "Exported to " + path.toStdString(), "NppExport");
}

void copyToClipboard(bool html, bool rtf) {
    const Snapshot snap = capture();
    if (snap.text.empty()) return;
    QMimeData* data = new QMimeData;
    data->setText(QString::fromUtf8(snap.text.data(), static_cast<int>(snap.text.size())));
    if (html) data->setHtml(buildHtml(snap));
    if (rtf) data->setData("text/rtf", buildRtf(snap).toUtf8());
    QApplication::clipboard()->setMimeData(data);
}

void toRtf() { exportFile(false); }
void toHtml() { exportFile(true); }
void toAll() { exportFile(false); exportFile(true); }
void copyRtf() { copyToClipboard(false, true); }
void copyHtml() { copyToClipboard(true, false); }
void copyAll() { copyToClipboard(true, true); }

void about() {
    qp::message(g_nppData, "NppExport\nExporta o texto com o realce para RTF e HTML.\n\nEquivalente do plugin NppExport do Notepad++ (GPL).",
                "NppExport");
}

FuncItem* funcs() {
    static bool ready = false;
    if (!ready) {
        const struct { const wchar_t* name; PFUNCPLUGINCMD func; } items[kCount] = {
            {L"Export to RTF", toRtf}, {L"Export to HTML", toHtml}, {L"Export all formats", toAll}, {L"-SEPARATOR-", nullptr},
            {L"Copy RTF to clipboard", copyRtf}, {L"Copy HTML to clipboard", copyHtml}, {L"Copy all formats to clipboard", copyAll},
            {L"Option: line numbers in HTML", toggleLineNumbers}, {L"Option: export all (ignore the selection)", toggleIgnoreSelection}, {L"About", about}};
        for (int i = 0; i < kCount; ++i) qp::setItem(g_funcs[i], items[i].name, items[i].func);
        ready = true;
    }
    return g_funcs;
}

}  // namespace

QUILL_PLUGIN_BASE_EXPORTS(L"NppExport", kCount, funcs)

// Markdown Viewer para o Quill: visualização do documento Markdown, atualizada enquanto se digita.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include <QDialog>
#include <QPointer>
#include <QScrollBar>
#include <QTextBrowser>
#include <QTextDocument>
#include <QTimer>
#include <QVBoxLayout>

#include <string>

#include "../common/PluginHelpers.h"

namespace {

NppData g_nppData;
constexpr int kCount = 5;
FuncItem g_funcs[kCount];

QPointer<QDialog> g_window;
QPointer<QTextBrowser> g_browser;
bool g_refreshPending = false;

constexpr LRESULT kMaxPreviewBytes = 2 * 1024 * 1024;  // a visualização de textos maiores seria lenta demais

QString currentMarkdown() { return QString::fromUtf8(qp::allText(qp::currentView(g_nppData)).c_str()); }

void refresh() {
    g_refreshPending = false;
    if (!g_browser) return;
    const int scroll = g_browser->verticalScrollBar()->value();
    if (qp::sci(qp::currentView(g_nppData), SCI_GETLENGTH) > kMaxPreviewBytes) {
        g_browser->setPlainText("The document is too large for the preview (limit: 2 MB).");
        return;
    }
    g_browser->document()->setMarkdown(currentMarkdown());
    g_browser->verticalScrollBar()->setValue(scroll);
}

void showPreview() {
    if (!g_window) {
        g_window = new QDialog(nullptr);
        g_window->setWindowTitle("Markdown Viewer");
        g_window->resize(560, 640);
        g_browser = new QTextBrowser(g_window);
        g_browser->setOpenExternalLinks(true);
        QVBoxLayout* layout = new QVBoxLayout(g_window);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->addWidget(g_browser);
    }
    refresh();
    g_window->show();
    g_window->raise();
}

// Quando o documento muda ou outro é ativado, a visualização aberta se atualiza (com atraso para não pesar na digitação).
void onNotify(SCNotification* n) {
    if (!g_window || !g_window->isVisible()) return;
    const bool edited = n->nmhdr.code == SCN_MODIFIED || n->nmhdr.code == NPPN_BUFFERACTIVATED || n->nmhdr.code == NPPN_FILEOPENED;
    if (!edited || g_refreshPending) return;
    g_refreshPending = true;
    QTimer::singleShot(250, refresh);
}

void exportHtml() {
    QTextDocument doc;
    doc.setMarkdown(currentMarkdown());
    qp::newDocumentWithText(g_nppData, doc.toHtml().toStdString());
}

void about() {
    qp::message(g_nppData, "Markdown Viewer\nVisualiza o Markdown e exporta para HTML.", "Markdown Viewer");
}

FuncItem* funcs() {
    static bool ready = false;
    if (!ready) {
        const struct { const wchar_t* name; PFUNCPLUGINCMD func; } items[kCount] = {
            {L"Show preview", showPreview}, {L"Export as HTML (new document)", exportHtml}, {L"-SEPARATOR-", nullptr}, {L"About", about},
            {L"-SEPARATOR-", nullptr}};
        for (int i = 0; i < kCount; ++i) qp::setItem(g_funcs[i], items[i].name, items[i].func);
        ready = true;
    }
    return g_funcs;
}

}  // namespace

QUILL_PLUGIN_EXPORTS_NOTIFY(L"Markdown Viewer", kCount - 1, funcs, onNotify)

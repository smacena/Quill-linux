// Host de plugins do Quill: atende as mensagens NPPM_ que os plugins enviam com SendMessage.
// Só as mensagens listadas em docs/PARITY.md (seção 12a) são tratadas.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include <QFileInfo>
#include <QDir>
#include <QMessageBox>
#include <cstdlib>

#include <string>

#include "MainWindow.h"
#include "PluginInterface.h"
#include "QuillPluginKit.h"

namespace {

// Copia um texto UTF-8 para um buffer wchar_t do plugin, respeitando o tamanho informado.
LRESULT copyToPlugin(const std::string& text, WPARAM capacity, LPARAM buffer) {
    if (buffer == 0) return 0;
    const std::wstring wide = quill::utf8_to_wide(text);
    wchar_t* dst = reinterpret_cast<wchar_t*>(buffer);
    const size_t cap = capacity > 0 ? static_cast<size_t>(capacity) : wide.size() + 1;
    return static_cast<LRESULT>(quill::copy_wide(dst, cap, wide));
}

}  // namespace

extern "C" QUILL_EXPORT LRESULT quill_host_send_message(HWND, UINT message, WPARAM wParam, LPARAM lParam) {
    MainWindow* w = MainWindow::hostInstance();
    if (!w) return 0;
    const int current = w->activeIndex();

    switch (message) {
        case NPPM_GETCURRENTSCINTILLA:
            if (lParam) *reinterpret_cast<int*>(lParam) = 0;  // visão principal
            return TRUE;
        case NPPM_GETFULLCURRENTPATH:
            return copyToPlugin(w->documentPathAt(current), wParam, lParam);
        case NPPM_GETFILENAME:
            return copyToPlugin(w->documentNameAt(current), wParam, lParam);
        case NPPM_GETCURRENTDIRECTORY:
            return copyToPlugin(w->documentDirectoryAt(current), wParam, lParam);
        case NPPM_GETNBOPENFILES:
            return w->documentCount();
        case NPPM_GETCURRENTDOCINDEX:
            if (lParam) *reinterpret_cast<int*>(lParam) = current;
            return current;
        case NPPM_ACTIVATEDOC:
            return w->activateIndex(static_cast<int>(lParam)) ? TRUE : FALSE;
        case NPPM_SAVECURRENTFILE:
            return w->saveDocumentAt(current) ? TRUE : FALSE;
        case NPPM_SAVEALLFILES: {
            bool all = true;
            for (int i = 0; i < w->documentCount(); ++i) all = w->saveDocumentAt(i) && all;
            return all ? TRUE : FALSE;
        }
        case NPPM_HIDESTATUSBAR:
            w->setStatusBarHidden(wParam != 0);
            return TRUE;
        case NPPM_ISSTATUSBARHIDDEN:
            return w->isStatusBarHidden() ? TRUE : FALSE;
        case NPPM_SETSTATUSBAR:
            if (lParam) w->setStatusMessage(QString::fromStdWString(reinterpret_cast<const wchar_t*>(lParam)));
            return TRUE;
        case NPPM_GETCURRENTLANGTYPE:
            if (lParam) *reinterpret_cast<int*>(lParam) = w->languageIndexAt(current);
            return TRUE;
        case NPPM_GETCURRENTBUFFERID:
            return current;
        case NPPM_GETNBUSERLANG:
            return 0;
        case NPPM_GETCURRENTNATIVELANGENCODING:
            return 1252;
        case NPPM_HIDEMENU:
            w->setMenuHidden(wParam != 0);
            return TRUE;
        case NPPM_ISMENUHIDDEN:
            return w->isMenuHidden() ? TRUE : FALSE;
        case NPPM_SWITCHTOFILE:
            return w->activatePath(quill::wide_to_utf8(reinterpret_cast<const wchar_t*>(lParam))) ? TRUE : FALSE;
        case NPPM_RELOADFILE:
            return w->reloadPath(quill::wide_to_utf8(reinterpret_cast<const wchar_t*>(lParam))) ? TRUE : FALSE;
        case NPPM_GETNPPVERSION:
            return (0 << 16) | 1;  // versão da API do Quill 0.1 (não é a versão do Notepad++)
        case NPPM_GETNPPDIRECTORY:
            return copyToPlugin(QDir::homePath().append("/.config/quill").toStdString(), wParam, lParam);
        case NPPM_GETPLUGINSCONFIGDIR:
            return copyToPlugin(QDir::homePath().append("/.local/share/quill/plugins").toStdString(), wParam, lParam);
        default:
            return 0;  // mensagem ainda não tratada: devolve 0 (ver sdk/docs/UNSUPPORTED.md)
    }
}

// Caixa de mensagem para plugins. Com QUILL_HEADLESS definido (testes), não mostra janela.
extern "C" QUILL_EXPORT int quill_host_message_box(HWND, const wchar_t* text, const wchar_t* caption, UINT) {
    if (std::getenv("QUILL_HEADLESS") != nullptr) return IDOK;
    MainWindow* w = MainWindow::hostInstance();
    QMessageBox::information(w, QString::fromStdWString(caption), QString::fromStdWString(text));
    return IDOK;
}


// Funções auxiliares dos plugins que acompanham o Quill: texto, seleção e documentos pelo Scintilla.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <string>

#include "QuillPluginKit.h"
#include "Scintilla.h"
#include "menuCmdID.h"

namespace qp {

inline LRESULT sci(HWND view, UINT message, WPARAM wParam = 0, LPARAM lParam = 0) {
    return SendMessage(view, message, wParam, lParam);
}

// Vista (editor) ativa.
inline HWND currentView(const NppData& data) { return quill::current_scintilla(data); }

// Texto selecionado (UTF-8). Vazio se não há seleção.
inline std::string selectedText(HWND view) {
    const LRESULT size = sci(view, SCI_GETSELTEXT);
    if (size <= 1) return {};
    std::string text(static_cast<size_t>(size), '\0');
    sci(view, SCI_GETSELTEXT, 0, reinterpret_cast<LPARAM>(text.data()));
    text.resize(std::char_traits<char>::length(text.c_str()));
    return text;
}

// Documento inteiro.
inline std::string allText(HWND view) {
    const LRESULT length = sci(view, SCI_GETLENGTH);
    std::string text(static_cast<size_t>(length) + 1, '\0');
    sci(view, SCI_GETTEXT, static_cast<WPARAM>(length) + 1, reinterpret_cast<LPARAM>(text.data()));
    text.resize(static_cast<size_t>(length));
    return text;
}

// Troca a seleção (ou o documento inteiro, se não houver seleção e wholeIfEmpty) por texto novo e a deixa selecionada.
inline void replaceSelection(HWND view, const std::string& text) {
    const LRESULT start = sci(view, SCI_GETSELECTIONSTART);
    sci(view, SCI_REPLACESEL, 0, reinterpret_cast<LPARAM>(text.c_str()));
    sci(view, SCI_SETSEL, static_cast<WPARAM>(start), static_cast<LPARAM>(start + static_cast<LRESULT>(text.size())));
}

inline bool hasSelection(HWND view) {
    return sci(view, SCI_GETSELECTIONSTART) != sci(view, SCI_GETSELECTIONEND);
}

// Caminho completo do documento ativo (UTF-8); vazio enquanto não foi salvo.
inline std::string currentPath(const NppData& data) {
    wchar_t buffer[4096] = {};
    SendMessage(data._nppHandle, NPPM_GETFULLCURRENTPATH, 4096, reinterpret_cast<LPARAM>(buffer));
    return quill::wide_to_utf8(buffer);
}

inline void message(const NppData& data, const std::string& text, const std::string& title) {
    MessageBox(data._nppHandle, quill::utf8_to_wide(text).c_str(), quill::utf8_to_wide(title).c_str(), MB_OK);
}

// Abre um documento novo (Arquivo > Novo) e põe o texto nele.
inline void newDocumentWithText(const NppData& data, const std::string& text) {
    SendMessage(data._nppHandle, NPPM_MENUCOMMAND, 0, IDM_FILE_NEW);
    HWND view = currentView(data);
    sci(view, SCI_SETTEXT, 0, reinterpret_cast<LPARAM>(text.c_str()));
}

// Preenche o nome de um item de menu.
inline void setItem(FuncItem& item, const wchar_t* name, PFUNCPLUGINCMD func) {
    quill::copy_wide(item._itemName, menuItemSize, name);
    item._pFunc = func;
    item._cmdID = 0;
    item._init2Check = false;
    item._pShKey = nullptr;
}

}  // namespace qp

// Exports comuns: coloque no fim do arquivo do plugin. g_nppData é o NppData do plugin;
// INIT é a função (sem argumentos) que preenche e devolve o vetor de FuncItem;
// NOTIFY é a função void(SCNotification*) que recebe as notificações do host.
#define QUILL_PLUGIN_EXPORTS_NOTIFY(NAME, COUNT, INIT, NOTIFY)                                            \
    QUILL_DECLARE_API_VERSION()                                                                           \
    extern "C" QUILL_EXPORT void setInfo(NppData data) { g_nppData = data; }                              \
    extern "C" QUILL_EXPORT const wchar_t* getName() { return NAME; }                                     \
    extern "C" QUILL_EXPORT FuncItem* getFuncsArray(int* count) {                                         \
        *count = COUNT;                                                                                   \
        return INIT();                                                                                    \
    }                                                                                                     \
    extern "C" QUILL_EXPORT void beNotified(SCNotification* n) { NOTIFY(n); }                             \
    extern "C" QUILL_EXPORT LRESULT messageProc(UINT, WPARAM, LPARAM) { return TRUE; }                    \
    extern "C" QUILL_EXPORT BOOL isUnicode() { return TRUE; }

namespace qp { inline void ignoreNotification(SCNotification*) {} }

#define QUILL_PLUGIN_BASE_EXPORTS(NAME, COUNT, INIT) QUILL_PLUGIN_EXPORTS_NOTIFY(NAME, COUNT, INIT, qp::ignoreNotification)

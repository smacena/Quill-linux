// Quill SDK para Linux: plugin de exemplo.
//
// Mostra o contrato mínimo: nome, item de menu, notificação e mensagem ao host.
// Para criar um plugin, copie esta pasta e troque o nome e a lógica.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include "QuillPluginKit.h"

namespace {

NppData g_nppData;
FuncItem g_funcs[1];

// Item de menu: pede ao host a visão ativa do editor.
void helloCommand()
{
    HWND editor = quill::current_scintilla(g_nppData);
    (void)editor;
    MessageBox(g_nppData._nppHandle, L"Olá do Quill!", L"Hello Quill", MB_OK);
}

}  // namespace

QUILL_DECLARE_API_VERSION()

extern "C" QUILL_EXPORT void setInfo(NppData data)
{
    g_nppData = data;
}

extern "C" QUILL_EXPORT const wchar_t* getName()
{
    return L"Hello Quill";
}

extern "C" QUILL_EXPORT FuncItem* getFuncsArray(int* count)
{
    quill::copy_wide(g_funcs[0]._itemName, menuItemSize, L"Hello Quill");
    g_funcs[0]._pFunc = helloCommand;
    g_funcs[0]._cmdID = 0;
    g_funcs[0]._init2Check = false;
    g_funcs[0]._pShKey = nullptr;
    *count = 1;
    return g_funcs;
}

// Chamado pelo host quando o Quill termina de iniciar.
extern "C" QUILL_EXPORT void beNotified(SCNotification* notification)
{
    if (notification->nmhdr.code == NPPN_READY) {
        helloCommand();
    }
}

extern "C" QUILL_EXPORT LRESULT messageProc(UINT, WPARAM, LPARAM)
{
    return 0;
}

extern "C" QUILL_EXPORT BOOL isUnicode()
{
    return TRUE;
}

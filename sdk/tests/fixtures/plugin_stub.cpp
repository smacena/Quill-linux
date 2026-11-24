// Plugin mínimo usado só nos testes do host.
// QUILL_TEST_NO_VERSION: não exporta quillGetSdkApiVersion (deve ser recusado).
// QUILL_TEST_BAD_VERSION: exporta uma versão diferente (deve ser recusado).
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include "QuillPluginKit.h"

#if defined(QUILL_TEST_BAD_VERSION)
extern "C" QUILL_EXPORT int quillGetSdkApiVersion()
{
    return QUILL_SDK_API_VERSION + 1;
}
#elif !defined(QUILL_TEST_NO_VERSION)
QUILL_DECLARE_API_VERSION()
#endif

extern "C" QUILL_EXPORT void setInfo(NppData) {}
extern "C" QUILL_EXPORT const wchar_t* getName() { return L"Stub"; }
extern "C" QUILL_EXPORT FuncItem* getFuncsArray(int* count)
{
    *count = 0;
    return nullptr;
}
extern "C" QUILL_EXPORT void beNotified(SCNotification*) {}
extern "C" QUILL_EXPORT LRESULT messageProc(UINT, WPARAM, LPARAM) { return 0; }
extern "C" QUILL_EXPORT BOOL isUnicode() { return TRUE; }

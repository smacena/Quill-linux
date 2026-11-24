// Quill SDK para Linux: tipos de compatibilidade para plugins.
//
// A API de plugins do Notepad++ usa tipos do Windows (HWND, BOOL, LPARAM...).
// Este cabeçalho define esses tipos para Linux, sem incluir <windows.h>, para
// que o código dos plugins e os cabeçalhos da API compilem com poucas mudanças.
//
// Diferenças em relação ao Windows:
// - wchar_t tem 32 bits (UTF-32) no Linux, e 16 bits (UTF-16) no Windows.
//   Os textos da API usam wchar_t em UTF-32. Use quill::utf8_to_wide e
//   quill::wide_to_utf8 (em QuillPluginKit.h) para converter.
// - SendMessage é uma função que entrega a mensagem ao host do Quill.
// - Handles (HWND, HMENU, HICON, HBITMAP) são ponteiros opacos.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#define QUILL_SDK_LINUX 1

// Símbolos exportados para o host (equivalente ao __declspec(dllexport)).
#define QUILL_EXPORT __attribute__((visibility("default")))

typedef int BOOL;
#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

typedef unsigned char UCHAR;
typedef unsigned long ULONG;
typedef unsigned int UINT;
typedef uintptr_t WPARAM;
typedef intptr_t LPARAM;
typedef intptr_t LRESULT;

typedef void* HWND;
typedef void* HMENU;
typedef void* HICON;
typedef void* HBITMAP;

#define WM_USER 0x0400

#ifndef MAX_PATH
#define MAX_PATH 4096
#endif

static_assert(sizeof(wchar_t) == 4, "O SDK do Quill exige wchar_t de 32 bits (UTF-32)");

#ifdef __cplusplus
// Função do host. O Quill exporta este símbolo; o plugin o recebe ao ser carregado.
extern "C" LRESULT quill_host_send_message(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);

// Mesmo nome e assinatura do Windows, para o código dos plugins não mudar.
inline LRESULT SendMessage(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    return quill_host_send_message(hwnd, message, wParam, lParam);
}
#endif

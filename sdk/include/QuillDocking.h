// Quill SDK para Linux: painéis acopláveis de plugins (equivalente do Docking.h do Notepad++).
//
// No Quill o hClient é um QWidget* (o plugin usa o Qt, que o aplicativo já carrega), e o host o coloca num painel
// acoplado. As mensagens NPPM_DMMREGASDCKDLG, NPPM_DMMSHOW, NPPM_DMMHIDE, NPPM_DMMUPDATEDISPINFO,
// NPPM_DMMVIEWOTHERTAB e NPPM_DMMGETPLUGINHWNDBYNAME funcionam com esse ponteiro.
//
// Ícones da barra de ferramentas: em NPPM_ADDTOOLBARICON* os campos HBITMAP/HICON são `const char*` com o caminho
// de uma imagem (PNG ou SVG), em UTF-8, no lugar de handles do Windows.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "QuillPlatform.h"

struct RECT {
    long left, top, right, bottom;
};

// Lado onde o painel nasce (bits 28 a 30 do uMask) e demais opções.
#define CONT_LEFT 0
#define CONT_RIGHT 1
#define CONT_TOP 2
#define CONT_BOTTOM 3
#define DWS_DF_CONT_LEFT (CONT_LEFT << 28)
#define DWS_DF_CONT_RIGHT (CONT_RIGHT << 28)
#define DWS_DF_CONT_TOP (CONT_TOP << 28)
#define DWS_DF_CONT_BOTTOM (CONT_BOTTOM << 28)
#define DWS_DF_FLOATING 0x80000000
#define DWS_ICONTAB 0x00000001
#define DWS_ICONBAR 0x00000002
#define DWS_ADDINFO 0x00000004
#define DWS_USEOWNDARKMODE 0x00000008

typedef struct {
    HWND hClient;                    // QWidget* do plugin
    const wchar_t* pszName;          // título do painel
    int dlgID;                       // índice do comando do plugin
    UINT uMask;                      // DWS_*
    HICON hIconTab;                  // caminho de imagem (const char*) para a aba, ou nulo
    const wchar_t* pszAddInfo;       // texto extra do título
    RECT rcFloat;                    // uso interno
    int iPrevCont;                   // uso interno
    const wchar_t* pszModuleName;    // nome do plugin
} tTbData;

typedef tTbData DockedWidgetData;

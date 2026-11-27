// Codificações do menu Formatar (nomes do Notepad++ ligados aos nomes do iconv).
//
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <vector>

struct EncodingChoice {
    const char* idm;      // nome do comando no Notepad++ (menuCmdID.h)
    const char* label;    // texto do menu
    const char* iconv;    // nome usado pelo iconv
    bool bom;             // grava o BOM
};

// Codificações do submenu "Codificar em" (um item por codificação).
const std::vector<EncodingChoice>& encodingChoices();

// Itens do submenu "Converter para" (mesmos nomes de codificação, comandos CONV2_*).
const std::vector<EncodingChoice>& convertChoices();

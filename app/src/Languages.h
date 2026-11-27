// Linguagens do menu Linguagem (IDM, rótulo, lexer e extensões).
//
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <string>
#include <vector>

struct LanguageDef {
    const char* idm;     // nome do comando no Notepad++ (menuCmdID.h)
    const char* label;   // texto do menu
    const char* lexer;   // nome do lexer no Lexilla ("null" = texto puro)
    const char* exts;    // extensões separadas por espaço, para detecção automática
};

const std::vector<LanguageDef>& languageDefs();

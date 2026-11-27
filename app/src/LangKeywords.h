// Listas de palavras-chave das linguagens (langs.model.xml do Notepad++, com langs.xml do usuário por cima).
//
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <string>

class ScintillaEditBase;

namespace LangKeywords {

// Nome da linguagem no langs.xml para o rótulo do menu Linguagem ("C++" -> "cpp"); vazio se não há.
std::string nameForLabel(const std::string& label);

// Palavras-chave de uma classe ("instre1", "instre2", "type1" ... "type7") da linguagem; vazio se não há.
std::string words(const std::string& name, const std::string& keywordClass);

// Passa ao editor as listas da linguagem, nos índices que o lexer do Scintilla espera.
void apply(ScintillaEditBase* editor, const std::string& label);

// Pasta do langs.model.xml (a instalada ou a do código-fonte) e o arquivo do usuário.
std::string modelPath();
std::string userPath();

}  // namespace LangKeywords

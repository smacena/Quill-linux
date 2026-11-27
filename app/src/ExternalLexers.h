// Lexers externos: bibliotecas `.so` no formato do Lexilla (GetLexerCount, GetLexerName, CreateLexer),
// em ~/.local/share/quill/lexers. Equivalente das linguagens externas (DLL) do Notepad++.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <string>
#include <vector>

namespace ExternalLexers {

// Carrega as bibliotecas de uma pasta; devolve quantos lexers achou. Chamar de novo soma os novos.
int loadFrom(const std::string& directory);

// Pasta padrão do usuário.
std::string userDirectory();

// Nomes dos lexers externos carregados.
std::vector<std::string> names();

// Cria o lexer pelo nome; nulo se não for externo.
void* create(const std::string& name);

}  // namespace ExternalLexers

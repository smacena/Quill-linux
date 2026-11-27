// Temas de estilo do Notepad++ (XML de installer/themes): aplica as cores globais ao editor.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <string>
#include <vector>

class ScintillaEditBase;

namespace Themes {

// Pasta dos temas: a instalada (share/quill/themes) ou a do código-fonte.
std::string directory();

// Nomes dos temas disponíveis (sem .xml), em ordem alfabética.
std::vector<std::string> names();

// Caminho do arquivo XML de um tema.
std::string pathFor(const std::string& name);

// Aplica as cores globais do tema ao editor: fundo e texto padrão, cursor, seleção,
// linha atual, margem de números, marcas de chave, guia de indentação e régua.
// Devolve false se o arquivo não pôde ser lido.
bool apply(ScintillaEditBase* editor, const std::string& xmlPath);

// Aplica os estilos da linguagem (LexerStyles do XML) ao editor, para o lexer dado (ex.: "cpp").
// Devolve false se o tema não tem essa linguagem.
bool applyLexerStyles(ScintillaEditBase* editor, const std::string& xmlPath, const std::string& lexer);

}  // namespace Themes

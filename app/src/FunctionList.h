// Lista de funções: os arquivos de regras do Notepad++ (installer/functionList), com o mesmo algoritmo
// (zonas de classe, comentários, expressões em sequência) e o mesmo motor de expressões regulares.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <string>
#include <vector>

class ScintillaEditBase;

namespace FunctionList {

struct Found {
    std::string name;
    std::string className;  // vazio fora de classes
    long long position = 0; // posição do nome no documento
    int line = 0;           // linha (base 0)
};

// Pasta das regras (a instalada ou a do código-fonte) e a do usuário.
std::string directory();
std::string userDirectory();

// Arquivo de regras (sem .xml) para o nome da linguagem no langs.xml ("cpp", "python"); vazio se não há.
std::string parserFor(const std::string& nppLanguageName);

// Procura as funções do documento do editor com as regras `parserId`. Vazio se as regras não existem.
std::vector<Found> parse(ScintillaEditBase* editor, const std::string& parserId);

}  // namespace FunctionList

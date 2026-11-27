// Listas de autocompletar por linguagem (XML de installer/APIs): palavras e dicas de chamada de função.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <string>
#include <vector>

namespace Apis {

struct Overload {
    std::string returnType;
    std::string description;
    std::vector<std::string> params;
};

struct Entry {
    std::string name;
    bool isFunction = false;
    std::vector<Overload> overloads;
};

struct Api {
    bool ignoreCase = false;
    std::string startFunc = "(";
    std::string stopFunc = ")";
    std::string paramSeparator = ",";
    std::string extraWordChars;
    std::vector<Entry> entries;  // ordenadas por nome
};

// Nome do arquivo de API (sem .xml) para o rótulo da linguagem; vazio se não houver.
std::string keyForLanguage(const std::string& label);

// Pasta das APIs do sistema e do usuário (~/.local/share/quill/autoComplete).
std::string directory();
std::string userDirectory();

// Carrega (e guarda em cache) a API de uma linguagem; nullptr se não existir.
const Api* load(const std::string& key);

// Lê um arquivo de API direto (usado nos testes).
bool parseFile(const std::string& path, Api& out);

// Nomes que começam com o prefixo (respeita ignoreCase), separados por espaço, em ordem.
std::string completions(const Api& api, const std::string& prefix);

// Texto da dica de chamada para a função: sobrecargas, com o parâmetro ativo entre colchetes.
std::string callTip(const Api& api, const std::string& name, int activeParam, int overload = -1);  // overload >= 0: só essa sobrecarga

}  // namespace Apis

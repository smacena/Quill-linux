// Linguagens definidas pelo usuário (UDL): definição em XML na pasta do usuário e realce por estilos do Scintilla.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <string>
#include <vector>

#include <QString>

class ScintillaEditBase;

namespace Udl {

// Uma linguagem definida pelo usuário. Sem números, dobras ou estilos próprios: o realce usa cinco estilos.
struct UserLanguage {
    std::string name;
    std::string extensions;   // extensões separadas por espaço, sem ponto: "tpl html"
    std::string keywords;     // palavras-chave separadas por espaço
    bool ignoreCase = false;  // palavras-chave sem diferenciar maiúsculas
    std::string lineComment;  // início de comentário de linha: "#", "//" (vazio: não há)
    std::string blockOpen;    // comentário de bloco: abertura
    std::string blockClose;   // comentário de bloco: fechamento
    std::string quotes;       // caracteres que abrem e fecham texto: "\"'"
    std::string operators;    // caracteres de operador
};

// Pasta das definições: ~/.local/share/quill/udl.
QString directory();

// Todas as definições da pasta, por nome.
std::vector<UserLanguage> loadAll();

// Grava (ou substitui) a definição com o nome dado. Devolve false se não foi possível.
bool save(const UserLanguage& lang);

const UserLanguage* findByName(const std::vector<UserLanguage>& all, const std::string& name);
const UserLanguage* findByExtension(const std::vector<UserLanguage>& all, const std::string& extension);

// Realce do documento: texto comum, palavras-chave, comentários, textos, números e operadores.
// Documentos acima de 2 MB ficam sem realce.
void applyStyles(ScintillaEditBase* e, const UserLanguage& lang);

}  // namespace Udl

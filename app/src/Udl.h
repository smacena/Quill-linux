// Linguagens definidas pelo usuário (UDL), no formato do Notepad++: 8 grupos de palavras, 8 delimitadores,
// comentários, operadores, pastas e estilos. O realce usa estilos do Scintilla (sem lexer do Lexilla).
//
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <array>
#include <string>
#include <vector>

#include <QString>

class ScintillaEditBase;

namespace Udl {

// Ids dos estilos (os mesmos nomes do Notepad++: DEFAULT, COMMENTS, LINE COMMENTS, NUMBERS, KEYWORDS1-8,
// OPERATORS, FOLDER IN CODE1/2/COMMENT, DELIMITERS1-8).
enum Style {
    kDefault = 0, kComments = 1, kLineComments = 2, kNumbers = 3, kKeywords1 = 4, kOperators = 12, kFolderCode1 = 13,
    kFolderCode2 = 14, kFolderComment = 15, kDelimiters1 = 16, kStyleCount = 24
};

struct Delimiter {
    std::string open, escape, close;  // listas de texto separadas por espaço; "((EOL))" é o fim da linha
};

struct StyleDef {
    unsigned fg = 0x000000;  // RRGGBB
    unsigned bg = 0xFFFFFF;
    int fontStyle = 0;       // 1 negrito, 2 itálico, 4 sublinhado
    std::string fontName;
};

struct Folder {
    std::string open, middle, close;
};

struct UserLanguage {
    std::string name;
    std::string extensions;                    // sem ponto, separadas por espaço
    bool ignoreCase = false;
    std::array<std::string, 8> keywords;       // palavras separadas por espaço
    std::array<bool, 8> prefix{};              // grupo em modo prefixo
    std::string lineComment, lineCommentClose; // abertura e fechamento (vazio ou ((EOL)): fim da linha)
    std::string blockOpen, blockClose;
    std::string operators1, operators2;
    std::array<Delimiter, 8> delimiters;
    Folder folderCode1, folderCode2, folderComment;
    std::array<StyleDef, kStyleCount> styles;
    bool foldComments = false;
};

// Pasta das definições: ~/.local/share/quill/udl.
QString directory();

// Todas as definições da pasta (um arquivo pode ter várias) e as internas, por nome.
std::vector<UserLanguage> loadAll();

// Lê as definições de um XML do Notepad++ (userDefineLang.xml ou uma UDL avulsa).
std::vector<UserLanguage> loadFile(const QString& path);

// Grava (ou substitui) a definição na pasta do usuário. Devolve false se não foi possível.
bool save(const UserLanguage& lang);

// Grava a definição no caminho dado, no formato do Notepad++ (exportar).
bool exportTo(const UserLanguage& lang, const QString& path);

// Apaga a definição da pasta do usuário.
bool remove(const std::string& name);

const UserLanguage* findByName(const std::vector<UserLanguage>& all, const std::string& name);
const UserLanguage* findByExtension(const std::vector<UserLanguage>& all, const std::string& extension);

// Realce e dobras do documento. Documentos acima de 2 MB ficam sem realce.
void applyStyles(ScintillaEditBase* e, const UserLanguage& lang);

}  // namespace Udl

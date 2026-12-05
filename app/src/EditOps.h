// Operações de texto do menu Editar: linhas, espaços, ordenação e maiúsculas.
// As funções de texto são puras (sem editor) para o autoteste.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QDateTime>
#include <QString>
#include <string>
#include <vector>

// --- Funções puras (texto) ---
std::vector<std::string> trimTrailing(std::vector<std::string> lines);
std::vector<std::string> trimLeading(std::vector<std::string> lines);
std::vector<std::string> trimBoth(std::vector<std::string> lines);
std::vector<std::string> removeEmptyLines(std::vector<std::string> lines, bool alsoBlank);
std::vector<std::string> removeDuplicateLines(std::vector<std::string> lines, bool consecutiveOnly);

enum class SortMode { Lexicographic, CaseInsensitive, Integer, Length, Reverse, DecimalComma, DecimalDot, Locale, Random };
std::vector<std::string> sortLines(std::vector<std::string> lines, SortMode mode, bool ascending);

std::string tabsToSpaces(const std::string& line, int tabWidth);
std::string spacesToTabsLeading(const std::string& line, int tabWidth);
// Espaços em qualquer lugar da linha que cruzam uma parada de tabulação viram tabulações.
std::string spacesToTabsAll(const std::string& line, int tabWidth);

std::string invertCase(const std::string& text);
std::string properCase(const std::string& text, bool forceLowerRest);
std::string sentenceCase(const std::string& text, bool forceLowerRest);
std::string randomCase(const std::string& text);

// Data e hora no formato curto ou longo do idioma do sistema (o segundo argumento existe para o autoteste fixar a hora).
std::string currentDateTime(bool longFormat, const QDateTime& now = QDateTime::currentDateTime());
// Data e hora no formato do Windows que o Notepad++ usa em "Date Time (customized)", ex.: "yyyy-MM-dd HH:mm:ss".
std::string customDateTime(const QString& format, const QDateTime& now = QDateTime::currentDateTime());

// --- Operações sobre o editor (usam Scintilla) ---
class ScintillaEditBase;
namespace EditOps {
// Aplica uma transformação de linhas: nas linhas selecionadas, ou no documento inteiro.
void transformLines(ScintillaEditBase* editor, std::vector<std::string> (*fn)(std::vector<std::string>));
// Aplica uma transformação de texto ao texto selecionado (sem seleção, não faz nada).
void transformSelection(ScintillaEditBase* editor, std::string (*fn)(const std::string&));
}  // namespace EditOps

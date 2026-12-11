// Localizar, substituir, ir para linha, parênteses, marcadores e marcação de ocorrências.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

class ScintillaEditBase;
namespace Apis { struct Api; }

struct FindOptions {
    std::string text;       // termo procurado
    bool matchCase = false;
    bool wholeWord = false;
    bool wrap = true;       // voltar ao início (ou ao fim) ao chegar no limite
    bool extended = false;  // modo estendido: \n \r \t \0 \\ \d123 \x41 A no termo e na substituição
    bool dotMatchesNewline = false;  // no modo regex, o '.' também casa com quebra de linha
    bool regex = false;     // expressão regular (motor Boost.Regex do Scintilla); \1 a \9 na substituição
    intptr_t rangeStart = -1;  // "Na seleção": procura só em [rangeStart, rangeEnd] (-1: o documento todo)
    intptr_t rangeEnd = -1;
};

namespace FindOps {

// Procura o próximo ou o anterior a partir da seleção. Seleciona o achado e devolve true se achou.
bool findNext(ScintillaEditBase* editor, const FindOptions& opts);
bool findPrev(ScintillaEditBase* editor, const FindOptions& opts);

// Substitui a seleção, se ela for o termo, e procura o próximo. Devolve true se algo foi substituído.
bool replaceOne(ScintillaEditBase* editor, const FindOptions& opts, const std::string& replacement, bool findNextAfter = true);

// Substitui todas as ocorrências. Devolve o número de substituições.
int replaceAll(ScintillaEditBase* editor, const FindOptions& opts, const std::string& replacement);

// Todas as ocorrências (início, fim) no documento ou no intervalo de opts.
std::vector<std::pair<intptr_t, intptr_t>> allMatches(ScintillaEditBase* editor, const FindOptions& opts);

// Conta as ocorrências do termo no documento.
int countMatches(ScintillaEditBase* editor, const FindOptions& opts);

// Marcação de ocorrências com um dos cinco estilos (1 a 5) ou o estilo padrão da janela Mark (6, "Find Mark Style").
constexpr int kDefaultMarkStyle = 6;
void markAll(ScintillaEditBase* editor, const FindOptions& opts, int style);
void unmarkAll(ScintillaEditBase* editor, int style);
void clearAllMarks(ScintillaEditBase* editor);

// "Incremental highlight all" da barra de busca incremental: indicador próprio (Parameters.h: SCE_UNIVERSAL_FOUND_STYLE_INC = 29).
constexpr int kIncrementalIndicator = 29;
void markIncremental(ScintillaEditBase* editor, const FindOptions& opts);
void unmarkIncremental(ScintillaEditBase* editor);

// Parênteses correspondentes.
bool gotoMatchingBrace(ScintillaEditBase* editor);
bool selectMatchingBraces(ScintillaEditBase* editor);

// Marcadores (bookmarks) na margem.
void setupBookmarks(ScintillaEditBase* editor);
void toggleBookmark(ScintillaEditBase* editor);
bool nextBookmark(ScintillaEditBase* editor);
bool prevBookmark(ScintillaEditBase* editor);
void clearBookmarks(ScintillaEditBase* editor);
// Texto das linhas marcadas (ou não marcadas), cada uma com o fim de linha dela.
std::string bookmarkedLines(ScintillaEditBase* editor, bool marked);
// Apaga as linhas marcadas (ou não marcadas) numa só ação de desfazer. Devolve quantas apagou.
int deleteBookmarkedLines(ScintillaEditBase* editor, bool marked);
// Inverte o marcador de todas as linhas.
void invertBookmarks(ScintillaEditBase* editor);

// Seleção múltipla (Editar > Seleção múltipla). Sem seleção, usa a palavra sob o cursor.
void multiSelectAll(ScintillaEditBase* editor, bool matchCase, bool wholeWord);
void multiSelectNext(ScintillaEditBase* editor, bool matchCase, bool wholeWord);
void multiSelectSkip(ScintillaEditBase* editor, bool matchCase, bool wholeWord);
void multiSelectUndo(ScintillaEditBase* editor);
// Marca a palavra sob o cursor (ou a seleção) com um dos cinco estilos.
void markWordWithStyle(ScintillaEditBase* editor, int style);
void markSelectedWithStyle(ScintillaEditBase* editor, int style, bool matchCase = false, bool wholeWord = true);
// Destaque das ocorrências da seleção (indicador próprio) e dos parênteses correspondentes.
void highlightSelection(ScintillaEditBase* editor, bool matchCase = true, bool wholeWord = false);
// Texto que o realce inteligente procura (a seleção de uma linha, até 200 bytes; vazio: nada a destacar).
std::string smartHighlightNeedle(ScintillaEditBase* editor);
// Apaga o realce inteligente do editor e destaca as ocorrências de `needle` (SmartHighlighter::highlightViewWithWord).
void highlightText(ScintillaEditBase* editor, const std::string& needle, bool matchCase, bool wholeWord);
bool isSmartHighlighted(ScintillaEditBase* editor, intptr_t position);
void highlightBraces(ScintillaEditBase* editor);
// Autocompletar: palavras do documento que começam como a palavra antes do cursor.
// Indentação automática ao pressionar Enter: copia a indentação da linha anterior; no modo avançado, aumenta
// depois de '{' e alinha a '}' com a linha da chave que abriu.
void autoIndentNewLine(ScintillaEditBase* editor, bool advanced);
void autoIndentCloseBrace(ScintillaEditBase* editor);

// Sublinha os endereços (http://, https://, ftp://, file://, mailto:) das linhas visíveis. Devolve o texto do endereço
// que está na posição, ou vazio.
void markUrls(ScintillaEditBase* editor, const std::vector<std::string>& schemes);
std::string urlAt(ScintillaEditBase* editor, intptr_t position);

// Ctrl + duplo clique: seleciona o que está entre o delimitador de abertura e o de fechamento em volta da posição.
bool selectBetweenDelimiters(ScintillaEditBase* editor, intptr_t position, const std::string& open, const std::string& close, bool multiline);

// Fecha sozinho ( [ { ' " ao digitar, e pula o fecho já existente. `mask`: bit 0 (), 1 [], 2 {}, 3 ', 4 ".
// Seleciona o que está entre o par de chaves, colchetes ou parênteses que envolve o cursor. Falso se não há par.
bool selectBetweenBraces(ScintillaEditBase* editor);

void autoCloseChar(ScintillaEditBase* editor, char typed, int mask, const std::vector<std::pair<char, char>>& extra = {});

// Destaca a tag de abertura e a de fechamento que se correspondem, quando o cursor está dentro de uma tag (HTML e XML).
void highlightMatchingTags(ScintillaEditBase* editor);
void clearMatchingTags(ScintillaEditBase* editor);

void autoCompleteWords(ScintillaEditBase* editor, const Apis::Api* api = nullptr, bool words = true, bool ignoreNumbers = false, bool brief = false);  // api: acrescenta os nomes da linguagem
// Insere o texto numa coluna de cada linha da seleção (editor de colunas).
void insertTextsAtColumn(ScintillaEditBase* editor, const std::vector<std::string>& texts, int column);
std::vector<std::string> numberSequence(long long initial, long long step, int repeat, int base, int leading, int lines);
void insertTextAtColumn(ScintillaEditBase* editor, const std::string& text, int column);
// Fecha a tag HTML/XML aberta antes do cursor: "<div>" vira "<div></div>". Tags que não se fecham ficam como estão.
void autoCloseTag(ScintillaEditBase* editor);
// Oculta as linhas da seleção, ou mostra todas de novo.
void hideSelectedLines(ScintillaEditBase* editor, bool hide);
// Vai à próxima (ou à anterior) faixa marcada com o estilo; com ele, dá a volta no documento.
bool gotoMark(ScintillaEditBase* editor, int style, bool next);

// Procurar > Localizar caracteres no intervalo (Notepad_plus::findCharsInRange): o primeiro caractere cujo primeiro byte está entre lo e hi
// (0..255), a partir do fim da seleção (para baixo) ou do começo dela (para cima); com `wrap`, dá a volta no documento. Seleciona o caractere.
bool findCharInRange(ScintillaEditBase* editor, int lo, int hi, bool forward, bool wrap);
// Texto das faixas marcadas com o estilo (0: todos), uma por linha. Sem repetir trechos sobrepostos.
std::string markedText(ScintillaEditBase* editor, int style);

// Configura os cinco indicadores de marcação de ocorrências.
void setupMarkIndicators(ScintillaEditBase* editor);

}  // namespace FindOps

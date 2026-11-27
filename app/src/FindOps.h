// Localizar, substituir, ir para linha, parênteses, marcadores e marcação de ocorrências.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <string>

class ScintillaEditBase;

struct FindOptions {
    std::string text;       // termo procurado
    bool matchCase = false;
    bool wholeWord = false;
    bool wrap = true;       // voltar ao início (ou ao fim) ao chegar no limite
};

namespace FindOps {

// Procura o próximo ou o anterior a partir da seleção. Seleciona o achado e devolve true se achou.
bool findNext(ScintillaEditBase* editor, const FindOptions& opts);
bool findPrev(ScintillaEditBase* editor, const FindOptions& opts);

// Substitui a seleção, se ela for o termo, e procura o próximo. Devolve true se algo foi substituído.
bool replaceOne(ScintillaEditBase* editor, const FindOptions& opts, const std::string& replacement);

// Substitui todas as ocorrências. Devolve o número de substituições.
int replaceAll(ScintillaEditBase* editor, const FindOptions& opts, const std::string& replacement);

// Conta as ocorrências do termo no documento.
int countMatches(ScintillaEditBase* editor, const FindOptions& opts);

// Marcação de ocorrências com um dos cinco estilos (indicadores 1 a 5).
void markAll(ScintillaEditBase* editor, const FindOptions& opts, int style);
void unmarkAll(ScintillaEditBase* editor, int style);
void clearAllMarks(ScintillaEditBase* editor);

// Parênteses correspondentes.
bool gotoMatchingBrace(ScintillaEditBase* editor);
bool selectMatchingBraces(ScintillaEditBase* editor);

// Marcadores (bookmarks) na margem.
void setupBookmarks(ScintillaEditBase* editor);
void toggleBookmark(ScintillaEditBase* editor);
bool nextBookmark(ScintillaEditBase* editor);
bool prevBookmark(ScintillaEditBase* editor);
void clearBookmarks(ScintillaEditBase* editor);

// Configura os cinco indicadores de marcação de ocorrências.
void setupMarkIndicators(ScintillaEditBase* editor);

}  // namespace FindOps

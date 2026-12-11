// Localizar, substituir, ir para linha, parênteses, marcadores e marcação de ocorrências.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include "FindOps.h"
#include "Apis.h"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "ScintillaEditBase.h"

namespace {

constexpr int kBookmarkMarker = 1;
constexpr int kBookmarkBit = 1 << kBookmarkMarker;
constexpr int kFirstMarkIndicator = 8;  // indicadores 8 a 12 para os cinco estilos
// Notepad++ (Parameters.h): SCE_UNIVERSAL_FOUND_STYLE = 31 é o "Find Mark Style" da janela Mark, separado dos cinco estilos.
constexpr int kDefaultMarkIndicator = 31;

int markIndicator(int style) {
    return style == FindOps::kDefaultMarkStyle ? kDefaultMarkIndicator : kFirstMarkIndicator + style - 1;
}
bool validMarkStyle(int style) { return style >= 1 && style <= FindOps::kDefaultMarkStyle; }

int searchFlags(const FindOptions& opts) {
    int flags = 0;
    if (opts.matchCase) flags |= SCFIND_MATCHCASE;
    if (opts.wholeWord) flags |= SCFIND_WHOLEWORD;
    if (opts.regex) flags |= SCFIND_REGEXP;
    if (opts.regex && opts.dotMatchesNewline) flags |= 0x10000000;  // SCFIND_REGEXP_DOTMATCHESNL (BoostRegexSearch.h)
    return flags;
}

int digitValue(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

// Escapes do modo estendido: \n \r \t \0 \\, \d123 (decimal), \x41 (hexadecimal) e A (Unicode, em UTF-8).
// Uma barra sem escape válido fica como está.
std::string expandEscapes(const std::string& in) {
    std::string out;
    for (size_t i = 0; i < in.size(); ++i) {
        if (in[i] != '\\' || i + 1 >= in.size()) {
            out += in[i];
            continue;
        }
        const char kind = in[i + 1];
        switch (kind) {
            case 'n': out += '\n'; ++i; continue;
            case 'r': out += '\r'; ++i; continue;
            case 't': out += '\t'; ++i; continue;
            case '0': out += '\0'; ++i; continue;
            case '\\': out += '\\'; ++i; continue;
            default: break;
        }
        const int base = kind == 'd' ? 10 : (kind == 'x' || kind == 'u') ? 16 : 0;
        if (base == 0) {
            out += in[i];
            continue;
        }
        const size_t maxDigits = kind == 'u' ? 4 : kind == 'x' ? 2 : 3;
        unsigned long value = 0;
        size_t n = 0;
        while (n < maxDigits && i + 2 + n < in.size()) {
            const int d = digitValue(in[i + 2 + n]);
            if (d < 0 || d >= base) break;
            value = value * static_cast<unsigned long>(base) + static_cast<unsigned long>(d);
            ++n;
        }
        if (n == 0) {
            out += in[i];
            continue;
        }
        if (kind == 'u' && value >= 0x80) {  // Unicode: UTF-8
            if (value < 0x800) {
                out += static_cast<char>(0xC0 | (value >> 6));
                out += static_cast<char>(0x80 | (value & 0x3F));
            } else {
                out += static_cast<char>(0xE0 | (value >> 12));
                out += static_cast<char>(0x80 | ((value >> 6) & 0x3F));
                out += static_cast<char>(0x80 | (value & 0x3F));
            }
        } else {
            out += static_cast<char>(value);
        }
        i += 1 + n;  // pula a letra do escape e os dígitos
    }
    return out;
}

// Troca o alvo [start, end) pela substituição. Com expressão regular, \1 a \9 valem os grupos do achado.
// Devolve o tamanho do texto inserido.
intptr_t replaceTarget(ScintillaEditBase* e, const FindOptions& opts, const std::string& replacement,
                       intptr_t start, intptr_t end) {
    const std::string text = opts.extended && !opts.regex ? expandEscapes(replacement) : replacement;
    e->send(SCI_SETTARGETRANGE, static_cast<uintptr_t>(start), end);
    const uintptr_t size = static_cast<uintptr_t>(text.size());
    const intptr_t data = reinterpret_cast<intptr_t>(text.c_str());
    return opts.regex ? e->send(SCI_REPLACETARGETRE, size, data) : e->send(SCI_REPLACETARGET, size, data);
}

// Procura para frente a partir de `from` até `to` no alvo; devolve a posição ou -1.
// Depois da busca, a fim do achado fica no alvo (SCI_GETTARGETEND), também para expressão regular.
intptr_t searchForward(ScintillaEditBase* e, const FindOptions& opts, intptr_t from, intptr_t to) {
    const std::string pattern = opts.extended && !opts.regex ? expandEscapes(opts.text) : opts.text;
    e->send(SCI_SETSEARCHFLAGS, static_cast<uintptr_t>(searchFlags(opts)), 0);
    e->send(SCI_SETTARGETRANGE, static_cast<uintptr_t>(from), to);
    return e->send(SCI_SEARCHINTARGET, static_cast<uintptr_t>(pattern.size()),
                   reinterpret_cast<intptr_t>(pattern.c_str()));
}

// Procura para trás: a partir de `from` (mais perto do fim) até `to` (início).
intptr_t searchBackward(ScintillaEditBase* e, const FindOptions& opts, intptr_t from, intptr_t to) {
    // O Scintilla procura para trás quando o início do alvo é maior que o fim.
    return searchForward(e, opts, from, to);
}

void selectFound(ScintillaEditBase* e, intptr_t start, const FindOptions&) {
    const intptr_t end = e->send(SCI_GETTARGETEND, 0, 0);  // a fim do achado (vale para expressão regular)
    e->send(SCI_SETSEL, static_cast<uintptr_t>(start), end);
    e->send(SCI_SCROLLCARET, 0, 0);
}

}  // namespace

namespace FindOps {

bool findNext(ScintillaEditBase* e, const FindOptions& opts) {
    if (opts.text.empty()) return false;
    const bool ranged = opts.rangeStart >= 0 && opts.rangeEnd > opts.rangeStart;
    const intptr_t length = ranged ? opts.rangeEnd : e->send(SCI_GETLENGTH, 0, 0);
    const intptr_t first = ranged ? opts.rangeStart : 0;
    intptr_t from = e->send(SCI_GETSELECTIONEND, 0, 0);
    if (from < first || from > length) from = first;
    intptr_t found = searchForward(e, opts, from, length);
    if (found < 0 && opts.wrap) found = searchForward(e, opts, first, length);
    if (found < 0) return false;
    selectFound(e, found, opts);
    return true;
}

bool findPrev(ScintillaEditBase* e, const FindOptions& opts) {
    if (opts.text.empty()) return false;
    const bool ranged = opts.rangeStart >= 0 && opts.rangeEnd > opts.rangeStart;
    const intptr_t length = ranged ? opts.rangeEnd : e->send(SCI_GETLENGTH, 0, 0);
    const intptr_t first = ranged ? opts.rangeStart : 0;
    intptr_t from = e->send(SCI_GETSELECTIONSTART, 0, 0);
    if (from > length || from < first) from = length;
    intptr_t found = searchBackward(e, opts, from, first);
    if (found < 0 && opts.wrap) found = searchBackward(e, opts, length, from);
    if (found < 0) return false;
    selectFound(e, found, opts);
    return true;
}

bool replaceOne(ScintillaEditBase* e, const FindOptions& opts, const std::string& replacement, bool findNextAfter) {
    if (opts.text.empty()) return false;
    const intptr_t selStart = e->send(SCI_GETSELECTIONSTART, 0, 0);
    const intptr_t selEnd = e->send(SCI_GETSELECTIONEND, 0, 0);
    bool replaced = false;
    if (selEnd > selStart) {
        const intptr_t hit = searchForward(e, opts, selStart, selEnd);
        if (hit == selStart && e->send(SCI_GETTARGETEND, 0, 0) == selEnd) {
            e->send(SCI_BEGINUNDOACTION, 0, 0);
            const intptr_t inserted = replaceTarget(e, opts, replacement, selStart, selEnd);
            e->send(SCI_ENDUNDOACTION, 0, 0);
            replaced = true;
            // FindReplaceDlg.cpp (IDREPLACE): com _replaceStopsWithoutFindingNext o cursor fica depois do texto trocado e não há nova busca.
            if (!findNextAfter) {
                e->send(SCI_SETSEL, static_cast<uintptr_t>(selStart + inserted), selStart + inserted);
                return true;
            }
        }
    }
    findNext(e, opts);
    return replaced;
}

int replaceAll(ScintillaEditBase* e, const FindOptions& opts, const std::string& replacement) {
    if (opts.text.empty()) return 0;
    int count = 0;
    const bool ranged = opts.rangeStart >= 0 && opts.rangeEnd > opts.rangeStart;
    intptr_t limit = ranged ? opts.rangeEnd : -1;  // o fim do intervalo anda com as trocas
    e->send(SCI_BEGINUNDOACTION, 0, 0);
    intptr_t pos = ranged ? opts.rangeStart : 0;
    while (true) {
        const intptr_t length = ranged ? limit : e->send(SCI_GETLENGTH, 0, 0);
        if (pos > length) break;
        const intptr_t hit = searchForward(e, opts, pos, length);
        if (hit < 0) break;
        const intptr_t end = e->send(SCI_GETTARGETEND, 0, 0);
        const intptr_t inserted = replaceTarget(e, opts, replacement, hit, end);
        if (ranged) limit += inserted - (end - hit);
        pos = end > hit ? hit + inserted : hit + inserted + 1;  // casa vazia: avança para não repetir
        ++count;
    }
    e->send(SCI_ENDUNDOACTION, 0, 0);
    return count;
}

std::vector<std::pair<intptr_t, intptr_t>> allMatches(ScintillaEditBase* e, const FindOptions& opts) {
    std::vector<std::pair<intptr_t, intptr_t>> out;
    if (opts.text.empty()) return out;
    const bool ranged = opts.rangeStart >= 0 && opts.rangeEnd > opts.rangeStart;
    const intptr_t length = ranged ? opts.rangeEnd : e->send(SCI_GETLENGTH, 0, 0);
    intptr_t pos = ranged ? opts.rangeStart : 0;
    while (pos <= length) {
        const intptr_t hit = searchForward(e, opts, pos, length);
        if (hit < 0) break;
        const intptr_t end = e->send(SCI_GETTARGETEND, 0, 0);
        out.emplace_back(hit, end);
        pos = end > hit ? end : hit + 1;  // casa vazia: avança
    }
    return out;
}

int countMatches(ScintillaEditBase* e, const FindOptions& opts) {
    return static_cast<int>(allMatches(e, opts).size());
}

void setupMarkIndicators(ScintillaEditBase* e) {
    const int colors[5] = {0x00FFFF, 0x80FF80, 0xFFA060, 0x8080FF, 0xFF80FF};  // BGR
    for (int i = 0; i < 5; ++i) {
        const int indic = kFirstMarkIndicator + i;
        e->send(SCI_INDICSETSTYLE, static_cast<uintptr_t>(indic), INDIC_STRAIGHTBOX);
        e->send(SCI_INDICSETFORE, static_cast<uintptr_t>(indic), colors[i]);
        e->send(SCI_INDICSETALPHA, static_cast<uintptr_t>(indic), 90);
        e->send(SCI_INDICSETOUTLINEALPHA, static_cast<uintptr_t>(indic), 200);
    }
    e->send(SCI_INDICSETSTYLE, kDefaultMarkIndicator, INDIC_STRAIGHTBOX);
    e->send(SCI_INDICSETFORE, kDefaultMarkIndicator, 0x00FF00);
    e->send(SCI_INDICSETALPHA, kDefaultMarkIndicator, 90);
    e->send(SCI_INDICSETOUTLINEALPHA, kDefaultMarkIndicator, 200);
}

void markAll(ScintillaEditBase* e, const FindOptions& opts, int style) {
    if (opts.text.empty() || !validMarkStyle(style)) return;
    const int indic = markIndicator(style);
    for (const auto& m : allMatches(e, opts)) {
        e->send(SCI_SETINDICATORCURRENT, static_cast<uintptr_t>(indic), 0);
        e->send(SCI_SETINDICATORVALUE, 1, 0);
        e->send(SCI_INDICATORFILLRANGE, static_cast<uintptr_t>(m.first), m.second - m.first);
    }
}

void unmarkAll(ScintillaEditBase* e, int style) {
    if (!validMarkStyle(style)) return;
    const int indic = markIndicator(style);
    e->send(SCI_SETINDICATORCURRENT, static_cast<uintptr_t>(indic), 0);
    e->send(SCI_INDICATORCLEARRANGE, 0, e->send(SCI_GETLENGTH, 0, 0));
}

void markIncremental(ScintillaEditBase* e, const FindOptions& opts) {
    unmarkIncremental(e);
    if (opts.text.empty()) return;
    e->send(SCI_INDICSETSTYLE, kIncrementalIndicator, INDIC_STRAIGHTBOX);
    e->send(SCI_INDICSETFORE, kIncrementalIndicator, 0x0080FF);
    e->send(SCI_INDICSETALPHA, kIncrementalIndicator, 100);
    e->send(SCI_SETINDICATORCURRENT, kIncrementalIndicator, 0);
    e->send(SCI_SETINDICATORVALUE, 1, 0);
    for (const auto& m : allMatches(e, opts)) e->send(SCI_INDICATORFILLRANGE, static_cast<uintptr_t>(m.first), m.second - m.first);
}

void unmarkIncremental(ScintillaEditBase* e) {
    e->send(SCI_SETINDICATORCURRENT, kIncrementalIndicator, 0);
    e->send(SCI_INDICATORCLEARRANGE, 0, e->send(SCI_GETLENGTH, 0, 0));
}

// Notepad++ (IDM_SEARCH_CLEARALLMARKS): limpa só os cinco estilos, não o "Find Mark Style".
void clearAllMarks(ScintillaEditBase* e) {
    for (int style = 1; style <= 5; ++style) unmarkAll(e, style);
}

bool gotoMatchingBrace(ScintillaEditBase* e) {
    intptr_t pos = e->send(SCI_GETCURRENTPOS, 0, 0);
    intptr_t match = e->send(SCI_BRACEMATCH, static_cast<uintptr_t>(pos), 0);
    if (match < 0 && pos > 0) {
        pos -= 1;
        match = e->send(SCI_BRACEMATCH, static_cast<uintptr_t>(pos), 0);
    }
    if (match < 0) return false;
    e->send(SCI_GOTOPOS, static_cast<uintptr_t>(match), 0);
    e->send(SCI_SCROLLCARET, 0, 0);
    return true;
}

bool selectMatchingBraces(ScintillaEditBase* e) {
    intptr_t pos = e->send(SCI_GETCURRENTPOS, 0, 0);
    intptr_t match = e->send(SCI_BRACEMATCH, static_cast<uintptr_t>(pos), 0);
    if (match < 0 && pos > 0) {
        pos -= 1;
        match = e->send(SCI_BRACEMATCH, static_cast<uintptr_t>(pos), 0);
    }
    if (match < 0) return false;
    const intptr_t start = pos < match ? pos : match;
    const intptr_t end = pos < match ? match + 1 : pos + 1;
    e->send(SCI_SETSEL, static_cast<uintptr_t>(start), end);
    return true;
}

void setupBookmarks(ScintillaEditBase* e) {
    e->send(SCI_SETMARGINTYPEN, 1, SC_MARGIN_SYMBOL);
    e->send(SCI_SETMARGINMASKN, 1, kBookmarkBit);
    e->send(SCI_SETMARGINWIDTHN, 1, 16);
    e->send(SCI_MARKERDEFINE, kBookmarkMarker, SC_MARK_CIRCLE);
    e->send(SCI_MARKERSETFORE, kBookmarkMarker, 0x000000);
    e->send(SCI_MARKERSETBACK, kBookmarkMarker, 0x3070FF);
}

void toggleBookmark(ScintillaEditBase* e) {
    const intptr_t line = e->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(e->send(SCI_GETCURRENTPOS, 0, 0)), 0);
    if (e->send(SCI_MARKERGET, static_cast<uintptr_t>(line), 0) & kBookmarkBit) {
        e->send(SCI_MARKERDELETE, static_cast<uintptr_t>(line), kBookmarkMarker);
    } else {
        e->send(SCI_MARKERADD, static_cast<uintptr_t>(line), kBookmarkMarker);
    }
}

bool nextBookmark(ScintillaEditBase* e) {
    const intptr_t line = e->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(e->send(SCI_GETCURRENTPOS, 0, 0)), 0);
    intptr_t next = e->send(SCI_MARKERNEXT, static_cast<uintptr_t>(line + 1), kBookmarkBit);
    if (next < 0) next = e->send(SCI_MARKERNEXT, 0, kBookmarkBit);  // volta ao início
    if (next < 0) return false;
    e->send(SCI_GOTOLINE, static_cast<uintptr_t>(next), 0);
    return true;
}

bool prevBookmark(ScintillaEditBase* e) {
    const intptr_t line = e->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(e->send(SCI_GETCURRENTPOS, 0, 0)), 0);
    intptr_t prev = line > 0 ? e->send(SCI_MARKERPREVIOUS, static_cast<uintptr_t>(line - 1), kBookmarkBit) : -1;
    if (prev < 0) prev = e->send(SCI_MARKERPREVIOUS, static_cast<uintptr_t>(e->send(SCI_GETLINECOUNT, 0, 0)), kBookmarkBit);
    if (prev < 0) return false;
    e->send(SCI_GOTOLINE, static_cast<uintptr_t>(prev), 0);
    return true;
}

void clearBookmarks(ScintillaEditBase* e) {
    e->send(SCI_MARKERDELETEALL, kBookmarkMarker, 0);
}

namespace {

// Texto do documento inteiro (UTF-8).
std::string bookmarkDocText(ScintillaEditBase* e) {
    const intptr_t n = e->send(SCI_GETLENGTH, 0, 0);
    std::string t(static_cast<size_t>(n) + 1, '\0');
    e->send(SCI_GETTEXT, static_cast<uintptr_t>(n) + 1, reinterpret_cast<intptr_t>(t.data()));
    t.resize(static_cast<size_t>(n));
    return t;
}

bool lineIsBookmarked(ScintillaEditBase* e, intptr_t line) {
    return (e->send(SCI_MARKERGET, static_cast<uintptr_t>(line), 0) & kBookmarkBit) != 0;
}

}  // namespace

std::string bookmarkedLines(ScintillaEditBase* e, bool marked) {
    const std::string text = bookmarkDocText(e);
    const intptr_t lines = e->send(SCI_GETLINECOUNT, 0, 0);
    std::string out;
    for (intptr_t line = 0; line < lines; ++line) {
        if (lineIsBookmarked(e, line) != marked) continue;
        const size_t start = static_cast<size_t>(e->send(SCI_POSITIONFROMLINE, static_cast<uintptr_t>(line), 0));
        size_t end = static_cast<size_t>(e->send(SCI_POSITIONFROMLINE, static_cast<uintptr_t>(line + 1), 0));
        if (end > text.size()) end = text.size();
        if (start < end) out.append(text, start, end - start);
    }
    return out;
}

int deleteBookmarkedLines(ScintillaEditBase* e, bool marked) {
    const intptr_t lines = e->send(SCI_GETLINECOUNT, 0, 0);
    int removed = 0;
    e->send(SCI_BEGINUNDOACTION, 0, 0);
    // De trás para a frente: apagar uma linha não muda a posição das anteriores.
    for (intptr_t line = lines - 1; line >= 0; --line) {
        if (lineIsBookmarked(e, line) != marked) continue;
        const intptr_t start = e->send(SCI_POSITIONFROMLINE, static_cast<uintptr_t>(line), 0);
        const intptr_t end = e->send(SCI_POSITIONFROMLINE, static_cast<uintptr_t>(line + 1), 0);
        if (end > start) {
            e->send(SCI_DELETERANGE, static_cast<uintptr_t>(start), end - start);
            ++removed;
        }
    }
    e->send(SCI_ENDUNDOACTION, 0, 0);
    return removed;
}

void invertBookmarks(ScintillaEditBase* e) {
    const intptr_t lines = e->send(SCI_GETLINECOUNT, 0, 0);
    for (intptr_t line = 0; line < lines; ++line) {
        if (lineIsBookmarked(e, line)) {
            e->send(SCI_MARKERDELETE, static_cast<uintptr_t>(line), kBookmarkMarker);
        } else {
            e->send(SCI_MARKERADD, static_cast<uintptr_t>(line), kBookmarkMarker);
        }
    }
}

namespace {

// Seleciona a palavra sob o cursor, se não houver seleção. Devolve false se não há palavra.
bool selectWordIfNone(ScintillaEditBase* e) {
    if (e->send(SCI_GETSELECTIONSTART, 0, 0) != e->send(SCI_GETSELECTIONEND, 0, 0)) return true;
    const auto pos = static_cast<uintptr_t>(e->send(SCI_GETCURRENTPOS, 0, 0));
    const intptr_t s = e->send(SCI_WORDSTARTPOSITION, pos, 1);
    const intptr_t t = e->send(SCI_WORDENDPOSITION, pos, 1);
    if (s == t) return false;
    e->send(SCI_SETSEL, static_cast<uintptr_t>(s), t);
    return true;
}

// Texto da seleção principal (UTF-8).
std::string selectedText(ScintillaEditBase* e) {
    const intptr_t s = e->send(SCI_GETSELECTIONSTART, 0, 0);
    const intptr_t t = e->send(SCI_GETSELECTIONEND, 0, 0);
    std::string buf(static_cast<size_t>(t - s) + 1, '\0');
    e->send(SCI_GETSELTEXT, 0, reinterpret_cast<intptr_t>(buf.data()));
    buf.resize(static_cast<size_t>(t - s));
    return buf;
}

// Ocorrências do texto, na ordem, com a caixa e a palavra inteira pedidas.
std::vector<std::pair<intptr_t, intptr_t>> occurrences(ScintillaEditBase* e, const std::string& needle,
                                                      bool matchCase, bool wholeWord) {
    std::vector<std::pair<intptr_t, intptr_t>> hits;
    if (needle.empty()) return hits;
    e->send(SCI_SETSEARCHFLAGS, (matchCase ? SCFIND_MATCHCASE : 0) | (wholeWord ? SCFIND_WHOLEWORD : 0), 0);
    const intptr_t length = e->send(SCI_GETLENGTH, 0, 0);
    intptr_t from = 0;
    while (from <= length) {
        e->send(SCI_SETTARGETSTART, static_cast<uintptr_t>(from), 0);
        e->send(SCI_SETTARGETEND, static_cast<uintptr_t>(length), 0);
        const intptr_t found = e->send(SCI_SEARCHINTARGET, static_cast<uintptr_t>(needle.size()),
                                       reinterpret_cast<intptr_t>(needle.c_str()));
        if (found < 0) break;
        const intptr_t end = e->send(SCI_GETTARGETEND, 0, 0);
        hits.emplace_back(found, end);
        from = end;  // o texto não é vazio, então sempre avança
    }
    return hits;
}

// Seleciona todas as ocorrências: a primeira é a seleção principal, as outras são adicionadas.
void selectRanges(ScintillaEditBase* e, const std::vector<std::pair<intptr_t, intptr_t>>& hits) {
    e->send(SCI_SETSELECTION, static_cast<uintptr_t>(hits[0].second), hits[0].first);  // cursor, âncora
    for (size_t i = 1; i < hits.size(); ++i) {
        e->send(SCI_ADDSELECTION, static_cast<uintptr_t>(hits[i].second), hits[i].first);
    }
}

}  // namespace

void multiSelectAll(ScintillaEditBase* e, bool matchCase, bool wholeWord) {
    if (!selectWordIfNone(e)) return;
    const auto hits = occurrences(e, selectedText(e), matchCase, wholeWord);
    if (!hits.empty()) selectRanges(e, hits);
}

void multiSelectNext(ScintillaEditBase* e, bool matchCase, bool wholeWord) {
    // Sem seleção, o primeiro pedido só seleciona a palavra sob o cursor.
    const bool hadSelection = e->send(SCI_GETSELECTIONSTART, 0, 0) != e->send(SCI_GETSELECTIONEND, 0, 0);
    if (!selectWordIfNone(e) || !hadSelection) return;
    const auto hits = occurrences(e, selectedText(e), matchCase, wholeWord);
    const intptr_t count = e->send(SCI_GETSELECTIONS, 0, 0);
    auto alreadySelected = [&](intptr_t start) {
        for (intptr_t i = 0; i < count; ++i) {
            if (e->send(SCI_GETSELECTIONNSTART, static_cast<uintptr_t>(i), 0) == start) return true;
        }
        return false;
    };
    // Primeira ocorrência depois da seleção principal que ainda não está selecionada; senão, volta ao início.
    const intptr_t after = e->send(SCI_GETSELECTIONEND, 0, 0);
    const std::pair<intptr_t, intptr_t>* pick = nullptr;
    for (const auto& h : hits) {
        if (h.first >= after && !alreadySelected(h.first)) {
            pick = &h;
            break;
        }
    }
    if (!pick) {
        for (const auto& h : hits) {
            if (!alreadySelected(h.first)) {
                pick = &h;
                break;
            }
        }
    }
    if (pick) e->send(SCI_ADDSELECTION, static_cast<uintptr_t>(pick->second), pick->first);
}

void multiSelectSkip(ScintillaEditBase* e, bool matchCase, bool wholeWord) {
    if (!selectWordIfNone(e)) return;
    const std::string needle = selectedText(e);
    const intptr_t skipEnd = e->send(SCI_GETSELECTIONEND, 0, 0);
    // Com uma seleção só, a próxima substitui a atual. Com várias, a atual sai e a próxima entra.
    const bool single = e->send(SCI_GETSELECTIONS, 0, 0) <= 1;
    if (!single) e->send(SCI_DROPSELECTIONN, static_cast<uintptr_t>(e->send(SCI_GETMAINSELECTION, 0, 0)), 0);
    for (const auto& h : occurrences(e, needle, matchCase, wholeWord)) {
        if (h.first < skipEnd) continue;
        if (single) {
            e->send(SCI_SETSEL, static_cast<uintptr_t>(h.first), h.second);
        } else {
            e->send(SCI_ADDSELECTION, static_cast<uintptr_t>(h.second), h.first);
        }
        return;
    }
}

void multiSelectUndo(ScintillaEditBase* e) {
    if (e->send(SCI_GETSELECTIONS, 0, 0) > 1) {
        e->send(SCI_DROPSELECTIONN, static_cast<uintptr_t>(e->send(SCI_GETMAINSELECTION, 0, 0)), 0);
    }
}

// Notepad++ (NppCommands.cpp, IDM_SEARCH_MARKONEEXT1..5): marca só a seleção, ou a palavra sob o cursor
// (SCI_WORDSTARTPOSITION/SCI_WORDENDPOSITION) se não há seleção, com SCI_INDICATORFILLRANGE; não procura outras ocorrências.
void markWordWithStyle(ScintillaEditBase* e, int style) {
    if (style < 1 || style > 5) return;
    intptr_t a = e->send(SCI_GETSELECTIONSTART, 0, 0);
    intptr_t b = e->send(SCI_GETSELECTIONEND, 0, 0);
    if (a == b) {
        const intptr_t caret = e->send(SCI_GETCURRENTPOS, 0, 0);
        a = e->send(SCI_WORDSTARTPOSITION, static_cast<uintptr_t>(caret), 1);
        b = e->send(SCI_WORDENDPOSITION, static_cast<uintptr_t>(caret), 1);
    }
    if (b <= a) return;
    e->send(SCI_SETINDICATORCURRENT, static_cast<uintptr_t>(kFirstMarkIndicator + style - 1), 0);
    e->send(SCI_SETINDICATORVALUE, 1, 0);
    e->send(SCI_INDICATORFILLRANGE, static_cast<uintptr_t>(a), b - a);
}

// Notepad++ (NppCommands.cpp, IDM_SEARCH_MARKALLEXT1..5): marca todas as ocorrências do TEXTO SELECIONADO (nada se não há
// seleção), com as opções "mark all" das preferências (FindReplaceDlg::markAll: _markAllCaseSensitive e _markAllWordOnly, do
// <GUIConfig name="MarkAll" matchCase="no" wholeWordOnly="yes"> do Parameters.cpp; padrão sem diferenciar caixa, palavra inteira).
void markSelectedWithStyle(ScintillaEditBase* e, int style, bool matchCase, bool wholeWord) {
    const intptr_t a = e->send(SCI_GETSELECTIONSTART, 0, 0);
    const intptr_t b = e->send(SCI_GETSELECTIONEND, 0, 0);
    if (b <= a) return;
    FindOptions opts;
    opts.text = selectedText(e);
    opts.matchCase = matchCase;
    opts.wholeWord = wholeWord;
    markAll(e, opts, style);
}

namespace {

// Indicador de cada estilo de marcação (1 a 5). Coincide com markAll.
int styleIndicator(int style) { return markIndicator(style); }

// Início da próxima faixa marcada a partir de `from`, ou -1.
intptr_t nextMarkedStart(ScintillaEditBase* e, int indicator, intptr_t from) {
    const intptr_t length = e->send(SCI_GETLENGTH, 0, 0);
    intptr_t p = from;
    while (p < length) {
        if (e->send(SCI_INDICATORVALUEAT, static_cast<uintptr_t>(indicator), p) != 0) return p;
        const intptr_t next = e->send(SCI_INDICATOREND, static_cast<uintptr_t>(indicator), p);
        if (next <= p) return -1;
        p = next;
    }
    return -1;
}

// Início da faixa marcada que contém `p`, ou a anterior a ele. -1 se não há.
intptr_t prevMarkedStart(ScintillaEditBase* e, int indicator, intptr_t p) {
    while (p >= 0) {
        const intptr_t start = e->send(SCI_INDICATORSTART, static_cast<uintptr_t>(indicator), p);
        if (e->send(SCI_INDICATORVALUEAT, static_cast<uintptr_t>(indicator), p) != 0) return start;
        if (start <= 0) return -1;
        p = start - 1;
    }
    return -1;
}

}  // namespace

// Port de Notepad_plus::goToNextIndicator / goToPreviousIndicator (Notepad_plus.cpp), com volta ao início/fim ligada
// (isWrap = true). Seleciona a faixa marcada: para frente SCI_SETSEL(início, fim); para trás SCI_SETSEL(fim, início).
bool gotoMark(ScintillaEditBase* e, int style, bool next) {
    if (!validMarkStyle(style)) return false;
    const uintptr_t ind = static_cast<uintptr_t>(markIndicator(style));
    const intptr_t position = e->send(SCI_GETCURRENTPOS, 0, 0);
    const intptr_t docLen = e->send(SCI_GETLENGTH, 0, 0);
    if (docLen <= 0) return false;
    bool isIn = e->send(SCI_INDICATORVALUEAT, ind, position) != 0;
    intptr_t posStart = e->send(SCI_INDICATORSTART, ind, position);
    intptr_t posEnd = e->send(SCI_INDICATOREND, ind, position);
    if (posStart == 0 && posEnd == docLen - 1) return false;
    if (next) {
        if (posEnd >= docLen) {
            isIn = e->send(SCI_INDICATORVALUEAT, ind, 0) != 0;
            posEnd = e->send(SCI_INDICATOREND, ind, 0);
        }
        if (isIn) {  // sai da faixa atual
            posEnd = e->send(SCI_INDICATOREND, ind, posEnd);
            if (posEnd >= docLen) posEnd = e->send(SCI_INDICATOREND, ind, 0);
        }
        const intptr_t newPos = posEnd;
        posStart = e->send(SCI_INDICATORSTART, ind, newPos);
        posEnd = e->send(SCI_INDICATOREND, ind, newPos);
        if (e->send(SCI_INDICATORVALUEAT, ind, posStart) == 0) return false;
        e->send(SCI_ENSUREVISIBLE, static_cast<uintptr_t>(e->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(posEnd), 0)), 0);
        e->send(SCI_SETSEL, static_cast<uintptr_t>(posStart), posEnd);
        e->send(SCI_SCROLLCARET, 0, 0);
        return true;
    }
    if (posStart <= 0) {
        isIn = e->send(SCI_INDICATORVALUEAT, ind, docLen - 1) != 0;
        posStart = e->send(SCI_INDICATORSTART, ind, docLen - 1);
    }
    if (isIn) {
        posStart = e->send(SCI_INDICATORSTART, ind, posStart - 1);
        if (posStart <= 0) posStart = e->send(SCI_INDICATORSTART, ind, docLen - 1);
    }
    const intptr_t newPos = posStart - 1;
    posStart = e->send(SCI_INDICATORSTART, ind, newPos);
    posEnd = e->send(SCI_INDICATOREND, ind, newPos);
    if (e->send(SCI_INDICATORVALUEAT, ind, posStart) == 0) return false;
    e->send(SCI_ENSUREVISIBLE, static_cast<uintptr_t>(e->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(posEnd), 0)), 0);
    e->send(SCI_SETSEL, static_cast<uintptr_t>(posEnd), posStart);
    e->send(SCI_SCROLLCARET, 0, 0);
    return true;
}

// Port de ScintillaEditView::markedTextToClipboard (ScintillaEditView.cpp): cada faixa marcada é um item (sem juntar
// estilos sobrepostos); com todos os estilos (style 0) os itens ficam em ordem de posição; os itens são separados por
// fim de linha, ou por "fim de linha, ----, fim de linha" se algum item tem quebra de linha; com mais de um item entra
// um fim de linha no final. O Notepad++ usa \r\n no Windows; aqui o fim de linha do sistema é \n.
std::string markedText(ScintillaEditBase* e, int style) {
    const std::string text = bookmarkDocText(e);
    const int first = style == 0 ? 1 : style;  // 0: os cinco estilos
    const int last = style == 0 ? 5 : style;
    std::vector<std::pair<intptr_t, std::string>> items;
    bool hasEol = false;
    for (int s = first; s <= last; ++s) {
        const int ind = styleIndicator(s);
        intptr_t p = 0;
        for (intptr_t start = nextMarkedStart(e, ind, p); start >= 0; start = nextMarkedStart(e, ind, p)) {
            const intptr_t end = e->send(SCI_INDICATOREND, static_cast<uintptr_t>(ind), start);
            if (end <= start) break;
            std::string piece = text.substr(static_cast<size_t>(start), static_cast<size_t>(end - start));
            if (piece.find_first_of("\r\n") != std::string::npos) hasEol = true;
            items.emplace_back(start, std::move(piece));
            p = end;
        }
    }
    if (items.empty()) return {};
    if (style == 0) std::sort(items.begin(), items.end());
    const std::string delim = (hasEol && items.size() > 1) ? "\n----\n" : "\n";
    std::string out;
    for (size_t k = 0; k < items.size(); ++k) {
        if (k) out += delim;
        out += items[k].second;
    }
    if (items.size() > 1) out += '\n';
    return out;
}

namespace {

constexpr int kSelectionIndicator = 14;  // destaque da seleção; os estilos de marca usam 8 a 12

// Texto entre duas posições (UTF-8).
std::string rangeText(ScintillaEditBase* e, intptr_t from, intptr_t to) {
    if (to <= from) return {};
    std::string buf(static_cast<size_t>(to - from) + 1, '\0');
    Sci_TextRangeFull range{};
    range.chrg.cpMin = static_cast<decltype(range.chrg.cpMin)>(from);
    range.chrg.cpMax = static_cast<decltype(range.chrg.cpMax)>(to);
    range.lpstrText = buf.data();
    e->send(SCI_GETTEXTRANGEFULL, 0, reinterpret_cast<intptr_t>(&range));
    buf.resize(static_cast<size_t>(to - from));
    return buf;
}

bool isWordByte(char c) {
    return std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '_' || static_cast<unsigned char>(c) >= 0x80;
}

}  // namespace

std::string smartHighlightNeedle(ScintillaEditBase* e) {
    const intptr_t s = e->send(SCI_GETSELECTIONSTART, 0, 0);
    const intptr_t t = e->send(SCI_GETSELECTIONEND, 0, 0);
    if (t <= s || t - s > 200) return std::string();  // seleção vazia ou longa demais: não destaca
    const std::string needle = rangeText(e, s, t);
    if (needle.find_first_of("\r\n") != std::string::npos) return std::string();
    return needle;
}

void highlightText(ScintillaEditBase* e, const std::string& needle, bool matchCase, bool wholeWord) {
    e->send(SCI_SETINDICATORCURRENT, kSelectionIndicator, 0);
    e->send(SCI_INDICATORCLEARRANGE, 0, e->send(SCI_GETLENGTH, 0, 0));
    if (needle.empty()) return;
    e->send(SCI_INDICSETSTYLE, kSelectionIndicator, INDIC_ROUNDBOX);
    e->send(SCI_INDICSETFORE, kSelectionIndicator, 0x808080);
    e->send(SCI_SETINDICATORVALUE, 1, 0);
    for (const auto& h : occurrences(e, needle, matchCase, wholeWord)) {
        e->send(SCI_INDICATORFILLRANGE, static_cast<uintptr_t>(h.first), h.second - h.first);
    }
}

void highlightSelection(ScintillaEditBase* e, bool matchCase, bool wholeWord) {
    highlightText(e, smartHighlightNeedle(e), matchCase, wholeWord);
}

bool isSmartHighlighted(ScintillaEditBase* e, intptr_t position) {
    return e->send(SCI_INDICATORVALUEAT, kSelectionIndicator, position) != 0;
}

void highlightBraces(ScintillaEditBase* e) {
    const intptr_t pos = e->send(SCI_GETCURRENTPOS, 0, 0);
    const intptr_t length = e->send(SCI_GETLENGTH, 0, 0);
    intptr_t brace = -1;
    for (const intptr_t p : {pos, pos - 1}) {  // antes e depois do cursor
        if (p < 0 || p >= length) continue;
        const char ch = static_cast<char>(e->send(SCI_GETCHARAT, static_cast<uintptr_t>(p), 0));
        if (ch != '\0' && std::strchr("()[]{}", ch) != nullptr) {
            brace = p;
            break;
        }
    }
    if (brace < 0) {
        e->send(SCI_BRACEHIGHLIGHT, static_cast<uintptr_t>(-1), -1);
        return;
    }
    const intptr_t match = e->send(SCI_BRACEMATCH, static_cast<uintptr_t>(brace), 0);
    if (match < 0) {
        e->send(SCI_BRACEBADLIGHT, static_cast<uintptr_t>(brace), 0);
    } else {
        e->send(SCI_BRACEHIGHLIGHT, static_cast<uintptr_t>(brace), match);
    }
}

namespace {
constexpr int kUrlIndicator = 15;  // 8 a 12 são das cinco marcas, 13 das tags, 14 da seleção; os plugins começam em 16
}

void markUrls(ScintillaEditBase* e, const std::vector<std::string>& schemes) {
    e->send(SCI_INDICSETSTYLE, kUrlIndicator, INDIC_PLAIN);
    e->send(SCI_INDICSETFORE, kUrlIndicator, 0xFF0000);
    e->send(SCI_INDICSETHOVERSTYLE, kUrlIndicator, INDIC_STRAIGHTBOX);
    e->send(SCI_SETINDICATORCURRENT, kUrlIndicator, 0);
    const intptr_t first = e->send(SCI_POSITIONFROMLINE, static_cast<uintptr_t>(e->send(SCI_GETFIRSTVISIBLELINE, 0, 0)), 0);
    const intptr_t lastLine = qMin<intptr_t>(e->send(SCI_GETFIRSTVISIBLELINE, 0, 0) + e->send(SCI_LINESONSCREEN, 0, 0) + 1, e->send(SCI_GETLINECOUNT, 0, 0) - 1);
    const intptr_t last = e->send(SCI_GETLINEENDPOSITION, static_cast<uintptr_t>(lastLine), 0);
    e->send(SCI_INDICATORCLEARRANGE, static_cast<uintptr_t>(first), last - first);
    if (schemes.empty()) return;
    std::string pattern = "(";
    for (size_t i = 0; i < schemes.size(); ++i) pattern += (i ? "|" : "") + schemes[i];
    pattern += ")[^ \t\r\n<>\"']+";
    intptr_t pos = first;
    for (int guard = 0; guard < 500; ++guard) {
        e->send(SCI_SETTARGETRANGE, static_cast<uintptr_t>(pos), last);
        e->send(SCI_SETSEARCHFLAGS, SCFIND_REGEXP, 0);
        const intptr_t found = e->send(SCI_SEARCHINTARGET, pattern.size(), reinterpret_cast<intptr_t>(pattern.c_str()));
        if (found < 0) break;
        const intptr_t end = e->send(SCI_GETTARGETEND, 0, 0);
        e->send(SCI_INDICATORFILLRANGE, static_cast<uintptr_t>(found), end - found);
        pos = end;
    }
}

std::string urlAt(ScintillaEditBase* e, intptr_t position) {
    if (e->send(SCI_INDICATORVALUEAT, kUrlIndicator, position) == 0) return {};
    const intptr_t start = e->send(SCI_INDICATORSTART, kUrlIndicator, position);
    const intptr_t end = e->send(SCI_INDICATOREND, kUrlIndicator, position);
    if (end <= start || end - start > 2000) return {};
    std::string text(static_cast<size_t>(end - start) + 1, '\0');
    Sci_TextRangeFull range{};
    range.chrg.cpMin = start;
    range.chrg.cpMax = end;
    range.lpstrText = text.data();
    e->send(SCI_GETTEXTRANGEFULL, 0, reinterpret_cast<intptr_t>(&range));
    text.resize(static_cast<size_t>(end - start));
    return text;
}

bool selectBetweenDelimiters(ScintillaEditBase* e, intptr_t position, const std::string& open, const std::string& close, bool multiline) {
    if (open.empty() || close.empty()) return false;
    const intptr_t line = e->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(position), 0);
    intptr_t from = multiline ? 0 : e->send(SCI_POSITIONFROMLINE, static_cast<uintptr_t>(line), 0);
    intptr_t to = multiline ? e->send(SCI_GETLENGTH, 0, 0) : e->send(SCI_GETLINEENDPOSITION, static_cast<uintptr_t>(line), 0);
    const std::string text = [&] {
        std::string t(static_cast<size_t>(to - from) + 1, '\0');
        Sci_TextRangeFull range{};
        range.chrg.cpMin = from;
        range.chrg.cpMax = to;
        range.lpstrText = t.data();
        e->send(SCI_GETTEXTRANGEFULL, 0, reinterpret_cast<intptr_t>(&range));
        t.resize(static_cast<size_t>(to - from));
        return t;
    }();
    const size_t rel = static_cast<size_t>(position - from);
    const size_t o = text.rfind(open, rel);
    if (o == std::string::npos) return false;
    const size_t c = text.find(close, std::max(rel, o + open.size()));
    if (c == std::string::npos) return false;
    e->send(SCI_SETSEL, static_cast<uintptr_t>(from + static_cast<intptr_t>(o + open.size())), from + static_cast<intptr_t>(c));
    return true;
}

bool selectBetweenBraces(ScintillaEditBase* e) {
    const intptr_t caret = e->send(SCI_GETCURRENTPOS, 0, 0);
    const intptr_t length = e->send(SCI_GETLENGTH, 0, 0);
    auto isOpen = [](char c) { return c == '(' || c == '[' || c == '{'; };
    // Volta do cursor até um abre-chave sem par; confere o par com o Scintilla.
    for (intptr_t p = caret; p >= 0; --p) {
        if (p >= length) continue;
        const char c = static_cast<char>(e->send(SCI_GETCHARAT, static_cast<uintptr_t>(p), 0));
        if (!isOpen(c)) continue;
        const intptr_t match = e->send(SCI_BRACEMATCH, static_cast<uintptr_t>(p), 0);
        if (match >= 0 && match >= caret - (p == caret ? 0 : 0) && match > p) {
            e->send(SCI_SETSEL, static_cast<uintptr_t>(p + 1), match);
            return true;
        }
    }
    return false;
}

void autoCloseChar(ScintillaEditBase* e, char typed, int mask, const std::vector<std::pair<char, char>>& extra) {
    const intptr_t caret = e->send(SCI_GETCURRENTPOS, 0, 0);
    const char next = caret < e->send(SCI_GETLENGTH, 0, 0) ? static_cast<char>(e->send(SCI_GETCHARAT, static_cast<uintptr_t>(caret), 0)) : '\0';
    const char before = caret >= 2 ? static_cast<char>(e->send(SCI_GETCHARAT, static_cast<uintptr_t>(caret - 2), 0)) : '\0';
    struct Pair { char open, close; int bit; };
    static const Pair pairs[] = {{'(', ')', 1}, {'[', ']', 2}, {'{', '}', 4}, {'\'', '\'', 8}, {'"', '"', 16}};
    std::vector<Pair> all(std::begin(pairs), std::end(pairs));
    for (const auto& x : extra) all.push_back({x.first, x.second, 1 << 20});  // pares do usuário
    for (const Pair& p : all) {
        if (!(mask & p.bit)) continue;
        if (typed == p.close && p.open != p.close && next == p.close) {  // digitou o fecho que já está ali: pula
            e->send(SCI_DELETERANGE, static_cast<uintptr_t>(caret - 1), 1);
            e->send(SCI_GOTOPOS, static_cast<uintptr_t>(caret), 0);
            return;
        }
        if (p.open == p.close && typed == p.open) {
            if (next == p.close) {  // aspas fechando: pula
                e->send(SCI_DELETERANGE, static_cast<uintptr_t>(caret - 1), 1);
                e->send(SCI_GOTOPOS, static_cast<uintptr_t>(caret), 0);
                return;
            }
            if (std::isalnum(static_cast<unsigned char>(before))) return;  // apóstrofo no meio de uma palavra
        }
        if (typed == p.open) {
            const char closer[2] = {p.close, 0};
            e->send(SCI_INSERTTEXT, static_cast<uintptr_t>(caret), reinterpret_cast<intptr_t>(closer));
            return;
        }
    }
}

namespace {
constexpr int kTagIndicator = 13;  // 8 a 12 são das marcas, 14 da seleção, 15 dos endereços, 16 em diante dos plugins
}

void clearMatchingTags(ScintillaEditBase* e) {
    e->send(SCI_SETINDICATORCURRENT, kTagIndicator, 0);
    e->send(SCI_INDICATORCLEARRANGE, 0, e->send(SCI_GETLENGTH, 0, 0));
}

void highlightMatchingTags(ScintillaEditBase* e) {
    clearMatchingTags(e);
    const intptr_t length = e->send(SCI_GETLENGTH, 0, 0);
    if (length == 0 || length > 2 * 1024 * 1024) return;
    const intptr_t caret = e->send(SCI_GETCURRENTPOS, 0, 0);
    const std::string text = bookmarkDocText(e);
    // A tag sob o cursor: do '<' anterior ao '>' seguinte, sem outro '<' ou '>' no meio.
    const size_t c = static_cast<size_t>(caret);
    const size_t open = text.rfind('<', c == 0 ? 0 : c - 1);
    if (open == std::string::npos) return;
    const size_t close = text.find('>', open);
    if (close == std::string::npos || close < c - (c > 0 ? 1 : 0)) return;
    if (text.find('<', open + 1) < close) return;
    if (text[open + 1] == '!' || text[open + 1] == '?') return;
    const bool closing = text[open + 1] == '/';
    const bool selfClosing = text[close - 1] == '/';
    if (selfClosing) return;
    size_t n = open + 1 + (closing ? 1 : 0);
    size_t nameEnd = n;
    while (nameEnd < close && !std::isspace(static_cast<unsigned char>(text[nameEnd])) && text[nameEnd] != '/' && text[nameEnd] != '>') ++nameEnd;
    const std::string name = text.substr(n, nameEnd - n);
    if (name.empty()) return;
    // Procura o par contando as tags de mesmo nome.
    long depth = 0;
    size_t matchOpen = std::string::npos, matchClose = std::string::npos;
    auto scanTag = [&](size_t lt, bool& isClose, bool& isSelf, size_t& gt) -> bool {
        gt = text.find('>', lt);
        if (gt == std::string::npos) return false;
        isClose = text[lt + 1] == '/';
        isSelf = text[gt - 1] == '/';
        size_t s = lt + 1 + (isClose ? 1 : 0), e2 = s;
        while (e2 < gt && !std::isspace(static_cast<unsigned char>(text[e2])) && text[e2] != '/' && text[e2] != '>') ++e2;
        return text.compare(s, e2 - s, name) == 0 && e2 - s == name.size();
    };
    if (!closing) {
        size_t pos = close;
        while ((pos = text.find('<', pos + 1)) != std::string::npos) {
            if (text[pos + 1] == '!' || text[pos + 1] == '?') continue;
            bool isClose, isSelf; size_t gt;
            if (!scanTag(pos, isClose, isSelf, gt)) continue;
            if (isSelf) continue;
            if (!isClose) ++depth;
            else if (depth == 0) { matchOpen = pos; matchClose = gt; break; }
            else --depth;
        }
    } else {
        size_t pos = open;
        while (pos > 0 && (pos = text.rfind('<', pos - 1)) != std::string::npos) {
            if (text[pos + 1] == '!' || text[pos + 1] == '?') { if (pos == 0) break; continue; }
            bool isClose, isSelf; size_t gt;
            if (scanTag(pos, isClose, isSelf, gt) && !isSelf) {
                if (isClose) ++depth;
                else if (depth == 0) { matchOpen = pos; matchClose = gt; break; }
                else --depth;
            }
            if (pos == 0) break;
        }
    }
    e->send(SCI_INDICSETSTYLE, kTagIndicator, INDIC_STRAIGHTBOX);
    e->send(SCI_INDICSETFORE, kTagIndicator, 0x0080FF);
    e->send(SCI_INDICSETALPHA, kTagIndicator, 80);
    e->send(SCI_SETINDICATORCURRENT, kTagIndicator, 0);
    e->send(SCI_INDICATORFILLRANGE, static_cast<uintptr_t>(open), static_cast<intptr_t>(close - open + 1));
    if (matchOpen != std::string::npos) e->send(SCI_INDICATORFILLRANGE, static_cast<uintptr_t>(matchOpen), static_cast<intptr_t>(matchClose - matchOpen + 1));
}

void autoIndentNewLine(ScintillaEditBase* e, bool advanced) {
    const intptr_t caret = e->send(SCI_GETCURRENTPOS, 0, 0);
    const intptr_t line = e->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(caret), 0);
    if (line == 0) return;
    const uintptr_t previous = static_cast<uintptr_t>(line - 1);
    intptr_t indent = e->send(SCI_GETLINEINDENTATION, previous, 0);
    if (advanced) {  // a última letra da linha anterior (sem os espaços do fim) abre um bloco?
        const intptr_t start = e->send(SCI_POSITIONFROMLINE, previous, 0);
        intptr_t end = e->send(SCI_GETLINEENDPOSITION, previous, 0);
        while (end > start) {
            const char c = static_cast<char>(e->send(SCI_GETCHARAT, static_cast<uintptr_t>(end - 1), 0));
            if (c != ' ' && c != '\t') break;
            --end;
        }
        if (end > start && static_cast<char>(e->send(SCI_GETCHARAT, static_cast<uintptr_t>(end - 1), 0)) == '{') {
            const intptr_t unit = e->send(SCI_GETINDENT, 0, 0);
            indent += unit > 0 ? unit : e->send(SCI_GETTABWIDTH, 0, 0);
        }
    }
    e->send(SCI_SETLINEINDENTATION, static_cast<uintptr_t>(line), indent);
    e->send(SCI_GOTOPOS, static_cast<uintptr_t>(e->send(SCI_GETLINEINDENTPOSITION, static_cast<uintptr_t>(line), 0)), 0);
}

void autoIndentCloseBrace(ScintillaEditBase* e) {
    const intptr_t caret = e->send(SCI_GETCURRENTPOS, 0, 0);
    const intptr_t line = e->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(caret), 0);
    // Só se a chave é a primeira coisa da linha.
    if (e->send(SCI_GETLINEINDENTPOSITION, static_cast<uintptr_t>(line), 0) != caret - 1) return;
    const intptr_t open = e->send(SCI_BRACEMATCH, static_cast<uintptr_t>(caret - 1), 0);
    if (open < 0) return;
    const intptr_t openLine = e->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(open), 0);
    if (openLine == line) return;
    e->send(SCI_SETLINEINDENTATION, static_cast<uintptr_t>(line), e->send(SCI_GETLINEINDENTATION, static_cast<uintptr_t>(openLine), 0));
    e->send(SCI_GOTOPOS, static_cast<uintptr_t>(e->send(SCI_GETLINEINDENTPOSITION, static_cast<uintptr_t>(line), 0) + 1), 0);
}

void autoCompleteWords(ScintillaEditBase* e, const Apis::Api* api, bool wordsOn, bool ignoreNumbers, bool brief) {
    const auto pos = static_cast<uintptr_t>(e->send(SCI_GETCURRENTPOS, 0, 0));
    const intptr_t start = e->send(SCI_WORDSTARTPOSITION, pos, 1);
    const std::string prefix = rangeText(e, start, static_cast<intptr_t>(pos));
    const std::string text = bookmarkDocText(e);
    std::set<std::string> words;
    size_t i = 0;
    while (i < text.size()) {
        if (!isWordByte(text[i])) {
            ++i;
            continue;
        }
        size_t j = i;
        while (j < text.size() && isWordByte(text[j])) ++j;
        const std::string w = text.substr(i, j - i);
        const bool numeric = std::isdigit(static_cast<unsigned char>(w[0])) != 0;
        if (wordsOn && !(ignoreNumbers && numeric) && w.size() > prefix.size() && w.compare(0, prefix.size(), prefix) == 0) words.insert(w);
        i = j;
    }
    if (api) {  // nomes da linguagem (installer/APIs) junto com as palavras do documento
        const std::string names = Apis::completions(*api, prefix);
        size_t from = 0;
        while (from < names.size()) {
            size_t to = names.find(' ', from);
            if (to == std::string::npos) to = names.size();
            if (to > from && to - from > prefix.size()) words.insert(names.substr(from, to - from));
            from = to + 1;
        }
        e->send(SCI_AUTOCSETIGNORECASE, api->ignoreCase ? 1 : 0, 0);
    }
    if (words.empty()) return;
    std::string list;
    int shown = 0;
    for (const auto& w : words) {
        if (brief && ++shown > 15) break;  // lista curta (Preferências > Autocompletar)
        if (!list.empty()) list += ' ';
        list += w;
    }
    e->send(SCI_AUTOCSHOW, prefix.size(), reinterpret_cast<intptr_t>(list.c_str()));
}

bool findCharInRange(ScintillaEditBase* e, int lo, int hi, bool forward, bool wrap) {
    const intptr_t length = e->send(SCI_GETLENGTH, 0, 0);
    auto bate = [&](intptr_t p) {
        const int c = static_cast<unsigned char>(e->send(SCI_GETCHARAT, static_cast<uintptr_t>(p), 0));
        return c >= lo && c <= hi;
    };
    auto escolhe = [&](intptr_t p) {
        // um caractere inteiro: de p até a posição seguinte (UTF-8 de vários bytes)
        e->send(SCI_SETSEL, static_cast<uintptr_t>(p), e->send(SCI_POSITIONAFTER, static_cast<uintptr_t>(p), 0));
    };
    if (forward) {
        const intptr_t start = e->send(SCI_GETSELECTIONEND, 0, 0);
        for (intptr_t p = start; p < length; ++p) if (bate(p)) { escolhe(p); return true; }
        if (wrap) for (intptr_t p = 0; p < start && p < length; ++p) if (bate(p)) { escolhe(p); return true; }
    } else {
        const intptr_t start = e->send(SCI_GETSELECTIONSTART, 0, 0);
        for (intptr_t p = start - 1; p >= 0; --p) if (bate(p)) { escolhe(p); return true; }
        if (wrap) for (intptr_t p = length - 1; p >= start; --p) if (bate(p)) { escolhe(p); return true; }
    }
    return false;
}

void hideSelectedLines(ScintillaEditBase* e, bool hide) {
    if (hide) {
        const intptr_t first = e->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(e->send(SCI_GETSELECTIONSTART, 0, 0)), 0);
        intptr_t last = e->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(e->send(SCI_GETSELECTIONEND, 0, 0)), 0);
        // ScintillaEditView::hideLines do Notepad++: a primeira e a última linha do documento não podem ser escondidas.
        intptr_t start = first;
        if (start == 0) ++start;
        if (last == e->send(SCI_GETLINECOUNT, 0, 0) - 1) --last;
        if (start > last) return;
        e->send(SCI_HIDELINES, static_cast<uintptr_t>(start), last);
    } else {
        e->send(SCI_SHOWLINES, 0, e->send(SCI_GETLINECOUNT, 0, 0) - 1);
    }
}

// Insere o texto na coluna (em bytes) de cada linha da seleção, ou da linha do cursor. Linhas curtas são completadas com espaços.
void insertTextAtColumn(ScintillaEditBase* e, const std::string& text, int column) {
    const intptr_t s = e->send(SCI_GETSELECTIONSTART, 0, 0);
    const intptr_t t = e->send(SCI_GETSELECTIONEND, 0, 0);
    const intptr_t first = e->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(s), 0);
    const intptr_t last = s == t ? first : e->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(t), 0);
    e->send(SCI_BEGINUNDOACTION, 0, 0);
    for (intptr_t line = last; line >= first; --line) {
        const intptr_t start = e->send(SCI_POSITIONFROMLINE, static_cast<uintptr_t>(line), 0);
        const intptr_t end = e->send(SCI_GETLINEENDPOSITION, static_cast<uintptr_t>(line), 0);
        const intptr_t length = end - start;
        if (length < column) {
            const std::string pad(static_cast<size_t>(column - length), ' ');
            e->send(SCI_INSERTTEXT, static_cast<uintptr_t>(end), reinterpret_cast<intptr_t>(pad.c_str()));
        }
        e->send(SCI_INSERTTEXT, static_cast<uintptr_t>(start + column), reinterpret_cast<intptr_t>(text.c_str()));
    }
    e->send(SCI_ENDUNDOACTION, 0, 0);
}

// Um texto por linha (o primeiro vai na primeira linha da seleção), na coluna dada.
void insertTextsAtColumn(ScintillaEditBase* e, const std::vector<std::string>& texts, int column) {
    const intptr_t s = e->send(SCI_GETSELECTIONSTART, 0, 0);
    const intptr_t t = e->send(SCI_GETSELECTIONEND, 0, 0);
    const intptr_t first = e->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(s), 0);
    const intptr_t last = s == t ? first : e->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(t), 0);
    e->send(SCI_BEGINUNDOACTION, 0, 0);
    for (intptr_t line = last; line >= first; --line) {
        const size_t index = static_cast<size_t>(line - first);
        if (index >= texts.size()) continue;
        const intptr_t start = e->send(SCI_POSITIONFROMLINE, static_cast<uintptr_t>(line), 0);
        const intptr_t end = e->send(SCI_GETLINEENDPOSITION, static_cast<uintptr_t>(line), 0);
        const intptr_t length = end - start;
        if (length < column) {
            const std::string pad(static_cast<size_t>(column - length), ' ');
            e->send(SCI_INSERTTEXT, static_cast<uintptr_t>(end), reinterpret_cast<intptr_t>(pad.c_str()));
        }
        e->send(SCI_INSERTTEXT, static_cast<uintptr_t>(start + column), reinterpret_cast<intptr_t>(texts[index].c_str()));
    }
    e->send(SCI_ENDUNDOACTION, 0, 0);
}

// Números em sequência: inicial, passo, repetições de cada número, formato (10, 8, 16 ou 2) e preenchimento à esquerda
// (0 nenhum, 1 zeros, 2 espaços) até a largura do maior número.
std::vector<std::string> numberSequence(long long initial, long long step, int repeat, int base, int leading, int lines) {
    std::vector<long long> values;
    for (int i = 0; i < lines; ++i) values.push_back(initial + step * (i / std::max(1, repeat)));
    auto format = [base](long long v) {
        const bool neg = v < 0 && base == 10;
        unsigned long long u = neg ? static_cast<unsigned long long>(-v) : static_cast<unsigned long long>(v);
        std::string digits;
        do {
            const int d = static_cast<int>(u % static_cast<unsigned>(base));
            digits.insert(digits.begin(), static_cast<char>(d < 10 ? '0' + d : 'A' + d - 10));
            u /= static_cast<unsigned>(base);
        } while (u);
        return neg ? "-" + digits : digits;
    };
    std::vector<std::string> out;
    size_t width = 0;
    for (long long v : values) {
        out.push_back(format(v));
        width = std::max(width, out.back().size());
    }
    if (leading != 0) {
        for (std::string& s : out) {
            if (s.size() < width) s.insert(0, width - s.size(), leading == 1 ? '0' : ' ');
        }
    }
    return out;
}

void autoCloseTag(ScintillaEditBase* e) {
    const intptr_t caret = e->send(SCI_GETCURRENTPOS, 0, 0);
    const intptr_t from = std::max<intptr_t>(0, caret - 256);
    const intptr_t length = caret - from;
    if (length <= 0) return;
    std::vector<char> buf(static_cast<size_t>(length) + 1, '\0');
    Sci_TextRangeFull range{};
    range.chrg.cpMin = from;
    range.chrg.cpMax = caret;
    range.lpstrText = buf.data();
    e->send(SCI_GETTEXTRANGEFULL, 0, reinterpret_cast<intptr_t>(&range));
    const std::string text(buf.data(), static_cast<size_t>(length));
    if (text.back() != '>') return;
    const size_t open = text.rfind('<');
    if (open == std::string::npos) return;
    const std::string inner = text.substr(open + 1, text.size() - open - 2);  // entre "<" e ">"
    if (inner.empty() || inner[0] == '/' || inner[0] == '!' || inner[0] == '?' || inner.back() == '/') return;
    size_t n = 0;
    while (n < inner.size() && (std::isalnum(static_cast<unsigned char>(inner[n])) || inner[n] == '-' ||
                                inner[n] == '_' || inner[n] == ':' || inner[n] == '.')) {
        ++n;
    }
    const std::string name = inner.substr(0, n);
    if (name.empty()) return;
    std::string lower = name;
    std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char c) { return std::tolower(c); });
    static const std::set<std::string> voids{"area", "base", "br", "col", "embed", "hr", "img",
                                             "input", "link", "meta", "param", "source", "track", "wbr"};
    if (voids.count(lower) > 0) return;
    const std::string closing = "</" + name + ">";
    e->send(SCI_BEGINUNDOACTION, 0, 0);
    e->send(SCI_INSERTTEXT, static_cast<uintptr_t>(caret), reinterpret_cast<intptr_t>(closing.c_str()));
    e->send(SCI_GOTOPOS, static_cast<uintptr_t>(caret), 0);
    e->send(SCI_ENDUNDOACTION, 0, 0);
}

}  // namespace FindOps

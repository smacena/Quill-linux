// Localizar, substituir, ir para linha, parênteses, marcadores e marcação de ocorrências.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include "FindOps.h"

#include <cstring>
#include <string>

#include "ScintillaEditBase.h"

namespace {

constexpr int kBookmarkMarker = 1;
constexpr int kBookmarkBit = 1 << kBookmarkMarker;
constexpr int kFirstMarkIndicator = 8;  // indicadores 8 a 12 para os cinco estilos

int searchFlags(const FindOptions& opts) {
    int flags = 0;
    if (opts.matchCase) flags |= SCFIND_MATCHCASE;
    if (opts.wholeWord) flags |= SCFIND_WHOLEWORD;
    return flags;
}

// Procura para frente a partir de `from` até `to` no alvo; devolve a posição ou -1.
intptr_t searchForward(ScintillaEditBase* e, const FindOptions& opts, intptr_t from, intptr_t to) {
    e->send(SCI_SETSEARCHFLAGS, static_cast<uintptr_t>(searchFlags(opts)), 0);
    e->send(SCI_SETTARGETRANGE, static_cast<uintptr_t>(from), to);
    const intptr_t found = e->send(SCI_SEARCHINTARGET, static_cast<uintptr_t>(opts.text.size()),
                                   reinterpret_cast<intptr_t>(opts.text.c_str()));
    return found;
}

// Procura para trás: a partir de `from` (mais perto do fim) até `to` (início).
intptr_t searchBackward(ScintillaEditBase* e, const FindOptions& opts, intptr_t from, intptr_t to) {
    // O Scintilla procura para trás quando o início do alvo é maior que o fim.
    return searchForward(e, opts, from, to);
}

void selectFound(ScintillaEditBase* e, intptr_t start, const FindOptions& opts) {
    const intptr_t end = start + static_cast<intptr_t>(opts.text.size());
    e->send(SCI_SETSEL, static_cast<uintptr_t>(start), end);
    e->send(SCI_SCROLLCARET, 0, 0);
}

}  // namespace

namespace FindOps {

bool findNext(ScintillaEditBase* e, const FindOptions& opts) {
    if (opts.text.empty()) return false;
    const intptr_t length = e->send(SCI_GETLENGTH, 0, 0);
    const intptr_t from = e->send(SCI_GETSELECTIONEND, 0, 0);
    intptr_t found = searchForward(e, opts, from, length);
    if (found < 0 && opts.wrap) found = searchForward(e, opts, 0, length);
    if (found < 0) return false;
    selectFound(e, found, opts);
    return true;
}

bool findPrev(ScintillaEditBase* e, const FindOptions& opts) {
    if (opts.text.empty()) return false;
    const intptr_t length = e->send(SCI_GETLENGTH, 0, 0);
    const intptr_t from = e->send(SCI_GETSELECTIONSTART, 0, 0);
    intptr_t found = searchBackward(e, opts, from, 0);
    if (found < 0 && opts.wrap) found = searchBackward(e, opts, length, from);
    if (found < 0) return false;
    selectFound(e, found, opts);
    return true;
}

bool replaceOne(ScintillaEditBase* e, const FindOptions& opts, const std::string& replacement) {
    if (opts.text.empty()) return false;
    const intptr_t selStart = e->send(SCI_GETSELECTIONSTART, 0, 0);
    const intptr_t selEnd = e->send(SCI_GETSELECTIONEND, 0, 0);
    bool replaced = false;
    if (selEnd - selStart == static_cast<intptr_t>(opts.text.size())) {
        const intptr_t length = e->send(SCI_GETLENGTH, 0, 0);
        const intptr_t hit = searchForward(e, opts, selStart, selEnd);
        if (hit == selStart) {
            e->send(SCI_BEGINUNDOACTION, 0, 0);
            e->send(SCI_SETTARGETRANGE, static_cast<uintptr_t>(selStart), selEnd);
            e->send(SCI_REPLACETARGET, static_cast<uintptr_t>(replacement.size()),
                    reinterpret_cast<intptr_t>(replacement.c_str()));
            e->send(SCI_ENDUNDOACTION, 0, 0);
            replaced = true;
            (void)length;
        }
    }
    findNext(e, opts);
    return replaced;
}

int replaceAll(ScintillaEditBase* e, const FindOptions& opts, const std::string& replacement) {
    if (opts.text.empty()) return 0;
    int count = 0;
    e->send(SCI_BEGINUNDOACTION, 0, 0);
    intptr_t pos = 0;
    while (true) {
        intptr_t length = e->send(SCI_GETLENGTH, 0, 0);
        intptr_t hit = searchForward(e, opts, pos, length);
        if (hit < 0) break;
        e->send(SCI_SETTARGETRANGE, static_cast<uintptr_t>(hit), hit + static_cast<intptr_t>(opts.text.size()));
        e->send(SCI_REPLACETARGET, static_cast<uintptr_t>(replacement.size()),
                reinterpret_cast<intptr_t>(replacement.c_str()));
        pos = hit + static_cast<intptr_t>(replacement.size());
        ++count;
    }
    e->send(SCI_ENDUNDOACTION, 0, 0);
    return count;
}

int countMatches(ScintillaEditBase* e, const FindOptions& opts) {
    if (opts.text.empty()) return 0;
    int count = 0;
    intptr_t pos = 0;
    while (true) {
        const intptr_t length = e->send(SCI_GETLENGTH, 0, 0);
        const intptr_t hit = searchForward(e, opts, pos, length);
        if (hit < 0) break;
        ++count;
        pos = hit + static_cast<intptr_t>(opts.text.size());
    }
    return count;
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
}

void markAll(ScintillaEditBase* e, const FindOptions& opts, int style) {
    if (opts.text.empty() || style < 1 || style > 5) return;
    const int indic = kFirstMarkIndicator + style - 1;
    intptr_t pos = 0;
    while (true) {
        const intptr_t length = e->send(SCI_GETLENGTH, 0, 0);
        const intptr_t hit = searchForward(e, opts, pos, length);
        if (hit < 0) break;
        e->send(SCI_SETINDICATORCURRENT, static_cast<uintptr_t>(indic), 0);
        e->send(SCI_SETINDICATORVALUE, 1, 0);
        e->send(SCI_INDICATORFILLRANGE, static_cast<uintptr_t>(hit), static_cast<intptr_t>(opts.text.size()));
        pos = hit + static_cast<intptr_t>(opts.text.size());
    }
}

void unmarkAll(ScintillaEditBase* e, int style) {
    if (style < 1 || style > 5) return;
    const int indic = kFirstMarkIndicator + style - 1;
    e->send(SCI_SETINDICATORCURRENT, static_cast<uintptr_t>(indic), 0);
    e->send(SCI_INDICATORCLEARRANGE, 0, e->send(SCI_GETLENGTH, 0, 0));
}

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

}  // namespace FindOps

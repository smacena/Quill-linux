// Operações de texto do menu Editar: linhas, espaços, ordenação e maiúsculas.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include "EditOps.h"
#include <QSettings>

#include <QCollator>
#include <QDateTime>
#include <QLocale>

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <random>
#include <set>

#include "ScintillaEditBase.h"

namespace {

bool isBlank(char c) { return c == ' ' || c == '\t'; }

std::string joinEol(int eolMode, const std::vector<std::string>& lines) {
    const char* eol = eolMode == SC_EOL_CRLF ? "\r\n" : eolMode == SC_EOL_CR ? "\r" : "\n";
    std::string out;
    for (size_t i = 0; i < lines.size(); ++i) {
        if (i) out += eol;
        out += lines[i];
    }
    return out;
}

std::string lineText(ScintillaEditBase* editor, intptr_t line) {
    const intptr_t length = editor->send(SCI_LINELENGTH, static_cast<uintptr_t>(line), 0);
    std::string buf(static_cast<size_t>(length) + 1, '\0');
    editor->send(SCI_GETLINE, static_cast<uintptr_t>(line), reinterpret_cast<intptr_t>(buf.data()));
    buf.resize(static_cast<size_t>(length));
    while (!buf.empty() && (buf.back() == '\n' || buf.back() == '\r')) buf.pop_back();
    return buf;
}

}  // namespace

// ---------------------------------------------------------------- funções puras

std::vector<std::string> trimTrailing(std::vector<std::string> lines) {
    for (auto& l : lines) {
        while (!l.empty() && isBlank(l.back())) l.pop_back();
    }
    return lines;
}

std::vector<std::string> trimLeading(std::vector<std::string> lines) {
    for (auto& l : lines) {
        size_t n = 0;
        while (n < l.size() && isBlank(l[n])) ++n;
        l.erase(0, n);
    }
    return lines;
}

std::vector<std::string> trimBoth(std::vector<std::string> lines) {
    return trimLeading(trimTrailing(std::move(lines)));
}

std::vector<std::string> removeEmptyLines(std::vector<std::string> lines, bool alsoBlank) {
    std::vector<std::string> out;
    for (auto& l : lines) {
        bool empty = l.empty();
        if (alsoBlank) {
            empty = std::all_of(l.begin(), l.end(), isBlank);
        }
        if (!empty) out.push_back(l);
    }
    return out;
}

std::vector<std::string> removeDuplicateLines(std::vector<std::string> lines, bool consecutiveOnly) {
    std::vector<std::string> out;
    if (consecutiveOnly) {
        for (auto& l : lines) {
            if (out.empty() || out.back() != l) out.push_back(l);
        }
        return out;
    }
    std::set<std::string> seen;
    for (auto& l : lines) {
        if (seen.insert(l).second) out.push_back(l);
    }
    return out;
}

std::vector<std::string> sortLines(std::vector<std::string> lines, SortMode mode, bool ascending) {
    auto lower = [](std::string s) {
        for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return s;
    };
    auto integerOf = [](const std::string& s) -> long long {
        return std::strtoll(s.c_str(), nullptr, 10);
    };
    switch (mode) {
        case SortMode::Reverse:
            std::reverse(lines.begin(), lines.end());
            return lines;
        case SortMode::Lexicographic:
            std::stable_sort(lines.begin(), lines.end(), [&](const std::string& a, const std::string& b) {
                return ascending ? a < b : b < a;
            });
            return lines;
        case SortMode::CaseInsensitive:
            std::stable_sort(lines.begin(), lines.end(), [&](const std::string& a, const std::string& b) {
                return ascending ? lower(a) < lower(b) : lower(b) < lower(a);
            });
            return lines;
        case SortMode::Integer:
            std::stable_sort(lines.begin(), lines.end(), [&](const std::string& a, const std::string& b) {
                return ascending ? integerOf(a) < integerOf(b) : integerOf(b) < integerOf(a);
            });
            return lines;
        case SortMode::Length:
            std::stable_sort(lines.begin(), lines.end(), [&](const std::string& a, const std::string& b) {
                return ascending ? a.size() < b.size() : b.size() < a.size();
            });
            return lines;
        case SortMode::DecimalComma:
        case SortMode::DecimalDot: {
            // Número no começo da linha, com vírgula ou ponto decimal. Linhas sem número valem 0.
            const bool comma = mode == SortMode::DecimalComma;
            auto valueOf = [comma](std::string s) {
                if (comma) std::replace(s.begin(), s.end(), ',', '.');
                return std::strtod(s.c_str(), nullptr);
            };
            std::stable_sort(lines.begin(), lines.end(), [&](const std::string& a, const std::string& b) {
                return ascending ? valueOf(a) < valueOf(b) : valueOf(b) < valueOf(a);
            });
            return lines;
        }
        case SortMode::Locale: {
            // Ordem de texto da língua do sistema (acentos e maiúsculas conforme o idioma).
            QCollator collator{QLocale()};
            std::stable_sort(lines.begin(), lines.end(), [&](const std::string& a, const std::string& b) {
                const int c = collator.compare(QString::fromUtf8(a.data(), static_cast<int>(a.size())),
                                               QString::fromUtf8(b.data(), static_cast<int>(b.size())));
                return ascending ? c < 0 : c > 0;
            });
            return lines;
        }
        case SortMode::Random: {
            std::random_device rd;
            std::mt19937 rng(rd());
            std::shuffle(lines.begin(), lines.end(), rng);
            return lines;
        }
    }
    return lines;
}

std::string spacesToTabsAll(const std::string& line, int tabWidth) {
    if (tabWidth <= 0) return line;
    std::string out;
    int column = 0;
    size_t i = 0;
    while (i < line.size()) {
        if (line[i] == '\t') {
            out += '\t';
            column = (column / tabWidth + 1) * tabWidth;
            ++i;
        } else if (line[i] == ' ') {
            size_t j = i;
            while (j < line.size() && line[j] == ' ') ++j;
            const int start = column;
            const int end = column + static_cast<int>(j - i);
            // Tabulações que cabem entre o início e o fim da sequência; o resto continua em espaços.
            const int tabs = end / tabWidth - start / tabWidth;
            if (tabs > 0) {
                out.append(static_cast<size_t>(tabs), '\t');
                out.append(static_cast<size_t>(end - (end / tabWidth) * tabWidth), ' ');
            } else {
                out.append(j - i, ' ');
            }
            column = end;
            i = j;
        } else {
            out += line[i];
            column += 1;
            ++i;
        }
    }
    return out;
}

std::string tabsToSpaces(const std::string& line, int tabWidth) {
    std::string out;
    int column = 0;
    for (char c : line) {
        if (c == '\t') {
            const int spaces = tabWidth - (column % tabWidth);
            out.append(static_cast<size_t>(spaces), ' ');
            column += spaces;
        } else {
            out.push_back(c);
            ++column;
        }
    }
    return out;
}

std::string spacesToTabsLeading(const std::string& line, int tabWidth) {
    size_t n = 0;
    while (n < line.size() && line[n] == ' ') ++n;
    const size_t tabs = n / static_cast<size_t>(tabWidth);
    const size_t rest = n % static_cast<size_t>(tabWidth);
    return std::string(tabs, '\t') + std::string(rest, ' ') + line.substr(n);
}

std::string invertCase(const std::string& text) {
    std::string out = text;
    for (auto& c : out) {
        const unsigned char u = static_cast<unsigned char>(c);
        if (std::isupper(u)) c = static_cast<char>(std::tolower(u));
        else if (std::islower(u)) c = static_cast<char>(std::toupper(u));
    }
    return out;
}

std::string properCase(const std::string& text, bool forceLowerRest) {
    std::string out = text;
    bool startWord = true;
    for (auto& c : out) {
        const unsigned char u = static_cast<unsigned char>(c);
        if (std::isalpha(u)) {
            c = static_cast<char>(startWord ? std::toupper(u) : (forceLowerRest ? std::tolower(u) : u));
            startWord = false;
        } else {
            startWord = true;
        }
    }
    return out;
}

std::string sentenceCase(const std::string& text, bool forceLowerRest) {
    std::string out = text;
    bool startSentence = true;
    for (auto& c : out) {
        const unsigned char u = static_cast<unsigned char>(c);
        if (std::isalpha(u)) {
            c = static_cast<char>(startSentence ? std::toupper(u) : (forceLowerRest ? std::tolower(u) : u));
            startSentence = false;
        } else if (c == '.' || c == '!' || c == '?') {
            startSentence = true;
        }
    }
    return out;
}

std::string randomCase(const std::string& text) {
    std::mt19937 rng(std::random_device{}());
    std::string out = text;
    for (auto& c : out) {
        const unsigned char u = static_cast<unsigned char>(c);
        if (std::isalpha(u)) {
            c = static_cast<char>((rng() & 1) ? std::toupper(u) : std::tolower(u));
        }
    }
    return out;
}

std::string currentDateTime(bool longFormat) {
    const QLocale locale;
    const QDateTime now = QDateTime::currentDateTime();
    const auto format = longFormat ? QLocale::LongFormat : QLocale::ShortFormat;
    if (QSettings("Quill", "Quill").value("dateTimeReverse", false).toBool()) {  // hora antes da data
        return (locale.toString(now.time(), format) + QStringLiteral(" ") + locale.toString(now.date(), format)).toStdString();
    }
    return locale.toString(now, format).toStdString();
}

// ---------------------------------------------------------------- editor

namespace EditOps {

void transformLines(ScintillaEditBase* editor, std::vector<std::string> (*fn)(std::vector<std::string>)) {
    const intptr_t selStart = editor->send(SCI_GETSELECTIONSTART, 0, 0);
    const intptr_t selEnd = editor->send(SCI_GETSELECTIONEND, 0, 0);
    const intptr_t docLines = editor->send(SCI_GETLINECOUNT, 0, 0);

    intptr_t first = 0;
    intptr_t last = docLines - 1;
    if (selStart != selEnd) {
        first = editor->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(selStart), 0);
        last = editor->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(selEnd), 0);
    }

    std::vector<std::string> lines;
    for (intptr_t l = first; l <= last; ++l) lines.push_back(lineText(editor, l));

    const std::vector<std::string> result = fn(lines);
    const intptr_t from = editor->send(SCI_POSITIONFROMLINE, static_cast<uintptr_t>(first), 0);
    const intptr_t to = editor->send(SCI_GETLINEENDPOSITION, static_cast<uintptr_t>(last), 0);
    const std::string text = joinEol(static_cast<int>(editor->send(SCI_GETEOLMODE, 0, 0)), result);

    editor->send(SCI_BEGINUNDOACTION, 0, 0);
    editor->send(SCI_SETTARGETRANGE, static_cast<uintptr_t>(from), to);
    editor->send(SCI_REPLACETARGET, static_cast<uintptr_t>(text.size()), reinterpret_cast<intptr_t>(text.c_str()));
    editor->send(SCI_ENDUNDOACTION, 0, 0);
}

void transformSelection(ScintillaEditBase* editor, std::string (*fn)(const std::string&)) {
    const intptr_t selStart = editor->send(SCI_GETSELECTIONSTART, 0, 0);
    const intptr_t selEnd = editor->send(SCI_GETSELECTIONEND, 0, 0);
    if (selStart == selEnd) return;
    const intptr_t length = selEnd - selStart;
    std::string buf(static_cast<size_t>(length) + 1, '\0');
    editor->send(SCI_GETSELTEXT, 0, reinterpret_cast<intptr_t>(buf.data()));
    buf.resize(static_cast<size_t>(length));
    const std::string result = fn(buf);
    editor->send(SCI_BEGINUNDOACTION, 0, 0);
    editor->send(SCI_REPLACESEL, 0, reinterpret_cast<intptr_t>(result.c_str()));
    editor->send(SCI_ENDUNDOACTION, 0, 0);
}

}  // namespace EditOps

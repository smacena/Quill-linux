// Verificação ortográfica para o Quill, com o Hunspell (programa `hunspell` e os dicionários do sistema).
//
// Marca as palavras erradas com um ondulado vermelho, vai de uma a outra e sugere correções.
// Instalação dos programas: sudo apt install hunspell hunspell-pt-br hunspell-en-us
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include <QDir>
#include <QInputDialog>
#include <QProcess>
#include <QLocale>
#include <QSet>
#include <QSettings>
#include <QStandardPaths>
#include <QStringList>

#include <cctype>
#include <string>

#include "../common/PluginHelpers.h"

namespace {

NppData g_nppData;
constexpr int kCount = 9;
FuncItem g_funcs[kCount];
int g_indicator = -1;

QStringList installedDictionaries() {
    QStringList names;
    for (const char* folder : {"/usr/share/hunspell", "/usr/share/myspell", "/usr/share/myspell/dicts"}) {
        for (const QString& f : QDir(folder).entryList({"*.dic"}, QDir::Files)) {
            const QString name = f.left(f.size() - 4);
            if (!names.contains(name)) names << name;
        }
    }
    names.sort();
    return names;
}

QString dictionaries() {  // lista separada por vírgula, como o -d do hunspell
    QSettings settings("Quill", "Quill");
    QString chosen = settings.value("spellcheck/dictionaries").toString();
    const QStringList available = installedDictionaries();
    QStringList usable;
    for (const QString& d : chosen.split(',', Qt::SkipEmptyParts)) if (available.contains(d)) usable << d;
    if (usable.isEmpty()) {  // padrão: o idioma do sistema e o inglês
        const QString system = QLocale().name();  // pt_BR
        for (const QString& d : {system, QString("en_US")}) if (available.contains(d) && !usable.contains(d)) usable << d;
    }
    if (usable.isEmpty() && !available.isEmpty()) usable << available.first();
    return usable.join(',');
}

bool run(const QStringList& extra, const QByteArray& input, QByteArray& output) {
    const QString program = QStandardPaths::findExecutable("hunspell");
    if (program.isEmpty()) {
        qp::message(g_nppData, "The 'hunspell' program is not installed.\nInstall it with: sudo apt install hunspell hunspell-pt-br hunspell-en-us",
                    "Spell check");
        return false;
    }
    const QString dicts = dictionaries();
    if (dicts.isEmpty()) {
        qp::message(g_nppData, "No Hunspell dictionary found.\nInstall one, for example: sudo apt install hunspell-pt-br", "Spell check");
        return false;
    }
    QProcess process;
    process.start(program, QStringList{"-d", dicts, "-i", "utf-8"} + extra);
    if (!process.waitForStarted(5000)) return false;
    process.write(input);
    process.closeWriteChannel();
    if (!process.waitForFinished(30000)) {
        process.kill();
        return false;
    }
    output = process.readAllStandardOutput();
    return true;
}

void ensureIndicator(HWND view) {
    if (g_indicator < 0) {
        int id = 0;
        SendMessage(g_nppData._nppHandle, NPPM_ALLOCATEINDICATOR, 1, reinterpret_cast<LPARAM>(&id));
        g_indicator = id;
    }
    qp::sci(view, SCI_INDICSETSTYLE, static_cast<WPARAM>(g_indicator), INDIC_SQUIGGLE);
    qp::sci(view, SCI_INDICSETFORE, static_cast<WPARAM>(g_indicator), 0x0000FF);  // vermelho (0xBBGGRR)
}

bool isWordByte(unsigned char c) { return std::isalnum(c) || c >= 0x80 || c == '\'' || c == '-'; }

void clearMarks() {
    HWND view = qp::currentView(g_nppData);
    if (g_indicator < 0) return;
    qp::sci(view, SCI_SETINDICATORCURRENT, static_cast<WPARAM>(g_indicator));
    qp::sci(view, SCI_INDICATORCLEARRANGE, 0, qp::sci(view, SCI_GETLENGTH));
}

void checkDocument() {
    HWND view = qp::currentView(g_nppData);
    const std::string text = qp::allText(view);
    QByteArray out;
    if (!run({"-l"}, QByteArray::fromStdString(text), out)) return;
    QSet<QString> wrong;
    for (const QByteArray& line : out.split('\n')) if (!line.trimmed().isEmpty()) wrong.insert(QString::fromUtf8(line.trimmed()));
    ensureIndicator(view);
    clearMarks();
    qp::sci(view, SCI_SETINDICATORCURRENT, static_cast<WPARAM>(g_indicator));
    int count = 0;
    size_t i = 0;
    while (i < text.size()) {
        if (!isWordByte(static_cast<unsigned char>(text[i]))) { ++i; continue; }
        size_t j = i;
        while (j < text.size() && isWordByte(static_cast<unsigned char>(text[j]))) ++j;
        // tira apóstrofos e hífens soltos nas pontas
        size_t a = i, b = j;
        while (a < b && (text[a] == '\'' || text[a] == '-')) ++a;
        while (b > a && (text[b - 1] == '\'' || text[b - 1] == '-')) --b;
        if (b > a && wrong.contains(QString::fromUtf8(text.data() + a, static_cast<int>(b - a)))) {
            qp::sci(view, SCI_INDICATORFILLRANGE, static_cast<WPARAM>(a), static_cast<LPARAM>(b - a));
            ++count;
        }
        i = j;
    }
    if (count == 0) qp::message(g_nppData, "No spelling errors found.", "Spell check");
}

void jump(bool forward) {
    if (g_indicator < 0) return;
    HWND view = qp::currentView(g_nppData);
    const LRESULT caret = qp::sci(view, SCI_GETCURRENTPOS);
    const LRESULT length = qp::sci(view, SCI_GETLENGTH);
    auto on = [&](LRESULT pos) { return pos >= 0 && pos < length && qp::sci(view, SCI_INDICATORVALUEAT, static_cast<WPARAM>(g_indicator), pos) != 0; };
    LRESULT pos = caret;
    if (forward) {
        while (on(pos)) pos = qp::sci(view, SCI_INDICATOREND, static_cast<WPARAM>(g_indicator), pos);  // sai da palavra atual
        if (pos >= length) return;
        if (!on(pos)) pos = qp::sci(view, SCI_INDICATOREND, static_cast<WPARAM>(g_indicator), pos);  // fim do trecho sem marca
        if (pos >= length || !on(pos)) return;
        qp::sci(view, SCI_GOTOPOS, static_cast<WPARAM>(pos));
    } else {
        pos = on(pos - 1) ? qp::sci(view, SCI_INDICATORSTART, static_cast<WPARAM>(g_indicator), pos - 1) : pos;
        while (pos > 0 && !on(pos - 1)) pos = qp::sci(view, SCI_INDICATORSTART, static_cast<WPARAM>(g_indicator), pos - 1);
        if (pos <= 0) return;
        qp::sci(view, SCI_GOTOPOS, static_cast<WPARAM>(qp::sci(view, SCI_INDICATORSTART, static_cast<WPARAM>(g_indicator), pos - 1)));
    }
}

void nextWrong() { jump(true); }
void previousWrong() { jump(false); }

void suggest() {
    HWND view = qp::currentView(g_nppData);
    const LRESULT caret = qp::sci(view, SCI_GETCURRENTPOS);
    const LRESULT start = qp::sci(view, SCI_WORDSTARTPOSITION, static_cast<WPARAM>(caret), 1);
    const LRESULT end = qp::sci(view, SCI_WORDENDPOSITION, static_cast<WPARAM>(caret), 1);
    if (end <= start) return;
    std::string word(static_cast<size_t>(end - start) + 1, '\0');  // +1: terminador do Scintilla
    Sci_TextRangeFull range{};
    range.chrg.cpMin = start;
    range.chrg.cpMax = end;
    range.lpstrText = word.data();
    qp::sci(view, SCI_GETTEXTRANGEFULL, 0, reinterpret_cast<LPARAM>(&range));
    word.resize(static_cast<size_t>(end - start));
    QByteArray out;
    if (!run({"-a"}, QByteArray::fromStdString(word) + "\n", out)) return;
    // Linhas do modo -a: "*" certo, "& palavra n offset: s1, s2", "# palavra offset" sem sugestão.
    QStringList options;
    for (const QByteArray& line : out.split('\n')) {
        if (line.startsWith("& ")) {
            const int colon = line.indexOf(':');
            if (colon > 0) for (const QString& s : QString::fromUtf8(line.mid(colon + 1)).split(',', Qt::SkipEmptyParts)) options << s.trimmed();
        } else if (line.startsWith("*") || line.startsWith("+") || line.startsWith("-")) {
            qp::message(g_nppData, "The word is spelled correctly.", "Spell check");
            return;
        }
    }
    if (options.isEmpty()) {
        qp::message(g_nppData, "No suggestions.", "Spell check");
        return;
    }
    bool ok = false;
    const QString choice = QInputDialog::getItem(nullptr, "Spell check", "Replace with:", options, 0, false, &ok);
    if (!ok) return;
    qp::sci(view, SCI_SETSEL, static_cast<WPARAM>(start), end);
    qp::replaceSelection(view, choice.toStdString());
}

void chooseDictionaries() {
    const QStringList available = installedDictionaries();
    if (available.isEmpty()) {
        qp::message(g_nppData, "No Hunspell dictionary found.", "Spell check");
        return;
    }
    bool ok = false;
    const QString choice = QInputDialog::getItem(nullptr, "Spell check", "Dictionary:", available, 0, false, &ok);
    if (ok) QSettings("Quill", "Quill").setValue("spellcheck/dictionaries", choice);
}

void about() {
    qp::message(g_nppData, "Spell check\nVerificação ortográfica com o Hunspell e os dicionários do sistema.", "Spell check");
}

FuncItem* funcs() {
    static bool ready = false;
    if (!ready) {
        const struct { const wchar_t* name; PFUNCPLUGINCMD func; } items[kCount] = {
            {L"Check document", checkDocument}, {L"Next misspelled word", nextWrong}, {L"Previous misspelled word", previousWrong},
            {L"Suggestions for the word at the cursor", suggest}, {L"Clear marks", clearMarks}, {L"-SEPARATOR-", nullptr},
            {L"Choose dictionary...", chooseDictionaries}, {L"About", about}, {L"-SEPARATOR-", nullptr}};
        for (int i = 0; i < kCount; ++i) qp::setItem(g_funcs[i], items[i].name, items[i].func);
        ready = true;
    }
    return g_funcs;
}

}  // namespace

QUILL_PLUGIN_BASE_EXPORTS(L"Spell Check", kCount - 1, funcs)

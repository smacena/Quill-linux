// Linguagens definidas pelo usuário (UDL): definição em XML na pasta do usuário e realce por estilos do Scintilla.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include "Udl.h"

#include <cctype>
#include <cstdint>
#include <set>
#include <string>
#include <vector>

#include <QDir>
#include <QFile>
#include <QStringList>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>

#include "ScintillaEditBase.h"

namespace Udl {

namespace {

// Estilos do realce (o 0 é o texto comum). Cores em BBGGRR, como o Scintilla espera.
constexpr unsigned char kStyleText = 0;
constexpr unsigned char kStyleKeyword = 1;
constexpr unsigned char kStyleComment = 2;
constexpr unsigned char kStyleString = 3;
constexpr unsigned char kStyleNumber = 4;
constexpr unsigned char kStyleOperator = 5;
constexpr intptr_t kMaxStyledBytes = 2 * 1024 * 1024;

bool isWordChar(unsigned char c) {
    return std::isalnum(c) || c == '_' || c >= 0x80;  // bytes acima de 0x7F são letras de UTF-8
}

std::string lowered(std::string text) {
    for (char& c : text) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return text;
}

std::set<std::string> keywordSet(const UserLanguage& lang) {
    std::set<std::string> words;
    QStringList parts = QString::fromUtf8(lang.keywords.c_str()).simplified().split(QLatin1Char(' '), Qt::SkipEmptyParts);
    for (const QString& p : parts) {
        const std::string word = p.toUtf8().toStdString();
        words.insert(lang.ignoreCase ? lowered(word) : word);
    }
    return words;
}

// Nome de arquivo seguro para a definição: letras, dígitos, traço e sublinhado.
QString fileNameFor(const std::string& name) {
    QString out;
    for (const QChar c : QString::fromUtf8(name.c_str())) {
        out += (c.isLetterOrNumber() || c == QLatin1Char('-') || c == QLatin1Char('_')) ? c : QLatin1Char('_');
    }
    return out.isEmpty() ? QStringLiteral("linguagem") : out;
}

}  // namespace

QString directory() {
    return QDir::homePath() + QStringLiteral("/.local/share/quill/udl");
}

std::vector<UserLanguage> loadAll() {
    std::vector<UserLanguage> out;
    const QDir dir(directory());
    for (const QString& file : dir.entryList({QStringLiteral("*.xml")}, QDir::Files, QDir::Name)) {
        QFile f(dir.filePath(file));
        if (!f.open(QIODevice::ReadOnly)) continue;
        QXmlStreamReader xml(&f);
        bool found = false;
        UserLanguage lang;
        while (!xml.atEnd()) {
            xml.readNext();
            if (xml.isStartElement() && xml.name() == QLatin1String("UserLang")) {
                const QXmlStreamAttributes a = xml.attributes();
                lang.name = a.value(QLatin1String("name")).toUtf8().toStdString();
                lang.extensions = a.value(QLatin1String("ext")).toUtf8().toStdString();
                lang.ignoreCase = a.value(QLatin1String("ignoreCase")) == QLatin1String("yes");
                lang.lineComment = a.value(QLatin1String("lineComment")).toUtf8().toStdString();
                lang.blockOpen = a.value(QLatin1String("blockOpen")).toUtf8().toStdString();
                lang.blockClose = a.value(QLatin1String("blockClose")).toUtf8().toStdString();
                lang.quotes = a.value(QLatin1String("quotes")).toUtf8().toStdString();
                lang.operators = a.value(QLatin1String("operators")).toUtf8().toStdString();
                found = true;
            } else if (xml.isStartElement() && xml.name() == QLatin1String("Keywords")) {
                lang.keywords = xml.readElementText().simplified().toUtf8().toStdString();
            }
        }
        if (found && !xml.hasError() && !lang.name.empty()) out.push_back(lang);
        lang = UserLanguage();
    }
    return out;
}

bool save(const UserLanguage& lang) {
    if (lang.name.empty()) return false;
    QDir().mkpath(directory());
    QFile file(QDir(directory()).filePath(fileNameFor(lang.name) + QStringLiteral(".xml")));
    if (!file.open(QIODevice::WriteOnly)) return false;
    QXmlStreamWriter xml(&file);
    xml.setAutoFormatting(true);
    xml.writeStartDocument();
    xml.writeStartElement(QStringLiteral("NotepadPlus"));
    xml.writeStartElement(QStringLiteral("UserLang"));
    xml.writeAttribute(QStringLiteral("name"), QString::fromUtf8(lang.name.c_str()));
    xml.writeAttribute(QStringLiteral("ext"), QString::fromUtf8(lang.extensions.c_str()));
    xml.writeAttribute(QStringLiteral("ignoreCase"), lang.ignoreCase ? QStringLiteral("yes") : QStringLiteral("no"));
    xml.writeAttribute(QStringLiteral("lineComment"), QString::fromUtf8(lang.lineComment.c_str()));
    xml.writeAttribute(QStringLiteral("blockOpen"), QString::fromUtf8(lang.blockOpen.c_str()));
    xml.writeAttribute(QStringLiteral("blockClose"), QString::fromUtf8(lang.blockClose.c_str()));
    xml.writeAttribute(QStringLiteral("quotes"), QString::fromUtf8(lang.quotes.c_str()));
    xml.writeAttribute(QStringLiteral("operators"), QString::fromUtf8(lang.operators.c_str()));
    xml.writeTextElement(QStringLiteral("Keywords"), QString::fromUtf8(lang.keywords.c_str()));
    xml.writeEndElement();  // UserLang
    xml.writeEndElement();  // NotepadPlus
    xml.writeEndDocument();
    return true;
}

const UserLanguage* findByName(const std::vector<UserLanguage>& all, const std::string& name) {
    for (const UserLanguage& lang : all) {
        if (lang.name == name) return &lang;
    }
    return nullptr;
}

const UserLanguage* findByExtension(const std::vector<UserLanguage>& all, const std::string& extension) {
    const std::string wanted = lowered(extension);
    for (const UserLanguage& lang : all) {
        const QStringList exts = QString::fromUtf8(lang.extensions.c_str()).simplified().split(QLatin1Char(' '), Qt::SkipEmptyParts);
        for (const QString& e : exts) {
            if (lowered(e.toUtf8().toStdString()) == wanted) return &lang;
        }
    }
    return nullptr;
}

void applyStyles(ScintillaEditBase* e, const UserLanguage& lang) {
    const intptr_t length = e->send(SCI_GETLENGTH, 0, 0);
    if (length <= 0 || length > kMaxStyledBytes) return;
    std::vector<char> buf(static_cast<size_t>(length) + 1, '\0');
    e->send(SCI_GETTEXT, static_cast<uintptr_t>(length) + 1, reinterpret_cast<intptr_t>(buf.data()));
    const std::string text(buf.data(), static_cast<size_t>(length));
    const size_t n = text.size();
    const std::set<std::string> keywords = keywordSet(lang);

    auto at = [&](size_t i, const std::string& s) { return !s.empty() && text.compare(i, s.size(), s) == 0; };
    auto isOneOf = [](unsigned char c, const std::string& set) { return c != 0 && set.find(static_cast<char>(c)) != std::string::npos; };

    std::vector<unsigned char> style(n, kStyleText);
    size_t i = 0;
    while (i < n) {
        const unsigned char c = static_cast<unsigned char>(text[i]);
        size_t end = i + 1;
        unsigned char st = kStyleText;
        if (at(i, lang.blockOpen)) {
            const size_t close = text.find(lang.blockClose, i + lang.blockOpen.size());
            end = (close == std::string::npos || lang.blockClose.empty()) ? n : close + lang.blockClose.size();
            st = kStyleComment;
        } else if (at(i, lang.lineComment)) {
            const size_t nl = text.find('\n', i);
            end = nl == std::string::npos ? n : nl;
            st = kStyleComment;
        } else if (isOneOf(c, lang.quotes)) {
            size_t k = i + 1;
            while (k < n && text[k] != static_cast<char>(c) && text[k] != '\n') ++k;
            end = (k < n && text[k] == static_cast<char>(c)) ? k + 1 : k;
            st = kStyleString;
        } else if (std::isdigit(c)) {
            size_t k = i;
            while (k < n && (std::isalnum(static_cast<unsigned char>(text[k])) || text[k] == '.')) ++k;
            end = k;
            st = kStyleNumber;
        } else if (isWordChar(c)) {
            size_t k = i;
            while (k < n && isWordChar(static_cast<unsigned char>(text[k]))) ++k;
            end = k;
            std::string word = text.substr(i, end - i);
            if (lang.ignoreCase) word = lowered(word);
            st = keywords.count(word) ? kStyleKeyword : kStyleText;
        } else if (isOneOf(c, lang.operators)) {
            st = kStyleOperator;
        }
        for (size_t k = i; k < end; ++k) style[k] = st;
        i = end;
    }

    e->send(SCI_STYLESETFORE, kStyleKeyword, 0xC80000);   // azul
    e->send(SCI_STYLESETFORE, kStyleComment, 0x008000);   // verde
    e->send(SCI_STYLESETFORE, kStyleString, 0x1515A3);    // vermelho-escuro
    e->send(SCI_STYLESETFORE, kStyleNumber, 0x800080);    // roxo
    e->send(SCI_STYLESETFORE, kStyleOperator, 0x004080);  // marrom
    e->send(SCI_STYLESETBOLD, kStyleKeyword, 1);

    size_t start = 0;
    while (start < n) {
        size_t stop = start;
        while (stop < n && style[stop] == style[start]) ++stop;
        e->send(SCI_STARTSTYLING, static_cast<uintptr_t>(start), 0x1F);
        e->send(SCI_SETSTYLING, static_cast<uintptr_t>(stop - start), style[start]);
        start = stop;
    }
}

}  // namespace Udl

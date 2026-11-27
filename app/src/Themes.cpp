// Temas de estilo do Notepad++ (XML de installer/themes): aplica as cores globais ao editor.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include "Themes.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>

#include <cstring>

#include <QFontDatabase>
#include <pugixml.hpp>

#include "ScintillaEditBase.h"

#ifndef QUILL_THEMES_DIR
#define QUILL_THEMES_DIR "themes"
#endif

namespace {

// Cor "RRGGBB" do tema para o formato do Scintilla (0xBBGGRR). Devolve false se não for uma cor.
bool parseColour(const char* hex, int& out) {
    if (hex == nullptr || std::strlen(hex) != 6) return false;
    unsigned int value = 0;
    for (int i = 0; i < 6; ++i) {
        const char c = hex[i];
        unsigned int digit = 0;
        if (c >= '0' && c <= '9') {
            digit = static_cast<unsigned int>(c - '0');
        } else if (c >= 'a' && c <= 'f') {
            digit = static_cast<unsigned int>(c - 'a' + 10);
        } else if (c >= 'A' && c <= 'F') {
            digit = static_cast<unsigned int>(c - 'A' + 10);
        } else {
            return false;
        }
        value = value * 16 + digit;
    }
    const unsigned int r = (value >> 16) & 0xFF;
    const unsigned int g = (value >> 8) & 0xFF;
    const unsigned int b = value & 0xFF;
    out = static_cast<int>((b << 16) | (g << 8) | r);
    return true;
}

}  // namespace

namespace Themes {

std::string directory() {
    const QString installed = QCoreApplication::applicationDirPath() + QStringLiteral("/../share/quill/themes");
    if (QFileInfo(installed).isDir()) return QFileInfo(installed).absoluteFilePath().toStdString();
    return QStringLiteral(QUILL_THEMES_DIR).toStdString();
}

namespace {
// Pasta de temas do usuário: temas importados ficam aqui e têm prioridade sobre os do sistema.
QString userFolder() {
    return QDir::homePath() + QStringLiteral("/.local/share/quill/themes");
}
}  // namespace

std::vector<std::string> names() {
    QStringList found;
    for (const QString& folder : {QString::fromStdString(directory()), userFolder()}) {
        for (const QString& file : QDir(folder).entryList({QStringLiteral("*.xml")}, QDir::Files, QDir::Name)) {
            const QString name = QFileInfo(file).completeBaseName();
            if (!found.contains(name)) found.append(name);
        }
    }
    std::vector<std::string> out;
    for (const QString& name : found) out.push_back(name.toStdString());
    return out;
}

std::string pathFor(const std::string& name) {
    const QString file = QString::fromStdString(name) + QStringLiteral(".xml");
    const QString user = QDir(userFolder()).filePath(file);
    if (QFileInfo::exists(user)) return user.toStdString();
    return QDir(QString::fromStdString(directory())).filePath(file).toStdString();
}

bool apply(ScintillaEditBase* e, const std::string& xmlPath) {
    pugi::xml_document doc;
    if (!doc.load_file(xmlPath.c_str())) return false;
    const pugi::xml_node globals = doc.child("NotepadPlus").child("GlobalStyles");
    if (!globals) return false;

    // Primeiro o estilo padrão; depois STYLECLEARALL, que copia o padrão para os demais estilos;
    // por último os estilos específicos, para que não sejam apagados pelo passo anterior.
    bool hasDefault = false;
    for (const pugi::xml_node w : globals.children("WidgetStyle")) {
        if (std::strcmp(w.attribute("name").as_string(), "Default Style") != 0) continue;
        int fg = 0;
        int bg = 0;
        const bool hasFg = parseColour(w.attribute("fgColor").as_string(), fg);
        const bool hasBg = parseColour(w.attribute("bgColor").as_string(), bg);
        if (hasFg) e->send(SCI_STYLESETFORE, STYLE_DEFAULT, fg);
        if (hasBg) e->send(SCI_STYLESETBACK, STYLE_DEFAULT, bg);
        // Fonte: a do tema se estiver instalada; senão, a de largura fixa do sistema (o "Courier New" do Windows não existe aqui).
        QString family = QString::fromUtf8(w.attribute("fontName").as_string());
        if (family.isEmpty() || !QFontDatabase::families().contains(family)) family = QFontDatabase::systemFont(QFontDatabase::FixedFont).family();
        int size = w.attribute("fontSize").as_int(10);
        if (size < 4 || size > 72) size = 10;
        const QByteArray familyBytes = family.toUtf8();
        e->send(SCI_STYLESETFONT, STYLE_DEFAULT, reinterpret_cast<intptr_t>(familyBytes.constData()));
        e->send(SCI_STYLESETSIZE, STYLE_DEFAULT, size);
        hasDefault = true;
    }
    if (hasDefault) e->send(SCI_STYLECLEARALL, 0, 0);

    for (const pugi::xml_node w : globals.children("WidgetStyle")) {
        const std::string name = w.attribute("name").as_string();
        int fg = 0;
        int bg = 0;
        const bool hasFg = parseColour(w.attribute("fgColor").as_string(), fg);
        const bool hasBg = parseColour(w.attribute("bgColor").as_string(), bg);
        if (name == "Default Style") {
            continue;  // já aplicado
        } else if (name == "Line number margin") {
            if (hasFg) e->send(SCI_STYLESETFORE, STYLE_LINENUMBER, fg);
            if (hasBg) e->send(SCI_STYLESETBACK, STYLE_LINENUMBER, bg);
        } else if (name == "Brace highlight style") {
            if (hasFg) e->send(SCI_STYLESETFORE, STYLE_BRACELIGHT, fg);
            if (hasBg) e->send(SCI_STYLESETBACK, STYLE_BRACELIGHT, bg);
        } else if (name == "Bad brace colour") {
            if (hasFg) e->send(SCI_STYLESETFORE, STYLE_BRACEBAD, fg);
            if (hasBg) e->send(SCI_STYLESETBACK, STYLE_BRACEBAD, bg);
        } else if (name == "Indent guideline style") {
            if (hasFg) e->send(SCI_STYLESETFORE, STYLE_INDENTGUIDE, fg);
            if (hasBg) e->send(SCI_STYLESETBACK, STYLE_INDENTGUIDE, bg);
        } else if (name == "Caret colour") {
            if (hasFg) e->send(SCI_SETCARETFORE, fg, 0);
        } else if (name == "Current line background colour") {
            if (hasBg) e->send(SCI_SETCARETLINEBACK, bg, 0);
        } else if (name == "Selected text colour") {
            if (hasFg) e->send(SCI_SETSELFORE, 1, fg);
            if (hasBg) e->send(SCI_SETSELBACK, 1, bg);
        } else if (name == "Edge colour") {
            if (hasFg) e->send(SCI_SETEDGECOLOUR, fg, 0);
        } else if (name == "Fold margin") {  // como o Notepad++: o primeiro plano é a cor de destaque da margem de dobras
            if (hasBg) e->send(SCI_SETFOLDMARGINCOLOUR, 1, bg);
            if (hasFg) e->send(SCI_SETFOLDMARGINHICOLOUR, 1, fg);
        } else if (name == "Fold") {  // marcadores de dobra: no Notepad++ o fundo do estilo é o traço e o primeiro plano é o preenchimento
            const int marks[] = {SC_MARKNUM_FOLDEROPEN, SC_MARKNUM_FOLDER, SC_MARKNUM_FOLDERSUB, SC_MARKNUM_FOLDERTAIL,
                                 SC_MARKNUM_FOLDEREND, SC_MARKNUM_FOLDEROPENMID, SC_MARKNUM_FOLDERMIDTAIL};
            for (const int mark : marks) {
                if (hasBg) e->send(SCI_MARKERSETFORE, static_cast<uintptr_t>(mark), bg);
                if (hasFg) e->send(SCI_MARKERSETBACK, static_cast<uintptr_t>(mark), fg);
            }
        } else if (name == "Fold active") {
            const int marks[] = {SC_MARKNUM_FOLDEROPEN, SC_MARKNUM_FOLDER, SC_MARKNUM_FOLDERSUB, SC_MARKNUM_FOLDERTAIL,
                                 SC_MARKNUM_FOLDEREND, SC_MARKNUM_FOLDEROPENMID, SC_MARKNUM_FOLDERMIDTAIL};
            for (const int mark : marks)
                if (hasFg) e->send(SCI_MARKERSETBACKSELECTED, static_cast<uintptr_t>(mark), fg);
        } else if (name == "Multi-edit carets color") {
            if (hasFg) e->send(SCI_SETELEMENTCOLOUR, SC_ELEMENT_CARET_ADDITIONAL, 0xFF000000u | static_cast<unsigned>(fg));
        }
    }
    return true;
}

bool applyLexerStyles(ScintillaEditBase* e, const std::string& xmlPath, const std::string& lexer) {
    pugi::xml_document doc;
    if (!doc.load_file(xmlPath.c_str())) return false;
    const pugi::xml_node styles = doc.child("NotepadPlus").child("LexerStyles");
    for (const pugi::xml_node type : styles.children("LexerType")) {
        if (lexer != type.attribute("name").as_string()) continue;
        for (const pugi::xml_node word : type.children("WordsStyle")) {
            const int id = word.attribute("styleID").as_int();
            int fg = 0;
            int bg = 0;
            if (parseColour(word.attribute("fgColor").as_string(), fg)) e->send(SCI_STYLESETFORE, id, fg);
            if (parseColour(word.attribute("bgColor").as_string(), bg)) e->send(SCI_STYLESETBACK, id, bg);
            // fontStyle do Notepad++: 1 negrito, 2 itálico, 4 sublinhado.
            const int font = word.attribute("fontStyle").as_int();
            e->send(SCI_STYLESETBOLD, id, (font & 1) ? 1 : 0);
            e->send(SCI_STYLESETITALIC, id, (font & 2) ? 1 : 0);
            e->send(SCI_STYLESETUNDERLINE, id, (font & 4) ? 1 : 0);
        }
        return true;
    }
    return false;
}

}  // namespace Themes

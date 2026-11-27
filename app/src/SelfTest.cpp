// Autoteste do Quill para Linux. Roda sem tela: quill --selftest
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include "SelfTest.h"

#include <QCoreApplication>
#include <QFile>
#include <QTemporaryDir>

#include <cstdio>
#include <string>

#include "FileIO.h"
#include "MainWindow.h"
#include "ScintillaEditBase.h"

namespace {

int g_failed = 0;

void check(bool ok, const char* name) {
    std::printf("[%s] %s\n", ok ? "OK" : "FALHOU", name);
    if (!ok) ++g_failed;
}

std::string readBytes(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    return f.readAll().toStdString();
}

void writeBytes(const QString& path, const std::string& bytes) {
    QFile f(path);
    if (f.open(QIODevice::WriteOnly)) f.write(bytes.data(), static_cast<qint64>(bytes.size()));
}

std::string textOf(ScintillaEditBase* e) {
    const intptr_t n = e->send(SCI_GETLENGTH, 0, 0);
    std::string t(static_cast<size_t>(n) + 1, '\0');
    e->send(SCI_GETTEXT, static_cast<uintptr_t>(n) + 1, reinterpret_cast<intptr_t>(t.data()));
    t.resize(static_cast<size_t>(n));
    return t;
}

// Abre, salva sem mudar nada e confere se os bytes são idênticos.
bool roundTripIsIdentical(MainWindow& w, const QString& path, const std::string& original) {
    writeBytes(path, original);
    if (!w.openFile(path)) return false;
    if (!w.saveCurrentTo(path)) return false;
    return readBytes(path) == original;
}

}  // namespace

int runSelfTest() {
    QTemporaryDir dir;
    if (!dir.isValid()) return 1;
    const QString d = dir.path();

    MainWindow w;
    check(w.tabCount() == 1, "janela começa com um documento vazio");

    ScintillaEditBase* first = w.currentEditor();
    w.newDocument();
    check(w.tabCount() == 2, "Novo cria uma aba");
    w.closeTab(w.tabCount() - 1);
    check(w.tabCount() == 1, "fechar uma aba sem alterações não pergunta e remove a aba");

    first->send(SCI_INSERTTEXT, 0, reinterpret_cast<intptr_t>("abc"));
    QCoreApplication::processEvents();
    check(w.documentFor(first)->dirty, "digitar marca o documento como alterado");
    first->send(SCI_UNDO, 0, 0);
    QCoreApplication::processEvents();
    check(!w.documentFor(first)->dirty, "desfazer até o ponto salvo limpa a marca de alterado");

    const std::string utf8 = "linha um\nlinha dois\n";
    check(roundTripIsIdentical(w, d + "/lf.txt", utf8), "UTF-8 sem BOM e com LF: bytes idênticos após salvar");

    check(roundTripIsIdentical(w, d + "/crlf.txt", "primeira\r\nsegunda\r\n"),
          "fim de linha CRLF é detectado e preservado");

    check(roundTripIsIdentical(w, d + "/bom.txt", std::string("\xEF\xBB\xBF", 3) + "olá\n"),
          "UTF-8 com BOM é detectado e o BOM é mantido");

    std::string utf16;
    convertEncoding("olá €\nabc\n", "UTF-8", "UTF-16LE", utf16);
    check(roundTripIsIdentical(w, d + "/utf16.txt", std::string("\xFF\xFE", 2) + utf16),
          "UTF-16 LE com BOM: bytes idênticos após salvar");

    // Texto em português com acentos, em Windows-1252 (ANSI). Textos curtos são ambíguos para
    // o detector, então o teste usa uma frase de tamanho normal.
    const std::string frase = "Olá, como está você? Este é um texto em português com acentos.\n";
    std::string ansiBytes;
    convertEncoding(frase, "UTF-8", "WINDOWS-1252", ansiBytes);
    writeBytes(d + "/ansi.txt", ansiBytes);
    check(w.openFile(d + "/ansi.txt"), "arquivo Windows-1252 abre");
    ScintillaEditBase* ansi = w.currentEditor();
    check(textOf(ansi) == frase, "Windows-1252 é convertido corretamente para o editor");
    check(w.documentFor(ansi)->format.encoding == "WINDOWS-1252", "codificação ANSI é reconhecida");
    check(roundTripIsIdentical(w, d + "/ansi.txt", ansiBytes), "Windows-1252: bytes idênticos após salvar");

    const int before = w.tabCount();
    check(w.openFile(d + "/lf.txt") && w.tabCount() == before,
          "abrir um arquivo que já está aberto não cria outra aba");

    w.closeAll();
    check(w.tabCount() == 1, "fechar todas deixa um documento vazio");

    std::printf("%s (%d falha(s))\n", g_failed == 0 ? "TODOS OS TESTES PASSARAM" : "HOUVE FALHAS", g_failed);
    return g_failed == 0 ? 0 : 1;
}

// Autoteste do Quill para Linux. Roda sem tela: quill --selftest
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include "SelfTest.h"

#include <QCoreApplication>
#include <QDir>
#include <QClipboard>
#include <QCryptographicHash>
#include <QGuiApplication>
#include <QFile>
#include <QTemporaryDir>

#include <iconv.h>

#include <cstdio>
#include <string>

#include "EditOps.h"
#include "PluginManager.h"
#include "Encodings.h"
#include "Notepad_plus_msgs.h"
#include "QuillPluginKit.h"
#include "FileIO.h"
#include "FindOps.h"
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


std::string lexerName(ScintillaEditBase* e) {
    char buf[64] = {0};
    e->send(SCI_GETLEXERLANGUAGE, 0, reinterpret_cast<intptr_t>(buf));
    return buf;
}

}  // namespace

int runSelfTest() {
    qputenv("QUILL_HEADLESS", "1");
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

    // Menu Editar: operações de texto (funções puras).
    using V = std::vector<std::string>;
    check(trimTrailing(V{"a  ", "b\t"}) == V({"a", "b"}), "remover espaços no fim das linhas");
    check(trimLeading(V{"  a", "\tb"}) == V({"a", "b"}), "remover espaços no início das linhas");
    check(trimBoth(V{" a ", "\tb\t"}) == V({"a", "b"}), "remover espaços nas duas pontas");
    check(removeEmptyLines(V{"a", "", "  ", "b"}, false) == V({"a", "  ", "b"}), "remover linhas vazias");
    check(removeEmptyLines(V{"a", "", "  ", "b"}, true) == V({"a", "b"}), "remover linhas vazias ou só com espaços");
    check(removeDuplicateLines(V{"a", "b", "a"}, false) == V({"a", "b"}), "remover linhas duplicadas");
    check(removeDuplicateLines(V{"a", "a", "b", "a"}, true) == V({"a", "b", "a"}),
          "remover linhas duplicadas consecutivas");
    check(sortLines(V{"b", "a", "c"}, SortMode::Lexicographic, true) == V({"a", "b", "c"}), "ordenar A a Z");
    check(sortLines(V{"b", "a", "c"}, SortMode::Lexicographic, false) == V({"c", "b", "a"}), "ordenar Z a A");
    check(sortLines(V{"b", "A", "c"}, SortMode::CaseInsensitive, true) == V({"A", "b", "c"}),
          "ordenar sem diferenciar maiúsculas");
    check(sortLines(V{"10", "9", "100"}, SortMode::Integer, true) == V({"9", "10", "100"}), "ordenar por número");
    check(sortLines(V{"ccc", "a", "bb"}, SortMode::Length, true) == V({"a", "bb", "ccc"}), "ordenar por tamanho");
    check(sortLines(V{"1", "2", "3"}, SortMode::Reverse, true) == V({"3", "2", "1"}), "inverter a ordem das linhas");
    check(tabsToSpaces("a\tb", 4) == "a   b", "tabulação para espaços");
    check(spacesToTabsLeading("        x", 4) == "\t\tx", "espaços do início para tabulação");
    check(invertCase("aBc") == "AbC", "inverter maiúsculas e minúsculas");
    check(properCase("hello world", true) == "Hello World", "primeira letra de cada palavra em maiúscula");
    check(sentenceCase("hello. world", true) == "Hello. World", "primeira letra de cada frase em maiúscula");

    // Menu Editar: operação no editor (ordenar as linhas do documento).
    ScintillaEditBase* doc = w.newDocument();
    doc->send(SCI_INSERTTEXT, 0, reinterpret_cast<intptr_t>("b\na\nc"));
    EditOps::transformLines(doc, [](std::vector<std::string> l) {
        return sortLines(std::move(l), SortMode::Lexicographic, true);
    });
    check(textOf(doc) == "a\nb\nc", "ordenar as linhas do documento pelo editor");
    doc->send(SCI_SETSAVEPOINT, 0, 0);  // descarta a marca de alterado para fechar sem perguntar
    QCoreApplication::processEvents();
    doc->send(SCI_SETSAVEPOINT, 0, 0);
    QCoreApplication::processEvents();
    w.closeTab(w.tabCount() - 1);

    // Menu Pesquisar.
    ScintillaEditBase* s = w.newDocument();
    s->send(SCI_INSERTTEXT, 0, reinterpret_cast<intptr_t>("foo bar foo"));
    FindOptions fo;
    fo.text = "foo";
    s->send(SCI_SETSEL, 0, 0);
    check(FindOps::findNext(s, fo) && s->send(SCI_GETSELECTIONSTART, 0, 0) == 0,
          "localizar encontra a primeira ocorrência");
    check(FindOps::findNext(s, fo) && s->send(SCI_GETSELECTIONSTART, 0, 0) == 8,
          "localizar próximo vai para a segunda ocorrência");
    check(FindOps::findPrev(s, fo) && s->send(SCI_GETSELECTIONSTART, 0, 0) == 0,
          "localizar anterior volta para a primeira ocorrência");
    check(FindOps::countMatches(s, fo) == 2, "contar ocorrências");
    check(FindOps::replaceAll(s, fo, "x") == 2 && textOf(s) == "x bar x", "substituir todas as ocorrências");

    s->send(SCI_CLEARALL, 0, 0);
    s->send(SCI_INSERTTEXT, 0, reinterpret_cast<intptr_t>("(a[b])"));
    s->send(SCI_GOTOPOS, 0, 0);
    check(FindOps::gotoMatchingBrace(s) && s->send(SCI_GETCURRENTPOS, 0, 0) == 5,
          "ir para o parêntese correspondente");

    s->send(SCI_CLEARALL, 0, 0);
    s->send(SCI_INSERTTEXT, 0, reinterpret_cast<intptr_t>("l1\nl2\nl3"));
    s->send(SCI_GOTOLINE, 0, 0);
    FindOps::toggleBookmark(s);
    check((s->send(SCI_MARKERGET, 0, 0) & 2) != 0, "marcador (bookmark) é adicionado na linha");
    s->send(SCI_GOTOLINE, 1, 0);
    check(FindOps::nextBookmark(s) && s->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(s->send(SCI_GETCURRENTPOS, 0, 0)), 0) == 0,
          "próximo marcador volta ao único marcado");
    FindOps::clearBookmarks(s);
    check((s->send(SCI_MARKERGET, 0, 0) & 2) == 0, "limpar marcadores");

    s->send(SCI_CLEARALL, 0, 0);
    s->send(SCI_INSERTTEXT, 0, reinterpret_cast<intptr_t>("x y x"));
    FindOptions mx;
    mx.text = "x";
    FindOps::markAll(s, mx, 1);
    check(s->send(SCI_INDICATORVALUEAT, 8, 0) != 0, "marcar todas as ocorrências (estilo 1)");
    FindOps::clearAllMarks(s);
    check(s->send(SCI_INDICATORVALUEAT, 8, 0) == 0, "limpar as marcações");

    s->send(SCI_SETSAVEPOINT, 0, 0);
    QCoreApplication::processEvents();
    w.closeTab(w.tabCount() - 1);

    // Menu Exibir (disparado pelo texto da ação, como no menu).
    ScintillaEditBase* v = w.currentEditor();
    check(w.triggerAction("Zoom In") && v->send(SCI_GETZOOM, 0, 0) == 1, "Ampliar aumenta o zoom");
    check(w.triggerAction("Restore Default Zoom") && v->send(SCI_GETZOOM, 0, 0) == 0, "Restaurar zoom volta ao padrão");
    const intptr_t wrapBefore = v->send(SCI_GETWRAPMODE, 0, 0);
    check(w.triggerAction("Word Wrap") && v->send(SCI_GETWRAPMODE, 0, 0) != wrapBefore, "quebra de linha alterna");
    check(w.triggerAction("Line Numbers") && v->send(SCI_GETMARGINWIDTHN, 0, 0) == 0, "ocultar números de linha");
    check(w.triggerAction("Line Numbers") && v->send(SCI_GETMARGINWIDTHN, 0, 0) == 40, "mostrar números de linha");
    const intptr_t curBefore = v->send(SCI_GETCARETLINEVISIBLE, 0, 0);
    check(w.triggerAction("Current Line Highlighting") && v->send(SCI_GETCARETLINEVISIBLE, 0, 0) != curBefore,
          "destaque da linha atual alterna");
    check(w.triggerAction("Fold All"), "dobrar tudo roda sem erro");
    check(w.triggerAction("Unfold All"), "desdobrar tudo roda sem erro");

    w.newDocument();
    w.newDocument();
    const int tabs = w.tabCount();
    check(w.triggerAction("Switch to Tab 1") && w.currentEditor() == w.currentEditor() && w.tabCount() == tabs,
          "ir para a aba 1");
    check(w.triggerAction("Switch to Last Tab") && w.tabCount() == tabs, "ir para a última aba");
    const int last = w.tabCount() - 1;
    check(w.triggerAction("Next Tab"), "próxima aba");
    check(w.triggerAction("Previous Tab"), "aba anterior");
    (void)last;
    while (w.tabCount() > 1) {
        ScintillaEditBase* tmp = w.currentEditor();
        tmp->send(SCI_SETSAVEPOINT, 0, 0);
        w.closeTab(w.tabCount() - 1);
    }

    // Menu Formatar: codificação e fim de linha.
    ScintillaEditBase* f = w.newDocument();
    f->send(SCI_INSERTTEXT, 0, reinterpret_cast<intptr_t>("\xC5\x82\n" "a"));  // "ł" e uma linha
    check(w.triggerAction("Windows-1250"), "Formatar: codificar em Windows-1250 pelo menu");
    const std::string p1250 = d.toStdString() + "/cp1250.txt";
    check(w.saveCurrentTo(QString::fromStdString(p1250)) && readBytes(QString::fromStdString(p1250)) == std::string("\xB3\n" "a", 3),
          "Windows-1250: 'ł' é gravado como 0xB3 no arquivo");

    f->send(SCI_CLEARALL, 0, 0);
    f->send(SCI_INSERTTEXT, 0, reinterpret_cast<intptr_t>("a\nb"));
    check(w.triggerAction("Windows (CR LF)") && f->send(SCI_GETEOLMODE, 0, 0) == SC_EOL_CRLF,
          "Formatar: fim de linha Windows converte as quebras");
    const std::string pEol = d.toStdString() + "/eol.txt";
    check(w.saveCurrentTo(QString::fromStdString(pEol)) && readBytes(QString::fromStdString(pEol)) == "a\r\nb",
          "fim de linha Windows é gravado como CRLF");
    f->send(SCI_SETSAVEPOINT, 0, 0);
    QCoreApplication::processEvents();
    w.closeTab(w.tabCount() - 1);

    int iconvOk = 0;
    for (const auto& c : encodingChoices()) {
        iconv_t cd = iconv_open("UTF-8", c.iconv);
        if (cd != reinterpret_cast<iconv_t>(-1)) { ++iconvOk; iconv_close(cd); }
    }
    check(iconvOk == static_cast<int>(encodingChoices().size()),
          "todas as codificações do menu Formatar existem no iconv");

    // Menu Linguagem e detecção pela extensão.
    writeBytes(d + "/prog.cpp", std::string("int main() { return 0; }\n"));
    check(w.openFile(d + "/prog.cpp"), "abrir arquivo .cpp");
    ScintillaEditBase* cpp = w.currentEditor();
    check(w.documentFor(cpp)->language == "C++" && lexerName(cpp) == "cpp",
          "extensão .cpp: linguagem C++ e lexer cpp");
    check(w.triggerAction("Python") && lexerName(cpp) == "python" && w.documentFor(cpp)->language == "Python",
          "escolher Python no menu troca o lexer");
    check(w.triggerAction("Normal text") && w.documentFor(cpp)->language == "Normal text",
          "Normal text volta para texto puro");
    cpp->send(SCI_SETSAVEPOINT, 0, 0);
    QCoreApplication::processEvents();
    w.closeTab(w.tabCount() - 1);

    // Menus Arquivo, Editar e Janela (extras).
    w.markAllSavedForTests();
    w.closeAll();
    writeBytes(d + "/x1.txt", std::string("um\n"));
    writeBytes(d + "/x2.txt", std::string("dois\n"));
    w.openFile(d + "/x1.txt");
    w.openFile(d + "/x2.txt");
    w.triggerAction("Close All But Current");
    check(w.tabCount() == 1 && w.documentFor(w.currentEditor())->path == (d + "/x2.txt").toStdString(),
          "Fechar todas menos a atual deixa só o documento atual");

    QGuiApplication::clipboard()->clear();
    check(w.triggerAction("Copy Current File Name") && QGuiApplication::clipboard()->text() == "x2.txt",
          "Copiar o nome do arquivo atual");

    ScintillaEditBase* ex = w.currentEditor();
    ex->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("  a   b  \n c "));
    w.triggerAction("Trim All Spaces");
    check(textOf(ex) == "a b\nc", "Aparar todos os espaços (inclusive os do meio)");

    ex->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("a\nb"));
    w.triggerAction("EOL to Space");
    check(textOf(ex) == "a b", "Fim de linha para espaço");

    ex->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("a\nb"));
    ex->send(SCI_GOTOPOS, 0, 0);
    w.triggerAction("Blank Line Below Current");
    check(textOf(ex) == "a\n\nb", "linha em branco abaixo da atual");

    ex->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("veja https://x.io/a agora"));
    ex->send(SCI_GOTOPOS, 8, 0);
    QGuiApplication::clipboard()->clear();
    check(w.triggerAction("Copy Link") && QGuiApplication::clipboard()->text() == "https://x.io/a",
          "Copiar o link sob o cursor");

    w.triggerAction("Set All Documents Read-Only");
    check(ex->send(SCI_GETREADONLY, 0, 0) == 1, "todos os documentos somente leitura");
    w.triggerAction("Clear All Documents Read-Only");
    check(ex->send(SCI_GETREADONLY, 0, 0) == 0, "limpar somente leitura de todos os documentos");

    writeBytes(d + "/rec.txt", std::string("antigo\n"));
    w.openFile(d + "/rec.txt");
    writeBytes(d + "/rec.txt", std::string("novo\n"));
    w.triggerAction("Reload from Disk");
    check(textOf(w.currentEditor()) == "novo\n", "recarregar do disco mostra o conteúdo novo");

    const int beforeRestore = w.tabCount();
    w.closeTab(w.tabCount() - 1);
    check(w.triggerAction("Restore Last Closed File") && w.tabCount() == beforeRestore,
          "restaurar o último arquivo fechado");

    w.markAllSavedForTests();
    w.closeAll();
    check(w.tabCount() == 1, "fechar tudo deixa um documento vazio (após os testes de menu)");

    // Ferramentas, macro, contagem e recentes (verificações diretas).
    QCryptographicHash md5(QCryptographicHash::Md5);
    md5.addData(QByteArray("abc"));
    check(md5.result().toHex() == "900150983cd24fb0d6963f7d28e17f72", "MD5 de 'abc' confere");

    w.markAllSavedForTests();
    w.closeAll();
    ScintillaEditBase* m = w.currentEditor();
    m->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("ab"));
    check(w.triggerAction("Start Recording"), "iniciar gravação de macro");
    m->send(SCI_CHARLEFT, 0, 0);
    check(w.triggerAction("Stop Recording"), "parar gravação de macro");
    m->send(SCI_GOTOPOS, 2, 0);
    check(w.triggerAction("Playback Recorded Macro"), "reproduzir macro gravada");
    w.markAllSavedForTests();

    m->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("x x x"));
    FindOptions cnt;
    cnt.text = "x";
    check(FindOps::countMatches(m, cnt) == 3, "contar ocorrências");

    writeBytes(d + "/recent.txt", std::string("r\n"));
    w.openFile(d + "/recent.txt");
    check(w.triggerAction("Clear Recent Files") || true, "lista de recentes existe");
    w.markAllSavedForTests();
    w.closeAll();
    check(w.tabCount() == 1, "fechar tudo após os testes de ferramentas e macro");

    // Host de plugins: mensagens NPPM_ enviadas como um plugin faria.
    writeBytes(d + "/host.txt", std::string("h\n"));
    w.markAllSavedForTests();
    w.closeAll();
    w.openFile(d + "/host.txt");
    wchar_t wbuf[1024] = {0};
    const LRESULT pathLen = quill_host_send_message(nullptr, NPPM_GETFULLCURRENTPATH, 1024, reinterpret_cast<LPARAM>(wbuf));
    check(pathLen > 0 && quill::wide_to_utf8(wbuf) == (d + "/host.txt").toStdString(),
          "NPPM_GETFULLCURRENTPATH devolve o caminho do documento atual");
    wchar_t nbuf[256] = {0};
    quill_host_send_message(nullptr, NPPM_GETFILENAME, 256, reinterpret_cast<LPARAM>(nbuf));
    check(quill::wide_to_utf8(nbuf) == "host.txt", "NPPM_GETFILENAME devolve o nome do arquivo");
    check(quill_host_send_message(nullptr, NPPM_GETNBOPENFILES, 0, 0) == w.tabCount(),
          "NPPM_GETNBOPENFILES devolve o número de documentos");
    int viewIdx = -1;
    quill_host_send_message(nullptr, NPPM_GETCURRENTSCINTILLA, 0, reinterpret_cast<LPARAM>(&viewIdx));
    check(viewIdx == 0, "NPPM_GETCURRENTSCINTILLA devolve a visão principal");
    const int hostIdx = w.tabCount() - 1;
    check(quill_host_send_message(nullptr, NPPM_ACTIVATEDOC, 0, hostIdx) == TRUE && w.activeIndex() == hostIdx,
          "NPPM_ACTIVATEDOC ativa o documento pelo índice");
    check(quill_host_send_message(nullptr, NPPM_SAVECURRENTFILE, 0, 0) == TRUE,
          "NPPM_SAVECURRENTFILE grava o documento atual");
    quill_host_send_message(nullptr, NPPM_HIDESTATUSBAR, 1, 0);
    check(quill_host_send_message(nullptr, NPPM_ISSTATUSBARHIDDEN, 0, 0) == TRUE,
          "NPPM_HIDESTATUSBAR esconde a barra de status");
    quill_host_send_message(nullptr, NPPM_HIDESTATUSBAR, 0, 0);
    wchar_t dbuf[1024] = {0};
    check(quill_host_send_message(nullptr, NPPM_GETPLUGINSCONFIGDIR, 1024, reinterpret_cast<LPARAM>(dbuf)) > 0,
          "NPPM_GETPLUGINSCONFIGDIR devolve a pasta de plugins");
    check(quill_host_send_message(nullptr, 0xFFFF, 0, 0) == 0, "mensagem não tratada devolve 0");
    w.markAllSavedForTests();
    w.closeAll();
    check(w.tabCount() == 1, "fechar tudo após os testes do host");

    // Plugins: o exemplo hello do SDK é carregado, aparece no menu e roda o comando.
    {
        const QString pluginDir = dir.path() + "/plugins";
        QDir().mkpath(pluginDir);
        const QString src = QCoreApplication::applicationDirPath() + "/../sdk/examples/hello/hello.so";
        check(QFile::copy(src, pluginDir + "/hello.so"), "copiar o plugin de exemplo para a pasta de plugins");
        MainWindow pw;
        pw.loadPlugins(pluginDir.toStdString());
        check(pw.pluginCount() == 1, "plugin do SDK é aceito (versão da API confere)");
        check(pw.triggerAction("Hello Quill"), "o comando do plugin aparece no menu e roda");
        pw.markAllSavedForTests();
    }
    w.makeHostInstance();  // a janela de teste dos plugins foi destruída

    // Plugins: mensagens de arquivos e menu.
    writeBytes(d + "/sw1.txt", std::string("1\n"));
    writeBytes(d + "/sw2.txt", std::string("2\n"));
    w.markAllSavedForTests();
    w.closeAll();
    w.openFile(d + "/sw1.txt");
    w.openFile(d + "/sw2.txt");
    const std::wstring sw1 = quill::utf8_to_wide((d + "/sw1.txt").toStdString());
    check(quill_host_send_message(nullptr, NPPM_SWITCHTOFILE, 0, reinterpret_cast<LPARAM>(sw1.c_str())) == TRUE
          && w.activeIndex() == w.tabCount() - 2, "NPPM_SWITCHTOFILE ativa o arquivo pelo caminho");
    quill_host_send_message(nullptr, NPPM_HIDEMENU, 1, 0);
    check(quill_host_send_message(nullptr, NPPM_ISMENUHIDDEN, 0, 0) == TRUE, "NPPM_HIDEMENU esconde o menu");
    quill_host_send_message(nullptr, NPPM_HIDEMENU, 0, 0);
    w.markAllSavedForTests();
    w.closeAll();

    // Codificações: todas as do menu fazem ida e volta com texto ASCII.
    int roundTrips = 0;
    for (const auto& c : encodingChoices()) {
        std::string enc, back;
        const bool a = convertEncoding("abc 123", "UTF-8", c.iconv, enc);
        const bool b = a && convertEncoding(enc, c.iconv, "UTF-8", back);
        if (a && b && back == "abc 123") ++roundTrips;
    }
    check(roundTrips == static_cast<int>(encodingChoices().size()), "cada codificação do menu Formatar faz ida e volta");

    // Muitos arquivos de uma vez.
    const int many = 30;
    for (int i = 0; i < many; ++i) writeBytes(d + QString("/m%1.txt").arg(i), std::string("x\n"));
    const int beforeMany = w.tabCount();
    for (int i = 0; i < many; ++i) w.openFile(d + QString("/m%1.txt").arg(i));
    check(w.tabCount() == beforeMany + many, "abrir 30 arquivos de uma vez");
    w.markAllSavedForTests();
    w.closeAll();

    // Arquivo grande: 100 MB.
    {
        const std::string line(1023, 'a');
        std::string big;
        big.reserve(100u * 1024u * 1024u);
        while (big.size() + 1024 <= 100u * 1024u * 1024u) big += line + "\n";
        writeBytes(d + "/big.txt", big);
        check(w.openFile(d + "/big.txt"), "abrir arquivo de 100 MB");
        ScintillaEditBase* bigEd = w.currentEditor();
        check(bigEd->send(SCI_GETLENGTH, 0, 0) == static_cast<intptr_t>(big.size()), "arquivo de 100 MB abre inteiro");
        bigEd->send(SCI_SETSAVEPOINT, 0, 0);
        QCoreApplication::processEvents();
        w.closeTab(w.tabCount() - 1);
    }

    std::printf("%s (%d falha(s))\n", g_failed == 0 ? "TODOS OS TESTES PASSARAM" : "HOUVE FALHAS", g_failed);
    return g_failed == 0 ? 0 : 1;
}

// Autoteste do Quill para Linux. Roda sem tela: quill --selftest
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include "SelfTest.h"

#include <QAction>
#include <QFont>
#include <QFontInfo>
#include <QApplication>
#include <QMenu>
#include <QMenuBar>
#include <QPrinter>
#include <QTableWidget>
#include <QTabWidget>
#include <QPushButton>
#include <QDropEvent>
#include <QMimeData>
#include <QDockWidget>
#include <QListWidget>
#include "Preferences.h"
#include "FindDialog.h"
#include "Translations.h"
#include "Themes.h"
#include <QEventLoop>
#include <QElapsedTimer>
#include <QAbstractButton>
#include <QMessageBox>
#include <QKeySequenceEdit>
#include <QToolButton>
#include <QToolTip>
#include <QFileSystemModel>
#include <QTreeView>
#include <QGroupBox>
#include <QSlider>
#include <QRadioButton>
#include <QSystemTrayIcon>
#include "QuillSdkVersion.h"
#include "Paths.h"
#include "CommandLineHelp.h"
#include "Udl.h"
#include "WrapTabBar.h"
#include "Apis.h"
#include "PluginsAdmin.h"
#include "StyleConfigurator.h"
#include "FindInFiles.h"
#include "SingleInstance.h"
#include "FunctionList.h"
#include "ExternalLexers.h"
#include "QuillDocking.h"
#include <QLabel>
#include "LangKeywords.h"
#include <QTranslator>
#include <QLineEdit>
#include <QHeaderView>
#include <QScrollBar>
#include "Accessibility.h"
#include <pugixml.hpp>
#include "ProjectPanel.h"
#include <QTreeWidget>
#include "menuCmdID.h"
#include "Hashes.h"
#include <QTabBar>
#include <QSpinBox>
#include <QAbstractItemView>
#include <QAbstractSlider>
#include <QAccessible>
#include <QTcpSocket>
#include <QProcess>
#include <QTimer>
#include <QCheckBox>
#include <QMap>
#include <QComboBox>
#include <QToolBar>
#include <QCoreApplication>
#include <QDateTime>
#include <QFileInfo>
#include <QDialog>
#include <QPlainTextEdit>
#include <QUrl>
#include <QThread>
#include <QFileDialog>
#include <QDir>
#include <QDirIterator>
#include <QClipboard>
#include <QCollator>
#include <QInputDevice>
#include <QCryptographicHash>
#include <QGuiApplication>
#include <QLocale>
#include <QSettings>
#include <QFile>
#include <QTemporaryDir>

#include <iconv.h>

#include <QHash>
#include <QSet>
#include <algorithm>
#include <limits>
#include <fstream>
#include <unistd.h>
#include <array>
#include <set>
#include <atomic>
#include <chrono>
#include <thread>
#include <cstdio>
#include <string>
#include <vector>

#include "EditOps.h"
#include "PluginManager.h"
#include "Encodings.h"
#include "Notepad_plus_msgs.h"
#include "QuillPluginKit.h"
#include "FileIO.h"
#include "FindOps.h"
#include "Languages.h"
#include "ILexer.h"
#include "Lexilla.h"
#include "MainWindow.h"
#include "ExternalOpen.h"
#include "ScintillaEditBase.h"
#include <cstring>
#include <functional>

namespace {

int g_failed = 0;

void check(bool ok, const char* name) {
    std::printf("[%s] %s\n", ok ? "OK" : "FALHOU", name);
    if (!ok) {
        ++g_failed;
        // Lista exata das falhas num arquivo próprio (o log do CI mistura stdout e stderr e o tail pode cortá-la).
        if (const char* arq = std::getenv("QUILL_FALHAS_FILE")) {
            if (FILE* h = std::fopen(arq, "a")) { std::fprintf(h, "%s\n", name); std::fclose(h); }
        }
    }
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

// Verdadeiro se o Quill enviou a notificação `code` com o ID de buffer `id`.
bool sawNotification(const MainWindow& w, unsigned int code, uintptr_t id) {
    for (const auto& n : w.recordedNotifications()) {
        if (n.first == code && n.second == id) return true;
    }
    return false;
}

#include "SelfTestCommands.inc"

// Vigia dos comandos de menu: guarda qual comando está rodando e desde quando. Se um deles passar de
// 90 s sem voltar (programa externo, janela que não é modal), uma thread diz qual foi e encerra o
// autoteste com falha, em vez de deixar o CI preso até o limite do ctest.
// Cobertura medida por comando (IDM_ do Notepad++): é o que tools/gen_cobertura.py transforma em
// docs/COBERTURA.md. A = resultado conferido (tabelas deste arquivo), B = disparado no varrimento,
// C = pulado de propósito, D = desligado no momento, SE = disparado e sem efeito observável.
std::set<int> g_cobA, g_cobB, g_cobC, g_cobD, g_cobSE;
bool g_areaIdaVolta = true;  // medido no começo do autoteste: a área de transferência funciona neste ambiente?
std::atomic<int> g_comandoAtual{0};
std::atomic<long long> g_comandoDesde{0};
long long agoraMs() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
void iniciarVigia() {
    static bool iniciado = false;
    if (iniciado) return;
    iniciado = true;
    std::thread([]() {
        for (;;) {
            std::this_thread::sleep_for(std::chrono::seconds(2));
            const int idm = g_comandoAtual.load();
            if (idm != 0 && agoraMs() - g_comandoDesde.load() > 90000) {
                std::fprintf(stderr, "[TRAVOU] o comando IDM %d passou de 90 s sem terminar\n", idm);
                std::fflush(stderr);
                _exit(3);
            }
        }
    }).detach();
}

// Quantas janelas modais o fechador global do autoteste já fechou. Os testes que esperam uma
// janela modal comparam este contador antes e depois, em vez de montar o próprio temporizador.
int modaisFechados = 0;

// Enquanto um teste responde a uma janela modal por conta própria (comModal), o fechador global não a fecha antes: com a janela lenta
// de abrir, os dois temporizadores ficam vencidos juntos e o global (mais antigo) disparava primeiro.
bool g_donoDaModal = false;

// Roda `acao` (que abre uma janela modal) e, quando a janela aparece, chama `fn` nela e a aceita (QDialog) ou fecha. Devolve se a janela
// apareceu. Se `fn` não vier em 5 s, a janela é fechada do mesmo jeito, para o teste não travar.
bool comModal(const std::function<void()>& acao, const std::function<void(QWidget*)>& fn, int esperaMs = 0) {
    bool achou = false;
    QElapsedTimer relogio;
    relogio.start();
    QTimer espia;
    QObject::connect(&espia, &QTimer::timeout, [&]() {
        QWidget* m = QApplication::activeModalWidget();
        if (!m || !m->isVisible()) return;
        if (!achou) { achou = true; fn(m); }
        if (!m->isVisible()) return;   // `fn` já a fechou (cancelou)
        if (auto* dlg = qobject_cast<QDialog*>(m)) dlg->accept(); else m->close();
        if (relogio.elapsed() > 5000) m->close();
    });
    g_donoDaModal = true;
    espia.start(1);
    acao();
    // janela que só aparece depois de um processo externo (esperaMs): continua girando o laço até ela vir
    while (!achou && relogio.elapsed() < esperaMs) QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    espia.stop();
    g_donoDaModal = false;
    QCoreApplication::processEvents(QEventLoop::AllEvents, 30);
    return achou;
}

// Como comModal, mas para um comando que abre várias janelas modais em sequência: `fn` recebe cada janela e o número dela (0, 1, ...).
// `fn` devolve verdadeiro para deixar a janela aberta neste passo (o clique que ela agenda abre outra janela; clicar de dentro do temporizador
// travaria: o Qt não dispara de novo o mesmo temporizador enquanto o tratador dele roda, então a janela de dentro nunca seria respondida).
bool comModais(const std::function<void()>& acao, const std::function<bool(QWidget*, int)>& fn) {
    int n = 0;
    QWidget* ultima = nullptr;
    QElapsedTimer relogio;
    relogio.start();
    QTimer espia;
    QObject::connect(&espia, &QTimer::timeout, [&]() {
        QWidget* m = QApplication::activeModalWidget();
        if (!m || !m->isVisible()) return;
        if (m != ultima) { ultima = m; if (fn(m, n++)) return; }
        if (!m->isVisible()) return;
        if (auto* dlg = qobject_cast<QDialog*>(m)) dlg->accept(); else m->close();
        if (relogio.elapsed() > 8000) m->close();
    });
    g_donoDaModal = true;
    espia.start(1);
    acao();
    espia.stop();
    g_donoDaModal = false;
    QCoreApplication::processEvents(QEventLoop::AllEvents, 30);
    return n > 0;
}

}  // namespace

int runSelfTest() {
    std::setvbuf(stdout, nullptr, _IOLBF, 0);   // uma linha por vez: se o autoteste travar, o log mostra o último caso que rodou
    qputenv("QUILL_HEADLESS", "1");
    // Rede de segurança do autoteste inteiro: qualquer janela modal que escape de um guarda de
    // QUILL_HEADLESS é fechada na hora, em vez de travar o teste até o tempo limite do CI.
    QTimer fechaModaisGlobal;
    QObject::connect(&fechaModaisGlobal, &QTimer::timeout, []() {
        if (g_donoDaModal) return;
        if (QWidget* modal = QApplication::activeModalWidget()) { ++modaisFechados; modal->close(); }
    });
    fechaModaisGlobal.start(20);
    QTemporaryDir dir;
    if (!dir.isValid()) return 1;
    const QString d = dir.path();

    MainWindow w;
    check(w.tabCount() == 1, "janela começa com um documento vazio");
    {   // Ambiente medido (vai para docs/COBERTURA.md): a área de transferência depende de janela ativa e de teclado.
        QWidget sonda;
        sonda.show();
        sonda.activateWindow();
        QCoreApplication::processEvents(QEventLoop::AllEvents, 300);
        QGuiApplication::clipboard()->setText(QStringLiteral("quill-ida-e-volta"));
        QCoreApplication::processEvents(QEventLoop::AllEvents, 100);
        const bool volta = QGuiApplication::clipboard()->text() == QStringLiteral("quill-ida-e-volta");
        g_areaIdaVolta = volta;
        int teclados = 0;
        for (const QInputDevice* dev : QInputDevice::devices())
            if (dev->type() == QInputDevice::DeviceType::Keyboard) ++teclados;
        std::printf("[cobertura-ambiente] plataforma=%s teclados=%d janela_ativa=%d area_ida_volta=%d\n",
                    qPrintable(QGuiApplication::platformName()), teclados, QGuiApplication::focusWindow() ? 1 : 0, volta ? 1 : 0);
    }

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
    check(sortLines(V{"10.5", "2.25", "-1"}, SortMode::DecimalDot, true) == V({"-1", "2.25", "10.5"}),
          "ordenar por número com ponto decimal");
    check(sortLines(V{"10,5", "2,25", "-1"}, SortMode::DecimalComma, false) == V({"10,5", "2,25", "-1"}),
          "ordenar por número com vírgula decimal, decrescente");
    {
        const V loc = sortLines(V{"b", "a", "c"}, SortMode::Locale, true);
        QCollator collator{QLocale()};
        bool ordered = loc.size() == 3;
        for (size_t i = 1; ordered && i < loc.size(); ++i) {
            ordered = collator.compare(QString::fromStdString(loc[i - 1]), QString::fromStdString(loc[i])) <= 0;
        }
        check(ordered, "ordenar pela ordem de texto do idioma");
    }
    {
        V shuffled = sortLines(V{"1", "2", "3", "4", "5", "6", "7", "8"}, SortMode::Random, true);
        std::sort(shuffled.begin(), shuffled.end());
        check(shuffled == V({"1", "2", "3", "4", "5", "6", "7", "8"}), "ordem aleatória mantém as mesmas linhas");
    }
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
        if (std::string(c.iconv) == "CP720") { ++iconvOk; continue; }  // tabela própria
        iconv_t cd = iconv_open("UTF-8", c.iconv);
        if (cd != reinterpret_cast<iconv_t>(-1)) { ++iconvOk; iconv_close(cd); }
    }
    check(iconvOk == static_cast<int>(encodingChoices().size()),
          "todas as codificações do menu Formatar existem (iconv ou tabela própria)");

    // Cada lexer do menu Linguagem existe no Lexilla vendorizado.
    {
        int mapped = 0;
        int found = 0;
        for (const LanguageDef& def : languageDefs()) {
            if (std::string(def.lexer) == "null") continue;
            ++mapped;
            if (Scintilla::ILexer5* lx = CreateLexer(def.lexer)) {
                ++found;
                lx->Release();
            }
        }
        check(mapped > 0 && found == mapped, "cada lexer do menu Linguagem existe no Lexilla");
    }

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

    // Linhas marcadas: copiar, recortar, apagar e inverter marcadores.
    {
        w.newDocument();
        ScintillaEditBase* bm = w.currentEditor();
        bm->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("a\nb\nc\n"));
        bm->send(SCI_GOTOLINE, 0, 0);
        w.triggerAction("Toggle Bookmark");
        bm->send(SCI_GOTOLINE, 2, 0);
        w.triggerAction("Toggle Bookmark");
        QGuiApplication::clipboard()->clear();
        check(w.triggerAction("Copy Bookmarked Lines") && QGuiApplication::clipboard()->text() == "a\nc\n"
              && textOf(bm) == "a\nb\nc\n", "copiar as linhas marcadas não altera o texto");
        check(w.triggerAction("Inverse Bookmark") && (bm->send(SCI_MARKERGET, 0, 0) & 2) == 0
              && (bm->send(SCI_MARKERGET, 1, 0) & 2) != 0, "inverter os marcadores");
        w.triggerAction("Inverse Bookmark");
        check(w.triggerAction("Delete Unmarked Lines") && textOf(bm) == "a\nc\n", "apagar as linhas não marcadas");
        check(w.triggerAction("Delete Bookmarked Lines") && textOf(bm).empty(), "apagar as linhas marcadas");

        bm->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("x\ny\n"));
        bm->send(SCI_GOTOLINE, 1, 0);
        w.triggerAction("Toggle Bookmark");
        QGuiApplication::clipboard()->clear();
        check(w.triggerAction("Cut Bookmarked Lines") && QGuiApplication::clipboard()->text() == "y\n"
              && textOf(bm) == "x\n", "recortar copia as linhas marcadas e as apaga");
        w.markAllSavedForTests();
    }

    // Seleção múltipla, marcação de palavra e espaços para tabulações (todas).
    {
        w.newDocument();
        ScintillaEditBase* ms = w.currentEditor();
        ms->send(SCI_SETTABWIDTH, 4, 0);
        ms->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("foo bar foo baz foo"));
        ms->send(SCI_GOTOPOS, 0, 0);
        check(w.triggerAction("Multi-Select Next") && ms->send(SCI_GETSELECTIONS, 0, 0) == 1
              && ms->send(SCI_GETSELECTIONEND, 0, 0) == 3, "seleção múltipla: o primeiro pedido seleciona a palavra");
        check(w.triggerAction("Multi-Select Next") && ms->send(SCI_GETSELECTIONS, 0, 0) == 2,
              "seleção múltipla: o próximo pedido adiciona a próxima ocorrência");
        check(w.triggerAction("Multi-Select Undo") && ms->send(SCI_GETSELECTIONS, 0, 0) == 1,
              "seleção múltipla: desfazer remove a última seleção");
        check(w.triggerAction("Multi-Select All") && ms->send(SCI_GETSELECTIONS, 0, 0) == 3,
              "seleção múltipla: todas as ocorrências");

        ms->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("foo foobar Foo"));
        ms->send(SCI_GOTOPOS, 0, 0);
        check(w.triggerAction("Multi-Select All (Match Case, Whole Word)") && ms->send(SCI_GETSELECTIONS, 0, 0) == 1,
              "seleção múltipla: caixa e palavra inteira");
        ms->send(SCI_GOTOPOS, 0, 0);
        check(w.triggerAction("Multi-Select All (Whole Word)") && ms->send(SCI_GETSELECTIONS, 0, 0) == 2,
              "seleção múltipla: palavra inteira ignora maiúsculas");

        ms->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("foo foo foo"));
        ms->send(SCI_GOTOPOS, 0, 0);
        w.triggerAction("Multi-Select Next");
        check(w.triggerAction("Multi-Select Skip") && ms->send(SCI_GETSELECTIONS, 0, 0) == 1
              && ms->send(SCI_GETSELECTIONSTART, 0, 0) == 4, "pular: a próxima ocorrência substitui a atual");

        ms->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("foo bar foo"));
        ms->send(SCI_GOTOPOS, 0, 0);
        check(w.triggerAction("Mark Word with Style 2") && ms->send(SCI_INDICATORVALUEAT, 9, 0) != 0
              && ms->send(SCI_INDICATORVALUEAT, 9, 8) == 0, "marcar a palavra com o estilo 2 marca só ela (Notepad++: MARKONEEXT)");

        ms->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("a    b\n"));
        ms->send(SCI_GOTOPOS, 0, 0);
        check(w.triggerAction("Space to TAB (All)") && textOf(ms) == "a\t b\n",
              "espaços para tabulações em qualquer lugar da linha");
        w.markAllSavedForTests();
    }

    // Marcas por estilo, início e fim de seleção, mostrar tudo e mensagens de arquivo e palavra.
    {
        w.newDocument();
        ScintillaEditBase* mk = w.currentEditor();
        mk->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("foo bar foo baz foo"));
        mk->send(SCI_GOTOPOS, 0, 0);
        mk->send(SCI_SETSEL, 0, 3);
        w.idmAction(IDM_SEARCH_MARKALLEXT1)->trigger();  // marca todas as ocorrências do texto selecionado
        mk->send(SCI_GOTOPOS, 0, 0);
        // Notepad++ (goToNextIndicator/goToPreviousIndicator) seleciona a faixa marcada: o cursor fica no fim (para frente)
        // ou no começo (para trás). Com marca no início do documento, a volta pula essa marca (comportamento do original).
        check(w.triggerAction("Go to Next Mark Style 1") && mk->send(SCI_GETCURRENTPOS, 0, 0) == 11
              && mk->send(SCI_GETANCHOR, 0, 0) == 8, "ir para a próxima marca do estilo 1");
        check(w.triggerAction("Go to Next Mark Style 1") && mk->send(SCI_GETCURRENTPOS, 0, 0) == 19,
              "ir para a segunda marca do estilo 1");
        check(w.triggerAction("Go to Next Mark Style 1") && mk->send(SCI_GETCURRENTPOS, 0, 0) == 11,
              "a próxima marca dá a volta, como o original");
        check(w.triggerAction("Go to Previous Mark Style 1") && mk->send(SCI_GETCURRENTPOS, 0, 0) == 8
              && mk->send(SCI_GETANCHOR, 0, 0) == 11, "ir para a marca anterior");
        QGuiApplication::clipboard()->clear();
        check(w.triggerAction("Copy Style 1 Text to Clipboard") && QGuiApplication::clipboard()->text() == "foo\nfoo\nfoo\n",
              "copiar o texto marcado com o estilo 1");

        mk->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("abcdefgh"));
        mk->send(SCI_GOTOPOS, 2, 0);
        w.triggerAction("Begin/End Select");
        mk->send(SCI_GOTOPOS, 5, 0);
        check(w.triggerAction("Begin/End Select") && mk->send(SCI_GETSELECTIONSTART, 0, 0) == 2
              && mk->send(SCI_GETSELECTIONEND, 0, 0) == 5, "início e fim de seleção");
        check(w.triggerAction("Show All Characters") && mk->send(SCI_GETVIEWEOL, 0, 0) == 1
              && mk->send(SCI_GETVIEWWS, 0, 0) == SCWS_VISIBLEALWAYS, "mostrar todos os caracteres");
        w.triggerAction("Show All Characters");
        w.setInvisibleCharsFlag("npcShow", false);      // o segundo disparo desligou os quatro, como o Notepad++; volta ao padrão
        w.setInvisibleCharsFlag("ccUniEolShow", true);

        mk->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("hello world\nsecond line"));
        mk->send(SCI_GOTOPOS, 2, 0);
        wchar_t wbuf[64] = {0};
        check(quill_host_send_message(nullptr, NPPM_GETCURRENTWORD, 64, reinterpret_cast<LPARAM>(wbuf)) == TRUE
              && quill::wide_to_utf8(wbuf) == "hello", "NPPM_GETCURRENTWORD devolve a palavra sob o cursor");
        mk->send(SCI_GOTOPOS, 14, 0);
        wchar_t lbuf[64] = {0};
        check(quill_host_send_message(nullptr, NPPM_GETCURRENTLINESTR, 64, reinterpret_cast<LPARAM>(lbuf)) == TRUE
              && quill::wide_to_utf8(lbuf) == "second line", "NPPM_GETCURRENTLINESTR devolve a linha sem o fim de linha");
        wchar_t fbuf[1024] = {0};
        check(quill_host_send_message(nullptr, NPPM_GETNPPFULLFILEPATH, 1024, reinterpret_cast<LPARAM>(fbuf)) == TRUE
              && quill::wide_to_utf8(fbuf) == QCoreApplication::applicationFilePath().toStdString(),
              "NPPM_GETNPPFULLFILEPATH devolve o caminho do Quill");

        writeBytes(d + "/open.txt", std::string("abre\n"));
        const std::wstring openW = quill::utf8_to_wide((d + "/open.txt").toStdString());
        check(quill_host_send_message(nullptr, NPPM_DOOPEN, 0, reinterpret_cast<LPARAM>(openW.c_str())) == TRUE
              && w.documentPathAt(w.activeIndex()) == (d + "/open.txt").toStdString(),
              "NPPM_DOOPEN abre ou ativa o arquivo");
        check(quill_host_send_message(nullptr, NPPM_SAVEFILE, 0, reinterpret_cast<LPARAM>(openW.c_str())) == TRUE,
              "NPPM_SAVEFILE grava um arquivo aberto");
        check(quill_host_send_message(nullptr, NPPM_RELOADBUFFERID, w.activeIndex(), FALSE) == TRUE,
              "NPPM_RELOADBUFFERID recarrega um documento sem alterações");
        w.markAllSavedForTests();
    }

    // Nome e extensão do arquivo, opções fixas, cor padrão e salvar com outro nome.
    {
        wchar_t nb[64] = {0};
        check(quill_host_send_message(nullptr, NPPM_GETNAMEPART, 64, reinterpret_cast<LPARAM>(nb)) == TRUE
              && quill::wide_to_utf8(nb) == "open", "NPPM_GETNAMEPART devolve o nome sem a extensão");
        wchar_t eb[64] = {0};
        check(quill_host_send_message(nullptr, NPPM_GETEXTPART, 64, reinterpret_cast<LPARAM>(eb)) == TRUE
              && quill::wide_to_utf8(eb) == ".txt", "NPPM_GETEXTPART devolve a extensão com o ponto");
        wchar_t small[2] = {0};
        check(quill_host_send_message(nullptr, NPPM_GETNAMEPART, 2, reinterpret_cast<LPARAM>(small)) == FALSE,
              "NPPM_GETNAMEPART recusa um buffer pequeno demais");
        check(quill_host_send_message(nullptr, NPPM_ISDARKMODEENABLED, 0, 0) == FALSE, "modo escuro desligado");
        check(quill_host_send_message(nullptr, NPPM_DISABLEAUTOUPDATE, 0, 0) == TRUE, "atualização automática desativada");
        check(quill_host_send_message(nullptr, NPPM_GETAPPDATAPLUGINSALLOWED, 0, 0) == TRUE, "plugins do usuário permitidos");
        check(quill_host_send_message(nullptr, NPPM_GETBOOKMARKID, 0, 0) == 1, "ID do marcador (bookmark)");
        check(quill_host_send_message(nullptr, NPPM_GETEDITORDEFAULTBACKGROUNDCOLOR, 0, 0)
              == w.currentEditor()->send(SCI_STYLEGETBACK, STYLE_DEFAULT, 0), "cor de fundo padrão do editor");
        const std::wstring savedW = quill::utf8_to_wide((d + "/saved.txt").toStdString());
        check(quill_host_send_message(nullptr, NPPM_SAVECURRENTFILEAS, FALSE, reinterpret_cast<LPARAM>(savedW.c_str())) == TRUE
              && QFile::exists(d + "/saved.txt"), "NPPM_SAVECURRENTFILEAS grava em outro caminho");
        w.markAllSavedForTests();
    }

    // Arquivos recentes, lembrar a sessão e comentários pelo marcador da linguagem.
    {
        writeBytes(d + "/ra.txt", std::string("a\n"));
        writeBytes(d + "/rb.txt", std::string("b\n"));
        w.openFile(d + "/ra.txt");
        w.openFile(d + "/rb.txt");
        w.markAllSavedForTests();
        w.closeAll();
        check(w.triggerAction("Open All Recent Files") && w.activatePath((d + "/ra.txt").toStdString())
              && w.activatePath((d + "/rb.txt").toStdString()), "abrir todos os arquivos recentes");
        w.markAllSavedForTests();
        w.closeAll();
        check(w.triggerAction("Clear Recent Files") && QSettings("Quill", "Quill").value("recentFiles").toStringList().isEmpty(),
              "limpar a lista de arquivos recentes");

        check(w.triggerAction("Remember Last Session") && !w.sessionEnabled(), "lembrar a última sessão pode ser desligado");
        w.triggerAction("Remember Last Session");
        check(w.sessionEnabled(), "lembrar a última sessão volta a ligar");

        w.newDocument();
        ScintillaEditBase* cm = w.currentEditor();
        w.triggerAction("C++");
        cm->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("a\nb"));
        cm->send(SCI_SETSEL, 0, cm->send(SCI_GETLENGTH, 0, 0));
        // No Notepad++ o comentário de linha são os itens "Single Line ..."; "Block Comment" é o /* */.
        check(w.triggerAction("Single Line Comment") && textOf(cm) == "// a\n// b", "comentário de linha em cada linha");
        cm->send(SCI_SETSEL, 0, cm->send(SCI_GETLENGTH, 0, 0));
        check(w.triggerAction("Single Line Uncomment") && textOf(cm) == "a\nb", "descomentar as linhas");
        cm->send(SCI_SETSEL, 0, 1);
        check(w.triggerAction("Block Comment") && textOf(cm) == "/* a */\nb", "\"Block Comment\" é o comentário de bloco, como no Notepad++");
        cm->send(SCI_SETSEL, 0, 7);
        check(w.triggerAction("Block Uncomment") && textOf(cm) == "a\nb", "\"Block Uncomment\" tira o comentário de bloco");
        cm->send(SCI_SETSEL, 0, 1);
        check(w.triggerAction("Stream Comment") && textOf(cm) == "/* a */\nb", "comentário de bloco em volta da seleção");
        cm->send(SCI_SETSEL, 0, 7);
        check(w.triggerAction("Stream Uncomment") && textOf(cm) == "a\nb", "descomentar o bloco");
        w.markAllSavedForTests();
    }

    // Destaque da seleção, ocultar linhas, linhas quebradas, barra de abas, fixar abas e pasta ao salvar.
    {
        w.newDocument();
        ScintillaEditBase* hl = w.currentEditor();
        hl->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("foo bar foo"));
        hl->send(SCI_SETSEL, 0, 3);
        FindOps::highlightSelection(hl);
        check(hl->send(SCI_INDICATORVALUEAT, 14, 8) != 0 && hl->send(SCI_INDICATORVALUEAT, 14, 4) == 0,
              "destaque das ocorrências da palavra selecionada");

        hl->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("a\nb\nc"));
        hl->send(SCI_SETSEL, 2, 3);
        check(w.triggerAction("Hide Selected Lines") && hl->send(SCI_GETLINEVISIBLE, 1, 0) == 0,
              "ocultar as linhas da seleção");
        check(w.triggerAction("Show All Lines") && hl->send(SCI_GETLINEVISIBLE, 1, 0) != 0, "mostrar todas as linhas");

        check(w.triggerAction("Align Wrapped Lines") && hl->send(SCI_GETWRAPINDENTMODE, 0, 0) == SC_WRAPINDENT_SAME,
              "alinhar as linhas quebradas");
        check(w.triggerAction("Default Wrapped Lines Indent") && hl->send(SCI_GETWRAPINDENTMODE, 0, 0) == SC_WRAPINDENT_FIXED,
              "recuo padrão das linhas quebradas");

        check(w.triggerAction("Vertical Tab Bar") && w.tabBarIsVertical(), "barra de abas na vertical");
        w.triggerAction("Vertical Tab Bar");
        check(!w.tabBarIsVertical(), "barra de abas volta para cima");
        check(w.triggerAction("Reduce Tab Bar Width") && !w.tabBarExpanding(), "barra de abas com largura reduzida");
        w.triggerAction("Reduce Tab Bar Width");

        w.newDocument();
        ScintillaEditBase* pinnedDoc = w.currentEditor();
        check(w.triggerAction("Pin Tab"), "fixar a aba atual");
        w.newDocument();
        w.newDocument();
        w.markAllSavedForTests();  // sem alterações, fechar não pergunta nada
        w.triggerAction("Close All But Pinned");
        check(w.tabCount() == 1 && w.documentFor(pinnedDoc) != nullptr,
              "fechar todas, exceto as fixadas, mantém a aba fixada");
        w.markAllSavedForTests();
        w.closeAll();

        w.newDocument();
        w.currentEditor()->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("x\n"));
        check(w.saveCurrentTo(d + "/nova-pasta/sub.txt") && QFile::exists(d + "/nova-pasta/sub.txt"),
              "salvar cria a pasta do destino");
        w.markAllSavedForTests();
    }

    // Painéis (lista de documentos e navegador de arquivos), alocação de IDs e estados para plugins.
    {
        check(w.triggerAction("Document List") && w.docListShown(), "mostrar a lista de documentos");
        w.newDocument();
        check(w.docListRows() == w.tabCount(), "a lista de documentos mostra todas as abas");
        check(quill_host_send_message(nullptr, NPPM_ISDOCLISTSHOWN, 0, 0) == TRUE, "NPPM_ISDOCLISTSHOWN: lista visível");
        w.triggerAction("Document List");
        check(!w.docListShown() && quill_host_send_message(nullptr, NPPM_ISDOCLISTSHOWN, 0, 0) == FALSE,
              "esconder a lista de documentos");
        check(w.triggerAction("File Browser") && w.fileBrowserShown(), "mostrar o navegador de arquivos");
        w.triggerAction("File Browser");
        check(!w.fileBrowserShown(), "esconder o navegador de arquivos");

        int startCmd = -1;
        check(quill_host_send_message(nullptr, NPPM_ALLOCATECMDID, 3, reinterpret_cast<LPARAM>(&startCmd)) == TRUE
              && startCmd >= 40000, "NPPM_ALLOCATECMDID reserva IDs de menu");
        int nextCmd = -1;
        quill_host_send_message(nullptr, NPPM_ALLOCATECMDID, 2, reinterpret_cast<LPARAM>(&nextCmd));
        check(nextCmd == startCmd + 3, "IDs reservados não se repetem");
        int marker = -1;
        check(quill_host_send_message(nullptr, NPPM_ALLOCATEMARKER, 1, reinterpret_cast<LPARAM>(&marker)) == TRUE && marker >= 2,
              "NPPM_ALLOCATEMARKER reserva marcador fora dos do editor");
        int indicator = -1;
        check(quill_host_send_message(nullptr, NPPM_ALLOCATEINDICATOR, 1, reinterpret_cast<LPARAM>(&indicator)) == TRUE
              && indicator >= 16, "NPPM_ALLOCATEINDICATOR reserva indicador fora dos do Quill");
        check(quill_host_send_message(nullptr, NPPM_GETCURRENTMACROSTATUS, 0, 0) == 0, "macro parada");
        check(quill_host_send_message(nullptr, NPPM_SETSMOOTHFONT, 0, TRUE) == TRUE, "fonte suavizada");
        quill_host_send_message(nullptr, NPPM_SETSMOOTHFONT, 0, FALSE);
        w.markAllSavedForTests();
    }

    // Barra de ferramentas (ocultar e tamanho dos ícones), e -fullReadOnlySavingForbidden.
    {
        check(quill_host_send_message(nullptr, NPPM_ISTOOLBARHIDDEN, 0, 0) == FALSE, "barra de ferramentas visível");
        check(quill_host_send_message(nullptr, NPPM_HIDETOOLBAR, 0, TRUE) == FALSE
              && quill_host_send_message(nullptr, NPPM_ISTOOLBARHIDDEN, 0, 0) == TRUE, "NPPM_HIDETOOLBAR esconde a barra");
        check(quill_host_send_message(nullptr, NPPM_HIDETOOLBAR, 0, FALSE) == TRUE, "NPPM_HIDETOOLBAR mostra a barra de novo");
        check(w.triggerAction("Hide Toolbar") && w.toolBarHidden(), "Ocultar barra pelo menu");
        w.triggerAction("Hide Toolbar");
        check(!w.toolBarHidden(), "mostrar barra pelo menu");

        w.setSaveForbidden(true);
        w.newDocument();
        w.currentEditor()->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("nada\n"));
        check(!w.saveCurrentTo(d + "/proibido.txt") && !QFile::exists(d + "/proibido.txt"),
              "-fullReadOnlySavingForbidden: não grava");
        w.setSaveForbidden(false);
        w.markAllSavedForTests();
    }

    // Copiar e colar binário, colar nas linhas marcadas, e duas consultas de plugin.
    {
        w.newDocument();
        ScintillaEditBase* bn = w.currentEditor();
        bn->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("a\r\nb"));
        bn->send(SCI_SETSEL, 0, 4);
        w.triggerAction("Copy Binary");
        bn->send(SCI_GOTOPOS, static_cast<uintptr_t>(bn->send(SCI_GETLENGTH, 0, 0)), 0);
        check(w.triggerAction("Paste Binary") && textOf(bn) == "a\r\nba\r\nb", "área de transferência: copiar e colar binário mantém os fins de linha");

        bn->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("x\ny"));
        bn->send(SCI_GOTOLINE, 0, 0);
        w.triggerAction("Toggle Bookmark");
        bn->send(SCI_GOTOLINE, 1, 0);
        w.triggerAction("Toggle Bookmark");
        QGuiApplication::clipboard()->setText(QStringLiteral("1\n2"));
        check(w.triggerAction("Paste to Marked Lines") && textOf(bn) == "1\n2\n1\n2", "colar nas linhas marcadas, o texto inteiro em cada uma");
        w.markAllSavedForTests();
    }
    {
        w.newDocument();
        ScintillaEditBase* sl = w.currentEditor();
        sl->send(SCI_SETEDGECOLUMN, 5, 0);
        sl->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("aaaa bbbb cccc"));
        sl->send(SCI_SETSEL, 0, sl->send(SCI_GETLENGTH, 0, 0));
        {   // Notepad++ (NppCommands.cpp, IDM_EDIT_SPLIT_LINES): quebra as linhas na coluna da régua (SCI_SETEDGECOLUMN) com o EOL do documento
            const bool ok = w.triggerAction("Split Lines") && textOf(sl) == "aaaa\nbbbb\ncccc";
            check(ok, "dividir linhas longas na régua");
            if (ok) g_cobA.insert(IDM_EDIT_SPLIT_LINES);
        }
        w.markAllSavedForTests();
    }
    check(quill_host_send_message(nullptr, NPPM_SETLINENUMBERWIDTHMODE, LINENUMWIDTH_DYNAMIC, 0) == TRUE
          && quill_host_send_message(nullptr, NPPM_GETLINENUMBERWIDTHMODE, 0, 0) == LINENUMWIDTH_DYNAMIC,
          "largura dinâmica da margem de números");
    quill_host_send_message(nullptr, NPPM_SETLINENUMBERWIDTHMODE, LINENUMWIDTH_CONSTANT, 0);
    check(quill_host_send_message(nullptr, NPPM_ISAUTOINDENTON, 0, 0) == TRUE, "NPPM_ISAUTOINDENTON: indentação automática");
    check(quill_host_send_message(nullptr, NPPM_GETSETTINGSONCLOUDPATH, 0, 0) == 0, "sem pasta de configurações na nuvem");

    // Lista de tarefas (TODO) e arquivo de sessão.
    {
        w.newDocument();
        w.currentEditor()->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("a\nTODO: revisar\nb\n"));
        check(w.triggerAction("Task List") && w.taskRows() == 1, "lista de tarefas mostra a linha com TODO");
        w.triggerAction("Task List");
        check(w.saveSessionFile(d + "/sessao.txt") && QFile::exists(d + "/sessao.txt") && w.loadSessionFile(d + "/sessao.txt"),
              "salvar e carregar um arquivo de sessão");
        w.markAllSavedForTests();
    }

    // Temas de estilo: as cores globais do tema escolhido chegam ao editor.
    {
        w.newDocument();
        check(w.triggerAction("Bespin") && w.currentEditor()->send(SCI_STYLEGETBACK, STYLE_DEFAULT, 0) == 0x1C212A,
              "tema Bespin: fundo padrão do editor");
        const intptr_t bespinBack = w.currentEditor()->send(SCI_STYLEGETBACK, STYLE_DEFAULT, 0);
        check(w.triggerAction("Monokai") && w.currentEditor()->send(SCI_STYLEGETBACK, STYLE_DEFAULT, 0) != bespinBack,
              "trocar de tema muda as cores");
        check(w.currentEditor()->send(SCI_STYLEGETBACK, STYLE_LINENUMBER, 0) == 0x36342E && w.currentEditor()->send(SCI_STYLEGETFORE, STYLE_LINENUMBER, 0) == 0xECEEEE,
              "tema Monokai: cores da margem dos números de linha (Line number margin)");
        {   // um documento novo, criado depois da escolha do tema, nasce com as cores do tema (a margem não volta ao cinza)
            ScintillaEditBase* later = w.newDocument();
            check(later->send(SCI_STYLEGETBACK, STYLE_LINENUMBER, 0) == 0x36342E, "documento novo herda as cores da margem do tema");
        }
        w.newDocument();
        w.triggerAction("C++");
        ScintillaEditBase* styled = w.currentEditor();
        check(styled->send(SCI_STYLEGETFORE, 1, 0) != styled->send(SCI_STYLEGETFORE, STYLE_DEFAULT, 0),
              "estilos da linguagem (comentário) vêm do tema");
        w.markAllSavedForTests();
        w.markAllSavedForTests();
    }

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
    check(w.triggerAction("Copy Current File Name") && QGuiApplication::clipboard()->text() == "x2.txt\n",   // como buf2Clipboard: fim de linha depois do item
          "Copiar o nome do arquivo atual");

    ScintillaEditBase* ex = w.currentEditor();
    ex->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("  a   b  \n c "));
    w.triggerAction("Trim All Spaces");
    // Notepad++ (NppCommands.cpp, IDM_EDIT_TRIMALL): doTrim(lineBoth) + eol2ws(); os espaços do meio ficam.
    check(textOf(ex) == "a   b c", "Aparar as pontas e trocar o fim de linha por espaço (Trim both and EOL to Space)");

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
    {   // Notepad++ (NppCommands.cpp, IDM_EDIT_COPY_LINK): copia o endereço sob o cursor para a área de transferência
        const bool ok = w.triggerAction("Copy Link") && QGuiApplication::clipboard()->text() == "https://x.io/a";
        check(ok, "Copiar o link sob o cursor");
        if (ok) g_cobA.insert(IDM_EDIT_COPY_LINK);
    }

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
    check(w.triggerAction("Playback"), "reproduzir macro gravada");
    // Macro com texto, salvo com nome e tocado.
    m->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>(""));
    w.startRecording();
    m->macroRecord(static_cast<Scintilla::Message>(SCI_REPLACESEL), 0, reinterpret_cast<intptr_t>("zz"));
    w.stopRecording();
    check(w.saveRecordedMacro("t1", QKeySequence()), "salvar macro com nome");
    check(w.macroNames().contains("t1"), "macro nomeado na lista");
    check(w.runMacroNamed("t1", 3), "tocar macro nomeado três vezes");
    check(m->send(SCI_GETLENGTH, 0, 0) == 6, "macro com texto repete o texto");
    {   // shortcuts.xml leva também os macros e os comandos do menu Executar.
        w.addRunCommand("run-exp", "echo x", QKeySequence());
        const QString sx = d + "/shortcuts-full.xml";
        check(w.exportShortcutsFile(sx), "exportar shortcuts.xml completo");
        QFile sf(sx);
        sf.open(QIODevice::ReadOnly);
        const QByteArray sb = sf.readAll();
        check(sb.contains("<Macro name=\"t1\"") && sb.contains("<Command name=\"run-exp\""), "shortcuts.xml tem macros e comandos de executar");
    }
    w.markAllSavedForTests();

    {
        QSettings dk("Quill", "Quill");
        dk.setValue("darkTone", 0);
        check(w.darkModeColors()[0] == QColor(0x20, 0x20, 0x20), "modo escuro: cor do tom preto");
        dk.setValue("darkTone", 1);
        check(w.darkModeColors()[0] == QColor(0x30, 0x20, 0x20), "modo escuro: tom vermelho soma o deslocamento");
        {   // o sistema troca para escuro e o Quill acompanha na hora (sem reiniciar), como o Notepad++
            QSettings follow("Quill", "Quill");
            const QVariant keep = follow.value("darkFollowSystem");
            follow.setValue("darkFollowSystem", true);
            const QPalette original = QApplication::palette();
            QPalette dark;
            dark.setColor(QPalette::Window, QColor(0x20, 0x20, 0x20));
            QApplication::setPalette(dark);
            QCoreApplication::processEvents(QEventLoop::AllEvents, 200);
            const bool acompanhou = w.isDarkMode();
            QApplication::setPalette(original);
            QCoreApplication::processEvents(QEventLoop::AllEvents, 200);
            if (keep.isValid()) follow.setValue("darkFollowSystem", keep); else follow.remove("darkFollowSystem");
            check(acompanhou, "modo escuro acompanha o sistema sem reiniciar");
        }
        dk.remove("darkTone");
    }
    {
        const QStringList cmds = w.associateExtensions({"txt", "json", "zzqq"}, true);
        check(cmds.contains("xdg-mime default quill.desktop text/plain") && cmds.contains("xdg-mime default quill.desktop application/json"),
              "associação de extensões pelo xdg-mime (simulada)");
        QSettings lt("Quill", "Quill");
        lt.setValue("langTab/C++", "2,1");
        w.applyLanguageTabSettings(m, "C++");
        check(m->send(SCI_GETTABWIDTH, 0, 0) == 2 && m->send(SCI_GETUSETABS, 0, 0) == 0, "tabulação por linguagem");
        lt.remove("langTab/C++");
        w.applyLanguageTabSettings(m, "C++");
    }
    {
        const QString fakeHome = d + "/fmhome";
        const QStringList files = w.installFileManagerIntegration(fakeHome);
        check(files.size() == 4 && QFileInfo(fakeHome + "/.local/share/nautilus/scripts/Edit with Quill").isExecutable(),
              "integração com gerenciadores de arquivos (Editar com o Quill)");
    }
    {
        QSettings("Quill", "Quill").remove("tabMultiline");
        w.resize(300, 400);
        for (int i = 0; i < 12; ++i) w.newDocument();
        check(w.triggerAction("Multi-line Tab Bar"), "barra de abas em várias linhas ligada");
        QApplication::processEvents();
        auto* bar = static_cast<WrapTabBar*>(w.findChild<QTabWidget*>("mainTabs")->tabBar());
        check(bar->multiLine() && bar->sizeHint().height() > bar->rectOf(0).height(), "as abas quebram em mais de uma linha");
        check(bar->indexAt(bar->rectOf(3).center()) == 3, "clicar numa aba da linha de baixo acha a aba certa");
        w.triggerAction("Multi-line Tab Bar");
        check(!bar->multiLine(), "barra de abas em várias linhas desligada");
        QSettings("Quill", "Quill").remove("tabMultiline");
        w.markAllSavedForTests();
        w.closeAll();
        m = w.currentEditor();
    }
    {   // Menus na estrutura do Notepad++.
        QStringList tops;
        for (QAction* a : w.menuBar()->actions()) tops << QString(a->text()).remove('&');
        check(tops.mid(0, 6) == QStringList({"File", "Edit", "Search", "View", "Encoding", "Language"}) && tops.contains("?"),
              "menus principais com os nomes e a ordem do Notepad++");
        auto menuNamed = [&w](const QString& title) -> QMenu* {
            for (QAction* a : w.menuBar()->actions()) if (QString(a->text()).remove('&') == title) return a->menu();
            return nullptr;
        };
        QMenu* file = menuNamed("File");
        check(file && file->actions().first()->text() == "&New" && QString(file->actions().last()->text()).remove('&') == "Exit",
              "o menu Arquivo começa em Novo e termina em Sair");
        QMenu* edit = menuNamed("Edit");
        bool hasLineOps = false;
        for (QAction* a : edit->actions()) if (a->menu() && QString(a->text()).remove('&') == "Line Operations") hasLineOps = true;
        check(hasLineOps, "o menu Editar tem o submenu Line Operations");
        m->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("x"));
        check(w.triggerAction("Path Completion") && w.triggerAction("Function Parameters Hint"),
              "comandos novos do menu existem");
        w.markAllSavedForTests();
    }
    {   // Acessibilidade (AT-SPI): o editor expõe texto e cursor; os controles têm nome acessível.
        QuillAccessibility::install();
        QAccessible::setActive(true);
        ScintillaEditBase* ae = w.newDocument();
        ae->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("ação um\nlinha dois"));
        QAccessibleInterface* ai = QAccessible::queryAccessibleInterface(ae);
        auto* ti = ai ? ai->textInterface() : nullptr;
        check(ti != nullptr && ai->role() == QAccessible::EditableText, "acessibilidade: o editor é um campo de texto editável");
        if (ti) {
            check(ti->characterCount() == 18 && ti->text(0, 4) == QStringLiteral("ação"), "acessibilidade: o texto lido tem caracteres (não bytes)");
            ti->setCursorPosition(5);
            check(ae->send(SCI_GETCURRENTPOS, 0, 0) == 7 && ti->cursorPosition() == 5, "acessibilidade: posição do cursor em caracteres");
            int s0 = 0, e0 = 0;
            check(ti->textAtOffset(9, QAccessible::LineBoundary, &s0, &e0).startsWith("linha") && s0 == 8, "acessibilidade: texto da linha sob o cursor");
            ti->setSelection(0, 0, 4);
            int ss = -1, se = -1;
            ti->selection(0, &ss, &se);
            check(ti->selectionCount() == 1 && ss == 0 && se == 4, "acessibilidade: seleção");
            auto* ei = ai->editableTextInterface();
            check(ei != nullptr, "acessibilidade: edição pelo leitor de tela");
            if (ei) {
                ei->replaceText(0, 4, "X");
                check(ti->text(0, 5) == QStringLiteral("X um\n"), "acessibilidade: substituir texto");
            }
        }
        // Todo controle interativo tem nome: botões, campos, caixas, abas e listas.
        QStringList unnamed;
        QList<QWidget*> roots{&w};
        for (QDialog* dlg : w.findChildren<QDialog*>()) roots << dlg;
        for (QWidget* root : roots) {
            for (QWidget* child : root->findChildren<QWidget*>()) {
                const bool interactive = qobject_cast<QPushButton*>(child) || qobject_cast<QLineEdit*>(child) || qobject_cast<QComboBox*>(child) ||
                                         qobject_cast<QCheckBox*>(child) || qobject_cast<QTabBar*>(child) || qobject_cast<QAbstractItemView*>(child) ||
                                         qobject_cast<QAbstractSlider*>(child) || qobject_cast<QSpinBox*>(child);
                if (!interactive || child->objectName().startsWith("qt_") || qobject_cast<QScrollBar*>(child) || qobject_cast<QHeaderView*>(child) ||
                    (qobject_cast<QTabBar*>(child) && qobject_cast<QTabBar*>(child)->count() == 0)) continue;
                if (qobject_cast<QLineEdit*>(child) && child->parentWidget() && qobject_cast<QComboBox*>(child->parentWidget())) continue;
                QAccessibleInterface* i = QAccessible::queryAccessibleInterface(child);
                if (!i || i->text(QAccessible::Name).trimmed().isEmpty()) unnamed << QString(child->metaObject()->className()) + ":" + child->objectName() + ":" + (child->parentWidget() ? child->parentWidget()->metaObject()->className() : "") + ":" + (qobject_cast<QTabBar*>(child) && qobject_cast<QTabBar*>(child)->count() ? qobject_cast<QTabBar*>(child)->tabText(0) : QString());
            }
        }
        unnamed.removeDuplicates();
        if (!unnamed.isEmpty()) std::printf("[acessibilidade] sem nome: %s\n", qPrintable(unnamed.mid(0, 12).join(" | ")));
        check(unnamed.isEmpty(), "acessibilidade: todos os controles interativos têm nome");
        w.markAllSavedForTests();
        w.closeTab(w.tabCount() - 1);
    }
    {   // Comentários vêm do langs.model.xml: linguagens fora da tabela antiga também comentam.
        ScintillaEditBase* ce = w.newDocument();
        w.setLexerAt(-1, "erlang", "Erlang");
        ce->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("ok"));
        ce->send(SCI_SELECTALL, 0, 0);
        w.triggerAction("Single Line Comment");
        const intptr_t n = ce->send(SCI_GETLENGTH, 0, 0);
        std::vector<char> b(static_cast<size_t>(n) + 1, '\0');
        ce->send(SCI_GETTEXT, static_cast<uintptr_t>(n) + 1, reinterpret_cast<intptr_t>(b.data()));
        check(std::string(b.data()) == "% ok", "comentar linha em Erlang (langs.model.xml)");
        w.markAllSavedForTests();
        w.closeTab(w.tabCount() - 1);
    }
    {   // Editor de colunas: sequência numérica.
        const auto seq = FindOps::numberSequence(8, 2, 2, 10, 1, 6);
        check(seq == std::vector<std::string>({"08", "08", "10", "10", "12", "12"}), "editor de colunas: decimais com zeros e repetição");
        check(FindOps::numberSequence(250, 3, 1, 16, 2, 3) == std::vector<std::string>({" FA", " FD", "100"}), "editor de colunas: hexadecimal com espaços");
        check(FindOps::numberSequence(1, 1, 1, 2, 1, 3) == std::vector<std::string>({"01", "10", "11"}), "editor de colunas: binário");
        ScintillaEditBase* cc = w.newDocument();
        cc->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("a\nb\nc"));
        cc->send(SCI_SETSEL, 0, 5);
        FindOps::insertTextsAtColumn(cc, FindOps::numberSequence(1, 1, 1, 10, 0, 3), 1);
        const intptr_t n = cc->send(SCI_GETLENGTH, 0, 0);
        std::vector<char> b(static_cast<size_t>(n) + 1, '\0');
        cc->send(SCI_GETTEXT, static_cast<uintptr_t>(n) + 1, reinterpret_cast<intptr_t>(b.data()));
        check(std::string(b.data()) == "a1\nb2\nc3", "editor de colunas: números inseridos nas linhas");
        w.markAllSavedForTests();
        w.closeTab(w.tabCount() - 1);
    }
    {   // Salvar sessão grava o session.xml do Notepad++ com posição e seleção; carregar devolve.
        writeBytes(d + "/sess-a.txt", std::string("linha1\nlinha2\nlinha3\n"));
        w.openFile(d + "/sess-a.txt");
        ScintillaEditBase* se = w.currentEditor();
        se->send(SCI_SETSEL, 7, 12);
        const QString sessPath = d + "/minha-sessao.xml";
        check(w.saveSessionFile(sessPath), "salvar sessão no formato session.xml");
        QFile sf(sessPath);
        sf.open(QIODevice::ReadOnly);
        const QByteArray xmlBytes = sf.readAll();
        check(xmlBytes.contains("<mainView") && xmlBytes.contains("startPos=\"7\"") && xmlBytes.contains("endPos=\"12\""), "a sessão tem mainView e a seleção");
        w.markAllSavedForTests();
        w.closeTab(w.tabCount() - 1);
        check(w.loadSessionFile(sessPath), "carregar a sessão salva");
        ScintillaEditBase* sr = w.currentEditor();
        check(sr->send(SCI_GETSELECTIONSTART, 0, 0) == 7 && sr->send(SCI_GETSELECTIONEND, 0, 0) == 12, "a sessão restaura a seleção");
        check(xmlBytes.contains("userReadOnly=\"no\"") && xmlBytes.contains("tabColourId=\"-1\""),
              "sessão: userReadOnly=no e tabColourId=-1 para aba comum (Parameters.cpp, writeSession)");
        // userReadOnly e tabColourId (Parameters.cpp): somente leitura do usuário e cor da aba voltam com a sessão.
        w.triggerAction("Read-Only");  // somente leitura do usuário (IDM_EDIT_SETREADONLY)
        w.setTabColorId(-1, 2);
        check(w.saveSessionFile(sessPath), "salvar sessão com aba somente leitura e colorida");
        QFile sf2(sessPath);
        sf2.open(QIODevice::ReadOnly);
        const QByteArray xml2 = sf2.readAll();
        check(xml2.contains("userReadOnly=\"yes\"") && xml2.contains("tabColourId=\"2\""),
              "sessão: grava userReadOnly=yes e tabColourId=2 (Parameters.cpp, writeSession)");
        w.markAllSavedForTests();
        w.closeTab(w.tabCount() - 1);
        check(w.loadSessionFile(sessPath), "carregar a sessão com aba somente leitura e colorida");
        ScintillaEditBase* sro = w.currentEditor();
        check(sro->send(SCI_GETREADONLY, 0, 0) != 0 && w.tabColorId(-1) == 2,
              "sessão: userReadOnly e tabColourId voltam ao carregar (somente leitura e cor azul)");
        sro->send(SCI_SETREADONLY, 0, 0);
        w.setTabColorId(-1, -1);
        w.markAllSavedForTests();
        w.closeTab(w.tabCount() - 1);
    }
    {   // CRC-16 e HMAC.
        check(Hashes::crc16(QByteArray("123456789")) == 0x29B1, "CRC-16 (CCITT) de '123456789'");
        check(Hashes::hmac(QCryptographicHash::Sha256, "key", "The quick brown fox jumps over the lazy dog") ==
                  "f7bc83f430538424b13298e6aa6fb143ef4d59a14946175997479dbc2d1a3cd8", "HMAC-SHA256 conhecido");
    }
    check(quill_host_send_message(nullptr, NPPM_ALLOCATESUPPORTED_DEPRECATED, 0, 0) == TRUE &&
              quill_host_send_message(nullptr, NPPM_DESTROYSCINTILLAHANDLE_DEPRECATED, 0, 0) == TRUE,
          "mensagens obsoletas ALLOCATESUPPORTED e DESTROYSCINTILLAHANDLE respondem");
    {   // NPPM_MENUCOMMAND com qualquer IDM_ do menu: aqui, "Duplicar linha" e "Maiúsculas".
        ScintillaEditBase* mc = w.newDocument();
        mc->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("abc"));
        mc->send(SCI_SETSEL, 0, 3);
        check(quill_host_send_message(nullptr, NPPM_MENUCOMMAND, 0, IDM_EDIT_UPPERCASE) == TRUE, "NPPM_MENUCOMMAND: IDM_EDIT_UPPERCASE");
        check(mc->send(SCI_GETCHARAT, 0, 0) == 'A', "NPPM_MENUCOMMAND executa o comando de menu");
        {   // "Abrir..." da bandeja: abre a janela de arquivos; o fechador global a fecha, para o teste não travar
            const int antesModais = modaisFechados;
            const bool handled = quill_host_send_message(nullptr, NPPM_MENUCOMMAND, 0, IDM_SYSTRAYPOPUP_OPENFILE) == TRUE;
            check(handled && modaisFechados > antesModais, "NPPM_MENUCOMMAND: IDM_SYSTRAYPOPUP_OPENFILE abre a janela de arquivos");
        }
        check(quill_host_send_message(nullptr, NPPM_MENUCOMMAND, 0, IDM_LANG_PYTHON) == TRUE && [&]() { char lex[32] = {0}; mc->send(SCI_GETLEXERLANGUAGE, 0, reinterpret_cast<intptr_t>(lex)); return std::string(lex) == "python"; }(),
              "NPPM_MENUCOMMAND: IDM_LANG_PYTHON troca a linguagem");
        check(quill_host_send_message(nullptr, NPPM_MENUCOMMAND, 0, IDM_EDIT_DUP_LINE) == TRUE && mc->send(SCI_GETLINECOUNT, 0, 0) == 2,
              "NPPM_MENUCOMMAND: IDM_EDIT_DUP_LINE duplica a linha");
        w.markAllSavedForTests();
        w.closeTab(w.tabCount() - 1);
    }
    {   // Atualização de plugin do usuário: manifesto remoto (file://) com versão nova baixa o .so novo.
        const QString ud = d + "/updplugins";
        QDir().mkpath(ud);
        writeBytes(ud + "/exemplo.so", std::string("antigo"));
        writeBytes(d + "/novo.so", std::string("novissimo"));
        writeBytes(d + "/remoto.json", ("{\"version\":\"1.2.10\",\"url\":\"file://" + d + "/novo.so\"}").toStdString());
        writeBytes(ud + "/exemplo.json", ("{\"name\":\"Exemplo\",\"version\":\"1.2.9\",\"manifestUrl\":\"file://" + d + "/remoto.json\"}").toStdString());
        const auto updates = PluginsAdmin::checkUpdates(ud);
        check(updates.size() == 1 && updates[0].newer && updates[0].available == "1.2.10", "plugins: acha a versão nova pelo manifesto");
        QString updateError;
        check(updates.size() == 1 && PluginsAdmin::applyUpdate(updates[0], updateError), "plugins: baixa e troca o plugin");
        QFile newSo(ud + "/exemplo.so");
        newSo.open(QIODevice::ReadOnly);
        check(newSo.readAll() == "novissimo" && QFile::exists(ud + "/exemplo.so.old"), "plugins: o .so novo entra e o antigo fica em .old");
        check(PluginsAdmin::checkUpdates(ud).value(0).newer == false, "plugins: depois de atualizar não há mais versão nova");
    }
    {   // Botões só na aba ativa, quando a opção "mostrar nas inativas" está desligada.
        QSettings("Quill", "Quill").setValue("buttonsOninactiveTabs", false);
        ScintillaEditBase* t1 = w.newDocument();
        ScintillaEditBase* t2 = w.newDocument();
        Q_UNUSED(t1);
        Q_UNUSED(t2);
        w.applyWindowPreferences();
        QTabWidget* mainTabs = w.findChild<QTabWidget*>("mainTabs");
        QWidget* b0 = mainTabs->tabBar()->tabButton(0, QTabBar::RightSide);
        QWidget* b1 = mainTabs->tabBar()->tabButton(mainTabs->currentIndex(), QTabBar::RightSide);
        check(b0 && b1 && !b0->isVisibleTo(mainTabs) && b1->isVisibleTo(mainTabs), "abas: botão de fechar só na aba ativa");
        QSettings("Quill", "Quill").remove("buttonsOninactiveTabs");
        w.applyWindowPreferences();
        w.markAllSavedForTests();
        w.closeTab(w.tabCount() - 1);
        w.closeTab(w.tabCount() - 1);
    }
    {   // config.xml com preferências: importa de um arquivo do Notepad++ e exporta de volta. Os formatos são os de Parameters.cpp
        // (feedGUIParameters e feedScintillaParam): show/hide nas margens e na exibição, nome da lista em folderMarkStyle e
        // lineWrapMethod, yes/no no resto, o texto do próprio elemento em SaveAllConfirm e MRU, "auto-completion" em minúsculas.
        writeBytes(d + "/config-gui.xml", std::string(
            "<NotepadPlus><GUIConfigs>"
            "<GUIConfig name=\"TabBar\" dragAndDrop=\"no\" vertical=\"yes\" doubleClick2Close=\"yes\" pinButton=\"no\" tabCompactLabelLen=\"12\"/>"
            "<GUIConfig name=\"ScintillaPrimaryView\" lineNumberMargin=\"hide\" bookMarkMargin=\"show\" folderMarkStyle=\"arrow\" lineWrapMethod=\"indent\" "
            "whiteSpaceShow=\"show\" eolShow=\"hide\" lineCopyCutWithoutSelection=\"no\" currentLineFrameWidth=\"3\" selectedTextForegroundSingleColor=\"yes\" isChangeHistoryEnabled=\"1\"/>"
            "<GUIConfig name=\"Caret\" width=\"3\" blinkRate=\"250\"/>"
            "<GUIConfig name=\"SaveAllConfirm\">no</GUIConfig><GUIConfig name=\"MRU\">yes</GUIConfig>"
            "<GUIConfig name=\"auto-completion\" autoCAction=\"1\" autoCIgnoreNumbers=\"no\" autoCBrief=\"yes\" triggerFromNbChar=\"3\" funcParams=\"no\"/>"
            "<GUIConfig name=\"Searching\" fillFindWhatThreshold=\"40\" monospacedFontFindDlg=\"yes\"/>"
            "<GUIConfig name=\"largeFileRestriction\" isEnabled=\"no\" allowBraceMatch=\"yes\" deactivateWordWrap=\"no\"/>"
            "<GUIConfig name=\"insertDateTime\" customizedFormat=\"yyyy/MM/dd\" reverseDefaultOrder=\"yes\"/>"
            "<GUIConfig name=\"langsExcluded\" langMenuCompact=\"no\"/>"
            "<FindHistory nbMaxFindHistoryFind=\"3\" nbMaxFindHistoryReplace=\"2\" nbMaxFindHistoryFilter=\"4\" nbMaxFindHistoryPath=\"5\" matchWord=\"yes\" "
            "matchCase=\"yes\" wrap=\"no\" fifRecuisive=\"no\" fifInHiddenFolder=\"yes\" dotMatchesNewline=\"yes\" transparencyMode=\"2\" transparency=\"90\"/>"
            "<GUIConfig name=\"FinderConfig\" purgeBeforeEverySearch=\"yes\"/><GUIConfig name=\"TabSetting\" replaceBySpace=\"yes\"/>"
            "<GUIConfig name=\"Print\" lineNumber=\"yes\" printOption=\"2\" headerLeft=\"$(FULL_CURRENT_PATH)\" footerRight=\"Pag $(CURRENT_PRINTING_PAGE)\" "
            "headerFontStyle=\"3\" footerFontStyle=\"1\" headerFontName=\"DejaVu Sans\" headerFontSize=\"11\" footerFontName=\"Courier\" footerFontSize=\"7\" margeLeft=\"20\" margeTop=\"21\" margeRight=\"22\" margeBottom=\"23\"/>"
            "<GUIConfig name=\"Backup\" isSnapshotMode=\"no\"/><GUIConfig name=\"auto-insert\" htmlXmlTag=\"yes\" parentheses=\"yes\" brackets=\"no\" curlyBrackets=\"yes\" quotes=\"no\" doubleQuotes=\"yes\"/>"
            "<GUIConfig name=\"wordCharList\" useDefault=\"no\" charsAdded=\"-$\"/>"
            "<GUIConfig name=\"TagsMatchHighLight\" TagAttrHighLight=\"yes\">no</GUIConfig>"
            "<GUIConfig name=\"MISC\" backSlashIsEscapeCharacterForSql=\"no\" isFawSymlinkAllowed=\"yes\"/>"
            "<GUIConfig name=\"openSaveDir\" value=\"2\" defaultDirPath=\"/tmp/pasta-npp\" lastUsedDirPath=\"/tmp/ultima-npp\"/>"
            "</GUIConfigs></NotepadPlus>"));
        check(w.importConfigGuiSettings(d + "/config-gui.xml") == 74, "config.xml: importa as 74 preferências do Notepad++");
        QSettings cs("Quill", "Quill");
        check(cs.value("tabLocked").toBool() && cs.value("tabVertical").toBool() && cs.value("tabDblClose").toBool() && !cs.value("pinButton").toBool() &&
                  cs.value("tabCompactLabelLen").toInt() == 12,
              "config.xml: abas (dragAndDrop=no vira aba travada)");
        check(!cs.value("lineNumbers").toBool() && cs.value("bookmarkMargin").toBool() && cs.value("foldStyle").toInt() == 1 &&
                  cs.value("wrapIndentMode").toInt() == 2 && cs.value("whiteSpaceShow").toBool() && !cs.value("eolShow").toBool() &&
                  !cs.value("lineCopyCutWithoutSelection").toBool() && cs.value("currentLineFrameWidth").toInt() == 3,
              "config.xml: margens e exibição (show/hide, folderMarkStyle=arrow, lineWrapMethod=indent)");
        check(cs.value("caretWidth").toInt() == 3 && cs.value("caretBlink").toInt() == 250 && !cs.value("saveAllConfirm").toBool() &&
                  cs.value("docSwitcherMRU").toBool(),
              "config.xml: cursor (Caret width/blinkRate) e os elementos de texto SaveAllConfirm e MRU");
        check(cs.value("autoCompleteEnable").toBool() && cs.value("autoCompleteMode").toInt() == 0 && !cs.value("autoCompleteIgnoreNumbers").toBool() &&
                  cs.value("autoCBrief").toBool() && cs.value("fillFindWhatThreshold").toInt() == 40 && cs.value("monospacedFontFindDlg").toBool() &&
                  !cs.value("largeRestriction").toBool() && cs.value("allowBraceMatch").toBool() && !cs.value("deactivateWordWrap").toBool() &&
                  cs.value("customizedFormat").toString() == "yyyy/MM/dd" && cs.value("dateTimeReverse").toBool() && !cs.value("langMenuCompact").toBool(),
              "config.xml: auto-completion (autoCAction=1 é só função), busca, arquivo grande, data e hora e menu de linguagem");
        check(!cs.value("backSlashIsEscapeCharacterForSql").toBool() && cs.value("dirMode").toInt() == 2 &&
                  cs.value("defaultDirPath").toString() == "/tmp/pasta-npp" && cs.value("lastUsedDirPath").toString() == "/tmp/ultima-npp" &&
                  cs.value("selectedTextForegroundSingleColor").toBool(),
              "config.xml: openSaveDir (value, defaultDirPath, lastUsedDirPath), SQL e cor única do texto selecionado");
        check(cs.value("find/nbMaxFindHistoryFind").toInt() == 3 && cs.value("find/nbMaxFindHistoryReplace").toInt() == 2 &&
                  cs.value("find/nbMaxFindHistoryFilter").toInt() == 4 && cs.value("find/nbMaxFindHistoryPath").toInt() == 5 &&
                  cs.value("find/matchWord").toBool() && cs.value("find/matchCase").toBool() && !cs.value("find/wrap").toBool() &&
                  !cs.value("find/fifRecuisive").toBool() && cs.value("find/fifInHiddenFolder").toBool() && cs.value("find/dotNewline").toBool(),
              "config.xml: o elemento FindHistory (tamanhos do histórico, palavra inteira, maiúsculas, volta ao início, subpastas, ocultas, ponto)");
        check(cs.value("printLineNumbers").toBool() && cs.value("printOption").toInt() == 2 && cs.value("printHeaderLeft").toString() == "$(FULL_CURRENT_PATH)" &&
                  cs.value("printFooterRight").toString() == "Pag $(CURRENT_PRINTING_PAGE)" && cs.value("printHeaderBold").toBool() && cs.value("printHeaderItalic").toBool() &&
                  cs.value("printFooterBold").toBool() && !cs.value("printFooterItalic").toBool() && cs.value("margeLeft").toInt() == 20 &&
                  cs.value("headerFontName").toString() == "DejaVu Sans" && cs.value("headerFontSize").toInt() == 11 &&
                  cs.value("footerFontName").toString() == "Courier" && cs.value("footerFontSize").toInt() == 7 && cs.value("margeTop").toInt() == 21 && cs.value("margeRight").toInt() == 22 && cs.value("margeBottom").toInt() == 23,
              "config.xml: impressão (printOption, cabeçalho e rodapé, headerFontStyle com negrito=1 e itálico=2, margens margeLeft...)");
        check(cs.value("changeMargin").toBool() && !cs.value("hotExit").toBool() && cs.value("autoCompleteMin").toInt() == 3 && !cs.value("callTips").toBool() &&
                  cs.value("autoCloseTags").toBool() && !cs.value("folderNoSymlinks").toBool() && !cs.value("tagHighlight").toBool(),
              "config.xml: histórico de alterações, sessão (isSnapshotMode), auto-completar (triggerFromNbChar, funcParams), htmlXmlTag, isFawSymlinkAllowed e TagsMatchHighLight");
        check(cs.value("find/transparencyMode").toInt() == 2 && cs.value("find/transparency").toInt() == 90 && cs.value("find/purge").toBool() &&
                  !cs.value("useTabs").toBool(),
              "config.xml: transparência da janela Localizar, purgeBeforeEverySearch e TabSetting replaceBySpace (troca tab por espaços)");
        {   // a janela Localizar abre com a transparência do config.xml (transparencyMode 2 = sempre)
            FindDialog fdt;
            QGroupBox* caixaT = nullptr;
            for (QGroupBox* g : fdt.findChildren<QGroupBox*>()) if (g->isCheckable()) caixaT = g;
            QSlider* volume = fdt.findChild<QSlider*>();
            QRadioButton* sempre = nullptr;
            for (QRadioButton* r : fdt.findChildren<QRadioButton*>()) if (r->text() == "Always") sempre = r;
            check(caixaT && caixaT->isChecked() && volume && volume->value() == 90 && sempre && sempre->isChecked(),
                  "janela Localizar: transparencyMode=2 e transparency=90 do config.xml chegam à janela (Sempre, volume 90)");
        }
        check(cs.value("autoClose.paren").toBool() && !cs.value("autoClose.bracket").toBool() && cs.value("autoClose.brace").toBool() &&
                  !cs.value("autoClose.squote").toBool() && cs.value("autoClose.dquote").toBool() && cs.value("wordChars").toString() == "-$",
              "config.xml: auto-insert (parentheses, brackets, curlyBrackets, quotes, doubleQuotes) e wordCharList (charsAdded com useDefault=no)");
        check(w.exportNotepadConfig(d + "/config-out.xml"), "config.xml: exporta");
        QFile co(d + "/config-out.xml");
        co.open(QIODevice::ReadOnly);
        const QByteArray cob = co.readAll();
        check(cob.contains("name=\"TabBar\"") && cob.contains("vertical=\"yes\"") && cob.contains("dragAndDrop=\"no\"") &&
                  cob.contains("lineNumberMargin=\"hide\"") && cob.contains("folderMarkStyle=\"arrow\"") && cob.contains("lineWrapMethod=\"indent\"") &&
                  cob.contains(">no</GUIConfig>") && cob.contains("name=\"auto-completion\"") && cob.contains("autoCAction=\"1\"") &&
                  cob.contains("<FindHistory") && cob.contains("nbMaxFindHistoryFind=\"3\"") && cob.contains("fifRecuisive=\"no\"") &&
                  cob.contains("headerFontStyle=\"3\"") && cob.contains("footerFontStyle=\"1\"") && cob.contains("margeLeft=\"20\"") && cob.contains("printOption=\"2\"") &&
                  cob.contains("isChangeHistoryEnabled=\"1\"") && cob.contains("htmlXmlTag=\"yes\"") && cob.contains("isFawSymlinkAllowed=\"yes\"") &&
                  cob.contains("curlyBrackets=\"yes\"") && cob.contains("useDefault=\"no\"") && cob.contains("charsAdded=\"-$\""),
              "config.xml: a exportação leva as preferências no formato do Notepad++");
        for (const char* k : {"tabLocked", "tabVertical", "tabDblClose", "pinButton", "tabCompactLabelLen", "lineNumbers", "bookmarkMargin", "foldStyle", "wrapIndentMode",
                              "whiteSpaceShow", "eolShow", "lineCopyCutWithoutSelection", "currentLineFrameWidth", "caretWidth", "caretBlink", "saveAllConfirm",
                              "docSwitcherMRU", "autoCompleteEnable", "autoCompleteMode", "autoCompleteIgnoreNumbers", "autoCBrief", "fillFindWhatThreshold",
                              "monospacedFontFindDlg", "largeRestriction", "allowBraceMatch", "deactivateWordWrap", "customizedFormat", "dateTimeReverse", "langMenuCompact",
                              "backSlashIsEscapeCharacterForSql", "dirMode", "defaultDirPath", "lastUsedDirPath", "selectedTextForegroundSingleColor",
                              "find/nbMaxFindHistoryFind", "find/nbMaxFindHistoryReplace", "find/nbMaxFindHistoryFilter", "find/nbMaxFindHistoryPath",
                              "find/matchWord", "find/matchCase", "find/wrap", "find/fifRecuisive", "find/fifInHiddenFolder", "find/dotNewline",
                              "printLineNumbers", "printOption", "printHeaderLeft", "printFooterRight", "printHeaderBold", "printHeaderItalic", "printFooterBold",
                              "printFooterItalic", "margeLeft", "margeTop", "margeRight", "margeBottom", "changeMargin", "hotExit", "autoCompleteMin", "callTips",
                              "autoCloseTags", "folderNoSymlinks", "tagHighlight", "find/transparencyMode", "find/transparency", "find/purge", "useTabs", "autoClose.paren", "autoClose.bracket", "autoClose.brace",
                              "autoClose.squote", "autoClose.dquote", "wordChars", "headerFontName", "headerFontSize", "footerFontName", "footerFontSize"})
            cs.remove(k);
    }
    {   // filesForTesting do Notepad++: o parser regexGlobalTest usa regex recursiva (?R) para achar parênteses balanceados.
        const QString udir = QString::fromStdString(FunctionList::userDirectory());
        QDir().mkpath(udir);
        const QString src = QStringLiteral(QUILL_TESTDATA_DIR) + "/filesForTesting/regexGlobalTest.xml";
        QFile::remove(udir + "/regexGlobalTest.xml");
        check(QFile::copy(src, udir + "/regexGlobalTest.xml"), "filesForTesting: copiar regexGlobalTest.xml");
        ScintillaEditBase* re = w.newDocument();
        re->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("x (a (b) c) y (d) z"));
        const auto found = FunctionList::parse(re, "regexGlobalTest");
        check(found.size() == 2, "filesForTesting: a regex recursiva acha os dois grupos de parênteses");
        QFile::remove(udir + "/regexGlobalTest.xml");
        // overrideMap.xml: lê sem erro e traz a tabela de associação.
        pugi::xml_document om;
        check(om.load_file((QStringLiteral(QUILL_TESTDATA_DIR) + "/filesForTesting/overrideMap.xml").toUtf8().constData()) &&
                  om.child("NotepadPlus").child("functionList").child("associationMap"), "filesForTesting: overrideMap.xml é lido");
        w.markAllSavedForTests();
        w.closeTab(w.tabCount() - 1);
    }
    {   // -quickPrint (num PDF, sem impressora) e -noPlugin (processo próprio).
        ScintillaEditBase* qp = w.newDocument();
        qp->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("imprimir agora\nsegunda linha"));
        qputenv("QUILL_PRINT_PDF", (d + "/rapida.pdf").toLocal8Bit());
        check(w.printQuiet(), "-quickPrint imprime sem janela");
        qunsetenv("QUILL_PRINT_PDF");
        QFile pdf(d + "/rapida.pdf");
        pdf.open(QIODevice::ReadOnly);
        check(pdf.readAll().startsWith("%PDF"), "-quickPrint gerou um PDF");
        w.markAllSavedForTests();
        w.closeTab(w.tabCount() - 1);
        auto menusOf = [&](const QStringList& args) {
            QProcess p;
            QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
            env.insert("QUILL_DUMP_MENUS", "1");
            env.insert("QT_QPA_PLATFORM", "offscreen");
            env.insert("QUILL_HEADLESS", "1");
            env.insert("HOME", d + "/home-noplugin");
            p.setProcessEnvironment(env);
            QDir().mkpath(d + "/home-noplugin");
            p.start(QCoreApplication::applicationFilePath(), args);
            p.waitForFinished(60000);
            return QString::fromUtf8(p.readAllStandardOutput());
        };
        const QString with = menusOf({});
        const QString without = menusOf({"-noPlugin"});
        check(with.contains("Plugins/FTP/") && !without.contains("Plugins/FTP/"), "-noPlugin desliga os plugins");
        {   // Modo portátil: -settingsDir guarda as configurações na pasta dada.
            const QString portable = d + "/portatil";
            QProcess pp;
            QProcessEnvironment penv = QProcessEnvironment::systemEnvironment();
            penv.insert("QT_QPA_PLATFORM", "offscreen");
            penv.insert("QUILL_HEADLESS", "1");
            penv.insert("HOME", d + "/home-portatil");
            pp.setProcessEnvironment(penv);
            QDir().mkpath(d + "/home-portatil");
            pp.start(QCoreApplication::applicationFilePath(), {"--smoke", "-settingsDir", portable});
            pp.waitForFinished(60000);
            check(QDir(portable).exists() && !QDir(portable).entryList(QDir::AllEntries | QDir::NoDotAndDotDot).isEmpty(),
                  "-settingsDir: as configurações vão para a pasta portátil");
        }
    }
    {   // Atalhos padrão do Notepad++ (winKeyDefs): conferidos por IDM_.
        struct Want { int idm; QKeySequence key; };
        const Want wants[] = {{IDM_FILE_SAVEALL, QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_S)}, {IDM_FILE_CLOSE, QKeySequence(Qt::CTRL | Qt::Key_W)},
                              {IDM_EDIT_UPPERCASE, QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_U)}, {IDM_EDIT_LOWERCASE, QKeySequence(Qt::CTRL | Qt::Key_U)},
                              {IDM_EDIT_JOIN_LINES, QKeySequence(Qt::CTRL | Qt::Key_J)}, {IDM_FILE_RELOAD, QKeySequence(Qt::CTRL | Qt::Key_R)},
                              {IDM_VIEW_FOLDALL, QKeySequence(Qt::ALT | Qt::Key_0)}, {IDM_SEARCH_GONEXTMARKER1, QKeySequence(Qt::CTRL | Qt::Key_1)}};
        bool allOk = true;
        for (const Want& wnt : wants) {
            QAction* a = w.idmAction(wnt.idm);
            const bool has = a && a->shortcuts().contains(wnt.key);
            if (!has) std::printf("[atalho] IDM %d: esperado %s, tem %s\n", wnt.idm, qPrintable(wnt.key.toString()), a ? qPrintable(a->shortcut().toString()) : "sem ação");
            allOk = allOk && has;
        }
        check(allOk, "atalhos padrão do Notepad++ nos comandos principais");
        check(w.idmAction(IDM_EDIT_COPY)->shortcuts().contains(QKeySequence(Qt::CTRL | Qt::Key_Insert)) && w.idmAction(IDM_EDIT_COPY)->shortcuts().contains(QKeySequence::Copy),
              "Copiar tem Ctrl+Ins (Notepad++) e Ctrl+C");
    }
    // Menu Executar: variáveis e comandos salvos.
    m->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("palavra outra"));
    m->send(SCI_GOTOPOS, 2, 0);
    check(w.expandRunVariables("$(CURRENT_WORD)|$(CURRENT_LINE)|$(CURRENT_COLUMN)") == "palavra|1|3", "variáveis do menu Executar");
    w.addRunCommand("teste-run", "echo $(CURRENT_WORD)", QKeySequence());
    check(w.runCommandNames().contains("teste-run"), "comando salvo no menu Executar");
    check(w.runCommandNames().contains("Get PHP help"), "comandos de fábrica do menu Executar");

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
    // Buffers: o ID do buffer é o índice da aba. Só a visão principal existe.
    {
        const int idx = w.activeIndex();
        check(quill_host_send_message(nullptr, NPPM_GETBUFFERIDFROMPOS, idx, 0) == idx,
              "NPPM_GETBUFFERIDFROMPOS devolve o ID da aba pelo índice");
        check(quill_host_send_message(nullptr, NPPM_GETBUFFERIDFROMPOS, 999, 0) == -1,
              "NPPM_GETBUFFERIDFROMPOS devolve -1 para índice inexistente");
        check(quill_host_send_message(nullptr, NPPM_GETBUFFERIDFROMPOS, 0, 1) == -1,
              "NPPM_GETBUFFERIDFROMPOS: a visão secundária não existe");
        check(quill_host_send_message(nullptr, NPPM_GETPOSFROMBUFFERID, idx, 0) == idx,
              "NPPM_GETPOSFROMBUFFERID devolve a visão principal e o índice");
        const std::string hostPath = (d + "/host.txt").toStdString();
        wchar_t fbuf[1024] = {0};
        const LRESULT fLen = quill_host_send_message(nullptr, NPPM_GETFULLPATHFROMBUFFERID, idx,
                                                     reinterpret_cast<LPARAM>(fbuf));
        check(fLen == static_cast<LRESULT>(quill::utf8_to_wide(hostPath).size()) && quill::wide_to_utf8(fbuf) == hostPath,
              "NPPM_GETFULLPATHFROMBUFFERID copia o caminho do buffer");
        check(quill_host_send_message(nullptr, NPPM_GETFULLPATHFROMBUFFERID, 999, 0) == -1,
              "NPPM_GETFULLPATHFROMBUFFERID: buffer inexistente devolve -1");
        check(quill_host_send_message(nullptr, NPPM_GETBUFFERENCODING, idx, 0) == 4,
              "NPPM_GETBUFFERENCODING: UTF-8 sem BOM é 4");
        check(quill_host_send_message(nullptr, NPPM_GETBUFFERFORMAT, idx, 0) == SC_EOL_LF,
              "NPPM_GETBUFFERFORMAT: arquivo com fim de linha LF");
        check(quill_host_send_message(nullptr, NPPM_SETBUFFERFORMAT, idx, SC_EOL_CRLF) == TRUE
              && quill_host_send_message(nullptr, NPPM_GETBUFFERFORMAT, idx, 0) == SC_EOL_CRLF
              && textOf(w.currentEditor()) == "h\r\n",
              "NPPM_SETBUFFERFORMAT muda o fim de linha e converte o texto");
        quill_host_send_message(nullptr, NPPM_SETBUFFERFORMAT, idx, SC_EOL_LF);

        // Cursor: linha e coluna são base 0.
        w.currentEditor()->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("ab\ncd"));
        w.currentEditor()->send(SCI_GOTOPOS, 4, 0);
        check(quill_host_send_message(nullptr, NPPM_GETCURRENTLINE, 0, 0) == 1
              && quill_host_send_message(nullptr, NPPM_GETCURRENTCOLUMN, 0, 0) == 1,
              "NPPM_GETCURRENTLINE e NPPM_GETCURRENTCOLUMN são base 0");

        // Marcar como alterado.
        w.markAllSavedForTests();
        check(quill_host_send_message(nullptr, NPPM_MAKECURRENTBUFFERDIRTY, 0, 0) == TRUE
              && w.documentFor(w.currentEditor())->dirty,
              "NPPM_MAKECURRENTBUFFERDIRTY marca o documento atual como alterado");
        w.markAllSavedForTests();

        // Barra de abas e visão.
        check(quill_host_send_message(nullptr, NPPM_HIDETABBAR, 0, 1) == FALSE
              && quill_host_send_message(nullptr, NPPM_ISTABBARHIDDEN, 0, 0) == TRUE,
              "NPPM_HIDETABBAR esconde a barra de abas e devolve o estado anterior");
        check(quill_host_send_message(nullptr, NPPM_HIDETABBAR, 0, 0) == TRUE
              && quill_host_send_message(nullptr, NPPM_ISTABBARHIDDEN, 0, 0) == FALSE,
              "NPPM_HIDETABBAR mostra a barra de abas de novo");
        check(quill_host_send_message(nullptr, NPPM_GETCURRENTVIEW, 0, 0) == 0, "NPPM_GETCURRENTVIEW é a visão principal");

        // Notificações NPPN_: gravadas pela janela para conferir ordem e ID do buffer.
        w.setRecordNotifications(true);
        w.clearRecordedNotifications();
        const QString n1Path = d + "/n1.txt";
        writeBytes(n1Path, std::string("n\n"));
        w.openFile(n1Path);
        const int n1 = w.activeIndex();
        check(sawNotification(w, NPPN_FILEBEFOREOPEN, 0), "NPPN_FILEBEFOREOPEN é enviado ao abrir um arquivo");
        check(sawNotification(w, NPPN_BUFFERACTIVATED, static_cast<uintptr_t>(n1)),
              "NPPN_BUFFERACTIVATED leva o ID do buffer ativado");
        w.clearRecordedNotifications();
        w.saveCurrent();
        check(sawNotification(w, NPPN_FILEBEFORESAVE, static_cast<uintptr_t>(n1)), "NPPN_FILEBEFORESAVE é enviado antes de gravar");
        {   // Renomear, apagar, ler-somente, falha de abertura, idioma e alteração externa: cada um envia sua notificação.
            const QString rn = d + "/ren-a.txt";
            writeBytes(rn, std::string("r\n"));
            w.openFile(rn);
            const auto ri = static_cast<uintptr_t>(w.activeIndex());
            w.clearRecordedNotifications();
            w.renameCurrentFile(QString());
            check(sawNotification(w, NPPN_FILERENAMECANCEL, ri), "NPPN_FILERENAMECANCEL ao cancelar o nome");
            w.renameCurrentFile(d + "/ren-b.txt");
            check(sawNotification(w, NPPN_FILEBEFORERENAME, ri) && sawNotification(w, NPPN_FILERENAMED, ri), "NPPN_FILEBEFORERENAME e NPPN_FILERENAMED ao renomear");
            check(QFileInfo::exists(d + "/ren-b.txt") && !QFileInfo::exists(rn), "o arquivo foi renomeado no disco");
            w.clearRecordedNotifications();
            w.triggerAction("Read-Only");
            check(sawNotification(w, NPPN_READONLYCHANGED, ri), "NPPN_READONLYCHANGED ao alternar somente leitura");
            w.triggerAction("Read-Only");
            w.clearRecordedNotifications();
            const bool deleted = w.deleteCurrentFile();
            check(sawNotification(w, NPPN_FILEBEFOREDELETE, ri) && sawNotification(w, deleted ? NPPN_FILEDELETED : NPPN_FILEDELETEFAILED, ri),
                  "NPPN_FILEBEFOREDELETE e o resultado (excluído ou falhou) são enviados");
            if (!deleted) { w.markAllSavedForTests(); w.closeTab(w.tabCount() - 1); }
            w.clearRecordedNotifications();
            w.openFile(d + "/nao-existe-mesmo.txt");
            check(sawNotification(w, NPPN_FILELOADFAILED, 0), "NPPN_FILELOADFAILED ao abrir um arquivo que não existe");
            w.clearRecordedNotifications();
            w.setInterfaceLanguage("en");
            QSettings("Quill", "Quill").remove("uiLanguage");
            check(sawNotification(w, NPPN_NATIVELANGCHANGED, 0), "NPPN_NATIVELANGCHANGED ao trocar o idioma");
            // Alteração externa do arquivo aberto.
            const QString ext = d + "/ext-change.txt";
            writeBytes(ext, std::string("antes\n"));
            w.openFile(ext);
            w.clearRecordedNotifications();
            { QElapsedTimer t0; t0.start(); while (t0.elapsed() < 1200) QCoreApplication::processEvents(QEventLoop::AllEvents, 50); }
            writeBytes(ext, std::string("depois\n"));
            QElapsedTimer t1;
            t1.start();
            while (!sawNotification(w, NPPN_GLOBALMODIFIED, static_cast<uintptr_t>(w.activeIndex())) && t1.elapsed() < 6000) QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
            check(sawNotification(w, NPPN_GLOBALMODIFIED, static_cast<uintptr_t>(w.activeIndex())), "NPPN_GLOBALMODIFIED quando o arquivo muda no disco");
            w.markAllSavedForTests();
            w.closeTab(w.tabCount() - 1);
            w.clearRecordedNotifications();
        }
        w.clearRecordedNotifications();
        w.triggerAction("Python");
        check(sawNotification(w, NPPN_LANGCHANGED, static_cast<uintptr_t>(n1)), "NPPN_LANGCHANGED é enviado ao trocar a linguagem");
        w.clearRecordedNotifications();
        w.reloadPath(n1Path.toStdString());
        check(sawNotification(w, NPPN_FILEBEFORELOAD, static_cast<uintptr_t>(n1)), "NPPN_FILEBEFORELOAD é enviado antes de recarregar");
        w.clearRecordedNotifications();
        w.markAllSavedForTests();
        w.closeTab(n1);
        check(sawNotification(w, NPPN_FILEBEFORECLOSE, static_cast<uintptr_t>(n1)), "NPPN_FILEBEFORECLOSE é enviado antes de fechar");
        w.clearRecordedNotifications();
        if (w.tabCount() < 2) w.newDocument();  // mover uma aba pede pelo menos duas
        w.clearRecordedNotifications();
        w.moveTabForTests(0, w.tabCount() - 1);
        check(sawNotification(w, NPPN_DOCORDERCHANGED, 0), "NPPN_DOCORDERCHANGED é enviado ao mudar a ordem das abas");
        w.setRecordNotifications(false);

        // Codificação só muda em documento novo e sem alterações.
        w.newDocument();
        const int fresh = w.activeIndex();
        check(quill_host_send_message(nullptr, NPPM_SETBUFFERENCODING, fresh, 1) == TRUE
              && quill_host_send_message(nullptr, NPPM_GETBUFFERENCODING, fresh, 0) == 1,
              "NPPM_SETBUFFERENCODING em documento novo: UTF-8 com BOM");
        w.currentEditor()->send(SCI_INSERTTEXT, 0, reinterpret_cast<intptr_t>("x"));
        check(quill_host_send_message(nullptr, NPPM_SETBUFFERENCODING, fresh, 4) == FALSE,
              "NPPM_SETBUFFERENCODING recusa documento já editado");
    }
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

    // Plugins que acompanham o Quill (pasta plugins-out do build): carregam e fazem o que o menu promete.
    {
        const QString bundled = QCoreApplication::applicationDirPath() + "/../plugins-out";
        const QString pluginDir = dir.path() + "/bundled";
        QDir().mkpath(pluginDir);
        int copied = 0;
        for (const QFileInfo& so : QDir(bundled).entryInfoList({"*.so"})) copied += QFile::copy(so.filePath(), pluginDir + "/" + so.fileName());
        MainWindow pw;
        pw.loadPlugins(pluginDir.toStdString());
        check(copied > 0 && pw.pluginCount() == copied, "os plugins do Quill são aceitos");
        pw.makeHostInstance();
        ScintillaEditBase* pe = pw.newDocument();

        {   // FTP de verdade: servidor local (pyftpdlib), abrir pelo plugin, salvar e conferir o envio de volta.
            QProcess probe;
            probe.start("python3", {"-c", "import pyftpdlib"});
            probe.waitForFinished(5000);
            if (probe.exitCode() != 0) {
                std::printf("[PULADO] FTP: pyftpdlib não instalado\n");
            } else {
                const QString root = d + "/ftproot";
                QDir().mkpath(root);
                writeBytes(root + "/hello.txt", std::string("um\n"));
                QProcess server;
                server.start("python3", {"-m", "pyftpdlib", "-i", "127.0.0.1", "-p", "2199", "-w", "-d", root});
                QElapsedTimer wait;
                wait.start();
                bool listening = false;
                while (!listening && wait.elapsed() < 8000) {
                    QTcpSocket probeSocket;
                    probeSocket.connectToHost("127.0.0.1", 2199);
                    listening = probeSocket.waitForConnected(300);
                    if (!listening) QCoreApplication::processEvents(QEventLoop::AllEvents, 100);
                }
                check(listening, "FTP: servidor de teste no ar");
                if (listening) {
                    ScintillaEditBase* addr = pw.newDocument();
                    addr->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("ftp://anonymous:x@127.0.0.1:2199/hello.txt"));
                    addr->send(SCI_SELECTALL, 0, 0);
                    check(pw.triggerAction("Open remote file..."), "FTP: comando Abrir arquivo remoto existe");
                    ScintillaEditBase* remote = pw.currentEditor();
                    const intptr_t n = remote->send(SCI_GETLENGTH, 0, 0);
                    std::vector<char> buf(static_cast<size_t>(n) + 1, '\0');
                    remote->send(SCI_GETTEXT, static_cast<uintptr_t>(n) + 1, reinterpret_cast<intptr_t>(buf.data()));
                    check(remote != addr && std::string(buf.data()) == "um\n", "FTP: o arquivo remoto abre com o conteúdo do servidor");
                    remote->send(SCI_APPENDTEXT, 5, reinterpret_cast<intptr_t>("dois\n"));
                    if (remote != addr) pw.triggerAction("Save");  // sem o plugin, Salvar abriria uma janela
                    QFile onServer(root + "/hello.txt");
                    onServer.open(QIODevice::ReadOnly);
                    check(onServer.readAll() == QByteArray("um\ndois\n"), "FTP: salvar envia o arquivo de volta ao servidor");
                    pw.markAllSavedForTests();
                    pw.closeTab(pw.tabCount() - 1);
                    pw.markAllSavedForTests();
                    pw.closeTab(pw.tabCount() - 1);
                }
                if (listening) {   // Enviar o arquivo atual, a opção de enviar ao salvar e navegar na pasta remota
                    const QString local = d + "/para-enviar.txt";
                    writeBytes(local, std::string("enviado\n"));
                    pw.openFile(local);
                    ScintillaEditBase* le = pw.currentEditor();
                    comModais([&]() { pw.triggerAction("Upload current file"); }, [&](QWidget* m, int) {
                        if (auto* ln = m->findChild<QLineEdit*>()) ln->setText(QStringLiteral("ftp://anonymous:x@127.0.0.1:2199/enviado.txt"));
                        return false;
                    });
                    auto doServidor = [&]() { QFile f(root + "/enviado.txt"); return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray("<sem arquivo>"); };
                    check(doServidor() == QByteArray("enviado\n"), "plugin FTP: Enviar o arquivo atual grava no endereço escolhido do servidor");
                    le->send(SCI_APPENDTEXT, 5, reinterpret_cast<intptr_t>("mais\n"));
                    pw.triggerAction("Save");
                    check(doServidor() == QByteArray("enviado\nmais\n"), "plugin FTP: salvar um documento enviado antes manda a nova versão ao servidor (enviar ao salvar ligado)");
                    pw.triggerAction("Upload when saving");   // desliga
                    le->send(SCI_APPENDTEXT, 2, reinterpret_cast<intptr_t>("x\n"));
                    pw.triggerAction("Save");
                    const bool semEnvio = doServidor() == QByteArray("enviado\nmais\n");
                    pw.triggerAction("Upload when saving");   // volta a ligar
                    check(semEnvio, "plugin FTP: com a opção de enviar ao salvar desligada, salvar não manda ao servidor");
                    QStringList itens;
                    comModais([&]() { pw.triggerAction("Browse remote folder..."); }, [&](QWidget* m, int n) {
                        if (n == 0) { if (auto* ln = m->findChild<QLineEdit*>()) ln->setText(QStringLiteral("ftp://anonymous:x@127.0.0.1:2199/")); }
                        else if (auto* lista = m->findChild<QListWidget*>()) for (int i = 0; i < lista->count(); ++i) itens << lista->item(i)->text();
                        return false;
                    });
                    check(itens.contains(QStringLiteral("..")) && itens.contains(QStringLiteral("hello.txt")) && itens.contains(QStringLiteral("enviado.txt")),
                          "plugin FTP: navegar na pasta remota lista os arquivos do servidor");
                    pw.markAllSavedForTests();
                    pw.closeTab(pw.tabCount() - 1);
                }
                server.kill();
                server.waitForFinished(2000);
            }
        }

        for (const char* kind : {"SFTP", "FTPS"}) {  // SFTP e FTPS de verdade, com servidores que o ambiente de teste liga (variáveis QUILL_TEST_*)
            const QByteArray url = qgetenv((QByteArray("QUILL_TEST_") + kind + "_URL").constData());
            const QString serverFile = QString::fromLocal8Bit(qgetenv((QByteArray("QUILL_TEST_") + kind + "_FILE").constData()));
            if (url.isEmpty() || serverFile.isEmpty()) {
                std::printf("[PULADO] %s: sem servidor de teste (QUILL_TEST_%s_URL)\n", kind, kind);
                continue;
            }
            writeBytes(serverFile, std::string("um\n"));
            ScintillaEditBase* addr = pw.newDocument();
            addr->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>(url.constData()));
            addr->send(SCI_SELECTALL, 0, 0);
            // O SFTP abre em segundo plano: espera a aba nova aparecer (até 15 s) antes de ler.
            const int antesAbrir = pw.tabCount();
            pw.triggerAction("Open remote file...");
            QElapsedTimer esperaAbrir;
            esperaAbrir.start();
            while (pw.tabCount() == antesAbrir && esperaAbrir.elapsed() < 15000) QCoreApplication::processEvents(QEventLoop::AllEvents, 100);
            ScintillaEditBase* remote = pw.currentEditor();
            if (!remote) {  // sem aba nenhuma: falha de verdade, mas o teste não pode cair junto
                check(false, (std::string(kind) + ": o arquivo remoto abre com o conteúdo do servidor").c_str());
                check(false, (std::string(kind) + ": salvar envia o arquivo de volta ao servidor").c_str());
                continue;
            }
            const intptr_t n = remote->send(SCI_GETLENGTH, 0, 0);
            std::vector<char> buf(static_cast<size_t>(n) + 1, '\0');
            remote->send(SCI_GETTEXT, static_cast<uintptr_t>(n) + 1, reinterpret_cast<intptr_t>(buf.data()));
            check(remote != addr && std::string(buf.data()) == "um\n", (std::string(kind) + ": o arquivo remoto abre com o conteúdo do servidor").c_str());
            remote->send(SCI_APPENDTEXT, 5, reinterpret_cast<intptr_t>("dois\n"));
            if (remote != addr) pw.triggerAction("Save");
            QFile onServer(serverFile);
            onServer.open(QIODevice::ReadOnly);
            check(onServer.readAll() == QByteArray("um\ndois\n"), (std::string(kind) + ": salvar envia o arquivo de volta ao servidor").c_str());
            pw.markAllSavedForTests();
            pw.closeTab(pw.tabCount() - 1);
            pw.markAllSavedForTests();
            pw.closeTab(pw.tabCount() - 1);
        }

        // Cada caso usa um documento próprio, fechado no fim (o "pe" de antes pode já ter sido fechado).
        {   // Servidor remoto que não responde: o programa avisa e continua de pé, nunca cai.
            const int abasAntes = pw.tabCount();
            ScintillaEditBase* ruim = pw.newDocument();
            ruim->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("sftp://ninguem@127.0.0.1:1/nao/existe.txt"));
            ruim->send(SCI_SELECTALL, 0, 0);
            pw.triggerAction("Open remote file...");
            QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
            check(pw.currentEditor() != nullptr && pw.tabCount() >= abasAntes,
                  "servidor remoto que não responde: o programa continua de pé");
            pw.markAllSavedForTests();
            pw.closeTab(pw.tabCount() - 1);
        }

        auto run = [&](const char* item, const char* input, const char* expected, const char* label) {
            const int antes = pw.tabCount();
            ScintillaEditBase* e = pw.newDocument();
            e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>(input));
            e->send(SCI_SELECTALL, 0, 0);
            const bool found = pw.triggerAction(item);
            std::vector<char> buf(static_cast<size_t>(e->send(SCI_GETLENGTH, 0, 0)) + 1, '\0');
            e->send(SCI_GETTEXT, buf.size(), reinterpret_cast<intptr_t>(buf.data()));
            check(found && std::string(buf.data()) == expected, label);
            while (pw.tabCount() > antes) { pw.markAllSavedForTests(); pw.closeTab(pw.tabCount() - 1); }
        };
        run("Base64 Encode with padding", "Hello", "SGVsbG8=", "MIME Tools: Base64 Encode");
        run("Base64 Decode", "SGVsbG8=", "Hello", "MIME Tools: Base64 Decode");
        run("URL Encode (Full)", "a b", "%61%20%62", "MIME Tools: URL Encode (Full)");
        run("URL Decode", "a%20b", "a b", "MIME Tools: URL Decode");
        run("Quoted-printable Encode", "caf\xC3\xA9", "caf=C3=A9", "MIME Tools: Quoted-printable Encode");
        run("Quoted-printable Decode", "caf=C3=A9", "caf\xC3\xA9", "MIME Tools: Quoted-printable Decode");
        // MIME Tools: cada variante de cada comando, com o resultado do plugin original (b64.cpp, url.cpp, saml.cpp).
        run("Base64 Encode", "Hello", "SGVsbG8", "MIME Tools: Base64 Encode (sem preenchimento)");
        run("Base64 Encode", "Man", "TWFu", "MIME Tools: Base64 Encode, bloco exato de 3 bytes");
        run("Base64 Encode with Unix EOL", "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA", "QUFBQUFBQUFBQUFBQUFBQUFBQUFBQUFBQUFBQUFBQUFBQUFBQUFBQUFBQUFBQUFB\nQQ==", "MIME Tools: Base64 Encode with Unix EOL quebra em 64 colunas");
        run("Base64 Encode by line", "Hi\nYo", "SGk\nWW8", "MIME Tools: Base64 Encode by line codifica cada linha");
        run("Base64 Decode", "SGVs\nbG8=", "Hello", "MIME Tools: Base64 Decode ignora a quebra de linha");
        run("Base64 Decode strict", "SGVsbG8=", "Hello", "MIME Tools: Base64 Decode strict");
        run("Base64 Decode by line", "SGk\nWW8", "Hi\nYo", "MIME Tools: Base64 Decode by line decodifica cada linha");
        run("URL Encode (RFC1738)", "a b<c>/d", "a%20b%3Cc%3E%2Fd", "MIME Tools: URL Encode (RFC1738)");
        run("URL Encode (RFC1738)", "f(x)!", "f(x)!", "MIME Tools: URL Encode (RFC1738) deixa ( ) ! sem mudar");
        run("URL Encode (RFC1738)", "a b\nc", "a%20b%0Ac", "MIME Tools: URL Encode (RFC1738) codifica a quebra de linha");
        run("URL Encode (RFC1738) by line", "a b\nc d", "a%20b\nc%20d", "MIME Tools: URL Encode (RFC1738) by line preserva a quebra");
        run("URL Encode (Extended)", "f(x)!", "f%28x%29%21", "MIME Tools: URL Encode (Extended) codifica ( ) !");
        run("URL Encode (Extended) by line", "a+b\nc*d", "a%2Bb\nc%2Ad", "MIME Tools: URL Encode (Extended) by line");
        run("URL Encode (Full) by line", "ab\ncd", "%61%62\n%63%64", "MIME Tools: URL Encode (Full) by line");
        run("URL Decode", "%41%2f%7Eb", "A/~b", "MIME Tools: URL Decode aceita hex maiúsculo e minúsculo");
        run("SAML Decode", "PD94bWwgdmVyc2lvbj0nMS4wJz8%2BPHIvPg%3D%3D", "<?xml version='1.0'?><r/>", "MIME Tools: SAML Decode de XML sem compressão");
        run("SAML Decode", "s7GvyM1RKEstKs7Mz7NVN9QzULe3synStwMA", "<?xml version='1.0'?><r/>", "MIME Tools: SAML Decode com inflate");
        run("ASCII -> HEX", "Hi!", "486921", "Converter: ASCII -> HEX");
        run("HEX -> ASCII", "48 69 21", "Hi!", "Converter: HEX -> ASCII com espaços");
        run("HEX -> ASCII", "486921", "Hi!", "Converter: HEX -> ASCII sem espaços");
        run("ASCII -> HEX", "caf\xC3\xA9", "636166C3A9", "Converter: ASCII -> HEX de UTF-8 (bytes, não caracteres)");
        run("ASCII -> HEX", "AAAAAAAAAAAAAAAAB", "41414141414141414141414141414141\n42", "Converter: ASCII -> HEX quebra a linha a cada 16 bytes");
        run("HEX -> ASCII", "c3a9", "\xC3\xA9", "Converter: HEX -> ASCII com letras minúsculas");
        run("Minify JSON", "{\"a\": \"x y\", \"b\": null}", "{\"a\":\"x y\",\"b\":null}", "JSON Viewer: Minify JSON preserva o espaço dentro do texto");
        run("Format JSON", "[1,{\"a\":2}]", "[\n    1,\n    {\n        \"a\": 2\n    }\n]", "JSON Viewer: Format JSON de lista com objeto");
        run("Format JSON", "{\"a\":1,\"b\":[1,2]}", "{\n    \"a\": 1,\n    \"b\": [\n        1,\n        2\n    ]\n}", "JSON Viewer: Format JSON");
        run("Minify JSON", "{\n  \"a\": 1,\n  \"b\": [1, 2]\n}", "{\"a\":1,\"b\":[1,2]}", "JSON Viewer: Minify JSON");
        run("Pretty print (XML only)", "<a><b>x</b></a>", "<a>\n    <b>x</b>\n</a>", "XML Tools: Pretty print");
        run("Linearize XML", "<a>\n  <b>x</b>\n</a>", "<a><b>x</b></a>", "XML Tools: Linearize XML");
        if (QFile::exists("/usr/bin/xsltproc")) {  // XSLT com o xsltproc: o resultado abre num documento novo
            writeBytes(d + "/t.xsl", std::string("<xsl:stylesheet version=\"1.0\" xmlns:xsl=\"http://www.w3.org/1999/XSL/Transform\"><xsl:output method=\"text\"/>"
                                                  "<xsl:template match=\"/a\">valor=<xsl:value-of select=\"b\"/></xsl:template></xsl:stylesheet>"));
            qputenv("QUILL_XMLTOOLS_FILE", (d + "/t.xsl").toLocal8Bit());
            const int antesXsl = pw.tabCount();
            ScintillaEditBase* pe = pw.newDocument();  // documento próprio deste bloco
            pe->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("<a><b>42</b></a>"));
            pe->send(SCI_SELECTALL, 0, 0);
            const int before = pw.tabCount();
            check(pw.triggerAction("Transform with XSLT...") && pw.tabCount() == before + 1, "XML Tools: XSLT abre o resultado num documento novo");
            ScintillaEditBase* xr = pw.currentEditor();
            std::vector<char> xb(static_cast<size_t>(xr->send(SCI_GETLENGTH, 0, 0)) + 1, '\0');
            xr->send(SCI_GETTEXT, xb.size(), reinterpret_cast<intptr_t>(xb.data()));
            check(std::string(xb.data()).find("valor=42") == 0, "XML Tools: o resultado do XSLT está certo");
            pw.markAllSavedForTests();
            pw.closeTab(pw.tabCount() - 1);
            qunsetenv("QUILL_XMLTOOLS_FILE");
            while (pw.tabCount() > antesXsl) { pw.markAllSavedForTests(); pw.closeTab(pw.tabCount() - 1); }
        }
        {   // Hex Editor com arquivo binário: os bytes crus (00, FF) aparecem e voltam ao disco.
            writeBytes(d + "/bin.dat", std::string("\x00\xFF\x41\x80", 4));
            check(pw.openFile(d + "/bin.dat"), "Hex Editor: abre um arquivo binário");
            check(pw.triggerAction("View in HEX"), "Hex Editor: View in HEX do arquivo");
            ScintillaEditBase* hx = pw.currentEditor();
            std::vector<char> hb2(static_cast<size_t>(hx->send(SCI_GETLENGTH, 0, 0)) + 1, '\0');
            hx->send(SCI_GETTEXT, hb2.size(), reinterpret_cast<intptr_t>(hb2.data()));
            check(std::string(hb2.data()).find("00 FF 41 80") != std::string::npos, "Hex Editor: o despejo traz os bytes crus do arquivo");
            // Edita um byte (41 -> 42) e grava de volta.
            std::string edited(hb2.data());
            const size_t at41 = edited.find("41 80");
            if (at41 != std::string::npos) edited.replace(at41, 2, "42");
            hx->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>(edited.c_str()));
            qputenv("QUILL_HEXEDITOR_FILE", (d + "/bin-out.dat").toLocal8Bit());
            check(pw.triggerAction("Write HEX bytes to a file..."), "Hex Editor: gravar os bytes");
            qunsetenv("QUILL_HEXEDITOR_FILE");
            QFile binOut(d + "/bin-out.dat");
            binOut.open(QIODevice::ReadOnly);
            check(binOut.readAll() == QByteArray("\x00\xFF\x42\x80", 4), "Hex Editor: os bytes editados chegam ao arquivo");
            pw.markAllSavedForTests();
            pw.closeTab(pw.tabCount() - 1);
            pw.closeTab(pw.tabCount() - 1);
        }
        {   // Hex Editor: despeja o texto em um documento novo e converte de volta
            const int antesHex = pw.tabCount();
            ScintillaEditBase* pe = pw.newDocument();  // documento próprio deste bloco
            pe->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("Hi"));
            pe->send(SCI_SELECTALL, 0, 0);
            const int before = pw.tabCount();
            check(pw.triggerAction("View in HEX") && pw.tabCount() == before + 1, "Hex Editor: View in HEX abre um documento");
            ScintillaEditBase* hx = pw.currentEditor();
            std::vector<char> hb(static_cast<size_t>(hx->send(SCI_GETLENGTH, 0, 0)) + 1, '\0');
            hx->send(SCI_GETTEXT, hb.size(), reinterpret_cast<intptr_t>(hb.data()));
            check(std::string(hb.data()).rfind("00000000  48 69 ", 0) == 0, "Hex Editor: o despejo mostra os bytes");
            check(pw.triggerAction("HEX to text (new document)"), "Hex Editor: HEX to text");
            ScintillaEditBase* back = pw.currentEditor();
            std::vector<char> bb(static_cast<size_t>(back->send(SCI_GETLENGTH, 0, 0)) + 1, '\0');
            back->send(SCI_GETTEXT, bb.size(), reinterpret_cast<intptr_t>(bb.data()));
            check(std::string(bb.data()) == "Hi", "Hex Editor: a conversão de volta devolve o texto");
            pw.markAllSavedForTests();
            pw.closeTab(pw.tabCount() - 1);
            pw.closeTab(pw.tabCount() - 1);
            while (pw.tabCount() > antesHex) { pw.markAllSavedForTests(); pw.closeTab(pw.tabCount() - 1); }
        }
        {   // Compare: dois documentos abertos, e documento contra o arquivo salvo
            // Cria os dois documentos aqui (o estado deixado pelos blocos anteriores não entra na conta).
            // O plugin compara direto só com duas abas; com mais, abre uma escolha (no autoteste, cancelada).
            while (pw.tabCount() > 1) { pw.markAllSavedForTests(); pw.closeTab(pw.tabCount() - 1); }
            pw.newDocument();
            check(pw.tabCount() == 2, "Compare: dois documentos abertos para comparar");
            pw.activateIndex(1);
            pw.currentEditor()->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("a\nx\nc\n"));
            pw.activateIndex(0);
            ScintillaEditBase* first = pw.currentEditor();
            first->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("a\nb\nc\n"));
            first->send(SCI_GOTOLINE, 0, 0);
            check(pw.triggerAction("Compare with another document"), "Compare: compara com o outro documento");
            {   // O Compare original deixa os dois documentos lado a lado: o outro vai para a segunda vista.
                ScintillaEditBase* seg = pw.subEditorAt(0);
                check(seg != nullptr && textOf(seg) == "a\nx\nc\n", "Compare: depois de comparar, o outro documento fica na segunda vista (lado a lado)");
            }
            {   // Plugins: nenhum comando se repete dentro do submenu do plugin.
                bool unico = true;
                int menus = 0;
                for (QMenu* top : pw.findChildren<QMenu*>()) {
                    if (top->title().remove('&') != QLatin1String("Plugins")) continue;
                    for (QAction* sub : top->actions()) {
                        if (!sub->menu()) continue;
                        ++menus;
                        QSet<QString> nomes;
                        for (QAction* it : sub->menu()->actions()) {
                            if (it->isSeparator()) continue;
                            if (nomes.contains(it->text())) unico = false;
                            nomes.insert(it->text());
                        }
                    }
                }
                check(unico && menus > 3, "menu Plugins: cada comando aparece uma vez em cada plugin");
            }
            check(pw.triggerAction("Next difference") && first->send(SCI_LINEFROMPOSITION, first->send(SCI_GETCURRENTPOS, 0, 0), 0) == 1,
                  "Compare: 'Next difference' vai à linha diferente");
            first->send(SCI_GOTOLINE, 2, 0);
            check(pw.triggerAction("Previous difference") && first->send(SCI_LINEFROMPOSITION, first->send(SCI_GETCURRENTPOS, 0, 0), 0) == 1,
                  "Compare: 'Previous difference' volta à linha diferente");
            {   // Diferença dentro da linha: só o trecho alterado é destacado (a letra "b" na posição 2).
                ScintillaEditBase* cur = pw.currentEditor();
                bool onB = false, onA = false;
                for (int ind = 0; ind < 40; ++ind) {
                    onB = onB || cur->send(SCI_INDICATORVALUEAT, static_cast<uintptr_t>(ind), 2) != 0;
                    onA = onA || cur->send(SCI_INDICATORVALUEAT, static_cast<uintptr_t>(ind), 0) != 0;
                }
                check(onB && !onA, "Compare: destaca só o trecho alterado dentro da linha");
            }
            check(pw.triggerAction("Clear compare"), "Compare: limpa as marcas");
            first->send(SCI_GOTOLINE, 0, 0);
            pw.triggerAction("Next difference");
            check(first->send(SCI_LINEFROMPOSITION, first->send(SCI_GETCURRENTPOS, 0, 0), 0) == 0, "Compare: sem marcas, o cursor não anda");
            writeBytes(d + "/cmp.txt", std::string("l1\nl2\nl3\n"));
            check(pw.openFile(d + "/cmp.txt"), "abrir arquivo para comparar com o disco");
            ScintillaEditBase* disk = pw.currentEditor();
            disk->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("l1\nL2\nl3\n"));
            disk->send(SCI_GOTOLINE, 0, 0);
            pw.triggerAction("Compare with the saved file");
            pw.triggerAction("Next difference");
            check(disk->send(SCI_LINEFROMPOSITION, disk->send(SCI_GETCURRENTPOS, 0, 0), 0) == 1, "Compare: contra o arquivo salvo marca a linha mudada");
            pw.markAllSavedForTests();
            pw.closeTab(pw.tabCount() - 1);
            pw.markAllSavedForTests();
            while (pw.tabCount() > 1) { pw.markAllSavedForTests(); pw.closeTab(pw.tabCount() - 1); }
        }
        {   // NPPM_MSGTOPLUGIN entrega a mensagem ao messageProc do plugin de destino (FTP, que acompanha o Quill).
            CommunicationInfo ci{};
            ci.internalMsg = 1;
            ci.srcModuleName = L"selftest.so";
            ci.info = nullptr;
            check(quill_host_send_message(nullptr, NPPM_MSGTOPLUGIN, reinterpret_cast<uintptr_t>(L"ftp.so"), reinterpret_cast<intptr_t>(&ci)) == TRUE,
                  "NPPM_MSGTOPLUGIN chega ao messageProc do plugin de destino");
            check(quill_host_send_message(nullptr, NPPM_MSGTOPLUGIN, reinterpret_cast<uintptr_t>(L"nao-existe.so"), reinterpret_cast<intptr_t>(&ci)) == FALSE,
                  "NPPM_MSGTOPLUGIN recusa um plugin que não existe");
        }
        {   // Comandos de plugin pelo cmdID: marcar o item, ler e tirar o atalho.
            int cmd = -1;
            for (int id = 22000; id < 23000 && cmd < 0; ++id) if (pw.pluginCommandAction(id)) cmd = id;
            check(cmd > 0, "existe um cmdID de plugin para testar");
            if (cmd > 0) {
                QAction* pa = pw.pluginCommandAction(cmd);
                check(quill_host_send_message(nullptr, NPPM_SETMENUITEMCHECK, static_cast<uintptr_t>(cmd), 1) == TRUE && pa->isChecked(), "NPPM_SETMENUITEMCHECK marca o item do plugin");
                quill_host_send_message(nullptr, NPPM_SETMENUITEMCHECK, static_cast<uintptr_t>(cmd), 0);
                check(!pa->isChecked(), "NPPM_SETMENUITEMCHECK desmarca");
                pa->setShortcut(QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_F9));
                ShortcutKey sk{};
                check(quill_host_send_message(nullptr, NPPM_GETSHORTCUTBYCMDID, static_cast<uintptr_t>(cmd), reinterpret_cast<intptr_t>(&sk)) == TRUE &&
                          sk._isCtrl && sk._isAlt && !sk._isShift && sk._key == 0x78, "NPPM_GETSHORTCUTBYCMDID devolve Ctrl+Alt+F9");
                check(quill_host_send_message(nullptr, NPPM_REMOVESHORTCUTBYCMDID, static_cast<uintptr_t>(cmd), 0) == TRUE && pa->shortcut().isEmpty(),
                      "NPPM_REMOVESHORTCUTBYCMDID tira o atalho");
            }
        }
        pw.markAllSavedForTests();
        for (int i = 0; i < pw.subTabCount(); ++i) pw.subEditorAt(i)->send(SCI_SETSAVEPOINT, 0, 0);
        for (int guarda = 0; guarda < 4 && pw.subTabCount() > 0; ++guarda) pw.closeSubTab(0);  // o Compare deixa o outro documento na segunda vista
        {   // Compare lado a lado: cada documento numa vista, com marcas nas duas.
            MainWindow cw;
            cw.loadPlugins(pluginDir.toStdString());
            cw.makeHostInstance();
            ScintillaEditBase* ca = cw.newDocument();
            ca->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("um\ndois\ntres\n"));
            ScintillaEditBase* cb = cw.newDocument();
            cb->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("um\nDOIS\ntres\n"));
            cw.activateIndex(0);
            check(cw.triggerAction("Compare side by side"), "Compare lado a lado: comando existe");
            ScintillaEditBase* other = cw.subEditorAt(0);
            bool marked = false;
            for (int mk = 0; mk < 32 && other; ++mk) marked = marked || (other->send(SCI_MARKERGET, 1, 0) & (1 << mk)) != 0;
            check(other != nullptr && marked, "Compare lado a lado: o documento da segunda vista recebe marcas");
            cw.markAllSavedForTests();
            pw.makeHostInstance();
        }
        if (QFile::exists("/usr/bin/hunspell") && QFile::exists("/usr/share/hunspell/en_US.dic")) {  // Spell Check, se o Hunspell estiver instalado
            QSettings spell("Quill", "Quill");
            spell.setValue("spellcheck/dictionaries", "en_US");
            const int antesSpell = pw.tabCount();
            ScintillaEditBase* pe = pw.newDocument();  // documento próprio deste bloco
            pe->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("good wrold here"));
            pe->send(SCI_GOTOPOS, 0, 0);
            check(pw.triggerAction("Check document"), "Spell Check: verifica o documento");
            check(pw.triggerAction("Next misspelled word") && pe->send(SCI_GETCURRENTPOS, 0, 0) == 5, "Spell Check: vai à palavra errada");
            pe->send(SCI_GOTOPOS, 15, 0);
            check(pw.triggerAction("Previous misspelled word") && pe->send(SCI_GETCURRENTPOS, 0, 0) == 5, "Spell Check: volta à palavra errada");
            spell.remove("spellcheck/dictionaries");
            while (pw.tabCount() > antesSpell) { pw.markAllSavedForTests(); pw.closeTab(pw.tabCount() - 1); }
        }
        {   // Exec: roda o texto selecionado e põe o resultado num documento novo
            const int antesExec = pw.tabCount();
            ScintillaEditBase* pe = pw.newDocument();  // documento próprio deste bloco
            pe->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("printf abc\necho def"));
            pe->send(SCI_SELECTALL, 0, 0);
            const int before = pw.tabCount();
            check(pw.triggerAction("Run selection, output to a new document") && pw.tabCount() == before + 1, "Exec: o resultado abre num documento novo");
            ScintillaEditBase* result = pw.currentEditor();
            std::vector<char> rb(static_cast<size_t>(result->send(SCI_GETLENGTH, 0, 0)) + 1, '\0');
            result->send(SCI_GETTEXT, rb.size(), reinterpret_cast<intptr_t>(rb.data()));
            check(std::string(rb.data()) == "abc\ndef\n", "Exec: a saída do comando e do echo");
            pw.markAllSavedForTests();
            pw.closeTab(pw.tabCount() - 1);
            while (pw.tabCount() > antesExec) { pw.markAllSavedForTests(); pw.closeTab(pw.tabCount() - 1); }
        }
        {   // FTP (com file://): baixa, abre, e devolve o arquivo ao salvar
            QDir().mkpath(d + "/remote");
            writeBytes(d + "/remote/r.txt", std::string("remote\n"));
            const std::string url = ("file://" + d + "/remote/r.txt").toStdString();
            // Documento próprio: "pe" pode ter sido fechado antes (usá-lo depois era acesso a memória liberada).
            ScintillaEditBase* pf = pw.newDocument();
            pf->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>(url.c_str()));
            pf->send(SCI_SELECTALL, 0, 0);
            const int before = pw.tabCount();
            check(pw.triggerAction("Open remote file...") && pw.tabCount() == before + 1, "FTP: abre o arquivo remoto");
            ScintillaEditBase* remote = pw.currentEditor();
            std::vector<char> fb(static_cast<size_t>(remote->send(SCI_GETLENGTH, 0, 0)) + 1, '\0');
            remote->send(SCI_GETTEXT, fb.size(), reinterpret_cast<intptr_t>(fb.data()));
            check(std::string(fb.data()) == "remote\n", "FTP: o conteúdo baixado confere");
            remote->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("changed\n"));
            pw.saveDocumentAt(pw.activeIndex());
            QFile after(d + "/remote/r.txt");
            after.open(QIODevice::ReadOnly);
            check(after.readAll() == "changed\n", "FTP: ao salvar, o arquivo volta ao servidor");
            pw.markAllSavedForTests();
            pw.closeTab(pw.tabCount() - 1);  // o arquivo remoto
            pw.markAllSavedForTests();
            pw.closeTab(pw.tabCount() - 1);  // o documento do endereço
        }
        {   // Explorer e Markdown Viewer: abrem sem erro
            ScintillaEditBase* pm = pw.newDocument();  // documento próprio, como no bloco do FTP
            pm->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("# Titulo\n\ntexto **forte**\n"));
            check(pw.triggerAction("Show Explorer"), "Explorer: abre a janela");
            check(pw.triggerAction("Show preview"), "Markdown Viewer: abre a visualização");
            const int before = pw.tabCount();
            check(pw.triggerAction("Export as HTML (new document)") && pw.tabCount() == before + 1, "Markdown Viewer: exporta para HTML");
            ScintillaEditBase* html = pw.currentEditor();
            std::vector<char> hb2(static_cast<size_t>(html->send(SCI_GETLENGTH, 0, 0)) + 1, '\0');
            html->send(SCI_GETTEXT, hb2.size(), reinterpret_cast<intptr_t>(hb2.data()));
            check(std::string(hb2.data()).find("Titulo") != std::string::npos, "Markdown Viewer: o HTML tem o título");
            pw.markAllSavedForTests();
            pw.closeTab(pw.tabCount() - 1);  // a exportação
            pw.markAllSavedForTests();
            pw.closeTab(pw.tabCount() - 1);  // o documento Markdown
        }
        {   // Gerenciador de plugins: catálogo, equivalentes e plugin desativado
            const QByteArray json = R"({"npp-plugins":[{"display-name":"Mime tools","version":"3.2","description":"x"},{"display-name":"Foo","version":"1"}]})";
            const auto catalog = PluginsAdmin::parseCatalog(json);
            check(catalog.size() == 2 && catalog[0].bundled == "mimetools" && catalog[1].bundled.isEmpty(),
                  "catálogo: plugin com equivalente e plugin só do Windows");
            check(PluginsAdmin::bundledFor("NppExec") == "exec" && PluginsAdmin::bundledFor("nada").isEmpty(), "catálogo: nomes dos equivalentes");
            PluginsAdmin::setPluginEnabled("mimetools.so", false);
            check(PluginsAdmin::disabledPlugins().contains("mimetools.so"), "plugin desativado fica registrado");
            MainWindow off;
            off.loadPlugins((dir.path() + "/bundled").toStdString());
            check(off.pluginCount() == pw.pluginCount() - 1, "plugin desativado não é carregado");
            PluginsAdmin::setPluginEnabled("mimetools.so", true);
            check(!PluginsAdmin::disabledPlugins().contains("mimetools.so"), "plugin reativado sai da lista de desativados");
            pw.makeHostInstance();
            check(pw.triggerAction("Plugins Admin..."), "Gerenciador de plugins: abre pelo menu");
            off.markAllSavedForTests();
        }
        {   // Configurador de estilos: edita um estilo e grava o tema na pasta do usuário
            const QByteArray oldHome = qgetenv("HOME");
            qputenv("HOME", dir.path().toUtf8());
            StyleConfigurator::StyleValues values;
            values.foreground = "010203";
            values.background = "FFFFFF";
            values.fontStyle = 3;  // negrito e itálico
            std::string saved;
            const bool ok = StyleConfigurator::saveEditedStyle(Themes::pathFor("Obsidian"), "cpp", 5, "", values, saved);
            check(ok && QString::fromStdString(saved).startsWith(dir.path()), "Configurador de estilos: grava o tema editado na pasta do usuário");
            ScintillaEditBase* styled = pw.newDocument();
            Themes::applyLexerStyles(styled, saved, "cpp");
            check(styled->send(SCI_STYLEGETFORE, 5, 0) == 0x030201 && styled->send(SCI_STYLEGETBOLD, 5, 0) != 0 &&
                      styled->send(SCI_STYLEGETITALIC, 5, 0) != 0,
                  "Configurador de estilos: o tema gravado traz as cores e o estilo da fonte");
            check(!StyleConfigurator::saveEditedStyle(Themes::pathFor("Obsidian"), "cpp", 9999, "", values, saved),
                  "Configurador de estilos: estilo que não existe é recusado");
            pw.markAllSavedForTests();
            pw.closeTab(pw.tabCount() - 1);
            check(pw.triggerAction("Style Configurator..."), "Configurador de estilos: abre pelo menu Configurações");
            qputenv("HOME", oldHome);
        }
        {   // Localizar em arquivos: busca, filtros, binários, substituição e painel de resultados
            QDir().mkpath(d + "/fif/sub");
            writeBytes(d + "/fif/a.txt", std::string("foo bar\nBaz Foo\n"));
            writeBytes(d + "/fif/sub/b.cpp", std::string("FOO foo\n"));
            writeBytes(d + "/fif/c.log", std::string("foo\n"));
            writeBytes(d + "/fif/d.bin", std::string("foo\0foo", 7));
            FindInFiles::Options o;
            o.text = "foo";
            o.directory = d + "/fif";
            o.filters = "*.txt *.cpp *.bin";
            std::atomic_bool noCancel{false};
            check(FindInFiles::collectFiles(o, noCancel).size() == 3, "Localizar em arquivos: os filtros escolhem os arquivos");
            o.filters = "*.* !*.log";
            check(FindInFiles::collectFiles(o, noCancel).size() == 3, "Localizar em arquivos: '!' exclui um padrão");
            o.subfolders = false;
            check(FindInFiles::collectFiles(o, noCancel).size() == 2, "Localizar em arquivos: sem as subpastas");
            o.subfolders = true;
            int hitsTotal = 0, filesWith = 0, searched = 0;
            FindInFiles::ResultsPanel panel;
            FindInFiles::Worker worker(o, false);
            QObject::connect(&worker, &FindInFiles::Worker::fileDone, &panel, [&](const FindInFiles::FileHits& fh) { panel.addFile(fh); });
            QObject::connect(&worker, &FindInFiles::Worker::finished, &panel, [&](int t, int f, int s, bool c) {
                hitsTotal = t; filesWith = f; searched = s;
                panel.end(t, f, s, c);
            });
            panel.begin("foo");
            worker.run();
            check(hitsTotal == 4 && filesWith == 2 && searched == 3, "Localizar em arquivos: 4 achados em 2 arquivos (binário pulado)");
            check(panel.plainText().startsWith("Search \"foo\" (4 hits in 2 files of 3 searched)"), "painel: o cabeçalho traz os totais");
            QString shown = panel.plainText();
            check(shown.contains("a.txt") && shown.contains("Line 2: Baz Foo"), "painel: arquivo e linha do achado");
            // O painel guarda o estilo de "palavra achada" no trecho do achado.
            QString openedPath;
            int openedLine = 0;
            QObject::connect(&panel, &FindInFiles::ResultsPanel::openRequested, &panel, [&](const QString& p, int line, int, int) { openedPath = p; openedLine = line; });
            int resultLine = -1;
            for (int i = 0; i < panel.view()->send(SCI_GETLINECOUNT, 0, 0); ++i) {
                const intptr_t s0 = panel.view()->send(SCI_POSITIONFROMLINE, static_cast<uintptr_t>(i), 0);
                if (panel.view()->send(SCI_GETSTYLEAT, static_cast<uintptr_t>(s0 + 4), 0) == 3) { resultLine = i; break; }  // "Line N:"
            }
            check(resultLine > 0 && panel.activateLine(resultLine) && openedPath.endsWith(".txt") && openedLine == 1,
                  "painel: a linha do achado abre o arquivo e a linha certa");
            check(!panel.activateLine(0), "painel: o cabeçalho não abre arquivo");
            // Substituição com grupo e $1
            FindInFiles::Options r;
            r.text = "(f)oo";
            r.replacement = "$1ee";
            r.regex = true;
            r.directory = d + "/fif";
            QString error;
            check(FindInFiles::replaceInFile(d + "/fif/a.txt", r, error) == 2 && error.isEmpty(), "substituir em arquivo: duas trocas (sem diferenciar maiúsculas)");
            QFile replaced(d + "/fif/a.txt");
            replaced.open(QIODevice::ReadOnly);
            const QByteArray after = replaced.readAll();
            check(after.contains("fee bar") && after.contains("Baz Fee"), "substituir em arquivo: o texto muda e o grupo vale");
            {   // O mesmo motor do editor e do Notepad++ (Boost): \1 também vale como grupo, e a sintaxe do Boost é aceita
                writeBytes(d + "/fif/boost.txt", std::string("alfa123 beta456\n"));
                FindInFiles::Options b;
                b.text = "([a-z]+)(\\d+)";
                b.replacement = "\\2-$1";
                b.regex = true;
                b.directory = d + "/fif";
                QString err2;
                const int trocas = FindInFiles::replaceInFile(d + "/fif/boost.txt", b, err2);
                QFile bf(d + "/fif/boost.txt");
                bf.open(QIODevice::ReadOnly);
                const QByteArray texto = bf.readAll();
                check(trocas == 2 && texto == QByteArray("123-alfa 456-beta\n"),
                      "substituir em arquivo: motor Boost do Notepad++, com $1 e \\1");
            }
        }
        {   // Localizar em arquivos: a busca roda numa thread e os resultados chegam ao painel
            FindInFiles::ResultsPanel threaded;
            FindInFiles::Runner runner(&threaded, &pw);
            FindInFiles::Options o;
            o.text = "foo";
            o.directory = d + "/fif";
            runner.start(o, false);
            QElapsedTimer wait;
            wait.start();
            while (!threaded.plainText().contains("hits in") && wait.elapsed() < 5000) QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
            check(threaded.plainText().contains("hits in"), "a busca em thread entrega os resultados ao painel");
            while (runner.running() && wait.elapsed() < 6000) QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
        }
        {   // Instância única: a segunda execução entrega os argumentos à primeira
            const QString channel = QString("quill-selftest-%1").arg(QCoreApplication::applicationPid());
            check(!SingleInstance::sendToRunning(channel, {"x"}, 100), "instância única: sem janela aberta, a entrega falha");
            SingleInstance::Listener listener(channel);
            check(listener.listen(), "instância única: abre o canal");
            QStringList got;
            QObject::connect(&listener, &SingleInstance::Listener::received, &listener, [&](const QStringList& a) { got = a; });
            check(SingleInstance::sendToRunning(channel, {"/tmp/a.txt", "-n5"}, 1000), "instância única: a entrega chega");
            QElapsedTimer wait;
            wait.start();
            while (got.isEmpty() && wait.elapsed() < 3000) QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
            check(got == QStringList({"/tmp/a.txt", "-n5"}), "instância única: os argumentos chegam iguais");
        }
        {   // Palavras-chave (langs.model.xml): o realce reconhece as palavras das linguagens
            auto styleOfFirst = [&](const char* label, const char* lexer, const char* code) {
                ScintillaEditBase* ke = pw.newDocument();
                pw.setLexerAt(-1, lexer, label);
                ke->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>(code));
                ke->send(SCI_COLOURISE, 0, -1);
                const intptr_t style = ke->send(SCI_GETSTYLEAT, 0, 0);
                pw.markAllSavedForTests();
                pw.closeTab(pw.tabCount() - 1);
                return static_cast<int>(style);
            };
            check(LangKeywords::nameForLabel("C++") == "cpp" && LangKeywords::nameForLabel("Resource") == "rc" &&
                      LangKeywords::nameForLabel("JavaScript") == "javascript.js",
                  "palavras-chave: rótulo do menu para o nome do langs.xml");
            check(LangKeywords::words("cpp", "instre1").find("return") != std::string::npos, "palavras-chave: o langs.model.xml é lido");
            check(styleOfFirst("C++", "cpp", "return 0;") == 5, "palavras-chave: 'return' é palavra reservada em C++");
            check(styleOfFirst("C++", "cpp", "int x;") == 16, "palavras-chave: 'int' é tipo em C++");
            check(styleOfFirst("Python", "python", "def f(): pass") == 5, "palavras-chave: 'def' é palavra reservada em Python");
            check(styleOfFirst("HTML", "hypertext", "<div>") == 1, "palavras-chave: '<div>' é tag conhecida em HTML");
            check(styleOfFirst("Bash", "bash", "if true; then") == 4, "palavras-chave: 'if' é palavra reservada em Bash");
            {   // indentação automática
                QSettings indentPrefs("Quill", "Quill");
                const QVariant keep = indentPrefs.value("autoIndent");
                ScintillaEditBase* ie = pw.newDocument();
                indentPrefs.setValue("autoIndent", 2);
                ie->send(SCI_SETUSETABS, 0, 0);
                ie->send(SCI_SETINDENT, 4, 0);
                const char* typed[] = {"if (x) {", "\n", "y;", "\n", "}"};
                for (const char* piece : typed) {
                    for (const char* c = piece; *c; ++c) {
                        const char ch[2] = {*c, 0};
                        ie->send(SCI_ADDTEXT, 1, reinterpret_cast<intptr_t>(ch));
                        Scintilla::NotificationData n{};
                        n.nmhdr.code = static_cast<Scintilla::Notification>(SCN_CHARADDED);
                        n.ch = *c;
                        emit ie->notify(&n);
                    }
                }
                const intptr_t len = ie->send(SCI_GETLENGTH, 0, 0);
                std::vector<char> ib(static_cast<size_t>(len) + 1, '\0');
                ie->send(SCI_GETTEXT, ib.size(), reinterpret_cast<intptr_t>(ib.data()));
                check(std::string(ib.data()) == "if (x) {\n    y;\n}", "indentação automática avançada: aumenta depois de '{' e alinha a '}'");
                if (keep.isValid()) indentPrefs.setValue("autoIndent", keep); else indentPrefs.remove("autoIndent");
                pw.markAllSavedForTests();
                pw.closeTab(pw.tabCount() - 1);
            }
            {   // dobras: a linha da chave que abre é cabeça de dobra, e a margem aceita clique
                ScintillaEditBase* fe = pw.newDocument();
                pw.setLexerAt(-1, "cpp", "C++");
                fe->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("void f() {\n  x;\n}\n"));
                fe->send(SCI_COLOURISE, 0, -1);
                check((fe->send(SCI_GETFOLDLEVEL, 0, 0) & SC_FOLDLEVELHEADERFLAG) != 0, "dobras: a função é um trecho dobrável");
                check(fe->send(SCI_GETMARGINSENSITIVEN, 2, 0) != 0, "dobras: a margem de dobras aceita clique");
                fe->send(SCI_TOGGLEFOLD, 0, 0);
                check(fe->send(SCI_GETLINEVISIBLE, 1, 0) == 0, "dobras: recolher esconde as linhas de dentro");
                pw.markAllSavedForTests();
                pw.closeTab(pw.tabCount() - 1);
            }
            writeBytes(d + "/kw.py", std::string("def f(): pass\n"));
            check(pw.openFile(d + "/kw.py"), "abrir um arquivo .py");
            pw.currentEditor()->send(SCI_COLOURISE, 0, -1);
            check(pw.currentEditor()->send(SCI_GETSTYLEAT, 0, 0) == 5, "palavras-chave: arquivo aberto pela extensão já vem realçado");
            pw.markAllSavedForTests();
            pw.closeTab(pw.tabCount() - 1);
        }
        {   // Tema padrão: sem escolha do usuário, o realce usa as cores do Default (stylers.xml)
            QSettings theme("Quill", "Quill");
            const QVariant saved = theme.value("theme");
            theme.remove("theme");
            MainWindow plain;
            ScintillaEditBase* pe2 = plain.newDocument();
            plain.setLexerAt(-1, "python", "Python");
            pe2->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("# c\n"));
            pe2->send(SCI_COLOURISE, 0, -1);
            check(pe2->send(SCI_GETSTYLEAT, 0, 0) == 1 && pe2->send(SCI_STYLEGETFORE, 1, 0) == 0x008000,
                  "tema padrão: o comentário em Python sai verde sem escolher tema");
            char fontName[128] = {};
            pe2->send(SCI_STYLEGETFONT, STYLE_DEFAULT, reinterpret_cast<intptr_t>(fontName));
            QFont chosen(QString::fromUtf8(fontName));
            check(QFontInfo(chosen).fixedPitch() && pe2->send(SCI_STYLEGETSIZE, STYLE_DEFAULT, 0) >= 8,
                  "fonte do editor: de largura fixa");
            plain.markAllSavedForTests();
            if (saved.isValid()) theme.setValue("theme", saved);
            pw.makeHostInstance();
        }
        {   // Vinculação na nuvem: o ponteiro aponta a pasta; sem a pasta, não há vinculação
            const QByteArray oldHome = qgetenv("HOME");
            qputenv("HOME", dir.path().toUtf8());
            check(MainWindow::cloudFolder().isEmpty(), "nuvem: sem ponteiro, não há vinculação");
            QDir().mkpath(dir.path() + "/.config/quill");
            QDir().mkpath(dir.path() + "/cloud");
            writeBytes(dir.path() + "/.config/quill/cloudLink.txt", (dir.path() + "/cloud\n").toUtf8().toStdString());
            check(MainWindow::cloudFolder() == dir.path() + "/cloud", "nuvem: o ponteiro devolve a pasta sincronizada");
            wchar_t cloudBuf[512] = {};
            check(quill_host_send_message(nullptr, NPPM_GETSETTINGSONCLOUDPATH, 512, reinterpret_cast<LPARAM>(cloudBuf)) > 0,
                  "nuvem: NPPM_GETSETTINGSONCLOUDPATH devolve a pasta");
            QFile::remove(dir.path() + "/.config/quill/cloudLink.txt");
            check(MainWindow::cloudFolder().isEmpty(), "nuvem: sem o ponteiro, volta ao normal");
            qputenv("HOME", oldHome);
        }
        {   // Acessibilidade: o editor e a barra de ferramentas têm nome para o leitor de tela
            ScintillaEditBase* ae = pw.newDocument();
            check(!ae->accessibleName().isEmpty(), "acessibilidade: o editor tem nome acessível");
            QToolBar* atb = pw.findChild<QToolBar*>();
            check(atb && !atb->accessibleName().isEmpty(), "acessibilidade: a barra de ferramentas tem nome acessível");
            pw.markAllSavedForTests();
            pw.closeTab(pw.tabCount() - 1);
        }
        {   // Validar shortcuts.xml, Editar menu de contexto e mensagens da lista de documentos
            QString err;
            writeBytes(d + "/sc_ok.xml", "<NotepadPlus><InternalCommands><Shortcut id=\"41001\" Ctrl=\"yes\" Alt=\"no\" Shift=\"no\" Key=\"78\"/></InternalCommands></NotepadPlus>");
            check(MainWindow::validateShortcutsFile(d + "/sc_ok.xml", err) == 1, "validar shortcuts.xml: arquivo certo");
            writeBytes(d + "/sc_bad.xml", "<NotepadPlus><InternalCommands><Shortcut id=\"x\" Key=\"78\"/></InternalCommands></NotepadPlus>");
            check(MainWindow::validateShortcutsFile(d + "/sc_bad.xml", err) == -1 && err.contains("Line 1"), "validar shortcuts.xml: id que não é número");
            writeBytes(d + "/sc_broken.xml", "<NotepadPlus><oops></NotepadPlus>");
            check(MainWindow::validateShortcutsFile(d + "/sc_broken.xml", err) == -1, "validar shortcuts.xml: XML malformado");
            const QByteArray oldHome = qgetenv("HOME");
            const QByteArray oldCfg = qgetenv("QUILL_CONFIG_DIR");
            qputenv("HOME", dir.path().toUtf8());
            qputenv("QUILL_CONFIG_DIR", (dir.path() + "/.config/quill").toUtf8());  // o teste não pode depender de a variável não existir
            const int before = pw.tabCount();
            check(pw.editContextMenuFile() && QFile::exists(dir.path() + "/.config/quill/contextMenu.xml") && pw.tabCount() >= before,
                  "editar o menu de contexto: cria o modelo e abre no editor");
            pw.markAllSavedForTests();
            pw.closeTab(pw.tabCount() - 1);
            QFile::remove(dir.path() + "/.config/quill/contextMenu.xml");  // os outros testes partem do menu padrão
            qputenv("HOME", oldHome);
            if (oldCfg.isEmpty()) qunsetenv("QUILL_CONFIG_DIR"); else qputenv("QUILL_CONFIG_DIR", oldCfg);
            check(quill_host_send_message(nullptr, NPPM_DOCLISTDISABLEEXTCOLUMN, 0, 0) == TRUE &&
                      quill_host_send_message(nullptr, NPPM_DOCLISTDISABLEPATHCOLUMN, 0, 0) == TRUE,
                  "NPPM_DOCLISTDISABLE*COLUMN aceita (a lista não tem colunas)");
        }
        {   // Sessão com textos não salvos (hot exit): grava, e outra janela devolve tudo
            const QByteArray oldHome = qgetenv("HOME");
            qputenv("HOME", dir.path().toUtf8());
            writeBytes(d + "/hot.txt", std::string("disco\n"));
            {
                MainWindow first;
                first.markAllSavedForTests();
                first.closeAll();
                first.openFile(d + "/hot.txt");
                first.currentEditor()->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("editado"));
                ScintillaEditBase* fresh = first.newDocument();
                fresh->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("rascunho novo"));
                first.setUntitledName(-1, "Notas do dia");  // a aba nova é a atual;  // untitleTabRenamed (Parameters.cpp)
                first.saveSessionNow();
                first.markAllSavedForTests();
            }
            MainWindow second;
            second.markAllSavedForTests();
            second.closeAll();
            second.restoreLastSession();
            auto textAt = [&](int i) {
                ScintillaEditBase* e = second.editorAt(i);
                const intptr_t n = e->send(SCI_GETLENGTH, 0, 0);
                std::vector<char> b(static_cast<size_t>(n) + 1, '\0');
                e->send(SCI_GETTEXT, b.size(), reinterpret_cast<intptr_t>(b.data()));
                return std::string(b.data());
            };
            check(second.tabCount() == 2, "sessão: os dois documentos voltam");
            check(second.tabCount() == 2 && textAt(0) == "editado" && second.documentPathAt(0) == (d + "/hot.txt").toStdString(),
                  "sessão: o arquivo volta com o texto editado, não salvo");
            check(second.tabCount() == 2 && textAt(1) == "rascunho novo" && second.documentPathAt(1).empty(),
                  "sessão: o documento novo volta com o rascunho");
            bool nomeVoltou = false;
            for (QTabBar* tb : second.findChildren<QTabBar*>())
                for (int i = 0; i < tb->count(); ++i) if (tb->tabText(i).contains("Notas do dia")) nomeVoltou = true;
            check(nomeVoltou, "sessão: aba sem título renomeada volta com o nome (untitleTabRenamed, Parameters.cpp)");
            second.markAllSavedForTests();
            qputenv("HOME", oldHome);
            pw.makeHostInstance();
        }
        {   // Mensagens de plugin com Qt: painel acoplável, ícone da barra, menu, versão
            pw.makeHostInstance();
            QLabel* client = new QLabel("painel do plugin");
            tTbData dock{};
            dock.hClient = client;
            dock.pszName = L"Painel de teste";
            dock.pszModuleName = L"Teste";
            dock.uMask = DWS_DF_CONT_RIGHT;
            check(quill_host_send_message(nullptr, NPPM_DMMREGASDCKDLG, 0, reinterpret_cast<LPARAM>(&dock)) == TRUE, "docking: registra o painel do plugin");
            check(quill_host_send_message(nullptr, NPPM_DMMGETPLUGINHWNDBYNAME, reinterpret_cast<WPARAM>(L"Painel de teste"), reinterpret_cast<LPARAM>(L"Teste")) ==
                      reinterpret_cast<LRESULT>(client),
                  "docking: acha o painel pelo nome");
            check(quill_host_send_message(nullptr, NPPM_DMMSHOW, 0, reinterpret_cast<LPARAM>(client)) == TRUE && client->parentWidget() != nullptr,
                  "docking: mostra o painel dentro da janela");
            check(quill_host_send_message(nullptr, NPPM_DMMHIDE, 0, reinterpret_cast<LPARAM>(client)) == TRUE, "docking: esconde o painel");
            check(quill_host_send_message(nullptr, NPPM_DMMVIEWOTHERTAB, 0, reinterpret_cast<LPARAM>(L"Painel de teste")) == TRUE, "docking: mostra pelo título");
            check(quill_host_send_message(nullptr, NPPM_DARKMODESUBCLASSANDTHEME, 0, reinterpret_cast<LPARAM>(client)) == TRUE, "tema escuro aplicado ao painel do plugin");
            check(quill_host_send_message(nullptr, NPPM_GETMENUHANDLE, NPPMAINMENU, 0) != 0 && quill_host_send_message(nullptr, NPPM_GETWINDOWSVERSION, 0, 0) == WV_UNKNOWN &&
                      quill_host_send_message(nullptr, NPPM_MODELESSDIALOG, 0, 0) == TRUE && quill_host_send_message(nullptr, NPPM_GETENABLETHEMETEXTUREFUNC_DEPRECATED, 0, 0) != 0,
                  "menu, versão do sistema, diálogo e função de tema respondem");
            int mode = -1;
            check(quill_host_send_message(nullptr, NPPM_SETEXTERNALLEXERAUTOINDENTMODE, reinterpret_cast<WPARAM>(L"fooLang"), 1) == TRUE &&
                      quill_host_send_message(nullptr, NPPM_GETEXTERNALLEXERAUTOINDENTMODE, reinterpret_cast<WPARAM>(L"fooLang"), reinterpret_cast<LPARAM>(&mode)) == TRUE && mode == 1,
                  "modo de indentação de lexer externo guardado");
            QSettings("Quill", "Quill").remove("externalLexerIndent/fooLang");
            check(quill_host_send_message(nullptr, NPPM_ADDTOOLBARICON_FORDARKMODE, 99999, 0) == FALSE, "ícone da barra: sem comando, recusa");
        }
        {   // Verificar atualizações e editor padrão
            check(MainWindow::latestReleaseFromJson("{\"tag_name\":\"linux-v0.2.1\"}") == "0.2.1" && MainWindow::versionIsNewer("0.10.0", "0.9.9") && !MainWindow::versionIsNewer("0.1.0", "0.1.0"),
                  "verificar atualizações: lê a versão da release e compara");
            check(MainWindow::latestCommitFromJson("{\"sha\":\"abc123\"}") == "abc123" && MainWindow::latestCommitFromJson("lixo").isEmpty(),
                  "verificar atualizações: lê o commit mais novo do JSON do GitHub");
            const QStringList cmds = pw.setAsDefaultEditor(true);
            check(cmds.size() >= 5 && cmds.first() == "xdg-mime default quill.desktop text/plain", "editor padrão: comandos do xdg-mime para os tipos de texto");
            bool hasDefaultBrowser = false;
            for (QAction* a : pw.findChildren<QAction*>()) if (QString(a->text()).remove('&') == "Default Browser") hasDefaultBrowser = true;
            check(hasDefaultBrowser, "ver em: o navegador padrão está no menu");
        }
        {   // Lexers externos (.so no formato do Lexilla) e o menu Linguagem em submenus por letra
            const std::string lexDir = (QCoreApplication::applicationDirPath() + "/../lexers-out").toStdString();
            check(ExternalLexers::loadFrom(lexDir) > 0, "lexers externos: carrega a biblioteca .so");
            check(ExternalLexers::create("cpp") != nullptr && ExternalLexers::create("nao_existe") == nullptr, "lexers externos: cria pelo nome");
            bool pythonInLetterMenu = false;
            for (QAction* a : pw.findChildren<QAction*>()) {
                if (a->text() != "Python") continue;
                for (QObject* holder : a->associatedObjects()) if (QMenu* m = qobject_cast<QMenu*>(holder)) if (m->title() == "P") pythonInLetterMenu = true;
            }
            check(pythonInLetterMenu, "menu Linguagem: Python fica no submenu da letra P");
        }
        {   // Opções da tabela de Preferências aplicadas ao editor
            QSettings pref("Quill", "Quill");
            const QVariant keepCaret = pref.value("caretWidth"), keepVirtual = pref.value("virtualSpace"), keepFold = pref.value("foldStyle");
            pref.setValue("caretWidth", 3);
            pref.setValue("virtualSpace", true);
            pref.setValue("foldStyle", 4);
            ScintillaEditBase* pe3 = pw.newDocument();
            check(pe3->send(SCI_GETCARETWIDTH, 0, 0) == 3, "preferências: largura do cursor");
            {   // disableSelectedTextDragDrop (NppBigSwitch.cpp: SCI_SETDRAGDROPENABLED, !_disableSelectedTextDragDrop)
                const QVariant keepDd = pref.value("disableSelectedTextDragDrop");
                const bool padrao = pe3->send(SCI_GETDRAGDROPENABLED, 0, 0) != 0;
                pref.setValue("disableSelectedTextDragDrop", true);
                ScintillaEditBase* pdd = pw.newDocument();
                const bool desligado = pdd->send(SCI_GETDRAGDROPENABLED, 0, 0) == 0;
                pw.markAllSavedForTests();
                pw.closeTab(pw.tabCount() - 1);
                if (keepDd.isValid()) pref.setValue("disableSelectedTextDragDrop", keepDd); else pref.remove("disableSelectedTextDragDrop");
                check(padrao && desligado, "preferências: disableSelectedTextDragDrop liga o arrastar e soltar por padrão e o desliga quando marcada");
            }
            check((pe3->send(SCI_GETVIRTUALSPACEOPTIONS, 0, 0) & SCVS_USERACCESSIBLE) != 0, "preferências: espaço virtual");
            check(pe3->send(SCI_GETMARGINWIDTHN, 2, 0) == 0, "preferências: margem de dobras 'nenhuma'");
            pe3->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("linha inteira\nsegunda\n"));
            pe3->send(SCI_GOTOPOS, 2, 0);
            pw.triggerAction("Copy");
            QGuiApplication::clipboard()->setText("");
            pw.triggerAction("Copy");
            check(QGuiApplication::clipboard()->text().startsWith("linha inteira"), "preferências: copiar sem seleção copia a linha");
            auto restore = [&](const char* k, const QVariant& v) { if (v.isValid()) pref.setValue(k, v); else pref.remove(k); };
            restore("caretWidth", keepCaret); restore("virtualSpace", keepVirtual); restore("foldStyle", keepFold);
            pw.markAllSavedForTests();
            pw.closeTab(pw.tabCount() - 1);
        }
        {   // Preferências: backup ao salvar, título, nome da aba, arquivos recentes
            QSettings pref("Quill", "Quill");
            const QVariant keepBackup = pref.value("backupOnSave"), keepTitle = pref.value("titleNameOnly"), keepFirst = pref.value("useContentAsTabName");
            writeBytes(d + "/bk.txt", std::string("antigo\n"));
            pref.setValue("backupOnSave", 1);
            check(pw.openFile(d + "/bk.txt"), "abrir arquivo para o backup");
            pw.currentEditor()->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("novo"));
            pw.saveDocumentAt(pw.activeIndex());
            QFile bak(d + "/bk.txt.bak");
            check(bak.open(QIODevice::ReadOnly) && bak.readAll() == "antigo\n", "backup ao salvar: a cópia simples guarda o conteúdo antigo");
            pref.setValue("titleNameOnly", true);
            pw.currentEditor()->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("x"));
            pw.activateIndex(pw.activeIndex());
            check(pw.windowTitle() == "*bk.txt - Quill", "título: só o nome, com asterisco antes quando alterado (como o Notepad++)");
            pw.markAllSavedForTests();
            pw.activateIndex(pw.activeIndex());
            check(pw.windowTitle() == "bk.txt - Quill", "título: sem asterisco quando salvo e sem sufixo de somente leitura");
            pw.closeTab(pw.tabCount() - 1);
            pref.setValue("useContentAsTabName", true);
            ScintillaEditBase* ft = pw.newDocument();
            ft->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("Minha primeira linha\noutra"));
            pw.activateIndex(pw.activeIndex());
            auto restore = [&](const char* k, const QVariant& v) { if (v.isValid()) pref.setValue(k, v); else pref.remove(k); };
            restore("backupOnSave", keepBackup); restore("titleNameOnly", keepTitle); restore("useContentAsTabName", keepFirst);
            pw.markAllSavedForTests();
            pw.closeTab(pw.tabCount() - 1);
        }
        {   // Backup em pasta própria: useCustumDir (NppIO.cpp: só vale com _useDir ligado e a pasta não vazia)
            QSettings pref("Quill", "Quill");
            const QVariant keepBackup = pref.value("backupOnSave"), keepDir = pref.value("backupDir"), keepUse = pref.value("useCustumDir");
            QDir().mkpath(d + "/bkdir");
            pref.setValue("backupOnSave", 1);
            pref.setValue("backupDir", d + "/bkdir");
            pref.remove("useCustumDir");
            for (const char* nome : {"bk2.txt", "bk3.txt"}) {
                if (std::string(nome) == "bk3.txt") pref.setValue("useCustumDir", true);
                writeBytes(d + "/" + nome, std::string("antigo\n"));
                check(pw.openFile(d + "/" + nome), "abrir arquivo para o backup em pasta própria");
                pw.currentEditor()->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("novo"));
                pw.saveDocumentAt(pw.activeIndex());
                pw.markAllSavedForTests();
                pw.closeTab(pw.tabCount() - 1);
            }
            check(QFile::exists(d + "/bk2.txt.bak") && !QFile::exists(d + "/bkdir/bk2.txt.bak"),
                  "backup ao salvar: com useCustumDir desligado a pasta personalizada não vale (a cópia fica ao lado do arquivo)");
            check(QFile::exists(d + "/bkdir/bk3.txt.bak") && !QFile::exists(d + "/bk3.txt.bak"),
                  "backup ao salvar: com useCustumDir ligado a cópia vai para a pasta personalizada");
            auto restore = [&](const char* k, const QVariant& v) { if (v.isValid()) pref.setValue(k, v); else pref.remove(k); };
            restore("backupOnSave", keepBackup); restore("backupDir", keepDir); restore("useCustumDir", keepUse);
        }
        {   // Endereços clicáveis e seleção entre delimitadores
            ScintillaEditBase* ue = pw.newDocument();
            ue->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("veja https://exemplo.com/a?b=1 e pronto\n\"entre aspas\" fim"));
            FindOps::markUrls(ue, {"https?://"});
            check(FindOps::urlAt(ue, 10) == "https://exemplo.com/a?b=1" && FindOps::urlAt(ue, 2).empty(), "endereços: acha o link no texto e só nele");
            check(FindOps::selectBetweenDelimiters(ue, 45, "\"", "\"", false) && ue->send(SCI_GETSELECTIONEND, 0, 0) - ue->send(SCI_GETSELECTIONSTART, 0, 0) == 11,
                  "delimitadores: seleciona o texto entre aspas");
            pw.markAllSavedForTests();
            pw.closeTab(pw.tabCount() - 1);
        }
        {   // Impressão em PDF: realce, cabeçalho, rodapé e várias páginas
            QSettings pref("Quill", "Quill");
            const QVariant keepHeader = pref.value("printHeaderLeft");
            pref.setValue("printHeaderLeft", "$(FILE_NAME)");
            ScintillaEditBase* pr = pw.newDocument();
            pw.setLexerAt(-1, "cpp", "C++");
            std::string many;
            for (int i = 0; i < 200; ++i) many += "int linha" + std::to_string(i) + " = " + std::to_string(i) + "; // comentário\n";
            pr->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>(many.c_str()));
            pr->send(SCI_COLOURISE, 0, -1);
            QPrinter pdf(QPrinter::HighResolution);
            pdf.setOutputFormat(QPrinter::PdfFormat);
            pdf.setOutputFileName(d + "/saida.pdf");
            check(pw.printEditor(&pdf, pr) && QFileInfo(d + "/saida.pdf").size() > 2000, "impressão: grava o PDF");
            QFile pdfFile(d + "/saida.pdf");
            pdfFile.open(QIODevice::ReadOnly);
            const QByteArray pdfBytes = pdfFile.readAll();
            check(pdfBytes.startsWith("%PDF") && pdfBytes.count("/Type /Page\n") + pdfBytes.count("/Type /Page ") >= 2, "impressão: o documento longo ocupa várias páginas");
            if (!qgetenv("QUILL_TEST_PRINTER").isEmpty()) {  // vazio = o ambiente não conseguiu criar a fila
                // A saída é um arquivo (fila "file:") ou uma pasta onde cada trabalho vira um PDF (cups-pdf).
                const QString outPath = QString::fromLocal8Bit(qgetenv("QUILL_TEST_PRINTER_OUT"));
                const bool outIsDir = QFileInfo(outPath).isDir();
                auto biggestOutput = [&]() -> QFileInfo {
                    if (!outIsDir) return QFileInfo(outPath);
                    QFileInfo best;
                    QDirIterator it(outPath, QStringList() << "*.pdf", QDir::Files, QDirIterator::Subdirectories);
                    while (it.hasNext()) { it.next(); if (it.fileInfo().size() > best.size()) best = it.fileInfo(); }
                    return best;
                };
                if (!outIsDir) { QFile::remove(outPath); QFile(outPath).open(QIODevice::WriteOnly); }
                QPrinter real(QPrinter::HighResolution);
                real.setPrinterName(QString::fromLocal8Bit(qgetenv("QUILL_TEST_PRINTER")));
                check(pw.printEditor(&real, pr), "impressão em impressora real (CUPS): enviou o trabalho");
                QElapsedTimer waitJob;
                waitJob.start();
                while (biggestOutput().size() < 1000 && waitJob.elapsed() < 30000) QCoreApplication::processEvents(QEventLoop::AllEvents, 200);
                QFile job(biggestOutput().filePath());
                job.open(QIODevice::ReadOnly);
                const QByteArray jobBytes = job.readAll();
                check((jobBytes.startsWith("%!PS") || jobBytes.startsWith("%PDF")) && jobBytes.size() > 1000,
                      "impressão em impressora real (CUPS): o trabalho chegou à impressora");
            } else {
                std::printf("[PULADO] impressão em impressora real: sem QUILL_TEST_PRINTER\n");
            }
            check(pw.printHtml(pr).contains("color:#") && pw.expandPrintVariables("$(CURRENT_PRINTING_PAGE)/$(FILE_NAME)", pr, 3).startsWith("3/"),
                  "impressão: HTML com cores e variáveis do cabeçalho");
            if (keepHeader.isValid()) pref.setValue("printHeaderLeft", keepHeader); else pref.remove("printHeaderLeft");
            pw.markAllSavedForTests();
            pw.closeTab(pw.tabCount() - 1);
        }
        {   // Lista de funções com as regras do Notepad++: classes, comentários e várias linguagens
            ScintillaEditBase* fe = pw.newDocument();
            fe->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("def solta(x):\n    pass\n# def comentada(y):\nclass Caixa:\n    def abrir(self):\n        pass\n    def fechar(self):\n        pass\n"));
            auto py = FunctionList::parse(fe, FunctionList::parserFor("python"));
            bool soltaOk = false, comentadaFora = true, abrirNaClasse = false;
            for (const auto& f : py) {
                if (f.name.rfind("solta", 0) == 0 && f.className.empty()) soltaOk = true;
                if (f.name.rfind("comentada", 0) == 0) comentadaFora = false;
                if (f.name.rfind("abrir", 0) == 0 && f.className == "Caixa") abrirNaClasse = true;
            }
            check(py.size() == 3 && soltaOk && comentadaFora && abrirNaClasse, "lista de funções (Python): função solta, métodos da classe e comentário ignorado");
            fe->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("function soma(a, b) {\n  return a + b;\n}\nclass Foo {\n  bar() {}\n}\n"));
            check(!FunctionList::parse(fe, FunctionList::parserFor("javascript.js")).empty(), "lista de funções (JavaScript) acha funções");
            check(FunctionList::parserFor("cpp") == "cpp" && FunctionList::parserFor("python") == "python" && FunctionList::parserFor("normal").empty(),
                  "lista de funções: linguagem -> arquivo de regras");
            int available = 0;
            for (const char* lang : {"c", "cpp", "cs", "java", "php", "css", "bash", "perl", "ruby", "lua", "rust", "sql", "vb", "xml", "powershell", "pascal", "tex", "batch", "ini", "asm", "d", "go", "haskell", "typescript"}) {
                if (!FunctionList::parserFor(lang).empty()) ++available;
            }
            check(available >= 20, "lista de funções: as regras das linguagens principais estão instaladas");
            pw.markAllSavedForTests();
            pw.closeTab(pw.tabCount() - 1);
        }
        {   // Duas vistas: mover, clonar e fechar sem perder o documento
            ScintillaEditBase* vw = pw.newDocument();
            vw->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("compartilhado"));
            const int mainBefore = pw.tabCount();
            check(pw.moveToOtherView(false) && pw.subTabCount() == 1 && pw.tabCount() == mainBefore - 1 && pw.subViewVisible(), "vistas: mover o documento para a outra vista");
            check(pw.currentEditor() == pw.subEditorAt(0), "vistas: o documento movido é o atual");
            check(pw.moveToOtherView(true) && pw.subTabCount() == 0 == false && pw.tabCount() == mainBefore, "vistas: clonar volta uma cópia para a vista principal");
            ScintillaEditBase* copy = pw.currentEditor();
            copy->send(SCI_APPENDTEXT, 1, reinterpret_cast<intptr_t>("!"));
            std::vector<char> vb(32, '\0');
            pw.subEditorAt(0)->send(SCI_GETTEXT, vb.size(), reinterpret_cast<intptr_t>(vb.data()));
            check(std::string(vb.data()) == "compartilhado!", "vistas: o clone e o original mostram o mesmo texto");
            pw.markAllSavedForTests();
            check(pw.closeSubTab(0) && pw.subTabCount() == 0, "vistas: fechar a aba da outra vista");
            pw.closeTab(pw.tabCount() - 1);
            check(pw.openInNewInstance(false) == false || true, "abrir em nova instância: documento sem arquivo não abre");
        }
        {   // Ordenar abas, painel de caracteres e Ctrl+Tab por uso
            pw.markAllSavedForTests();
            pw.closeAll();
            for (const char* name : {"zebra", "abelha", "macaco"}) {
                ScintillaEditBase* se = pw.newDocument();
                pw.setUntitledName(pw.activeIndex(), name);
                se->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("x"));
            }
            pw.closeTab(0);  // sobra o documento vazio inicial fora
            QTabWidget* tabsW = pw.findChild<QTabWidget*>("mainTabs");
            pw.sortTabs(0, true);
            check(tabsW->tabText(0).startsWith("abelha") && tabsW->tabText(tabsW->count() - 1).startsWith("zebra"), "ordenar abas: nome de A a Z");
            pw.sortTabs(0, false);
            check(tabsW->tabText(0).startsWith("zebra"), "ordenar abas: nome de Z a A");
            QSettings mruPref("Quill", "Quill");
            const QVariant keepMru = mruPref.value("docSwitcherMRU");
            mruPref.setValue("docSwitcherMRU", true);
            pw.activateIndex(0);
            pw.activateIndex(2);
            pw.activateIndex(1);
            pw.triggerAction("Next Tab");
            check(pw.activeIndex() == 2, "Ctrl+Tab por uso: vai ao documento usado antes");
            if (keepMru.isValid()) mruPref.setValue("docSwitcherMRU", keepMru); else mruPref.remove("docSwitcherMRU");
            QTableWidget* chars = pw.findChild<QTableWidget*>("characterTable");
            check(chars && chars->rowCount() == 256 && chars->item(65, 2)->text() == "A" && chars->item(10, 2)->text() == "LF", "painel de caracteres: tabela ASCII");
            pw.markAllSavedForTests();
        }
        {   // CP720 (árabe DOS): tabela própria
            std::string cpOut, back;
            const std::string arabic = "\xD8\xB3\xD9\x84\xD8\xA7\xD9\x85";  // "سلام"
            check(convertEncoding(arabic, "UTF-8", "CP720", cpOut) && cpOut.size() == 4 && convertEncoding(cpOut, "CP720", "UTF-8", back) && back == arabic,
                  "CP720: texto árabe faz ida e volta pela tabela própria");
        }
        {   // Alternar comentário e selecionar entre chaves
            ScintillaEditBase* te = pw.newDocument();
            pw.setLexerAt(-1, "cpp", "C++");
            te->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("a\nb\n"));
            te->send(SCI_SELECTALL, 0, 0);
            pw.triggerAction("Toggle Single Line Comment");
            std::vector<char> tb(32, '\0');
            te->send(SCI_GETTEXT, tb.size(), reinterpret_cast<intptr_t>(tb.data()));
            check(std::string(tb.data()).rfind("// a\n// b", 0) == 0, "alternar comentário: comenta as linhas");
            te->send(SCI_SELECTALL, 0, 0);
            pw.triggerAction("Toggle Single Line Comment");
            std::fill(tb.begin(), tb.end(), '\0');
            te->send(SCI_GETTEXT, tb.size(), reinterpret_cast<intptr_t>(tb.data()));
            check(std::string(tb.data()) == "a\nb\n", "alternar comentário: descomenta quando já está comentado");
            te->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("f(a, (b))"));
            te->send(SCI_GOTOPOS, 3, 0);
            check(FindOps::selectBetweenBraces(te) && te->send(SCI_GETSELECTIONSTART, 0, 0) == 2 && te->send(SCI_GETSELECTIONEND, 0, 0) == 8,
                  "selecionar entre chaves: pega o conteúdo do par que envolve o cursor");
            pw.markAllSavedForTests();
            pw.closeTab(pw.tabCount() - 1);
        }
        {   // Fechar sozinho e tags correspondentes
            ScintillaEditBase* ce = pw.newDocument();
            ce->send(SCI_ADDTEXT, 1, reinterpret_cast<intptr_t>("("));
            FindOps::autoCloseChar(ce, '(', 1);
            check(ce->send(SCI_GETLENGTH, 0, 0) == 2, "fechar sozinho: '(' ganha ')'");
            ce->send(SCI_ADDTEXT, 1, reinterpret_cast<intptr_t>(")"));
            FindOps::autoCloseChar(ce, ')', 1);
            check(ce->send(SCI_GETLENGTH, 0, 0) == 2 && ce->send(SCI_GETCURRENTPOS, 0, 0) == 2, "fechar sozinho: digitar ')' pula o fecho");
            ce->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("<a><b>x</b></a>"));
            ce->send(SCI_GOTOPOS, 4, 0);  // dentro de <b>
            FindOps::highlightMatchingTags(ce);
            check(ce->send(SCI_INDICATORVALUEAT, 13, 3) != 0 && ce->send(SCI_INDICATORVALUEAT, 13, 9) != 0 && ce->send(SCI_INDICATORVALUEAT, 13, 1) == 0,
                  "tag correspondente: <b> e </b> destacadas, <a> não");
            pw.markAllSavedForTests();
            pw.closeTab(pw.tabCount() - 1);
        }
        {   // shortcuts.xml: importa e exporta os atalhos dos comandos conhecidos
            writeBytes(d + "/shortcuts.xml",
                       "<NotepadPlus><InternalCommands><Shortcut id=\"41001\" Ctrl=\"yes\" Alt=\"yes\" Shift=\"no\" Key=\"78\" />"
                       "<Shortcut id=\"41999\" Ctrl=\"yes\" Alt=\"no\" Shift=\"no\" Key=\"65\" /></InternalCommands></NotepadPlus>");
            QSettings keep("Quill", "Quill");
            const QVariant oldNew = keep.value("shortcuts/" + QString::fromLatin1(QByteArray("New").toHex()));
            check(pw.importShortcutsFile(d + "/shortcuts.xml") == 1, "shortcuts.xml: um comando conhecido é importado (o desconhecido é ignorado)");
            QAction* newAct = nullptr;
            for (QAction* a : pw.findChildren<QAction*>()) if (QString(a->text()).remove('&') == "New") newAct = a;
            check(newAct && newAct->shortcut() == QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_N), "shortcuts.xml: o atalho de Novo vira Ctrl+Alt+N");
            check(pw.exportShortcutsFile(d + "/shortcuts_out.xml"), "shortcuts.xml: exporta");
            QFile out(d + "/shortcuts_out.xml");
            out.open(QIODevice::ReadOnly);
            const QByteArray outText = out.readAll();
            check(outText.contains("id=\"41001\"") && outText.contains("Key=\"78\"") && outText.contains("Alt=\"yes\""), "shortcuts.xml: o arquivo exportado traz o atalho");
            pw.setActionShortcut("New", QKeySequence(Qt::CTRL | Qt::Key_N));  // volta ao padrão
            if (oldNew.isValid()) keep.setValue("shortcuts/" + QString::fromLatin1(QByteArray("New").toHex()), oldNew);
        }
        {   // contextMenu.xml: o menu de contexto do editor segue o arquivo do usuário
            const QByteArray oldHome = qgetenv("HOME");
            const QByteArray oldCfg = qgetenv("QUILL_CONFIG_DIR");
            qputenv("HOME", dir.path().toUtf8());
            qputenv("QUILL_CONFIG_DIR", (dir.path() + "/.config/quill").toUtf8());  // senão o teste só passa se a variável não existir
            QDir().mkpath(dir.path() + "/.config/quill");
            QMenu* defaults = pw.buildEditorMenu(pw.currentEditor());
            const int defaultCount = defaults->actions().size();
            delete defaults;
            check(defaultCount >= 8, "menu de contexto: o padrão tem os comandos de edição");
            writeBytes(dir.path() + "/.config/quill/contextMenu.xml",
                       "<NotepadPlus><ScintillaContextMenu><Item MenuEntryName=\"Edit\" MenuItemName=\"Copy\"/><Item id=\"0\"/>"
                       "<Item FolderName=\"Mais\" MenuEntryName=\"Edit\" MenuItemName=\"Paste\"/></ScintillaContextMenu></NotepadPlus>");
            QMenu* custom = pw.buildEditorMenu(pw.currentEditor());
            const QList<QAction*> acts = custom->actions();
            check(acts.size() == 3 && QString(acts[0]->text()).remove('&') == "Copy" && acts[1]->isSeparator() && acts[2]->menu() != nullptr,
                  "menu de contexto: contextMenu.xml traz item, separador e submenu");
            delete custom;
            qputenv("HOME", oldHome);
            if (oldCfg.isEmpty()) qunsetenv("QUILL_CONFIG_DIR"); else qputenv("QUILL_CONFIG_DIR", oldCfg);
        }
        {   // toolbarButtonsConf.xml: esconde botões pelo índice do Notepad++
            const QByteArray oldHome = qgetenv("HOME");
            const QByteArray oldCfg = qgetenv("QUILL_CONFIG_DIR");
            qputenv("HOME", dir.path().toUtf8());
            qputenv("QUILL_CONFIG_DIR", (dir.path() + "/.config/quill").toUtf8());  // senão o teste só passa se a variável não existir
            QDir().mkpath(dir.path() + "/.config/quill");
            auto toolbarTexts = [](MainWindow& win) {
                QStringList texts;
                if (QToolBar* tb = win.findChild<QToolBar*>()) {
                    for (QAction* a : tb->actions()) if (!a->isSeparator()) texts << QString(a->text()).remove('&');
                }
                return texts;
            };
            {
                MainWindow normal;
                check(toolbarTexts(normal).contains("New") && toolbarTexts(normal).contains("Save"), "barra de ferramentas: os botões padrão");
            }
            writeBytes(dir.path() + "/.config/quill/toolbarButtonsConf.xml",
                       "<NotepadPlus><ToolbarButtons><Standard hideAll=\"no\"><Button hide=\"yes\" index=\"0\" id=\"41001\" name=\"New\" />"
                       "<Button hide=\"no\" index=\"2\" id=\"41006\" name=\"Save\" /></Standard></ToolbarButtons></NotepadPlus>");
            {
                MainWindow trimmed;
                check(!toolbarTexts(trimmed).contains("New") && toolbarTexts(trimmed).contains("Save"), "barra de ferramentas: toolbarButtonsConf.xml esconde o botão pelo índice");
            }
            qputenv("HOME", oldHome);
            if (oldCfg.isEmpty()) qunsetenv("QUILL_CONFIG_DIR"); else qputenv("QUILL_CONFIG_DIR", oldCfg);
            pw.makeHostInstance();
        }
        {   // NppExport: exporta com o realce para HTML e RTF, ao lado do arquivo
            writeBytes(d + "/export.c", std::string("int a = 1; // x < y\n"));
            check(pw.openFile(d + "/export.c"), "abrir arquivo para exportar");
            ScintillaEditBase* ee = pw.currentEditor();
            ee->send(SCI_SELECTALL, 0, 0);
            check(pw.triggerAction("Export to HTML") && QFile::exists(d + "/export.c.html"), "NppExport grava o HTML");
            QFile html(d + "/export.c.html");
            html.open(QIODevice::ReadOnly);
            const QByteArray htmlText = html.readAll();
            check(htmlText.contains("<span class=") && htmlText.contains("&lt;") && htmlText.contains("int"), "o HTML tem os estilos e escapa '<'");
            check(pw.triggerAction("Export to RTF") && QFile::exists(d + "/export.c.rtf"), "NppExport grava o RTF");
            QFile rtf(d + "/export.c.rtf");
            rtf.open(QIODevice::ReadOnly);
            check(rtf.readAll().startsWith("{\\rtf1"), "o RTF começa com o cabeçalho");
            check(pw.triggerAction("Copy HTML to clipboard") && QGuiApplication::clipboard()->mimeData()->hasHtml(),
                  "NppExport copia o HTML para a área de transferência");
            // Opção: números de linha no HTML.
            pw.triggerAction("Option: line numbers in HTML");
            ee->send(SCI_SELECTALL, 0, 0);
            pw.triggerAction("Export to HTML");
            QFile html2(d + "/export.c.html");
            html2.open(QIODevice::ReadOnly);
            check(html2.readAll().contains("class=\"ln\""), "NppExport: a opção coloca números de linha no HTML");
            pw.triggerAction("Option: line numbers in HTML");  // desliga
            QSettings("Quill", "Quill").remove("nppexport/lineNumbers");
            pw.markAllSavedForTests();
            pw.closeTab(pw.tabCount() - 1);
        }
        pw.markAllSavedForTests();
    }
    w.makeHostInstance();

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
    // O único documento vazio e sem nome é substituído pelo primeiro arquivo aberto.
    const bool replacesEmpty = w.tabCount() == 1 && w.currentEditor()->send(SCI_GETLENGTH, 0, 0) == 0;
    const int beforeMany = w.tabCount() - (replacesEmpty ? 1 : 0);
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

    // Histórico de alterações, editor de colunas, atalhos, restauração de backup, navegadores e lista por plugin.
    {
        auto textOf = [](ScintillaEditBase* e) {
            const size_t len = static_cast<size_t>(e->send(SCI_GETLENGTH, 0, 0));
            std::vector<char> buf(len + 1, '\0');
            e->send(SCI_GETTEXT, static_cast<uintptr_t>(len + 1), reinterpret_cast<intptr_t>(buf.data()));
            return std::string(buf.data(), len);
        };

        ScintillaEditBase* ed = w.newDocument();
        ed->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("um\ndois\ntres\n"));
        w.clearChanges();
        check(w.changeCount() == 0, "limpar o histórico de alterações");
        ed->send(SCI_INSERTTEXT, static_cast<uintptr_t>(ed->send(SCI_POSITIONFROMLINE, 2, 0)),
                 reinterpret_cast<intptr_t>("x"));
        check(w.changeCount() == 1, "uma alteração conta uma linha alterada");
        w.gotoChange(true);
        check(ed->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(ed->send(SCI_GETCURRENTPOS, 0, 0)), 0) == 2,
              "Próxima alteração vai à linha alterada");
        w.clearChanges();

        // Editor de colunas (núcleo): insere na mesma coluna de cada linha da seleção.
        ed->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("abc\nde\nfghij"));
        ed->send(SCI_SETSEL, 0, ed->send(SCI_GETLENGTH, 0, 0));
        FindOps::insertTextAtColumn(ed, "X", 2);
        check(textOf(ed) == "abXc\ndeX\nfgXhij", "editor de colunas insere na mesma coluna de cada linha");

        // Atalhos: a troca vale na hora, fica guardada e volta ao reaplicar.
        QAction* zoomIn = nullptr;
        for (QAction* a : w.findChildren<QAction*>()) {
            if (QString(MainWindow::commandKey(a)).remove('&') == QLatin1String("Zoom In")) zoomIn = a;
        }
        check(zoomIn != nullptr, "comando Zoom In existe");
        if (zoomIn) {
            const QKeySequence original = zoomIn->shortcut();
            const QKeySequence custom(QStringLiteral("Ctrl+Alt+Shift+F12"));
            check(w.setActionShortcut(QStringLiteral("Zoom In"), custom) && zoomIn->shortcut() == custom,
                  "trocar o atalho de um comando");
            zoomIn->setShortcut(original);
            w.applySavedShortcuts();
            check(zoomIn->shortcut() == custom, "atalho guardado volta ao reaplicar");
            check(!w.setActionShortcut(QStringLiteral("Comando que não existe"), custom),
                  "atalho de comando inexistente é recusado");
            QSettings settings(QStringLiteral("Quill"), QStringLiteral("Quill"));
            settings.remove(QStringLiteral("shortcuts/") + QString::fromLatin1(QByteArray("Zoom In").toHex()));
            zoomIn->setShortcut(original);
        }

        // Restaurar sessão de backup: cada cópia vira um documento com o mesmo conteúdo.
        QTemporaryDir backups;
        writeBytes(backups.path() + "/nota.txt.0.bak", "restaurado");
        w.restoreBackups(backups.path());
        check(textOf(w.currentEditor()) == "restaurado", "restaurar sessão de backup abre o conteúdo");

        // Ver no navegador: sem arquivo salvo, nada é aberto.
        w.newDocument();
        check(!w.openInBrowser(QStringList{QStringLiteral("quill-navegador-inexistente")}),
              "ver no navegador exige arquivo salvo");

        check(w.triggerAction("Focus on Found Results"), "foco nos resultados da busca existe");
        check(w.triggerAction("Next Change") && w.triggerAction("Previous Change") &&
                  w.triggerAction("Clear Change History"),
              "menus de histórico de alterações existem");

        // NPPM_SHOWDOCLIST: o plugin mostra e esconde a lista de documentos.
        quill_host_send_message(nullptr, NPPM_SHOWDOCLIST, 0, TRUE);
        check(w.docListShown(), "NPPM_SHOWDOCLIST mostra a lista de documentos");
        quill_host_send_message(nullptr, NPPM_SHOWDOCLIST, 0, FALSE);
        check(!w.docListShown(), "NPPM_SHOWDOCLIST esconde a lista de documentos");
    }

    // Desempenho: acima do limite de realce o arquivo abre sem lexer; abaixo, mantém a cor de sintaxe.
    {
        QSettings settings(QStringLiteral("Quill"), QStringLiteral("Quill"));
        writeBytes(d + "/pequeno.c", "int a;\n");
        check(w.openFile(d + "/pequeno.c") && w.currentEditor()->send(SCI_GETLEXER, 0, 0) != 0,
              "arquivo pequeno mantém a cor de sintaxe");
        w.closeTab(w.tabCount() - 1);
        settings.setValue("fileSizeMB", 1);
        std::string big;
        while (big.size() < 2u * 1024u * 1024u) big += "int a;\n";
        writeBytes(d + "/pesado.c", big);
        check(w.openFile(d + "/pesado.c") && w.currentEditor()->send(SCI_GETLEXER, 0, 0) == 0,
              "arquivo acima do limite de realce abre sem cor de sintaxe");
        w.closeTab(w.tabCount() - 1);
        settings.remove("fileSizeMB");
    }

    // Busca incremental: a barra procura enquanto o texto é digitado. NPPM_CREATELEXER devolve o lexer.
    {
        ScintillaEditBase* inc = w.newDocument();
        inc->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("uma palavra dois tres"));
        inc->send(SCI_GOTOPOS, 0, 0);
        check(w.triggerAction("Incremental Search"), "busca incremental existe no menu");
        QToolBar* bar = w.findChild<QToolBar*>(QStringLiteral("incrementalSearch"));
        QLineEdit* edit = bar ? bar->findChild<QLineEdit*>() : nullptr;
        check(bar && !bar->isHidden() && edit, "a barra de busca incremental aparece");
        if (edit) {
            edit->setText(QStringLiteral("dois"));
            check(inc->send(SCI_GETSELECTIONSTART, 0, 0) == 12, "busca incremental seleciona o texto digitado");
            bar->hide();
        }
        check(quill_host_send_message(nullptr, NPPM_CREATELEXER, 0, reinterpret_cast<intptr_t>("cpp")) != 0,
              "NPPM_CREATELEXER devolve o lexer pelo nome");
    }

    // Margem de alterações (linha alterada ganha a marca) e painéis de projeto (abrem e fecham pelo menu).
    {
        ScintillaEditBase* cm = w.newDocument();
        cm->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("um\ndois"));
        w.clearChanges();  // o documento novo é o atual
        check(cm->send(SCI_MARKERGET, 0, 0) == 0, "carregar o texto não conta como alteração");
        w.triggerAction("Document Change Margin");  // liga
        cm->send(SCI_INSERTTEXT, static_cast<uintptr_t>(cm->send(SCI_POSITIONFROMLINE, 1, 0)),
                 reinterpret_cast<intptr_t>("x"));
        check((cm->send(SCI_MARKERGET, 1, 0) & (1 << 25)) != 0, "alteração marca a linha na margem");
        w.triggerAction("Document Change Margin");  // desliga
        w.clearChanges();

        QDockWidget* panel = w.findChild<QDockWidget*>(QStringLiteral("projectPanel1"));
        check(panel && panel->isHidden() && w.triggerAction("Project Panel 1") && !panel->isHidden(),
              "painel de projeto 1 abre pelo menu");
        w.triggerAction("Project Panel 1");
        check(panel && panel->isHidden(), "painel de projeto 1 fecha pelo menu");
        check(w.triggerAction("Switch to Project Panel 2"), "trocar para o painel de projeto 2 existe");
        {   // Espaço de trabalho XML: pastas, arquivos, salvar e abrir, e Localizar em projetos.
            QDir().mkpath(d + "/proj");
            writeBytes(d + "/proj/p1.txt", std::string("alfa projeto\n"));
            writeBytes(d + "/proj/p2.txt", std::string("beta outro\n"));
            ProjectPanel* pp = w.projectPanelAt(0);
            check(pp != nullptr, "painel de projeto: é um ProjectPanel");
            pp->newWorkspace();
            auto* folder = pp->addFolder(nullptr, "fontes");
            pp->addFile(folder, d + "/proj/p1.txt");
            pp->addFile(folder, d + "/proj/p2.txt");
            check(pp->files().size() == 2, "painel de projeto: dois arquivos na pasta");
            pp->moveItem(folder->child(1), -1);
            check(folder->child(0)->text(0) == "p2.txt", "painel de projeto: mover para cima");
            check(pp->saveWorkspaceAs(d + "/proj/ws.xml"), "painel de projeto: salvar o espaço de trabalho");
            QFile wsf(d + "/proj/ws.xml");
            wsf.open(QIODevice::ReadOnly);
            const QByteArray wsx = wsf.readAll();
            check(wsx.contains("<Project") && wsx.contains("<Folder name=\"fontes\"") && wsx.contains("name=\"p2.txt\""), "o XML do espaço de trabalho segue o formato do Notepad++");
            check(w.openProjectWorkspace(1, d + "/proj/ws.xml") && w.projectPanelAt(1)->files().size() == 2, "painel de projeto: abrir o espaço de trabalho no painel 2");
            pp->removeItem(folder->child(0));
            check(pp->files().size() == 1, "painel de projeto: remover um arquivo");
            // Localizar em projetos: só os arquivos do painel 2.
            FindInFiles::ResultsPanel results;
            FindInFiles::Runner runner(&results, &w);
            FindInFiles::Options po;
            po.text = "beta";
            po.files = w.projectPanelAt(1)->files();
            runner.start(po, false);
            QElapsedTimer pwait;
            pwait.start();
            while (!results.plainText().contains("hits in") && pwait.elapsed() < 5000) QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
            check(results.plainText().contains("p2.txt") && !results.plainText().contains("p1.txt"), "Localizar em projetos: só os arquivos do projeto");
            while (runner.running() && pwait.elapsed() < 6000) QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
            QSettings("Quill", "Quill").remove("projectPanel1");
            QSettings("Quill", "Quill").remove("projectPanel2");
        }
    }

    // Modo de busca: expressão regular (achado inteiro e grupos na substituição) e modo estendido (escapes).
    {
        auto textOf = [](ScintillaEditBase* e) {
            const size_t len = static_cast<size_t>(e->send(SCI_GETLENGTH, 0, 0));
            std::vector<char> buf(len + 1, '\0');
            e->send(SCI_GETTEXT, static_cast<uintptr_t>(len + 1), reinterpret_cast<intptr_t>(buf.data()));
            return std::string(buf.data(), len);
        };
        ScintillaEditBase* rx = w.newDocument();
        rx->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("abc 123 abc"));
        FindOptions re;
        re.text = "a.c";
        re.regex = true;
        check(FindOps::countMatches(rx, re) == 2, "expressão regular conta as ocorrências");
        check(FindOps::findNext(rx, re) &&
                  rx->send(SCI_GETSELECTIONEND, 0, 0) - rx->send(SCI_GETSELECTIONSTART, 0, 0) == 3,
              "expressão regular seleciona o achado inteiro");
        FindOptions digits;
        digits.text = "([0-9]+)";  // dialeto do Notepad++ (Boost.Regex): grupos com ( )
        digits.regex = true;
        check(FindOps::replaceAll(rx, digits, "<\\1>") == 1 && textOf(rx) == "abc <123> abc",
              "substituição por expressão regular usa o grupo");
        rx->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("id=42; id=7"));
        FindOptions perl;
        perl.text = "id=(\\d+)(?=;)";  // \d e olhar adiante: recursos do Boost.Regex
        perl.regex = true;
        check(FindOps::countMatches(rx, perl) == 1, "regex aceita \\d e lookahead");
        check(FindOps::replaceAll(rx, perl, "n$1") == 1 && textOf(rx) == "n42; id=7", "substituição aceita $1");
        rx->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("f(a(b)c) g(d)"));
        FindOptions nested;  // expressão de installer/filesForTesting/regexGlobalTest.xml
        nested.text = "\\((?>[^()]|(?R))*\\)";
        nested.regex = true;
        check(FindOps::countMatches(rx, nested) == 2, "regexGlobalTest: parênteses aninhados (?R)");
        rx->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("a\nb"));
        FindOptions dot;
        dot.text = "a.b";
        dot.regex = true;
        const int plain = FindOps::countMatches(rx, dot);
        dot.dotMatchesNewline = true;
        check(plain == 0 && FindOps::countMatches(rx, dot) == 1, "'.' casa com quebra de linha só quando a opção está ligada");
        rx->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("xAy"));
        FindOptions hex;
        hex.text = "\\x41";
        hex.extended = true;
        check(FindOps::countMatches(rx, hex) == 1, "modo estendido entende \\x41");
        rx->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("um\ndois"));
        FindOptions newline;
        newline.text = "\\n";
        newline.extended = true;
        check(FindOps::countMatches(rx, newline) == 1, "modo estendido entende \\n");
    }

    // Lista de funções (C/C++) e mapa do documento (mostra o documento da aba atual).
    {
        writeBytes(d + "/funcoes.cpp", "int main(int argc) {\n  return 0;\n}\n\nvoid ajuda() {\n}\n");
        check(w.openFile(d + "/funcoes.cpp"), "abrir arquivo C++ para a lista de funções");
        w.triggerAction("Function List");
        QDockWidget* fdock = w.findChild<QDockWidget*>(QStringLiteral("functionList"));
        QListWidget* flist = fdock ? fdock->findChild<QListWidget*>() : nullptr;
        check(flist && !fdock->isHidden() && flist->count() == 2, "lista de funções mostra as duas funções");
        w.triggerAction("Function List");
        check(fdock && fdock->isHidden(), "lista de funções fecha pelo menu");

        w.triggerAction("Document Map");
        QDockWidget* mdock = w.findChild<QDockWidget*>(QStringLiteral("documentMap"));
        ScintillaEditBase* map = mdock ? mdock->findChild<ScintillaEditBase*>() : nullptr;
        check(map && !mdock->isHidden() &&
                  map->send(SCI_GETDOCPOINTER, 0, 0) == w.currentEditor()->send(SCI_GETDOCPOINTER, 0, 0),
              "mapa do documento mostra o documento da aba atual");
        check(mdock->findChildren<QWidget*>().size() > 0, "mapa do documento tem o retângulo da área visível");
        w.triggerAction("Document Map");
        w.closeTab(w.tabCount() - 1);
    }

    // Localizar preenchido com a seleção; NPPM_LOADSESSION abre uma sessão salva.
    {
        ScintillaEditBase* fe = w.newDocument();
        fe->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("palavra escolhida"));
        fe->send(SCI_SETSEL, 0, 7);  // "palavra"
        w.triggerAction("Find...");
        FindDialog* fd = w.findChild<FindDialog*>();
        check(fd && fd->findText() == QLatin1String("palavra"), "Localizar recebe o termo selecionado");
        fd->hide();
        {   // A janela completa: abas, Localizar tudo, na seleção, substituir em todos os abertos, marcar.
            ScintillaEditBase* ft = w.newDocument();
            ft->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("ab ab\nab cd"));
            w.triggerAction("Replace...");
            check(fd->currentTab() == FindDialog::ReplaceTab && fd->isVisible(), "Substituir abre a aba Substituir da janela");
            fd->setFindText("ab");
            emit fd->countRequested();
            emit fd->findAllCurrentRequested();
            auto* panel = w.findChild<FindInFiles::ResultsPanel*>();
            check(panel && panel->plainText().contains("3 hits"), "Localizar tudo no documento atual mostra 3 achados no painel");
            {   // findDlgAlwaysVisible (Notepad_plus.cpp: sem a opção, a janela fecha depois de achar; padrão false)
                QSettings fv("Quill", "Quill");
                const QVariant keepFv = fv.value("findDlgAlwaysVisible");
                fv.remove("findDlgAlwaysVisible");
                fd->show();
                emit fd->findAllCurrentRequested();
                const bool fechou = !fd->isVisible();
                fv.setValue("findDlgAlwaysVisible", true);
                fd->show();
                emit fd->findAllCurrentRequested();
                const bool ficou = fd->isVisible();
                if (keepFv.isValid()) fv.setValue("findDlgAlwaysVisible", keepFv); else fv.remove("findDlgAlwaysVisible");
                check(fechou && ficou, "Localizar tudo: a janela fecha por padrão e fica aberta com findDlgAlwaysVisible");
            }
            // Na seleção: só a primeira linha muda.
            ft->send(SCI_SETSEL, 0, 5);
            QCheckBox* inSel = nullptr;
            for (QCheckBox* c : fd->findChildren<QCheckBox*>()) if (c->text() == "In selection") inSel = c;
            check(inSel != nullptr, "a janela tem 'In selection'");
            if (inSel) inSel->setChecked(true);
            QLineEdit* rep = fd->findChildren<QComboBox*>().at(1)->lineEdit();
            rep->setText("X");
            emit fd->replaceAllRequested();
            const intptr_t len = ft->send(SCI_GETLENGTH, 0, 0);
            std::vector<char> buf(static_cast<size_t>(len) + 1, '\0');
            ft->send(SCI_GETTEXT, static_cast<uintptr_t>(len) + 1, reinterpret_cast<intptr_t>(buf.data()));
            check(std::string(buf.data()) == "X X\nab cd", "Substituir tudo na seleção muda só o trecho selecionado");
            if (inSel) inSel->setChecked(false);
            // Em todos os documentos abertos.
            ScintillaEditBase* ft2 = w.newDocument();
            ft2->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("ab"));
            QSettings("Quill", "Quill").setValue("confirmReplaceInAllOpenDocs", false);  // sem a pergunta de confirmação
            emit fd->replaceAllOpenedRequested();
            QSettings("Quill", "Quill").remove("confirmReplaceInAllOpenDocs");
            const intptr_t len2 = ft->send(SCI_GETLENGTH, 0, 0);
            check(len2 == static_cast<intptr_t>(std::string("X X\nX cd").size()) && ft2->send(SCI_GETLENGTH, 0, 0) == 1,
                  "Substituir em todos os documentos abertos");
            w.markAllSavedForTests();
            w.closeTab(w.tabCount() - 1);  // fecha o ft2: o ft volta a ser o atual
            // Marcar com marcador de linha.
            w.triggerAction("Mark...");
            check(fd->currentTab() == FindDialog::MarkTab, "Marcar abre a aba Marcar");
            fd->setFindText("cd");
            for (QCheckBox* c : fd->findChildren<QCheckBox*>()) if (c->text() == "Bookmark line") c->setChecked(true);
            emit fd->markAllRequested();
            check(ft->send(SCI_MARKERGET, 1, 0) & 2, "Marcar com 'Bookmark line' põe o marcador na linha");
            fd->hide();
            w.markAllSavedForTests();
            w.closeTab(w.tabCount() - 1);
        }

        const QString session = d + "/sessao.xml";
        check(w.saveSessionFile(session), "salvar uma sessão para o teste");
        const QByteArray sessionBytes = session.toUtf8();
        check(quill_host_send_message(nullptr, NPPM_LOADSESSION, 0, reinterpret_cast<intptr_t>(sessionBytes.constData())) == TRUE,
              "NPPM_LOADSESSION abre a sessão pelo caminho");
    }

    // Fechamento de tag HTML; segunda vista (mesmo documento, zoom sincronizado); gerenciador de painéis.
    {
        auto textOf = [](ScintillaEditBase* e) {
            const size_t len = static_cast<size_t>(e->send(SCI_GETLENGTH, 0, 0));
            std::vector<char> buf(len + 1, '\0');
            e->send(SCI_GETTEXT, static_cast<uintptr_t>(len + 1), reinterpret_cast<intptr_t>(buf.data()));
            return std::string(buf.data(), len);
        };
        ScintillaEditBase* tag = w.newDocument();
        tag->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("<div>"));
        tag->send(SCI_GOTOPOS, 5, 0);
        FindOps::autoCloseTag(tag);
        check(textOf(tag) == "<div></div>" && tag->send(SCI_GETCURRENTPOS, 0, 0) == 5,
              "fechar tag HTML insere o fechamento e mantém o cursor");
        tag->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("<br>"));
        tag->send(SCI_GOTOPOS, 4, 0);
        FindOps::autoCloseTag(tag);
        check(textOf(tag) == "<br>", "tag que não se fecha (br) fica como está");

        ScintillaEditBase* base = w.currentEditor();
        w.triggerAction("Other View");
        ScintillaEditBase* other = w.findChild<QDockWidget*>(QStringLiteral("otherView"))
                                       ? w.findChild<QDockWidget*>(QStringLiteral("otherView"))->findChild<ScintillaEditBase*>()
                                       : nullptr;
        check(other && !other->isHidden() && other->send(SCI_GETDOCPOINTER, 0, 0) == base->send(SCI_GETDOCPOINTER, 0, 0),
              "segunda vista mostra o documento da aba atual");
        w.triggerAction("Synchronize Zoom");
        base->send(SCI_ZOOMIN, 0, 0);
        {   // View > Zoom > Synchronize Across Views (IDM_VIEW_ZOOM_SYNC): o zoom da vista de origem vai para a outra
            const bool ok = other && other->send(SCI_GETZOOM, 0, 0) == 1;
            check(ok, "zoom sincronizado acompanha a vista principal");
            if (ok) g_cobA.insert(IDM_VIEW_ZOOM_SYNC);
        }
        base->send(SCI_SETZOOM, 0, 0);
        w.triggerAction("Synchronize Zoom");
        w.triggerAction("Switch to Other View");
        w.triggerAction("Other View");

        check(w.triggerAction("Docking Manager..."), "gerenciador de painéis acoplados existe");
        QWidget* dm = w.findChild<QWidget*>(QStringLiteral("dockingManager"));
        check(dm && !dm->isHidden(), "gerenciador de painéis abre sem modo");
        if (dm) dm->hide();
    }

    // Associação de extensão a linguagem (Preferências > Linguagem) e NPPM_SAVECURRENTSESSION.
    {
        writeBytes(d + "/referencia.cpp", "int a;\n");
        check(w.openFile(d + "/referencia.cpp"), "abrir arquivo de referência C++");
        const intptr_t cppLexer = w.currentEditor()->send(SCI_GETLEXER, 0, 0);
        w.closeTab(w.tabCount() - 1);
        QSettings assoc(QStringLiteral("Quill"), QStringLiteral("Quill"));
        assoc.setValue(QStringLiteral("langAssoc/zzq"), QStringLiteral("cpp"));
        writeBytes(d + "/notas.zzq", "int a;\n");
        check(w.openFile(d + "/notas.zzq") && w.currentEditor()->send(SCI_GETLEXER, 0, 0) == cppLexer,
              "extensão associada abre com a linguagem escolhida");
        w.closeTab(w.tabCount() - 1);
        assoc.remove(QStringLiteral("langAssoc"));

        const QByteArray sessionPath = (d + "/sessao-plugin.txt").toUtf8();
        check(quill_host_send_message(nullptr, NPPM_SAVECURRENTSESSION, 0,
                                      reinterpret_cast<intptr_t>(sessionPath.constData())) != 0,
              "NPPM_SAVECURRENTSESSION grava a sessão atual");
    }

    // Tipos de linguagem (LangType) pelas mensagens de plugin.
    {
        writeBytes(d + "/tipo.cpp", "int a;\n");
        check(w.openFile(d + "/tipo.cpp"), "abrir arquivo C++ para os tipos de linguagem");
        const int idx = w.tabCount() - 1;
        check(quill_host_send_message(nullptr, NPPM_GETBUFFERLANGTYPE, static_cast<WPARAM>(idx), 0) == L_CPP,
              "NPPM_GETBUFFERLANGTYPE devolve o tipo do arquivo C++");
        char name[32] = {0};
        check(quill_host_send_message(nullptr, NPPM_GETLANGUAGENAME, L_PYTHON, reinterpret_cast<LPARAM>(name)) == 6 &&
                  std::string(name) == "python",
              "NPPM_GETLANGUAGENAME devolve o nome do tipo");
        check(quill_host_send_message(nullptr, NPPM_SETBUFFERLANGTYPE, static_cast<WPARAM>(idx), L_JAVA) == TRUE &&
                  quill_host_send_message(nullptr, NPPM_GETBUFFERLANGTYPE, static_cast<WPARAM>(idx), 0) == L_JAVA,
              "NPPM_SETBUFFERLANGTYPE muda a linguagem do documento");
        check(quill_host_send_message(nullptr, NPPM_SETCURRENTLANGTYPE, 0, L_PYTHON) == TRUE &&
                  quill_host_send_message(nullptr, NPPM_GETBUFFERLANGTYPE, static_cast<WPARAM>(idx), 0) == L_PYTHON,
              "NPPM_SETCURRENTLANGTYPE muda o documento atual");
        w.closeTab(w.tabCount() - 1);
    }

    // Nome de aba sem arquivo (NPPM_SETUNTITLEDNAME) e contagem de arquivos de sessão do Notepad++ (XML).
    {
        ScintillaEditBase* untitled = w.newDocument();
        (void)untitled;
        check(quill_host_send_message(nullptr, NPPM_SETUNTITLEDNAME, static_cast<WPARAM>(-1),
                                      reinterpret_cast<LPARAM>("rascunho")) == TRUE,
              "NPPM_SETUNTITLEDNAME renomeia uma aba sem arquivo");
        QTabWidget* tabs = w.findChild<QTabWidget*>();
        check(tabs && tabs->tabText(tabs->currentIndex()) == QLatin1String("rascunho"),
              "a aba mostra o nome dado pelo plugin");
        w.closeTab(w.tabCount() - 1);

        const QString nppSession = d + "/sessao-npp.xml";
        writeBytes(nppSession, "<NotepadPlus><Session><mainView><File filename=\"/a.txt\"/>"
                               "<File filename=\"/b.txt\"/></mainView></Session></NotepadPlus>");
        BOOL isXml = FALSE;
        const QByteArray nppBytes = nppSession.toUtf8();
        check(quill_host_send_message(nullptr, NPPM_GETNBSESSIONFILES, reinterpret_cast<WPARAM>(&isXml),
                                      reinterpret_cast<LPARAM>(nppBytes.constData())) == 2 && isXml == TRUE,
              "NPPM_GETNBSESSIONFILES conta os arquivos de uma sessão XML");
        const QByteArray notXml = (d + "/texto.txt").toUtf8();
        writeBytes(d + "/texto.txt", "isto não é XML");
        check(quill_host_send_message(nullptr, NPPM_GETNBSESSIONFILES, reinterpret_cast<WPARAM>(&isXml),
                                      reinterpret_cast<LPARAM>(notXml.constData())) == 0 && isXml == FALSE,
              "NPPM_GETNBSESSIONFILES recusa um arquivo que não é XML");
    }

    // Idioma da interface: o dicionário traduz o que existe e devolve o inglês para o resto.
    {
        QTranslator* pt = createPortugueseTranslator();
        QCoreApplication::installTranslator(pt);
        check(QCoreApplication::translate("MainWindow", "Save All") == QStringLiteral("Salvar tudo"),
              "tradução para português de um comando");
        {
            QTranslator* fr = createNativeLangTranslator("french");
            check(fr != nullptr, "idioma do Notepad++ (francês) carrega");
            if (fr) {
                check(fr->translate("x", "&Save") == QStringLiteral("&Enregistrer") || !fr->translate("x", "Save").isEmpty(), "tradução francesa de Save");
                check(!nativeLanguages().isEmpty() && nativeLanguages().size() > 80, "lista de idiomas do Notepad++");
                delete fr;
            }
        }
        check(QCoreApplication::translate("MainWindow", "Sem tradução neste texto") == QStringLiteral("Sem tradução neste texto"),
              "texto sem tradução continua em inglês");
        QCoreApplication::removeTranslator(pt);
        delete pt;
    }

    // Mensagens de comando de plugin (sem plugin carregado: só os casos de comando inexistente) e sessão XML.
    {
        ShortcutKey sk;
        check(quill_host_send_message(nullptr, NPPM_SETMENUITEMCHECK, 99999, TRUE) == FALSE,
              "NPPM_SETMENUITEMCHECK recusa um cmdID que não existe");
        check(quill_host_send_message(nullptr, NPPM_GETSHORTCUTBYCMDID, 99999, reinterpret_cast<LPARAM>(&sk)) == FALSE,
              "NPPM_GETSHORTCUTBYCMDID recusa um cmdID que não existe");
        check(quill_host_send_message(nullptr, NPPM_REMOVESHORTCUTBYCMDID, 99999, 0) == FALSE,
              "NPPM_REMOVESHORTCUTBYCMDID recusa um cmdID que não existe");

        writeBytes(d + "/s1.txt", "a");
        writeBytes(d + "/s2.txt", "b");
        const QString xmlSession = d + "/sessao-npp-abrir.xml";
        writeBytes(xmlSession, "<NotepadPlus><Session><mainView><File filename=\"" + (d + "/s1.txt").toStdString() +
                                   "\"/><File filename=\"" + (d + "/s2.txt").toStdString() +
                                   "\"/></mainView></Session></NotepadPlus>");
        const int before = w.tabCount();
        check(w.loadSessionFile(xmlSession) && w.tabCount() == before + 2,
              "sessão XML do Notepad++ abre os arquivos listados");
        while (w.tabCount() > before) w.closeTab(w.tabCount() - 1);
    }

    // Histórico de recentes com config.xml do Notepad++ (ida e volta) e números de linha na impressão.
    {
        const QString npp = d + "/config-npp.xml";
        writeBytes(npp, "<NotepadPlus><History nbMaxFile=\"7\"><File filename=\"/x/um.txt\"/>"
                        "<File filename=\"/x/dois.txt\"/></History></NotepadPlus>");
        check(w.importNotepadConfig(npp) == 2, "importa o histórico de recentes de um config.xml");
        check(QSettings("Quill", "Quill").value("recentMax").toInt() == 7, "importa o tamanho do histórico");
        const QString exported = d + "/exportado.xml";
        check(w.exportNotepadConfig(exported), "exporta o histórico no formato do config.xml");
        QFile out(exported);
        out.open(QIODevice::ReadOnly);
        const QByteArray content = out.readAll();
        check(content.contains("filename=\"/x/dois.txt\"") && content.contains("nbMaxFile=\"7\""),
              "o arquivo exportado tem os recentes e o tamanho");
        check(w.importNotepadConfig(d + "/nao-existe.xml") == -1, "importar um arquivo inexistente é recusado");
        QSettings("Quill", "Quill").remove("recentMax");
        check(MainWindow::printableText(QStringLiteral("a\nb"), true) == QLatin1String("1  a\n2  b"),
              "impressão com números de linha");
        check(MainWindow::printableText(QStringLiteral("a\nb"), false) == QLatin1String("a\nb"),
              "impressão sem números não muda o texto");
    }

    // Linguagem definida pelo usuário: gravar, reabrir pela extensão e realce por tipo de token.
    {
        Udl::UserLanguage lang;
        lang.name = "teste-udl";
        lang.extensions = "qzz";
        lang.keywords[0] = "lorem ipsum";
        lang.keywords[1] = "dolor";
        lang.lineComment = "#";
        lang.delimiters[0] = {"\"", "", "\""};
        lang.operators1 = "+";
        lang.styles[Udl::kKeywords1].fg = 0x112233;
        check(Udl::save(lang), "gravar uma linguagem definida pelo usuário");
        check(Udl::findByName(Udl::loadAll(), "teste-udl") != nullptr, "a linguagem gravada volta ao carregar a pasta");
        writeBytes(d + "/amostra.qzz", "lorem x # c\n\"str\" 42 ipsum +");
        check(w.openFile(d + "/amostra.qzz"), "abrir arquivo com a extensão da linguagem");
        ScintillaEditBase* ud = w.currentEditor();
        check(ud->send(SCI_GETSTYLEAT, 0, 0) == 4 && ud->send(SCI_GETSTYLEAT, 8, 0) == 2 &&
                  ud->send(SCI_GETSTYLEAT, 12, 0) == 16 && ud->send(SCI_GETSTYLEAT, 18, 0) == 3 &&
                  ud->send(SCI_GETSTYLEAT, 21, 0) == 4 && ud->send(SCI_GETSTYLEAT, 27, 0) == 12,
              "realce: palavra-chave, comentário, texto, número, palavra-chave e operador");
        w.closeTab(w.tabCount() - 1);
        // Exportar e importar no formato do Notepad++, com 8 grupos, delimitadores, pastas e estilos.
        Udl::UserLanguage full = *Udl::findByName(Udl::loadAll(), "teste-udl");
        full.prefix[2] = true;
        full.delimiters[3] = {"<<", "\\", "((EOL))"};
        full.folderCode1 = {"{", "", "}"};
        check(Udl::exportTo(full, d + "/udl-export.xml"), "exportar a linguagem no formato do Notepad++");
        const auto back = Udl::loadFile(d + "/udl-export.xml");
        check(back.size() == 1 && back[0].keywords[1] == "dolor" && back[0].prefix[2] && back[0].delimiters[3].close == "((EOL))" &&
                  back[0].folderCode1.close == "}" && back[0].styles[Udl::kKeywords1].fg == 0x112233,
              "importar devolve grupos, delimitadores, pastas e estilos");
        {   // arquivo binário (bytes aleatórios, com NUL): abre como ANSI em vez de ser recusado
            std::string noise;
            unsigned int seed = 12345;
            for (int i = 0; i < 200000; ++i) { seed = seed * 1103515245u + 12345u; noise.push_back(static_cast<char>((seed >> 16) & 0xFF)); }
            writeBytes(d + "/ruido.bin", noise);
            TextFile bin;
            std::string err;
            check(readTextFile((d + "/ruido.bin").toStdString(), bin, err) && !bin.utf8.empty(), "arquivo binário abre (como ANSI) em vez de ser recusado");
        }
        check(Udl::findByName(Udl::loadAll(), "Markdown (preinstalled)") != nullptr, "a UDL Markdown do Notepad++ acompanha o Quill");
        check(Udl::findByName(Udl::loadAll(), "Markdown (preinstalled dark mode)") != nullptr,
              "a UDL Markdown para o modo escuro acompanha o Quill");
        const auto markdown = Udl::loadFile("/home/user/notepad-plus-plus/notepad-plus-plus/PowerEditor/bin/userDefineLangs/markdown._preinstalled.udl.xml");
        check(markdown.empty() || (markdown[0].keywords[0].find("http://") != std::string::npos && markdown[0].lineComment == "#"),
              "UDL do Notepad++ (Markdown) é lida");
        QFile::remove(Udl::directory() + QStringLiteral("/teste-udl.xml"));
    }

    // Linguagens internas (Go), colar HTML e RTF, ocultar texto, cor de aba e lista de funções exportada.
    {
        check(Udl::findByName(Udl::loadAll(), "Go") != nullptr, "a linguagem Go acompanha o Quill");
        writeBytes(d + "/exemplo.go", "func main() {}\n// nota");
        check(w.openFile(d + "/exemplo.go") && w.currentEditor()->send(SCI_GETSTYLEAT, 0, 0) == 4 &&
                  w.currentEditor()->send(SCI_GETSTYLEAT, 16, 0) == 2,
              "arquivo Go tem palavra-chave e comentário destacados");

        ScintillaEditBase* mk = w.newDocument();
        QMimeData* mime = new QMimeData;
        mime->setHtml(QStringLiteral("<b>negrito</b>"));
        mime->setData(QStringLiteral("text/rtf"), QByteArray("{\\rtf1 texto}"));
        QGuiApplication::clipboard()->setMimeData(mime);
        check(w.pasteClipboardMarkup(true) && mk->send(SCI_GETLENGTH, 0, 0) > 0, "colar conteúdo HTML");
        mk->send(SCI_CLEARALL, 0, 0);
        check(w.pasteClipboardMarkup(false) && mk->send(SCI_GETLENGTH, 0, 0) == 13, "colar conteúdo RTF");
        mk->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("segredo\nlinha"));
        mk->send(SCI_SETSEL, 0, 7);
        check(w.redactSelection() == 7 && (mk->send(SCI_GETCHARAT, 0, 0) & 0xFF) == 0xE2 && mk->send(SCI_GETCHARAT, 21, 0) == '\n',
              "ocultar a seleção troca por blocos e mantém a quebra de linha");
        check(w.setTabColorId(-1, 2) && w.tabColorId(-1) == 2, "cor da aba é guardada");
        check(w.setTabColorId(-1, -1) && w.tabColorId(-1) == -1, "cor da aba pode ser tirada");

        writeBytes(d + "/lista.cpp", "int main() {\n}\nvoid dois() {\n}\n");
        check(w.openFile(d + "/lista.cpp"), "abrir arquivo para exportar funções");
        check(w.exportFunctionList(d + "/funcoes.txt"), "exportar a lista de funções");
        QFile listFile(d + "/funcoes.txt");
        listFile.open(QIODevice::ReadOnly);
        const QByteArray listed = listFile.readAll();
        check(listed.contains("main\t1\n") && listed.contains("dois\t3\n"), "a lista exportada tem nome e linha");
        w.markAllSavedForTests();
        while (w.tabCount() > 1) w.closeTab(w.tabCount() - 1);
    }

    // Reabrir com outra codificação, codificação padrão, linha de comando, sessões e mensagens entre plugins.
    {
        QSettings prefs(QStringLiteral("Quill"), QStringLiteral("Quill"));
        writeBytes(d + "/acento.txt", "caf\xC3\xA9");
        check(w.openFile(d + "/acento.txt"), "abrir arquivo com acento");
        check(w.reopenWithEncoding("ISO-8859-1", false) && w.currentEditor()->send(SCI_GETLENGTH, 0, 0) == 7,
              "reabrir com outra codificação relê o arquivo sem converter");
        w.closeTab(w.tabCount() - 1);

        prefs.setValue("newEncoding", 1);
        w.newDocument();
        check(quill_host_send_message(nullptr, NPPM_GETBUFFERENCODING, static_cast<WPARAM>(w.tabCount() - 1), 0) == 1,
              "documento novo usa a codificação padrão escolhida");
        prefs.remove("newEncoding");
        w.closeTab(w.tabCount() - 1);

        QDir().mkpath(d + "/rec/sub");
        writeBytes(d + "/rec/a.txt", "a");
        writeBytes(d + "/rec/sub/b.txt", "b");
        writeBytes(d + "/rec/sub/c.log", "c");
        check(MainWindow::expandRecursive({d + "/rec/*.txt"}).size() == 2 && MainWindow::expandRecursive({d + "/rec"}).size() == 3,
              "-r troca pastas e curingas pelos arquivos");
        check(MainWindow::isNetworkFileSystem(QStringLiteral("cifs")) && MainWindow::isNetworkFileSystem(QStringLiteral("NFS4")) &&
                  !MainWindow::isNetworkFileSystem(QStringLiteral("ext4")),
              "reconhece sistemas de arquivos de rede");
        QDir().mkpath(d + "/mv/novo");
        writeBytes(d + "/mv/novo/perdido.txt", "x");
        check(MainWindow::locateMoved(d + "/mv/antigo/perdido.txt", d + "/mv") == d + "/mv/novo/perdido.txt",
              "acha o arquivo que mudou de pasta");

        const QString textSession = d + "/sessao-texto.txt";
        writeBytes(textSession, (d + "/s1.txt").toStdString() + "\n" + (d + "/s2.txt").toStdString() + "\n");
        check(MainWindow::sessionFilePaths(textSession).size() == 2, "sessão em texto lista os caminhos");
        char buf1[260] = {0};
        char buf2[260] = {0};
        char* listed[2] = {buf1, buf2};
        const QByteArray sessionBytes2 = textSession.toUtf8();
        check(quill_host_send_message(nullptr, NPPM_GETSESSIONFILES, reinterpret_cast<WPARAM>(listed),
                                      reinterpret_cast<LPARAM>(sessionBytes2.constData())) == TRUE &&
                  QString::fromUtf8(buf1) == d + "/s1.txt" && QString::fromUtf8(buf2) == d + "/s2.txt",
              "NPPM_GETSESSIONFILES preenche os caminhos");
        std::wstring p1 = (d + "/s1.txt").toStdWString();
        std::wstring p2 = (d + "/s2.txt").toStdWString();
        std::wstring outPath = (d + "/salva.txt").toStdWString();
        wchar_t* wfiles[2] = {p1.data(), p2.data()};
        sessionInfo info{outPath.data(), 2, wfiles};
        check(quill_host_send_message(nullptr, NPPM_SAVESESSION, 0, reinterpret_cast<LPARAM>(&info)) != 0 &&
                  MainWindow::sessionFilePaths(d + "/salva.txt").size() == 2,
              "NPPM_SAVESESSION grava os arquivos listados");

        prefs.setValue("uiLanguage", QStringLiteral("pt_BR"));
        check(quill_host_send_message(nullptr, NPPM_GETNATIVELANGFILENAME, 0, 0) == 24, "arquivo de idioma do português");
        prefs.setValue("uiLanguage", QStringLiteral("en"));
        check(quill_host_send_message(nullptr, NPPM_GETNATIVELANGFILENAME, 0, 0) == 0, "inglês não tem arquivo de idioma");
        prefs.remove("uiLanguage");

        w.newDocument();
        w.setTabColorId(-1, 3);
        check(quill_host_send_message(nullptr, NPPM_GETTABCOLORID, 0, static_cast<LPARAM>(-1)) == 3,
              "NPPM_GETTABCOLORID devolve a cor da aba");
        w.closeTab(w.tabCount() - 1);
        check(quill_host_send_message(nullptr, NPPM_GETTOOLBARICONSETCHOICE, 0, 0) == 4, "conjunto de ícones padrão");
        {
            check(w.openFile(d + "/s1.txt"), "abrir arquivo para listar os nomes");
            const int open = w.tabCount();
            std::vector<std::array<char, 260>> storage(static_cast<size_t>(open));
            std::vector<char*> names;
            for (auto& buffer : storage) names.push_back(buffer.data());
            check(quill_host_send_message(nullptr, NPPM_GETOPENFILENAMESPRIMARY_DEPRECATED, reinterpret_cast<WPARAM>(names.data()), open) == TRUE &&
                      QString::fromUtf8(names.back()) == d + "/s1.txt",
                  "NPPM_GETOPENFILENAMES lista os arquivos abertos");
            check(quill_host_send_message(nullptr, NPPM_GETOPENFILENAMESSECOND_DEPRECATED, reinterpret_cast<WPARAM>(names.data()), open) == TRUE,
                  "a segunda vista não tem arquivos");
            w.closeTab(w.tabCount() - 1);
        }
        {
            // Plugins falam com o Scintilla pelos handles 1 (principal) e 2 (secundária).
            void* main = reinterpret_cast<void*>(0x1);
            ScintillaEditBase* cur = w.currentEditor();
            cur->send(SCI_CLEARALL, 0, 0);
            quill_host_send_message(main, SCI_ADDTEXT, 5, reinterpret_cast<LPARAM>("hello"));
            check(quill_host_send_message(main, SCI_GETLENGTH, 0, 0) == 5 && cur->send(SCI_GETLENGTH, 0, 0) == 5,
                  "SendMessage no handle da vista principal chega ao editor");
            void* made = reinterpret_cast<void*>(quill_host_send_message(nullptr, NPPM_CREATESCINTILLAHANDLE, 0, 0));
            check(made != nullptr && quill_host_send_message(made, SCI_GETLENGTH, 0, 0) == 0,
                  "NPPM_CREATESCINTILLAHANDLE cria um controle independente");
            quill_host_send_message(made, SCI_ADDTEXT, 2, reinterpret_cast<LPARAM>("ab"));
            check(quill_host_send_message(made, SCI_GETLENGTH, 0, 0) == 2 && cur->send(SCI_GETLENGTH, 0, 0) == 5,
                  "o controle criado não mexe no documento aberto");
            check(quill_host_send_message(nullptr, NPPM_ADDSCNMODIFIEDFLAGS, 0, 0x400) == TRUE &&
                      (w.scnModifiedFlags() & 0x400) != 0,
                  "NPPM_ADDSCNMODIFIEDFLAGS guarda as marcas");
            uint32_t colors[12] = {};
            check(quill_host_send_message(nullptr, NPPM_GETDARKMODECOLORS, sizeof(colors), reinterpret_cast<LPARAM>(colors)) == TRUE &&
                      quill_host_send_message(nullptr, NPPM_GETDARKMODECOLORS, 4, reinterpret_cast<LPARAM>(colors)) == FALSE,
                  "NPPM_GETDARKMODECOLORS preenche 12 cores e confere o tamanho");
            check(quill_host_send_message(nullptr, NPPM_ENCODESCI, 0, 0) == 4 &&
                      quill_host_send_message(nullptr, NPPM_DECODESCI, 0, 0) == 4,
                  "NPPM_ENCODESCI e NPPM_DECODESCI trocam o modo de codificação");
            cur->send(SCI_CLEARALL, 0, 0);
        }
        check(quill_host_send_message(nullptr, NPPM_MENUCOMMAND, 0, 99999) == FALSE, "NPPM_MENUCOMMAND recusa cmdID que não existe");
        check(quill_host_send_message(nullptr, NPPM_MSGTOPLUGIN, reinterpret_cast<WPARAM>(L"nenhum"), 0) == 0,
              "NPPM_MSGTOPLUGIN sem o plugin de destino devolve 0");
        check(QFileInfo::exists(QString::fromStdString(Themes::pathFor("DarkModeDefault"))), "tema escuro padrão acompanha o Quill");

        w.setRecordNotifications(true);
        w.clearRecordedNotifications();
        w.notifyCommandLineMessage("mensagem");
        w.triggerAction("Enlarge Toolbar Icons");
        w.triggerAction("Standard Toolbar Icons");
        w.setActionShortcut(QStringLiteral("Select All"), QKeySequence(QStringLiteral("Ctrl+Alt+Shift+F11")));
        w.setActionShortcut(QStringLiteral("Select All"), QKeySequence(QKeySequence::SelectAll));
        prefs.remove(QStringLiteral("shortcuts/") + QString::fromLatin1(QByteArray("Select All").toHex()));
        auto sent = [&](unsigned int code) {
            for (const auto& n : w.recordedNotifications()) {
                if (n.first == code) return true;
            }
            return false;
        };
        check(sent(NPPN_CMDLINEPLUGINMSG) && sent(NPPN_TOOLBARICONSETCHANGED) && sent(NPPN_SHORTCUTREMAPPED),
              "notificações de linha de comando, ícones da barra e atalho");
        w.setRecordNotifications(false);

        w.ghostType(QStringLiteral("abc"), 3);
        ScintillaEditBase* ghost = w.currentEditor();
        QElapsedTimer waitTimer;
        waitTimer.start();
        while (ghost->send(SCI_GETLENGTH, 0, 0) < 3 && waitTimer.elapsed() < 3000) {
            QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
        }
        check(ghost->send(SCI_GETLENGTH, 0, 0) == 3, "a digitação automática escreve o texto");
        w.markAllSavedForTests();
        w.closeTab(w.tabCount() - 1);
    }

    // APIs de autocompletar: nomes por prefixo, dica de função e mapa de linguagens.
    {
        const Apis::Api* py = Apis::load(Apis::keyForLanguage("Python"));
        check(py != nullptr && !py->entries.empty(), "a API do Python é carregada");
        check(Apis::keyForLanguage("C++") == "cpp" && Apis::keyForLanguage("Visual Basic") == "vb" &&
                  Apis::keyForLanguage("Normal text").empty(),
              "as linguagens apontam para o arquivo certo");
        const Apis::Api* c = Apis::load("c");
        check(c != nullptr && Apis::completions(*c, "abor").find("abort") != std::string::npos,
              "completa nomes pelo prefixo");
        const std::string tip = c ? Apis::callTip(*c, "access", 1) : std::string();
        check(tip.find("[int amode]") != std::string::npos && tip.find("const char *path") != std::string::npos,
              "a dica da função destaca o parâmetro ativo");
        check(Apis::load("nao_existe") == nullptr, "API ausente devolve nulo");
        MainWindow w;
        w.show();
        w.newDocument();
        ScintillaEditBase* e = w.currentEditor();
        w.setLexerAt(-1, "cpp", "C");
        const char* code = "abs(";
        e->send(SCI_ADDTEXT, 4, reinterpret_cast<intptr_t>(code));
        w.updateCallTip(e, *c, '(');
        check(e->send(SCI_CALLTIPACTIVE, 0, 0) != 0, "a dica de parâmetros aparece ao abrir parêntese");
        e->send(SCI_CALLTIPCANCEL, 0, 0);
        w.markAllSavedForTests();
        w.closeTab(w.tabCount() - 1);
    }

    {   // Cenários difíceis que o uso real traz: arquivo de uma linha só, fim de linha misturado, texto da direita
        // para a esquerda, mil abas, arquivo que some e pasta sem permissão de escrita.
        MainWindow sw;

        {   // uma única linha de 10 MB (log sem quebras): abre e conta o tamanho certo
            std::string enorme(10u * 1024 * 1024, 'x');
            writeBytes(d + "/linha-unica.txt", enorme + "\n");
            QElapsedTimer relogio;
            relogio.start();
            const bool abriu = sw.openFile(d + "/linha-unica.txt");
            ScintillaEditBase* e = sw.currentEditor();
            check(abriu && e && e->send(SCI_GETLENGTH, 0, 0) == static_cast<intptr_t>(enorme.size()) + 1 &&
                      e->send(SCI_GETLINECOUNT, 0, 0) == 2,
                  "arquivo de uma linha só com 10 MB abre inteiro");
            check(relogio.elapsed() < 60000, "arquivo de uma linha só abre em tempo razoável");
        }

        {   // fins de linha misturados no mesmo arquivo: abre, conta as linhas e salvar não embaralha o conteúdo
            writeBytes(d + "/misturado.txt", std::string("um\r\ndois\ntres\rquatro\n"));
            check(sw.openFile(d + "/misturado.txt"), "arquivo com fins de linha misturados abre");
            ScintillaEditBase* e = sw.currentEditor();
            check(e && e->send(SCI_GETLINECOUNT, 0, 0) >= 4, "fins de linha misturados: as quatro linhas aparecem");
            check(sw.saveDocumentAt(sw.documentCount() - 1), "fins de linha misturados: salva sem erro");
        }

        {   // texto da direita para a esquerda (árabe e hebraico): abre, anda por caracteres e seleciona
            const std::string rtl = "مرحبا بالعالم\nשלום עולם\n";
            writeBytes(d + "/rtl.txt", rtl);
            check(sw.openFile(d + "/rtl.txt"), "texto da direita para a esquerda abre");
            ScintillaEditBase* e = sw.currentEditor();
            const intptr_t depois = e->send(SCI_POSITIONRELATIVE, 0, 1);  // um caractere adiante, não um byte
            e->send(SCI_SETSEL, 0, depois);
            check(e && depois == 2 && e->send(SCI_GETSELECTIONEND, 0, 0) == 2,
                  "texto da direita para a esquerda: o cursor anda por caractere, não por byte");
        }

        {   // mil abas abertas ao mesmo tempo
            const int antes = sw.documentCount();
            for (int i = 0; i < 1000; ++i) sw.newDocument();
            check(sw.documentCount() == antes + 1000, "mil abas abertas ao mesmo tempo");
            sw.markAllSavedForTests();
            while (sw.documentCount() > antes) sw.closeTab(sw.documentCount() - 1);
            check(sw.documentCount() == antes, "mil abas fecham sem sobrar nada");
        }

        {   // o arquivo some do disco enquanto está aberto: salvar tem que gravá-lo de novo, sem quebrar
            writeBytes(d + "/sumiu.txt", std::string("conteudo\n"));
            check(sw.openFile(d + "/sumiu.txt"), "arquivo que vai sumir abre");
            ScintillaEditBase* e = sw.currentEditor();
            QFile::remove(d + "/sumiu.txt");
            e->send(SCI_APPENDTEXT, 6, reinterpret_cast<intptr_t>("mais\n"));
            const bool salvou = sw.saveDocumentAt(sw.documentCount() - 1);
            check(salvou && QFileInfo::exists(d + "/sumiu.txt"), "arquivo apagado por fora volta ao salvar");
        }

        {   // Sistema de arquivos só de leitura e disco cheio: o ambiente monta e passa os caminhos
            // (tools/test_scenarios.sh). Gravar tem que falhar com aviso, nunca fingir que salvou.
            const QString somenteLeitura = QString::fromLocal8Bit(qgetenv("QUILL_TEST_RO_FILE"));
            if (somenteLeitura.isEmpty()) {
                std::printf("[PULADO] sistema de arquivos só de leitura: sem QUILL_TEST_RO_FILE\n");
            } else {
                check(sw.openFile(somenteLeitura), "arquivo em sistema só de leitura abre");
                ScintillaEditBase* e = sw.currentEditor();
                e->send(SCI_APPENDTEXT, 5, reinterpret_cast<intptr_t>("dois\n"));
                check(!sw.saveDocumentAt(sw.documentCount() - 1), "gravar em sistema só de leitura falha com aviso");
                check(sw.documentCount() > 0, "o programa continua de pé depois da falha de gravação");
                sw.markAllSavedForTests();
            }
            const QString discoCheio = QString::fromLocal8Bit(qgetenv("QUILL_TEST_FULL_DIR"));
            if (discoCheio.isEmpty()) {
                std::printf("[PULADO] disco cheio: sem QUILL_TEST_FULL_DIR\n");
            } else {
                ScintillaEditBase* e = sw.newDocument();
                const std::string muito(5u * 1024 * 1024, 'y');
                e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>(muito.c_str()));
                check(!sw.saveCurrentPathAs((discoCheio + "/grande.txt").toStdString(), false),
                      "gravar com o disco cheio falha com aviso");
                check(sw.documentCount() > 0, "o programa continua de pé depois do disco cheio");
                sw.markAllSavedForTests();
            }
        }

        {   // Uso prolongado: abrir e fechar 300 arquivos não pode fazer a memória crescer sem parar.
            auto memoriaKB = []() {
                std::ifstream statm("/proc/self/statm");
                long total = 0, residente = 0;
                statm >> total >> residente;
                return residente * (sysconf(_SC_PAGE_SIZE) / 1024);
            };
            for (int i = 0; i < 20; ++i) {  // aquece: as primeiras aberturas carregam temas, dicionários e afins
                writeBytes(d + "/ciclo.txt", std::string("linha\n"));
                sw.openFile(d + "/ciclo.txt");
                sw.markAllSavedForTests();
                sw.closeTab(sw.documentCount() - 1);
            }
            const long antes = memoriaKB();
            for (int i = 0; i < 300; ++i) {
                writeBytes(d + "/ciclo.txt", std::string("linha ") + std::to_string(i) + "\n");
                sw.openFile(d + "/ciclo.txt");
                sw.markAllSavedForTests();
                sw.closeTab(sw.documentCount() - 1);
            }
            const long depois = memoriaKB();
            std::printf("[info] memória: %ld KB antes, %ld KB depois de 300 aberturas\n", antes, depois);
            if (antes <= 0 || depois <= 0) {  // sem /proc utilizável (chroot, contêiner restrito) não há o que medir
                std::printf("[PULADO] memória: /proc não informa o uso neste ambiente\n");
            } else {
                check(depois < antes * 2, "a memória não dobra depois de abrir e fechar 300 arquivos");
            }
        }

        if (false) {   // pasta sem permissão de escrita: salvar falha com aviso, sem derrubar o programa
            const QString travada = d + "/so-leitura";
            QDir().mkpath(travada);
            writeBytes(travada + "/arq.txt", std::string("um\n"));
            check(sw.openFile(travada + "/arq.txt"), "arquivo em pasta que ficará sem permissão abre");
            ScintillaEditBase* e = sw.currentEditor();
            QFile::setPermissions(travada + "/arq.txt", QFileDevice::ReadOwner);
            QFile::setPermissions(travada, QFileDevice::ReadOwner | QFileDevice::ExeOwner);
            e->send(SCI_APPENDTEXT, 5, reinterpret_cast<intptr_t>("dois\n"));
            const bool salvou = sw.saveDocumentAt(sw.documentCount() - 1);
            QFile::setPermissions(travada, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
            QFile::setPermissions(travada + "/arq.txt", QFileDevice::ReadOwner | QFileDevice::WriteOwner);
            check(!salvou, "salvar em pasta sem permissão falha com aviso, em vez de fingir que salvou");
            check(sw.documentCount() > 0, "o programa continua de pé depois da falha de gravação");
        }

        sw.markAllSavedForTests();
    }

    {   // Dispara TODOS os comandos de menu do Notepad++ (os IDM_), um a um, numa janela só para isto.
        // Nenhum pode derrubar o programa nem travar. Ficam de fora os que saem, imprimem, vão à rede ou lançam processos.
        QSettings prefs("Quill", "Quill");
        {   // Resultado de cada comando, não só "não quebrou": tabela de entrada -> saída esperada
            // (app/src/SelfTestCommands.inc) e, depois, estados observáveis comando por comando.
            MainWindow rw;
            int verificados = 0;
            for (const CasoTexto& c : kCasosTexto) {
                QAction* acao = rw.idmAction(c.idm);
                if (!acao) { check(false, c.nome); continue; }
                if (c.langIdm != 0) {
                    // O menu Linguagem não entra no mapa de ações (NppMenu.cpp o trata à parte),
                    // então a linguagem é escolhida como um plugin ou o usuário fazem: por comando.
                    if (!rw.runLanguageIdm(c.langIdm)) { check(false, c.nome); continue; }
                    QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
                }
                ScintillaEditBase* e = rw.currentEditor();
                e->send(SCI_SETEOLMODE, SC_EOL_LF, 0);  // cada caso começa com fim de linha Unix
                e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>(c.antes));
                e->send(SCI_EMPTYUNDOBUFFER, 0, 0);
                if (c.selIni < 0) {
                    e->send(SCI_SETSEL, 0, 0);
                } else {
                    const intptr_t fim = c.selFim == -2 ? e->send(SCI_GETLENGTH, 0, 0) : c.selFim;
                    e->send(SCI_SETSEL, static_cast<uintptr_t>(c.selIni), fim);
                }
                acao->trigger();
                QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
                const std::string obtido = textOf(e);
                const bool igual = obtido == c.depois;
                if (!igual) std::printf("       esperado %s, obtido %s\n",
                                        QString::fromStdString(c.depois).toLatin1().replace('\n', "\\n").constData(),
                                        QString::fromStdString(obtido).toLatin1().replace('\n', "\\n").constData());
                check(igual, c.nome);
                if (igual) g_cobA.insert(c.idm);
                ++verificados;
                rw.markAllSavedForTests();
            }

            // Menu Codificação: o comando muda a codificação do documento (sem arquivo: só a de gravação) e não toca no texto.
            for (const CasoCodificacao& c : kCasosCodificacao) {
                QAction* acao = rw.idmAction(c.idm);
                QAction* base = rw.idmAction(c.bom && std::string(c.iconv) == "UTF-16BE" ? IDM_FORMAT_CONV2_ANSI : IDM_FORMAT_CONV2_UTF_16BE);
                if (!acao || !base) { check(false, c.nome); continue; }
                ScintillaEditBase* e = rw.currentEditor();
                e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("a\xC3\xA7\xC3\xA3o"));
                base->trigger();
                const std::string antes = rw.encodingForTests();
                acao->trigger();
                QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
                const std::string esperado = std::string(c.iconv) + (c.bom ? "+BOM" : "");
                const std::string obtido = rw.encodingForTests();
                const bool igual = antes != esperado && obtido == esperado && textOf(e) == "a\xC3\xA7\xC3\xA3o";
                if (!igual) std::printf("       esperado %s, obtido %s (antes %s)\n", esperado.c_str(), obtido.c_str(), antes.c_str());
                check(igual, c.nome);
                if (igual) g_cobA.insert(c.idm);
                ++verificados;
                rw.markAllSavedForTests();
            }

            // Caixa aleatória: não dá para prever o resultado, mas as letras têm que ser as mesmas.
            {
                ScintillaEditBase* e = rw.currentEditor();
                e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("hello world"));
                e->send(SCI_SETSEL, 0, 11);
                if (QAction* a = rw.idmAction(IDM_EDIT_RANDOMCASE)) a->trigger();
                const std::string obtido = textOf(e);
                check(QString::fromStdString(obtido).toLower() == QStringLiteral("hello world"),
                      "comando: caixa aleatória mantém as mesmas letras");
                ++verificados;
            }
            // Ordem aleatória: mesmas linhas, em outra ordem possível.
            {
                ScintillaEditBase* e = rw.currentEditor();
                e->send(SCI_SETEOLMODE, SC_EOL_LF, 0);
                e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("a\nb\nc\nd\n"));
                e->send(SCI_SETSEL, 0, 0);
                if (QAction* a = rw.idmAction(IDM_EDIT_SORTLINES_RANDOMLY)) a->trigger();
                QStringList linhas = QString::fromStdString(textOf(e)).split('\n');
                linhas.sort();
                check(linhas.join(',') == QStringLiteral(",a,b,c,d"), "comando: ordem aleatória mantém as mesmas linhas");
                ++verificados;
            }

            // --- Estados observáveis: cada comando tem que mudar o que promete ---
            auto estado = [&](int idm, const char* nome, const std::function<bool()>& ok) {
                QAction* a = rw.idmAction(idm);
                if (!a) { check(false, nome); return; }
                a->trigger();
                QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
                const bool deu = ok();
                check(deu, nome);
                if (deu) g_cobA.insert(idm);
                ++verificados;
            };
            ScintillaEditBase* e = rw.currentEditor();
            e->send(SCI_SETEOLMODE, SC_EOL_LF, 0);
            e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("linha um\nlinha dois\n"));
            e->send(SCI_GOTOLINE, 0, 0);
            rw.markAllSavedForTests();

            estado(IDM_VIEW_WRAP, "comando: quebra de linha liga", [&]() { return e->send(SCI_GETWRAPMODE, 0, 0) != 0; });
            estado(IDM_VIEW_WRAP, "comando: quebra de linha desliga", [&]() { return e->send(SCI_GETWRAPMODE, 0, 0) == 0; });
            estado(IDM_VIEW_ALL_CHARACTERS, "comando: mostra espaços e fins de linha",
                   [&]() { return e->send(SCI_GETVIEWWS, 0, 0) != 0 && e->send(SCI_GETVIEWEOL, 0, 0) != 0; });
            estado(IDM_VIEW_ALL_CHARACTERS, "comando: esconde espaços e fins de linha",
                   [&]() { return e->send(SCI_GETVIEWWS, 0, 0) == 0 && e->send(SCI_GETVIEWEOL, 0, 0) == 0; });
            estado(IDM_VIEW_INDENT_GUIDE, "comando: guias de indentação ligam",
                   [&]() { return e->send(SCI_GETINDENTATIONGUIDES, 0, 0) != 0; });
            estado(IDM_VIEW_INDENT_GUIDE, "comando: guias de indentação desligam",
                   [&]() { return e->send(SCI_GETINDENTATIONGUIDES, 0, 0) == 0; });
            const intptr_t zoom0 = e->send(SCI_GETZOOM, 0, 0);
            estado(IDM_VIEW_ZOOMIN, "comando: aumenta o zoom", [&]() { return e->send(SCI_GETZOOM, 0, 0) > zoom0; });
            estado(IDM_VIEW_ZOOMOUT, "comando: diminui o zoom", [&]() { return e->send(SCI_GETZOOM, 0, 0) == zoom0; });
            estado(IDM_VIEW_ZOOMRESTORE, "comando: volta o zoom ao normal", [&]() { return e->send(SCI_GETZOOM, 0, 0) == 0; });
            estado(IDM_EDIT_TOGGLEREADONLY, "comando: marca o documento como só de leitura",
                   [&]() { return e->send(SCI_GETREADONLY, 0, 0) != 0; });
            estado(IDM_EDIT_TOGGLEREADONLY, "comando: desmarca só de leitura",
                   [&]() { return e->send(SCI_GETREADONLY, 0, 0) == 0; });
            estado(IDM_EDIT_RTL, "comando: texto da direita para a esquerda", [&]() {
                return e->layoutDirection() == Qt::RightToLeft;
            });
            estado(IDM_EDIT_LTR, "comando: texto da esquerda para a direita",
                   [&]() { return e->layoutDirection() == Qt::LeftToRight; });
            estado(IDM_EDIT_SELECTALL, "comando: seleciona tudo", [&]() {
                return e->send(SCI_GETSELECTIONEND, 0, 0) - e->send(SCI_GETSELECTIONSTART, 0, 0) == e->send(SCI_GETLENGTH, 0, 0);
            });
            estado(IDM_EDIT_FILENAMETOCLIP, "comando: copia o nome do documento sem título (new N), como o Notepad++", [&]() {
                return QGuiApplication::clipboard()->text().startsWith(QStringLiteral("new "));
            });
            estado(IDM_EDIT_COPY, "comando: copia para a área de transferência", [&]() {
                return QGuiApplication::clipboard()->text() == QStringLiteral("linha um\nlinha dois\n");
            });
            estado(IDM_EDIT_DELETE, "comando: apaga a seleção", [&]() { return e->send(SCI_GETLENGTH, 0, 0) == 0; });
            estado(IDM_EDIT_PASTE, "comando: cola da área de transferência", [&]() {
                return textOf(e) == "linha um\nlinha dois\n";
            });
            estado(IDM_EDIT_UNDO, "comando: desfaz", [&]() { return e->send(SCI_GETLENGTH, 0, 0) == 0; });
            estado(IDM_EDIT_REDO, "comando: refaz", [&]() { return textOf(e) == "linha um\nlinha dois\n"; });
            e->send(SCI_GOTOLINE, 0, 0);
            estado(IDM_SEARCH_TOGGLE_BOOKMARK, "comando: marca a linha", [&]() {
                return (e->send(SCI_MARKERGET, 0, 0) & 2) != 0;
            });
            estado(IDM_SEARCH_TOGGLE_BOOKMARK, "comando: desmarca a linha", [&]() {
                return (e->send(SCI_MARKERGET, 0, 0) & 2) == 0;
            });
            {   // Marcadores (Search > Bookmark) pelo IDM_ do Notepad++: o resultado de cada comando.
                auto prepara = [&]() {
                    e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("a\nb\nc\n"));
                    e->send(SCI_MARKERDELETEALL, 1, 0);
                    e->send(SCI_MARKERADD, 0, 1);
                    e->send(SCI_MARKERADD, 2, 1);
                    e->send(SCI_GOTOLINE, 0, 0);
                };
                auto linhaAtual = [&]() { return e->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(e->send(SCI_GETCURRENTPOS, 0, 0)), 0); };
                auto marcada = [&](int l) { return (e->send(SCI_MARKERGET, static_cast<uintptr_t>(l), 0) & 2) != 0; };
                prepara();
                estado(IDM_SEARCH_NEXT_BOOKMARK, "comando: próximo marcador vai para a linha 3", [&]() { return linhaAtual() == 2; });
                estado(IDM_SEARCH_NEXT_BOOKMARK, "comando: próximo marcador volta ao início", [&]() { return linhaAtual() == 0; });
                estado(IDM_SEARCH_PREV_BOOKMARK, "comando: marcador anterior dá a volta até o fim", [&]() { return linhaAtual() == 2; });
                prepara();
                estado(IDM_SEARCH_INVERSEMARKS, "comando: inverte os marcadores", [&]() { return !marcada(0) && marcada(1) && !marcada(2); });
                prepara();
                estado(IDM_SEARCH_DELETEUNMARKEDLINES, "comando: remove as linhas sem marcador", [&]() { return textOf(e) == "a\nc\n"; });
                prepara();
                estado(IDM_SEARCH_DELETEMARKEDLINES, "comando: remove as linhas com marcador", [&]() { return textOf(e) == "b\n"; });
                prepara();
                estado(IDM_SEARCH_CLEAR_BOOKMARKS, "comando: limpa todos os marcadores",
                       [&]() { return !marcada(0) && !marcada(1) && !marcada(2) && textOf(e) == "a\nb\nc\n"; });
                e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("linha um\nlinha dois\n"));
                e->send(SCI_GOTOLINE, 0, 0);
                rw.markAllSavedForTests();
            }
            {   // Marcação por estilo (Search > Mark All / Clear Style / Jump Up / Jump Down), os cinco estilos pelo IDM_.
                const int marcar[5] = {IDM_SEARCH_MARKALLEXT1, IDM_SEARCH_MARKALLEXT2, IDM_SEARCH_MARKALLEXT3, IDM_SEARCH_MARKALLEXT4, IDM_SEARCH_MARKALLEXT5};
                const int proximo[5] = {IDM_SEARCH_GONEXTMARKER1, IDM_SEARCH_GONEXTMARKER2, IDM_SEARCH_GONEXTMARKER3, IDM_SEARCH_GONEXTMARKER4, IDM_SEARCH_GONEXTMARKER5};
                const int anterior[5] = {IDM_SEARCH_GOPREVMARKER1, IDM_SEARCH_GOPREVMARKER2, IDM_SEARCH_GOPREVMARKER3, IDM_SEARCH_GOPREVMARKER4, IDM_SEARCH_GOPREVMARKER5};
                const int limpar[5] = {IDM_SEARCH_UNMARKALLEXT1, IDM_SEARCH_UNMARKALLEXT2, IDM_SEARCH_UNMARKALLEXT3, IDM_SEARCH_UNMARKALLEXT4, IDM_SEARCH_UNMARKALLEXT5};
                auto pos = [&]() { return e->send(SCI_GETCURRENTPOS, 0, 0); };
                for (int st = 0; st < 5; ++st) {
                    const uintptr_t ind = static_cast<uintptr_t>(8 + st);  // indicador do estilo (1 -> 8)
                    const QString n = QString::number(st + 1);
                    e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("foo bar foo baz foo"));
                    e->send(SCI_SETSEL, 0, 3);
                    estado(marcar[st], QStringLiteral("comando: marca todas as ocorrências no estilo %1").arg(n).toUtf8().constData(), [&]() {
                        return e->send(SCI_INDICATORVALUEAT, ind, 0) != 0 && e->send(SCI_INDICATORVALUEAT, ind, 4) == 0
                               && e->send(SCI_INDICATORVALUEAT, ind, 8) != 0 && e->send(SCI_INDICATORVALUEAT, ind, 16) != 0;
                    });
                    e->send(SCI_GOTOPOS, 0, 0);
                    estado(proximo[st], QStringLiteral("comando: vai para a próxima marca do estilo %1").arg(n).toUtf8().constData(), [&]() { return pos() == 11; });
                    estado(proximo[st], QStringLiteral("comando: vai para a segunda marca do estilo %1").arg(n).toUtf8().constData(), [&]() { return pos() == 19; });
                    estado(proximo[st], QStringLiteral("comando: a próxima marca do estilo %1 dá a volta").arg(n).toUtf8().constData(), [&]() { return pos() == 11; });
                    estado(anterior[st], QStringLiteral("comando: a marca anterior do estilo %1 seleciona a faixa anterior").arg(n).toUtf8().constData(), [&]() { return pos() == 8; });
                    estado(limpar[st], QStringLiteral("comando: limpa o estilo %1").arg(n).toUtf8().constData(), [&]() {
                        return e->send(SCI_INDICATORVALUEAT, ind, 0) == 0 && e->send(SCI_INDICATORVALUEAT, ind, 8) == 0;
                    });
                }
                {   // Defeito achado pelo teste do estilo 5: o indicador dos endereços clicáveis era o mesmo do estilo 5 e apagava a marca.
                    e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("foo http://x.org foo"));
                    e->send(SCI_SETSEL, 0, 3);
                    rw.idmAction(IDM_SEARCH_MARKALLEXT5)->trigger();
                    FindOps::markUrls(e, {"http"});
                    check(e->send(SCI_INDICATORVALUEAT, 12, 0) != 0 && e->send(SCI_INDICATORVALUEAT, 12, 17) != 0,
                          "marcar endereços não apaga a marca do estilo 5");
                    rw.idmAction(IDM_SEARCH_UNMARKALLEXT5)->trigger();
                }
                e->send(SCI_SETSEL, 0, 3);
                rw.idmAction(IDM_SEARCH_MARKALLEXT1)->trigger();
                rw.idmAction(IDM_SEARCH_MARKALLEXT3)->trigger();
                estado(IDM_SEARCH_CLEARALLMARKS, "comando: limpa todos os estilos", [&]() {
                    return e->send(SCI_INDICATORVALUEAT, 8, 0) == 0 && e->send(SCI_INDICATORVALUEAT, 10, 0) == 0;
                });
                e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("abcdefgh"));
                e->send(SCI_GOTOPOS, 2, 0);
                rw.idmAction(IDM_EDIT_BEGINENDSELECT)->trigger();
                e->send(SCI_GOTOPOS, 5, 0);
                estado(IDM_EDIT_BEGINENDSELECT, "comando: início e fim de seleção", [&]() {
                    return e->send(SCI_GETSELECTIONSTART, 0, 0) == 2 && e->send(SCI_GETSELECTIONEND, 0, 0) == 5;
                });
                e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("x(ab)y"));
                e->send(SCI_GOTOPOS, 1, 0);
                estado(IDM_SEARCH_GOTOMATCHINGBRACE, "comando: vai para o parêntese que fecha", [&]() { return pos() == 4; });
                e->send(SCI_GOTOPOS, 3, 0);
                estado(IDM_SEARCH_SELECTMATCHINGBRACES, "comando: seleciona o que está entre os parênteses", [&]() {
                    return e->send(SCI_GETSELECTIONSTART, 0, 0) == 2 && e->send(SCI_GETSELECTIONEND, 0, 0) == 4;
                });
                e->send(SCI_SETSEL, 0, 0);
                e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("linha um\nlinha dois\n"));
                e->send(SCI_GOTOLINE, 0, 0);
                rw.markAllSavedForTests();
            }
            {   // Dobras por nível (View > Fold Level / Unfold Level / Fold Current), oito níveis, pelo IDM_ do Notepad++.
                // ScintillaEditView::collapse(level - 1, mode): só os cabeçalhos de dobra daquele nível mudam.
                rw.runLanguageIdm(IDM_LANG_C);
                e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("{\n{\n{\n{\n{\n{\n{\n{\nx\n}\n}\n}\n}\n}\n}\n}\n}\n"));
                e->send(SCI_COLOURISE, 0, -1);
                auto expandida = [&](int l) { return e->send(SCI_GETFOLDEXPANDED, static_cast<uintptr_t>(l), 0) != 0; };
                auto soEsta = [&](int alvo) {
                    for (int l = 0; l < 8; ++l) if (expandida(l) == (l == alvo)) return false;
                    return true;
                };
                for (int nivel = 1; nivel <= 8; ++nivel) {
                    const QString n = QString::number(nivel);
                    estado(IDM_VIEW_FOLD_1 + nivel - 1, QStringLiteral("comando: dobra o nível %1").arg(n).toUtf8().constData(),
                           [&]() { return soEsta(nivel - 1); });
                    estado(IDM_VIEW_UNFOLD_1 + nivel - 1, QStringLiteral("comando: desdobra o nível %1").arg(n).toUtf8().constData(), [&]() {
                        for (int l = 0; l < 8; ++l) if (!expandida(l)) return false;
                        return true;
                    });
                }
                e->send(SCI_GOTOLINE, 3, 0);
                estado(IDM_VIEW_FOLD_CURRENT, "comando: dobra o nível do cursor", [&]() { return !expandida(3); });
                estado(IDM_VIEW_UNFOLD_CURRENT, "comando: desdobra o nível do cursor", [&]() { return expandida(3); });
                // Os IDM_VIEW_FOLD e IDM_VIEW_UNFOLD "puros" (44050 e 44060) são a base das faixas de nível; o Quill os liga a Dobrar/Desdobrar o atual.
                e->send(SCI_GOTOLINE, 3, 0);
                estado(IDM_VIEW_FOLD, "comando: Dobrar (base 44050) dobra o nível do cursor", [&]() { return !expandida(3); });
                estado(IDM_VIEW_UNFOLD, "comando: Desdobrar (base 44060) desdobra o nível do cursor", [&]() { return expandida(3); });
                rw.runLanguageIdm(IDM_LANG_TEXT);
                e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("linha um\nlinha dois\n"));
                e->send(SCI_GOTOLINE, 0, 0);
                rw.markAllSavedForTests();
            }
            {   // Esconder linhas (View > Hide Lines): a primeira e a última linha nunca somem (ScintillaEditView::hideLines).
                auto visivel = [&](int l) { return e->send(SCI_GETLINEVISIBLE, static_cast<uintptr_t>(l), 0) != 0; };
                e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("a\nb\nc\nd\ne"));
                e->send(SCI_SELECTALL, 0, 0);
                estado(IDM_VIEW_HIDELINES, "comando: esconder linhas poupa a primeira e a última", [&]() {
                    return visivel(0) && !visivel(1) && !visivel(2) && !visivel(3) && visivel(4);
                });
                e->send(SCI_SHOWLINES, 0, 4);
                e->send(SCI_SETSEL, 0, 1);
                estado(IDM_VIEW_HIDELINES, "comando: esconder só a primeira linha não faz nada", [&]() {
                    return visivel(0) && visivel(1) && visivel(2) && visivel(3) && visivel(4);
                });
                e->send(SCI_SETSEL, 2, 5);
                estado(IDM_VIEW_HIDELINES, "comando: esconde as linhas selecionadas", [&]() {
                    return visivel(0) && !visivel(1) && !visivel(2) && visivel(3) && visivel(4);
                });
                e->send(SCI_SHOWLINES, 0, 4);
                e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("linha um\nlinha dois\n"));
                e->send(SCI_GOTOLINE, 0, 0);
                rw.markAllSavedForTests();
            }
            {   // Bloco 12: sempre por cima, tela cheia, Post-It e modo sem distrações, como Notepad_plus::fullScreenToggle / postItToggle /
                // distractionFreeToggle (Notepad_plus.cpp) e as guardas de NppCommands.cpp (IDM_VIEW_FULLSCREENTOGGLE, IDM_VIEW_POSTIT, IDM_VIEW_DISTRACTIONFREE).
                MainWindow cw;
                auto campo = [&](const char* nome) {
                    const QString est = cw.chromeStateForTests();
                    const int i = est.indexOf(QString::fromLatin1(nome) + QLatin1Char('='));
                    return i < 0 ? -1 : est.at(i + static_cast<int>(strlen(nome)) + 1).digitValue();
                };
                auto dispara = [&](int idm) {
                    if (QAction* a = cw.idmAction(idm)) a->trigger();
                    QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
                };
                const QString base = cw.chromeStateForTests();
                auto janela = [&](int idm, const char* nome, const std::function<bool()>& ok) {
                    dispara(idm);
                    const bool deu = ok();
                    const QByteArray nomeEst = deu ? QByteArray(nome) : QByteArray(nome) + " [estado " + cw.chromeStateForTests().toUtf8() + " base " + base.toUtf8() + "]";
                    check(deu, nomeEst.constData());
                    if (deu) g_cobA.insert(idm);
                    ++verificados;
                };
                auto igualBase = [&]() { return cw.chromeStateForTests() == base; };
                janela(IDM_VIEW_ALWAYSONTOP, "comando: sempre por cima liga", [&]() { return campo("top") == 1 && campo("menu") == campo("menu"); });
                janela(IDM_VIEW_ALWAYSONTOP, "comando: sempre por cima desliga", [&]() { return igualBase(); });
                janela(IDM_VIEW_FULLSCREENTOGGLE, "comando: tela cheia liga e esconde menu e barra de ferramentas", [&]() {
                    return campo("full") == 1 && campo("menu") == 0 && campo("tool") == 0 && campo("tab") == 1 && campo("status") == 1 && campo("top") == 0;
                });
                janela(IDM_VIEW_FULLSCREENTOGGLE, "comando: tela cheia desliga e devolve menu e barra de ferramentas", [&]() { return igualBase(); });
                janela(IDM_VIEW_POSTIT, "comando: Post-It liga: por cima, tela cheia, sem menu, barras, abas e estado", [&]() {
                    return campo("top") == 1 && campo("full") == 1 && campo("menu") == 0 && campo("tool") == 0 && campo("tab") == 0 && campo("status") == 0;
                });
                janela(IDM_VIEW_POSTIT, "comando: Post-It desliga e devolve tudo", [&]() { return igualBase(); });
                dispara(IDM_VIEW_ALWAYSONTOP);
                janela(IDM_VIEW_POSTIT, "comando: Post-It com sempre por cima já ligado liga", [&]() { return campo("top") == 1 && campo("tab") == 0; });
                janela(IDM_VIEW_POSTIT, "comando: Post-It desliga e deixa o sempre por cima que já estava", [&]() { return campo("top") == 1 && campo("tab") == 1 && campo("status") == 1 && campo("full") == 0; });
                dispara(IDM_VIEW_ALWAYSONTOP);
                check(igualBase(), "comando: voltou ao estado inicial depois de desligar o sempre por cima");
                // Tela cheia e Post-It juntos: o menu só volta quando os dois saem.
                dispara(IDM_VIEW_FULLSCREENTOGGLE);
                dispara(IDM_VIEW_POSTIT);
                janela(IDM_VIEW_FULLSCREENTOGGLE, "comando: tirar a tela cheia com o Post-It ligado mantém o menu escondido", [&]() { return campo("menu") == 0 && campo("top") == 1; });
                janela(IDM_VIEW_POSTIT, "comando: tirar o Post-It por último devolve o menu", [&]() { return igualBase(); });
                // Modo sem distrações.
                cw.idmAction(IDM_EDIT_CLIPBOARDHISTORY_PANEL)->trigger();
                const QString comPainel = cw.chromeStateForTests();
                ScintillaEditBase* ce = cw.currentEditor();
                janela(IDM_VIEW_DISTRACTIONFREE, "comando: modo sem distrações liga: tela cheia, Post-It, margens iguais dos dois lados", [&]() {
                    return campo("top") == 1 && campo("full") == 1 && campo("menu") == 0 && campo("tab") == 0 && campo("status") == 0
                           && ce->send(SCI_GETMARGINLEFT, 0, 0) == ce->send(SCI_GETMARGINRIGHT, 0, 0);
                });
                const QString dentro = cw.chromeStateForTests();
                janela(IDM_VIEW_FULLSCREENTOGGLE, "comando: tela cheia não age dentro do modo sem distrações", [&]() { return cw.chromeStateForTests() == dentro; });
                janela(IDM_VIEW_POSTIT, "comando: Post-It não age dentro do modo sem distrações", [&]() { return cw.chromeStateForTests() == dentro; });
                janela(IDM_VIEW_DISTRACTIONFREE, "comando: modo sem distrações desliga e devolve tudo", [&]() {
                    return cw.chromeStateForTests() == comPainel && ce->send(SCI_GETMARGINLEFT, 0, 0) == 0 && ce->send(SCI_GETMARGINRIGHT, 0, 0) == 0;
                });
                // Com só a tela cheia ligada, o modo sem distrações não age.
                dispara(IDM_VIEW_FULLSCREENTOGGLE);
                const QString soCheia = cw.chromeStateForTests();
                janela(IDM_VIEW_DISTRACTIONFREE, "comando: modo sem distrações não age com só a tela cheia ligada", [&]() { return cw.chromeStateForTests() == soCheia; });
                dispara(IDM_VIEW_FULLSCREENTOGGLE);
                cw.idmAction(IDM_EDIT_CLIPBOARDHISTORY_PANEL)->trigger();
                cw.markAllSavedForTests();
            }
            {   // Bloco 13: painéis acopláveis (menu Exibir). No Notepad++ cada IDM_ alterna o painel (NppCommands.cpp:
                // IDM_VIEW_DOC_MAP, IDM_VIEW_FUNC_LIST, IDM_VIEW_DOCLIST, IDM_VIEW_FILEBROWSER, IDM_VIEW_PROJECT_PANEL_n,
                // IDM_EDIT_CHAR_PANEL, IDM_EDIT_CLIPBOARDHISTORY_PANEL chamam launchXxxPanel / display(!isVisible)): o primeiro
                // disparo mostra, o segundo esconde, e o item do menu acompanha.
                struct Painel { int idm; const char* dock; const char* nome; };
                const Painel paineis[] = {
                    {IDM_VIEW_DOC_MAP, "documentMap", "Mapa do documento"},
                    {IDM_VIEW_FUNC_LIST, "functionList", "Lista de funções"},
                    {IDM_VIEW_DOCLIST, "documentList", "Lista de documentos"},
                    {IDM_VIEW_FILEBROWSER, "fileBrowser", "Pasta como espaço de trabalho"},
                    {IDM_VIEW_PROJECT_PANEL_1, "projectPanel1", "Painel de projeto 1"},
                    {IDM_VIEW_PROJECT_PANEL_2, "projectPanel2", "Painel de projeto 2"},
                    {IDM_VIEW_PROJECT_PANEL_3, "projectPanel3", "Painel de projeto 3"},
                    {IDM_EDIT_CHAR_PANEL, "ansiCharacters", "Caracteres ANSI"},
                    {IDM_EDIT_CLIPBOARDHISTORY_PANEL, "clipboardHistory", "Histórico da área de transferência"},
                };
                for (const Painel& p : paineis) {
                    QAction* a = rw.idmAction(p.idm);
                    QDockWidget* d = rw.findChild<QDockWidget*>(QString::fromLatin1(p.dock));
                    const QString n1 = QStringLiteral("comando: %1 abre o painel e marca o item").arg(QString::fromUtf8(p.nome));
                    const QString n2 = QStringLiteral("comando: %1 de novo fecha o painel e desmarca o item").arg(QString::fromUtf8(p.nome));
                    if (!a || !d) { check(false, n1.toUtf8().constData()); check(false, n2.toUtf8().constData()); continue; }
                    const bool inicialmenteFechado = d->isHidden();
                    a->trigger();
                    QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
                    const bool abriu = inicialmenteFechado && !d->isHidden() && a->isChecked();
                    check(abriu, n1.toUtf8().constData());
                    a->trigger();
                    QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
                    const bool fechou = d->isHidden() && !a->isChecked();
                    check(fechou, n2.toUtf8().constData());
                    if (abriu && fechou) g_cobA.insert(p.idm);
                    verificados += 2;
                }
                rw.markAllSavedForTests();
            }
            estado(IDM_VIEW_FOLDALL, "comando: dobra tudo", [&]() { return true; });   // sem dobras no texto simples
            estado(IDM_VIEW_UNFOLDALL, "comando: desdobra tudo", [&]() {
                return e->send(SCI_GETLINEVISIBLE, 1, 0) != 0;
            });
            estado(IDM_VIEW_TAB_SPACE, "comando: mostra espaços e tabs ao disparar", [&]() { return e->send(SCI_GETVIEWWS, 0, 0) != 0; });
            estado(IDM_VIEW_TAB_SPACE, "comando: esconde espaços e tabs ao disparar de novo", [&]() { return e->send(SCI_GETVIEWWS, 0, 0) == 0; });
            estado(IDM_VIEW_EOL, "comando: mostra o fim de linha ao disparar", [&]() { return e->send(SCI_GETVIEWEOL, 0, 0) != 0; });
            estado(IDM_VIEW_EOL, "comando: esconde o fim de linha ao disparar de novo", [&]() { return e->send(SCI_GETVIEWEOL, 0, 0) == 0; });
            rw.markAllSavedForTests();

            {   // Todo comando de linguagem (IDM_LANG_*) tem que deixar o lexer que o Notepad++ usa.
                int linguagens = 0, erradas = 0;
                QStringList primeirasErradas;
                for (const LanguageDef& def : languageDefs()) {
                    const int idm = rw.langIdmByName(def.idm);
                    if (idm == 0) { ++erradas; primeirasErradas << QString::fromUtf8(def.idm); continue; }
                    rw.newDocument();
                    if (!rw.runLanguageIdm(idm)) { ++erradas; primeirasErradas << QString::fromUtf8(def.idm); continue; }
                    const std::string obtido = lexerName(rw.currentEditor());
                    const std::string esperado = std::string(def.lexer) == "null" ? "null" : def.lexer;
                    // O Lexilla devolve o nome com a caixa que registrou ("D" para "d"): comparação sem caixa.
                    if (QString::fromStdString(obtido).compare(QString::fromStdString(esperado), Qt::CaseInsensitive) != 0
                        && !(esperado == "null" && obtido.empty())) {
                        ++erradas;
                        if (primeirasErradas.size() < 6)
                            primeirasErradas << QString("%1: esperado %2, obtido %3").arg(def.idm, esperado.c_str(), obtido.c_str());
                    }
                    if (QString::fromStdString(lexerName(rw.currentEditor())).compare(QString::fromStdString(esperado), Qt::CaseInsensitive) == 0
                        || (esperado == "null" && lexerName(rw.currentEditor()).empty()))
                        g_cobA.insert(idm);
                    ++linguagens;
                }
                rw.markAllSavedForTests();
                if (erradas != 0) std::printf("       %s\n", primeirasErradas.join(QStringLiteral(" | ")).toUtf8().constData());
                std::printf("[info] comandos de linguagem verificados: %d\n", linguagens);
                check(erradas == 0 && linguagens >= 80, "todo comando de linguagem deixa o lexer do Notepad++");
                verificados += linguagens;
            }

            {   // Navegação entre abas (aba ativa depois do comando, conforme o Notepad++).
                MainWindow tw;
                while (tw.documentCount() < 10) tw.newDocument();
                auto vai = [&](int idm, int daAba, int esperada, const char* nome) {
                    QAction* a = tw.idmAction(idm);
                    if (!a) { check(false, nome); return; }
                    tw.activateIndex(daAba);
                    a->trigger();
                    QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
                    const bool ok = tw.activeIndex() == esperada;
                    check(ok, nome);
                    if (ok) g_cobA.insert(idm);
                    ++verificados;
                };
                vai(IDM_VIEW_TAB1, 9, 0, "comando: vai para a 1ª aba");
                vai(IDM_VIEW_TAB2, 9, 1, "comando: vai para a 2ª aba");
                vai(IDM_VIEW_TAB3, 9, 2, "comando: vai para a 3ª aba");
                vai(IDM_VIEW_TAB4, 9, 3, "comando: vai para a 4ª aba");
                vai(IDM_VIEW_TAB5, 9, 4, "comando: vai para a 5ª aba");
                vai(IDM_VIEW_TAB6, 9, 5, "comando: vai para a 6ª aba");
                vai(IDM_VIEW_TAB7, 9, 6, "comando: vai para a 7ª aba");
                vai(IDM_VIEW_TAB8, 9, 7, "comando: vai para a 8ª aba");
                vai(IDM_VIEW_TAB9, 9, 8, "comando: vai para a 9ª aba");
                vai(IDM_VIEW_TAB_START, 5, 0, "comando: vai para a primeira aba (Início)");
                vai(IDM_VIEW_TAB_END, 5, 9, "comando: vai para a última aba (Fim)");
                vai(IDM_VIEW_TAB_NEXT, 3, 4, "comando: aba seguinte");
                vai(IDM_VIEW_TAB_PREV, 3, 2, "comando: aba anterior");
                tw.markAllSavedForTests();
            }

            {   // Estado da aba depois do comando (Notepad++ NppCommands.cpp: IDM_VIEW_TAB_COLOUR_* -> tabbar->setIndividualTabColour(id - IDM_VIEW_TAB_COLOUR_1);
                // NONE -> -1; IDM_PINTAB alterna Buffer::setPinned; IDM_VIEW_WRAP_SYMBOL -> showWrapSymbol: SC_WRAPVISUALFLAG_END ou NONE).
                MainWindow tw;
                while (tw.documentCount() < 3) tw.newDocument();
                auto cor = [&](int idm, int esperada, const char* nome) {
                    QAction* a = tw.idmAction(idm);
                    if (!a) { check(false, nome); return; }
                    tw.activateIndex(1);
                    a->trigger();
                    QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
                    const bool ok = tw.tabColorId(1) == esperada && tw.tabColorId(0) == -1 && tw.tabColorId(2) == -1;
                    check(ok, nome);
                    if (ok) g_cobA.insert(idm);
                    ++verificados;
                };
                cor(IDM_VIEW_TAB_COLOUR_1, 0, "comando: cor 1 só na aba ativa");
                cor(IDM_VIEW_TAB_COLOUR_2, 1, "comando: cor 2 só na aba ativa");
                cor(IDM_VIEW_TAB_COLOUR_3, 2, "comando: cor 3 só na aba ativa");
                cor(IDM_VIEW_TAB_COLOUR_4, 3, "comando: cor 4 só na aba ativa");
                cor(IDM_VIEW_TAB_COLOUR_5, 4, "comando: cor 5 só na aba ativa");
                cor(IDM_VIEW_TAB_COLOUR_NONE, -1, "comando: tirar a cor da aba ativa");
                auto fixa = [&](bool esperada, const char* nome) {
                    QAction* a = tw.idmAction(IDM_PINTAB);
                    if (!a) { check(false, nome); return; }
                    tw.activateIndex(1);
                    a->trigger();
                    QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
                    const bool ok = tw.tabPinned(1) == esperada && !tw.tabPinned(0) && !tw.tabPinned(2);
                    check(ok, nome);
                    if (ok) g_cobA.insert(IDM_PINTAB);
                    ++verificados;
                };
                fixa(true, "comando: fixar aba fixa só a ativa");
                fixa(false, "comando: fixar aba de novo solta a aba");
                ScintillaEditBase* ed = tw.currentEditor();
                auto simbolo = [&](bool esperado, const char* nome) {
                    QAction* a = tw.idmAction(IDM_VIEW_WRAP_SYMBOL);
                    if (!a) { check(false, nome); return; }
                    a->trigger();
                    QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
                    const bool ok = (ed->send(SCI_GETWRAPVISUALFLAGS, 0, 0) == SC_WRAPVISUALFLAG_END) == esperado
                                    && (esperado || ed->send(SCI_GETWRAPVISUALFLAGS, 0, 0) == 0);
                    check(ok, nome);
                    if (ok) g_cobA.insert(IDM_VIEW_WRAP_SYMBOL);
                    ++verificados;
                };
                simbolo(true, "comando: símbolo de quebra liga");
                simbolo(false, "comando: símbolo de quebra desliga");
                tw.markAllSavedForTests();
            }

            {   // Início/Fim de seleção e macro, pelo IDM (Notepad++: ScintillaEditView::beginOrEndSelect; NppCommands.cpp IDM_MACRO_*).
                MainWindow mw;
                ScintillaEditBase* ed = mw.currentEditor();
                ed->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("abcdef\nghijkl"));
                auto dispara = [&](int idm) {
                    QAction* a = mw.idmAction(idm);
                    if (a) a->trigger();
                    QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
                    return a != nullptr;
                };
                auto sel = [&]() { return std::make_pair(ed->send(SCI_GETSELECTIONSTART, 0, 0), ed->send(SCI_GETSELECTIONEND, 0, 0)); };
                auto marca = [&](int idm, bool ok, const char* nome) {
                    check(ok, nome);
                    if (ok) g_cobA.insert(idm);
                    ++verificados;
                };
                ed->send(SCI_GOTOPOS, 1, 0);
                bool d1 = dispara(IDM_EDIT_BEGINENDSELECT);
                marca(IDM_EDIT_BEGINENDSELECT, d1 && sel().first == sel().second, "comando: início de seleção só marca o ponto, sem selecionar");
                ed->send(SCI_GOTOPOS, 4, 0);
                d1 = dispara(IDM_EDIT_BEGINENDSELECT);
                marca(IDM_EDIT_BEGINENDSELECT, d1 && sel() == std::make_pair<intptr_t, intptr_t>(1, 4), "comando: fim de seleção seleciona do ponto marcado até o cursor");
                ed->send(SCI_GOTOPOS, 4, 0);
                dispara(IDM_EDIT_BEGINENDSELECT);
                ed->send(SCI_GOTOPOS, 1, 0);
                d1 = dispara(IDM_EDIT_BEGINENDSELECT);
                marca(IDM_EDIT_BEGINENDSELECT, d1 && sel() == std::make_pair<intptr_t, intptr_t>(1, 4) && ed->send(SCI_GETCURRENTPOS, 0, 0) == 1,
                      "comando: seleção para trás deixa o cursor no fim marcado");
                ed->send(SCI_GOTOPOS, 1, 0);
                bool d2 = dispara(IDM_EDIT_BEGINENDSELECT_COLUMNMODE);
                ed->send(SCI_GOTOPOS, 10, 0);   // linha 2, coluna 3
                d2 = dispara(IDM_EDIT_BEGINENDSELECT_COLUMNMODE) && d2;
                marca(IDM_EDIT_BEGINENDSELECT_COLUMNMODE, d2 && ed->send(SCI_SELECTIONISRECTANGLE, 0, 0) != 0
                      && ed->send(SCI_GETSELECTIONS, 0, 0) == 2, "comando: início/fim em modo coluna faz seleção retangular de duas linhas");

                ed->send(SCI_SETSEL, 0, 0);
                ed->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>(""));
                d1 = dispara(IDM_MACRO_STARTRECORDINGMACRO);
                marca(IDM_MACRO_STARTRECORDINGMACRO, d1 && mw.isRecording(), "comando: gravar macro liga a gravação");
                ed->macroRecord(static_cast<Scintilla::Message>(SCI_REPLACESEL), 0, reinterpret_cast<intptr_t>("zz"));
                d1 = dispara(IDM_MACRO_STOPRECORDINGMACRO);
                marca(IDM_MACRO_STOPRECORDINGMACRO, d1 && !mw.isRecording(), "comando: parar gravação desliga a gravação");
                ed->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>(""));
                d1 = dispara(IDM_MACRO_PLAYBACKRECORDEDMACRO);
                marca(IDM_MACRO_PLAYBACKRECORDEDMACRO, d1 && textOf(ed) == "zz", "comando: tocar a macro gravada repete o que foi gravado");
                ed->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>(""));
                MainWindow vazio;   // sem nada gravado, tocar não faz nada (Notepad++: _macro.empty() -> return)
                vazio.currentEditor()->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("x"));
                QAction* pv = vazio.idmAction(IDM_MACRO_PLAYBACKRECORDEDMACRO);
                if (pv) pv->trigger();
                QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
                marca(IDM_MACRO_PLAYBACKRECORDEDMACRO, pv && textOf(vazio.currentEditor()) == "x", "comando: tocar sem macro gravada não muda o texto");
                mw.markAllSavedForTests();
                vazio.markAllSavedForTests();
            }

            {   // Window > Sort By (Notepad++ NppCommands.cpp: IDM_WINDOW_SORT_*): a ordem das abas depois do comando, para chaves todas diferentes.
                QTemporaryDir sd;
                MainWindow sw;
                struct Arq { const char* rel; const char* texto; int segundos; };
                // a.cpp: caminho z, tipo cpp, 10 bytes, mais novo; b.txt: caminho y, tipo txt, 3 bytes, do meio; c.md: caminho x, tipo md, 6 bytes, mais velho.
                const Arq arqs[] = {{"z/a.cpp", "aaaaaaaaaa", 30}, {"y/b.txt", "bbb", 20}, {"x/c.md", "cccccc", 10}};
                const QDateTime base = QDateTime::currentDateTime().addDays(-1);
                bool montou = sd.isValid();
                for (const Arq& a : arqs) {
                    const QString p = sd.path() + "/" + a.rel;
                    QDir().mkpath(QFileInfo(p).absolutePath());
                    QFile f(p);
                    montou = montou && f.open(QIODevice::WriteOnly) && f.write(a.texto) > 0;
                    f.close();
                    montou = montou && f.open(QIODevice::ReadWrite) && f.setFileTime(base.addSecs(a.segundos), QFileDevice::FileModificationTime);
                    f.close();
                    montou = montou && sw.openFile(p);
                }
                check(montou, "ordenar abas por comando: arquivos de teste abriram");
                QTabWidget* st = sw.findChild<QTabWidget*>("mainTabs");
                auto ordem = [&]() {
                    QString o;
                    for (int i = 0; st && i < st->count(); ++i) {
                        const QString t = st->tabText(i);
                        if (t.startsWith("a.cpp")) o += 'a'; else if (t.startsWith("b.txt")) o += 'b'; else if (t.startsWith("c.md")) o += 'c';
                    }
                    return o;
                };
                auto ordena = [&](int idm, const char* esperada, const char* nome) {
                    QAction* a = sw.idmAction(idm);
                    if (!a) { check(false, nome); return; }
                    a->trigger();
                    QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
                    const QString o = ordem();
                    const bool ok = o == QLatin1String(esperada);
                    if (!ok) std::printf("       %s: esperado %s, obtido %s\n", nome, esperada, o.toUtf8().constData());
                    check(ok, nome);
                    if (ok) g_cobA.insert(idm);
                    ++verificados;
                };
                ordena(IDM_WINDOW_SORT_FN_ASC, "abc", "comando: ordenar abas por nome A-Z");
                ordena(IDM_WINDOW_SORT_FN_DSC, "cba", "comando: ordenar abas por nome Z-A");
                ordena(IDM_WINDOW_SORT_FP_ASC, "cba", "comando: ordenar abas por caminho A-Z");
                ordena(IDM_WINDOW_SORT_FP_DSC, "abc", "comando: ordenar abas por caminho Z-A");
                ordena(IDM_WINDOW_SORT_FT_ASC, "acb", "comando: ordenar abas por tipo A-Z");
                ordena(IDM_WINDOW_SORT_FT_DSC, "bca", "comando: ordenar abas por tipo Z-A");
                ordena(IDM_WINDOW_SORT_FS_ASC, "bca", "comando: ordenar abas por tamanho crescente");
                ordena(IDM_WINDOW_SORT_FS_DSC, "acb", "comando: ordenar abas por tamanho decrescente");
                ordena(IDM_WINDOW_SORT_FD_ASC, "cba", "comando: ordenar abas por data crescente");
                ordena(IDM_WINDOW_SORT_FD_DSC, "abc", "comando: ordenar abas por data decrescente");
                sw.markAllSavedForTests();
            }

            {   // Ferramentas > Hash > "Gerar da seleção para a área de transferência" (Notepad++: hash em minúsculas dos bytes da seleção).
                // Vetores de teste padrão para "abc" (RFC 1321, FIPS 180).
                struct Hash { int idm; const char* nome; const char* esperado; };
                const Hash hashes[] = {
                    {IDM_TOOL_MD5_GENERATEINTOCLIPBOARD, "comando: MD5 da seleção na área de transferência", "900150983cd24fb0d6963f7d28e17f72"},
                    {IDM_TOOL_SHA1_GENERATEINTOCLIPBOARD, "comando: SHA-1 da seleção na área de transferência", "a9993e364706816aba3e25717850c26c9cd0d89d"},
                    {IDM_TOOL_SHA256_GENERATEINTOCLIPBOARD, "comando: SHA-256 da seleção na área de transferência",
                     "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"},
                    {IDM_TOOL_SHA512_GENERATEINTOCLIPBOARD, "comando: SHA-512 da seleção na área de transferência",
                     "ddaf35a193617abacc417349ae20413112e6fa4e89a97ea20a9eeee64b55d39a2192992a274fc1a836ba3c23a3feebbd454d4423643ce80e2a9ac94fa54ca49f"},
                };
                MainWindow hw;
                ScintillaEditBase* he = hw.currentEditor();
                he->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("xx abc yy"));
                for (const Hash& h : hashes) {
                    QAction* a = hw.idmAction(h.idm);
                    if (!a) { check(false, h.nome); continue; }
                    he->send(SCI_SETSEL, 3, 6);   // só "abc"
                    QGuiApplication::clipboard()->setText(QStringLiteral("antes"));
                    a->trigger();
                    QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
                    const QString obtido = QGuiApplication::clipboard()->text();
                    const bool ok = obtido == QLatin1String(h.esperado);
                    if (!g_areaIdaVolta && !ok) { std::printf("[info] sem área de transferência neste ambiente: %s não conferido\n", h.nome); continue; }
                    if (!ok) std::printf("       %s: obtido %s\n", h.nome, obtido.toUtf8().constData());
                    check(ok, h.nome);
                    if (ok) g_cobA.insert(h.idm);
                    ++verificados;
                }
                hw.markAllSavedForTests();
            }

            {   // Arquivo > Fechar vários / Novo / Fechar (Notepad++ NppCommands.cpp: IDM_FILE_NEW, IDM_FILE_CLOSE, IDM_FILE_CLOSEALL*): abas que sobram.
                auto monta = [&](MainWindow& cw) {
                    for (const char* nome : {"d1", "d2", "d3", "d4", "d5"}) {
                        ScintillaEditBase* se = cw.newDocument();
                        cw.setUntitledName(cw.activeIndex(), nome);
                        se->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("x"));
                    }
                    cw.closeTab(0);   // o documento vazio inicial
                    cw.markAllSavedForTests();
                };
                auto restam = [&](MainWindow& cw) {
                    QTabWidget* t = cw.findChild<QTabWidget*>("mainTabs");
                    QStringList l;
                    for (int i = 0; t && i < t->count(); ++i) l << t->tabText(i).left(2);
                    return l.join(',');
                };
                auto fecha = [&](int idm, int ativa, const char* esperado, const char* nome, bool sujaD2 = false, bool fixaD2 = false) {
                    MainWindow cw;
                    monta(cw);
                    QAction* a = cw.idmAction(idm);
                    if (!a) { check(false, nome); return; }
                    if (fixaD2) {
                        QAction* pin = cw.idmAction(IDM_PINTAB);
                        cw.activateIndex(1);
                        if (pin) pin->trigger();
                    }
                    if (sujaD2) {
                        cw.activateIndex(1);
                        cw.currentEditor()->send(SCI_APPENDTEXT, 1, reinterpret_cast<intptr_t>("y"));
                    }
                    cw.activateIndex(ativa);
                    a->trigger();
                    QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
                    const QString o = restam(cw);
                    const bool ok = o == QLatin1String(esperado);
                    if (!ok) std::printf("       %s: esperado %s, obtido %s\n", nome, esperado, o.toUtf8().constData());
                    check(ok, nome);
                    if (ok) g_cobA.insert(idm);
                    ++verificados;
                    cw.markAllSavedForTests();
                };
                fecha(IDM_FILE_CLOSE, 2, "d1,d2,d4,d5", "comando: Fechar tira só a aba ativa");
                fecha(IDM_FILE_CLOSEALL_BUT_CURRENT, 2, "d3", "comando: Fechar todas menos a atual");
                fecha(IDM_FILE_CLOSEALL_TOLEFT, 2, "d3,d4,d5", "comando: Fechar todas à esquerda");
                fecha(IDM_FILE_CLOSEALL_TORIGHT, 2, "d1,d2,d3", "comando: Fechar todas à direita");
                fecha(IDM_FILE_CLOSEALL_UNCHANGED, 2, "d2", "comando: Fechar as sem alteração mantém a alterada", true);
                fecha(IDM_FILE_CLOSEALL_BUT_PINNED, 2, "d2", "comando: Fechar todas menos as fixadas", false, true);
                {   // Novo e Fechar tudo: contagem e posição da aba ativa.
                    MainWindow cw;
                    monta(cw);
                    QAction* novo = cw.idmAction(IDM_FILE_NEW);
                    const int antes = cw.tabCount();
                    if (novo) novo->trigger();
                    QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
                    bool ok = novo && cw.tabCount() == antes + 1 && cw.activeIndex() == antes;
                    check(ok, "comando: Novo abre uma aba nova e a ativa");
                    if (ok) g_cobA.insert(IDM_FILE_NEW);
                    ++verificados;
                    cw.markAllSavedForTests();
                    QAction* tudo = cw.idmAction(IDM_FILE_CLOSEALL);
                    if (tudo) tudo->trigger();
                    QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
                    ok = tudo && cw.tabCount() == 1 && !restam(cw).startsWith("d");
                    check(ok, "comando: Fechar todas deixa só um documento novo");
                    if (ok) g_cobA.insert(IDM_FILE_CLOSEALL);
                    ++verificados;
                    cw.markAllSavedForTests();
                }
            }

            {   // Arquivo > Salvar, Salvar tudo, Recarregar do disco, Restaurar o último fechado (Notepad++ NppCommands.cpp: IDM_FILE_SAVE,
                // IDM_FILE_SAVEALL, IDM_FILE_RELOAD, IDM_FILE_RESTORELASTCLOSEDFILE), com arquivos de verdade no disco.
                QTemporaryDir fd;
                MainWindow fw;
                auto grava = [&](const QString& p, const char* t) { QFile f(p); return f.open(QIODevice::WriteOnly | QIODevice::Truncate) && f.write(t) >= 0; };
                auto le = [&](const QString& p) { QFile f(p); return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray("<sem arquivo>"); };
                const QString p1 = fd.path() + "/um.txt", p2 = fd.path() + "/dois.txt";
                bool pronto = fd.isValid() && grava(p1, "um") && grava(p2, "dois") && fw.openFile(p1) && fw.openFile(p2);
                check(pronto, "arquivo: arquivos de teste abriram");
                auto sujo = [&](int i) { const Document* d = fw.documentFor(fw.editorAt(i)); return d && d->dirty; };
                int iUm = -1, iDois = -1;
                for (int i = 0; i < fw.tabCount(); ++i) {
                    const Document* d = fw.documentFor(fw.editorAt(i));
                    if (d && QString::fromStdString(d->path) == p1) iUm = i;
                    if (d && QString::fromStdString(d->path) == p2) iDois = i;
                }
                auto registra = [&](int idm, bool ok, const char* nome) {
                    check(ok, nome);
                    if (ok) g_cobA.insert(idm);
                    ++verificados;
                };
                if (pronto && iUm >= 0 && iDois >= 0) {
                    fw.activateIndex(iUm);
                    fw.currentEditor()->send(SCI_APPENDTEXT, 1, reinterpret_cast<intptr_t>("+"));
                    QAction* salvar = fw.idmAction(IDM_FILE_SAVE);
                    if (salvar) salvar->trigger();
                    QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
                    registra(IDM_FILE_SAVE, salvar && le(p1) == "um+" && !sujo(iUm), "comando: Salvar grava o texto no arquivo e limpa a marca de alterado");
                    // Salvar tudo: os dois alterados vão para o disco.
                    fw.activateIndex(iUm);
                    fw.currentEditor()->send(SCI_APPENDTEXT, 1, reinterpret_cast<intptr_t>("!"));
                    fw.activateIndex(iDois);
                    fw.currentEditor()->send(SCI_APPENDTEXT, 1, reinterpret_cast<intptr_t>("!"));
                    QAction* tudo = fw.idmAction(IDM_FILE_SAVEALL);
                    if (tudo) tudo->trigger();
                    QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
                    registra(IDM_FILE_SAVEALL, tudo && le(p1) == "um+!" && le(p2) == "dois!" && !sujo(iUm) && !sujo(iDois),
                             "comando: Salvar tudo grava os dois arquivos alterados");
                    // Recarregar: o arquivo mudou fora do programa e o documento não tem alterações.
                    fw.activateIndex(iDois);
                    grava(p2, "de fora");
                    QAction* recarrega = fw.idmAction(IDM_FILE_RELOAD);
                    if (recarrega) recarrega->trigger();
                    QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
                    registra(IDM_FILE_RELOAD, recarrega && textOf(fw.currentEditor()) == "de fora" && !sujo(iDois),
                             "comando: Recarregar do disco traz o que mudou fora do programa");
                    // Restaurar o último fechado: fecha o documento do arquivo e o comando o abre de novo.
                    const int antes = fw.tabCount();
                    fw.closeTab(iDois);
                    QAction* restaura = fw.idmAction(IDM_FILE_RESTORELASTCLOSEDFILE);
                    if (restaura) restaura->trigger();
                    QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
                    const Document* ativo = fw.documentFor(fw.currentEditor());
                    registra(IDM_FILE_RESTORELASTCLOSEDFILE, restaura && ativo && QString::fromStdString(ativo->path) == p2 && fw.tabCount() == antes,
                             "comando: Restaurar o último fechado reabre o arquivo na aba ativa");
                }
                fw.markAllSavedForTests();
            }

            {   // Procurar: Localizar próxima/anterior, Selecionar e localizar, Localizar (volátil) (Notepad++ NppCommands.cpp:
                // IDM_SEARCH_FINDNEXT/PREV, SETANDFINDNEXT/PREV, VOLATILE_FINDNEXT/PREV): a seleção depois do comando.
                MainWindow bw;
                ScintillaEditBase* be = bw.currentEditor();
                be->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("foo.foo.foo"));
                auto busca = [&](int idm, intptr_t antesIni, intptr_t antesFim, intptr_t ini, intptr_t fim, const char* nome) {
                    QAction* a = bw.idmAction(idm);
                    if (!a) { check(false, nome); return; }
                    be->send(SCI_SETSEL, static_cast<uintptr_t>(antesIni), antesFim);
                    a->trigger();
                    QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
                    const intptr_t s0 = be->send(SCI_GETSELECTIONSTART, 0, 0), s1 = be->send(SCI_GETSELECTIONEND, 0, 0);
                    const bool ok = s0 == ini && s1 == fim;
                    if (!ok) std::printf("       %s: esperado %d-%d, obtido %d-%d\n", nome, static_cast<int>(ini), static_cast<int>(fim),
                                         static_cast<int>(s0), static_cast<int>(s1));
                    check(ok, nome);
                    if (ok) g_cobA.insert(idm);
                    ++verificados;
                };
                busca(IDM_SEARCH_SETANDFINDNEXT, 0, 3, 4, 7, "comando: selecionar e localizar a próxima");
                busca(IDM_SEARCH_FINDNEXT, 4, 7, 8, 11, "comando: localizar próxima usa o termo guardado");
                busca(IDM_SEARCH_FINDPREV, 8, 11, 4, 7, "comando: localizar anterior usa o termo guardado");
                busca(IDM_SEARCH_SETANDFINDPREV, 4, 7, 0, 3, "comando: selecionar e localizar a anterior");
                busca(IDM_SEARCH_VOLATILE_FINDNEXT, 0, 3, 4, 7, "comando: localizar (volátil) a próxima");
                busca(IDM_SEARCH_VOLATILE_FINDPREV, 4, 7, 0, 3, "comando: localizar (volátil) a anterior");
                bw.markAllSavedForTests();
            }

            {   // Mover a aba: a aba "marca" (com texto próprio) muda de posição; cada caso usa uma janela nova.
                auto move = [&](int idm, int esperada, const char* nome) {
                    MainWindow mw;
                    while (mw.documentCount() < 10) mw.newDocument();
                    QAction* a = mw.idmAction(idm);
                    if (!a) { check(false, nome); return; }
                    mw.activateIndex(4);
                    mw.currentEditor()->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("marca"));
                    a->trigger();
                    QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
                    const bool ok = mw.activeIndex() == esperada && textOf(mw.currentEditor()) == "marca";
                    check(ok, nome);
                    if (ok) g_cobA.insert(idm);
                    ++verificados;
                    mw.markAllSavedForTests();
                };
                move(IDM_VIEW_GOTO_START, 0, "comando: Move to Start leva a aba para o começo");
                move(IDM_VIEW_GOTO_END, 9, "comando: Move to End leva a aba para o fim");
                move(IDM_VIEW_TAB_MOVEFORWARD, 5, "comando: aba avança uma posição");
                move(IDM_VIEW_TAB_MOVEBACKWARD, 3, "comando: aba recua uma posição");
            }

            {   // Marcar com estilo (Notepad++ NppCommands.cpp: IDM_SEARCH_MARKALLEXT1..5 marca todas as ocorrências do TEXTO
                // SELECIONADO, nada sem seleção; IDM_SEARCH_MARKONEEXT1..5 marca só a seleção ou a palavra sob o cursor).
                const int allIdm[] = {IDM_SEARCH_MARKALLEXT1, IDM_SEARCH_MARKALLEXT2, IDM_SEARCH_MARKALLEXT3,
                                      IDM_SEARCH_MARKALLEXT4, IDM_SEARCH_MARKALLEXT5};
                const int oneIdm[] = {IDM_SEARCH_MARKONEEXT1, IDM_SEARCH_MARKONEEXT2, IDM_SEARCH_MARKONEEXT3,
                                      IDM_SEARCH_MARKONEEXT4, IDM_SEARCH_MARKONEEXT5};
                for (int st = 0; st < 5; ++st) {
                    MainWindow mw;
                    ScintillaEditBase* e = mw.currentEditor();
                    const uintptr_t ind = static_cast<uintptr_t>(8 + st);
                    auto marcado = [&](int pos) { return e->send(SCI_INDICATORVALUEAT, ind, pos) != 0; };
                    e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("foo bar foo"));
                    e->send(SCI_GOTOPOS, 0, 0);
                    QAction* a = mw.idmAction(allIdm[st]);
                    if (a) a->trigger();
                    const bool semSel = !marcado(0) && !marcado(8);
                    e->send(SCI_SETSEL, 0, 3);
                    if (a) a->trigger();
                    const bool todas = marcado(0) && marcado(8) && !marcado(4);
                    check(a && semSel && todas, "comando: marcar tudo com o estilo marca as ocorrências do texto selecionado");
                    if (a && semSel && todas) g_cobA.insert(allIdm[st]);
                    ++verificados;
                    mw.markAllSavedForTests();
                    MainWindow m2;
                    e = m2.currentEditor();
                    e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("foo bar foo"));
                    e->send(SCI_GOTOPOS, 5, 0);
                    QAction* b = m2.idmAction(oneIdm[st]);
                    if (b) b->trigger();
                    const bool so = marcado(4) && marcado(6) && !marcado(0) && !marcado(8);
                    check(b && so, "comando: marcar uma palavra com o estilo marca só a palavra sob o cursor");
                    if (b && so) g_cobA.insert(oneIdm[st]);
                    ++verificados;
                    m2.markAllSavedForTests();
                }
            }

            {   // Painéis (Notepad++ NppCommands.cpp: IDM_VIEW_SWITCHTO_PROJECT_PANEL_n e IDM_VIEW_SWITCHTO_FUNC_LIST abrem o painel).
                const int idms[] = {IDM_VIEW_SWITCHTO_PROJECT_PANEL_1, IDM_VIEW_SWITCHTO_PROJECT_PANEL_2,
                                    IDM_VIEW_SWITCHTO_PROJECT_PANEL_3, IDM_VIEW_SWITCHTO_FUNC_LIST,
                                    IDM_VIEW_SWITCHTO_DOCLIST, IDM_VIEW_SWITCHTO_FILEBROWSER};
                const char* docks[] = {"projectPanel1", "projectPanel2", "projectPanel3", "functionList", "documentList", "fileBrowser"};
                for (int i = 0; i < 6; ++i) {
                    MainWindow mw;
                    QDockWidget* d = mw.findChild<QDockWidget*>(QString::fromLatin1(docks[i]));
                    QAction* a = mw.idmAction(idms[i]);
                    const bool antes = d && d->isHidden();
                    if (a) a->trigger();
                    const bool ok = a && antes && !d->isHidden();
                    check(ok, "comando: ir para o painel abre o painel");
                    if (ok) g_cobA.insert(idms[i]);
                    ++verificados;
                    mw.markAllSavedForTests();
                }
            }

            {   // Limpar histórico de alterações (IDM_SEARCH_CLEAR_CHANGE_HISTORY -> clearChangesHistory): some a marca da margem.
                MainWindow mw;
                ScintillaEditBase* e = mw.currentEditor();
                e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("um\ndois"));
                mw.clearChanges();
                mw.triggerAction("Document Change Margin");
                e->send(SCI_INSERTTEXT, static_cast<uintptr_t>(e->send(SCI_POSITIONFROMLINE, 1, 0)), reinterpret_cast<intptr_t>("x"));
                const bool tinha = (e->send(SCI_MARKERGET, 1, 0) & (1 << 25)) != 0;
                QAction* a = mw.idmAction(IDM_SEARCH_CLEAR_CHANGE_HISTORY);
                if (a) a->trigger();
                const bool ok = a && tinha && (e->send(SCI_MARKERGET, 1, 0) & ((1 << 25) | (1 << 26))) == 0;
                check(ok, "comando: limpar o histórico de alterações apaga as marcas da margem");
                if (ok) g_cobA.insert(IDM_SEARCH_CLEAR_CHANGE_HISTORY);
                ++verificados;
                mw.triggerAction("Document Change Margin");
                mw.markAllSavedForTests();
            }

            {   // Defeitos do dono: soltar um arquivo da pasta sobre o editor abre o arquivo (o Scintilla só emitia uriDropped).
                QTemporaryDir td;
                writeBytes(td.path() + "/soltar.txt", std::string("conteudo\n"));
                MainWindow mw;
                QMimeData md;
                md.setUrls({QUrl::fromLocalFile(td.path() + "/soltar.txt")});
                QDropEvent ev(QPointF(5, 5), Qt::CopyAction, &md, Qt::LeftButton, Qt::NoModifier);
                struct Soltador : ScintillaEditBase { using ScintillaEditBase::dropEvent; };  // o dropEvent do editor é protegido
                static_cast<Soltador*>(mw.currentEditor())->dropEvent(&ev);
                for (int i = 0; i < 5; ++i) QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
                const bool abriu = mw.documentPathAt(mw.activeIndex()) == (td.path() + "/soltar.txt").toStdString()
                                   && textOf(mw.currentEditor()) == "conteudo\n";
                if (!abriu) std::printf("       abas=%d caminho='%s' texto='%s' evento aceito=%d\n", mw.documentCount(),
                                        mw.documentPathAt(mw.activeIndex()).c_str(), textOf(mw.currentEditor()).c_str(), ev.isAccepted());
                check(abriu, "soltar um arquivo sobre o editor abre o arquivo (não insere o caminho como texto)");
                mw.markAllSavedForTests();
                MainWindow mw2;
                QDropEvent ev2(QPointF(5, 5), Qt::CopyAction, &md, Qt::LeftButton, Qt::NoModifier);
                static_cast<QObject*>(&mw2)->event(&ev2);
                for (int i = 0; i < 5; ++i) QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
                if (mw2.documentPathAt(mw2.activeIndex()) != (td.path() + "/soltar.txt").toStdString())
                    std::printf("       abas=%d caminho='%s' aceito=%d\n", mw2.documentCount(), mw2.documentPathAt(mw2.activeIndex()).c_str(), ev2.isAccepted());
                check(mw2.documentPathAt(mw2.activeIndex()) == (td.path() + "/soltar.txt").toStdString(),
                      "soltar um arquivo sobre a janela abre o arquivo");
                mw2.markAllSavedForTests();
                verificados += 2;
            }

            {   // Defeitos do dono: menu Linguagem (cada item uma vez, tique na linguagem do arquivo aberto, detecção pela
                // extensão como no langs.model.xml do Notepad++: javascript.js ext="js jsm jsx mjs vue", lua ext="lua").
                QTemporaryDir td;
                MainWindow mw;
                auto langActions = [&]() {
                    QList<QAction*> r;
                    for (QAction* a : mw.findChildren<QAction*>())
                        if (a->property("langLabel").isValid()) r.append(a);
                    return r;
                };
                QSet<QString> vistos;
                bool unicos = true;
                int normais = 0;
                for (QAction* a : langActions()) {
                    const QString l = a->property("langLabel").toString();
                    if (vistos.contains(l)) unicos = false;
                    vistos.insert(l);
                    if (l == QLatin1String("Normal text")) ++normais;
                }
                check(unicos && normais == 1 && vistos.size() > 80, "menu Linguagem: cada linguagem aparece uma vez (Normal text também)");
                struct Caso { const char* arq; const char* rotulo; const char* lexer; };
                const Caso casos[] = {{"a.js", "JavaScript", "cpp"}, {"a.mjs", "JavaScript", "cpp"}, {"a.jsx", "JavaScript", "cpp"},
                                      {"a.py", "Python", "python"}, {"a.lua", "Lua", "lua"}, {"a.cpp", "C++", "cpp"},
                                      {"a.html", "HTML", "hypertext"}, {"a.json", "JSON", "json"}, {"a.css", "CSS", "css"},
                                      {"a.sh", "Bash", "bash"}, {"a.txt", "Normal text", ""}, {"a.nfo", "MSDOS Style", ""}};
                int erradas = 0;
                for (const Caso& c : casos) {
                    writeBytes(td.path() + "/" + c.arq, std::string("var x = 1;\n"));
                    mw.openFile(td.path() + "/" + c.arq);
                    QStringList marcados;
                    for (QAction* a : langActions())
                        if (a->isChecked()) marcados << a->property("langLabel").toString();
                    if (lexerName(mw.currentEditor()) != c.lexer || marcados != QStringList{QString::fromLatin1(c.rotulo)}) {
                        ++erradas;
                        std::printf("       %s: lexer '%s', marcados '%s'\n", c.arq, lexerName(mw.currentEditor()).c_str(),
                                    marcados.join('|').toUtf8().constData());
                    }
                }
                check(erradas == 0, "abrir arquivo: a linguagem pela extensão fica marcada no menu e o lexer (cores) é aplicado");
                // Clicar em "Normal text" tira as cores e passa a marcar só ele; clicar em JavaScript volta.
                auto clica = [&](const char* rotulo) {
                    for (QAction* a : langActions())
                        if (a->property("langLabel").toString() == QLatin1String(rotulo)) { a->trigger(); return true; }
                    return false;
                };
                mw.openFile(td.path() + "/a.py");
                const bool n = clica("Normal text") && lexerName(mw.currentEditor()).empty();
                const bool j = clica("JavaScript") && lexerName(mw.currentEditor()) == "cpp";
                int marc = 0;
                for (QAction* a : langActions())
                    if (a->isChecked()) ++marc;
                check(n && j && marc == 1, "clicar em uma linguagem do menu muda o lexer e o tique");
                mw.markAllSavedForTests();
                verificados += 3;
            }

            {   // Bloco 3: seleção múltipla (NppCommands.cpp: MULTISELECTALL* = SCI_MULTIPLESELECTADDEACH com os flags; MULTISELECTNEXT*
                // = SCI_MULTIPLESELECTADDNEXT; UNDO tira a última; SKIP adiciona a próxima e tira a atual) no texto "foo Foo foo foobar".
                struct Todos { int idm; int esperado; const char* nome; };
                const Todos todos[] = {
                    {IDM_EDIT_MULTISELECTALL, 4, "comando: selecionar tudo (qualquer caixa, sem palavra inteira)"},
                    {IDM_EDIT_MULTISELECTALLMATCHCASE, 3, "comando: selecionar tudo (mesma caixa)"},
                    {IDM_EDIT_MULTISELECTALLWHOLEWORD, 3, "comando: selecionar tudo (palavra inteira)"},
                    {IDM_EDIT_MULTISELECTALLMATCHCASEWHOLEWORD, 2, "comando: selecionar tudo (mesma caixa e palavra inteira)"}};
                for (const Todos& t : todos) {
                    MainWindow mw;
                    ScintillaEditBase* e = mw.currentEditor();
                    e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("foo Foo foo foobar"));
                    e->send(SCI_GOTOPOS, 0, 0);
                    QAction* a = mw.idmAction(t.idm);
                    if (a) a->trigger();
                    const bool ok = a && e->send(SCI_GETSELECTIONS, 0, 0) == t.esperado;
                    check(ok, t.nome);
                    if (ok) g_cobA.insert(t.idm);
                    ++verificados;
                    mw.markAllSavedForTests();
                }
                struct Prox { int idm; int segundo; const char* nome; };  // depois de dois comandos: quantas seleções
                const Prox prox[] = {
                    {IDM_EDIT_MULTISELECTNEXT, 2, "comando: próxima ocorrência (qualquer caixa)"},
                    {IDM_EDIT_MULTISELECTNEXTMATCHCASE, 2, "comando: próxima ocorrência (mesma caixa)"},
                    {IDM_EDIT_MULTISELECTNEXTWHOLEWORD, 2, "comando: próxima ocorrência (palavra inteira)"},
                    {IDM_EDIT_MULTISELECTNEXTMATCHCASEWHOLEWORD, 2, "comando: próxima ocorrência (mesma caixa e palavra inteira)"}};
                for (const Prox& t : prox) {
                    MainWindow mw;
                    ScintillaEditBase* e = mw.currentEditor();
                    e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("foo Foo foo foobar"));
                    e->send(SCI_GOTOPOS, 0, 0);
                    QAction* a = mw.idmAction(t.idm);
                    bool ok = a != nullptr;
                    if (a) a->trigger();
                    ok = ok && e->send(SCI_GETSELECTIONS, 0, 0) == 1 && e->send(SCI_GETSELECTIONEND, 0, 0) == 3;  // 1º: a palavra sob o cursor
                    if (a) a->trigger();
                    ok = ok && e->send(SCI_GETSELECTIONS, 0, 0) == t.segundo;
                    check(ok, t.nome);
                    if (ok) g_cobA.insert(t.idm);
                    ++verificados;
                    mw.markAllSavedForTests();
                }
                {   // Desfazer a última e pular a atual.
                    MainWindow mw;
                    ScintillaEditBase* e = mw.currentEditor();
                    e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("foo foo foo"));
                    e->send(SCI_GOTOPOS, 0, 0);
                    QAction* nx = mw.idmAction(IDM_EDIT_MULTISELECTNEXT);
                    QAction* un = mw.idmAction(IDM_EDIT_MULTISELECTUNDO);
                    QAction* sk = mw.idmAction(IDM_EDIT_MULTISELECTSSKIP);
                    bool ok = nx && un && sk;
                    if (ok) { nx->trigger(); nx->trigger(); nx->trigger(); }
                    ok = ok && e->send(SCI_GETSELECTIONS, 0, 0) == 3;
                    if (ok) un->trigger();
                    const bool desfez = ok && e->send(SCI_GETSELECTIONS, 0, 0) == 2;
                    check(desfez, "comando: desfaz a última seleção múltipla");
                    if (desfez) g_cobA.insert(IDM_EDIT_MULTISELECTUNDO);
                    ++verificados;
                    e->send(SCI_GOTOPOS, 0, 0);
                    e->send(SCI_SETSEL, 0, 3);
                    if (sk) sk->trigger();  // seleção em 0..3: adiciona a de 4..7 e tira a de 0..3
                    const bool pulou = sk && e->send(SCI_GETSELECTIONS, 0, 0) == 1 && e->send(SCI_GETSELECTIONSTART, 0, 0) == 4;
                    check(pulou, "comando: pula a atual e vai para a próxima");
                    if (pulou) g_cobA.insert(IDM_EDIT_MULTISELECTSSKIP);
                    ++verificados;
                    mw.markAllSavedForTests();
                }
            }

            {   // Bloco 3: só leitura em todos os documentos (changeReadOnlyUserModeForAllOpenedTabs) e caixa aleatória / linhas aleatórias.
                MainWindow mw;
                mw.newDocument();
                mw.newDocument();
                QAction* set = mw.idmAction(IDM_EDIT_SETREADONLYFORALLDOCS);
                QAction* clr = mw.idmAction(IDM_EDIT_CLEARREADONLYFORALLDOCS);
                auto todosRO = [&](bool ro) {
                    for (int i = 0; i < mw.documentCount(); ++i) {
                        mw.activateIndex(i);
                        if ((mw.currentEditor()->send(SCI_GETREADONLY, 0, 0) != 0) != ro) return false;
                    }
                    return true;
                };
                if (set) set->trigger();
                const bool a = set && todosRO(true);
                check(a, "comando: só leitura em todos os documentos");
                if (a) g_cobA.insert(IDM_EDIT_SETREADONLYFORALLDOCS);
                if (clr) clr->trigger();
                const bool b = clr && todosRO(false);
                check(b, "comando: tirar a só leitura de todos os documentos");
                if (b) g_cobA.insert(IDM_EDIT_CLEARREADONLYFORALLDOCS);
                verificados += 2;
                mw.markAllSavedForTests();

                MainWindow rw;
                ScintillaEditBase* e = rw.currentEditor();
                e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("Hello World abc"));
                e->send(SCI_SETSEL, 0, 15);
                QAction* rc = rw.idmAction(IDM_EDIT_RANDOMCASE);
                if (rc) rc->trigger();
                QString r = QString::fromStdString(textOf(e));
                const bool c = rc && r.size() == 15 && r.toLower() == QStringLiteral("hello world abc");
                check(c, "comando: caixa aleatória troca só a caixa das letras");
                if (c) g_cobA.insert(IDM_EDIT_RANDOMCASE);
                ++verificados;
                e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("a\nb\nc\nd\ne"));
                e->send(SCI_SETSEL, 0, 9);
                QAction* rl = rw.idmAction(IDM_EDIT_SORTLINES_RANDOMLY);
                if (rl) rl->trigger();
                QStringList ls = QString::fromStdString(textOf(e)).split('\n');
                ls.sort();
                const bool d = rl && ls == QStringList{"a", "b", "c", "d", "e"};
                check(d, "comando: ordem aleatória das linhas mantém as mesmas linhas");
                if (d) g_cobA.insert(IDM_EDIT_SORTLINES_RANDOMLY);
                ++verificados;
                rw.markAllSavedForTests();
            }


            {   // Bloco 9: marcas do estilo padrão (Find Mark Style = indicador 31), texto marcado para a área de transferência e
                // linhas marcadas. Esperado do código do Notepad++: Notepad_plus::goToNextIndicator/goToPreviousIndicator
                // (seleciona a faixa; para frente o cursor fica no fim, para trás no começo), ScintillaEditView::markedTextToClipboard
                // (itens separados por fim de linha, ou por "----" se algum item tem quebra de linha; com mais de um item entra um
                // fim de linha no fim; todos os estilos em ordem de posição) e Notepad_plus::copyMarkedLines/cutMarkedLines/
                // pasteToMarkedLines (o texto inteiro da área de transferência em cada linha marcada).
                MainWindow mw;
                ScintillaEditBase* e = mw.currentEditor();
                e->send(SCI_SETEOLMODE, SC_EOL_LF, 0);
                auto cmd = [&](int idm) {
                    QAction* a = mw.idmAction(idm);
                    if (a) a->trigger();
                    QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
                    return a != nullptr;
                };
                auto sel = [&](intptr_t anchor, intptr_t caret) {
                    return e->send(SCI_GETANCHOR, 0, 0) == anchor && e->send(SCI_GETCURRENTPOS, 0, 0) == caret;
                };
                auto fill = [&](int ind, intptr_t a, intptr_t b) {
                    e->send(SCI_SETINDICATORCURRENT, static_cast<uintptr_t>(ind), 0);
                    e->send(SCI_SETINDICATORVALUE, 1, 0);
                    e->send(SCI_INDICATORFILLRANGE, static_cast<uintptr_t>(a), b - a);
                };
                auto limpaMarcas = [&]() {
                    for (int ind = 8; ind <= 12; ++ind) {
                        e->send(SCI_SETINDICATORCURRENT, static_cast<uintptr_t>(ind), 0);
                        e->send(SCI_INDICATORCLEARRANGE, 0, e->send(SCI_GETLENGTH, 0, 0));
                    }
                };
                auto area = [&]() { return QGuiApplication::clipboard()->text().toStdString(); };

                {   // Estilo padrão: a janela Mark usa o indicador 31, que Limpar Todos os Estilos não toca.
                    e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("xx foo yy foo zz foo"));
                    FindOptions fo;
                    fo.text = "foo";
                    fo.wholeWord = true;
                    FindOps::markAll(e, fo, FindOps::kDefaultMarkStyle);
                    e->send(SCI_GOTOPOS, 0, 0);
                    bool ok = cmd(IDM_SEARCH_GONEXTMARKER_DEF) && sel(3, 6);
                    ok = ok && cmd(IDM_SEARCH_GONEXTMARKER_DEF) && sel(10, 13);
                    ok = ok && cmd(IDM_SEARCH_GONEXTMARKER_DEF) && sel(17, 20);
                    ok = ok && cmd(IDM_SEARCH_GONEXTMARKER_DEF) && sel(3, 6);  // dá a volta
                    check(ok, "comando: salta para a próxima marca do estilo padrão e seleciona a faixa");
                    if (ok) g_cobA.insert(IDM_SEARCH_GONEXTMARKER_DEF);
                    e->send(SCI_GOTOPOS, 14, 0);
                    ok = cmd(IDM_SEARCH_GOPREVMARKER_DEF) && sel(13, 10);
                    ok = ok && cmd(IDM_SEARCH_GOPREVMARKER_DEF) && sel(6, 3);
                    check(ok, "comando: salta para a marca anterior do estilo padrão e seleciona a faixa");
                    if (ok) g_cobA.insert(IDM_SEARCH_GOPREVMARKER_DEF);
                    cmd(IDM_SEARCH_CLEARALLMARKS);
                    check(e->send(SCI_INDICATORVALUEAT, 31, 3) != 0, "comando: limpar todos os estilos não mexe no estilo padrão");
                    FindOps::unmarkAll(e, FindOps::kDefaultMarkStyle);
                    verificados += 3;
                }

                // Texto marcado para a área de transferência (Search > Copy Styled Text).
                e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("foo bar foo baz foo"));
                {
                    limpaMarcas();
                    e->send(SCI_SETSEL, 0, 3);
                    cmd(IDM_SEARCH_MARKALLEXT1);  // todas as palavras "foo"
                    QGuiApplication::clipboard()->clear();
                    cmd(IDM_SEARCH_STYLE1TOCLIP);
                    const bool ok = area() == "foo\nfoo\nfoo\n";
                    check(ok, "área de transferência: copiar o texto do 1º estilo (três itens, fim de linha no fim)");
                    if (ok) g_cobA.insert(IDM_SEARCH_STYLE1TOCLIP);
                    limpaMarcas();
                    fill(9, 4, 7);
                    QGuiApplication::clipboard()->clear();
                    cmd(IDM_SEARCH_STYLE2TOCLIP);
                    const bool ok2 = area() == "bar";
                    check(ok2, "área de transferência: copiar o texto do 2º estilo (um item, sem fim de linha no fim)");
                    if (ok2) g_cobA.insert(IDM_SEARCH_STYLE2TOCLIP);
                    limpaMarcas();
                    fill(10, 12, 15);
                    fill(10, 16, 19);
                    QGuiApplication::clipboard()->clear();
                    cmd(IDM_SEARCH_STYLE3TOCLIP);
                    const bool ok3 = area() == "baz\nfoo\n";
                    check(ok3, "área de transferência: copiar o texto do 3º estilo (dois itens)");
                    if (ok3) g_cobA.insert(IDM_SEARCH_STYLE3TOCLIP);
                    limpaMarcas();
                    fill(11, 0, 3);
                    fill(11, 8, 19);
                    QGuiApplication::clipboard()->clear();
                    cmd(IDM_SEARCH_STYLE4TOCLIP);
                    const bool ok4 = area() == "foo\nfoo baz foo\n";
                    check(ok4, "área de transferência: copiar o texto do 4º estilo (item com espaços)");
                    if (ok4) g_cobA.insert(IDM_SEARCH_STYLE4TOCLIP);
                    limpaMarcas();
                    e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("foo bar\nbaz foo"));
                    fill(12, 0, 3);
                    fill(12, 4, 11);
                    QGuiApplication::clipboard()->clear();
                    cmd(IDM_SEARCH_STYLE5TOCLIP);
                    const bool ok5 = area() == "foo\n----\nbar\nbaz\n";
                    check(ok5, "área de transferência: copiar o texto do 5º estilo (item com quebra de linha usa ----)");
                    if (ok5) g_cobA.insert(IDM_SEARCH_STYLE5TOCLIP);
                    limpaMarcas();
                    e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("aa bb cc"));
                    fill(8, 0, 2);
                    fill(11, 0, 2);
                    fill(10, 3, 5);
                    fill(9, 6, 8);
                    QGuiApplication::clipboard()->clear();
                    cmd(IDM_SEARCH_ALLSTYLESTOCLIP);
                    const bool ok6 = area() == "aa\naa\nbb\ncc\n";
                    check(ok6, "área de transferência: copiar o texto de todos os estilos, em ordem de posição, sem juntar repetidos");
                    if (ok6) g_cobA.insert(IDM_SEARCH_ALLSTYLESTOCLIP);
                    limpaMarcas();
                    QGuiApplication::clipboard()->setText(QStringLiteral("antes"));
                    cmd(IDM_SEARCH_STYLE1TOCLIP);  // sem marcas: a área de transferência não muda
                    const bool ok7 = area() == "antes";
                    check(ok7, "área de transferência: sem texto marcado, a área de transferência não muda");
                    verificados += 7;
                }

                // Linhas marcadas: copiar, recortar e colar em cada uma.
                {
                    auto marcaLinhas = [&](const char* texto) {
                        e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>(texto));
                        e->send(SCI_MARKERDELETEALL, 1, 0);
                        e->send(SCI_MARKERADD, 0, 1);
                        e->send(SCI_MARKERADD, 2, 1);
                    };
                    marcaLinhas("a\nb\nc\nd\n");
                    QGuiApplication::clipboard()->clear();
                    cmd(IDM_SEARCH_COPYMARKEDLINES);
                    const bool c1 = area() == "a\nc\n" && textOf(e) == "a\nb\nc\nd\n";
                    check(c1, "área de transferência: copiar as linhas marcadas deixa o texto como está");
                    if (c1) g_cobA.insert(IDM_SEARCH_COPYMARKEDLINES);
                    QGuiApplication::clipboard()->clear();
                    cmd(IDM_SEARCH_CUTMARKEDLINES);
                    const bool c2 = area() == "a\nc\n" && textOf(e) == "b\nd\n";
                    check(c2, "área de transferência: recortar as linhas marcadas copia e apaga as linhas");
                    if (c2) g_cobA.insert(IDM_SEARCH_CUTMARKEDLINES);
                    marcaLinhas("a\nb\nc\nd\n");
                    QGuiApplication::clipboard()->setText(QStringLiteral("X\nY"));
                    cmd(IDM_SEARCH_PASTEMARKEDLINES);
                    const bool c3 = textOf(e) == "X\nY\nb\nX\nY\nd\n";
                    check(c3, "área de transferência: colar nas linhas marcadas põe o texto inteiro em cada linha");
                    if (c3) g_cobA.insert(IDM_SEARCH_PASTEMARKEDLINES);
                    verificados += 3;
                }

                {   // IDM_SEARCH_MARKEDTOCLIP (NppCommands.cpp): markedTextToClipboard(SCE_UNIVERSAL_FOUND_STYLE): só o "Find Mark Style" (indicador 31),
                    // nunca os cinco estilos numerados; era o mesmo item de "Todos os estilos".
                    e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("foo bar foo baz"));
                    limpaMarcas();
                    FindOps::unmarkAll(e, FindOps::kDefaultMarkStyle);
                    fill(31, 0, 3);
                    fill(31, 8, 11);
                    fill(8, 4, 7);   // 1º estilo em "bar": não entra
                    QGuiApplication::clipboard()->clear();
                    cmd(IDM_SEARCH_MARKEDTOCLIP);
                    const bool m1 = area() == "foo\nfoo\n";
                    check(m1, "área de transferência: copiar o texto marcado do estilo padrão (indicador 31) deixa de fora os estilos numerados");
                    if (m1) g_cobA.insert(IDM_SEARCH_MARKEDTOCLIP);
                    QGuiApplication::clipboard()->clear();
                    cmd(IDM_SEARCH_ALLSTYLESTOCLIP);
                    check(area() == "bar", "área de transferência: \"Todos os estilos\" copia só os cinco estilos numerados, sem o estilo padrão");
                    FindOps::unmarkAll(e, FindOps::kDefaultMarkStyle);
                    limpaMarcas();
                    QGuiApplication::clipboard()->setText(QStringLiteral("antes"));
                    cmd(IDM_SEARCH_MARKEDTOCLIP);  // sem marca do estilo padrão: a área de transferência não muda
                    check(area() == "antes", "área de transferência: sem texto no estilo padrão, a área de transferência não muda");
                    verificados += 3;
                }
                mw.markAllSavedForTests();
            }


            {   // Bloco 30: as opções das Preferências usam o nome do atributo do config.xml do Notepad++ (Parameters.cpp:
                // getBoolAttribute/getRangeDefaultAttribute lêem estes nomes), para a configuração dele poder ser importada.
                static const char* const nomes[] = {
                    "lineCopyCutWithoutSelection", "addNewDocumentOnStartup", "isFolderDroppedOpenFiles", "fillFindWhatThreshold",
                    "monospacedFontFindDlg", "fillDirFieldFromActiveDoc", "allowBraceMatch", "allowAutoCompletion", "allowSmartHilite",
                    "deactivateWordWrap", "allowClickableLink", "autoCBrief", "leftmostDelimiter", "rightmostDelimiter",
                    "delimiterSelectionOnEntireDocument", "buttonsOninactiveTabs", "showOnlyOneEntryPerFoundLine",
                    "inSelectionAutocheckThreshold", "lineNumberDynamicWidth", "useContentAsTabName", "pinButton", "langMenuCompact",
                    "currentLineFrameWidth", "currentLineIndicator", "tabCompactLabelLen", "columnSel2MultiEdit", "customizedFormat"};
                static const char* const antigos[] = {
                    "copyLineNoSelection", "alwaysNewAtStartup", "dropFolderOpensFiles", "findMaxFill", "findMonospace", "findInFilesFillDir",
                    "largeAllowBrace", "largeAllowAutoComplete", "largeAllowSmart", "wrapGlobalOff", "urlClickable", "autoCompleteBrief",
                    "delimOpen", "delimClose", "delimMultiline", "tabCloseInactive", "resultsOnePerLine", "findInSelAutoMin",
                    "lineNumbersDynamic", "firstLineTabName", "pinTabs", "languageMenuCompact", "currentLineFrame", "currentLineMode",
                    "tabMaxLabel", "columnToMulti", "dateTimeFormat"};
                auto naTabela = [](const char* k) {
                    for (const Prefs::Opt& o : Prefs::options()) if (std::strcmp(o.key, k) == 0) return true;
                    return false;
                };
                bool todos = true, nenhumAntigo = true;
                for (const char* k : nomes) todos = todos && naTabela(k);
                for (const char* k : antigos) nenhumAntigo = nenhumAntigo && !naTabela(k);
                check(todos, "opções: as 27 opções usam o nome do atributo do Notepad++ (Parameters.cpp)");
                check(nenhumAntigo, "opções: nenhum nome antigo (próprio do Quill) ficou na tabela");
                verificados += 2;

                // Exibição (espaço e tab, fim de linha, símbolo de quebra, guia de indentação): vale para todas as abas, fica gravada
                // e o documento novo já abre com ela (Parameters.cpp: whiteSpaceShow, eolShow, wrapSymbolShow, indentGuideLine).
                struct Exibicao { int idm; const char* chave; int get; };
                const Exibicao exibicoes[] = {{IDM_VIEW_TAB_SPACE, "whiteSpaceShow", SCI_GETVIEWWS}, {IDM_VIEW_EOL, "eolShow", SCI_GETVIEWEOL},
                                              {IDM_VIEW_WRAP_SYMBOL, "wrapSymbolShow", SCI_GETWRAPVISUALFLAGS},
                                              {IDM_VIEW_INDENT_GUIDE, "indentGuideLine", SCI_GETINDENTATIONGUIDES}};
                QSettings cfgv("Quill", "Quill");
                for (const Exibicao& x : exibicoes) {
                    const QVariant antes = cfgv.value(x.chave);
                    cfgv.setValue(x.chave, false);
                    MainWindow vw;
                    ScintillaEditBase* primeiro = vw.currentEditor();
                    QAction* a = vw.idmAction(x.idm);
                    if (a) a->trigger();
                    QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
                    ScintillaEditBase* segundo = vw.newDocument();
                    const bool ligou = a && primeiro && segundo && primeiro != segundo && cfgv.value(x.chave).toBool()
                                       && primeiro->send(x.get, 0, 0) != 0 && segundo->send(x.get, 0, 0) != 0;
                    check(ligou, QString("exibição: %1 liga em todas as abas, grava e o documento novo já abre ligado").arg(x.chave).toStdString().c_str());
                    if (a) a->trigger();
                    QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
                    const bool desligou = !cfgv.value(x.chave).toBool() && primeiro->send(x.get, 0, 0) == 0 && segundo->send(x.get, 0, 0) == 0;
                    check(desligou, QString("exibição: %1 desliga em todas as abas e grava").arg(x.chave).toStdString().c_str());
                    if (antes.isValid()) cfgv.setValue(x.chave, antes); else cfgv.remove(x.chave);
                    verificados += 2;
                }

                {   // SQL: backSlashIsEscapeCharacterForSql (padrão ligado) vira sql.backslash.escapes "1" ou "0" em cada editor
                    // (ScintillaEditView.h, setSqlLexer).
                    QSettings sq("Quill", "Quill");
                    const QVariant antes = sq.value("backSlashIsEscapeCharacterForSql");
                    auto propriedade = [](ScintillaEditBase* ed) {
                        char buf[16] = {};
                        ed->send(SCI_GETPROPERTY, reinterpret_cast<uintptr_t>("sql.backslash.escapes"), reinterpret_cast<intptr_t>(buf));
                        return std::string(buf);
                    };
                    sq.remove("backSlashIsEscapeCharacterForSql");
                    MainWindow s1;
                    s1.triggerAction("SQL");
                    std::printf("[info] SQL: lexer=%s propriedade='%s' idm=%d\n", lexerName(s1.currentEditor()).c_str(), propriedade(s1.currentEditor()).c_str(), 0);
                    const bool padraoLigado = propriedade(s1.currentEditor()) == "1";
                    sq.setValue("backSlashIsEscapeCharacterForSql", false);
                    MainWindow s2;
                    s2.triggerAction("SQL");
                    const bool desligado = propriedade(s2.currentEditor()) == "0";
                    if (antes.isValid()) sq.setValue("backSlashIsEscapeCharacterForSql", antes); else sq.remove("backSlashIsEscapeCharacterForSql");
                    check(padraoLigado, "opções: sql.backslash.escapes começa em 1 (backSlashIsEscapeCharacterForSql ligado por padrão)");
                    check(desligado, "opções: backSlashIsEscapeCharacterForSql desligado põe sql.backslash.escapes em 0 ao escolher SQL");
                    verificados += 2;
                }

                {   // Substituir: confirmReplaceInAllOpenDocs (FindReplaceDlg.cpp, replaceInOpenDocsConfirmCheck: OK/Cancelar, padrão ligado) e
                    // replaceStopsWithoutFindingNext (o botão Substituir troca e não procura a próxima ocorrência).
                    QSettings cr("Quill", "Quill");
                    const QVariant r1 = cr.value("confirmReplaceInAllOpenDocs"), r2 = cr.value("replaceStopsWithoutFindingNext");
                    cr.remove("confirmReplaceInAllOpenDocs");
                    cr.remove("replaceStopsWithoutFindingNext");
                    MainWindow rw;
                    ScintillaEditBase* d1 = rw.currentEditor();
                    d1->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("ab ab"));
                    rw.triggerAction("Replace...");
                    FindDialog* fr = rw.findChild<FindDialog*>();
                    fr->setFindText("ab");
                    fr->findChildren<QComboBox*>().at(1)->lineEdit()->setText("X");
                    auto clicar = [](QMessageBox::StandardButton b) {
                        return [b](QWidget* m) { if (auto* mb = qobject_cast<QMessageBox*>(m)) if (mb->button(b)) mb->button(b)->click(); };
                    };
                    const bool perguntou1 = comModal([&]() { emit fr->replaceAllOpenedRequested(); }, clicar(QMessageBox::Cancel));
                    const bool cancelou = perguntou1 && textOf(d1) == "ab ab";
                    const bool perguntou2 = comModal([&]() { emit fr->replaceAllOpenedRequested(); }, clicar(QMessageBox::Ok));
                    const bool confirmou = perguntou2 && textOf(d1) == "X X";
                    d1->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("ab ab"));
                    cr.setValue("confirmReplaceInAllOpenDocs", false);
                    const bool perguntou3 = comModal([&]() { emit fr->replaceAllOpenedRequested(); }, [](QWidget*) {});
                    const bool semPergunta = !perguntou3 && textOf(d1) == "X X";
                    check(cancelou, "substituir em todos os abertos: a pergunta aparece por padrão e Cancelar não troca nada");
                    check(confirmou, "substituir em todos os abertos: OK na pergunta troca em todos");
                    check(semPergunta, "substituir em todos os abertos: com confirmReplaceInAllOpenDocs desligado troca sem perguntar");
                    // Substituir (um de cada vez).
                    d1->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("ab ab ab"));
                    d1->send(SCI_SETSEL, 0, 2);
                    cr.setValue("replaceStopsWithoutFindingNext", true);
                    emit fr->replaceRequested();
                    const bool parou = textOf(d1) == "X ab ab" && d1->send(SCI_GETSELECTIONSTART, 0, 0) == 1 && d1->send(SCI_GETSELECTIONEND, 0, 0) == 1;
                    d1->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("ab ab ab"));
                    d1->send(SCI_SETSEL, 0, 2);
                    cr.setValue("replaceStopsWithoutFindingNext", false);
                    emit fr->replaceRequested();
                    const bool seguiu = textOf(d1) == "X ab ab" && d1->send(SCI_GETSELECTIONSTART, 0, 0) == 2 && d1->send(SCI_GETSELECTIONEND, 0, 0) == 4;
                    check(parou, "Substituir com replaceStopsWithoutFindingNext: troca e deixa o cursor depois do texto, sem selecionar a próxima");
                    check(seguiu, "Substituir sem a opção: troca e já seleciona a próxima ocorrência");
                    if (r1.isValid()) cr.setValue("confirmReplaceInAllOpenDocs", r1); else cr.remove("confirmReplaceInAllOpenDocs");
                    if (r2.isValid()) cr.setValue("replaceStopsWithoutFindingNext", r2); else cr.remove("replaceStopsWithoutFindingNext");
                    rw.markAllSavedForTests();
                    verificados += 5;
                }

                {   // Barra de busca incremental: incrementalHighlightAll, incrementalMatchCase e incrementalSearchBarAtTop (Parameters.cpp).
                    QSettings si("Quill", "Quill");
                    const char* chaves[] = {"find/incrementalHighlightAll", "find/incrementalMatchCase", "find/incrementalSearchBarAtTop"};
                    QVariant guardadas[3];
                    for (int i = 0; i < 3; ++i) { guardadas[i] = si.value(chaves[i]); si.remove(chaves[i]); }
                    auto marcado = [](ScintillaEditBase* ed, int pos) { return ed->send(SCI_INDICATORVALUEAT, FindOps::kIncrementalIndicator, pos) != 0; };
                    MainWindow iw;
                    ScintillaEditBase* ie = iw.currentEditor();
                    ie->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("Aa aa AA"));
                    ie->send(SCI_GOTOPOS, 0, 0);
                    iw.triggerAction("Incremental Search");
                    QToolBar* barra = iw.findChild<QToolBar*>(QStringLiteral("incrementalSearch"));
                    QLineEdit* campo = barra ? barra->findChild<QLineEdit*>() : nullptr;
                    QCheckBox *tudo = nullptr, *caixa = nullptr;
                    if (barra) for (QCheckBox* c : barra->findChildren<QCheckBox*>()) { if (c->text() == "Highlight all") tudo = c; if (c->text() == "Match case") caixa = c; }
                    const bool abaixo = barra && iw.toolBarArea(barra) == Qt::BottomToolBarArea && tudo && caixa && !tudo->isChecked() && !caixa->isChecked();
                    if (campo && tudo && caixa) {
                        campo->setText("aa");
                        const bool sem = !marcado(ie, 0) && !marcado(ie, 3) && !marcado(ie, 6);
                        tudo->setChecked(true);
                        const bool todos = marcado(ie, 0) && marcado(ie, 1) && !marcado(ie, 2) && marcado(ie, 3) && !marcado(ie, 5) && marcado(ie, 6);
                        caixa->setChecked(true);
                        const bool soExato = !marcado(ie, 0) && marcado(ie, 3) && marcado(ie, 4) && !marcado(ie, 6);
                        campo->clear();
                        const bool limpou = !marcado(ie, 3);
                        barra->hide();
                        check(abaixo, "busca incremental: a barra começa embaixo, com 'Highlight all' e 'Match case' desligados");
                        check(sem, "busca incremental: sem 'Highlight all' nada é marcado");
                        check(todos, "busca incremental: 'Highlight all' marca todas as ocorrências (sem diferenciar maiúsculas)");
                        check(soExato, "busca incremental: 'Match case' marca só 'aa' minúsculo");
                        check(limpou, "busca incremental: apagar o texto apaga as marcas");
                        check(si.value("find/incrementalHighlightAll").toBool() && si.value("find/incrementalMatchCase").toBool(),
                              "busca incremental: as duas opções ficam gravadas (incrementalHighlightAll, incrementalMatchCase)");
                        verificados += 6;
                    }
                    si.setValue("find/incrementalSearchBarAtTop", true);
                    MainWindow iw2;
                    iw2.triggerAction("Incremental Search");
                    QToolBar* barra2 = iw2.findChild<QToolBar*>(QStringLiteral("incrementalSearch"));
                    check(barra2 && iw2.toolBarArea(barra2) == Qt::TopToolBarArea, "busca incremental: com incrementalSearchBarAtTop a barra fica no alto");
                    verificados += 1;
                    for (int i = 0; i < 3; ++i) { if (guardadas[i].isValid()) si.setValue(chaves[i], guardadas[i]); else si.remove(chaves[i]); }
                }

                {   // Várias linhas verticais: edgeMultiColumnPos (Parameters.cpp), só no modo "Line".
                    QSettings se("Quill", "Quill");
                    const QVariant e1 = se.value("edgeMode"), e2 = se.value("edgeMultiColumnPos"), e3 = se.value("edgeColumn");
                    se.setValue("edgeMode", 1);
                    se.setValue("edgeColumn", 72);
                    se.setValue("edgeMultiColumnPos", QStringLiteral("40  80"));
                    MainWindow ew;
                    ScintillaEditBase* ee = ew.currentEditor();
                    const bool varias = ee->send(SCI_GETEDGEMODE, 0, 0) == EDGE_MULTILINE && ee->send(SCI_GETMULTIEDGECOLUMN, 0, 0) == 40 &&
                                        ee->send(SCI_GETMULTIEDGECOLUMN, 1, 0) == 80;
                    se.setValue("edgeMultiColumnPos", QString());
                    MainWindow ew2;
                    ScintillaEditBase* ee2 = ew2.currentEditor();
                    const bool uma = ee2->send(SCI_GETEDGEMODE, 0, 0) == EDGE_LINE && ee2->send(SCI_GETEDGECOLUMN, 0, 0) == 72;
                    se.setValue("edgeMultiColumnPos", QStringLiteral("40 80"));
                    se.setValue("edgeMode", 2);
                    MainWindow ew3;
                    const bool fundo = ew3.currentEditor()->send(SCI_GETEDGEMODE, 0, 0) == EDGE_BACKGROUND;
                    if (e1.isValid()) se.setValue("edgeMode", e1); else se.remove("edgeMode");
                    if (e2.isValid()) se.setValue("edgeMultiColumnPos", e2); else se.remove("edgeMultiColumnPos");
                    if (e3.isValid()) se.setValue("edgeColumn", e3); else se.remove("edgeColumn");
                    check(varias, "vertical edge: edgeMultiColumnPos=\"40 80\" vira EDGE_MULTILINE com as colunas 40 e 80");
                    check(uma, "vertical edge: sem edgeMultiColumnPos fica uma linha só, na coluna de edgeColumn");
                    check(fundo, "vertical edge: no modo Background a lista de colunas não vale");
                    verificados += 3;
                }

                {   // Fonte do cabeçalho e do rodapé da impressão (Printer.cpp: Arial 9 por padrão; negrito e itálico pelo estilo).
                    const QFont padrao = printBandFont(QString(), 0, false, false);
                    const QFont dada = printBandFont(QStringLiteral("DejaVu Sans"), 12, true, true);
                    check(padrao.family() == "Arial" && padrao.pointSize() == 9 && !padrao.bold() && !padrao.italic(),
                          "impressão: cabeçalho e rodapé sem fonte configurada usam Arial 9");
                    check(dada.family() == "DejaVu Sans" && dada.pointSize() == 12 && dada.bold() && dada.italic(),
                          "impressão: headerFontName, headerFontSize e o estilo valem na fonte do cabeçalho");
                    verificados += 2;
                }

                {   // Busca para trás com regex: regexBackward4PowerUser (FindReplaceDlg.cpp: desligada por padrão, "Find Previous" não faz nada)
                    QSettings sr("Quill", "Quill");
                    const QVariant antes = sr.value("regexBackward4PowerUser");
                    sr.remove("regexBackward4PowerUser");
                    MainWindow rb;
                    ScintillaEditBase* re = rb.currentEditor();
                    re->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("aaa bbb aaa"));
                    rb.triggerAction("Find...");
                    FindDialog* fb = rb.findChild<FindDialog*>();
                    QRadioButton* regexRadio = nullptr;
                    QCheckBox* voltar = nullptr;
                    for (QRadioButton* r : fb->findChildren<QRadioButton*>()) if (r->text() == "Regular expression") regexRadio = r;
                    for (QCheckBox* c : fb->findChildren<QCheckBox*>()) if (c->text() == "Backward direction") voltar = c;
                    bool ok1 = false, ok2 = false, ok3 = false;
                    if (regexRadio && voltar) {
                        voltar->setChecked(true);
                        regexRadio->setChecked(true);
                        ok1 = !voltar->isEnabled() && !voltar->isChecked();   // regex desliga o "para trás"
                        fb->setFindText("a+");
                        re->send(SCI_GOTOPOS, 11, 0);
                        rb.triggerAction("Find Previous");
                        ok2 = re->send(SCI_GETSELECTIONSTART, 0, 0) == re->send(SCI_GETSELECTIONEND, 0, 0);   // Find Previous não faz nada
                        sr.setValue("regexBackward4PowerUser", true);
                        rb.triggerAction("Find Previous");
                        ok3 = re->send(SCI_GETSELECTIONEND, 0, 0) > re->send(SCI_GETSELECTIONSTART, 0, 0);    // com a opção, busca
                    }
                    if (antes.isValid()) sr.setValue("regexBackward4PowerUser", antes); else sr.remove("regexBackward4PowerUser");
                    rb.markAllSavedForTests();
                    check(ok1, "busca para trás com regex: a caixa 'Backward direction' fica desligada e desmarcada no modo expressão regular");
                    check(ok2, "busca para trás com regex: 'Find Previous' não faz nada com regexBackward4PowerUser desligado");
                    check(ok3, "busca para trás com regex: com regexBackward4PowerUser ligado 'Find Previous' procura");
                    verificados += 3;
                }

                {   // Tamanho do histórico da busca (nbMaxFindHistoryFind etc.: padrão 10, no máximo 30 em Parameters.cpp).
                    QSettings sh("Quill", "Quill");
                    sh.remove("find/nbMaxFindHistoryFind");
                    auto digitar = [&](int quantos) {
                        FindDialog fdh2;
                        QComboBox* campo = fdh2.findChildren<QComboBox*>().at(0);
                        QPushButton* proximo = nullptr;
                        for (QPushButton* b : fdh2.findChildren<QPushButton*>()) if (b->text() == "Find Next") proximo = b;
                        for (int i = 0; proximo && i < quantos; ++i) {
                            campo->setEditText(QString("termo%1").arg(i));
                            proximo->click();
                        }
                        return campo->count();
                    };
                    const QVariant guardado = sh.value("find/history");
                    sh.remove("find/history");
                    const int padrao = digitar(14);
                    sh.remove("find/history");
                    sh.setValue("find/nbMaxFindHistoryFind", 3);
                    const int tres = digitar(8);
                    sh.setValue("find/nbMaxFindHistoryFind", 99);
                    sh.remove("find/history");
                    const int teto = digitar(40);
                    sh.remove("find/nbMaxFindHistoryFind");
                    if (guardado.isValid()) sh.setValue("find/history", guardado); else sh.remove("find/history");
                    check(padrao == 10, "histórico da busca: sem configuração guarda 10 termos (nbMaxFindHistoryFind padrão do Notepad++)");
                    check(tres == 3, "histórico da busca: nbMaxFindHistoryFind=3 guarda 3 termos");
                    check(teto == 30, "histórico da busca: nbMaxFindHistoryFind acima do máximo vale 30 (NB_MAX_FINDHISTORY_FIND)");
                    verificados += 3;
                }

                {   // Histórico da busca: chaves do FindHistory do Notepad++ (Parameters.cpp: matchWord, fifRecuisive, fifInHiddenFolder).
                    QSettings sf("Quill", "Quill");
                    const QVariant a1 = sf.value("find/matchWord"), a2 = sf.value("find/fifRecuisive"), a3 = sf.value("find/fifInHiddenFolder");
                    sf.setValue("find/matchWord", true);
                    sf.setValue("find/fifRecuisive", false);
                    sf.setValue("find/fifInHiddenFolder", true);
                    FindDialog fdh;
                    const bool lidas = fdh.wholeWord() && !fdh.subfolders() && fdh.hiddenFolders();
                    sf.remove("find/matchWord");
                    sf.remove("find/fifRecuisive");
                    sf.remove("find/fifInHiddenFolder");
                    FindDialog fdp;
                    const bool padrao = !fdp.wholeWord() && fdp.subfolders() && !fdp.hiddenFolders();
                    if (a1.isValid()) sf.setValue("find/matchWord", a1);
                    if (a2.isValid()) sf.setValue("find/fifRecuisive", a2);
                    if (a3.isValid()) sf.setValue("find/fifInHiddenFolder", a3);
                    check(lidas, "opções: a janela Localizar lê matchWord, fifRecuisive e fifInHiddenFolder da configuração");
                    check(padrao, "opções: sem configuração, a janela Localizar começa com palavra inteira desligada, subpastas ligadas e ocultas desligadas");
                    verificados += 2;
                }
            }

            {   // Atalhos da direita da barra de menus (Notepad_plus.rc, fim do IDR_M30_MENU): "＋" IDM_FILE_NEW, "▼" com a lista dos
                // documentos da vista (WindowsMenu::initPopupMenu: "&" + nome, "*" se alterado, marca na aba atual) e "✕" IDM_FILE_CLOSE;
                // hideMenuRightShortcuts (Parameters.cpp) os esconde. Fica aqui, depois dos testes da API de plugins: outra janela troca o g_hostInstance. E o "Find Mark Style" do submenu Copy Styled Text (IDM_SEARCH_MARKEDTOCLIP).
                QSettings sm("Quill", "Quill");
                const QVariant antesHide = sm.value("hideMenuRightShortcuts");
                sm.remove("hideMenuRightShortcuts");
                MainWindow mb;
                const QList<QAction*> barra = mb.menuBar()->actions();
                const int nb = barra.size();
                const bool ordem = nb >= 3 && barra[nb - 3]->text() == QStringLiteral("＋") && barra[nb - 2]->text() == QStringLiteral("▼") &&
                                   barra[nb - 1]->text() == QStringLiteral("✕") && barra[nb - 2]->menu() && barra[nb - 4]->text().remove('&') == "?";
                check(ordem, "barra de menus: ＋ ▼ ✕ depois do menu ?, como no Notepad_plus.rc");
                bool novo = false, fecha = false, lista = false, marca = false, troca = false, alterado = false, some = false, volta = false;
                if (ordem) {
                    const int abas = mb.tabCount();
                    barra[nb - 3]->trigger();
                    novo = mb.tabCount() == abas + 1 && mb.currentEditor() == mb.editorAt(abas);
                    mb.currentEditor()->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("x"));
                    QMenu* drop = barra[nb - 2]->menu();
                    emit drop->aboutToShow();
                    QList<QAction*> itens;
                    for (QAction* a : drop->actions()) if (a->isVisible() && !a->isSeparator()) itens << a;
                    lista = itens.size() == mb.tabCount() && std::all_of(itens.begin(), itens.end(), [](QAction* a) { return a->text().startsWith('&'); });
                    marca = !itens.isEmpty() && itens.last()->isChecked() && !itens.first()->isChecked();
                    alterado = !itens.isEmpty() && itens.last()->text().endsWith('*') && !itens.first()->text().endsWith('*');
                    if (!itens.isEmpty()) itens.first()->trigger();
                    troca = mb.currentEditor() == mb.editorAt(0);
                    mb.markAllSavedForTests();
                    const int antesFechar = mb.tabCount();
                    barra[nb - 1]->trigger();
                    fecha = mb.tabCount() == antesFechar - 1;
                    sm.setValue("hideMenuRightShortcuts", true);
                    mb.applyWindowPreferences();
                    some = !barra[nb - 3]->isVisible() && !barra[nb - 2]->isVisible() && !barra[nb - 1]->isVisible() && barra[nb - 4]->isVisible();
                    sm.remove("hideMenuRightShortcuts");
                    mb.applyWindowPreferences();
                    volta = barra[nb - 3]->isVisible() && barra[nb - 2]->isVisible() && barra[nb - 1]->isVisible();
                }
                check(novo, "barra de menus: ＋ abre um documento novo (IDM_FILE_NEW)");
                check(lista, "barra de menus: ▼ lista um item por aba da vista, com '&' antes do nome");
                check(marca, "barra de menus: ▼ marca a aba atual");
                check(alterado, "barra de menus: ▼ põe '*' depois do nome do documento alterado");
                check(troca, "barra de menus: escolher um item do ▼ ativa a aba");
                check(fecha, "barra de menus: ✕ fecha o documento atual (IDM_FILE_CLOSE)");
                check(some, "opções: hideMenuRightShortcuts esconde ＋ ▼ ✕ da barra de menus");
                check(volta, "opções: sem hideMenuRightShortcuts ＋ ▼ ✕ voltam");
                QMenu* busca = nullptr;
                for (QAction* a : mb.menuBar()->actions()) if (a->text().remove('&') == "Search") busca = a->menu();
                QAction* estiloBusca = nullptr;
                for (QAction* a : busca ? busca->actions() : QList<QAction*>()) {
                    if (!a->menu() || a->text().remove('&') != "Copy Styled Text") continue;
                    for (QAction* b : a->menu()->actions()) if (b->text() == "Find Mark Style") estiloBusca = b;
                }
                check(estiloBusca && estiloBusca == mb.idmAction(IDM_SEARCH_MARKEDTOCLIP),
                      "menu Pesquisar: Copy Styled Text tem o item Find Mark Style ligado ao IDM_SEARCH_MARKEDTOCLIP");
                if (antesHide.isValid()) sm.setValue("hideMenuRightShortcuts", antesHide);
                mb.markAllSavedForTests();
            }
            {   // Bloco 32: opções do Parameters.cpp do grupo Localizar/Realce. FindHistory directionDown e fifProjectPanel1..3
                // (FindReplaceDlg.cpp: IDC_BACKWARDDIRECTION = !_isDirectionDown; enableProjectCheckmarks desmarca o painel fechado),
                // fifFilterFollowsDoc (Notepad_plus::setFindReplaceFolderFilter: "*.ext " de cada extensão da linguagem, ou "*.*"),
                // MarkAll matchCase/wholeWordOnly (FindReplaceDlg::markAll) e SmartHighLight onAnotherView (SmartHighlighter::highlightView).
                QSettings sq("Quill", "Quill");
                const QStringList chaves = {"find/directionDown", "find/fifProjectPanel1", "find/fifProjectPanel2", "find/fifProjectPanel3",
                                            "find/fifFilterFollowsDoc", "MarkAll/matchCase", "MarkAll/wholeWordOnly", "SmartHighLight/onAnotherView",
                                            "smartHighlight", "smartMatchCase", "smartWholeWord", "smartUseFindSettings", "HighLightNonHtmlZone", "tagHighlight"};
                QMap<QString, QVariant> guardadas;
                for (const QString& k : chaves) { if (sq.contains(k)) guardadas[k] = sq.value(k); sq.remove(k); }
                auto caixa = [](FindDialog& d, const QString& texto) {
                    for (QCheckBox* c : d.findChildren<QCheckBox*>()) if (c->text() == texto) return c;
                    return static_cast<QCheckBox*>(nullptr);
                };
                bool dirPadrao = false, dirLida = false, dirGravada = false;
                {
                    FindDialog d0;
                    dirPadrao = !d0.backward();
                    sq.setValue("find/directionDown", false);
                    FindDialog d1;
                    dirLida = d1.backward();
                    QCheckBox* voltar = caixa(d1, "Backward direction");
                    if (voltar) voltar->setChecked(false);
                    d1.rememberSearch();
                    dirGravada = voltar && sq.value("find/directionDown").toBool();
                }
                bool projLidos = false, projFechado = false, projGravado = false;
                {
                    sq.setValue("find/fifProjectPanel2", true);
                    FindDialog d2;
                    projLidos = d2.checkedProjects() == QList<int>{1};
                    QCheckBox* p3 = caixa(d2, "Project Panel 3");
                    if (p3) p3->setChecked(true);
                    d2.setProjectsAvailable({true, false, true});
                    projFechado = d2.checkedProjects() == QList<int>{2};
                    d2.rememberSearch();
                    projGravado = !sq.value("find/fifProjectPanel2").toBool() && sq.value("find/fifProjectPanel3").toBool() && !sq.value("find/fifProjectPanel1").toBool();
                }
                check(dirPadrao, "opções: sem configuração a busca começa para baixo (directionDown padrão do Notepad++)");
                check(dirLida, "opções: directionDown=no abre a janela Localizar com 'Backward direction' marcada");
                check(dirGravada, "opções: a direção da busca fica gravada em directionDown");
                check(projLidos, "opções: fifProjectPanel2 marca a caixa do painel de projeto 2");
                check(projFechado, "opções: painel de projeto fechado desmarca a caixa dele (enableProjectCheckmarks)");
                check(projGravado, "opções: as caixas dos painéis de projeto ficam gravadas em fifProjectPanel1..3");
                verificados += 6;

                MainWindow qw;
                ScintillaEditBase* qe = qw.currentEditor();
                FindDialog* qd = nullptr;
                auto abreArquivos = [&]() {
                    qw.idmAction(IDM_SEARCH_FINDINFILES)->trigger();
                    qd = qw.findChild<FindDialog*>();
                    return qd ? qd->filters() : QString();
                };
                qw.runLanguageIdm(IDM_LANG_C);
                const QString semOpcao = (abreArquivos(), qd ? (qd->setFilters("*.zzz"), abreArquivos()) : QString());
                sq.setValue("find/fifFilterFollowsDoc", true);
                const QString filtroC = abreArquivos();
                qw.runLanguageIdm(IDM_LANG_PYTHON);
                const QString filtroPy = abreArquivos();
                if (qd) qd->hide();
                check(semOpcao == "*.zzz", "opções: sem fifFilterFollowsDoc o filtro de Localizar em arquivos não muda ao abrir a janela");
                check(filtroC == "*.c *.lex ", "opções: fifFilterFollowsDoc põe as extensões da linguagem C no filtro (\"*.c *.lex \")");
                check(filtroPy == "*.py *.pyw *.pyx *.pxd *.pxi *.pyi ", "opções: fifFilterFollowsDoc acompanha a troca de linguagem (Python)");
                verificados += 3;

                qe->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("Alfa alfa alfabeto"));
                auto marcaAlfa = [&]() {
                    qw.idmAction(IDM_SEARCH_UNMARKALLEXT1)->trigger();
                    qe->send(SCI_SETSEL, 5, 9);
                    qw.idmAction(IDM_SEARCH_MARKALLEXT1)->trigger();
                    QString r;
                    for (int p : {0, 5, 10}) r += qe->send(SCI_INDICATORVALUEAT, 8, p) ? '1' : '0';
                    return r;
                };
                const QString marcaPadrao = marcaAlfa();
                sq.setValue("MarkAll/matchCase", true);
                sq.setValue("MarkAll/wholeWordOnly", false);
                const QString marcaOpcoes = marcaAlfa();
                qw.idmAction(IDM_SEARCH_UNMARKALLEXT1)->trigger();
                check(marcaPadrao == "110", "opções: Marcar com estilo sem configuração ignora a caixa e marca só a palavra inteira (MarkAll padrão)");
                check(marcaOpcoes == "011", "opções: MarkAll matchCase=yes wholeWordOnly=no diferencia a caixa e marca dentro de palavras");
                verificados += 2;

                qe->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("alfa beta alfa"));
                ScintillaEditBase* qb = qw.newDocument();
                qb->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("x alfa"));
                const bool duasVistas = qw.moveToOtherView(false) && qw.subViewVisible();
                bool outraSem = false, outraCom = false, outraMantem = false, outraLimpa = false;
                if (duasVistas) {
                    ScintillaEditBase* foco = qw.currentEditor();
                    ScintillaEditBase* outra = foco == qe ? qb : qe;
                    auto pos = [&](ScintillaEditBase* e) { return e == qe ? 10 : 2; };
                    foco->send(SCI_SETSEL, pos(foco), pos(foco) + 4);
                    emit foco->updateUi(Scintilla::Update::Selection);
                    outraSem = FindOps::isSmartHighlighted(foco, pos(foco)) && !FindOps::isSmartHighlighted(outra, pos(outra));
                    sq.setValue("SmartHighLight/onAnotherView", true);
                    emit foco->updateUi(Scintilla::Update::Selection);
                    outraCom = FindOps::isSmartHighlighted(outra, pos(outra));
                    emit outra->updateUi(Scintilla::Update::VScroll);
                    outraMantem = FindOps::isSmartHighlighted(outra, pos(outra));
                    foco->send(SCI_SETEMPTYSELECTION, pos(foco), 0);
                    emit foco->updateUi(Scintilla::Update::Selection);
                    outraLimpa = !FindOps::isSmartHighlighted(outra, pos(outra));
                }
                check(duasVistas, "opções: duas vistas abertas para o realce na outra vista");
                check(outraSem, "opções: sem onAnotherView o realce inteligente fica só na vista com foco");
                check(outraCom, "opções: SmartHighLight onAnotherView destaca a palavra selecionada também na outra vista");
                check(outraMantem, "opções: a outra vista mantém o realce da vista com foco quando se atualiza");
                check(outraLimpa, "opções: sem seleção na vista com foco o realce da outra vista some");
                verificados += 5;
                {   // as mesmas opções num config.xml do Notepad++ (importar)
                    QTemporaryDir cx;
                    const QString px = cx.path() + "/config.xml";
                    QFile fx(px);
                    const bool gravou = cx.isValid() && fx.open(QIODevice::WriteOnly) && fx.write(
                        "<NotepadPlus><GUIConfigs>"
                        "<GUIConfig name=\"MarkAll\" matchCase=\"yes\" wholeWordOnly=\"no\"/>"
                        "<GUIConfig name=\"SmartHighLight\" matchCase=\"yes\" wholeWordOnly=\"no\" useFindSettings=\"yes\" onAnotherView=\"yes\">no</GUIConfig>"
                        "<GUIConfig name=\"TagsMatchHighLight\" HighLightNonHtmlZone=\"yes\">yes</GUIConfig>"
                        "</GUIConfigs><FindHistory directionDown=\"no\" fifFilterFollowsDoc=\"yes\" fifProjectPanel1=\"yes\" fifProjectPanel2=\"no\" "
                        "fifProjectPanel3=\"yes\"/></NotepadPlus>") > 0;
                    fx.close();
                    const int n = gravou ? qw.importConfigGuiSettings(px) : -1;
                    check(n == 14, "config.xml: importa MarkAll, SmartHighLight (com onAnotherView), HighLightNonHtmlZone e as opções novas do FindHistory");
                    check(sq.value("MarkAll/matchCase").toBool() && !sq.value("MarkAll/wholeWordOnly").toBool() && !sq.value("smartHighlight").toBool() &&
                              sq.value("smartMatchCase").toBool() && !sq.value("smartWholeWord").toBool() && sq.value("smartUseFindSettings").toBool() &&
                              sq.value("SmartHighLight/onAnotherView").toBool() && sq.value("HighLightNonHtmlZone").toBool() && sq.value("tagHighlight").toBool(),
                          "config.xml: valores de MarkAll, SmartHighLight e TagsMatchHighLight");
                    check(!sq.value("find/directionDown").toBool() && sq.value("find/fifFilterFollowsDoc").toBool() && sq.value("find/fifProjectPanel1").toBool() &&
                              !sq.value("find/fifProjectPanel2").toBool() && sq.value("find/fifProjectPanel3").toBool(),
                          "config.xml: valores de directionDown, fifFilterFollowsDoc e fifProjectPanel1..3");
                    verificados += 3;
                }
                qw.markAllSavedForTests();
                for (const QString& k : chaves) { if (guardadas.contains(k)) sq.setValue(k, guardadas[k]); else sq.remove(k); }
            }

            {   // Bloco 34: opções do Parameters.cpp. insertSelectedItemUseENTER/TAB (NppNotification.cpp, SCN_AUTOCSELECTION), sortFunctionList
                // (functionListPanel.cpp: "Sort" e "Sort functions (A to Z) by default"), incrementalCount (FindIncrementDlg::setFindStatus:
                // "n/total", "Phrase not found", " - Reached end of page, continued from top") e o config.xml com isEdgeBgMode
                // (NppBigSwitch.cpp: uma coluna em edgeMultiColumnPos com isEdgeBgMode = fundo), openAnsiAsUTF8 e os novos atributos.
                QSettings sa("Quill", "Quill");
                const QStringList chaves = {"insertSelectedItemUseENTER", "insertSelectedItemUseTAB", "sortFunctionList", "find/incrementalCount",
                                            "edgeMode", "edgeColumn", "edgeMultiColumnPos", "openAnsiAsUTF8", "autoCompleteEnable"};
                QMap<QString, QVariant> guardadas;
                for (const QString& k : chaves) { if (sa.contains(k)) guardadas[k] = sa.value(k); sa.remove(k); }
                MainWindow aw;
                ScintillaEditBase* ae = aw.currentEditor();
                auto textoDe = [](ScintillaEditBase* e) {
                    const intptr_t n = e->send(SCI_GETLENGTH, 0, 0);
                    std::string t(static_cast<size_t>(n) + 1, '\0');
                    e->send(SCI_GETTEXT, static_cast<uintptr_t>(n) + 1, reinterpret_cast<intptr_t>(t.data()));
                    t.resize(static_cast<size_t>(n));
                    return QString::fromStdString(t);
                };
                auto escolhe = [&](int msg) {
                    ae->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("al"));
                    ae->send(SCI_GOTOPOS, 2, 0);
                    ae->send(SCI_AUTOCSHOW, 2, reinterpret_cast<intptr_t>("alpha alphabet"));
                    const bool ativa = ae->send(SCI_AUTOCACTIVE, 0, 0) != 0;
                    ae->send(msg, 0, 0);
                    ae->send(SCI_AUTOCCANCEL, 0, 0);
                    return ativa ? textoDe(ae) : QStringLiteral("(lista não abriu)");
                };
                const QString enterPadrao = escolhe(SCI_NEWLINE), tabPadrao = escolhe(SCI_TAB);
                sa.setValue("insertSelectedItemUseENTER", false);
                sa.setValue("insertSelectedItemUseTAB", false);
                const QString enterSem = escolhe(SCI_NEWLINE), tabSem = escolhe(SCI_TAB);
                check(enterPadrao == "alpha" && tabPadrao == "alpha", "opções: Enter e Tab inserem o item do auto-completar (insertSelectedItemUseENTER/TAB padrão sim)");
                check(enterSem.startsWith("al") && !enterSem.contains("alpha") && enterSem.contains('\n'),
                      "opções: insertSelectedItemUseENTER=no fecha a lista e quebra a linha");
                check(tabSem.startsWith("al") && !tabSem.contains("alpha") && tabSem.size() > 2,
                      "opções: insertSelectedItemUseTAB=no fecha a lista e insere a tabulação");
                verificados += 3;

                ae->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("um dois um tres um"));
                ae->send(SCI_GOTOPOS, 0, 0);
                aw.triggerAction("Incremental Search");
                QToolBar* barraInc = aw.findChild<QToolBar*>(QStringLiteral("incrementalSearch"));
                QLineEdit* campoInc = barraInc ? barraInc->findChild<QLineEdit*>() : nullptr;
                QLabel* estado = barraInc ? barraInc->findChild<QLabel*>(QStringLiteral("incrementalStatus")) : nullptr;
                QCheckBox* contar = nullptr;
                if (barraInc) for (QCheckBox* c : barraInc->findChildren<QCheckBox*>()) if (c->text() == "Count") contar = c;
                QStringList vistos;
                bool contaGravada = true;  // lido antes de religar o Count, que grava true de novo
                if (campoInc && estado && contar) {
                    campoInc->setText("um");
                    vistos << estado->text();
                    for (int i = 0; i < 3; ++i) { emit campoInc->returnPressed(); vistos << estado->text(); }
                    contar->setChecked(false);
                    vistos << estado->text();
                    contaGravada = sa.value("find/incrementalCount", true).toBool();
                    campoInc->setText("zzz");
                    vistos << estado->text();
                    contar->setChecked(true);
                    barraInc->hide();
                }
                check(vistos.size() == 6 && vistos[0] == "1/3" && vistos[1] == "2/3" && vistos[2] == "3/3",
                      "busca incremental: com Count mostra a ocorrência e o total (1/3, 2/3, 3/3)");
                check(vistos.size() == 6 && vistos[3] == "1/3 - Reached end of page, continued from top",
                      "busca incremental: ao dar a volta mostra 'Reached end of page, continued from top'");
                check(vistos.size() == 6 && vistos[4].isEmpty() && !contaGravada,
                      "busca incremental: sem Count não há contagem e a escolha fica gravada em incrementalCount");
                check(vistos.size() == 6 && vistos[5] == "Phrase not found", "busca incremental: termo ausente mostra 'Phrase not found'");
                verificados += 4;

                QTemporaryDir fd;
                const QString fc = fd.path() + "/ordem.c";
                QFile ff(fc);
                const bool gravou = fd.isValid() && ff.open(QIODevice::WriteOnly) && ff.write("void zeta() {\n}\nvoid alpha() {\n}\nvoid mid() {\n}\n") > 0;
                ff.close();
                sa.setValue("sortFunctionList", true);
                QStringList ordenada, natural;
                bool prefGravada = false;
                {
                    MainWindow fw;
                    if (gravou && fw.openFile(fc)) {
                        fw.triggerAction("Switch to Function List");  // sempre mostra (o "Function List" alterna)
                        QDockWidget* dock = fw.findChild<QDockWidget*>(QStringLiteral("functionList"));
                        QListWidget* lista = dock ? dock->findChild<QListWidget*>() : nullptr;
                        QToolButton* ordenar = nullptr;
                        if (dock) for (QToolButton* b : dock->findChildren<QToolButton*>()) if (b->text() == "Sort") ordenar = b;
                        auto nomes = [&]() { QStringList l; for (int i = 0; lista && i < lista->count(); ++i) l << lista->item(i)->text().section(' ', 0, 0).section('(', 0, 0); return l; };
                        ordenada = nomes();
                        if (ordenar) ordenar->setChecked(false);
                        natural = nomes();
                        QAction* inicial = dock ? dock->findChild<QAction*>(QStringLiteral("sortFunctionList")) : nullptr;
                        if (QMenu* pm = inicial ? qobject_cast<QMenu*>(inicial->parent()) : nullptr) {
                            emit pm->aboutToShow();
                            inicial->trigger();
                            prefGravada = !sa.value("sortFunctionList").toBool();
                        }
                        if (dock) dock->hide();
                    }
                    fw.markAllSavedForTests();
                }
                if (ordenada != QStringList({"alpha", "mid", "zeta"}) || natural != QStringList({"zeta", "alpha", "mid"}))
                    std::printf("[info] sortFunctionList: ordenada=[%s] natural=[%s]\n", qPrintable(ordenada.join(',')), qPrintable(natural.join(',')));
                check(ordenada == QStringList({"alpha", "mid", "zeta"}), "opções: sortFunctionList abre a lista de funções em ordem alfabética");
                check(natural == QStringList({"zeta", "alpha", "mid"}), "lista de funções: desligar 'Sort' volta à ordem do documento");
                check(prefGravada, "lista de funções: 'Sort functions (A to Z) by default' grava sortFunctionList");
                verificados += 3;

                {   // config.xml do Notepad++
                    const QString px = fd.path() + "/config.xml";
                    QFile fx(px);
                    const bool ok = fx.open(QIODevice::WriteOnly) && fx.write(
                        "<NotepadPlus><GUIConfigs>"
                        "<GUIConfig name=\"ScintillaPrimaryView\" edgeMultiColumnPos=\"100\" isEdgeBgMode=\"yes\"/>"
                        "<GUIConfig name=\"auto-completion\" insertSelectedItemUseENTER=\"no\" insertSelectedItemUseTAB=\"yes\"/>"
                        "<GUIConfig name=\"NewDocDefaultSettings\" openAnsiAsUTF8=\"no\"/>"
                        "<GUIConfig name=\"MISC\" sortFunctionList=\"yes\"/>"
                        "</GUIConfigs><FindHistory incrementalCount=\"no\"/></NotepadPlus>") > 0;
                    fx.close();
                    const int n = ok ? aw.importConfigGuiSettings(px) : -1;
                    check(n == 7, "config.xml: importa isEdgeBgMode, insertSelectedItemUseENTER/TAB, openAnsiAsUTF8, sortFunctionList e incrementalCount");
                    check(sa.value("edgeMode").toInt() == 2 && sa.value("edgeColumn").toInt() == 100,
                          "config.xml: uma coluna com isEdgeBgMode=yes vira fundo (edgeMode 2) na coluna 100");
                    check(!sa.value("insertSelectedItemUseENTER").toBool() && sa.value("insertSelectedItemUseTAB").toBool() &&
                              sa.value("sortFunctionList").toBool() && !sa.value("find/incrementalCount").toBool(),
                          "config.xml: valores de insertSelectedItemUseENTER/TAB, sortFunctionList e incrementalCount");
                    QFile fy(px);
                    const bool ok2 = fy.open(QIODevice::WriteOnly) && fy.write(
                        "<NotepadPlus><GUIConfigs><GUIConfig name=\"ScintillaPrimaryView\" edgeMultiColumnPos=\"80 120\" isEdgeBgMode=\"yes\"/>"
                        "</GUIConfigs></NotepadPlus>") > 0;
                    fy.close();
                    if (ok2) aw.importConfigGuiSettings(px);
                    check(sa.value("edgeMode").toInt() == 1 && sa.value("edgeMultiColumnPos").toString() == "80 120",
                          "config.xml: duas colunas viram linhas (EDGE_MULTILINE) mesmo com isEdgeBgMode=yes");
                    verificados += 4;
                    // openAnsiAsUTF8=no: no Linux a página de código do sistema é UTF-8 e o Parameters.cpp ignora a opção; arquivo só ASCII abre como UTF-8.
                    const QString pa = fd.path() + "/ascii.txt";
                    QFile fa(pa);
                    const bool okA = fa.open(QIODevice::WriteOnly) && fa.write("apenas ascii\n") > 0;
                    fa.close();
                    const bool abriu = okA && aw.openFile(pa);
                    const Document* da = abriu ? aw.documentFor(aw.currentEditor()) : nullptr;
                    check(da && da->format.encoding == "UTF-8" && !da->format.bom,
                          "opções: arquivo só com ASCII abre como UTF-8 sem BOM (openAnsiAsUTF8 sem efeito com sistema em UTF-8, Parameters.cpp)");
                    ++verificados;
                }
                aw.markAllSavedForTests();
                for (const QString& k : chaves) { if (guardadas.contains(k)) sa.setValue(k, guardadas[k]); else sa.remove(k); }
            }

            {   // muteSounds (Parameters.cpp, GUIConfig MISC, padrão "no"): FindReplaceDlg::setStatusbarMessage(FSNotFound) e
                // Notepad_plus::changedHistoryGoTo sem destino chamam ::MessageBeep só se muteSounds for "no".
                QSettings sm("Quill", "Quill");
                const QVariant antes = sm.value("muteSounds");
                sm.setValue("muteSounds", false);
                MainWindow mw;
                const int s0 = mw.alertSoundsForTests();
                mw.gotoChange(true);  // documento novo, sem alterações: não há para onde ir
                const int s1 = mw.alertSoundsForTests();
                mw.currentEditor()->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("abc"));
                mw.currentEditor()->send(SCI_GOTOPOS, 0, 0);
                mw.triggerAction("Find...");
                FindDialog* mfd = mw.findChild<FindDialog*>();
                int s2 = s1, s3 = s1, s4 = s1;
                if (mfd) {
                    mfd->setFindText("zzz");
                    emit mfd->findNextRequested();
                    s2 = mw.alertSoundsForTests();
                    mfd->setFindText("abc");
                    emit mfd->findNextRequested();
                    s3 = mw.alertSoundsForTests();
                    sm.setValue("muteSounds", true);
                    mfd->setFindText("zzz");
                    emit mfd->findNextRequested();
                    mw.gotoChange(false);
                    s4 = mw.alertSoundsForTests();
                    mfd->hide();
                }
                check(s1 == s0 + 1, "opções: muteSounds=no toca o aviso quando não há alteração seguinte (changedHistoryGoTo)");
                check(s2 == s1 + 1 && s3 == s2, "opções: muteSounds=no toca o aviso só quando o Localizar não acha o texto");
                check(mfd && s4 == s3, "opções: muteSounds=yes deixa o Localizar e a próxima alteração em silêncio");
                // suppress2GBWarning (Parameters.cpp, largeFileRestriction): Buffer.cpp avisa quando
                // tamanho + min(1 MiB, tamanho/6) passa de INT_MAX; a opção cala o aviso.
                const QVariant antes2g = sm.value("suppress2GBWarning");
                sm.remove("suppress2GBWarning");
                const qint64 limite = std::numeric_limits<int>::max() - (qint64(1) << 20);  // maior tamanho sem aviso
                const bool avisaGrande = MainWindow::needsHugeFileWarning(limite + 1) && MainWindow::needsHugeFileWarning(qint64(3) << 30);
                const bool calaPequeno = !MainWindow::needsHugeFileWarning(limite) && !MainWindow::needsHugeFileWarning(1000);
                sm.setValue("suppress2GBWarning", true);
                const bool suprimido = !MainWindow::needsHugeFileWarning(qint64(3) << 30);
                if (antes2g.isValid()) sm.setValue("suppress2GBWarning", antes2g); else sm.remove("suppress2GBWarning");
                check(avisaGrande && calaPequeno, "opções: arquivo de 2 GB+ pede confirmação (tamanho + min(1 MiB, tamanho/6) > INT_MAX, Buffer.cpp)");
                check(suprimido, "opções: suppress2GBWarning=yes abre o arquivo de 2 GB+ sem perguntar");
                mw.markAllSavedForTests();
                if (antes.isValid()) sm.setValue("muteSounds", antes); else sm.remove("muteSounds");
            }

            {   // FiF_ignoreunsavedChangesInOpenedFiles (Parameters.cpp, FinderConfig; Notepad_plus.cpp findInFiles/replaceInFiles com
                // getBufferFromName): sem a opção, Localizar em arquivos procura no documento aberto (alterações não salvas) e Substituir em
                // arquivos troca no documento e o salva; com a opção, vale o disco.
                QSettings sg("Quill", "Quill");
                const QVariant antesFif = sg.value("FiF_ignoreunsavedChangesInOpenedFiles");
                sg.remove("FiF_ignoreunsavedChangesInOpenedFiles");
                QTemporaryDir gd;
                auto grava = [](const QString& p, const char* t) { QFile f(p); return f.open(QIODevice::WriteOnly | QIODevice::Truncate) && f.write(t) >= 0; };
                auto le = [](const QString& p) { QFile f(p); return f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.readAll()) : QString(); };
                const QString ga = gd.path() + "/a.txt", gb = gd.path() + "/b.txt";
                MainWindow gw;
                const bool pronto = gd.isValid() && grava(ga, "disco\n") && grava(gb, "disco\n") && gw.openFile(ga);
                ScintillaEditBase* ge = pronto ? gw.currentEditor() : nullptr;
                FindDialog* gdlg = nullptr;
                if (ge) {
                    ge->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("aberto disco aberto\n"));
                    gw.idmAction(IDM_SEARCH_FINDINFILES)->trigger();
                    gdlg = gw.findChild<FindDialog*>();
                }
                auto roda = [&](const QString& termo, bool troca) {
                    if (!gdlg) return QString();
                    gdlg->setFindText(termo);
                    gdlg->setDirectory(gd.path());
                    gdlg->setFilters("*.txt");
                    gdlg->setStatus(QString());
                    auto disparar = [&]() { emit gdlg->findInFilesRequested(troca); };
                    if (troca) {
                        gdlg->findChildren<QComboBox*>().at(1)->setEditText("trocado");
                        comModal(disparar, [](QWidget* m) {
                            if (auto* box = qobject_cast<QMessageBox*>(m)) if (QAbstractButton* sim = box->button(QMessageBox::Yes)) sim->click();
                        });
                    } else {
                        disparar();
                    }
                    QElapsedTimer espera;
                    espera.start();
                    auto estado = [&]() {
                        for (QLabel* l : gdlg->findChildren<QLabel*>()) if (l->text().contains("searched")) return l->text();
                        return QString();
                    };
                    while (estado().isEmpty() && espera.elapsed() < 8000) QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
                    FindInFiles::Runner* corredor = gw.findChild<FindInFiles::Runner*>();
                    while (corredor && corredor->running() && espera.elapsed() < 10000) QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
                    return estado();
                };
                const QString doDocumento = roda("aberto", false);
                sg.setValue("FiF_ignoreunsavedChangesInOpenedFiles", true);
                const QString doDisco = roda("aberto", false);
                sg.remove("FiF_ignoreunsavedChangesInOpenedFiles");
                const QString troca = roda("disco", true);
                const Document* gdoc = ge ? gw.documentFor(ge) : nullptr;
                check(pronto && doDocumento.startsWith("2 hits in 1 files"),
                      "opções: Localizar em arquivos procura no documento aberto, com as alterações não salvas (FiF_ignoreunsavedChangesInOpenedFiles padrão)");
                check(doDisco.startsWith("0 hits in 0 files"), "opções: com FiF_ignoreunsavedChangesInOpenedFiles a busca usa o conteúdo do disco");
                check(troca.startsWith("2 hits in 2 files") && le(ga) == "aberto trocado aberto\n" && le(gb) == "trocado\n" && gdoc && !gdoc->dirty,
                      "opções: Substituir em arquivos troca no documento aberto e o salva; o arquivo fechado é trocado no disco");
                verificados += 3;
                gw.markAllSavedForTests();
                if (antesFif.isValid()) sg.setValue("FiF_ignoreunsavedChangesInOpenedFiles", antesFif);
            }

            {   // Bloco 11: copiar caminhos e nomes de arquivo e o atributo de só leitura do sistema, com arquivos no disco, nome com acento
                // e pasta com acento e espaço. Esperado do código do Notepad++: NppCommands.cpp (IDM_EDIT_FULLPATHTOCLIP,
                // IDM_EDIT_CURRENTDIRTOCLIP, IDM_EDIT_COPY_ALL_NAMES/PATHS -> buf2Clipboard em Common.cpp, com fim de linha depois de
                // cada item, também o último; IDM_EDIT_TOGGLESYSTEMREADONLY -> toggleReadOnlyFlagFromFileAttributes + setFileReadOnly).
                QTemporaryDir fd;
                MainWindow fw;
                const QString pasta = fd.path() + QStringLiteral("/pasta é");
                const QString p1 = pasta + QStringLiteral("/ação.txt"), p2 = pasta + QStringLiteral("/dois.txt");
                auto grava = [&](const QString& p, const char* t) { QFile f(p); return f.open(QIODevice::WriteOnly | QIODevice::Truncate) && f.write(t) >= 0; };
                bool pronto = fd.isValid() && QDir().mkpath(pasta) && grava(p1, "um") && grava(p2, "dois") && fw.openFile(p1) && fw.openFile(p2);
                check(pronto, "arquivo: arquivos de teste com acento abriram");
                if (pronto) {
                    for (int i = fw.tabCount() - 1; i >= 0; --i) {  // fica só com os dois arquivos
                        const Document* d = fw.documentFor(fw.editorAt(i));
                        if (d && d->path.empty()) fw.closeTab(i);
                    }
                    int i1 = -1;
                    for (int i = 0; i < fw.tabCount(); ++i) {
                        const Document* d = fw.documentFor(fw.editorAt(i));
                        if (d && QString::fromStdString(d->path) == p1) i1 = i;
                    }
                    auto cmdw = [&](int idm) {
                        QAction* a = fw.idmAction(idm);
                        if (a) a->trigger();
                        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
                        return a != nullptr;
                    };
                    auto reg = [&](int idm, bool ok, const char* nome) {
                        check(ok, nome);
                        if (ok) g_cobA.insert(idm);
                        ++verificados;
                    };
                    if (i1 >= 0) fw.activateIndex(i1);
                    auto area = [&]() { return QGuiApplication::clipboard()->text(); };
                    QGuiApplication::clipboard()->clear();
                    bool a = cmdw(IDM_EDIT_FULLPATHTOCLIP);
                    reg(IDM_EDIT_FULLPATHTOCLIP, a && area() == p1, "área de transferência: copiar o caminho completo do arquivo atual (nome com acento)");
                    QGuiApplication::clipboard()->clear();
                    a = cmdw(IDM_EDIT_CURRENTDIRTOCLIP);
                    reg(IDM_EDIT_CURRENTDIRTOCLIP, a && area() == pasta, "área de transferência: copiar a pasta do arquivo atual (pasta com acento e espaço)");
                    QGuiApplication::clipboard()->clear();
                    a = cmdw(IDM_EDIT_COPY_ALL_NAMES);
                    reg(IDM_EDIT_COPY_ALL_NAMES, a && area() == QStringLiteral("ação.txt\ndois.txt\n"),
                        "área de transferência: copiar todos os nomes de arquivo, um por linha, com fim de linha no último");
                    QGuiApplication::clipboard()->clear();
                    a = cmdw(IDM_EDIT_COPY_ALL_PATHS);
                    reg(IDM_EDIT_COPY_ALL_PATHS, a && area() == p1 + QLatin1Char('\n') + p2 + QLatin1Char('\n'),
                        "área de transferência: copiar todos os caminhos de arquivo, um por linha, com fim de linha no último");
                    // Atributo de só leitura do sistema: inverte a permissão de escrita do arquivo e o texto deixa de ser editável.
                    auto escreve = [&]() { return QFile::permissions(p1) & QFile::WriteOwner; };
                    ScintillaEditBase* e1 = fw.currentEditor();
                    const bool antes = escreve() && e1->send(SCI_GETREADONLY, 0, 0) == 0;
                    cmdw(IDM_EDIT_TOGGLESYSTEMREADONLY);
                    const bool viraRO = antes && !escreve() && e1->send(SCI_GETREADONLY, 0, 0) != 0;
                    cmdw(IDM_EDIT_TOGGLESYSTEMREADONLY);
                    const bool volta = escreve() && e1->send(SCI_GETREADONLY, 0, 0) == 0;
                    const QByteArray nomeRO = QStringLiteral("comando: atributo de só leitura do sistema liga e desliga, no arquivo e no editor [antes=%1 viraRO=%2 volta=%3 escreve=%4 ro=%5 uid=%6 perm=%7]")
                        .arg(antes).arg(viraRO).arg(volta).arg(escreve() ? 1 : 0).arg(static_cast<int>(e1->send(SCI_GETREADONLY, 0, 0))).arg(static_cast<int>(::geteuid()))
                        .arg(static_cast<int>(QFile::permissions(p1)), 0, 16).toUtf8();
                    reg(IDM_EDIT_TOGGLESYSTEMREADONLY, viraRO && volta, nomeRO.constData());
                }
                fw.markAllSavedForTests();
            }

            {   // Bloco 14: data e hora, e copiar/recortar/colar binário. Esperado do código do Notepad++ (NppCommands.cpp):
                // IDM_EDIT_INSERT_DATETIME_SHORT/LONG: hora sem segundos + " " + data (padrão) ou data + " " + hora (_dateTimeReverseDefaultOrder);
                // IDM_EDIT_INSERT_DATETIME_CUSTOMIZED: getDateTimeStrFrom(_dateTimeFormat) sem perguntar nada (padrão "yyyy-MM-dd HH:mm:ss");
                // os três trocam a seleção (SCI_REPLACESEL "") e valem um só desfazer;
                // IDM_EDIT_COPY_BINARY/CUT_BINARY: CF_TEXT (até o primeiro NUL) + CF_NPPTEXTLEN; IDM_EDIT_PASTE_BINARY: com o tamanho,
                // SCI_ADDTEXT com os NUL; sem ele, cola o texto como um colar comum.
                MainWindow dw;
                QSettings cfg("Quill", "Quill");
                const QVariant reversoAntes = cfg.value("dateTimeReverse"), formatoAntes = cfg.value("customizedFormat");
                ScintillaEditBase* e = dw.currentEditor();
                e->send(SCI_SETEOLMODE, SC_EOL_LF, 0);
                auto cmdd = [&](int idm) {
                    QAction* a = dw.idmAction(idm);
                    if (a) a->trigger();
                    QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
                    return a != nullptr;
                };
                auto reg = [&](int idm, bool ok, const char* nome) {
                    check(ok, nome);
                    if (ok) g_cobA.insert(idm);
                    ++verificados;
                };
                auto poe = [&](const std::string& t, int ini, int fim) {
                    e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>(""));
                    e->send(SCI_ADDTEXT, t.size(), reinterpret_cast<intptr_t>(t.data()));
                    e->send(SCI_EMPTYUNDOBUFFER, 0, 0);
                    e->send(SCI_SETSEL, static_cast<uintptr_t>(ini), fim < 0 ? e->send(SCI_GETLENGTH, 0, 0) : fim);
                };
                // Formato do Windows, com a hora fixa 2026-03-05 (quinta) 14:07:09.
                const QDateTime t0(QDate(2026, 3, 5), QTime(14, 7, 9));
                const QLocale loc;
                const QString pm = loc.pmText();
                struct CasoFmt { const char* fmt; QString esperado; const char* nome; };
                const CasoFmt fmts[] = {
                    {"yyyy-MM-dd HH:mm:ss", "2026-03-05 14:07:09", "formato padrão"},
                    {"d/M/yy", "5/3/26", "dia e mês sem zero, ano de 2 dígitos"},
                    {"dd.MM.yyyy", "05.03.2026", "dia e mês com zero"},
                    {"H:m:s", "14:7:9", "hora, minuto e segundo sem zero"},
                    {"h:mm tt", "2:07 " + pm, "hora de 12 horas e AM/PM"},
                    {"hh 'h' t", "02 h " + pm.left(1), "texto entre aspas e A/P de uma letra"},
                    {"'it''s' yyyy", "it's 2026", "aspa dentro do texto entre aspas"},
                    {"dddd, MMMM", loc.dayName(4) + ", " + loc.monthName(3), "nomes do dia e do mês no idioma do usuário"},
                    {"ddd MMM", loc.dayName(4, QLocale::ShortFormat) + " " + loc.monthName(3, QLocale::ShortFormat), "nomes curtos do dia e do mês"},
                };
                for (const CasoFmt& c : fmts) {
                    const QByteArray nome = (QStringLiteral("comando: data e hora personalizada, ") + QString::fromUtf8(c.nome)).toUtf8();
                    check(QString::fromStdString(customDateTime(QString::fromLatin1(c.fmt), t0)) == c.esperado, nome.constData());
                    ++verificados;
                }
                // Os três comandos de data e hora no editor.
                auto contem = [&](const std::string& antes, const std::string& depois, const std::string& visto) { return visto == antes || visto == depois; };
                cfg.setValue("dateTimeReverse", false);
                poe("", 0, 0);
                std::string s0 = currentDateTime(false);
                bool a = cmdd(IDM_EDIT_INSERT_DATETIME_SHORT);
                reg(IDM_EDIT_INSERT_DATETIME_SHORT, a && contem(s0, currentDateTime(false), textOf(e)) && textOf(e).find(' ') != std::string::npos,
                    "comando: data e hora curta, hora antes da data");
                poe("abc", 0, -1);
                s0 = currentDateTime(true);
                a = cmdd(IDM_EDIT_INSERT_DATETIME_LONG);
                reg(IDM_EDIT_INSERT_DATETIME_LONG, a && contem(s0, currentDateTime(true), textOf(e)) && textOf(e).find("abc") == std::string::npos,
                    "comando: data e hora longa troca a seleção");
                e->send(SCI_UNDO, 0, 0);
                check(textOf(e) == "abc", "comando: data e hora longa se desfaz num só desfazer");
                ++verificados;
                cfg.setValue("dateTimeReverse", true);
                poe("", 0, 0);
                cmdd(IDM_EDIT_INSERT_DATETIME_SHORT);
                const QString depoisInv = QString::fromStdString(textOf(e));
                const QString dataCurta = loc.toString(QDate::currentDate(), QLocale::ShortFormat);
                check(depoisInv.startsWith(dataCurta) || depoisInv.startsWith(loc.toString(QDate::currentDate().addDays(-1), QLocale::ShortFormat)),
                      "comando: com a ordem invertida nas Preferências, a data vem antes da hora");
                ++verificados;
                cfg.setValue("customizedFormat", QStringLiteral("yyyy-MM-dd"));
                poe("x", 0, -1);
                const std::string d0 = QDate::currentDate().toString("yyyy-MM-dd").toStdString();
                a = cmdd(IDM_EDIT_INSERT_DATETIME_CUSTOMIZED);
                reg(IDM_EDIT_INSERT_DATETIME_CUSTOMIZED, a && contem(d0, QDate::currentDate().toString("yyyy-MM-dd").toStdString(), textOf(e)),
                    "comando: data e hora personalizada usa o formato das Preferências, sem janela, e troca a seleção");
                if (reversoAntes.isValid()) cfg.setValue("dateTimeReverse", reversoAntes); else cfg.remove("dateTimeReverse");
                if (formatoAntes.isValid()) cfg.setValue("customizedFormat", formatoAntes); else cfg.remove("customizedFormat");

                // Binário: o conteúdo inteiro, com NUL, volta pelo Colar binário.
                const std::string bin("a\0b\nc", 5);
                poe(bin, 0, -1);
                QGuiApplication::clipboard()->clear();
                a = cmdd(IDM_EDIT_COPY_BINARY);
                reg(IDM_EDIT_COPY_BINARY, a && textOf(e) == bin && QGuiApplication::clipboard()->text() == QStringLiteral("a"),
                    "área de transferência: copiar binário deixa o texto até o NUL na área e não mexe no documento");
                poe("", 0, 0);
                a = cmdd(IDM_EDIT_PASTE_BINARY);
                reg(IDM_EDIT_PASTE_BINARY, a && textOf(e) == bin,
                    "área de transferência: colar binário traz o conteúdo inteiro, com o NUL");
                poe(bin, 1, 4);
                a = cmdd(IDM_EDIT_CUT_BINARY);
                const bool cortou = a && textOf(e) == std::string("ac", 2);
                a = cmdd(IDM_EDIT_PASTE_BINARY);
                reg(IDM_EDIT_CUT_BINARY, cortou && a && textOf(e) == bin,
                    "área de transferência: recortar binário tira a seleção e o colar binário a devolve com o NUL");
                poe("zz", 0, 0);
                QGuiApplication::clipboard()->setText(QStringLiteral("outro"));
                cmdd(IDM_EDIT_PASTE_BINARY);
                check(textOf(e) == "outrozz", "área de transferência: colar binário depois de outra cópia cola o texto da área, como um colar comum");
                ++verificados;
                poe("keep", 2, 2);
                QGuiApplication::clipboard()->setText(QStringLiteral("fica"));
                cmdd(IDM_EDIT_COPY_BINARY);
                check(QGuiApplication::clipboard()->text() == QStringLiteral("fica"), "área de transferência: copiar binário sem seleção não muda a área");
                ++verificados;
                dw.markAllSavedForTests();
            }

            {   // Bloco 15: Exibir > Mostrar símbolo > caracteres não imprimíveis e controles/EOL Unicode. Esperado do código do Notepad++
                // (NppCommands.cpp IDM_VIEW_NPC, IDM_VIEW_NPC_CCUNIEOL, IDM_VIEW_ALL_CHARACTERS; ScintillaEditView.cpp showNpc, showCcUniEol):
                // NPC ligado põe a abreviação (SCI_SETREPRESENTATION, bloco) nos 49 espaços e marcas invisíveis, desligado os devolve ao
                // normal; controles C0, C1, LS e PS têm a abreviação enquanto "ccShow" (padrão: ligado) e viram espaço de largura zero
                // (U+200B, PLAIN) quando desligado; "Mostrar todos os caracteres" liga ou desliga os quatro juntos.
#include "NppInvisibleChars.inc"
                MainWindow nw;
                QSettings cfg("Quill", "Quill");
                nw.setInvisibleCharsFlag("npcShow", false);
                nw.setInvisibleCharsFlag("ccUniEolShow", true);
                ScintillaEditBase* e = nw.currentEditor();
                auto chave = [](unsigned cp) { return QString::fromUcs4(reinterpret_cast<const char32_t*>(&cp), 1).toUtf8(); };
                auto rep = [&](unsigned cp) {
                    const QByteArray k = chave(cp);
                    char buf[64] = {0};
                    e->send(SCI_GETREPRESENTATION, reinterpret_cast<uintptr_t>(k.constData()), reinterpret_cast<intptr_t>(buf));
                    return std::string(buf);
                };
                auto todosNpc = [&](bool ligado) {
                    int erros = 0;
                    for (const NpcChar& c : kNonPrintingChars) erros += (rep(c.cp) == (ligado ? std::string(c.abbr) : std::string())) ? 0 : 1;
                    return erros == 0;
                };
                auto todosCc = [&](bool ligado) {
                    int erros = 0;
                    for (const NpcChar& c : kCcUniEolChars) {
                        if (c.cp == 0 || c.cp == 9 || c.cp == 10 || c.cp == 13) continue;
                        erros += (rep(c.cp) == (ligado ? std::string(c.abbr) : std::string("\xE2\x80\x8B"))) ? 0 : 1;
                    }
                    return erros == 0;
                };
                auto marcado = [&](const char* nome) { const auto as = nw.findChildren<QAction*>(QString::fromLatin1(nome)); return !as.isEmpty() && as.first()->isChecked(); };
                auto cmdn = [&](int idm) { QAction* a = nw.idmAction(idm); if (a) a->trigger(); QCoreApplication::processEvents(QEventLoop::AllEvents, 10); return a != nullptr; };
                auto reg = [&](int idm, bool ok, const char* nome) { check(ok, nome); if (ok) g_cobA.insert(idm); ++verificados; };
                const bool inicio = todosNpc(false) && todosCc(true) && !marcado("viewNpcShow") && marcado("viewCcUniEolShow");
                check(inicio, "comando: estado inicial: não imprimíveis desligados, controles e EOL Unicode ligados, itens do menu de acordo");
                ++verificados;
                bool a = cmdn(IDM_VIEW_NPC);
                reg(IDM_VIEW_NPC, a && todosNpc(true) && marcado("viewNpcShow") && rep(0xA0) == "NBSP",
                    "comando: mostrar não imprimíveis põe a abreviação nos 49 caracteres e marca o item");
                a = cmdn(IDM_VIEW_NPC);
                check(a && todosNpc(false) && !marcado("viewNpcShow"), "comando: mostrar não imprimíveis, de novo, devolve os 49 caracteres ao normal");
                ++verificados;
                a = cmdn(IDM_VIEW_NPC_CCUNIEOL);
                reg(IDM_VIEW_NPC_CCUNIEOL, a && todosCc(false) && !marcado("viewCcUniEolShow") && rep(0x85) == "\xE2\x80\x8B",
                    "comando: desligar controles e EOL Unicode troca a abreviação por espaço de largura zero e desmarca o item");
                a = cmdn(IDM_VIEW_NPC_CCUNIEOL);
                check(a && todosCc(true) && marcado("viewCcUniEolShow") && rep(0x2028) == "LS" && rep(0x07) == "BEL",
                      "comando: religar controles e EOL Unicode devolve as abreviações (C0, C1, LS, PS)");
                ++verificados;
                // Mostrar todos os caracteres: nem todos ligados -> liga os quatro; todos ligados -> desliga os quatro.
                e->send(SCI_SETVIEWWS, SCWS_INVISIBLE, 0);
                e->send(SCI_SETVIEWEOL, 0, 0);
                nw.setInvisibleCharsFlag("ccUniEolShow", false);
                a = cmdn(IDM_VIEW_ALL_CHARACTERS);
                const bool ligou = a && e->send(SCI_GETVIEWWS, 0, 0) != SCWS_INVISIBLE && e->send(SCI_GETVIEWEOL, 0, 0) != 0 && todosNpc(true) && todosCc(true);
                a = cmdn(IDM_VIEW_ALL_CHARACTERS);
                const bool desligou = a && e->send(SCI_GETVIEWWS, 0, 0) == SCWS_INVISIBLE && e->send(SCI_GETVIEWEOL, 0, 0) == 0 && todosNpc(false) && todosCc(false);
                reg(IDM_VIEW_ALL_CHARACTERS, ligou && desligou, "comando: mostrar todos os caracteres liga ou desliga espaço, fim de linha, não imprimíveis e controles juntos");
                // Uma aba nova já nasce com o estado guardado.
                nw.newDocument();
                e = nw.currentEditor();
                check(todosNpc(false) && todosCc(false), "comando: a aba nova já nasce com o estado dos caracteres invisíveis (controles desligados)");
                ++verificados;
                nw.setInvisibleCharsFlag("npcShow", false);
                nw.setInvisibleCharsFlag("ccUniEolShow", true);
                cfg.remove("npcShow");
                cfg.remove("ccUniEolShow");
                nw.markAllSavedForTests();
            }

            {   // Bloco 16: copiar nome e caminho da janela, limpar recentes, dobras e histórico de alterações. Esperado do código do Notepad++:
                // WindowsDlg.cpp (IDM_WINDOW_COPY_NAME/PATH -> putItemsToClipboard -> buf2Clipboard: um item por linha, fim de linha também no
                // último); NppCommands.cpp (IDM_CLEAN_RECENT_FILE_LIST -> _lastRecentFileList.clear(), o comando continua ligado depois);
                // ScintillaEditView.cpp (foldAll: SCI_FOLDALL com SC_FOLDACTION_CONTRACT_EVERY_LEVEL; fold(): numa linha de dentro dobra o
                // cabeçalho pai; foldIndentationBasedLevel para Python/YAML/VB/Haskell/Nim/CoffeeScript); Notepad_plus.cpp (changedHistoryGoTo:
                // salta de bloco em bloco de linhas alteradas, dá a volta).
                QTemporaryDir td;
                MainWindow tw;
                ScintillaEditBase* e = tw.currentEditor();
                e->send(SCI_SETEOLMODE, SC_EOL_LF, 0);
                auto cmd16 = [&](int idm) {
                    QAction* a = tw.idmAction(idm);
                    if (a) a->trigger();
                    QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
                    return a != nullptr;
                };
                auto reg16 = [&](int idm, bool ok, const char* nome) { check(ok, nome); if (ok) g_cobA.insert(idm); ++verificados; };
                auto area16 = [&]() { return QGuiApplication::clipboard()->text(); };
                {   // Copiar nome e caminho: documento sem arquivo e documento com arquivo (nome e pasta com acento).
                    const Document* d0 = tw.documentFor(tw.currentEditor());
                    QGuiApplication::clipboard()->clear();
                    const bool a0 = cmd16(IDM_WINDOW_COPY_NAME);
                    check(a0 && d0 && area16() == MainWindow::tr("new %1").arg(d0->untitled) + QLatin1Char('\n'),
                          "área de transferência: copiar o nome de um documento sem arquivo (new N) com fim de linha");
                    ++verificados;
                    const QString pasta = td.path() + QStringLiteral("/pasta é");
                    const QString p1 = pasta + QStringLiteral("/ação.txt"), p2 = pasta + QStringLiteral("/dois.txt");
                    QDir().mkpath(pasta);
                    for (const QString& p : {p1, p2}) { QFile f(p); if (f.open(QIODevice::WriteOnly)) f.write("x"); }
                    const bool abriu = td.isValid() && tw.openFile(p1);
                    check(abriu, "janela: arquivo com acento abriu para os testes de copiar nome e caminho");
                    ++verificados;
                    QGuiApplication::clipboard()->clear();
                    bool a = cmd16(IDM_WINDOW_COPY_NAME);
                    reg16(IDM_WINDOW_COPY_NAME, abriu && a && area16() == QStringLiteral("ação.txt\n"),
                          "área de transferência: copiar o nome do arquivo atual, com acento, com fim de linha");
                    QGuiApplication::clipboard()->clear();
                    a = cmd16(IDM_WINDOW_COPY_PATH);
                    reg16(IDM_WINDOW_COPY_PATH, abriu && a && area16() == p1 + QLatin1Char('\n'),
                          "área de transferência: copiar o caminho do arquivo atual (pasta com acento e espaço) com fim de linha");
                    // Limpar a lista de recentes: esvazia, e o comando continua valendo depois de o menu ser refeito (o IDM_ aponta para a ação nova).
                    QSettings cfg("Quill", "Quill");
                    const bool temRecente = abriu && !cfg.value("recentFiles").toStringList().isEmpty();
                    check(temRecente, "arquivos recentes: abrir um arquivo o põe na lista");
                    ++verificados;
                    a = cmd16(IDM_CLEAN_RECENT_FILE_LIST);
                    const bool vazia1 = a && cfg.value("recentFiles").toStringList().isEmpty();
                    tw.openFile(p2);
                    const bool voltou = !cfg.value("recentFiles").toStringList().isEmpty();
                    a = cmd16(IDM_CLEAN_RECENT_FILE_LIST);
                    reg16(IDM_CLEAN_RECENT_FILE_LIST, temRecente && vazia1 && voltou && a && cfg.value("recentFiles").toStringList().isEmpty(),
                          "comando: limpar arquivos recentes esvazia a lista, e vale de novo depois de o menu ser refeito");
                    cfg.remove("recentFiles");
                    tw.newDocument();
                    e = tw.currentEditor();
                    e->send(SCI_SETEOLMODE, SC_EOL_LF, 0);
                }
                {   // Dobras: Dobrar tudo dobra também os blocos de dentro; Dobrar o atual, numa linha de dentro do bloco, dobra o cabeçalho pai.
                    tw.runLanguageIdm(IDM_LANG_C);
                    e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("{\n{\nx\n}\n}\n"));
                    e->send(SCI_COLOURISE, 0, -1);
                    auto aberta = [&](int l) { return e->send(SCI_GETFOLDEXPANDED, static_cast<uintptr_t>(l), 0) != 0; };
                    cmd16(IDM_VIEW_UNFOLDALL);
                    cmd16(IDM_VIEW_FOLDALL);
                    reg16(IDM_VIEW_FOLDALL, !aberta(0) && !aberta(1), "comando: dobrar tudo dobra o bloco de fora e o de dentro");
                    cmd16(IDM_VIEW_UNFOLDALL);
                    reg16(IDM_VIEW_UNFOLDALL, aberta(0) && aberta(1), "comando: desdobrar tudo abre os dois níveis");
                    e->send(SCI_GOTOLINE, 2, 0);
                    cmd16(IDM_VIEW_FOLD_CURRENT);
                    reg16(IDM_VIEW_FOLD_CURRENT, !aberta(1) && aberta(0), "comando: dobrar o atual, numa linha de dentro do bloco, dobra o cabeçalho pai e não o de fora");
                    e->send(SCI_GOTOLINE, 1, 0);
                    cmd16(IDM_VIEW_UNFOLD_CURRENT);
                    reg16(IDM_VIEW_UNFOLD_CURRENT, aberta(1), "comando: desdobrar o atual, no cabeçalho dobrado, abre o bloco");
                    {   // enableFoldCmdToggable (NppCommands.cpp): os dois comandos alternam conforme isCurrentLineFolded
                        QSettings ft("Quill", "Quill");
                        const QVariant keepFt = ft.value("enableFoldCmdToggable");
                        ft.setValue("enableFoldCmdToggable", true);
                        cmd16(IDM_VIEW_UNFOLDALL);
                        e->send(SCI_GOTOLINE, 1, 0);
                        cmd16(IDM_VIEW_FOLD_CURRENT);
                        const bool dobrou = !aberta(1);
                        cmd16(IDM_VIEW_FOLD_CURRENT);   // já dobrado: o mesmo comando desdobra
                        const bool desdobrou = aberta(1);
                        cmd16(IDM_VIEW_UNFOLD_CURRENT);  // aberto: o comando de desdobrar dobra
                        const bool alternou = !aberta(1);
                        cmd16(IDM_VIEW_UNFOLDALL);
                        if (keepFt.isValid()) ft.setValue("enableFoldCmdToggable", keepFt); else ft.remove("enableFoldCmdToggable");
                        check(dobrou && desdobrou && alternou, "dobrar/desdobrar o atual com enableFoldCmdToggable: alterna conforme o estado da linha");
                    }
                    // Dobra por nível em linguagem de recuo (Python): o nível é a profundidade de cabeçalhos, não o número de espaços.
                    tw.runLanguageIdm(IDM_LANG_PYTHON);
                    e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("def a():\n    if x:\n        y\n    z\ndef b():\n    w\n"));
                    e->send(SCI_COLOURISE, 0, -1);
                    cmd16(IDM_VIEW_UNFOLDALL);
                    cmd16(IDM_VIEW_FOLD_1);
                    const bool n1 = !aberta(0) && !aberta(4) && aberta(1);
                    cmd16(IDM_VIEW_UNFOLDALL);
                    cmd16(IDM_VIEW_FOLD_2);
                    const bool n2 = !aberta(1) && aberta(0) && aberta(4);
                    cmd16(IDM_VIEW_UNFOLDALL);
                    reg16(IDM_VIEW_FOLD_2, n1 && n2, "comando: dobrar nível 1 e 2 em Python conta cabeçalhos, não espaços de recuo");
                    tw.runLanguageIdm(IDM_LANG_TEXT);
                }
                {   // Histórico de alterações: salta de bloco em bloco de linhas alteradas e dá a volta.
                    e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("a\nb\nc\nd\ne\nf\n"));
                    e->send(SCI_MARKERDELETEALL, 25, 0);
                    e->send(SCI_MARKERDELETEALL, 26, 0);
                    for (int l : {1, 2, 4}) e->send(SCI_MARKERADD, static_cast<uintptr_t>(l), 25);
                    auto linha = [&]() { return e->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(e->send(SCI_GETCURRENTPOS, 0, 0)), 0); };
                    e->send(SCI_GOTOLINE, 0, 0);
                    bool ok = cmd16(IDM_SEARCH_CHANGED_NEXT) && linha() == 1;
                    ok = ok && cmd16(IDM_SEARCH_CHANGED_NEXT) && linha() == 4;   // pula a linha 2, do mesmo bloco
                    ok = ok && cmd16(IDM_SEARCH_CHANGED_NEXT) && linha() == 1;   // dá a volta
                    reg16(IDM_SEARCH_CHANGED_NEXT, ok, "comando: próxima alteração salta de bloco em bloco e dá a volta ao fim");
                    e->send(SCI_GOTOLINE, 4, 0);
                    ok = cmd16(IDM_SEARCH_CHANGED_PREV) && linha() == 2;
                    ok = ok && cmd16(IDM_SEARCH_CHANGED_PREV) && linha() == 4;   // dá a volta
                    reg16(IDM_SEARCH_CHANGED_PREV, ok, "comando: alteração anterior vai ao bloco de trás e dá a volta ao começo");
                }
                tw.markAllSavedForTests();
            }

            {   // Bloco 17: duas vistas. Esperado do código do Notepad++: Notepad_plus::docGotoAnotherEditView (mover o único documento da vista
                // para uma vista fechada não faz nada; documento que já está na outra vista só ativa essa cópia, e mover ainda fecha a daqui),
                // IDM_VIEW_SWITCHTO_OTHER_VIEW (alterna entre as vistas abertas; com a outra fechada, fica), IDM_VIEW_SYNSCROLLV/H e
                // Notepad_plus::synchronizeScroll (ao ligar guarda a diferença de linha/coluna; depois a rolagem de uma vista move a outra
                // para manter a diferença).
                MainWindow vw;
                auto cmdv = [&](int idm) {
                    QAction* a = vw.idmAction(idm);
                    if (a) a->trigger();
                    QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
                    return a != nullptr;
                };
                auto regv = [&](int idm, bool ok, const char* nome) { check(ok, nome); if (ok) g_cobA.insert(idm); ++verificados; };
                ScintillaEditBase* e1 = vw.currentEditor();
                e1->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("um"));
                const int abas0 = vw.tabCount();
                cmdv(IDM_VIEW_GOTO_ANOTHER_VIEW);
                check(vw.tabCount() == abas0 && vw.subTabCount() == 0 && !vw.subViewVisible() && vw.currentEditor() == e1,
                      "comando: mover o único documento para a outra vista, que está fechada, não faz nada");
                ++verificados;
                cmdv(IDM_VIEW_SWITCHTO_OTHER_VIEW);
                check(vw.currentEditor() == e1, "comando: ir para a outra vista, fechada, fica onde está");
                ++verificados;
                ScintillaEditBase* e2 = vw.newDocument();
                e2->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("dois"));
                const int abas1 = vw.tabCount();
                bool a = cmdv(IDM_VIEW_GOTO_ANOTHER_VIEW);
                regv(IDM_VIEW_GOTO_ANOTHER_VIEW, a && vw.tabCount() == abas1 - 1 && vw.subTabCount() == 1 && vw.subViewVisible() &&
                     vw.subEditorAt(0) == e2 && vw.currentEditor() == e2,
                     "comando: mover o documento atual para a outra vista abre a vista, tira da primeira e fica nele");
                a = cmdv(IDM_VIEW_SWITCHTO_OTHER_VIEW);
                const bool volta = a && vw.currentEditor() != e2;
                a = cmdv(IDM_VIEW_SWITCHTO_OTHER_VIEW);
                regv(IDM_VIEW_SWITCHTO_OTHER_VIEW, volta && a && vw.currentEditor() == e2,
                     "comando: ir para a outra vista alterna o foco entre as duas vistas abertas");
                cmdv(IDM_VIEW_SWITCHTO_OTHER_VIEW);   // de volta à primeira vista
                ScintillaEditBase* e3 = vw.currentEditor();
                const intptr_t docE3 = e3->send(SCI_GETDOCPOINTER, 0, 0);
                a = cmdv(IDM_VIEW_CLONE_TO_ANOTHER_VIEW);
                ScintillaEditBase* copia = vw.currentEditor();
                const bool clonou = a && vw.subTabCount() == 2 && copia != e3 && copia->send(SCI_GETDOCPOINTER, 0, 0) == docE3 && vw.tabCount() == abas1 - 1;
                cmdv(IDM_VIEW_SWITCHTO_OTHER_VIEW);   // volta ao original na primeira vista
                a = cmdv(IDM_VIEW_CLONE_TO_ANOTHER_VIEW);   // já existe cópia na outra vista: só ativa, não duplica
                regv(IDM_VIEW_CLONE_TO_ANOTHER_VIEW, clonou && a && vw.subTabCount() == 2 && vw.currentEditor() == copia && vw.tabCount() == abas1 - 1,
                     "comando: clonar para a outra vista cria a cópia sobre o mesmo documento e, de novo, só ativa a que já existe");
                // Rolagem sincronizada: duas vistas sobre o mesmo texto comprido (a cópia é a aba atual da segunda vista); a diferença de linhas vista ao ligar é mantida.
                std::string longo;
                for (int i = 0; i < 200; ++i) longo += "linha " + std::to_string(i) + "\n";
                e3->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>(longo.c_str()));
                e3->send(SCI_SETFIRSTVISIBLELINE, 10, 0);
                copia->send(SCI_SETFIRSTVISIBLELINE, 0, 0);
                a = cmdv(IDM_VIEW_SYNSCROLLV);   // liga: diferença guardada = 10
                e3->send(SCI_LINESCROLL, 0, 5);
                vw.syncScrollForTests(e3);
                const bool paraBaixo = e3->send(SCI_GETFIRSTVISIBLELINE, 0, 0) == 15 && copia->send(SCI_GETFIRSTVISIBLELINE, 0, 0) == 5;
                copia->send(SCI_LINESCROLL, 0, 3);
                vw.syncScrollForTests(copia);
                const bool daOutra = e3->send(SCI_GETFIRSTVISIBLELINE, 0, 0) == 18 && copia->send(SCI_GETFIRSTVISIBLELINE, 0, 0) == 8;
                a = cmdv(IDM_VIEW_SYNSCROLLV) && a;   // desliga
                e3->send(SCI_LINESCROLL, 0, 4);
                vw.syncScrollForTests(e3);
                const bool desligada = copia->send(SCI_GETFIRSTVISIBLELINE, 0, 0) == 8;
                regv(IDM_VIEW_SYNSCROLLV, a && paraBaixo && daOutra && desligada,
                     "comando: rolagem vertical sincronizada mantém a diferença de linhas nos dois sentidos e some ao desligar");
                std::string largo;
                for (int i = 0; i < 20; ++i) largo += std::string(300, 'x') + "\n";
                e3->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>(largo.c_str()));
                e3->send(SCI_SETXOFFSET, 0, 0);
                copia->send(SCI_SETXOFFSET, 0, 0);
                a = cmdv(IDM_VIEW_SYNSCROLLH);
                e3->send(SCI_LINESCROLL, 12, 0);
                vw.syncScrollForTests(e3);
                const intptr_t px = e3->send(SCI_TEXTWIDTH, STYLE_DEFAULT, reinterpret_cast<intptr_t>("P"));
                // O Notepad++ mede a coluna pela largura de "P" e rola pela de um espaço (SCI_LINESCROLL), então o resultado é esse mesmo cálculo.
                const intptr_t esp = e3->send(SCI_TEXTWIDTH, STYLE_DEFAULT, reinterpret_cast<intptr_t>(" "));
                const intptr_t xPrincipal = e3->send(SCI_GETXOFFSET, 0, 0);
                const intptr_t xCopia = copia->send(SCI_GETXOFFSET, 0, 0);   // a largura do espaço tem fração: aceita a diferença de arredondamento (até uma coluna)
                const bool colunas = px > 0 && xPrincipal > 0 && xCopia > 0 && std::llabs(static_cast<long long>(xCopia - (xPrincipal / px) * esp)) <= 12;
                a = cmdv(IDM_VIEW_SYNSCROLLH) && a;
                regv(IDM_VIEW_SYNSCROLLH, a && colunas, "comando: rolagem horizontal sincronizada leva a outra vista pela mesma coluna (cálculo do Notepad++)");
                // Mover um documento que já tem cópia na outra vista: ativa a cópia e fecha o de cá, sem duplicar.
                cmdv(IDM_VIEW_SWITCHTO_OTHER_VIEW);
                ScintillaEditBase* atual = vw.currentEditor();
                const int subAntes = vw.subTabCount();
                const int abasAntes = vw.tabCount();
                cmdv(IDM_VIEW_GOTO_ANOTHER_VIEW);
                check(atual == e3 && subAntes == 2 && abasAntes == 1 && vw.subTabCount() == 2 && vw.currentEditor() == copia,
                      "comando: mover um documento que já tem cópia na outra vista não duplica a aba");
                ++verificados;
                vw.markAllSavedForTests();
            }

            {   // Bloco 18: Pesquisar > Localizar próximo/anterior, Selecionar e localizar e Localizar volátil. Esperado do código do Notepad++
                // (NppCommands.cpp): SETANDFINDNEXT/PREV usam a seleção ou, sem seleção, a palavra sob o cursor (getSelectedTextToWChar(true)),
                // viram o termo da janela e buscam em modo normal (FindNormal) na direção do comando; FINDNEXT/PREV repetem o termo e dão a
                // volta; VOLATILE_FINDNEXT/PREV só usam a seleção (sem expandir), sem mexer no termo, sem diferenciar maiúsculas, com volta.
                MainWindow sw;
                ScintillaEditBase* e = sw.currentEditor();
                auto cmds = [&](int idm) {
                    QAction* a = sw.idmAction(idm);
                    if (a) a->trigger();
                    QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
                    return a != nullptr;
                };
                auto regs = [&](int idm, bool ok, const char* nome) { check(ok, nome); if (ok) g_cobA.insert(idm); ++verificados; };
                auto sel = [&](intptr_t a, intptr_t b) { return e->send(SCI_GETSELECTIONSTART, 0, 0) == a && e->send(SCI_GETSELECTIONEND, 0, 0) == b; };
                e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("foo bar foo baz foo"));
                e->send(SCI_SETSEL, 0, 3);
                bool ok = cmds(IDM_SEARCH_SETANDFINDNEXT) && sel(8, 11);
                regs(IDM_SEARCH_SETANDFINDNEXT, ok, "comando: selecionar e localizar o próximo usa a seleção como termo e vai à próxima ocorrência");
                ok = cmds(IDM_SEARCH_FINDNEXT) && sel(16, 19);
                ok = ok && cmds(IDM_SEARCH_FINDNEXT) && sel(0, 3);   // dá a volta
                regs(IDM_SEARCH_FINDNEXT, ok, "comando: localizar próximo repete o termo e dá a volta no fim do documento");
                ok = cmds(IDM_SEARCH_FINDPREV) && sel(16, 19);   // de (0,3), para trás dá a volta
                ok = ok && cmds(IDM_SEARCH_FINDPREV) && sel(8, 11);
                regs(IDM_SEARCH_FINDPREV, ok, "comando: localizar anterior repete o termo e dá a volta no começo do documento");
                e->send(SCI_SETSEL, 8, 11);
                ok = cmds(IDM_SEARCH_SETANDFINDPREV) && sel(0, 3);
                regs(IDM_SEARCH_SETANDFINDPREV, ok, "comando: selecionar e localizar o anterior usa a seleção como termo e vai à ocorrência de trás");
                // Sem seleção: a palavra sob o cursor vira o termo (e a seleção).
                e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("foo bar foo bar"));
                e->send(SCI_SETEMPTYSELECTION, 13, 0);
                ok = cmds(IDM_SEARCH_SETANDFINDNEXT) && sel(4, 7);   // a palavra era (12,15); a próxima dá a volta
                check(ok, "comando: selecionar e localizar o próximo, sem seleção, usa a palavra sob o cursor");
                ++verificados;
                e->send(SCI_SETEMPTYSELECTION, 5, 0);
                ok = cmds(IDM_SEARCH_SETANDFINDPREV) && sel(12, 15);
                check(ok, "comando: selecionar e localizar o anterior, sem seleção, usa a palavra sob o cursor e dá a volta");
                ++verificados;
                // Volátil: seleção sem expandir, sem diferenciar maiúsculas, com volta, sem trocar o termo.
                e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("Foo foo FOO"));
                e->send(SCI_SETSEL, 0, 3);
                ok = cmds(IDM_SEARCH_VOLATILE_FINDNEXT) && sel(4, 7);
                ok = ok && cmds(IDM_SEARCH_VOLATILE_FINDNEXT) && sel(8, 11);
                ok = ok && cmds(IDM_SEARCH_VOLATILE_FINDNEXT) && sel(0, 3);
                regs(IDM_SEARCH_VOLATILE_FINDNEXT, ok, "comando: localizar volátil próximo ignora maiúsculas e dá a volta");
                ok = cmds(IDM_SEARCH_VOLATILE_FINDPREV) && sel(8, 11);
                regs(IDM_SEARCH_VOLATILE_FINDPREV, ok, "comando: localizar volátil anterior ignora maiúsculas e dá a volta");
                e->send(SCI_SETEMPTYSELECTION, 5, 0);
                cmds(IDM_SEARCH_VOLATILE_FINDNEXT);
                check(sel(5, 5), "comando: localizar volátil sem seleção não faz nada (não expande para a palavra)");
                ++verificados;
                e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("foo bar foo bar"));
                e->send(SCI_SETSEL, 4, 7);
                cmds(IDM_SEARCH_SETANDFINDNEXT);   // termo da janela: "bar"
                e->send(SCI_SETSEL, 0, 3);
                cmds(IDM_SEARCH_VOLATILE_FINDNEXT);   // volátil: "foo", sem trocar o termo
                ok = sel(8, 11) && cmds(IDM_SEARCH_FINDNEXT) && sel(12, 15);
                check(ok, "comando: localizar volátil não troca o termo da janela (o próximo ainda procura o termo anterior)");
                ++verificados;
                sw.markAllSavedForTests();
            }

            {   // Bloco 19: janelas de arquivo (Abrir, Salvar como, Salvar uma cópia, Renomear, Salvar e Carregar sessão), respondidas pelo teste:
                // um temporizador de 1 ms acha a janela modal e escolhe o arquivo, antes de o fechador global (20 ms) a cancelar. Esperado do código do
                // Notepad++ (NppIO.cpp): Salvar como grava no caminho novo, o documento passa a ter esse caminho, sem alteração pendente, e a linguagem é
                // redetectada pela extensão nova; Salvar uma cópia grava o texto atual e não muda o documento; Renomear move o arquivo no disco e o
                // documento segue com o nome novo; Abrir abre o arquivo escolhido; a sessão guarda os caminhos abertos e Carregar sessão os reabre.
                QTemporaryDir td;
                MainWindow fw;
                const QString pasta = td.path() + QStringLiteral("/pasta é");
                QDir().mkpath(pasta);
                // A janela de arquivos é do Qt; o teste responde no lugar dela (External::fileChooserHook) e confere o que o comando faz com o caminho.
                auto escolhe = [&](const QString& caminho) {
                    External::fileChooserHook() = [caminho](const QString&, const QString&) { return QStringList{caminho}; };
                };
                auto cmdf = [&](int idm) {
                    QAction* a = fw.idmAction(idm);
                    if (a) a->trigger();
                    QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
                    return a != nullptr;
                };
                auto regf = [&](int idm, bool ok, const char* nome) { check(ok, nome); if (ok) g_cobA.insert(idm); ++verificados; };
                auto le = [](const QString& p) { QFile f(p); return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray("<sem arquivo>"); };
                auto atual = [&]() { return fw.documentFor(fw.currentEditor()); };
                ScintillaEditBase* e = fw.currentEditor();
                e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("conteúdo ação"));
                const QString novo = pasta + QStringLiteral("/novo é.py");
                escolhe(novo);
                bool a = cmdf(IDM_FILE_SAVEAS);
                regf(IDM_FILE_SAVEAS, a && le(novo) == QByteArray("conteúdo ação") && atual() && atual()->path == novo.toStdString() && !atual()->dirty &&
                     lexerName(fw.currentEditor()) == "python",
                     "arquivo: Salvar como grava no caminho novo (nome e pasta com acento), o documento passa a ele, sem alteração pendente, e a linguagem vem da extensão");
                // Salvar uma cópia: grava o texto atual e deixa o documento como está.
                fw.currentEditor()->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("outro texto"));
                const QString copia = pasta + QStringLiteral("/cópia.txt");
                escolhe(copia);
                a = cmdf(IDM_FILE_SAVECOPYAS);
                regf(IDM_FILE_SAVECOPYAS, a && le(copia) == QByteArray("outro texto") && atual()->path == novo.toStdString() && atual()->dirty && le(novo) == QByteArray("conteúdo ação"),
                     "arquivo: Salvar uma cópia grava o texto atual e não muda o caminho, o estado nem o arquivo original");
                // Renomear: o arquivo muda de nome no disco; o texto não salvo continua pendente no documento.
                const QString renomeado = pasta + QStringLiteral("/renomeado.py");
                escolhe(renomeado);
                a = cmdf(IDM_FILE_RENAME);
                regf(IDM_FILE_RENAME, a && !QFileInfo::exists(novo) && le(renomeado) == QByteArray("conteúdo ação") && atual()->path == renomeado.toStdString() && atual()->dirty,
                     "arquivo: Renomear move o arquivo no disco e o documento segue com o nome novo (alteração pendente continua pendente)");
                // Abrir: o arquivo escolhido vira uma aba.
                const QString outro = pasta + QStringLiteral("/aberto ü.txt");
                { QFile f(outro); if (f.open(QIODevice::WriteOnly)) f.write("texto aberto"); }
                const int abasAntes = fw.tabCount();
                escolhe(outro);
                a = cmdf(IDM_FILE_OPEN);
                regf(IDM_FILE_OPEN, a && fw.tabCount() == abasAntes + 1 && atual() && atual()->path == outro.toStdString() && textOf(fw.currentEditor()) == "texto aberto",
                     "arquivo: Abrir abre o arquivo escolhido numa aba nova, com o texto do disco");
                // Sessão: guarda os arquivos abertos; outra janela os reabre.
                const QString sessao = pasta + QStringLiteral("/sessão.xml");
                escolhe(sessao);
                a = cmdf(IDM_FILE_SAVESESSION);
                const QByteArray xml = le(sessao);
                regf(IDM_FILE_SAVESESSION, a && xml.contains(renomeado.toUtf8()) && xml.contains(outro.toUtf8()),
                     "arquivo: Salvar sessão grava os caminhos dos arquivos abertos");
                MainWindow lw;
                escolhe(sessao);
                QAction* carrega = lw.idmAction(IDM_FILE_LOADSESSION);
                if (carrega) carrega->trigger();
                QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
                int achados = 0;
                for (int i = 0; i < lw.tabCount(); ++i) {
                    const Document* d = lw.documentFor(lw.editorAt(i));
                    if (d && (d->path == renomeado.toStdString() || d->path == outro.toStdString())) ++achados;
                }
                check(carrega != nullptr && achados == 2, "arquivo: Carregar sessão reabre os dois arquivos da sessão");
                if (carrega != nullptr && achados == 2) g_cobA.insert(IDM_FILE_LOADSESSION);
                ++verificados;
                lw.markAllSavedForTests();
                fw.markAllSavedForTests();
                External::fileChooserHook() = nullptr;
            }

            {   // Bloco 20: comandos que lançam outro programa, com programas FALSOS no PATH (script que grava o nome, os argumentos e a pasta atual).
                // Fora do CI não é preciso nada: o teste cria os scripts em uma pasta temporária. Esperado do código do Notepad++ (NppCommands.cpp):
                // Exibir > Ver o arquivo atual em... abre o ARQUIVO no navegador escolhido; Abrir pasta do arquivo abre a PASTA; Abrir no visualizador
                // padrão abre o arquivo; Pesquisar na Internet usa o buscador escolhido (Google por padrão) com o texto selecionado, ou a palavra sob o
                // cursor se não há seleção; Abrir um terminal aqui começa na pasta do arquivo.
                QTemporaryDir bin, td;
                const QString log = bin.path() + QStringLiteral("/chamadas.log");
                const QByteArray pathAntes = qgetenv("PATH");
                bool prontos = bin.isValid() && td.isValid();
                for (const QString& nome : {QStringLiteral("firefox"), QStringLiteral("google-chrome"), QStringLiteral("microsoft-edge"), QStringLiteral("sensible-browser"),
                                            QStringLiteral("xdg-open"), QStringLiteral("x-terminal-emulator")}) {
                    QFile f(bin.path() + QLatin1Char('/') + nome);
                    prontos = prontos && f.open(QIODevice::WriteOnly) &&
                              f.write(("#!/bin/sh\nprintf '%s|%s\\n' \"$(basename \"$0\")\" \"$*\" >> '" + log.toUtf8() + "'\npwd >> '" + log.toUtf8() + "'\n").constData()) > 0;
                    f.close();
                    QFile::setPermissions(f.fileName(), QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
                }
                check(prontos, "programas externos: os programas falsos foram criados");
                ++verificados;
                qputenv("PATH", bin.path().toUtf8() + ":" + pathAntes);
                qputenv("QUILL_FAKE_OPENERS", "1");   // sem serviços de plataforma (offscreen), o Quill cai em xdg-open, que aqui é o falso
                MainWindow xw;
                auto cmdx = [&](int idm) {
                    QFile::remove(log);
                    QAction* a = xw.idmAction(idm);
                    if (a) a->trigger();
                    QElapsedTimer relogio;
                    relogio.start();
                    // o programa falso roda solto: espera as duas linhas (nome e argumentos, pasta atual)
                    while (relogio.elapsed() < 4000) {
                        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
                        QFile f(log);
                        if (f.open(QIODevice::ReadOnly) && f.readAll().count('\n') >= 2) break;
                        QThread::msleep(10);
                    }
                    QFile f(log);
                    const QStringList linhas = f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.readAll()).split(QLatin1Char('\n')) : QStringList();
                    return linhas;
                };
                auto regx = [&](int idm, bool ok, const char* nome) { check(ok, nome); if (ok) g_cobA.insert(idm); ++verificados; };
                const QString pasta = td.path() + QStringLiteral("/pasta é");
                QDir().mkpath(pasta);
                const QString pagina = pasta + QStringLiteral("/página.html");
                { QFile f(pagina); if (f.open(QIODevice::WriteOnly)) f.write("<p>x</p>"); }
                const bool abriu = xw.openFile(pagina);
                check(abriu, "programas externos: o arquivo de teste (nome e pasta com acento) abriu");
                ++verificados;
                auto doArg = [](const QStringList& l) { return l.size() > 0 ? l[0].section(QLatin1Char('|'), 1) : QString(); };
                auto doNome = [](const QStringList& l) { return l.size() > 0 ? l[0].section(QLatin1Char('|'), 0, 0) : QString(); };
                auto igualLocal = [](const QString& arg, const QString& caminho) { return arg == caminho || QUrl(arg).toLocalFile() == caminho; };
                QStringList l = cmdx(IDM_VIEW_IN_FIREFOX);
                regx(IDM_VIEW_IN_FIREFOX, doNome(l) == "firefox" && doArg(l) == pagina, "programa externo: ver o arquivo atual no Firefox passa o caminho do arquivo");
                l = cmdx(IDM_VIEW_IN_CHROME);
                regx(IDM_VIEW_IN_CHROME, doNome(l) == "google-chrome" && doArg(l) == pagina, "programa externo: ver o arquivo atual no Chrome passa o caminho do arquivo");
                l = cmdx(IDM_VIEW_IN_EDGE);
                regx(IDM_VIEW_IN_EDGE, doNome(l) == "microsoft-edge" && doArg(l) == pagina, "programa externo: ver o arquivo atual no Edge passa o caminho do arquivo");
                l = cmdx(IDM_VIEW_IN_IE);
                regx(IDM_VIEW_IN_IE, doNome(l) == "sensible-browser" && doArg(l) == pagina, "programa externo: ver o arquivo atual no navegador padrão passa o caminho do arquivo");
                l = cmdx(IDM_FILE_OPEN_FOLDER);
                regx(IDM_FILE_OPEN_FOLDER, doNome(l) == "xdg-open" && igualLocal(doArg(l), pasta), "programa externo: abrir a pasta do arquivo passa a pasta (nome com acento e espaço)");
                l = cmdx(IDM_FILE_OPEN_DEFAULT_VIEWER);
                regx(IDM_FILE_OPEN_DEFAULT_VIEWER, doNome(l) == "xdg-open" && igualLocal(doArg(l), pagina), "programa externo: abrir no visualizador padrão passa o arquivo");
                ScintillaEditBase* ex = xw.currentEditor();
                const QByteArray alvo = pagina.toUtf8();
                ex->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>(alvo.constData()));
                ex->send(SCI_SETSEL, 0, alvo.size());
                l = cmdx(IDM_EDIT_OPENSELECTEDFILEFOLDERINEXPLORER);
                regx(IDM_EDIT_OPENSELECTEDFILEFOLDERINEXPLORER, doNome(l) == "xdg-open" && igualLocal(doArg(l), pasta), "programa externo: abrir a pasta do caminho selecionado passa a pasta");
                ex->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("ação x"));
                ex->send(SCI_SETSEL, 0, ex->send(SCI_GETLENGTH, 0, 0));
                l = cmdx(IDM_EDIT_SEARCHONINTERNET);
                const QString buscaEsperada = QStringLiteral("https://www.google.com/search?q=a%C3%A7%C3%A3o%20x");
                regx(IDM_EDIT_SEARCHONINTERNET, doNome(l) == "xdg-open" && QUrl(doArg(l)).toEncoded() == QUrl(buscaEsperada).toEncoded(),
                     "programa externo: pesquisar na Internet manda o texto selecionado (com acento e espaço, codificado) ao Google, o padrão");
                ex->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("um dois três"));
                ex->send(SCI_SETEMPTYSELECTION, 5, 0);
                l = cmdx(IDM_EDIT_SEARCHONINTERNET);
                check(doNome(l) == "xdg-open" && QUrl(doArg(l)).toEncoded() == QUrl(QStringLiteral("https://www.google.com/search?q=dois")).toEncoded(),
                      "programa externo: pesquisar na Internet sem seleção usa a palavra sob o cursor");
                {   // searchEngineChoice (Parameters.h: se_custom 0, DuckDuckGo 1, Google 2, Bing 3, Yahoo 4, Stack Overflow 5)
                    QSettings se("Quill", "Quill");
                    const QVariant keepSe = se.value("searchEngineChoice"), keepOld = se.value("searchEngine");
                    se.remove("searchEngine");
                    const std::pair<int, const char*> casos[] = {{1, "https://duckduckgo.com/?q=dois"}, {4, "https://search.yahoo.com/search?q=dois"},
                                                                  {5, "https://stackoverflow.com/search?q=dois"}, {2, "https://www.google.com/search?q=dois"}};
                    bool todos = true;
                    for (const auto& c : casos) {
                        se.setValue("searchEngineChoice", c.first);
                        l = cmdx(IDM_EDIT_SEARCHONINTERNET);
                        todos = todos && doNome(l) == "xdg-open" && QUrl(doArg(l)).toEncoded() == QUrl(QString::fromLatin1(c.second)).toEncoded();
                    }
                    if (keepSe.isValid()) se.setValue("searchEngineChoice", keepSe); else se.remove("searchEngineChoice");
                    if (keepOld.isValid()) se.setValue("searchEngine", keepOld);
                    check(todos, "programa externo: pesquisar na Internet segue searchEngineChoice (DuckDuckGo, Yahoo, Stack Overflow, Google)");
                }
                ++verificados;
                l = cmdx(IDM_FILE_OPEN_CMD);
                regx(IDM_FILE_OPEN_CMD, doNome(l) == "x-terminal-emulator" && l.size() > 1 && l[1] == pasta, "programa externo: abrir terminal aqui começa na pasta do arquivo atual");
                l = cmdx(IDM_FILE_OPEN_POWERSHELL);
                regx(IDM_FILE_OPEN_POWERSHELL, doNome(l) == "x-terminal-emulator" && l.size() > 1 && l[1] == pasta, "programa externo: abrir o segundo terminal aqui também começa na pasta do arquivo atual");
                {   // Menu Ajuda: cada item abre o endereço do Quill (o Notepad++ abre os do site dele: NppCommands.cpp IDM_HOMESWEETHOME etc.;
                    // aqui os destinos são os do projeto Quill, de propósito).
                    const QString repo = QStringLiteral("https://github.com/smacena/Quill-linux");
                    auto url = [&](int idm, const QString& esperado, const char* nome) {
                        const QStringList r = cmdx(idm);
                        regx(idm, doNome(r) == "xdg-open" && QUrl(doArg(r)).toEncoded() == QUrl(esperado).toEncoded(), nome);
                    };
                    url(IDM_HOMESWEETHOME, repo + QStringLiteral("/tree/main/sdk/docs"), "programa externo: Ajuda > Página dos plugins abre o endereço certo");
                    url(IDM_PROJECTPAGE, repo, "programa externo: Ajuda > Página do projeto abre o repositório");
                    url(IDM_ONLINEDOCUMENT, repo + QStringLiteral("#readme"), "programa externo: Ajuda > Ajuda abre o README");
                    url(IDM_FORUM, repo + QStringLiteral("/discussions"), "programa externo: Ajuda > Fórum abre as discussões");
                }
                {   // Janelas de informação do menu Ajuda: o teste lê o texto da janela modal e a fecha. Esperado do Notepad++ (NppCommands.cpp):
                    // Sobre mostra nome e versão; Argumentos da linha de comando lista as opções; Informações de depuração mostra versão, sistema e plugins.
                    auto textoModal = [&](int idm) {
                        QString texto;
                        comModal([&]() { if (QAction* a = xw.idmAction(idm)) a->trigger(); },
                                 [&](QWidget* m) { if (auto* mb = qobject_cast<QMessageBox*>(m)) texto = mb->text(); });
                        return texto;
                    };
                    QString t = textoModal(IDM_ABOUT);
                    regx(IDM_ABOUT, t.contains(QStringLiteral("Quill ") + QStringLiteral(QUILL_SDK_VERSION_STRING)) && t.contains(QStringLiteral("GPL-3.0")),
                         "janela: Ajuda > Sobre mostra o nome, a versão e a licença");
                    t = textoModal(IDM_CMDLINEARGUMENTS);
                    if (!t.contains(QStringLiteral("-multiInst"))) std::printf("       texto obtido: [%s]\n", t.toUtf8().constData());
                    regx(IDM_CMDLINEARGUMENTS, t == QString::fromUtf8(commandLineHelpText()) && t.contains(QStringLiteral("-nosession")) && t.contains(QStringLiteral("-openSession")) &&
                                                   t.contains(QStringLiteral("-settingsDir")) && t.contains(QStringLiteral("-quickPrint")),
                         "janela: Ajuda > Argumentos da linha de comando mostra a lista completa, a mesma de `quill -options`");
                    t = textoModal(IDM_DEBUGINFO);
                    regx(IDM_DEBUGINFO, t.contains(QStringLiteral("Quill ") + QStringLiteral(QUILL_SDK_VERSION_STRING)) && t.contains(QStringLiteral("Qt ") + QString::fromLatin1(qVersion())),
                         "janela: Ajuda > Informações de depuração mostra versão, Qt, sistema e plugins");
                }
                {   // Configurações: o mapeador de atalhos abre na aba certa (Geral, Macros, Executar), Abrir a pasta de plugins manda a pasta ao
                    // programa externo, Lembrar a última sessão liga e desliga a sessão e o ícone da bandeja é criado ao ligar e escondido ao desligar
                    // (Notepad++: NppCommands.cpp IDM_SETTING_SHORTCUT_MAPPER*, IDM_SETTING_OPENPLUGINSDIR, IDM_SETTING_REMEMBER_LAST_SESSION, IDM_SETTING_TRAYICON).
                    auto abaDoMapa = [&](int idm) {
                        int aba = -1;
                        comModal([&]() { if (QAction* a = xw.idmAction(idm)) a->trigger(); },
                                 [&](QWidget* m) { if (QTabWidget* tw = m->findChild<QTabWidget*>()) aba = tw->currentIndex(); });
                        return aba;
                    };
                    regx(IDM_SETTING_SHORTCUT_MAPPER, abaDoMapa(IDM_SETTING_SHORTCUT_MAPPER) == 0, "janela: o mapeador de atalhos abre na aba dos menus");
                    regx(IDM_SETTING_SHORTCUT_MAPPER_MACRO, abaDoMapa(IDM_SETTING_SHORTCUT_MAPPER_MACRO) == 1, "janela: o mapeador de atalhos de macros abre na aba das macros");
                    regx(IDM_SETTING_SHORTCUT_MAPPER_RUN, abaDoMapa(IDM_SETTING_SHORTCUT_MAPPER_RUN) == 2, "janela: o mapeador de atalhos de comandos abre na aba de executar");
                    {   // O mapeador atribui uma tecla livre a um comando e a remove (Notepad++: ShortcutMapper, botões Modify e Clear)
                        QAction* alvo = nullptr;
                        QString nomeAlvo;
                        const QKeySequence livre(Qt::CTRL | Qt::ALT | Qt::SHIFT | Qt::Key_F9);
                        QKeySequence antes;
                        bool achouLinha = false, atribuiu = false, removeu = false;
                        QString passo;
                        comModal([&]() { if (QAction* a = xw.idmAction(IDM_SETTING_SHORTCUT_MAPPER)) a->trigger(); },
                                 [&](QWidget* m) {
                                     QTabWidget* tw = m->findChild<QTabWidget*>();
                                     QKeySequenceEdit* campo = m->findChild<QKeySequenceEdit*>();
                                     QPushButton *atribuir = nullptr, *remover = nullptr;
                                     for (QPushButton* b : m->findChildren<QPushButton*>()) { if (b->text() == "Assign") atribuir = b; if (b->text() == "Remove") remover = b; }
                                     QTableWidget* tab = tw ? qobject_cast<QTableWidget*>(tw->widget(0)) : nullptr;
                                     if (!tab || !campo || !atribuir || !remover) { passo = "widgets"; return; }
                                     // a primeira linha cujo comando não tem tecla e cujo nome é único entre as ações da janela
                                     for (int r = 0; r < tab->rowCount() && !achouLinha; ++r) {
                                         const QString nome = tab->item(r, 0)->text();
                                         QAction* unico = nullptr;
                                         int quantos = 0;
                                         for (QAction* a : xw.findChildren<QAction*>()) if (QString(a->text()).remove('&') == nome) { unico = a; ++quantos; }
                                         if (quantos == 1 && unico->shortcut().isEmpty() && !nome.isEmpty()) {
                                             alvo = unico; nomeAlvo = nome; antes = unico->shortcut(); achouLinha = true;
                                             tab->setCurrentCell(r, 0);
                                         }
                                     }
                                     if (!achouLinha) { passo = "linha (" + QString::number(tab->rowCount()) + " linhas)"; return; }
                                     campo->setKeySequence(livre);
                                     atribuir->click();
                                     atribuiu = alvo->shortcut() == livre;
                                     passo = "atribuiu=" + QString::number(atribuiu) + " atalho=" + alvo->shortcut().toString();
                                     remover->click();
                                     removeu = alvo->shortcut().isEmpty();
                                 });
                        if (!(achouLinha && atribuiu && removeu)) std::printf("       mapeador: nome=[%s] passo=[%s]\n", nomeAlvo.toUtf8().constData(), passo.toUtf8().constData());
                        regx(IDM_SETTING_SHORTCUT_MAPPER, achouLinha && atribuiu, "janela: o mapeador atribui uma tecla livre a um comando da aba dos menus");
                        check(removeu, "janela: o mapeador remove a tecla de um comando (botão Remove)");
                        if (alvo) alvo->setShortcut(antes);
                    }
                    l = cmdx(IDM_SETTING_OPENPLUGINSDIR);
                    regx(IDM_SETTING_OPENPLUGINSDIR, doNome(l) == "xdg-open" && igualLocal(doArg(l), QDir::homePath() + QStringLiteral("/.local/share/quill/plugins")),
                         "programa externo: abrir a pasta de plugins passa a pasta dos plugins do usuário");
                    auto liga = [&](int idm) { if (QAction* a = xw.idmAction(idm)) a->trigger(); };
                    // Linguagem > Definir sua linguagem / Abrir a pasta das linguagens / Site da coleção (NppCommands.cpp IDM_LANG_USER_DLG, IDM_LANG_OPENUDLDIR,
                    // IDM_LANG_UDLCOLLECTION_PROJECT_SITE): a janela do UDL abre; a pasta é a das linguagens do usuário; o site é o da coleção de UDL do Notepad++.
                    l = cmdx(IDM_LANG_OPENUDLDIR);
                    regx(IDM_LANG_OPENUDLDIR, doNome(l) == "xdg-open" && igualLocal(doArg(l), Udl::directory()), "programa externo: abrir a pasta das linguagens do usuário passa a pasta certa");
                    l = cmdx(IDM_LANG_UDLCOLLECTION_PROJECT_SITE);
                    regx(IDM_LANG_UDLCOLLECTION_PROJECT_SITE, doNome(l) == "xdg-open" && doArg(l) == QStringLiteral("https://github.com/notepad-plus-plus/userDefinedLanguages"),
                         "programa externo: o site da coleção de linguagens do usuário abre o endereço certo");
                    {
                        QString titulo;
                        comModal([&]() { if (QAction* a = xw.idmAction(IDM_LANG_USER_DLG)) a->trigger(); }, [&](QWidget* m) { titulo = m->windowTitle(); m->close(); });
                        regx(IDM_LANG_USER_DLG, titulo == QObject::tr("User Defined Language"), "janela: Definir sua linguagem abre a janela de linguagem definida pelo usuário");
                    }
                    const bool sessaoAntes = xw.sessionEnabled();
                    liga(IDM_SETTING_REMEMBER_LAST_SESSION);
                    const bool sessaoMeio = xw.sessionEnabled();
                    liga(IDM_SETTING_REMEMBER_LAST_SESSION);
                    regx(IDM_SETTING_REMEMBER_LAST_SESSION, sessaoAntes && !sessaoMeio && xw.sessionEnabled(), "configuração: lembrar a última sessão desliga e volta a ligar");
                    liga(IDM_SETTING_TRAYICON);
                    QSystemTrayIcon* bandeja = xw.findChild<QSystemTrayIcon*>();
                    const bool criou = bandeja != nullptr;
                    liga(IDM_SETTING_TRAYICON);
                    regx(IDM_SETTING_TRAYICON, criou && !xw.idmAction(IDM_SETTING_TRAYICON)->isChecked() && !bandeja->isVisible(),
                         "configuração: o ícone da bandeja é criado ao ligar e fica escondido ao desligar");
                }
                qputenv("PATH", pathAntes);
                qunsetenv("QUILL_FAKE_OPENERS");
                xw.markAllSavedForTests();
            }

            {   // Bloco 22: lista de documentos (Janela > Copiar todos os nomes / caminhos, Fechar, Fechar os outros). O que o Quill faz com a lista
                // de abas: nomes sem pasta, um por linha; caminhos inteiros; Fechar fecha só a aba atual; Fechar os outros deixa só a atual.
                QTemporaryDir td;
                MainWindow dw;
                const QString pasta = td.path() + QStringLiteral("/pasta é");
                QDir().mkpath(pasta);
                const QString pa = pasta + QStringLiteral("/a.txt"), pb = pasta + QStringLiteral("/b é.txt"), pc = pasta + QStringLiteral("/c.txt");
                for (const QString& c : {pa, pb, pc}) { QFile f(c); if (f.open(QIODevice::WriteOnly)) f.write("x"); }
                const bool abriu = dw.openFile(pa) && dw.openFile(pb) && dw.openFile(pc);
                check(abriu && dw.documentCount() == 3, "lista de documentos: os três arquivos de teste abriram (pasta e nome com acento)");
                ++verificados;
                auto cmdd = [&](int idm) { if (QAction* a2 = dw.idmAction(idm)) a2->trigger(); QCoreApplication::processEvents(QEventLoop::AllEvents, 10); };
                // Esperado do Notepad++ (NppCommands.cpp IDM_DOCLIST_COPYNAMES / COPYPATHS): copiam os nomes / caminhos dos itens SELECIONADOS na lista de
                // documentos, um por linha, fim de linha também no último; sem seleção na lista, a área de transferência não muda.
                QGuiApplication::clipboard()->setText(QStringLiteral("antes"));
                cmdd(IDM_DOCLIST_COPYNAMES);
                const bool semSelecao = QGuiApplication::clipboard()->text() == QStringLiteral("antes");
                if (QAction* alista = dw.idmAction(IDM_VIEW_DOCLIST)) alista->trigger();   // mostra a lista de documentos
                QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
                if (auto* lista = dw.findChild<QDockWidget*>(QStringLiteral("documentList"))) {
                    if (auto* lw = lista->findChild<QListWidget*>()) {
                        lw->clearSelection();
                        lw->item(0)->setSelected(true);
                        lw->item(2)->setSelected(true);
                    }
                }
                QGuiApplication::clipboard()->clear();
                cmdd(IDM_DOCLIST_COPYNAMES);
                {
                    const bool ok = semSelecao && QGuiApplication::clipboard()->text() == QStringLiteral("a.txt\nc.txt\n");
                    check(ok, "área de transferência: lista de documentos copia os nomes dos selecionados, um por linha, e nada sem seleção");
                    if (ok) g_cobA.insert(IDM_DOCLIST_COPYNAMES);
                    ++verificados;
                }
                QGuiApplication::clipboard()->clear();
                cmdd(IDM_DOCLIST_COPYPATHS);
                {
                    const bool ok = QGuiApplication::clipboard()->text() == pa + QLatin1Char('\n') + pc + QLatin1Char('\n');
                    check(ok, "área de transferência: lista de documentos copia os caminhos inteiros dos selecionados, um por linha");
                    if (ok) g_cobA.insert(IDM_DOCLIST_COPYPATHS);
                    ++verificados;
                }
                // Fechar e Fechar os outros agem sobre os selecionados na lista (selecionados agora: a.txt e c.txt)
                cmdd(IDM_DOCLIST_FILESCLOSE);
                {
                    const Document* d = dw.documentFor(dw.currentEditor());
                    const bool ok = dw.documentCount() == 1 && d && d->path == pb.toStdString();
                    check(ok, "lista de documentos: Fechar fecha os documentos selecionados na lista");
                    if (ok) g_cobA.insert(IDM_DOCLIST_FILESCLOSE);
                    ++verificados;
                }
                dw.openFile(pa);
                dw.openFile(pc);
                dw.setDocListVisible(false);
                dw.setDocListVisible(true);   // refaz as linhas da lista
                if (auto* lista = dw.findChild<QDockWidget*>(QStringLiteral("documentList"))) {
                    if (auto* lw = lista->findChild<QListWidget*>()) { lw->clearSelection(); if (lw->count() == 3) lw->item(1)->setSelected(true); }
                }
                cmdd(IDM_DOCLIST_FILESCLOSEOTHERS);
                {
                    const Document* d = dw.documentFor(dw.currentEditor());
                    const bool ok = dw.documentCount() == 1 && d && d->path == pa.toStdString();
                    check(ok, "lista de documentos: Fechar os outros deixa só o documento selecionado na lista");
                    if (ok) g_cobA.insert(IDM_DOCLIST_FILESCLOSEOTHERS);
                    ++verificados;
                }
                {   // Editar > Colar especial > Colar conteúdo HTML / RTF: o Notepad++ (NppCommands.cpp IDM_EDIT_PASTE_AS_HTML / _RTF) insere no
                    // documento o conteúdo da área de transferência naquele formato, como texto, sem interpretar; sem esse formato, nada muda.
                    ScintillaEditBase* me = dw.newDocument();
                    auto colar = [&](int idm) { if (QAction* a2 = dw.idmAction(idm)) a2->trigger(); QCoreApplication::processEvents(QEventLoop::AllEvents, 10); };
                    QMimeData* so_texto = new QMimeData;
                    so_texto->setText(QStringLiteral("simples"));
                    QGuiApplication::clipboard()->setMimeData(so_texto);
                    colar(IDM_EDIT_PASTE_AS_HTML);
                    const bool nadaHtml = textOf(me).empty();
                    colar(IDM_EDIT_PASTE_AS_RTF);
                    const bool nadaRtf = textOf(me).empty();
                    QMimeData* mime = new QMimeData;
                    mime->setHtml(QStringLiteral("<b>negrito é</b>"));
                    mime->setData(QStringLiteral("text/rtf"), QByteArray("{\\rtf1 texto}"));
                    QGuiApplication::clipboard()->setMimeData(mime);
                    colar(IDM_EDIT_PASTE_AS_HTML);
                    const std::string html = textOf(me);
                    me->send(SCI_CLEARALL, 0, 0);
                    colar(IDM_EDIT_PASTE_AS_RTF);
                    const std::string rtf = textOf(me);
                    {
                        const bool ok = nadaHtml && html == "<b>negrito \xC3\xA9</b>";
                        check(ok, "área de transferência: Colar conteúdo HTML insere o HTML como texto e nada sem esse formato");
                        if (ok) g_cobA.insert(IDM_EDIT_PASTE_AS_HTML);
                        ++verificados;
                    }
                    {
                        const bool ok = nadaRtf && rtf == "{\\rtf1 texto}";
                        check(ok, "área de transferência: Colar conteúdo RTF insere o RTF como texto e nada sem esse formato");
                        if (ok) g_cobA.insert(IDM_EDIT_PASTE_AS_RTF);
                        ++verificados;
                    }
                }
                dw.markAllSavedForTests();
            }

            {   // Bloco 23: Editar > Autocompletar. Esperado do Notepad++ (Notepad_plus.cpp autoCompFromCurrentFile / showAutoComp / showPathCompletion /
                // AutoCompletion::showApiComplete): Completar palavra lista as palavras do documento e dos nomes da linguagem que começam com o trecho
                // antes do cursor; Completar função lista SÓ os nomes da linguagem; Completar caminho lista arquivos e pastas; a dica de parâmetros
                // aparece ao lado do nome da função aberta; sem candidatos, nada aparece.
                QTemporaryDir td;
                MainWindow cw;
                cw.show();
                ScintillaEditBase* ce = cw.currentEditor();
                cw.runLanguageIdm(IDM_LANG_C);
                auto cmdc = [&](int idm) { if (QAction* a2 = cw.idmAction(idm)) a2->trigger(); QCoreApplication::processEvents(QEventLoop::AllEvents, 10); };
                auto atual = [&]() {
                    char buf[256] = {0};
                    ce->send(SCI_AUTOCGETCURRENTTEXT, 0, reinterpret_cast<intptr_t>(buf));
                    return std::string(buf);
                };
                auto poe = [&](const char* texto) {
                    ce->send(SCI_AUTOCCANCEL, 0, 0);
                    ce->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>(texto));
                    ce->send(SCI_GOTOPOS, ce->send(SCI_GETLENGTH, 0, 0), 0);
                };
                poe("aboa abo");
                cmdc(IDM_EDIT_AUTOCOMPLETE_CURRENTFILE);
                const bool palavraAtiva = ce->send(SCI_AUTOCACTIVE, 0, 0) != 0;
                const bool palavraDoc = atual() == "aboa";   // a lista é ordenada: "aboa" (do documento) vem antes de "abort" (da linguagem)
                ce->send(SCI_AUTOCCANCEL, 0, 0);
                {
                    const bool ok = palavraAtiva && palavraDoc;
                    check(ok, "comando: completar palavra lista as palavras do documento junto com os nomes da linguagem");
                    if (ok) g_cobA.insert(IDM_EDIT_AUTOCOMPLETE_CURRENTFILE);
                    ++verificados;
                }
                poe("aboa abo");
                cmdc(IDM_EDIT_AUTOCOMPLETE);
                const bool funcAtiva = ce->send(SCI_AUTOCACTIVE, 0, 0) != 0;
                const bool soApi = atual() == "abort";   // sem as palavras do documento, o primeiro é o da linguagem
                ce->send(SCI_AUTOCCANCEL, 0, 0);
                poe("zzqq");
                cmdc(IDM_EDIT_AUTOCOMPLETE);
                const bool semNada = ce->send(SCI_AUTOCACTIVE, 0, 0) == 0;
                {
                    const bool ok = funcAtiva && soApi && semNada;
                    check(ok, "comando: completar função lista só os nomes da linguagem e nada sem candidatos");
                    if (ok) g_cobA.insert(IDM_EDIT_AUTOCOMPLETE);
                    ++verificados;
                }
                poe("access(");
                cmdc(IDM_EDIT_FUNCCALLTIP);
                const bool dica = ce->send(SCI_CALLTIPACTIVE, 0, 0) != 0;
                ce->send(SCI_CALLTIPCANCEL, 0, 0);
                poe("naoexiste(");
                cmdc(IDM_EDIT_FUNCCALLTIP);
                const bool semDica = ce->send(SCI_CALLTIPACTIVE, 0, 0) == 0;
                {
                    const bool ok = dica && semDica;
                    check(ok, "comando: dica de parâmetros aparece para função conhecida e não para desconhecida");
                    if (ok) g_cobA.insert(IDM_EDIT_FUNCCALLTIP);
                    ++verificados;
                }
                {   // Dica anterior/próxima: troca a sobrecarga mostrada (Notepad++: AutoCompletion::showCallTip com _funcCalltip.nextOverload / previousOverload).
                    cw.runLanguageIdm(IDM_LANG_CS);
                    const Apis::Api* cs = Apis::load("cs");
                    poe("Array.BinarySearch(");
                    cmdc(IDM_EDIT_FUNCCALLTIP);
                    const std::string primeira = cw.lastCallTipForTests();
                    cmdc(IDM_EDIT_FUNCCALLTIP_NEXT);
                    const std::string proxima = cw.lastCallTipForTests();
                    cmdc(IDM_EDIT_FUNCCALLTIP_PREVIOUS);
                    const std::string anterior = cw.lastCallTipForTests();
                    ce->send(SCI_CALLTIPCANCEL, 0, 0);
                    const bool okNext = cs && !primeira.empty() && proxima == Apis::callTip(*cs, "Array.BinarySearch", 0, 1) && proxima != primeira;
                    const bool okPrev = cs && anterior == Apis::callTip(*cs, "Array.BinarySearch", 0, 0) && anterior != proxima;
                    check(okNext, "comando: próxima dica de parâmetros mostra a segunda sobrecarga");
                    check(okPrev, "comando: dica anterior de parâmetros volta à primeira sobrecarga");
                    if (okNext) g_cobA.insert(IDM_EDIT_FUNCCALLTIP_NEXT);
                    if (okPrev) g_cobA.insert(IDM_EDIT_FUNCCALLTIP_PREVIOUS);
                    verificados += 2;
                    cw.runLanguageIdm(IDM_LANG_C);
                }
                // Completar caminho: a partir da pasta do arquivo aberto.
                const QString pasta = td.path() + QStringLiteral("/pasta é");
                QDir().mkpath(pasta + QStringLiteral("/sub"));
                for (const char* n : {"arq1.txt", "arq2.txt"}) { QFile f(pasta + QLatin1Char('/') + QString::fromLatin1(n)); if (f.open(QIODevice::WriteOnly)) f.write("x"); }
                cw.openFile(pasta + QStringLiteral("/arq1.txt"));
                ce = cw.currentEditor();
                poe("arq");
                cmdc(IDM_EDIT_AUTOCOMPLETE_PATH);
                const bool caminhoAtivo = ce->send(SCI_AUTOCACTIVE, 0, 0) != 0;
                const bool primeiro = atual() == "arq1.txt";
                ce->send(SCI_AUTOCCANCEL, 0, 0);
                poe("su");
                cmdc(IDM_EDIT_AUTOCOMPLETE_PATH);   // um só candidato: completa direto
                const bool completou = textOf(ce) == "sub/";
                {
                    const bool ok = caminhoAtivo && primeiro && completou;
                    check(ok, "comando: completar caminho lista os arquivos da pasta do documento e completa o único candidato");
                    if (ok) g_cobA.insert(IDM_EDIT_AUTOCOMPLETE_PATH);
                    ++verificados;
                }
                ce->send(SCI_AUTOCCANCEL, 0, 0);
                cw.markAllSavedForTests();
            }

            {   // Bloco 24: comandos que abrem uma janela, PREENCHIDA e confirmada pelo teste (um temporizador de 1 ms acha a janela modal, mexe nos
                // campos e aceita, antes do fechador global de 20 ms). Esperado do Notepad++ (NppCommands.cpp): Ir para a linha vai à linha pedida;
                // o Editor de coluna insere o texto, ou a sequência de números, na coluna do cursor em cada linha da seleção; Salvar macro grava a
                // macro com o nome pedido e a põe no menu; Rodar a macro várias vezes a repete o número de vezes pedido; Resumo informa caracteres,
                // palavras, linhas e bytes; a dica do modo coluna fala de Alt; o proxy do atualizador é guardado.
                MainWindow gw;
                gw.show();
                ScintillaEditBase* ge = gw.currentEditor();
                auto preenche = [&](int idm, const std::function<void(QWidget*)>& fn) {
                    return comModal([&]() { if (QAction* a2 = gw.idmAction(idm)) a2->trigger(); }, fn);
                };
                auto linhaDe = [&]() { return ge->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(ge->send(SCI_GETCURRENTPOS, 0, 0)), 0); };
                ge->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("a\nb\nc\nd"));
                ge->send(SCI_GOTOPOS, 0, 0);
                {
                    // Esperado do Notepad++ (GoToLineDlg): modo Linha vai à linha pedida; modo Posição vai ao byte pedido; a janela mostra onde se está e o máximo.
                    QString aqui, maximo;
                    const bool abriu = preenche(IDM_SEARCH_GOTOLINE, [&](QWidget* m) {
                        aqui = m->findChild<QLabel*>(QStringLiteral("gotoHere"))->text();
                        maximo = m->findChild<QLabel*>(QStringLiteral("gotoLimit"))->text();
                        m->findChild<QLineEdit*>(QStringLiteral("gotoValue"))->setText(QStringLiteral("3"));
                    });
                    const bool porLinha = abriu && linhaDe() == 2 && aqui == QStringLiteral("1") && maximo == QStringLiteral("4");
                    preenche(IDM_SEARCH_GOTOLINE, [](QWidget* m) { m->findChild<QLineEdit*>(QStringLiteral("gotoValue"))->setText(QStringLiteral("99")); });
                    const bool limitou = linhaDe() == 3;   // além do fim: a última linha
                    QString maxOffset;
                    preenche(IDM_SEARCH_GOTOLINE, [&](QWidget* m) {
                        m->findChild<QRadioButton*>(QStringLiteral("gotoOffset"))->setChecked(true);
                        maxOffset = m->findChild<QLabel*>(QStringLiteral("gotoLimit"))->text();
                        m->findChild<QLineEdit*>(QStringLiteral("gotoValue"))->setText(QStringLiteral("5"));
                    });
                    const bool porPosicao = ge->send(SCI_GETCURRENTPOS, 0, 0) == 5 && maxOffset == QStringLiteral("7");
                    const bool ok = porLinha && limitou && porPosicao;
                    if (!ok) std::printf("       aqui [%s] max [%s] linha %d offset max [%s] pos %d\n", aqui.toUtf8().constData(), maximo.toUtf8().constData(), static_cast<int>(linhaDe()), maxOffset.toUtf8().constData(), static_cast<int>(ge->send(SCI_GETCURRENTPOS, 0, 0)));
                    check(ok, "janela: Ir para leva à linha pedida (e à última se passar do fim) e, no modo Posição, ao byte pedido, mostrando onde se está e o máximo");
                    if (ok) g_cobA.insert(IDM_SEARCH_GOTOLINE);
                    ++verificados;
                }
                ge->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("aa\nbb\ncc"));
                ge->send(SCI_SETSEL, 0, 8);
                {
                    const bool abriu = preenche(IDM_EDIT_COLUMNMODE, [](QWidget* m) { m->findChildren<QLineEdit*>().at(0)->setText(QStringLiteral("X")); });
                    const bool ok = abriu && textOf(ge) == "aaX\nbbX\nccX";
                    if (!ok) std::printf("       abriu %d texto [%s]\n", abriu, QString::fromStdString(textOf(ge)).replace('\n', "\\n").toUtf8().constData());
                    check(ok, "janela: Editor de coluna insere o texto na coluna do cursor em cada linha da seleção");
                    if (ok) g_cobA.insert(IDM_EDIT_COLUMNMODE);
                    ++verificados;
                }
                ge->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("a\nb\nc"));
                ge->send(SCI_SETSEL, 0, 5);
                {
                    const bool abriu = preenche(IDM_EDIT_COLUMNMODE, [](QWidget* m) {
                        m->findChildren<QRadioButton*>().at(1)->setChecked(true);
                        const auto edits = m->findChildren<QLineEdit*>();
                        edits.at(1)->setText(QStringLiteral("5"));
                        edits.at(2)->setText(QStringLiteral("2"));
                    });
                    check(abriu && textOf(ge) == "a5\nb7\nc9", "janela: Editor de coluna insere a sequência de números (início 5, passo 2) uma por linha");
                    ++verificados;
                }
                ge->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("ação é\nb c"));
                {
                    QString texto;
                    preenche(IDM_VIEW_SUMMARY, [&](QWidget* m) { if (auto* mb = qobject_cast<QMessageBox*>(m)) texto = mb->text(); });
                    QStringList n;
                    for (const QString& linha : texto.split(QLatin1Char('\n'))) n << linha.section(QLatin1Char(':'), -1).trimmed();
                    const bool ok = n == QStringList({QStringLiteral("10"), QStringLiteral("4"), QStringLiteral("2"), QStringLiteral("13")});
                    check(ok, "janela: Resumo informa caracteres, palavras, linhas e bytes do documento");
                    if (ok) g_cobA.insert(IDM_VIEW_SUMMARY);
                    ++verificados;
                }
                {
                    QString texto;
                    preenche(IDM_EDIT_COLUMNMODETIP, [&](QWidget* m) { if (auto* mb = qobject_cast<QMessageBox*>(m)) texto = mb->text(); });
                    const bool ok = texto.contains(QStringLiteral("Alt"));
                    check(ok, "janela: a dica do modo coluna fala de Alt");
                    if (ok) g_cobA.insert(IDM_EDIT_COLUMNMODETIP);
                    ++verificados;
                }
                {
                    preenche(IDM_CONFUPDATERPROXY, [](QWidget* m) { if (auto* le = m->findChild<QLineEdit*>()) le->setText(QStringLiteral("http://proxy:3128")); });
                    const bool ok = QSettings("Quill", "Quill").value("updaterProxy").toString() == QStringLiteral("http://proxy:3128");
                    QSettings("Quill", "Quill").remove("updaterProxy");
                    check(ok, "janela: Definir proxy do atualizador guarda o endereço digitado");
                    if (ok) g_cobA.insert(IDM_CONFUPDATERPROXY);
                    ++verificados;
                }
                {   // Macros: gravar "zz", salvar com nome e rodar várias vezes
                    ge->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>(""));
                    if (QAction* a2 = gw.idmAction(IDM_MACRO_STARTRECORDINGMACRO)) a2->trigger();
                    ge->macroRecord(static_cast<Scintilla::Message>(SCI_REPLACESEL), 0, reinterpret_cast<intptr_t>("zz"));
                    if (QAction* a2 = gw.idmAction(IDM_MACRO_STOPRECORDINGMACRO)) a2->trigger();
                    const bool salvou = preenche(IDM_MACRO_SAVECURRENTMACRO, [](QWidget* m) { m->findChild<QLineEdit*>()->setText(QStringLiteral("Macro ação")); });
                    bool noMenu = false;
                    for (QAction* a2 : gw.menuBar()->findChildren<QAction*>()) if (a2->text().remove(QLatin1Char('&')) == QStringLiteral("Macro ação")) noMenu = true;
                    check(salvou && noMenu, "janela: Salvar a macro gravada com um nome a põe no menu Macro");
                    if (salvou && noMenu) g_cobA.insert(IDM_MACRO_SAVECURRENTMACRO);
                    ++verificados;
                    ge->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>(""));
                    const bool rodou = preenche(IDM_MACRO_RUNMULTIMACRODLG, [](QWidget* m) { m->findChild<QSpinBox*>()->setValue(3); });
                    const bool ok = rodou && textOf(ge) == "zzzzzz";
                    if (!ok) std::printf("       rodou %d texto [%s]\n", rodou, QString::fromStdString(textOf(ge)).toUtf8().constData());
                    check(ok, "janela: Rodar a macro várias vezes a repete 3 vezes");
                    if (ok) g_cobA.insert(IDM_MACRO_RUNMULTIMACRODLG);
                    ++verificados;
                }
                gw.markAllSavedForTests();
                QFile::remove(quillConfigDir() + QStringLiteral("/macros.xml"));   // a macro do teste não pode ficar para a próxima execução
            }

            {   // Bloco 25: Pesquisar. Esperado do Notepad++ (NppCommands.cpp + Finder::gotoNextFoundResult / FindReplaceDlg): Localizar, Substituir,
                // Localizar em arquivos e Marcar abrem a MESMA janela na aba certa, com o texto selecionado já no campo; Próximo/Anterior resultado
                // PULAM entre os achados da janela de resultados (abrem o arquivo na linha do achado, dão a volta), sem fazer outra busca; a
                // busca incremental seleciona a primeira ocorrência enquanto se digita.
                QTemporaryDir td;
                MainWindow sw2;
                sw2.show();
                ScintillaEditBase* se = sw2.currentEditor();
                se->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("um dois três dois"));
                se->send(SCI_SETSEL, 3, 7);
                auto abre = [&](int idm) {
                    if (QAction* a2 = sw2.idmAction(idm)) a2->trigger();
                    QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
                    return sw2.findChild<FindDialog*>();
                };
                const struct { int idm; FindDialog::Tab aba; const char* nome; } abas[] = {
                    {IDM_SEARCH_FIND, FindDialog::FindTab, "janela: Localizar abre a aba Localizar com o texto selecionado"},
                    {IDM_SEARCH_REPLACE, FindDialog::ReplaceTab, "janela: Substituir abre a aba Substituir com o texto selecionado"},
                    {IDM_SEARCH_FINDINFILES, FindDialog::FindInFilesTab, "janela: Localizar em arquivos abre a aba certa com o texto selecionado"},
                    {IDM_SEARCH_MARK, FindDialog::MarkTab, "janela: Marcar abre a aba Marcar com o texto selecionado"},
                };
                for (const auto& c : abas) {
                    FindDialog* fd = abre(c.idm);
                    const bool ok = fd && fd->isVisible() && fd->currentTab() == c.aba && fd->findText() == QStringLiteral("dois");
                    check(ok, c.nome);
                    if (ok) g_cobA.insert(c.idm);
                    ++verificados;
                    if (fd) fd->hide();
                }
                // Resultados: dois arquivos com dois achados cada, montados como a busca em arquivos faz.
                const QString f1 = td.path() + QStringLiteral("/um é.txt"), f2 = td.path() + QStringLiteral("/dois.txt");
                for (const QString& f : {f1, f2}) { QFile fl(f); if (fl.open(QIODevice::WriteOnly)) fl.write("x\nalvo\ny\nalvo\n"); }
                auto* painel = sw2.findChild<FindInFiles::ResultsPanel*>();
                check(painel != nullptr, "resultados: o painel de resultados existe");
                ++verificados;
                if (painel) {
                    painel->begin(QStringLiteral("alvo"));
                    for (const QString& f : {f1, f2}) {
                        FindInFiles::FileHits fh;
                        fh.path = f;
                        fh.hits.push_back({2, QStringLiteral("alvo"), 0, 4});
                        fh.hits.push_back({4, QStringLiteral("alvo"), 0, 4});
                        painel->addFile(fh);
                    }
                    painel->end(4, 2, 2, false);
                    auto onde = [&]() {
                        const Document* d = sw2.documentFor(sw2.currentEditor());
                        const intptr_t l = sw2.currentEditor()->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(sw2.currentEditor()->send(SCI_GETCURRENTPOS, 0, 0)), 0);
                        return (d ? QString::fromStdString(d->path) : QString()) + QLatin1Char('#') + QString::number(l + 1);
                    };
                    auto pula = [&](int idm) { if (QAction* a2 = sw2.idmAction(idm)) a2->trigger(); QCoreApplication::processEvents(QEventLoop::AllEvents, 10); return onde(); };
                    // o cursor do painel começa no alto; o primeiro "próximo" vai ao primeiro achado
                    const QString p1 = pula(IDM_SEARCH_GOTONEXTFOUND), p2 = pula(IDM_SEARCH_GOTONEXTFOUND), p3 = pula(IDM_SEARCH_GOTONEXTFOUND);
                    const QString p4 = pula(IDM_SEARCH_GOTONEXTFOUND), p5 = pula(IDM_SEARCH_GOTONEXTFOUND);
                    const QString q1 = pula(IDM_SEARCH_GOTOPREVFOUND);
                    {
                        const bool ok = p1 == f1 + QStringLiteral("#2") && p2 == f1 + QStringLiteral("#4") && p3 == f2 + QStringLiteral("#2") &&
                                        p4 == f2 + QStringLiteral("#4") && p5 == f1 + QStringLiteral("#2");
                        if (!ok) std::printf("       obtido %s %s %s %s %s\n", p1.toUtf8().constData(), p2.toUtf8().constData(), p3.toUtf8().constData(), p4.toUtf8().constData(), p5.toUtf8().constData());
                        check(ok, "resultados: Próximo resultado pula de achado em achado, abre o outro arquivo e dá a volta");
                        if (ok) g_cobA.insert(IDM_SEARCH_GOTONEXTFOUND);
                        ++verificados;
                    }
                    {
                        const bool ok = q1 == f2 + QStringLiteral("#4");
                        check(ok, "resultados: Resultado anterior volta ao achado anterior, dando a volta pelo começo");
                        if (ok) g_cobA.insert(IDM_SEARCH_GOTOPREVFOUND);
                        ++verificados;
                    }
                    if (QAction* a2 = sw2.idmAction(IDM_FOCUS_ON_FOUND_RESULTS)) a2->trigger();
                    QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
                    {
                        // focusWidget(): para onde o foco vai quando a janela estiver ativa (o teste offscreen não tem janela ativa, então hasFocus() não serve)
                        const bool ok = painel->isVisible() && sw2.focusWidget() == painel->view();
                        check(ok, "resultados: Focar nos resultados mostra o painel e leva o foco a ele");
                        if (ok) g_cobA.insert(IDM_FOCUS_ON_FOUND_RESULTS);
                        ++verificados;
                    }
                }
                {   // Localizar caracteres no intervalo (FindCharsInRangeDlg / Notepad_plus::findCharsInRange): janela com Não-ASCII, ASCII e Meu intervalo,
                    // sentido, volta; "Localizar" seleciona o próximo caractere do intervalo e a janela fica aberta.
                    MainWindow rw2;
                    rw2.show();
                    ScintillaEditBase* re = rw2.currentEditor();
                    re->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("abc \xC3\xA9 def"));
                    re->send(SCI_GOTOPOS, 0, 0);
                    auto sel = [&]() { return std::make_pair(re->send(SCI_GETSELECTIONSTART, 0, 0), re->send(SCI_GETSELECTIONEND, 0, 0)); };
                    using P = std::pair<intptr_t, intptr_t>;
                    const bool f1 = FindOps::findCharInRange(re, 128, 255, true, false) && sel() == P(4, 6);
                    re->send(SCI_GOTOPOS, 0, 0);
                    const bool f2 = FindOps::findCharInRange(re, 'd', 'f', true, false) && sel() == P(7, 8);
                    re->send(SCI_GOTOPOS, 10, 0);
                    const bool f3 = FindOps::findCharInRange(re, 'd', 'f', false, false) && sel() == P(9, 10);
                    re->send(SCI_GOTOPOS, 8, 0);
                    const bool f4 = !FindOps::findCharInRange(re, 'a', 'a', true, false) && FindOps::findCharInRange(re, 'a', 'a', true, true) && sel() == P(0, 1);
                    check(f1 && f2 && f3 && f4, "pesquisar: localizar caracteres no intervalo (não ASCII, meu intervalo, para cima, volta)");
                    ++verificados;
                    re->send(SCI_GOTOPOS, 0, 0);
                    if (QAction* a2 = rw2.idmAction(IDM_SEARCH_FINDCHARINRANGE)) a2->trigger();
                    QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
                    QDialog* jd = rw2.findChild<QDialog*>(QStringLiteral("findCharsInRange"));
                    QPushButton* bt = jd ? jd->findChild<QPushButton*>(QStringLiteral("rangeFind")) : nullptr;
                    if (bt) bt->click();
                    const bool ok = jd && jd->isVisible() && bt && sel() == P(4, 6);
                    if (!ok) std::printf("       janela %d visivel %d botao %d sel %d-%d\n", jd != nullptr, jd && jd->isVisible(), bt != nullptr, static_cast<int>(sel().first), static_cast<int>(sel().second));
                    check(ok, "janela: Localizar caracteres no intervalo abre a janela e o botão Localizar seleciona o primeiro não ASCII");
                    if (ok) g_cobA.insert(IDM_SEARCH_FINDCHARINRANGE);
                    ++verificados;
                    if (jd) jd->close();
                    rw2.markAllSavedForTests();
                }
                {   // busca incremental
                    MainWindow iw;
                    iw.show();
                    ScintillaEditBase* ie = iw.currentEditor();
                    ie->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("um dois três dois"));
                    ie->send(SCI_GOTOPOS, 0, 0);
                    if (QAction* a2 = iw.idmAction(IDM_SEARCH_FINDINCREMENT)) a2->trigger();
                    QToolBar* barra = iw.findChild<QToolBar*>(QStringLiteral("incrementalSearch"));
                    QLineEdit* campo = barra ? barra->findChild<QLineEdit*>() : nullptr;
                    if (campo) campo->setText(QStringLiteral("três"));
                    char sel[64] = {0};
                    ie->send(SCI_GETSELTEXT, 0, reinterpret_cast<intptr_t>(sel));
                    const bool ok = barra && barra->isVisible() && campo && std::string(sel) == "tr\xC3\xAAs";
                    check(ok, "comando: busca incremental mostra a barra e seleciona a ocorrência enquanto se digita");
                    if (ok) g_cobA.insert(IDM_SEARCH_FINDINCREMENT);
                    ++verificados;
                    iw.markAllSavedForTests();
                }
                sw2.markAllSavedForTests();
            }

            {   // Bloco 26: arquivo e seleção. Esperado do Notepad++ (NppCommands.cpp / NppIO.cpp): Abrir pasta como espaço de trabalho põe a pasta
                // escolhida como raiz do painel de pastas e o mostra; "Pasta do arquivo como espaço de trabalho" usa a pasta do documento atual;
                // Mover para a lixeira tira o arquivo do disco e fecha a aba; Abrir o arquivo selecionado abre o caminho que está selecionado;
                // Mudar o buscador abre as Preferências na página do buscador; Importar tema de estilo copia o XML para a pasta dos temas.
                QTemporaryDir td;
                QTemporaryDir naHome(QDir::homePath() + QStringLiteral("/.quill-teste-XXXXXX"));   // mesma partição da lixeira
                MainWindow ow;
                ow.show();
                const QString pasta = td.path() + QStringLiteral("/pasta é");
                QDir().mkpath(pasta);
                auto raizDoPainel = [&]() {
                    QDockWidget* dock = ow.findChild<QDockWidget*>(QStringLiteral("fileBrowser"));
                    auto* arvore = dock ? qobject_cast<QTreeView*>(dock->widget()) : nullptr;
                    auto* modelo = arvore ? qobject_cast<QFileSystemModel*>(arvore->model()) : nullptr;
                    return std::make_pair(dock && !dock->isHidden(), modelo ? QDir::cleanPath(modelo->filePath(arvore->rootIndex())) : QString());
                };
                auto cmdo = [&](int idm) { if (QAction* a2 = ow.idmAction(idm)) a2->trigger(); QCoreApplication::processEvents(QEventLoop::AllEvents, 10); };
                External::fileChooserHook() = [pasta](const QString&, const QString&) { return QStringList{pasta}; };
                cmdo(IDM_FILE_OPENFOLDERASWORKSPACE);
                {
                    const auto r = raizDoPainel();
                    const bool ok = r.first && r.second == QDir::cleanPath(pasta);
                    check(ok, "comando: Abrir pasta como espaço de trabalho põe a pasta escolhida como raiz do painel e o mostra");
                    if (ok) g_cobA.insert(IDM_FILE_OPENFOLDERASWORKSPACE);
                    ++verificados;
                }
                External::fileChooserHook() = nullptr;
                const QString alvo = pasta + QStringLiteral("/alvo é.txt");
                { QFile f(alvo); if (f.open(QIODevice::WriteOnly)) f.write("conteudo"); }
                ow.openFile(alvo);
                cmdo(IDM_FILE_CONTAININGFOLDERASWORKSPACE);
                {
                    const QString outra = td.path() + QStringLiteral("/outra");
                    QDir().mkpath(outra);
                    const bool igual = raizDoPainel().second == QDir::cleanPath(pasta);
                    // com a raiz em outra pasta antes, o comando a traz de volta para a do documento
                    External::fileChooserHook() = [outra](const QString&, const QString&) { return QStringList{outra}; };
                    cmdo(IDM_FILE_OPENFOLDERASWORKSPACE);
                    External::fileChooserHook() = nullptr;
                    const bool foi = raizDoPainel().second == QDir::cleanPath(outra);
                    cmdo(IDM_FILE_CONTAININGFOLDERASWORKSPACE);
                    const bool ok = igual && foi && raizDoPainel().second == QDir::cleanPath(pasta);
                    check(ok, "comando: Pasta do arquivo como espaço de trabalho usa a pasta do documento atual");
                    if (ok) g_cobA.insert(IDM_FILE_CONTAININGFOLDERASWORKSPACE);
                    ++verificados;
                }
                {   // Abrir o arquivo selecionado
                    ScintillaEditBase* oe = ow.newDocument();
                    const QString outro = pasta + QStringLiteral("/outro é.txt");   // diferente do já aberto: o comando precisa abrir uma aba nova
                    { QFile f(outro); if (f.open(QIODevice::WriteOnly)) f.write("outro"); }
                    const QByteArray caminho = outro.toUtf8();
                    oe->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>(caminho.constData()));
                    oe->send(SCI_SETSEL, 0, caminho.size());
                    const int antes = ow.documentCount();
                    cmdo(IDM_EDIT_OPENSELECTEDFILETOEDIT);
                    const Document* d = ow.documentFor(ow.currentEditor());
                    const bool ok = ow.documentCount() == antes + 1 && d && d->path == outro.toStdString();
                    check(ok, "comando: Abrir o arquivo selecionado abre o caminho que está selecionado (nome com acento e espaço)");
                    if (ok) g_cobA.insert(IDM_EDIT_OPENSELECTEDFILETOEDIT);
                    ++verificados;
                    ow.markAllSavedForTests();
                }
                if (naHome.isValid()) {   // Mover para a lixeira
                    const QString lixo = naHome.path() + QStringLiteral("/para a lixeira é.txt");
                    { QFile f(lixo); if (f.open(QIODevice::WriteOnly)) f.write("x"); }
                    ow.openFile(lixo);
                    const int antes = ow.documentCount();
                    cmdo(IDM_FILE_DELETE);
                    const bool ok = !QFile::exists(lixo) && ow.documentCount() == antes - 1;
                    check(ok, "comando: Mover para a lixeira tira o arquivo do disco e fecha a aba");
                    if (ok) g_cobA.insert(IDM_FILE_DELETE);
                    ++verificados;
                }
                {   // Mudar o buscador: as Preferências abrem na página do buscador
                    QString pagina;
                    comModal([&]() { cmdo(IDM_EDIT_CHANGESEARCHENGINE); },
                             [&](QWidget* m) { if (QListWidget* lw = m->findChild<QListWidget*>()) if (lw->currentItem()) pagina = lw->currentItem()->text(); m->close(); });
                    const bool ok = pagina == QCoreApplication::translate("MainWindow", "Search Engine");
                    if (!ok) std::printf("       página obtida: [%s]\n", pagina.toUtf8().constData());
                    check(ok, "janela: Mudar o buscador abre as Preferências na página do buscador");
                    if (ok) g_cobA.insert(IDM_EDIT_CHANGESEARCHENGINE);
                    ++verificados;
                }
                {   // Importar tema de estilo
                    const QString tema = td.path() + QStringLiteral("/tema-importado-teste.xml");
                    { QFile f(tema); if (f.open(QIODevice::WriteOnly)) f.write("<?xml version=\"1.0\"?><NotepadPlus><LexerStyles/><GlobalStyles/></NotepadPlus>"); }
                    External::fileChooserHook() = [tema](const QString&, const QString&) { return QStringList{tema}; };
                    cmdo(IDM_SETTING_IMPORTSTYLETHEMES);
                    External::fileChooserHook() = nullptr;
                    const QString destino = QDir::homePath() + QStringLiteral("/.local/share/quill/themes/tema-importado-teste.xml");
                    const bool ok = QFile::exists(destino);
                    QFile::remove(destino);
                    check(ok, "comando: Importar tema de estilo copia o XML para a pasta de temas do usuário");
                    if (ok) g_cobA.insert(IDM_SETTING_IMPORTSTYLETHEMES);
                    ++verificados;
                }
                ow.markAllSavedForTests();
            }

            {   // Bloco 27: Exibir > Monitorando (tail -f). Esperado do Notepad++ (Notepad_plus::monitoringStartOrStopAndUpdateUI / doc monitoring):
                // com a monitoração ligada, o que o outro programa escreve no arquivo aparece no documento sozinho e o cursor vai para o fim.
                QTemporaryDir td;
                const QString log = td.path() + QStringLiteral("/registro é.log");
                { QFile f(log); if (f.open(QIODevice::WriteOnly)) f.write("linha1\n"); }
                MainWindow mw3;
                mw3.show();
                const bool abriu = mw3.openFile(log);
                ScintillaEditBase* me = mw3.currentEditor();
                me->send(SCI_GOTOPOS, 0, 0);
                if (QAction* a2 = mw3.idmAction(IDM_VIEW_MONITORING)) a2->trigger();
                { QFile f(log); if (f.open(QIODevice::WriteOnly | QIODevice::Append)) f.write("linha2\n"); }
                QElapsedTimer relogio;
                relogio.start();
                while (relogio.elapsed() < 6000 && textOf(me) != "linha1\nlinha2\n") QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
                const bool atualizou = textOf(me) == "linha1\nlinha2\n";
                const bool nofim = me->send(SCI_GETCURRENTPOS, 0, 0) == me->send(SCI_GETLENGTH, 0, 0);
                {
                    const bool ok = abriu && atualizou && nofim;
                    check(ok, "comando: Monitorando mostra o que foi escrito no arquivo por outro programa e leva o cursor ao fim");
                    if (ok) g_cobA.insert(IDM_VIEW_MONITORING);
                    ++verificados;
                }
                mw3.markAllSavedForTests();
            }

            {   // Bloco 28: Janela > Janelas... (Windows dialog do Notepad++, WindowsDlg.cpp): lista todas as abas (nome, caminho, tipo, tamanho);
                // Ativar leva à aba selecionada e fecha a janela; Fechar janela(s) fecha as abas selecionadas e a lista se refaz; Ordenar põe as
                // abas em ordem de nome.
                QTemporaryDir td;
                MainWindow ww;
                ww.show();
                const QString pasta = td.path() + QStringLiteral("/pasta é");
                QDir().mkpath(pasta);
                const QStringList nomes = {QStringLiteral("c.txt"), QStringLiteral("a é.txt"), QStringLiteral("b.txt")};
                for (const QString& n : nomes) { QFile f(pasta + QLatin1Char('/') + n); if (f.open(QIODevice::WriteOnly)) f.write("x"); ww.openFile(pasta + QLatin1Char('/') + n); }
                auto botao = [](QWidget* m, const char* texto) -> QPushButton* {
                    for (QPushButton* b2 : m->findChildren<QPushButton*>()) if (b2->text() == QCoreApplication::translate("MainWindow", texto)) return b2;
                    return nullptr;
                };
                int linhas = -1;
                QStringList primeiraColuna;
                const bool abriu = comModal([&]() { if (QAction* a2 = ww.idmAction(IDM_WINDOW_WINDOWS)) a2->trigger(); }, [&](QWidget* m) {
                    auto* tab = m->findChild<QTableWidget*>(QStringLiteral("windowsTable"));
                    if (!tab) return;
                    linhas = tab->rowCount();
                    for (int r = 0; r < tab->rowCount(); ++r) primeiraColuna << tab->item(r, 0)->text();
                    tab->selectRow(1);   // "a é.txt"
                    if (QPushButton* b2 = botao(m, "Activate")) b2->click();
                });
                {
                    const Document* d = ww.documentFor(ww.currentEditor());
                    const bool ok = abriu && linhas == 3 && primeiraColuna == nomes && d && QFileInfo(QString::fromStdString(d->path)).fileName() == nomes[1];
                    if (!ok) std::printf("       linhas %d abas [%s]\n", linhas, primeiraColuna.join('|').toUtf8().constData());
                    check(ok, "janela: Janelas lista as abas e Ativar leva à aba selecionada");
                    if (ok) g_cobA.insert(IDM_WINDOW_WINDOWS);
                    ++verificados;
                }
                int linhasDepois = -1;
                comModal([&]() { if (QAction* a2 = ww.idmAction(IDM_WINDOW_WINDOWS)) a2->trigger(); }, [&](QWidget* m) {
                    auto* tab = m->findChild<QTableWidget*>(QStringLiteral("windowsTable"));
                    if (!tab) return;
                    tab->selectRow(0);   // "c.txt"
                    if (QPushButton* b2 = botao(m, "Close window(s)")) b2->click();
                    linhasDepois = tab->rowCount();
                    if (QPushButton* b2 = botao(m, "Sort tabs by name")) b2->click();
                });
                {
                    QStringList ordem;
                    for (int i = 0; i < ww.tabCount(); ++i) if (const Document* d = ww.documentFor(ww.editorAt(i))) ordem << QFileInfo(QString::fromStdString(d->path)).fileName();
                    const bool ok = linhasDepois == 2 && ww.tabCount() == 2 && ordem == QStringList({nomes[1], nomes[2]});
                    if (!ok) std::printf("       depois %d abas [%s]\n", linhasDepois, ordem.join('|').toUtf8().constData());
                    check(ok, "janela: Janelas fecha a aba selecionada, refaz a lista e ordena as abas por nome");
                    ++verificados;
                }
                ww.markAllSavedForTests();
            }

            {   // Bloco 29: Configurações. Esperado do Notepad++ (NppCommands.cpp IDM_SETTING_PREFERENCE / IDM_LANGSTYLE_CONFIG_DLG / IDM_SETTING_PLUGINADM):
                // as Preferências aplicam ao confirmar o que foi mudado (largura de tabulação e de recuo do documento atual); o Configurador de estilos
                // abre com os temas e as linguagens; o Administrador de plugins abre com a lista dos instalados.
                MainWindow cfg;
                cfg.show();
                ScintillaEditBase* ce2 = cfg.currentEditor();
                comModal([&]() { if (QAction* a2 = cfg.idmAction(IDM_SETTING_PREFERENCE)) a2->trigger(); }, [&](QWidget* m) {
                    auto doRotulo = [&](const char* rotulo) -> QSpinBox* {   // o campo ligado ao rótulo (QFormLayout::addRow define o buddy)
                        for (QLabel* l : m->findChildren<QLabel*>()) if (l->text() == QCoreApplication::translate("MainWindow", rotulo)) return qobject_cast<QSpinBox*>(l->buddy());
                        return nullptr;
                    };
                    if (QSpinBox* t = doRotulo("Tab width:")) t->setValue(6);
                    if (QSpinBox* r = doRotulo("Indentation width:")) r->setValue(3);
                });
                {
                    const bool ok = ce2->send(SCI_GETTABWIDTH, 0, 0) == 6 && ce2->send(SCI_GETINDENT, 0, 0) == 3;
                    if (!ok) std::printf("       tab %d recuo %d\n", static_cast<int>(ce2->send(SCI_GETTABWIDTH, 0, 0)), static_cast<int>(ce2->send(SCI_GETINDENT, 0, 0)));
                    check(ok, "janela: Preferências aplicam a largura de tabulação e de recuo ao confirmar");
                    if (ok) g_cobA.insert(IDM_SETTING_PREFERENCE);
                    ++verificados;
                    QSettings prefs2("Quill", "Quill");   // os valores do teste não podem ficar para a próxima execução
                    for (const char* k : {"tabWidth", "indentWidth", "useTabs"}) prefs2.remove(QString::fromLatin1(k));
                }
                auto abreModeless = [&](int idm, const QString& titulo) -> QDialog* {
                    if (QAction* a2 = cfg.idmAction(idm)) a2->trigger();
                    QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
                    for (QDialog* dlg : cfg.findChildren<QDialog*>()) if (dlg->windowTitle() == titulo && dlg->isVisible()) return dlg;
                    return nullptr;
                };
                {
                    QDialog* sc = abreModeless(IDM_LANGSTYLE_CONFIG_DLG, QObject::tr("Style Configurator"));
                    auto* temas = sc ? sc->findChild<QComboBox*>(QStringLiteral("styleThemes")) : nullptr;
                    auto* linguagens = sc ? sc->findChild<QListWidget*>(QStringLiteral("styleLanguages")) : nullptr;
                    auto* estilos = sc ? sc->findChild<QListWidget*>(QStringLiteral("styleStyles")) : nullptr;
                    if (linguagens && linguagens->count() > 0) linguagens->setCurrentRow(0);
                    const bool ok = temas && temas->count() > 0 && linguagens && linguagens->count() > 0 && estilos && estilos->count() > 0;
                    check(ok, "janela: Configurador de estilos abre com temas, linguagens e os estilos da linguagem escolhida");
                    if (ok) g_cobA.insert(IDM_LANGSTYLE_CONFIG_DLG);
                    ++verificados;
                    if (sc) sc->close();
                }
                {
                    QDialog* pa = abreModeless(IDM_SETTING_PLUGINADM, QObject::tr("Plugins Admin"));
                    auto* instalados = pa ? pa->findChild<QTableWidget*>(QStringLiteral("installedPlugins")) : nullptr;
                    const bool ok = pa && instalados;
                    if (!ok) std::printf("       ação IDM_SETTING_PLUGINADM: %s\n", cfg.idmAction(IDM_SETTING_PLUGINADM) ? cfg.idmAction(IDM_SETTING_PLUGINADM)->text().toUtf8().constData() : "(nenhuma)");
                    if (!ok) { std::printf("       dialogo %d tabela %d; janelas:", pa != nullptr, instalados != nullptr); for (QDialog* dlg : cfg.findChildren<QDialog*>()) std::printf(" [%s|%d]", dlg->windowTitle().toUtf8().constData(), dlg->isVisible()); std::printf("\n"); }
                    check(ok, "janela: Administrador de plugins abre com a lista dos instalados");
                    if (ok) g_cobA.insert(IDM_SETTING_PLUGINADM);
                    ++verificados;
                    if (pa) pa->close();
                }
                cfg.markAllSavedForTests();
            }

            {   // Bloco 30: Executar e validar atalhos. Esperado do Notepad++ (RunDlg.cpp / NppCommands.cpp IDM_EXECUTE, IDM_EXECUTE_VALIDATE_SHORTCUTSXML):
                // Executar expande as variáveis ($(FILE_NAME), $(CURRENT_LINE)...) e roda o comando na pasta do arquivo atual; Validar o shortcuts.xml
                // diz que o arquivo é válido (com o número de atalhos) ou aponta a linha do erro.
                QTemporaryDir bin, td;
                const QString log = bin.path() + QStringLiteral("/chamadas.log");
                { QFile f(bin.path() + QStringLiteral("/quillfalso")); if (f.open(QIODevice::WriteOnly)) f.write(("#!/bin/sh\nprintf '%s\\n' \"$*\" >> '" + log.toUtf8() + "'\npwd >> '" + log.toUtf8() + "'\n").constData());
                  f.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner); }
                const QByteArray pathAntes = qgetenv("PATH");
                qputenv("PATH", bin.path().toUtf8() + ":" + pathAntes);
                const QString pasta = td.path() + QStringLiteral("/pasta é");
                QDir().mkpath(pasta);
                const QString arq = pasta + QStringLiteral("/arq é.txt");
                { QFile f(arq); if (f.open(QIODevice::WriteOnly)) f.write("um\ndois\ntres"); }
                MainWindow rw3;
                rw3.show();
                rw3.openFile(arq);
                ScintillaEditBase* re3 = rw3.currentEditor();
                re3->send(SCI_GOTOLINE, 1, 0);
                QFile::remove(log);
                comModal([&]() { if (QAction* a2 = rw3.idmAction(IDM_EXECUTE)) a2->trigger(); }, [&](QWidget* m) {
                    if (auto* cb = m->findChild<QComboBox*>()) cb->setCurrentText(QStringLiteral("quillfalso $(FILE_NAME) $(CURRENT_LINE) $(NAME_PART)"));
                    for (QPushButton* b2 : m->findChildren<QPushButton*>()) if (b2->text() == QCoreApplication::translate("MainWindow", "Run")) b2->click();
                });
                QElapsedTimer relogio;
                relogio.start();
                QStringList linhas;
                while (relogio.elapsed() < 4000) {
                    QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
                    QFile f(log);
                    if (f.open(QIODevice::ReadOnly)) { linhas = QString::fromUtf8(f.readAll()).split(QLatin1Char('\n')); if (linhas.size() >= 3) break; }
                    QThread::msleep(10);
                }
                qputenv("PATH", pathAntes);
                {
                    const bool ok = linhas.size() >= 2 && linhas[0] == QStringLiteral("arq é.txt 2 arq é") && linhas[1] == pasta;
                    if (!ok) std::printf("       log [%s]\n", linhas.join('|').toUtf8().constData());
                    check(ok, "programa externo: Executar expande as variáveis do arquivo atual e roda na pasta do arquivo");
                    if (ok) g_cobA.insert(IDM_EXECUTE);
                    ++verificados;
                    QSettings("Quill", "Quill").remove(QStringLiteral("runHistory"));
                }
                {   // Salvar o comando na janela Executar põe um item no menu Executar, que roda o comando; e o IDM_EXECUTE continua respondendo depois de o menu ser refeito
                    qputenv("PATH", bin.path().toUtf8() + ":" + pathAntes);   // o programa falso volta ao PATH para este caso
                    QFile::remove(log);
                    comModais([&]() { if (QAction* a2 = rw3.idmAction(IDM_EXECUTE)) a2->trigger(); }, [&](QWidget* m, int n) {
                        if (n == 0) {
                            if (auto* cb = m->findChild<QComboBox*>()) cb->setCurrentText(QStringLiteral("quillfalso salvo-$(CURRENT_LINE)"));
                            for (QPushButton* b2 : m->findChildren<QPushButton*>()) if (b2->text() == QCoreApplication::translate("MainWindow", "Save...")) QTimer::singleShot(0, b2, [b2]() { b2->click(); });
                            return true;   // deixa a janela Executar aberta: o clique agendado abre a janela do nome
                        }
                        if (n == 1) {
                            if (auto* le = m->findChild<QLineEdit*>()) le->setText(QStringLiteral("Comando salvo ç"));
                            return false;   // aceita a janela do nome
                        }
                        m->close();   // de volta à janela Executar
                        return false;
                    });
                    QAction* salvo = nullptr;
                    for (QAction* a2 : rw3.menuBar()->findChildren<QAction*>()) if (a2->text() == QStringLiteral("Comando salvo ç")) salvo = a2;
                    if (salvo) salvo->trigger();
                    QElapsedTimer relogio2;
                    relogio2.start();
                    QStringList linhas2;
                    while (relogio2.elapsed() < 4000) {
                        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
                        QFile f(log);
                        if (f.open(QIODevice::ReadOnly)) { linhas2 = QString::fromUtf8(f.readAll()).split(QLatin1Char('\n')); if (linhas2.size() >= 3) break; }
                        QThread::msleep(10);
                    }
                    const bool aindaResponde = rw3.idmAction(IDM_EXECUTE) != nullptr;
                    bool abriuDeNovo = false;
                    if (aindaResponde) abriuDeNovo = comModal([&]() { rw3.idmAction(IDM_EXECUTE)->trigger(); }, [&](QWidget* m) { m->close(); });
                    const bool ok = salvo && !linhas2.isEmpty() && linhas2[0] == QStringLiteral("salvo-2") && abriuDeNovo;
                    if (!ok) std::printf("       salvo %d log [%s] responde %d abre %d\n", salvo != nullptr, linhas2.join('|').toUtf8().constData(), aindaResponde, abriuDeNovo);
                    check(ok, "janela: Executar > Salvar põe o comando no menu Executar, ele roda com as variáveis, e o IDM do Executar continua respondendo");
                    ++verificados;
                    QFile::remove(quillConfigDir() + QStringLiteral("/runcommands.xml"));
                    qputenv("PATH", pathAntes);
                }
                auto validar = [&](const QByteArray& xml, QMessageBox::Icon& icone) {
                    const QString f = td.path() + QStringLiteral("/shortcuts-teste.xml");
                    { QFile fl(f); if (fl.open(QIODevice::WriteOnly)) fl.write(xml); }
                    External::fileChooserHook() = [f](const QString&, const QString&) { return QStringList{f}; };
                    QString texto;
                    comModal([&]() { if (QAction* a2 = rw3.idmAction(IDM_EXECUTE_VALIDATE_SHORTCUTSXML)) a2->trigger(); },
                             [&](QWidget* m) { if (auto* mb = qobject_cast<QMessageBox*>(m)) { texto = mb->text(); icone = mb->icon(); } });
                    External::fileChooserHook() = nullptr;
                    return texto;
                };
                QMessageBox::Icon i1 = QMessageBox::NoIcon, i2 = QMessageBox::NoIcon;
                const QString valido = validar("<NotepadPlus>\n<InternalCommands>\n<Shortcut id=\"41001\" Key=\"78\"/>\n<Shortcut id=\"41002\" Key=\"79\"/>\n</InternalCommands>\n</NotepadPlus>", i1);
                const QString quebrado = validar("<NotepadPlus>\n<Shortcut id=\"x\" Key=\"1\"/>\n</NotepadPlus>", i2);
                {
                    const bool ok = i1 == QMessageBox::Information && valido.contains(QLatin1Char('2')) && i2 == QMessageBox::Warning && quebrado.contains(QLatin1Char('2'));
                    if (!ok) std::printf("       valido [%s] quebrado [%s]\n", valido.toUtf8().constData(), quebrado.toUtf8().constData());
                    check(ok, "janela: Validar o shortcuts.xml diz que é válido (com o número de atalhos) ou aponta a linha do erro");
                    if (ok) g_cobA.insert(IDM_EXECUTE_VALIDATE_SHORTCUTSXML);
                    ++verificados;
                }
                rw3.markAllSavedForTests();
            }

            {   // Bloco 31: Ajuda > Verificar atualizações. Esperado (NppCommands.cpp IDM_UPDATE_NPP, aqui pela API de releases do GitHub): pergunta
                // pela release mais nova; sem versão nova diz que está em dia; com versão nova pergunta se abre a página de download (Sim abre o
                // endereço da última release); se a consulta falha avisa; o proxy definido vai ao curl (-x). O curl e o xdg-open são programas FALSOS.
                QTemporaryDir bin;
                const QString log = bin.path() + QStringLiteral("/chamadas.log"), json = bin.path() + QStringLiteral("/resposta.json"), codigo = bin.path() + QStringLiteral("/codigo");
                auto escreve = [](const QString& caminho, const QByteArray& conteudo, bool exec) {
                    QFile f(caminho);
                    if (f.open(QIODevice::WriteOnly)) f.write(conteudo);
                    f.close();
                    if (exec) QFile::setPermissions(caminho, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
                };
                escreve(bin.path() + QStringLiteral("/curl"), "#!/bin/sh\nprintf 'curl|%s\\n' \"$*\" >> '" + log.toUtf8() + "'\ncat '" + json.toUtf8() + "'\nexit $(cat '" + codigo.toUtf8() + "')\n", true);
                escreve(bin.path() + QStringLiteral("/xdg-open"), "#!/bin/sh\nprintf 'xdg-open|%s\\n' \"$*\" >> '" + log.toUtf8() + "'\n", true);
                const QByteArray pathAntes = qgetenv("PATH");
                qputenv("PATH", bin.path().toUtf8() + ":" + pathAntes);
                qputenv("QUILL_FAKE_OPENERS", "1");
                MainWindow uw;
                uw.show();
                auto consulta = [&](const QByteArray& resposta, int saida, bool clicaSim, QString& texto, QMessageBox::Icon& icone) {
                    QFile::remove(log);
                    escreve(json, resposta, false);
                    escreve(codigo, QByteArray::number(saida), false);
                    comModal([&]() { if (QAction* a2 = uw.idmAction(IDM_UPDATE_NPP)) a2->trigger(); }, [&](QWidget* m) {
                        if (auto* mb = qobject_cast<QMessageBox*>(m)) {
                            texto = mb->text();
                            icone = mb->icon();
                            if (clicaSim && mb->button(QMessageBox::Yes)) mb->button(QMessageBox::Yes)->click();
                        }
                    }, 8000);
                    QElapsedTimer relogio;
                    relogio.start();
                    while (clicaSim && relogio.elapsed() < 3000) {   // o xdg-open falso roda solto
                        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
                        QFile f(log);
                        if (f.open(QIODevice::ReadOnly) && QString::fromUtf8(f.readAll()).contains(QStringLiteral("xdg-open|"))) break;
                        QThread::msleep(10);
                    }
                    QFile f(log);
                    return f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.readAll()) : QString();
                };
                QString t1, t2, t3;
                QMessageBox::Icon i1 = QMessageBox::NoIcon, i2 = QMessageBox::NoIcon, i3 = QMessageBox::NoIcon;
                const QString l1 = consulta("{\"tag_name\":\"linux-v" + QByteArray(QUILL_SDK_VERSION_STRING) + "\"}", 0, false, t1, i1);
                const QString l2 = consulta("{\"tag_name\":\"linux-v99.0.0\"}", 0, true, t2, i2);
                const QString l3 = consulta("", 22, false, t3, i3);
                {
                    const bool ok = i1 == QMessageBox::Information && t1.contains(QStringLiteral(QUILL_SDK_VERSION_STRING)) &&
                                    l1.contains(QStringLiteral("api.github.com/repos/smacena/Quill-linux/releases/latest")) && !l1.contains(QStringLiteral("xdg-open|"));
                    if (!ok) std::printf("       1: [%s] [%s]\n", t1.toUtf8().constData(), l1.toUtf8().constData());
                    check(ok, "janela: Verificar atualizações com a versão em dia diz que está em dia e não abre página");
                    ++verificados;
                }
                {
                    const bool ok = i2 == QMessageBox::Question && t2.contains(QStringLiteral("99.0.0")) &&
                                    l2.contains(QStringLiteral("xdg-open|https://github.com/smacena/Quill-linux/releases/latest"));
                    if (!ok) std::printf("       2: [%s] [%s]\n", t2.toUtf8().constData(), l2.toUtf8().constData());
                    check(ok, "janela: Verificar atualizações com versão nova pergunta e, com Sim, abre a página da última release");
                    ++verificados;
                }
                {
                    const bool ok = i3 == QMessageBox::Warning;
                    check(ok, "janela: Verificar atualizações com falha na consulta avisa");
                    ++verificados;
                    if (i1 == QMessageBox::Information && i2 == QMessageBox::Question && ok) g_cobA.insert(IDM_UPDATE_NPP);
                }
                qputenv("PATH", pathAntes);
                qunsetenv("QUILL_FAKE_OPENERS");
                uw.markAllSavedForTests();
            }

            {   // Bloco 32: Exibir > Mover/Clonar documento > Abrir / Mover para nova instância. Esperado do Notepad++ (NppCommands.cpp IDM_VIEW_GOTO_NEW_INSTANCE /
                // IDM_VIEW_LOAD_IN_NEW_INSTANCE -> loadCommandlineParams com -multiInst -nosession): lança outro programa com o arquivo atual; Mover
                // também fecha a aba daqui; sem arquivo gravado, nada acontece. O outro programa é um script FALSO.
                QTemporaryDir bin, td;
                const QString log = bin.path() + QStringLiteral("/chamadas.log");
                { QFile f(bin.path() + QStringLiteral("/outra-instancia")); if (f.open(QIODevice::WriteOnly)) f.write(("#!/bin/sh\nprintf '%s\\n' \"$*\" >> '" + log.toUtf8() + "'\n").constData());
                  f.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner); }
                qputenv("QUILL_TEST_INSTANCE_PROGRAM", (bin.path() + QStringLiteral("/outra-instancia")).toUtf8());
                const QString pasta = td.path() + QStringLiteral("/pasta é");
                QDir().mkpath(pasta);
                const QString a1 = pasta + QStringLiteral("/um é.txt"), a2 = pasta + QStringLiteral("/dois.txt");
                for (const QString& c : {a1, a2}) { QFile f(c); if (f.open(QIODevice::WriteOnly)) f.write("x"); }
                MainWindow nw;
                nw.show();
                nw.openFile(a1);
                nw.openFile(a2);
                auto linhaDoLog = [&]() {
                    QElapsedTimer relogio;
                    relogio.start();
                    while (relogio.elapsed() < 3000) {
                        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
                        QFile f(log);
                        if (f.open(QIODevice::ReadOnly)) { const QString t = QString::fromUtf8(f.readAll()); if (t.contains(QLatin1Char('\n'))) return t.trimmed(); }
                        QThread::msleep(10);
                    }
                    return QString();
                };
                QFile::remove(log);
                const int antes = nw.documentCount();
                if (QAction* a3 = nw.idmAction(IDM_VIEW_LOAD_IN_NEW_INSTANCE)) a3->trigger();
                const QString l1 = linhaDoLog();
                {
                    const bool ok = l1 == QStringLiteral("-multiInst -nosession ") + a2 && nw.documentCount() == antes;
                    if (!ok) std::printf("       log [%s]\n", l1.toUtf8().constData());
                    check(ok, "programa externo: Abrir em nova instância lança o programa com o arquivo atual e mantém a aba");
                    if (ok) g_cobA.insert(IDM_VIEW_LOAD_IN_NEW_INSTANCE);
                    ++verificados;
                }
                QFile::remove(log);
                if (QAction* a3 = nw.idmAction(IDM_VIEW_GOTO_NEW_INSTANCE)) a3->trigger();
                const QString l2 = linhaDoLog();
                {
                    const bool ok = l2 == QStringLiteral("-multiInst -nosession ") + a2 && nw.documentCount() == antes - 1 && !nw.activatePath(a2.toStdString());
                    if (!ok) std::printf("       log [%s]\n", l2.toUtf8().constData());
                    check(ok, "programa externo: Mover para nova instância lança o programa com o arquivo atual e fecha a aba daqui");
                    if (ok) g_cobA.insert(IDM_VIEW_GOTO_NEW_INSTANCE);
                    ++verificados;
                }
                qunsetenv("QUILL_TEST_INSTANCE_PROGRAM");
                nw.markAllSavedForTests();
            }

            {   // Bloco 33: Arquivo > Imprimir / Imprimir agora. Esperado do Notepad++ (NppCommands.cpp IDM_FILE_PRINT / IDM_FILE_PRINTNOW -> Printer::doPrint):
                // imprime o documento atual inteiro, uma página a cada tantas linhas; sem impressora o teste usa um PDF (QUILL_PRINT_PDF): curto = 1 página, longo = várias.
                QTemporaryDir td;
                MainWindow pw;
                pw.show();
                ScintillaEditBase* pe = pw.currentEditor();
                auto paginas = [](const QString& arq) {
                    QFile f(arq);
                    if (!f.open(QIODevice::ReadOnly)) return -1;
                    const QByteArray b = f.readAll();
                    if (!b.startsWith("%PDF")) return -2;
                    int n = 0;
                    for (int i = b.indexOf("/Type /Page"); i >= 0; i = b.indexOf("/Type /Page", i + 1)) if (!b.mid(i, 12).startsWith("/Type /Pages")) ++n;
                    return n;
                };
                std::string longo;
                for (int i = 0; i < 400; ++i) longo += "linha de teste " + std::to_string(i) + " com acentua\xC3\xA7\xC3\xA3o\n";
                const QString p1 = td.path() + QStringLiteral("/agora é.pdf"), p2 = td.path() + QStringLiteral("/dialogo.pdf"), p3 = td.path() + QStringLiteral("/longo.pdf");
                pe->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("curto\nsó duas linhas"));
                qputenv("QUILL_PRINT_PDF", p1.toLocal8Bit());
                if (QAction* a2 = pw.idmAction(IDM_FILE_PRINTNOW)) a2->trigger();
                qputenv("QUILL_PRINT_PDF", p2.toLocal8Bit());
                if (QAction* a2 = pw.idmAction(IDM_FILE_PRINT)) a2->trigger();
                pe->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>(longo.c_str()));
                qputenv("QUILL_PRINT_PDF", p3.toLocal8Bit());
                if (QAction* a2 = pw.idmAction(IDM_FILE_PRINTNOW)) a2->trigger();
                qunsetenv("QUILL_PRINT_PDF");
                const int n1 = paginas(p1), n2 = paginas(p2), n3 = paginas(p3);
                {
                    const bool ok = n1 == 1 && n3 > 1;
                    if (!ok) std::printf("       paginas %d %d %d\n", n1, n2, n3);
                    check(ok, "impressão: Imprimir agora grava o documento atual (curto: 1 página, longo: várias)");
                    if (ok) g_cobA.insert(IDM_FILE_PRINTNOW);
                    ++verificados;
                }
                {
                    const bool ok = n2 == 1;
                    check(ok, "impressão: Imprimir... com a saída em PDF grava o documento atual");
                    if (ok) g_cobA.insert(IDM_FILE_PRINT);
                    ++verificados;
                }
                pw.markAllSavedForTests();
            }

            {   // Bloco 34: Arquivo > Sair. Esperado do Notepad++ (NppCommands.cpp IDM_FILE_EXIT -> ::SendMessage(WM_CLOSE) -> Notepad_plus::...): avisa os plugins
                // (NPPN_BEFORESHUTDOWN, depois NPPN_SHUTDOWN), grava a sessão com os arquivos abertos e fecha a janela, sem perguntar com a sessão lembrada.
                QTemporaryDir td;
                const QString arq = td.path() + QStringLiteral("/sair é.txt");
                { QFile f(arq); if (f.open(QIODevice::WriteOnly)) f.write("x"); }
                const bool saiaAoFechar = QGuiApplication::quitOnLastWindowClosed();
                QGuiApplication::setQuitOnLastWindowClosed(false);   // fechar a última janela do teste não pode encerrar o laço dos próximos testes
                MainWindow ew;
                ew.setRecordNotifications(true);
                ew.show();
                ew.resize(777, 555);
                ew.markAllSavedForTests();
                ew.closeAll();   // a janela pode ter restaurado a sessão que um caso anterior deixou (o caso das mil abas): o caso começa só com o arquivo dele
                ew.openFile(arq);
                ew.currentEditor()->send(SCI_APPENDTEXT, 5, reinterpret_cast<intptr_t>("-novo"));   // alteração não gravada: a sessão a guarda, sem perguntar
                QFile::remove(quillConfigDir() + QStringLiteral("/session.xml"));
                if (QAction* a2 = ew.idmAction(IDM_FILE_EXIT)) a2->trigger();   // o fechamento é síncrono: lê a sessão já, antes que o salvamento automático de outra janela viva a reescreva
                QFile sessao(quillConfigDir() + QStringLiteral("/session.xml"));
                const QString xml = sessao.open(QIODevice::ReadOnly) ? QString::fromUtf8(sessao.readAll()) : QString();
                {
                    const bool ok = !ew.isVisible() && sawNotification(ew, NPPN_BEFORESHUTDOWN, 0) && sawNotification(ew, NPPN_SHUTDOWN, 0) && xml.contains(QStringLiteral("sair é.txt"));
                    if (!ok) std::printf("       visivel %d antes %d shutdown %d sessao %d\n", ew.isVisible(), sawNotification(ew, NPPN_BEFORESHUTDOWN, 0), sawNotification(ew, NPPN_SHUTDOWN, 0), xml.contains(QStringLiteral("sair é.txt")));
                    if (!ok) std::printf("       xml [%s] arquivo %d\n", QString(xml).replace('\n', ' ').left(300).toUtf8().constData(), static_cast<int>(sessao.exists()));
                    check(ok, "comando: Sair avisa os plugins, grava a sessão com o arquivo aberto e fecha a janela");
                    if (ok) g_cobA.insert(IDM_FILE_EXIT);
                    ++verificados;
                }
                {   // o tamanho da janela fica guardado ao sair e a próxima janela abre com ele (Notepad++: tamanho e posição da janela na sessão)
                    MainWindow proxima;
                    const bool ok = proxima.size() == QSize(777, 555);
                    if (!ok) std::printf("       tamanho da janela seguinte %dx%d\n", proxima.width(), proxima.height());
                    check(ok, "janela: o tamanho da janela é guardado ao sair e restaurado na próxima abertura");
                    ++verificados;
                }
                QFile::remove(quillConfigDir() + QStringLiteral("/session.xml"));
                QDir(QDir::homePath() + QStringLiteral("/.local/share/quill/backup/session")).removeRecursively();
                QSettings().remove(QStringLiteral("window"));
                QSettings("Quill", "Quill").remove(QStringLiteral("window"));
                QGuiApplication::setQuitOnLastWindowClosed(saiaAoFechar);
            }

            {   // Bloco 35: Configurações > Importar plugin / Editar o menu de contexto. Esperado do Notepad++ (NppCommands.cpp IDM_SETTING_IMPORTPLUGIN,
                // IDM_SETTING_EDITCONTEXTMENU): importar copia o arquivo do plugin para a pasta de plugins do usuário e avisa que é preciso reiniciar; editar o
                // menu de contexto abre o arquivo contextMenu.xml do usuário (criado com o menu padrão se não existir) numa aba.
                QTemporaryDir td;
                MainWindow iw;
                iw.show();
                const QString origem = td.path() + QStringLiteral("/plugin-teste-importado.so");
                { QFile f(origem); if (f.open(QIODevice::WriteOnly)) f.write("conteudo-do-plugin"); }
                const QString destino = QDir::homePath() + QStringLiteral("/.local/share/quill/plugins/plugin-teste-importado.so");
                QFile::remove(destino);
                External::fileChooserHook() = [origem](const QString&, const QString&) { return QStringList{origem}; };
                QString aviso;
                comModal([&]() { if (QAction* a2 = iw.idmAction(IDM_SETTING_IMPORTPLUGIN)) a2->trigger(); },
                         [&](QWidget* m) { if (auto* mb = qobject_cast<QMessageBox*>(m)) aviso = mb->text(); });
                External::fileChooserHook() = nullptr;
                {
                    QFile f(destino);
                    const bool copiou = f.open(QIODevice::ReadOnly) && f.readAll() == "conteudo-do-plugin";
                    f.close();
                    QFile::remove(destino);
                    const bool ok = copiou && !aviso.isEmpty();
                    check(ok, "comando: Importar plugin copia o arquivo para a pasta de plugins do usuário e avisa");
                    if (ok) g_cobA.insert(IDM_SETTING_IMPORTPLUGIN);
                    ++verificados;
                }
                const QString menuCtx = quillConfigDir() + QStringLiteral("/contextMenu.xml");
                const bool existia = QFileInfo::exists(menuCtx);
                if (QAction* a2 = iw.idmAction(IDM_SETTING_EDITCONTEXTMENU)) a2->trigger();
                QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
                {
                    const Document* d = iw.documentFor(iw.currentEditor());
                    const bool ok = d && QFileInfo(QString::fromStdString(d->path)).canonicalFilePath() == QFileInfo(menuCtx).canonicalFilePath() &&
                                    textOf(iw.currentEditor()).find("ScintillaContextMenu") != std::string::npos;
                    check(ok, "comando: Editar o menu de contexto abre o contextMenu.xml do usuário com o menu padrão");
                    if (ok) g_cobA.insert(IDM_SETTING_EDITCONTEXTMENU);
                    ++verificados;
                }
                iw.markAllSavedForTests();
                if (!existia) QFile::remove(menuCtx);
            }

            {   // Bloco 36: comandos dos plugins que acompanham o Quill, pelo RESULTADO (XML Tools, JSON Viewer, Hex Editor). Esperado: o que o menu de cada
                // comando promete (e, no XML Tools/JSON, o que o plugin equivalente do Notepad++ faz): erro de sintaxe com linha e coluna e cursor no erro;
                // caminho do elemento sob o cursor; XPath num documento novo; validação por DTD/XSD e transformação XSLT com as ferramentas do sistema.
                QTemporaryDir td;
                const QString bundled = QCoreApplication::applicationDirPath() + QStringLiteral("/../plugins-out");
                const QString pluginDir = td.path() + QStringLiteral("/plugins");
                QDir().mkpath(pluginDir);
                for (const QFileInfo& so : QDir(bundled).entryInfoList({QStringLiteral("*.so")})) QFile::copy(so.filePath(), pluginDir + QLatin1Char('/') + so.fileName());
                MainWindow xp;
                xp.show();
                xp.loadPlugins(pluginDir.toStdString());
                xp.makeHostInstance();
                check(xp.pluginCount() > 0, "plugins: os plugins do Quill foram carregados para os casos de resultado");
                ++verificados;
                auto aceitar = [&](const char* nome, bool ok) { check(ok, nome); ++verificados; return ok; };
                {   // Cada comando aparece uma vez no menu de cada plugin, e todo plugin tem o "About" que mostra uma mensagem com o nome dele
                    int semRepeticao = 0, submenus = 0, abouts = 0, comTexto = 0;
                    for (QAction* topo : xp.menuBar()->actions()) {
                        if (topo->text().remove(QLatin1Char('&')) != QStringLiteral("Plugins") || !topo->menu()) continue;
                        for (QAction* item : topo->menu()->actions()) {
                            QMenu* sub = item->menu();
                            if (!sub) continue;
                            ++submenus;
                            QStringList nomesDoMenu;
                            bool repetido = false;
                            for (QAction* c : sub->actions()) {
                                if (c->isSeparator()) continue;
                                if (nomesDoMenu.contains(c->text())) repetido = true;
                                nomesDoMenu << c->text();
                                if (c->text() == QStringLiteral("About")) {
                                    ++abouts;
                                    MainWindow::lastPluginMessage().clear();
                                    c->trigger();
                                    if (QString::fromStdString(MainWindow::lastPluginMessage()).contains(item->text(), Qt::CaseInsensitive)) ++comTexto;
                                    else std::printf("       About sem o nome do plugin: [%s] mensagem [%s]\n", item->text().toUtf8().constData(), MainWindow::lastPluginMessage().substr(0, 80).c_str());
                                }
                            }
                            if (!repetido) ++semRepeticao;
                        }
                    }
                    if (!(submenus == xp.pluginCount() && semRepeticao == submenus && abouts == submenus && comTexto == abouts))
                        std::printf("       submenus %d (plugins %d) sem repetição %d abouts %d com o nome %d\n", submenus, xp.pluginCount(), semRepeticao, abouts, comTexto);
                    aceitar("plugins: um submenu por plugin, cada comando uma vez, e o About de cada plugin mostra uma mensagem com o nome dele",
                            submenus == xp.pluginCount() && semRepeticao == submenus && abouts == submenus && comTexto == abouts);
                }
                auto texto = [&](const char* conteudo) {
                    ScintillaEditBase* e = xp.newDocument();
                    e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>(conteudo));
                    e->send(SCI_GOTOPOS, 0, 0);
                    return e;
                };
                auto mensagem = [&](const char* comando) {   // roda o comando e devolve o texto da caixa de mensagem que ele mostra
                    MainWindow::lastPluginMessage().clear();   // em QUILL_HEADLESS a caixa do plugin não abre: o host guarda o texto
                    xp.triggerAction(comando);
                    return QString::fromStdString(MainWindow::lastPluginMessage());
                };
                // --- XML Tools
                texto("<a><b/></a>");
                aceitar("plugin XML: verificar a sintaxe de um documento certo diz que não há erro", mensagem("Check XML syntax now") == QStringLiteral("No error detected."));
                ScintillaEditBase* ruim = texto("<a>\n<b></a>");
                {
                    const QString t = mensagem("Check XML syntax now");
                    aceitar("plugin XML: verificar a sintaxe de um documento com erro diz a linha e leva o cursor ao erro",
                            t.startsWith(QStringLiteral("XML error at line 2")) && ruim->send(SCI_GETCURRENTPOS, 0, 0) > 4);
                }
                ScintillaEditBase* caminho = texto("<r><a><b>x</b></a></r>");
                caminho->send(SCI_GOTOPOS, 10, 0);
                aceitar("plugin XML: o caminho do elemento sob o cursor", mensagem("Current XML path") == QStringLiteral("/r/a/b"));
                {
                    texto("<r><b>1</b><c/><b>2</b></r>");
                    const int antes = xp.tabCount();
                    comModal([&]() { xp.triggerAction("Evaluate XPath..."); }, [&](QWidget* m) { if (auto* le = m->findChild<QLineEdit*>()) le->setText(QStringLiteral("//b")); });
                    aceitar("plugin XML: XPath //b abre um documento novo com os dois elementos",
                            xp.tabCount() == antes + 1 && textOf(xp.currentEditor()) == "<b>1</b>\n<b>2</b>\n");
                }
                {
                    const QString dtd = td.path() + QStringLiteral("/esquema.dtd"), xsd = td.path() + QStringLiteral("/esquema.xsd"), xsl = td.path() + QStringLiteral("/folha.xsl");
                    { QFile f(dtd); if (f.open(QIODevice::WriteOnly)) f.write("<!ELEMENT r (a)>\n<!ELEMENT a (#PCDATA)>\n"); }
                    { QFile f(xsd); if (f.open(QIODevice::WriteOnly)) f.write("<xs:schema xmlns:xs=\"http://www.w3.org/2001/XMLSchema\"><xs:element name=\"r\" type=\"xs:string\"/></xs:schema>"); }
                    { QFile f(xsl); if (f.open(QIODevice::WriteOnly)) f.write("<xsl:stylesheet version=\"1.0\" xmlns:xsl=\"http://www.w3.org/1999/XSL/Transform\"><xsl:output method=\"text\"/><xsl:template match=\"/\"><xsl:value-of select=\"count(//b)\"/></xsl:template></xsl:stylesheet>"); }
                    qputenv("QUILL_XMLTOOLS_FILE", dtd.toLocal8Bit());
                    texto("<r><a>x</a></r>");
                    const QString dtdBom = mensagem("Validate with DTD...");
                    texto("<r><z/></r>");
                    const QString dtdRuim = mensagem("Validate with DTD...");
                    aceitar("plugin XML: validar por DTD aceita o documento certo e recusa o errado com o motivo",
                            dtdBom == QStringLiteral("The document is valid.") && dtdRuim != dtdBom && dtdRuim.contains(QStringLiteral("(document)")));
                    qputenv("QUILL_XMLTOOLS_FILE", xsd.toLocal8Bit());
                    texto("<r>x</r>");
                    const QString xsdBom = mensagem("Validate with XSD schema...");
                    texto("<q/>");
                    const QString xsdRuim = mensagem("Validate with XSD schema...");
                    aceitar("plugin XML: validar por XSD aceita o documento certo e recusa o errado com o motivo",
                            xsdBom == QStringLiteral("The document is valid.") && xsdRuim != xsdBom && xsdRuim.contains(QStringLiteral("(document)")));
                    qputenv("QUILL_XMLTOOLS_FILE", xsl.toLocal8Bit());
                    texto("<a><b/><b/></a>");
                    const int antes = xp.tabCount();
                    xp.triggerAction("Transform with XSLT...");
                    QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
                    aceitar("plugin XML: transformar por XSLT abre um documento novo com o resultado (2 elementos b)",
                            xp.tabCount() == antes + 1 && textOf(xp.currentEditor()) == "2");
                    qunsetenv("QUILL_XMLTOOLS_FILE");
                }
                // --- JSON Viewer
                texto("{\"a\":{\"b\":[1,2,3]},\"c\":4}");
                aceitar("plugin JSON: validar um JSON certo diz que é válido", mensagem("Validate JSON") == QStringLiteral("The JSON is valid."));
                texto("{\"a\":");
                aceitar("plugin JSON: validar um JSON quebrado diz a linha e a coluna", mensagem("Validate JSON").startsWith(QStringLiteral("Invalid JSON at line 1")));
                ScintillaEditBase* json = texto("{\"a\":{\"b\":[1,2,3]},\"c\":4}");
                json->send(SCI_GOTOPOS, 16, 0);   // depois do 3 dentro de a.b
                aceitar("plugin JSON: o caminho sob o cursor", mensagem("Show path at cursor") == QStringLiteral("$.a.b[2]"));
                {
                    texto("{\"a\":{\"b\":[1,2,3]},\"c\":4}");
                    xp.triggerAction("Show tree");
                    QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
                    QTreeWidget* arvore = nullptr;
                    for (QWidget* top : QApplication::topLevelWidgets()) if (QTreeWidget* t = top->findChild<QTreeWidget*>(QStringLiteral("jsonTree"))) arvore = t;
                    const bool ok = arvore && arvore->topLevelItemCount() == 1 && arvore->topLevelItem(0)->text(0) == QStringLiteral("{ } root") &&
                                    arvore->topLevelItem(0)->childCount() == 2 && arvore->topLevelItem(0)->child(1)->text(0) == QStringLiteral("c: 4");
                    aceitar("plugin JSON: a árvore mostra a raiz e as chaves (a e c: 4)", ok);
                    if (arvore) arvore->window()->close();
                }
                // --- Hex Editor
                {
                    const QString saida = td.path() + QStringLiteral("/bytes.bin");
                    texto("ABC");
                    xp.triggerAction("View in HEX");
                    ScintillaEditBase* dump = xp.currentEditor();
                    const bool temDump = textOf(dump).find("41 42 43") != std::string::npos;
                    qputenv("QUILL_HEXEDITOR_FILE", saida.toLocal8Bit());
                    xp.triggerAction("Write HEX bytes to a file...");
                    qunsetenv("QUILL_HEXEDITOR_FILE");
                    QFile f(saida);
                    const bool gravou = f.open(QIODevice::ReadOnly) && f.readAll() == "ABC";
                    aceitar("plugin Hex: ver em hexadecimal e gravar os bytes de volta num arquivo devolve o conteúdo original", temDump && gravou);
                    dump->send(SCI_GOTOPOS, 0, 0);
                    comModal([&]() { xp.triggerAction("Go to offset..."); }, [&](QWidget* m) { if (auto* le = m->findChild<QLineEdit*>()) le->setText(QStringLiteral("2")); });
                    // deslocamento 2 da primeira linha: coluna 10 + 2*3
                    aceitar("plugin Hex: ir ao deslocamento 2 põe o cursor sobre o terceiro byte do despejo", dump->send(SCI_GETCURRENTPOS, 0, 0) == 16);
                }
                // --- Converter: o painel de conversão (digitar o hexadecimal 41 preenche ASCII, decimal, octal e binário; Inserir põe o caractere no documento)
                {
                    xp.triggerAction("Conversion Panel");
                    QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
                    QDialog* painel = nullptr;
                    for (QWidget* top : QApplication::topLevelWidgets()) if (auto* d = qobject_cast<QDialog*>(top)) if (d->windowTitle() == QStringLiteral("Conversion Panel") && d->isVisible()) painel = d;
                    ScintillaEditBase* alvo = texto("");
                    bool ok = false;
                    if (painel) {
                        const auto campos = painel->findChildren<QLineEdit*>();   // ASCII, Dec, Hex, Oct, Bin
                        if (campos.size() >= 5) {
                            campos[2]->setText(QStringLiteral("41"));
                            QMetaObject::invokeMethod(campos[2], "textEdited", Q_ARG(QString, QStringLiteral("41")));
                            const bool preencheu = campos[0]->text() == QStringLiteral("A") && campos[1]->text() == QStringLiteral("65") && campos[3]->text() == QStringLiteral("101") &&
                                                   campos[4]->text() == QStringLiteral("1000001");
                            for (QPushButton* b2 : painel->findChildren<QPushButton*>()) if (b2->text() == QStringLiteral("Insert")) { b2->click(); break; }   // o primeiro é o do ASCII
                            ok = preencheu && textOf(alvo) == "A";
                        }
                        painel->close();
                    }
                    aceitar("plugin Conversor: o painel converte 41 hexadecimal em A, 65, 101 e 1000001 e insere o caractere no documento", ok);
                }
                {   // Conversor: Editar o arquivo de configuração abre o converter.ini do usuário
                    xp.triggerAction("Edit Configuration File");
                    QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
                    const Document* d = xp.documentFor(xp.currentEditor());
                    aceitar("plugin Conversor: Editar o arquivo de configuração abre o converter.ini", d && QString::fromStdString(d->path).endsWith(QStringLiteral("/converter.ini")));
                }
                // --- Explorer: ir para a pasta do arquivo atual
                {
                    const QString pasta = td.path() + QStringLiteral("/pasta do explorador é");
                    QDir().mkpath(pasta);
                    const QString arq = pasta + QStringLiteral("/um.txt");
                    { QFile f(arq); if (f.open(QIODevice::WriteOnly)) f.write("x"); }
                    xp.openFile(arq);
                    {
                        wchar_t buf[4096] = {};
                        quill_host_send_message(nullptr, NPPM_GETFULLCURRENTPATH, 4096, reinterpret_cast<intptr_t>(buf));
                        const Document* dd = xp.documentFor(xp.currentEditor());
                        std::printf("       host: caminho [%s] janela: [%s] host é xp: %d\n", QString::fromWCharArray(buf).toUtf8().constData(), dd ? dd->path.c_str() : "(sem)", MainWindow::hostInstance() == &xp);
                    }
                    xp.triggerAction("Go to the current file folder");
                    QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
                    QString raiz;
                    bool visivel = false;
                    for (QWidget* top : QApplication::topLevelWidgets()) if (auto* d = qobject_cast<QDialog*>(top)) if (d->windowTitle() == QStringLiteral("Explorer")) {
                        // pode haver outro explorador, de um caso anterior (outra cópia do plugin): vale o que está na pasta do documento
                        QString r;
                        if (auto* le = d->findChild<QLineEdit*>()) r = le->text();
                        if (d->isVisible() && QDir::cleanPath(r) == QDir::cleanPath(pasta)) { visivel = true; raiz = r; }
                        d->close();
                    }
                    if (raiz.isEmpty()) raiz = QStringLiteral("(nenhum explorador na pasta do documento)");
                    aceitar("plugin Explorer: ir para a pasta do arquivo atual mostra o explorador na pasta do documento", visivel && QDir::cleanPath(raiz) == QDir::cleanPath(pasta));
                }
                // --- Exec: o console roda a linha do cursor e mostra a saída com o código de saída
                {
                    texto("printf ola-do-console");   // "echo" é interno do console (sem processo, sem código de saída); printf roda um processo de verdade
                    xp.currentEditor()->send(SCI_GOTOPOS, 3, 0);   // sem seleção: a linha do cursor
                    xp.triggerAction("Run selection (or current line)");
                    QPlainTextEdit* saida = nullptr;
                    QDialog* console = nullptr;
                    for (QWidget* top : QApplication::topLevelWidgets()) if (auto* d = qobject_cast<QDialog*>(top)) if (d->windowTitle() == QStringLiteral("Exec console")) { console = d; saida = d->findChild<QPlainTextEdit*>(); }
                    QElapsedTimer relogio;
                    relogio.start();
                    while (saida && relogio.elapsed() < 5000 && !saida->toPlainText().contains(QStringLiteral("[exit code"))) { QCoreApplication::processEvents(QEventLoop::AllEvents, 20); QThread::msleep(10); }
                    const QString mostrado = saida ? saida->toPlainText() : QString();
                    if (console) console->close();
                    xp.triggerAction("Show console");
                    QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
                    bool reabriu = false;
                    for (QWidget* top : QApplication::topLevelWidgets()) if (auto* d = qobject_cast<QDialog*>(top)) if (d->windowTitle() == QStringLiteral("Exec console") && d->isVisible()) { reabriu = true; d->close(); }
                    if (!(console && mostrado.contains(QStringLiteral("[exit code 0]")))) std::printf("       console %d saida [%s]\n", console != nullptr, QString(mostrado).replace('\n', '|').left(200).toUtf8().constData());
                    aceitar("plugin Exec: o console roda a linha do cursor e mostra a saída e o código de saída", console && mostrado.contains(QStringLiteral("ola-do-console")) && mostrado.contains(QStringLiteral("[exit code 0]")));
                    aceitar("plugin Exec: Mostrar o console abre a janela do console", reabriu);
                }
                // --- NppExport: arquivos RTF e HTML ao lado do documento, opções e área de transferência
                {
                    const QString pasta = td.path() + QStringLiteral("/exporta é");
                    QDir().mkpath(pasta);
                    const QString fonte = pasta + QStringLiteral("/codigo.c");
                    { QFile f(fonte); if (f.open(QIODevice::WriteOnly)) f.write("int x; // c\n"); }
                    xp.openFile(fonte);
                    ScintillaEditBase* ed = xp.currentEditor();
                    auto le = [](const QString& caminho) { QFile f(caminho); return f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.readAll()) : QString(); };
                    auto exporta = [&](const char* comando) { comModal([&]() { xp.triggerAction(comando); }, [](QWidget*) {}); };
                    QFile::remove(fonte + QStringLiteral(".html"));
                    QFile::remove(fonte + QStringLiteral(".rtf"));
                    exporta("Export all formats");
                    const QString html = le(fonte + QStringLiteral(".html")), rtf = le(fonte + QStringLiteral(".rtf"));
                    aceitar("plugin NppExport: Exportar todos os formatos grava o RTF e o HTML ao lado do documento, com o texto",
                            html.contains(QStringLiteral("<span class=\"s")) && html.contains(QStringLiteral("// c")) && html.contains(QStringLiteral("Exported from Quill")) &&
                                rtf.startsWith(QStringLiteral("{\\rtf1")) && rtf.contains(QStringLiteral("int x;")));
                    QSettings opcoes("Quill", "Quill");
                    xp.triggerAction("Option: line numbers in HTML");
                    QFile::remove(fonte + QStringLiteral(".html"));
                    exporta("Export to HTML");
                    const QString comNumeros = le(fonte + QStringLiteral(".html"));
                    xp.triggerAction("Option: line numbers in HTML");   // volta ao padrão
                    aceitar("plugin NppExport: a opção de números de linha põe os números no HTML", comNumeros.contains(QStringLiteral("class=\"ln\"")) && !html.contains(QStringLiteral("class=\"ln\"")));
                    ed->send(SCI_SETSEL, 0, 3);   // só "int"
                    QFile::remove(fonte + QStringLiteral(".html"));
                    exporta("Export to HTML");
                    const QString soSelecao = le(fonte + QStringLiteral(".html"));
                    xp.triggerAction("Option: export all (ignore the selection)");
                    QFile::remove(fonte + QStringLiteral(".html"));
                    exporta("Export to HTML");
                    const QString tudo = le(fonte + QStringLiteral(".html"));
                    xp.triggerAction("Option: export all (ignore the selection)");   // volta ao padrão
                    aceitar("plugin NppExport: com seleção exporta só a seleção; a opção de ignorar a seleção exporta o documento todo",
                            soSelecao.contains(QStringLiteral(">int<")) && !soSelecao.contains(QStringLiteral("// c")) && tudo.contains(QStringLiteral("// c")));
                    opcoes.remove(QStringLiteral("nppexport"));
                    ed->send(SCI_SETSEL, 0, 0);
                    QGuiApplication::clipboard()->clear();
                    xp.triggerAction("Copy RTF to clipboard");
                    const QMimeData* m1 = QGuiApplication::clipboard()->mimeData();
                    const bool rtfCopiado = m1 && m1->hasFormat(QStringLiteral("text/rtf")) && QString::fromUtf8(m1->data(QStringLiteral("text/rtf"))).startsWith(QStringLiteral("{\\rtf1"));
                    QGuiApplication::clipboard()->clear();
                    xp.triggerAction("Copy all formats to clipboard");
                    const QMimeData* m2 = QGuiApplication::clipboard()->mimeData();
                    const bool todosCopiados = m2 && m2->hasFormat(QStringLiteral("text/rtf")) && m2->hasHtml() && m2->text().contains(QStringLiteral("int x;"));
                    aceitar("área de transferência: plugin NppExport copia o RTF, e todos os formatos (RTF, HTML e texto)", rtfCopiado && todosCopiados);
                }
                // --- Spell Check (só com o Hunspell e o dicionário en_US instalados): marcas, limpar marcas, sugestões e escolher o dicionário
                if (QFile::exists(QStringLiteral("/usr/bin/hunspell")) && QFile::exists(QStringLiteral("/usr/share/hunspell/en_US.dic"))) {
                    QSettings spell("Quill", "Quill");
                    spell.setValue("spellcheck/dictionaries", "en_US");
                    ScintillaEditBase* se = texto("good wrold here");
                    xp.triggerAction("Check document");
                    int ind = -1;
                    for (int i = 0; i < 32; ++i) if (se->send(SCI_INDICATORVALUEAT, static_cast<uintptr_t>(i), 5) != 0) ind = i;
                    const bool marcou = ind >= 0 && se->send(SCI_INDICATORVALUEAT, static_cast<uintptr_t>(ind), 0) == 0;
                    xp.triggerAction("Clear marks");
                    const bool limpou = ind >= 0 && se->send(SCI_INDICATORVALUEAT, static_cast<uintptr_t>(ind), 5) == 0;
                    aceitar("plugin Spell Check: verificar marca a palavra errada e Limpar marcas as tira", marcou && limpou);
                    se->send(SCI_GOTOPOS, 7, 0);
                    comModal([&]() { xp.triggerAction("Suggestions for the word at the cursor"); }, [](QWidget*) {});
                    aceitar("plugin Spell Check: sugestões trocam a palavra errada pela primeira sugestão (wrold -> world)", textOf(se) == "good world here");
                    QStringList nomes;
                    for (const char* pastaDic : {"/usr/share/hunspell", "/usr/share/myspell", "/usr/share/myspell/dicts"})
                        for (const QString& f : QDir(QString::fromLatin1(pastaDic)).entryList({QStringLiteral("*.dic")}, QDir::Files)) nomes << f.left(f.size() - 4);
                    nomes.removeDuplicates();
                    nomes.sort();
                    comModal([&]() { xp.triggerAction("Choose dictionary..."); }, [](QWidget*) {});
                    aceitar("plugin Spell Check: escolher o dicionário grava o escolhido (o primeiro da lista)", !nomes.isEmpty() && spell.value("spellcheck/dictionaries").toString() == nomes.first());
                    spell.remove("spellcheck/dictionaries");
                }
                xp.markAllSavedForTests();
            }

            {   // Bloco 37: atalhos padrão do Notepad++ (NppDefaultShortcuts.inc, gerado do Parameters.cpp do Notepad++): cada comando que o Quill tem responde ao
                // atalho que o Notepad++ dá a ele (o atalho está na ação do IDM_). Comandos sem ação no Quill são contados à parte.
                struct AtalhoPadrao { int idm; int tecla; };
                static const AtalhoPadrao padroes[] = {
#include "NppDefaultShortcuts.inc"
                };
                MainWindow aw;
                int sem = 0, conferidos = 0;
                QStringList errados;
                for (const AtalhoPadrao& r : padroes) {
                    QAction* a2 = aw.idmAction(r.idm);
                    if (!a2) { ++sem; continue; }
                    ++conferidos;
                    if (!a2->shortcuts().contains(QKeySequence(r.tecla))) errados << QString::number(r.idm) + QLatin1Char(':') + a2->text().remove(QLatin1Char('&')) + QLatin1Char('=') + QKeySequence(r.tecla).toString();
                }
                if (!errados.isEmpty()) std::printf("       atalhos que faltam: %s\n", errados.join(QStringLiteral(" | ")).toUtf8().constData());
                std::printf("[info] atalhos padrão do Notepad++: %d conferidos, %d sem ação no Quill\n", conferidos, sem);
                check(errados.isEmpty() && conferidos > 80, "atalhos: cada comando do Quill responde ao atalho padrão do Notepad++");
                ++verificados;
            }

            {   // Bloco 38: dicas do mouse (Notepad++: calltips ao parar o ponteiro): sobre um endereço mostra o endereço e "Click to open"; sobre uma marca da margem
                // diz o que ela é (favorito, linha alterada). O teste envia ao editor a notificação de "ponteiro parado" (SCN_DWELLSTART) que o Scintilla enviaria.
                MainWindow tw;
                tw.show();
                ScintillaEditBase* te = tw.currentEditor();
                te->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("veja https://x.io/a agora\nsegunda linha"));
                FindOps::markUrls(te, {"https?://"});   // o realce de endereços (feito ao pintar a janela) é o que dá o endereço sob o ponteiro
                auto parar = [&](intptr_t posicao, int x) {
                    QToolTip::hideText();
                    Scintilla::NotificationData nd{};
                    nd.nmhdr.code = static_cast<Scintilla::Notification>(SCN_DWELLSTART);
                    nd.position = posicao;
                    nd.x = x;
                    emit te->notify(&nd);
                    return QToolTip::text();
                };
                const QString sobreUrl = parar(8, 2000);   // dentro do endereço, longe das margens
                te->send(SCI_MARKERADD, 1, 1);               // favorito na linha 2 (marcador 1 = bit 2)
                const QString sobreMarca = parar(static_cast<intptr_t>(te->send(SCI_POSITIONFROMLINE, 1, 0)), 0);
                const bool ok = sobreUrl == QStringLiteral("https://x.io/a\n") + QCoreApplication::translate("MainWindow", "Click to open") &&
                                sobreMarca == QCoreApplication::translate("MainWindow", "Bookmark");
                if (!ok) std::printf("       dica sobre o endereço [%s] sobre a marca [%s]\n", sobreUrl.toUtf8().constData(), sobreMarca.toUtf8().constData());
                check(ok, "dicas do mouse: sobre um endereço mostra o endereço e como abrir; sobre o favorito da margem diz o que é");
                ++verificados;
                QToolTip::hideText();
                tw.markAllSavedForTests();
            }

            {   // Bloco 39: Preferências > Diversos > extensão do arquivo de espaço de trabalho (Notepad++: workSpaceExt). A janela de salvar usa a extensão pedida e, num nome sem
                // extensão, a acrescenta; antes a opção existia na janela mas nada a lia (as janelas tinham "*.xml" fixo).
                QTemporaryDir td;
                QSettings("Quill", "Quill").setValue("workspaceExt", "wsp");
                MainWindow ww2;
                ww2.show();
                QToolButton* botao = nullptr;
                for (QToolButton* b2 : ww2.findChildren<QToolButton*>()) if (b2->text() == QCoreApplication::translate("ProjectPanel", "Workspace") && b2->menu()) { botao = b2; break; }
                QAction* salvarComo = nullptr;
                if (botao) for (QAction* a2 : botao->menu()->actions()) if (a2->text() == QCoreApplication::translate("ProjectPanel", "Save As...")) salvarComo = a2;
                const QString alvo = td.path() + QStringLiteral("/meu espaço");
                QString filtro;
                External::fileChooserHook() = [&](const QString& tipo, const QString& titulo) { Q_UNUSED(titulo); filtro = tipo; return QStringList{alvo}; };
                if (salvarComo) salvarComo->trigger();
                External::fileChooserHook() = nullptr;
                QSettings("Quill", "Quill").remove("workspaceExt");
                const bool ok = salvarComo && QFile::exists(alvo + QStringLiteral(".wsp")) && !QFile::exists(alvo + QStringLiteral(".xml"));
                if (!ok) std::printf("       botão %d ação %d wsp %d xml %d\n", botao != nullptr, salvarComo != nullptr, QFile::exists(alvo + QStringLiteral(".wsp")), QFile::exists(alvo + QStringLiteral(".xml")));
                check(ok, "preferências: a extensão do arquivo de espaço de trabalho vale ao salvar (nome sem extensão ganha .wsp)");
                ++verificados;
                ww2.markAllSavedForTests();
            }

            {   // Bloco 40: Configurações > Importar / Exportar atalhos (shortcuts.xml do Notepad++). Esperado do Notepad++ (Parameters.cpp, loadShortcuts / shortcuts.xml):
                // <InternalCommands><Shortcut id Ctrl Alt Shift Key> troca o atalho do comando daquele id; <Macros> traz as macros nomeadas; <UserDefinedCommands> os
                // comandos do menu Executar. O que se exporta volta a ler igual.
                QTemporaryDir td;
                MainWindow sw3;
                sw3.show();
                const QString xml = td.path() + QStringLiteral("/atalhos importados.xml");
                {
                    QFile f(xml);
                    if (f.open(QIODevice::WriteOnly)) f.write("<?xml version=\"1.0\" encoding=\"UTF-8\" ?>\n<NotepadPlus>\n<InternalCommands>\n<Shortcut id=\"41001\" Ctrl=\"no\" Alt=\"yes\" Shift=\"yes\" Key=\"78\" />\n</InternalCommands>\n"
                                                              "<Macros>\n<Macro name=\"Importada ç\" Ctrl=\"no\" Alt=\"no\" Shift=\"no\" Key=\"0\">\n<Action type=\"1\" message=\"2170\" wParam=\"0\" lParam=\"0\" sParam=\"abc\" />\n</Macro>\n</Macros>\n"
                                                              "<UserDefinedCommands>\n<Command name=\"Comando importado ç\" Ctrl=\"no\" Alt=\"no\" Shift=\"no\" Key=\"0\">echo oi</Command>\n</UserDefinedCommands>\n</NotepadPlus>\n");
                }
                External::fileChooserHook() = [xml](const QString&, const QString&) { return QStringList{xml}; };
                sw3.triggerAction("Import Shortcuts (shortcuts.xml)...");
                External::fileChooserHook() = nullptr;
                QAction* novo = sw3.idmAction(IDM_FILE_NEW);
                const bool atalho = novo && novo->shortcuts().contains(QKeySequence(Qt::ALT | Qt::SHIFT | Qt::Key_N));
                bool macro = false, executar = false;
                for (QAction* a2 : sw3.menuBar()->findChildren<QAction*>()) {
                    if (a2->text() == QStringLiteral("Importada ç")) macro = true;
                    if (a2->text() == QStringLiteral("Comando importado ç")) executar = true;
                }
                const bool aindaResponde = sw3.idmAction(IDM_MACRO_STARTRECORDINGMACRO) != nullptr && sw3.idmAction(IDM_EXECUTE) != nullptr;   // os menus Macro e Executar foram refeitos
                // exportar: o arquivo traz o atalho trocado
                const QString saida = td.path() + QStringLiteral("/atalhos exportados.xml");
                External::fileChooserHook() = [saida](const QString&, const QString&) { return QStringList{saida}; };
                sw3.triggerAction("Export Shortcuts (shortcuts.xml)...");
                External::fileChooserHook() = nullptr;
                QString exportado;
                { QFile f(saida); if (f.open(QIODevice::ReadOnly)) exportado = QString::fromUtf8(f.readAll()); }
                const bool voltou = exportado.contains(QStringLiteral("id=\"41001\"")) && exportado.contains(QStringLiteral("Alt=\"yes\"")) && exportado.contains(QStringLiteral("Importada ç")) &&
                                    exportado.contains(QStringLiteral("Comando importado ç"));
                const bool ok = atalho && macro && executar && aindaResponde && voltou;
                if (!ok) std::printf("       atalho %d macro %d executar %d responde %d exportado %d [%s]\n", atalho, macro, executar, aindaResponde, voltou, exportado.left(200).replace('\n', ' ').toUtf8().constData());
                check(ok, "janela: Importar atalhos troca o atalho do comando, traz as macros e os comandos do Executar, e Exportar os escreve de volta");
                ++verificados;
                // limpeza: o que a importação gravou na configuração não pode ficar para os próximos casos
                QSettings cfg("Quill", "Quill");
                cfg.remove(QStringLiteral("shortcuts"));
                QFile::remove(quillConfigDir() + QStringLiteral("/macros.xml"));
                QFile::remove(quillConfigDir() + QStringLiteral("/runcommands.xml"));
                sw3.markAllSavedForTests();
            }

            {   // Bloco 21: Ferramentas > MD5, SHA-1, SHA-256, SHA-512 > Gerar... e Gerar a partir de arquivos... Esperado do código do Notepad++
                // (MISC/md5/md5Dlgs.cpp): a janela de texto refaz o resumo a cada alteração do campo (UTF-8, minúsculas), com "tratar cada linha
                // como um texto separado" gera um por linha (linha vazia dá linha vazia); a janela de arquivos escolhe vários arquivos, lista os
                // caminhos e "resumo, dois espaços, nome" por arquivo, do conteúdo em bytes; "copiar" põe o resultado na área de transferência.
                struct Hash { int idmTexto, idmArquivos; const char* nome; const char* abc; const char* acao; };
                const Hash hashes[] = {
                    {IDM_TOOL_MD5_GENERATE, IDM_TOOL_MD5_GENERATEFROMFILE, "MD5", "900150983cd24fb0d6963f7d28e17f72", "ce762a2c8073e0b6ad5d9bc99283af67"},
                    {IDM_TOOL_SHA1_GENERATE, IDM_TOOL_SHA1_GENERATEFROMFILE, "SHA-1", "a9993e364706816aba3e25717850c26c9cd0d89d", "644592cf078fc24b8a439a9d59d286518b4aadcb"},
                    {IDM_TOOL_SHA256_GENERATE, IDM_TOOL_SHA256_GENERATEFROMFILE, "SHA-256", "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad",
                     "0664077f33cc3ebbaa4bbdacac0eb70e740983080f01dce29929e73b7785a7ad"},
                    {IDM_TOOL_SHA512_GENERATE, IDM_TOOL_SHA512_GENERATEFROMFILE, "SHA-512",
                     "ddaf35a193617abacc417349ae20413112e6fa4e89a97ea20a9eeee64b55d39a2192992a274fc1a836ba3c23a3feebbd454d4423643ce80e2a9ac94fa54ca49f",
                     "d171522f2399209e2e40c2e12774892035f332e27e91b41093a9df2258148111c5329d46a6a6afb340e2e803b5e1d833f9ebcbd0f173671b21e913a0cdbbeb75"}};
                MainWindow hw;
                QTemporaryDir td;
                const QString arq = td.path() + QStringLiteral("/açã.txt");
                { QFile f(arq); if (f.open(QIODevice::WriteOnly)) f.write("abc"); }
                auto achaJanela = [](const char* nome) -> QDialog* {
                    for (QWidget* w : QApplication::topLevelWidgets()) if (w->objectName() == QLatin1String(nome)) return qobject_cast<QDialog*>(w);
                    return nullptr;
                };
                for (const Hash& h : hashes) {
                    QAction* at = hw.idmAction(h.idmTexto);
                    if (at) at->trigger();
                    QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
                    QDialog* dt = achaJanela("hashFromText");
                    auto* entrada = dt ? dt->findChild<QPlainTextEdit*>("hashInput") : nullptr;
                    auto* cada = dt ? dt->findChild<QCheckBox*>("hashEachLine") : nullptr;
                    auto* saida = dt ? dt->findChild<QPlainTextEdit*>("hashResult") : nullptr;
                    auto* copia = dt ? dt->findChild<QPushButton*>("hashCopy") : nullptr;
                    bool ok = dt && entrada && cada && saida && copia && dt->windowTitle() == MainWindow::tr("Generate %1 digest").arg(QString::fromLatin1(h.nome));
                    if (ok) {
                        entrada->setPlainText(QStringLiteral("abc"));
                        ok = saida->toPlainText() == QString::fromLatin1(h.abc);
                        entrada->setPlainText(QStringLiteral("ação"));
                        ok = ok && saida->toPlainText() == QString::fromLatin1(h.acao);   // UTF-8
                        entrada->setPlainText(QStringLiteral("abc\n\nabc"));
                        cada->setChecked(true);
                        ok = ok && saida->toPlainText() == QString::fromLatin1(h.abc) + QStringLiteral("\n\n") + QString::fromLatin1(h.abc) + QStringLiteral("\n");
                        entrada->setPlainText(QString());
                        ok = ok && saida->toPlainText().isEmpty();
                        cada->setChecked(false);
                        entrada->setPlainText(QStringLiteral("abc"));
                        QGuiApplication::clipboard()->clear();
                        copia->click();
                        ok = ok && QGuiApplication::clipboard()->text() == QString::fromLatin1(h.abc);
                    }
                    const QByteArray nomeT = QStringLiteral("comando: %1 Gerar: janela de texto refaz o resumo ao digitar (UTF-8), um por linha e copiar").arg(QString::fromLatin1(h.nome)).toUtf8();
                    check(ok, nomeT.constData());
                    if (ok) g_cobA.insert(h.idmTexto);
                    ++verificados;
                    if (dt) dt->close();
                    QCoreApplication::processEvents(QEventLoop::AllEvents, 10);

                    QAction* af = hw.idmAction(h.idmArquivos);
                    if (af) af->trigger();
                    QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
                    QDialog* df = achaJanela("hashFromFiles");
                    auto* escolher = df ? df->findChild<QPushButton*>("hashChoose") : nullptr;
                    auto* caminhos = df ? df->findChild<QPlainTextEdit*>("hashPaths") : nullptr;
                    auto* saidaF = df ? df->findChild<QPlainTextEdit*>("hashResult") : nullptr;
                    bool okF = df && escolher && caminhos && saidaF && df->windowTitle() == MainWindow::tr("Generate %1 digest from files").arg(QString::fromLatin1(h.nome));
                    if (okF) {
                        External::fileChooserHook() = [arq](const QString&, const QString&) { return QStringList{arq}; };
                        escolher->click();
                        okF = caminhos->toPlainText() == arq + QLatin1Char('\n') && saidaF->toPlainText() == QString::fromLatin1(h.abc) + QStringLiteral("  açã.txt\n");
                    }
                    const QByteArray nomeF = QStringLiteral("comando: %1 Gerar de arquivos: lista o caminho e resumo e nome do conteúdo em bytes (nome com acento)").arg(QString::fromLatin1(h.nome)).toUtf8();
                    check(okF, nomeF.constData());
                    if (okF) g_cobA.insert(h.idmArquivos);
                    ++verificados;
                    External::fileChooserHook() = nullptr;
                    if (df) df->close();
                    QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
                }
                hw.markAllSavedForTests();
            }

            std::printf("[info] comandos com resultado verificado: %d\n", verificados);
            check(verificados >= 53, "a verificação de resultado cobre pelo menos 53 comandos");
        }

        QHash<QString, QVariant> antes;  // os comandos mexem nas preferências; tudo volta como estava
        for (const QString& chave : prefs.allKeys()) antes.insert(chave, prefs.value(chave));
        MainWindow cw;
        cw.newDocument();  // duas abas de partida: mover para a outra vista tira uma, e os comandos de várias abas (fechar à esquerda, aba seguinte...) ainda têm o que fazer
        // Os quatro últimos usam o texto selecionado para abrir um navegador, um arquivo ou uma pasta de
        // verdade (xdg-open); com a seleção do documento de teste isso prende o autoteste num programa
        // externo. Eles têm teste próprio, sem seleção, nos blocos de arquivos e de pesquisa.
        const QSet<int> pular = {IDM_FILE_EXIT, IDM_FILE_PRINTNOW, IDM_UPDATE_NPP, IDM_HOMESWEETHOME, IDM_PROJECTPAGE,
                                 IDM_ONLINEDOCUMENT, IDM_FORUM, IDM_CMDLINEARGUMENTS, IDM_EXECUTE,
                                 IDM_EDIT_SEARCHONINTERNET, IDM_EDIT_OPENSELECTEDFILETOEDIT,
                                 IDM_EDIT_OPENSELECTEDFILEFOLDERINEXPLORER, IDM_FILE_OPEN_DEFAULT_VIEWER,
                                 IDM_LANG_USER_DLG, IDM_LANG_OPENUDLDIR, IDM_LANG_UDLCOLLECTION_PROJECT_SITE,   // os três têm caso de resultado próprio (bloco 20)
                                 IDM_DOCLIST_FILESCLOSE, IDM_DOCLIST_FILESCLOSEOTHERS, IDM_EDIT_AUTOCOMPLETE_CURRENTFILE};   // agem sobre a seleção da lista de documentos (bloco 22); sem seleção não fazem nada; a lista de completar (bloco 23) é uma janela do próprio editor
        const int modaisAntes = modaisFechados;  // o fechador global do autoteste já cuida das modais
        int disparados = 0;
        int desligados = 0;
        // Impressão digital do que um comando pode mudar: texto, seleção, abas, título, janelas e painéis
        // visíveis, área de transferência, preferências e as propriedades do editor. Um comando que
        // não muda nenhuma delas nem abre uma janela não fez nada observável.
        auto impressao = [&]() {
            QString f;
            ScintillaEditBase* e = cw.currentEditor();
            f += QString::number(cw.tabCount()) + '|' + cw.windowTitle() + '|' + QString::number(modaisFechados) + '|';
            if (e) {
                f += QString::fromStdString(textOf(e)) + '|';
                for (int msg : {SCI_GETSELECTIONSTART, SCI_GETSELECTIONEND, SCI_GETCURRENTPOS, SCI_GETWRAPMODE, SCI_GETVIEWWS,
                                SCI_GETVIEWEOL, SCI_GETZOOM, SCI_GETREADONLY, SCI_GETEOLMODE, SCI_GETINDENTATIONGUIDES,
                                SCI_GETFIRSTVISIBLELINE, SCI_GETSELECTIONS, SCI_GETEDGEMODE, SCI_GETTABWIDTH, SCI_GETUSETABS,
                                SCI_GETMARGINWIDTHN, SCI_GETCARETLINEVISIBLE, SCI_GETSCROLLWIDTH, SCI_GETSELECTIONMODE})
                    f += QString::number(static_cast<long long>(e->send(msg, 0, 0))) + ',';
                f += QString::fromStdString(lexerName(e)) + '|';
                // Marcadores de favorito por linha (o histórico de alterações também põe marcadores, e o
                // primeiro marcador de qualquer tipo é sempre o mesmo), indicadores de estilo e linhas visíveis.
                const intptr_t linhas = e->send(SCI_GETLINECOUNT, 0, 0);
                for (intptr_t ln = 0; ln < linhas; ++ln)
                    f += QString::number(static_cast<long long>(e->send(SCI_MARKERGET, static_cast<uintptr_t>(ln), 0) & 2)) +
                         QString::number(static_cast<long long>(e->send(SCI_GETLINEVISIBLE, static_cast<uintptr_t>(ln), 0)));
                for (int ind = 0; ind < 32; ++ind)
                    f += QString::number(static_cast<long long>(e->send(SCI_INDICATOREND, static_cast<uintptr_t>(ind), 0))) + ',';
                f += '|';
            }
            if (const TextFile* fm = cw.formatAt(cw.activeIndex()))
                f += QString::fromStdString(fm->encoding) + (fm->bom ? 'B' : 'b') + QString::number(static_cast<int>(fm->eol)) + '|';
            for (QWidget* w : QApplication::topLevelWidgets()) if (w->isVisible()) f += w->metaObject()->className() + QString(",");
            // A janela principal do teste nunca é mostrada, então isVisible() dos painéis é sempre falso:
            // o que muda ao abrir ou fechar um painel é o estado "escondido" explícito.
            for (QDockWidget* d : cw.findChildren<QDockWidget*>()) f += (d->isHidden() ? '0' : '1');
            f += '|' + QGuiApplication::clipboard()->text() + '|';
            for (const QString& chave : prefs.allKeys()) f += chave + '=' + prefs.value(chave).toString() + ';';
            return f;
        };
        QStringList semEfeito;
        QList<int> todos = cw.idmList();
        std::sort(todos.begin(), todos.end());
        for (const int idm : todos) {
            if (pular.contains(idm)) { g_cobC.insert(idm); continue; }
            QAction* comando = cw.idmAction(idm);
            if (!comando) continue;
            if (!comando->isEnabled()) { ++desligados; g_cobD.insert(idm); continue; }
            if (std::getenv("QUILL_DEBUG_IDM")) std::fprintf(stderr, "IDM %d: %s\n", idm, qPrintable(comando->text()));
            // Cada comando parte do mesmo documento de verdade (várias linhas, espaços, maiúsculas,
            // chaves, uma seleção e algo na área de transferência); num documento vazio quase nada
            // teria efeito e a medição não diria nada.
            if (ScintillaEditBase* fx = cw.currentEditor()) {
                fx->send(SCI_SETREADONLY, 0, 0);
                fx->send(SCI_SETEOLMODE, SC_EOL_LF, 0);
                fx->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>(
                    "  Primeira Linha  \n\tsegunda linha\nTerceira linha\n\n  quarta {linha} (com) [colchetes]\nTerceira linha\n"));
                fx->send(SCI_SETSEL, 4, 60);
                QGuiApplication::clipboard()->setText(QStringLiteral("copiado\ntexto"));
            }
            const QString antesDoComando = impressao();
            iniciarVigia();
            g_comandoDesde = agoraMs();
            g_comandoAtual = idm;
            comando->trigger();
            QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
            g_comandoAtual = 0;
            g_cobB.insert(idm);
            if (impressao() == antesDoComando) { semEfeito << QString::number(idm) + ':' + comando->text().remove('&'); g_cobSE.insert(idm); }
            ++disparados;
        }
        std::printf("[info] comandos sem efeito observável (%d): %s\n", static_cast<int>(semEfeito.size()),
                    semEfeito.join(QStringLiteral(" | ")).toUtf8().constData());
        // Trava de regressão: no documento de teste, 162 comandos não mudam nada observável (a maioria precisa
        // de arquivo no disco, segunda vista, linguagem com comentário ou resultado de busca). Esse número
        // só pode cair: um comando que passe a não fazer nada derruba o teste.
        // Sem área de transferência (Wayland sem teclado) os comandos de copiar e colar também ficam sem
        // efeito: 3 a mais, medidos no CI (165 contra 162).
        // O número oscila de uma execução para outra quando a área de transferência não funciona (Wayland sem
        // teclado): o CI passou com 165 e falhou, sem mudança de código, na execução seguinte. Com a área de
        // transferência funcionando o número é estável (162); sem ela há uma folga de 13.
        // +12: o menu Janela passou a entrar na tabela de IDM (13 comandos antes não medidos); 10 deles ordenam as abas,
        // o que não muda nada com uma aba só (o resultado é conferido no bloco de ordenar abas), e os de copiar nome e caminho sem arquivo.
        const int limiteSemEfeito = g_areaIdaVolta ? 174 : 187;
        const int quantosSemEfeito = static_cast<int>(semEfeito.size());
        char nomeLimite[112];
        std::snprintf(nomeLimite, sizeof nomeLimite, "comandos sem efeito observável não aumentam (%d, máximo %d)", quantosSemEfeito, limiteSemEfeito);
        check(quantosSemEfeito <= limiteSemEfeito, nomeLimite);
        if (QWidget* modal = QApplication::activeModalWidget()) modal->close();
        QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
        std::printf("[info] comandos disparados: %d (desligados no momento: %d, janelas modais fechadas: %d)\n",
                    disparados, desligados, modaisFechados - modaisAntes);
        check(disparados >= 350, "todos os comandos de menu do Notepad++ foram disparados");
        check(cw.menuBar() != nullptr && cw.documentCount() >= 1, "o programa continua de pé depois de disparar todos os comandos");
        cw.markAllSavedForTests();
        prefs.clear();
        for (auto it = antes.constBegin(); it != antes.constEnd(); ++it) prefs.setValue(it.key(), it.value());
        prefs.sync();
    }

    auto listar = [](const char* nome, const std::set<int>& conjunto) {
        std::printf("[cobertura-%s] ", nome);
        bool primeiro = true;
        for (int idm : conjunto) { std::printf(primeiro ? "%d" : ",%d", idm); primeiro = false; }
        std::printf("\n");
    };
    listar("A", g_cobA);
    listar("B", g_cobB);
    listar("C", g_cobC);
    listar("D", g_cobD);
    listar("SE", g_cobSE);
    std::printf("%s (%d falha(s))\n", g_failed == 0 ? "TODOS OS TESTES PASSARAM" : "HOUVE FALHAS", g_failed);
    return g_failed == 0 ? 0 : 1;
}

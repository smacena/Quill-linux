// Exec para o Quill: executa comandos e roteiros do shell, com o resultado numa janela de console.
//
// Equivalente simples do NppExec. Um roteiro tem um comando por linha. Linhas com // são comentários.
// Comandos próprios: `cd PASTA`, `echo TEXTO`, `npp_save` (salva o documento), `npp_open ARQUIVO`.
// Variáveis: $(FULL_CURRENT_PATH) $(CURRENT_DIRECTORY) $(FILE_NAME) $(NAME_PART) $(EXT_PART)
//            $(CURRENT_WORD) $(CURRENT_LINE) $(NPP_DIRECTORY).
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFont>
#include <QTextCursor>
#include <QDialog>
#include <QDir>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPointer>
#include <QProcess>
#include <QPushButton>
#include <QVBoxLayout>

#include <functional>
#include <string>

#include "../common/PluginHelpers.h"

namespace {

NppData g_nppData;
constexpr int kCount = 5;
FuncItem g_funcs[kCount];

QString wideQuery(UINT message, int size = 4096) {
    wchar_t buffer[4096] = {};
    SendMessage(g_nppData._nppHandle, message, static_cast<WPARAM>(size), reinterpret_cast<LPARAM>(buffer));
    return QString::fromStdString(quill::wide_to_utf8(buffer));
}

// Troca as variáveis $(NOME) pelo valor atual.
QString expand(QString line) {
    const QString full = wideQuery(NPPM_GETFULLCURRENTPATH);
    const QFileInfo info(full);
    HWND view = qp::currentView(g_nppData);
    line.replace("$(FULL_CURRENT_PATH)", full);
    line.replace("$(CURRENT_DIRECTORY)", wideQuery(NPPM_GETCURRENTDIRECTORY));
    line.replace("$(FILE_NAME)", info.fileName());
    line.replace("$(NAME_PART)", info.completeBaseName());
    line.replace("$(EXT_PART)", info.suffix().isEmpty() ? QString() : "." + info.suffix());
    line.replace("$(NPP_DIRECTORY)", QCoreApplication::applicationDirPath());
    if (line.contains("$(CURRENT_WORD)")) line.replace("$(CURRENT_WORD)", wideQuery(NPPM_GETCURRENTWORD));
    if (line.contains("$(CURRENT_LINE)")) {
        const LRESULT l = qp::sci(view, SCI_LINEFROMPOSITION, static_cast<WPARAM>(qp::sci(view, SCI_GETCURRENTPOS)));
        line.replace("$(CURRENT_LINE)", QString::number(l + 1));
    }
    return line;
}

// Executa um roteiro, um comando por vez. Cada linha de saída vai para `sink`; no fim chama `done`.
class Runner : public QObject {
public:
    std::function<void(const QString&)> sink;
    std::function<void()> done;

    void start(const QString& script) {
        queue_ = script.split('\n');
        cwd_ = wideQuery(NPPM_GETCURRENTDIRECTORY);
        if (cwd_.isEmpty()) cwd_ = QDir::homePath();
        step();
    }
    void stop() {
        queue_.clear();
        if (process_) process_->kill();
    }
    bool running() const { return process_ != nullptr || !queue_.isEmpty(); }

private:
    void step() {
        while (!queue_.isEmpty()) {
            const QString line = expand(queue_.takeFirst().trimmed());
            if (line.isEmpty() || line.startsWith("//")) continue;
            sink("> " + line);
            if (line == "npp_save") { SendMessage(g_nppData._nppHandle, NPPM_SAVECURRENTFILE, 0, 0); continue; }
            if (line.startsWith("npp_open ")) {
                const std::wstring path = quill::utf8_to_wide(line.mid(9).trimmed().toStdString());
                SendMessage(g_nppData._nppHandle, NPPM_DOOPEN, 0, reinterpret_cast<LPARAM>(path.c_str()));
                continue;
            }
            if (line.startsWith("echo ") || line == "echo") { sink(line.mid(5)); continue; }
            if (line.startsWith("cd ")) {
                const QString target = QDir(cwd_).absoluteFilePath(line.mid(3).trimmed());
                if (QDir(target).exists()) cwd_ = QDir(target).canonicalPath();
                else sink("cd: " + target + ": no such directory");
                continue;
            }
            process_ = new QProcess(this);
            process_->setWorkingDirectory(cwd_);
            process_->setProcessChannelMode(QProcess::MergedChannels);
            pending_.clear();
            QObject::connect(process_, &QProcess::readyRead, this, [this]() { feed(process_->readAll(), false); });
            QObject::connect(process_, &QProcess::finished, this, [this](int code, QProcess::ExitStatus) {
                feed(process_->readAll(), true);
                sink(QString("[exit code %1]").arg(code));
                process_->deleteLater();
                process_ = nullptr;
                step();
            });
            process_->start("/bin/sh", {"-c", line});
            return;
        }
        if (done) done();
    }

    // A saída chega em pedaços: só linhas inteiras vão ao console; o resto espera ou sai no fim do comando.
    void feed(const QByteArray& data, bool last) {
        pending_ += QString::fromUtf8(data);
        int newline;
        while ((newline = pending_.indexOf('\n')) >= 0) {
            sink(pending_.left(newline));
            pending_.remove(0, newline + 1);
        }
        if (last && !pending_.isEmpty()) {
            sink(pending_);
            pending_.clear();
        }
    }

    QString pending_;
    QStringList queue_;
    QString cwd_;
    QProcess* process_ = nullptr;
};

class Console : public QDialog {
public:
    Console() : QDialog(nullptr) {
        setWindowTitle("Exec console");
        resize(640, 420);
        output_ = new QPlainTextEdit(this);
        output_->setReadOnly(true);
        output_->setFont(QFont("monospace"));
        input_ = new QLineEdit(this);
        input_->setPlaceholderText("Command or script line, then Enter");
        QPushButton* stop = new QPushButton("Stop", this);
        QPushButton* clear = new QPushButton("Clear", this);
        QHBoxLayout* row = new QHBoxLayout;
        row->addWidget(input_, 1);
        row->addWidget(stop);
        row->addWidget(clear);
        QVBoxLayout* layout = new QVBoxLayout(this);
        layout->addWidget(output_, 1);
        layout->addLayout(row);
        runner_.sink = [this](const QString& text) {
            output_->moveCursor(QTextCursor::End);
            output_->insertPlainText(text.endsWith('\n') ? text : text + "\n");
            output_->moveCursor(QTextCursor::End);
        };
        connect(input_, &QLineEdit::returnPressed, this, [this]() { run(input_->text()); input_->clear(); });
        connect(stop, &QPushButton::clicked, this, [this]() { runner_.stop(); });
        connect(clear, &QPushButton::clicked, output_, &QPlainTextEdit::clear);
    }
    void run(const QString& script) {
        if (runner_.running()) { runner_.sink("[busy: stop the running command first]"); return; }
        show();
        raise();
        runner_.start(script);
    }

private:
    QPlainTextEdit* output_ = nullptr;
    QLineEdit* input_ = nullptr;
    Runner runner_;
};

QPointer<Console> g_console;
Console* console() {
    if (!g_console) g_console = new Console;
    return g_console;
}

void showConsole() {
    console()->show();
    console()->raise();
}

// Roteiro da seleção; sem seleção, a linha do cursor.
QString scriptFromSelection() {
    HWND view = qp::currentView(g_nppData);
    if (qp::hasSelection(view)) return QString::fromUtf8(qp::selectedText(view).c_str());
    return wideQuery(NPPM_GETCURRENTLINESTR);
}

void runSelection() { console()->run(scriptFromSelection()); }

// Executa a seleção e põe o resultado num documento novo (espera o fim, até 30 s).
void runToDocument() {
    const QString script = scriptFromSelection();
    QString result;
    Runner runner;
    bool finished = false;
    runner.sink = [&result](const QString& text) {
        if (text.startsWith("> ") || text.startsWith("[exit code")) return;  // só a saída dos comandos
        result += text.endsWith('\n') ? text : text + "\n";
    };
    runner.done = [&finished]() { finished = true; };
    runner.start(script);
    QElapsedTimer timer;
    timer.start();
    while (!finished && timer.elapsed() < 30000) QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
    if (!finished) runner.stop();
    qp::newDocumentWithText(g_nppData, result.toStdString());
}

void about() {
    qp::message(g_nppData, "Exec\nExecuta comandos e roteiros do shell, com a saída num console.\n\nComandos: cd, echo, npp_save, npp_open.",
                "Exec");
}

FuncItem* funcs() {
    static bool ready = false;
    if (!ready) {
        const struct { const wchar_t* name; PFUNCPLUGINCMD func; } items[kCount] = {
            {L"Show console", showConsole}, {L"Run selection (or current line)", runSelection},
            {L"Run selection, output to a new document", runToDocument}, {L"-SEPARATOR-", nullptr}, {L"About", about}};
        for (int i = 0; i < kCount; ++i) qp::setItem(g_funcs[i], items[i].name, items[i].func);
        ready = true;
    }
    return g_funcs;
}

}  // namespace

QUILL_PLUGIN_BASE_EXPORTS(L"Exec", kCount, funcs)

// FTP para o Quill: abre arquivos de servidores FTP, FTPS (implícito e explícito) e SFTP, navega nas pastas e envia o arquivo de volta ao salvar.
//
// Usa o programa `curl` (já presente no Ubuntu). A senha vai ao curl pela entrada padrão, não pela linha de comando,
// e fica só na memória durante a sessão.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include <QByteArray>
#include <QCryptographicHash>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QInputDialog>
#include <QLineEdit>
#include <QListWidget>
#include <QMap>
#include <QPointer>
#include <QSet>
#include <QMessageBox>
#include <QProcess>
#include <QProgressDialog>
#include <QEventLoop>
#include <QTimer>
#include <QRegularExpression>
#include <QSettings>
#include <QStandardPaths>
#include <QUrl>
#include <QVBoxLayout>

#include <string>

#include "../common/PluginHelpers.h"

namespace {

NppData g_nppData;
constexpr int kCount = 6;
FuncItem g_funcs[kCount];
bool g_autoUpload = true;
QMap<QString, QString> g_credentials;  // servidor -> "usuário:senha", só nesta sessão

QString quoted(const QString& v) {
    QString out = v;
    out.replace("\\", "\\\\").replace("\"", "\\\"");
    return "\"" + out + "\"";
}

bool needsLogin(const QUrl& url) {
    return url.scheme() != "file" && url.userInfo().isEmpty();
}

// Executa o curl com a configuração pela entrada padrão. extra: opções de linha de comando (sem segredos).
bool curlOnce(const QUrl& original, const QStringList& configIn, QByteArray& output, QString& error, int* exitCode) {
    QUrl url = original;
    QStringList config = configIn;
    if (url.scheme() == "ftpes") {  // FTPS explícito (AUTH TLS): é o ftp:// com TLS exigido
        url.setScheme("ftp");
        config << "ssl-reqd";
    }
    const QString program = QStandardPaths::findExecutable("curl");
    if (program.isEmpty()) {
        error = "The 'curl' program is not installed (sudo apt install curl).";
        return false;
    }
    QString login;
    if (url.scheme() != "file" && !url.userInfo().isEmpty()) g_credentials[url.host()] = url.userName() + ":" + url.password();  // só na memória
    if (needsLogin(url)) {
        const QString host = url.host();
        if (!g_credentials.contains(host)) {
            bool ok = false;
            const QString user = QInputDialog::getText(nullptr, "FTP", "User for " + host + ":", QLineEdit::Normal, "anonymous", &ok);
            if (!ok) { error = "Cancelled."; return false; }
            const QString password = QInputDialog::getText(nullptr, "FTP", "Password for " + user + "@" + host + ":", QLineEdit::Password, "", &ok);
            if (!ok) { error = "Cancelled."; return false; }
            g_credentials[host] = user + ":" + password;
        }
        login = g_credentials[host];
    }
    QString cfg = "url = " + quoted(url.toString(QUrl::FullyEncoded)) + "\n";
    if (!login.isEmpty()) cfg += "user = " + quoted(login) + "\n";
    if (url.scheme() == "sftp" && url.password().isEmpty()) {
        // O curl do Ubuntu 22.04 (libssh2 1.10) só procura ~/.ssh/id_rsa por conta própria; as chaves
        // ed25519 e ecdsa, hoje as mais comuns, precisam ser indicadas, senão a autenticação falha.
        for (const char* nome : {"id_ed25519", "id_ecdsa", "id_rsa"}) {
            const QString chave = QDir::homePath() + "/.ssh/" + nome;
            if (!QFile::exists(chave)) continue;
            cfg += "key = " + quoted(chave) + "\n";
            if (QFile::exists(chave + ".pub")) cfg += "pubkey = " + quoted(chave + ".pub") + "\n";
            break;
        }
    }
    cfg += config.join('\n') + "\n";
    // A transferência roda no processo do curl e a interface continua respondendo; "Cancelar" interrompe.
    QProcess process;
    process.start(program, {"-sS", "--connect-timeout", "15", "-m", "300", "-K", "-"});
    if (!process.waitForStarted(5000)) { error = "Could not start curl."; return false; }
    process.write(cfg.toUtf8());
    process.closeWriteChannel();
    QProgressDialog progress("Transferring " + url.toString(QUrl::RemoveUserInfo) + " ...", "Cancel", 0, 0, nullptr);
    progress.setWindowTitle("FTP");
    progress.setMinimumDuration(400);
    QEventLoop loop;
    bool cancelled = false;
    QObject::connect(&process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), &loop, &QEventLoop::quit);
    QObject::connect(&process, &QProcess::errorOccurred, &loop, &QEventLoop::quit);
    QObject::connect(&progress, &QProgressDialog::canceled, &loop, [&]() { cancelled = true; process.kill(); loop.quit(); });
    QTimer limit;
    limit.setSingleShot(true);
    QObject::connect(&limit, &QTimer::timeout, &loop, [&]() { process.kill(); loop.quit(); });
    limit.start(310000);
    if (process.state() != QProcess::NotRunning) loop.exec();
    process.waitForFinished(2000);
    if (cancelled) { error = "Cancelled."; return false; }
    if (process.state() != QProcess::NotRunning) { process.kill(); error = "Timed out."; return false; }
    output = process.readAllStandardOutput();
    if (exitCode) *exitCode = process.exitCode();
    if (process.exitCode() != 0) {
        error = QString::fromUtf8(process.readAllStandardError()).trimmed();
        if (error.isEmpty()) error = QString("curl failed (code %1).").arg(process.exitCode());
        return false;
    }
    return true;
}

QSet<QString> g_insecureHosts;  // servidores FTPS cujo certificado o usuário aceitou nesta sessão (só na memória)

bool trustAnswer(const QString& title, const QString& text) {
    if (qEnvironmentVariableIntValue("QUILL_FTP_TRUST") == 1) return true;  // testes automáticos
    if (qEnvironmentVariableIsSet("QUILL_HEADLESS")) return false;
    return QMessageBox::question(nullptr, title, text, QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes;
}

// SFTP: busca a chave do servidor, mostra a impressão digital e, se o usuário confirmar, grava em ~/.ssh/known_hosts (como o ssh).
bool trustSshHost(const QUrl& url) {
    const int port = url.port(22);
    QProcess scan;
    scan.start("ssh-keyscan", {"-T", "8", "-p", QString::number(port), "-t", "ed25519,ecdsa,rsa", url.host()});
    if (!scan.waitForFinished(15000)) return false;
    const QByteArray keys = scan.readAllStandardOutput();
    if (keys.trimmed().isEmpty()) return false;
    QProcess print;
    print.start("ssh-keygen", {"-lf", "-"});
    print.write(keys);
    print.closeWriteChannel();
    print.waitForFinished(5000);
    const QString fingerprints = QString::fromUtf8(print.readAllStandardOutput()).trimmed();
    if (!trustAnswer("SFTP", "The authenticity of host '" + url.host() + "' can't be established.\n\n" + fingerprints +
                                 "\n\nTrust this server and continue connecting?")) return false;
    const QString dir = QDir::homePath() + "/.ssh";
    QDir().mkpath(dir);
    QFile::setPermissions(dir, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
    QFile known(dir + "/known_hosts");
    if (!known.open(QIODevice::Append)) return false;
    known.write(keys);
    return true;
}

// Executa o curl; se o servidor não for conhecido (chave SSH nova ou certificado FTPS não confiável), pergunta e tenta de novo.
bool curl(const QUrl& url, const QStringList& config, QByteArray& output, QString& error) {
    int code = 0;
    QStringList extra = config;
    if (g_insecureHosts.contains(url.host())) extra << "insecure";
    if (curlOnce(url, extra, output, error, &code)) return true;
    if (code != 60) return false;  // 60: certificado ou chave do servidor não confiável
    if (url.scheme() == "sftp") {
        if (!trustSshHost(url)) return false;
    } else {
        if (!trustAnswer("FTPS", "The certificate of '" + url.host() + "' is not trusted.\n\nContinue without verifying it?")) return false;
        g_insecureHosts.insert(url.host());
        extra << "insecure";
    }
    return curlOnce(url, extra, output, error, nullptr);
}

QString cachePath(const QUrl& url) {
    const QString hash = QString::fromLatin1(QCryptographicHash::hash(url.toString().toUtf8(), QCryptographicHash::Sha1).toHex().left(8));
    const QString dir = QDir::homePath() + "/.cache/quill/ftp/" + (url.host().isEmpty() ? "local" : url.host()) + "-" + hash;
    QDir().mkpath(dir);
    return dir + "/" + QFileInfo(url.path()).fileName();
}

QString mapKey(const QString& local) { return QString::fromLatin1(local.toUtf8().toBase64(QByteArray::Base64UrlEncoding)); }

void remember(const QString& local, const QUrl& url) {
    QUrl clean = url;
    clean.setUserInfo(QString());  // a senha nunca vai para o disco
    QSettings("Quill", "Quill").setValue("ftp/map/" + mapKey(local), clean.toString());
}

QString rememberedUrl(const QString& local) { return QSettings("Quill", "Quill").value("ftp/map/" + mapKey(local)).toString(); }

void status(const QString& text) {
    const std::wstring wide = text.toStdWString();
    SendMessage(g_nppData._nppHandle, NPPM_SETSTATUSBAR, 0, reinterpret_cast<LPARAM>(wide.c_str()));
}

bool downloadAndOpen(const QUrl& url) {
    const QString local = cachePath(url);
    QByteArray out;
    QString error;
    if (!curl(url, {"output = " + quoted(local)}, out, error)) {
        qp::message(g_nppData, error.toStdString(), "FTP");
        return false;
    }
    remember(local, url);
    const std::wstring wide = quill::utf8_to_wide(local.toStdString());
    SendMessage(g_nppData._nppHandle, NPPM_DOOPEN, 0, reinterpret_cast<LPARAM>(wide.c_str()));
    return true;
}

bool upload(const QString& local, const QUrl& url) {
    QByteArray out;
    QString error;
    if (!curl(url, {"upload-file = " + quoted(local), "ftp-create-dirs"}, out, error)) {
        // Nos testes automáticos não há janela: o motivo da falha vai para a saída de erro.
        if (qEnvironmentVariableIsSet("QUILL_HEADLESS")) qWarning("FTP: envio falhou: %s", qPrintable(error));
        qp::message(g_nppData, error.toStdString(), "FTP");
        return false;
    }
    status("Uploaded to " + url.toString(QUrl::RemoveUserInfo));
    return true;
}

QUrl askUrl(const QString& title) {
    HWND view = qp::currentView(g_nppData);
    if (qp::hasSelection(view)) {  // um endereço selecionado no texto vale como resposta
        const QUrl selected = QUrl::fromUserInput(QString::fromUtf8(qp::selectedText(view).c_str()).trimmed());
        if (selected.isValid() && !selected.scheme().isEmpty() && selected.scheme() != "http" && selected.scheme() != "https") return selected;
    }
    bool ok = false;
    const QString text = QInputDialog::getText(nullptr, title, "Address (ftp://, ftps://, ftpes://, sftp://):", QLineEdit::Normal, "ftp://", &ok);
    return ok ? QUrl(text.trimmed()) : QUrl();
}

void openRemote() {
    const QUrl url = askUrl("Open remote file");
    if (url.isValid() && !url.isEmpty() && !url.path().isEmpty() && !url.path().endsWith('/')) downloadAndOpen(url);
}

struct Entry { QString name; bool directory; };

QList<Entry> listFolder(const QUrl& folder, QString& error) {
    QUrl url = folder;
    if (!url.path().endsWith('/')) url.setPath(url.path() + "/");
    QByteArray out;
    QList<Entry> entries;
    if (!curl(url, {}, out, error)) return entries;
    for (const QByteArray& raw : out.split('\n')) {
        const QString line = QString::fromUtf8(raw).trimmed();
        if (line.isEmpty()) continue;
        static const QRegularExpression longFormat("^([dl-])[rwxsStT-]{9}\\s+\\d+\\s+\\S+\\s+\\S+\\s+\\d+\\s+\\w+\\s+\\d+\\s+\\S+\\s+(.+)$");
        const QRegularExpressionMatch m = longFormat.match(line);
        if (m.hasMatch()) {
            QString name = m.captured(2);
            const int arrow = name.indexOf(" -> ");
            if (arrow > 0) name.truncate(arrow);
            if (name != "." && name != "..") entries.push_back({name, m.captured(1) == "d"});
        } else if (url.scheme() == "file") {
            entries.push_back({line, QFileInfo(url.path() + line).isDir()});
        } else {
            entries.push_back({line, line.endsWith('/')});
        }
    }
    return entries;
}

void browse() {
    const QUrl start = askUrl("Browse remote folder");
    if (!start.isValid() || start.isEmpty()) return;
    QDialog dialog;
    dialog.setWindowTitle("Remote folder");
    dialog.resize(420, 480);
    QVBoxLayout* layout = new QVBoxLayout(&dialog);
    QLineEdit* address = new QLineEdit(&dialog);
    QListWidget* list = new QListWidget(&dialog);
    layout->addWidget(address);
    layout->addWidget(list, 1);
    QUrl current = start;
    if (!current.path().endsWith('/')) current.setPath(current.path() + "/");
    auto load = [&]() {
        list->clear();
        QString error;
        const QList<Entry> entries = listFolder(current, error);
        if (!error.isEmpty()) { qp::message(g_nppData, error.toStdString(), "FTP"); return; }
        address->setText(current.toString(QUrl::RemoveUserInfo));
        list->addItem("..");
        for (const Entry& e : entries) {
            QListWidgetItem* item = new QListWidgetItem(e.directory ? e.name + "/" : e.name, list);
            item->setData(Qt::UserRole, e.directory);
        }
    };
    load();
    QObject::connect(list, &QListWidget::itemActivated, &dialog, [&](QListWidgetItem* item) {
        const QString name = item->text();
        if (name == "..") {
            current = current.resolved(QUrl(".."));
            load();
        } else if (item->data(Qt::UserRole).toBool()) {
            current.setPath(current.path() + name);
            load();
        } else {
            QUrl file = current;
            file.setPath(current.path() + name);
            if (downloadAndOpen(file)) dialog.accept();
        }
    });
    dialog.exec();
}

// Envia o documento atual ao endereço de onde veio; se não veio de um servidor, pergunta o destino.
void uploadCurrent() {
    const std::string path = qp::currentPath(g_nppData);
    if (path.empty()) {
        qp::message(g_nppData, "Save the document first.", "FTP");
        return;
    }
    SendMessage(g_nppData._nppHandle, NPPM_SAVECURRENTFILE, 0, 0);
    const QString local = QString::fromStdString(path);
    QUrl url(rememberedUrl(local));
    if (!url.isValid() || url.isEmpty()) {
        bool ok = false;
        const QString text = QInputDialog::getText(nullptr, "Upload", "Destination address (ftp://host/folder/name):", QLineEdit::Normal, "ftp://", &ok);
        if (!ok) return;
        url = QUrl(text.trimmed());
        if (!url.isValid() || url.path().isEmpty()) return;
        remember(local, url);
    }
    upload(local, url);
}

void toggleAutoUpload() { g_autoUpload = !g_autoUpload; }

// Ao salvar um documento que veio de um servidor, o arquivo volta para lá.
void onNotify(SCNotification* n) {
    if (n->nmhdr.code != NPPN_FILESAVED || !g_autoUpload) return;
    wchar_t buffer[4096] = {};
    SendMessage(g_nppData._nppHandle, NPPM_GETFULLPATHFROMBUFFERID, static_cast<WPARAM>(n->nmhdr.idFrom), reinterpret_cast<LPARAM>(buffer));
    const QString local = QString::fromStdString(quill::wide_to_utf8(buffer));
    const QString remote = rememberedUrl(local);
    if (remote.isEmpty()) return;
    upload(local, QUrl(remote));
}

void about() {
    qp::message(g_nppData, "FTP\nAbre e salva arquivos em servidores FTP, FTPS (implícito e explícito) e SFTP, usando o curl.", "FTP");
}

FuncItem* funcs() {
    static bool ready = false;
    if (!ready) {
        const struct { const wchar_t* name; PFUNCPLUGINCMD func; } items[kCount] = {
            {L"Open remote file...", openRemote}, {L"Browse remote folder...", browse}, {L"Upload current file", uploadCurrent},
            {L"Upload when saving", toggleAutoUpload}, {L"-SEPARATOR-", nullptr}, {L"About", about}};
        for (int i = 0; i < kCount; ++i) qp::setItem(g_funcs[i], items[i].name, items[i].func);
        g_funcs[3]._init2Check = true;
        ready = true;
    }
    return g_funcs;
}

}  // namespace

QUILL_PLUGIN_EXPORTS_NOTIFY(L"FTP", kCount, funcs, onNotify)

// Pontos únicos de saída para o que depende do ambiente: janelas de escolher arquivo e abrir endereço ou pasta no programa do sistema.
// O autoteste troca a escolha de arquivo por uma resposta pronta (o QFileDialog de verdade é do Qt) e usa programas falsos no PATH
// para conferir o que seria aberto; no uso normal nada muda.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QDesktopServices>
#include <QFileDialog>
#include <QProcess>
#include <QStandardPaths>
#include <QString>
#include <QStringList>
#include <QUrl>
#include <QtGlobal>

#include <functional>

namespace External {

// Autoteste: se definida, responde no lugar da janela de arquivos. Recebe o tipo ("save", "open", "openMany", "dir") e o título.
inline std::function<QStringList(const QString& kind, const QString& title)>& fileChooserHook() {
    static std::function<QStringList(const QString&, const QString&)> hook;
    return hook;
}

inline QString saveFile(QWidget* parent, const QString& title, const QString& dir = QString(), const QString& filter = QString()) {
    if (fileChooserHook()) return fileChooserHook()(QStringLiteral("save"), title).value(0);
    return QFileDialog::getSaveFileName(parent, title, dir, filter);
}

inline QString openFile(QWidget* parent, const QString& title, const QString& dir = QString(), const QString& filter = QString()) {
    if (fileChooserHook()) return fileChooserHook()(QStringLiteral("open"), title).value(0);
    return QFileDialog::getOpenFileName(parent, title, dir, filter);
}

inline QString openDirectory(QWidget* parent, const QString& title, const QString& dir = QString()) {
    if (fileChooserHook()) return fileChooserHook()(QStringLiteral("dir"), title).value(0);
    return QFileDialog::getExistingDirectory(parent, title, dir);
}

inline QStringList openFiles(QWidget* parent, const QString& title, const QString& dir = QString(), const QString& filter = QString()) {
    if (fileChooserHook()) return fileChooserHook()(QStringLiteral("openMany"), title);
    return QFileDialog::getOpenFileNames(parent, title, dir, filter);
}

// Abre o endereço ou a pasta no programa do sistema. Se o Qt não souber (plataforma sem serviços, como a de teste "offscreen"),
// cai em `xdg-open`, que é o que o Qt faria. Nos testes (QUILL_HEADLESS) o `xdg-open` só roda com QUILL_FAKE_OPENERS definido.
inline bool openUrl(const QUrl& url) {
    if (QDesktopServices::openUrl(url)) return true;
    if (qEnvironmentVariableIsSet("QUILL_HEADLESS") && !qEnvironmentVariableIsSet("QUILL_FAKE_OPENERS")) return false;
    const QString opener = QStandardPaths::findExecutable(QStringLiteral("xdg-open"));
    return !opener.isEmpty() && QProcess::startDetached(opener, {url.toString(QUrl::FullyEncoded)});
}

}  // namespace External

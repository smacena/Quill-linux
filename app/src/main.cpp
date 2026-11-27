// Ponto de entrada do Quill para Linux.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include <QApplication>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QSettings>
#include <cctype>
#include <cstdlib>
#include <QTimer>
#include <cstring>

#include "MainWindow.h"
#include "SelfTest.h"
#include "Translations.h"
#include "QuillSdkVersion.h"

#include <cstdio>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    // -settingsDir PASTA: guarda as configurações (modo portátil) na pasta indicada, em formato INI.
    for (int i = 1; i + 1 < argc; ++i) {
        if (std::strcmp(argv[i], "-settingsDir") == 0) {
            QSettings::setDefaultFormat(QSettings::IniFormat);
            QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, QString::fromLocal8Bit(argv[i + 1]));
        }
    }

    // --selftest: roda o autoteste e sai com o resultado.
    if (argc > 1 && std::strcmp(argv[1], "--selftest") == 0) {
        return runSelfTest();
    }

    // --smoke: abre a janela e fecha logo em seguida (usado pelo teste de fumaça).
    const bool smoke = argc > 1 && std::strcmp(argv[1], "--smoke") == 0;
    installInterfaceLanguage(&app);  // antes da janela: o texto já sai no idioma escolhido

    MainWindow window;
    window.show();

    // Opções: -nosession (não restaura a sessão) e -ro (arquivos seguintes somente leitura).
    bool noSession = false;
    bool readOnly = false;
    QStringList files;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "-nosession") == 0) {
            noSession = true;
        } else if (std::strcmp(argv[i], "-ro") == 0) {
            readOnly = true;
        } else if (argv[i][0] != '-') {
            files << QString::fromLocal8Bit(argv[i]);
        }
    }
    window.setSessionEnabled(!noSession);
    bool noPlugins = false;
    for (int i = 1; i < argc; ++i) if (std::strcmp(argv[i], "-noPlugin") == 0) noPlugins = true;
    window.setPluginsEnabled(!noPlugins);
    window.startPlugins();
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "-v") == 0) {
            std::printf("Quill %s (API de plugins %d)\n", QUILL_SDK_VERSION_STRING, QUILL_SDK_API_VERSION);
            return 0;
        }
        if (std::strcmp(argv[i], "-alwaysOnTop") == 0) window.setAlwaysOnTop(true);
        if (std::strcmp(argv[i], "-notabbar") == 0) window.setTabBarHidden(true);
        if (std::strcmp(argv[i], "-systemtray") == 0) window.setTrayVisible(true);
        if (std::strcmp(argv[i], "-fullReadOnly") == 0) window.setFullReadOnly(true);
        if (std::strncmp(argv[i], "-titleAdd=", 10) == 0) window.setTitleSuffix(QString::fromLocal8Bit(argv[i] + 10));
        if (std::strcmp(argv[i], "-monitor") == 0) window.setMonitoring(true);
        if (std::strcmp(argv[i], "-fullReadOnlySavingForbidden") == 0) window.setSaveForbidden(true);
        // -multiInst: cada execução já abre a própria janela, então a opção não muda nada.
    }
    if (files.isEmpty() && !noSession) {
        window.restoreLastSession();
    }
    const bool loadingTime = [&]() {
        for (int i = 1; i < argc; ++i) if (std::strcmp(argv[i], "-loadingTime") == 0) return true;
        return false;
    }();
    QElapsedTimer loadTimer;
    loadTimer.start();
    // Pastas na linha de comando viram o espaço de trabalho (navegador de arquivos).
    for (int i = files.size() - 1; i >= 0; --i) {
        if (QFileInfo(files[i]).isDir()) {
            window.openFolderAsWorkspace(files[i]);
            files.removeAt(i);
        }
    }
    for (int i = 1; i + 1 < argc; ++i) {
        if (std::strcmp(argv[i], "-openSession") == 0) window.loadSessionFile(QString::fromLocal8Bit(argv[i + 1]));
    }
    window.openFilesFromCommandLine(files, readOnly);
    // -nLINHA e -cCOLUNA (estilo do Notepad++): posiciona o cursor no último arquivo aberto.
    int gotoLine = 0;
    int gotoColumn = 0;
    for (int i = 1; i < argc; ++i) {
        if (argv[i][0] == '-' && std::isdigit(static_cast<unsigned char>(argv[i][2]))) {
            if (argv[i][1] == 'n') gotoLine = std::atoi(argv[i] + 2);
            if (argv[i][1] == 'c') gotoColumn = std::atoi(argv[i] + 2);
        }
    }
    if (gotoLine > 0) window.gotoLineColumn(gotoLine, gotoColumn);
    if (loadingTime) std::fprintf(stderr, "[quill] carregamento: %lld ms\n", static_cast<long long>(loadTimer.elapsed()));
    if (smoke) {
        QTimer::singleShot(0, &app, &QCoreApplication::quit);
    }
    return app.exec();
}

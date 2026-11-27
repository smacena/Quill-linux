// Ponto de entrada do Quill para Linux.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include <QApplication>
#include <QTimer>
#include <cstring>

#include "MainWindow.h"
#include "SelfTest.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    // --selftest: roda o autoteste e sai com o resultado.
    if (argc > 1 && std::strcmp(argv[1], "--selftest") == 0) {
        return runSelfTest();
    }

    // --smoke: abre a janela e fecha logo em seguida (usado pelo teste de fumaça).
    const bool smoke = argc > 1 && std::strcmp(argv[1], "--smoke") == 0;

    MainWindow window;
    window.show();
    for (int i = 1; i < argc; ++i) {
        if (argv[i][0] != '-') window.openFile(QString::fromLocal8Bit(argv[i]));
    }
    if (smoke) {
        QTimer::singleShot(0, &app, &QCoreApplication::quit);
    }
    return app.exec();
}

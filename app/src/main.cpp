// Ponto de entrada do Quill para Linux.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include <QApplication>
#include <QTimer>
#include <cstring>

#include "MainWindow.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    // --smoke: abre a janela e fecha logo em seguida (usado pelo teste de fumaça).
    const bool smoke = argc > 1 && std::strcmp(argv[1], "--smoke") == 0;

    MainWindow window;
    window.show();
    if (smoke) {
        QTimer::singleShot(0, &app, &QCoreApplication::quit);
    }
    return app.exec();
}

// Janela principal do Quill para Linux.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include "MainWindow.h"

#include "ScintillaEditBase.h"

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent), editor_(new ScintillaEditBase(this)) {
    setWindowTitle("Quill");
    resize(900, 600);
    setCentralWidget(editor_);
}

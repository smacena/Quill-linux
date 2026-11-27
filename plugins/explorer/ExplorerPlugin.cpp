// Explorer para o Quill: janela com a árvore de arquivos, que abre o arquivo com duplo clique.
//
// Equivalente do Light Explorer do Notepad++ (reescrito, sem copiar o código original, que não tem licença).
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include <QComboBox>
#include <QDialog>
#include <QDir>
#include <QFileInfo>
#include <QFileSystemModel>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QPointer>
#include <QPushButton>
#include <QTreeView>
#include <QVBoxLayout>

#include <string>

#include "../common/PluginHelpers.h"

namespace {

NppData g_nppData;
constexpr int kCount = 5;
FuncItem g_funcs[kCount];

class ExplorerWindow : public QDialog {
public:
    ExplorerWindow() : QDialog(nullptr) {
        setWindowTitle("Explorer");
        resize(380, 560);
        model_ = new QFileSystemModel(this);
        model_->setRootPath(QDir::rootPath());
        tree_ = new QTreeView(this);
        tree_->setObjectName("explorerTree");
        tree_->setModel(model_);
        for (int c = 1; c < 4; ++c) tree_->hideColumn(c);
        tree_->setHeaderHidden(true);
        path_ = new QLineEdit(this);
        filter_ = new QComboBox(this);
        filter_->setEditable(true);
        filter_->addItems({"*", "*.txt", "*.c *.cpp *.h *.hpp", "*.py", "*.md", "*.xml *.json"});
        QPushButton* up = new QPushButton("Up", this);
        QPushButton* here = new QPushButton("Current file folder", this);
        QHBoxLayout* top = new QHBoxLayout;
        top->addWidget(path_, 1);
        top->addWidget(up);
        QVBoxLayout* layout = new QVBoxLayout(this);
        layout->addLayout(top);
        layout->addWidget(tree_, 1);
        QHBoxLayout* bottom = new QHBoxLayout;
        bottom->addWidget(here);
        bottom->addWidget(filter_, 1);
        layout->addLayout(bottom);
        connect(path_, &QLineEdit::returnPressed, this, [this]() { setRoot(path_->text()); });
        connect(up, &QPushButton::clicked, this, [this]() { setRoot(QFileInfo(root_).absolutePath()); });
        connect(here, &QPushButton::clicked, this, [this]() { syncWithDocument(); });
        connect(filter_, &QComboBox::editTextChanged, this, [this](const QString& text) {
            model_->setNameFilters(text.split(' ', Qt::SkipEmptyParts));
            model_->setNameFilterDisables(false);
        });
        connect(tree_, &QTreeView::doubleClicked, this, [this](const QModelIndex& index) {
            const QString file = model_->filePath(index);
            if (model_->isDir(index)) return;
            const std::wstring wide = quill::utf8_to_wide(file.toStdString());
            SendMessage(g_nppData._nppHandle, NPPM_DOOPEN, 0, reinterpret_cast<LPARAM>(wide.c_str()));
        });
        syncWithDocument();
    }

    void setRoot(const QString& dir) {
        if (!QFileInfo(dir).isDir()) return;
        root_ = QDir(dir).absolutePath();
        tree_->setRootIndex(model_->setRootPath(root_));
        path_->setText(root_);
    }

    void syncWithDocument() {
        const std::string current = qp::currentPath(g_nppData);
        setRoot(current.empty() ? QDir::homePath() : QFileInfo(QString::fromStdString(current)).absolutePath());
    }

    QString root() const { return root_; }

private:
    QFileSystemModel* model_ = nullptr;
    QTreeView* tree_ = nullptr;
    QLineEdit* path_ = nullptr;
    QComboBox* filter_ = nullptr;
    QString root_;
};

QPointer<ExplorerWindow> g_window;

void showExplorer() {
    if (!g_window) g_window = new ExplorerWindow;
    g_window->show();
    g_window->raise();
}

void followCurrent() {
    showExplorer();
    g_window->syncWithDocument();
}

void about() {
    qp::message(g_nppData, "Explorer\nÁrvore de arquivos; duplo clique abre o arquivo no Quill.", "Explorer");
}

FuncItem* funcs() {
    static bool ready = false;
    if (!ready) {
        const struct { const wchar_t* name; PFUNCPLUGINCMD func; } items[kCount] = {
            {L"Show Explorer", showExplorer}, {L"Go to the current file folder", followCurrent}, {L"-SEPARATOR-", nullptr}, {L"About", about},
            {L"-SEPARATOR-", nullptr}};
        for (int i = 0; i < kCount; ++i) qp::setItem(g_funcs[i], items[i].name, items[i].func);
        ready = true;
    }
    return g_funcs;
}

}  // namespace

QUILL_PLUGIN_BASE_EXPORTS(L"Explorer", kCount - 1, funcs)

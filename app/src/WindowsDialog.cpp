// Janela "Windows...", ordenação das abas, painel de caracteres e Ctrl+Tab por ordem de uso.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include "MainWindow.h"
#include "Preferences.h"
#include "ScintillaEditBase.h"

#include <QCollator>
#include <QDialog>
#include <QDockWidget>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLocale>
#include <QPushButton>
#include <QTabBar>
#include <QTabWidget>
#include <QTableWidget>
#include <QVBoxLayout>

#include <algorithm>

#include "Scintilla.h"
#include "Notepad_plus_msgs.h"

// Ordena as abas da vista principal. key: 0 nome, 1 caminho, 2 tipo (extensão), 3 tamanho, 4 data de modificação.
void MainWindow::sortTabs(int key, bool ascending) {
    struct Row { ScintillaEditBase* editor; QString name, path, type; qint64 size, time; };
    std::vector<Row> rows;
    for (int i = 0; i < tabs_->count(); ++i) {
        ScintillaEditBase* e = editorAt(i);
        const Document* d = documentFor(e);
        if (!e || !d) continue;
        const QString path = QString::fromStdString(d->path);
        const QFileInfo info(path);
        rows.push_back({e, !path.isEmpty() ? info.fileName() : (d->untitledName.empty() ? tr("Untitled %1").arg(d->untitled) : QString::fromStdString(d->untitledName)), path, info.suffix().toLower(), e->send(SCI_GETLENGTH, 0, 0),
                        info.exists() ? info.lastModified().toSecsSinceEpoch() : 0});
    }
    QCollator collator;
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    std::stable_sort(rows.begin(), rows.end(), [&](const Row& a, const Row& b) {
        int c = 0;
        switch (key) {
            case 1: c = collator.compare(a.path, b.path); break;
            case 2: c = collator.compare(a.type, b.type); break;
            case 3: c = a.size < b.size ? -1 : a.size > b.size ? 1 : 0; break;
            case 4: c = a.time < b.time ? -1 : a.time > b.time ? 1 : 0; break;
            default: c = collator.compare(a.name, b.name);
        }
        return ascending ? c < 0 : c > 0;
    });
    ScintillaEditBase* current = currentEditor();
    for (int target = 0; target < static_cast<int>(rows.size()); ++target) {
        const int from = tabs_->indexOf(rows[static_cast<size_t>(target)].editor);
        if (from >= 0 && from != target) tabs_->tabBar()->moveTab(from, target);
    }
    if (current) tabs_->setCurrentWidget(current);
    notifyPlugins(NPPN_DOCORDERCHANGED);
}

// Janela "Windows...": todos os documentos das duas vistas, com ações sobre os escolhidos.
void MainWindow::showWindowsDialog() {
    QDialog dialog(this);
    dialog.setWindowTitle(tr("Windows"));
    dialog.resize(640, 420);
    QTableWidget* table = new QTableWidget(0, 4, &dialog);
    table->setObjectName("windowsTable");
    table->setHorizontalHeaderLabels({tr("Name"), tr("Path"), tr("Type"), tr("Size")});
    table->horizontalHeader()->setStretchLastSection(true);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::ExtendedSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    auto fill = [this, table]() {
        table->setRowCount(0);
        for (int pass = 0; pass < 2; ++pass) {
            QTabWidget* tabs = pass == 0 ? tabs_ : subTabs_;
            for (int i = 0; tabs && i < tabs->count(); ++i) {
                ScintillaEditBase* e = qobject_cast<ScintillaEditBase*>(tabs->widget(i));
                const Document* d = documentFor(e);
                if (!e || !d) continue;
                const int row = table->rowCount();
                table->insertRow(row);
                const QString path = QString::fromStdString(d->path);
                QTableWidgetItem* name = new QTableWidgetItem(tabs->tabText(i));
                name->setData(Qt::UserRole, QVariant::fromValue(reinterpret_cast<quintptr>(e)));
                table->setItem(row, 0, name);
                table->setItem(row, 1, new QTableWidgetItem(path));
                table->setItem(row, 2, new QTableWidgetItem(QString::fromStdString(d->language)));
                table->setItem(row, 3, new QTableWidgetItem(QString::number(e->send(SCI_GETLENGTH, 0, 0))));
            }
        }
    };
    fill();
    auto selected = [table]() {
        QList<ScintillaEditBase*> out;
        for (QTableWidgetItem* item : table->selectedItems()) {
            if (item->column() == 0) out.append(reinterpret_cast<ScintillaEditBase*>(item->data(Qt::UserRole).value<quintptr>()));
        }
        return out;
    };
    QPushButton* activate = new QPushButton(tr("Activate"), &dialog);
    QPushButton* save = new QPushButton(tr("Save"), &dialog);
    QPushButton* close = new QPushButton(tr("Close window(s)"), &dialog);
    QPushButton* sort = new QPushButton(tr("Sort tabs by name"), &dialog);
    QPushButton* done = new QPushButton(tr("OK"), &dialog);
    connect(activate, &QPushButton::clicked, &dialog, [this, selected, &dialog]() {
        const auto list = selected();
        if (list.isEmpty()) return;
        ScintillaEditBase* e = list.first();
        QTabWidget* tabs = tabsOf(e);
        tabs->setCurrentWidget(e);
        activeSub_ = tabs == subTabs_;
        e->setFocus();
        dialog.accept();
    });
    connect(save, &QPushButton::clicked, &dialog, [this, selected]() {
        for (ScintillaEditBase* e : selected()) {
            tabsOf(e)->setCurrentWidget(e);
            saveCurrent();
        }
    });
    connect(close, &QPushButton::clicked, &dialog, [this, selected, fill]() {
        for (ScintillaEditBase* e : selected()) {
            QTabWidget* tabs = tabsOf(e);
            const int index = tabs->indexOf(e);
            if (tabs == tabs_) closeTab(index); else closeSubTab(index);
        }
        fill();
    });
    connect(sort, &QPushButton::clicked, &dialog, [this, fill]() { sortTabs(0, true); fill(); });
    connect(done, &QPushButton::clicked, &dialog, &QDialog::accept);
    QHBoxLayout* buttons = new QHBoxLayout;
    for (QPushButton* b : {activate, save, close, sort}) buttons->addWidget(b);
    buttons->addStretch();
    buttons->addWidget(done);
    QVBoxLayout* layout = new QVBoxLayout(&dialog);
    layout->addWidget(table);
    layout->addLayout(buttons);
    dialog.exec();
}

// Painel de caracteres (tabela ASCII): duplo clique insere o caractere no documento.
void MainWindow::createCharacterPanel() {
    charDock_ = new QDockWidget(tr("Character Panel"), this);
    charDock_->setObjectName(QStringLiteral("characterPanel"));
    QTableWidget* table = new QTableWidget(256, 4, charDock_);
    table->setObjectName("characterTable");
    table->setHorizontalHeaderLabels({tr("Value"), tr("Hex"), tr("Character"), tr("HTML")});
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->verticalHeader()->hide();
    static const char* control[] = {"NUL", "SOH", "STX", "ETX", "EOT", "ENQ", "ACK", "BEL", "BS", "HT", "LF", "VT", "FF", "CR", "SO", "SI",
                                    "DLE", "DC1", "DC2", "DC3", "DC4", "NAK", "SYN", "ETB", "CAN", "EM", "SUB", "ESC", "FS", "GS", "RS", "US"};
    for (int v = 0; v < 256; ++v) {
        table->setItem(v, 0, new QTableWidgetItem(QString::number(v)));
        table->setItem(v, 1, new QTableWidgetItem(QString("%1").arg(v, 2, 16, QChar('0')).toUpper()));
        QString text = v < 32 ? QString::fromLatin1(control[v]) : v == 127 ? "DEL" : v < 160 && v >= 128 ? QString() : QString(QChar(v));
        table->setItem(v, 2, new QTableWidgetItem(text));
        table->setItem(v, 3, new QTableWidgetItem(v >= 32 && v != 127 && !(v >= 128 && v < 160) ? QString("&#%1;").arg(v) : QString()));
    }
    connect(table, &QTableWidget::cellDoubleClicked, this, [this](int row, int) {
        ScintillaEditBase* e = currentEditor();
        if (!e) return;
        const QByteArray bytes = row < 128 ? QByteArray(1, static_cast<char>(row)) : QString(QChar(row)).toUtf8();  // 128 a 255: Latin-1 em UTF-8
        e->send(SCI_REPLACESEL, 0, reinterpret_cast<intptr_t>(bytes.constData()));
    });
    charDock_->setWidget(table);
    addDockWidget(Qt::RightDockWidgetArea, charDock_);
    charDock_->hide();
}

// Ctrl+Tab por ordem de uso: cada aperto vai ao documento usado antes; sem apertar por um instante, a ordem recomeça.
void MainWindow::switchTabByUse(bool forward) {
    if (!Prefs::flag("docSwitcherMRU")) {
        const int n = tabs_->count();
        if (n) tabs_->setCurrentIndex((tabs_->currentIndex() + (forward ? 1 : n - 1)) % n);
        return;
    }
    // Remove da lista os editores que sumiram e põe o atual na frente.
    mru_.erase(std::remove_if(mru_.begin(), mru_.end(), [this](ScintillaEditBase* e) { return tabs_->indexOf(e) < 0; }), mru_.end());
    for (int i = 0; i < tabs_->count(); ++i) {
        ScintillaEditBase* e = editorAt(i);
        if (std::find(mru_.begin(), mru_.end(), e) == mru_.end()) mru_.push_back(e);
    }
    if (mru_.size() < 2) return;
    if (!mruTimer_.isValid() || mruTimer_.elapsed() > 900) mruCursor_ = 0;
    mruTimer_.restart();
    const int n = static_cast<int>(mru_.size());
    mruCursor_ = (mruCursor_ + (forward ? 1 : n - 1)) % n;
    ScintillaEditBase* target = mru_[static_cast<size_t>(mruCursor_)];
    mruSwitching_ = true;
    tabs_->setCurrentWidget(target);
    mruSwitching_ = false;
}

void MainWindow::noteUsed(ScintillaEditBase* editor) {
    if (!editor || mruSwitching_) return;
    mru_.erase(std::remove(mru_.begin(), mru_.end(), editor), mru_.end());
    mru_.insert(mru_.begin(), editor);
}

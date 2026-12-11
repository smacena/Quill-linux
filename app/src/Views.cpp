// Duas vistas: o documento pode ir para a outra vista (outra pilha de abas ao lado), ser clonado nela ou voltar.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include "MainWindow.h"
#include "ScintillaEditBase.h"
#include "Themes.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QMenu>
#include <QMenuBar>
#include <QProcess>
#include <QSettings>
#include <QSplitter>
#include <QTabWidget>

#include "Scintilla.h"
#include "menuCmdID.h"

QTabWidget* MainWindow::tabsOf(ScintillaEditBase* editor) const {
    if (subTabs_ && subTabs_->indexOf(editor) >= 0) return subTabs_;
    return tabs_;
}

bool MainWindow::subViewVisible() const { return subTabs_ && !subTabs_->isHidden() && subTabs_->count() > 0; }

// Dois editores sobre o mesmo documento do Scintilla (clones)?
bool MainWindow::sharesDocument(ScintillaEditBase* editor) const {
    const intptr_t doc = editor->send(SCI_GETDOCPOINTER, 0, 0);
    for (const auto& entry : docs_) {
        if (entry.first != editor && entry.first->send(SCI_GETDOCPOINTER, 0, 0) == doc) return true;
    }
    return false;
}

void MainWindow::setSubViewOrientation(Qt::Orientation orientation) {
    split_->setOrientation(orientation);
    QSettings("Quill", "Quill").setValue("splitOrientation", orientation == Qt::Horizontal ? 0 : 1);
}

// Leva o documento atual para a outra vista; com `clone`, deixa o original onde está e abre uma cópia sobre o mesmo documento.
// Notepad_plus::docGotoAnotherEditView (Notepad_plus.cpp): mover o único documento da vista para uma vista que não está aberta não
// faz nada; se o documento já está na outra vista (um clone), ela só é ativada, e mover ainda fecha o de cá, sem duplicar.
bool MainWindow::moveToOtherView(bool clone) {
    ScintillaEditBase* source = currentEditor();
    if (!source) return false;
    QTabWidget* from = tabsOf(source);
    QTabWidget* to = from == tabs_ ? subTabs_ : tabs_;
    if (!clone && from->count() == 1 && to == subTabs_ && !subViewVisible()) return false;
    ScintillaEditBase* shown = source;
    ScintillaEditBase* existing = nullptr;
    const intptr_t docPointer = source->send(SCI_GETDOCPOINTER, 0, 0);
    for (int i = 0; i < to->count(); ++i) {
        auto* other = qobject_cast<ScintillaEditBase*>(to->widget(i));
        if (other && other != source && other->send(SCI_GETDOCPOINTER, 0, 0) == docPointer) existing = other;
    }
    if (existing) {
        shown = existing;
        if (!clone) {
            from->removeTab(from->indexOf(source));
            docs_.erase(source);
            changeLines_.erase(source);
            source->deleteLater();
        }
    } else if (clone) {
        ScintillaEditBase* copy = new ScintillaEditBase(to);
        connectEditor(copy);
        docs_[copy] = docs_.at(source);
        copy->send(SCI_SETDOCPOINTER, 0, source->send(SCI_GETDOCPOINTER, 0, 0));
        copy->send(SCI_SETCODEPAGE, SC_CP_UTF8, 0);
        applyLexerStyles(copy);
        to->addTab(copy, QString());
        shown = copy;
    } else {
        const int index = from->indexOf(source);
        from->removeTab(index);
        to->addTab(source, QString());
    }
    to->setCurrentWidget(shown);
    updateTab(shown);
    if (to == subTabs_) subTabs_->show();
    if (from->count() == 0) {
        if (from == tabs_) newDocument();
        else subTabs_->hide();
    }
    activeSub_ = to == subTabs_;
    shown->setFocus();
    updateStatus();
    refreshDocList();
    return true;
}

bool MainWindow::closeSubTab(int index) {
    if (!subTabs_ || index < 0) return false;
    ScintillaEditBase* editor = qobject_cast<ScintillaEditBase*>(subTabs_->widget(index));
    if (!editor || !promptSaveIfDirty(editor)) return false;
    subTabs_->removeTab(index);
    docs_.erase(editor);
    changeLines_.erase(editor);
    editor->deleteLater();
    if (subTabs_->count() == 0) {
        subTabs_->hide();
        activeSub_ = false;
    }
    updateStatus();
    refreshDocList();
    return true;
}

// Alterna o foco entre as duas vistas.
void MainWindow::focusOtherView() {
    if (!subViewVisible()) return;
    activeSub_ = !activeSub_;
    if (ScintillaEditBase* e = currentEditor()) e->setFocus();
    updateStatus();
}

// Abre uma nova instância do Quill com o arquivo do documento atual; com `move`, fecha a aba aqui depois.
bool MainWindow::openInNewInstance(bool move) {
    const Document* d = documentFor(currentEditor());
    if (!d || d->path.empty()) return false;
    // Autoteste: QUILL_TEST_INSTANCE_PROGRAM troca o programa lançado por um falso; sem ele, nos testes (QUILL_HEADLESS) nada é aberto.
    const QString fake = qEnvironmentVariable("QUILL_TEST_INSTANCE_PROGRAM");
    const bool headless = std::getenv("QUILL_HEADLESS") && fake.isEmpty();
    const bool started = headless ? true
                         : QProcess::startDetached(fake.isEmpty() ? QCoreApplication::applicationFilePath() : fake,
                                                   {QStringLiteral("-multiInst"), QStringLiteral("-nosession"), QString::fromStdString(d->path)});
    if (started && move && !headless) {
        if (activeSub_) closeSubTab(subTabs_->currentIndex());
        else closeTab(tabs_->currentIndex());
    }
    return started;
}

ScintillaEditBase* MainWindow::subEditorAt(int index) const {
    return subTabs_ ? qobject_cast<ScintillaEditBase*>(subTabs_->widget(index)) : nullptr;
}

// Atalhos da direita da barra de menus (Notepad_plus.rc, fim do IDR_M30_MENU): MENUITEM "＋" IDM_FILE_NEW, POPUP "▼" com o item
// "Recent Window" (IDM_DROPLIST_LIST, desligado; WindowsMenu::initPopupMenu o troca pela lista dos documentos da vista atual,
// IDM_DROPLIST_MRU_FIRST + posição) e MENUITEM "✕" IDM_FILE_CLOSE. Preferências > Geral > hideMenuRightShortcuts os esconde
// (NPPM_INTERNAL_HIDEMENURIGHTSHORTCUTS). O Qt não alinha itens da barra à direita: eles ficam depois do "?".
void MainWindow::createMenuBarShortcuts() {
    QAction* plus = menuBar()->addAction(QStringLiteral("\uFF0B"));
    connect(plus, &QAction::triggered, this, [this]() { if (QAction* a = idmAction(IDM_FILE_NEW)) a->trigger(); });
    QMenu* drop = new QMenu(QStringLiteral("\u25BC"), this);
    dropListPlaceholder_ = drop->addAction(tr("Recent Window"));
    dropListPlaceholder_->setEnabled(false);
    menuBar()->addMenu(drop);
    connect(drop, &QMenu::aboutToShow, this, [this, drop]() { fillDropList(drop); });
    QAction* close = menuBar()->addAction(QStringLiteral("\u2715"));
    connect(close, &QAction::triggered, this, [this]() { if (QAction* a = idmAction(IDM_FILE_CLOSE)) a->trigger(); });
}

bool MainWindow::isMenuBarShortcut(const QAction* action) {
    const QString t = action->text();
    return t == QStringLiteral("\uFF0B") || t == QStringLiteral("\u25BC") || t == QStringLiteral("\u2715");
}

// WindowsMenu::initPopupMenu (WindowsDlg.cpp) para o menu "▼": um item por aba da vista atual, com BuildMenuFileName(60, pos,
// nome, false) ("&" e o nome do arquivo, "new N" sem arquivo), "*" se alterado e a marca na aba atual; escolher ativa a aba.
void MainWindow::fillDropList(QMenu* menu) {
    for (QAction* a : dropListItems_) { menu->removeAction(a); a->deleteLater(); }
    dropListItems_.clear();
    if (dropListPlaceholder_) dropListPlaceholder_->setVisible(false);  // o original apaga o item "Recent Window"
    ScintillaEditBase* current = currentEditor();
    QTabWidget* tw = current ? tabsOf(current) : tabs_;
    for (int i = 0; i < tw->count(); ++i) {
        ScintillaEditBase* e = qobject_cast<ScintillaEditBase*>(tw->widget(i));
        const Document* d = e ? documentFor(e) : nullptr;
        if (!d) continue;
        QString name = !d->path.empty() ? QFileInfo(QString::fromStdString(d->path)).fileName()
                       : !d->untitledName.empty() ? QString::fromStdString(d->untitledName) : tr("new %1").arg(d->untitled);
        if (name.size() > 60) name = QStringLiteral("...") + name.right(57);  // PathCompactPathEx com 60 caracteres
        if (d->dirty) name += QLatin1Char('*');
        QAction* a = menu->addAction(QStringLiteral("&") + QString(name).replace(QLatin1Char('&'), QStringLiteral("&&")));
        a->setCheckable(true);
        a->setChecked(i == tw->currentIndex());
        connect(a, &QAction::triggered, this, [tw, e]() {
            const int at = tw->indexOf(e);
            if (at >= 0) { tw->setCurrentIndex(at); e->setFocus(); }
        });
        dropListItems_ << a;
    }
}

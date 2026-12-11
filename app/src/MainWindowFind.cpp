// Janela Localizar com abas (Localizar, Substituir, em arquivos, em projetos, Marcar) ligada aos editores.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include "MainWindow.h"

#include <QClipboard>
#include <QDockWidget>
#include <QFileInfo>
#include <QGuiApplication>
#include <QMessageBox>
#include <QSettings>
#include <QStatusBar>
#include <QTimer>

#include "FindDialog.h"
#include "FindOps.h"
#include "Languages.h"
#include "ProjectPanel.h"
#include "Preferences.h"
#include "Scintilla.h"
#include "ScintillaEditBase.h"
#include "Udl.h"

void MainWindow::findInFiles() { showFindDialog(FindDialog::FindInFilesTab); }

FindOptions MainWindow::currentFindOptions() {
    if (findDialog_) {
        lastFind_.text = findDialog_->searchMode() == 0 ? findDialog_->findText().toStdString() : findDialog_->findText().toStdString();
        lastFind_.matchCase = findDialog_->matchCase();
        lastFind_.wholeWord = findDialog_->wholeWord();
        lastFind_.wrap = findDialog_->wrap();
        lastFind_.extended = findDialog_->searchMode() == 1;
        lastFind_.regex = findDialog_->searchMode() == 2;
        lastFind_.dotMatchesNewline = findDialog_->dotMatchesNewline();
        const bool ranged = findDialog_->inSelection() && findRangeEnd_ > findRangeStart_;
        lastFind_.rangeStart = ranged ? findRangeStart_ : -1;
        lastFind_.rangeEnd = ranged ? findRangeEnd_ : -1;
    }
    return lastFind_;
}

namespace {

// Texto da linha sem o fim de linha.
QByteArray lineBytes(ScintillaEditBase* e, intptr_t line) {
    const intptr_t length = e->send(SCI_LINELENGTH, static_cast<uintptr_t>(line), 0);
    QByteArray bytes(static_cast<int>(length), '\0');
    e->send(SCI_GETLINE, static_cast<uintptr_t>(line), reinterpret_cast<intptr_t>(bytes.data()));
    while (bytes.endsWith('\n') || bytes.endsWith('\r')) bytes.chop(1);
    return bytes;
}

}  // namespace

// Resultados de Localizar tudo (no documento atual ou em todos os abertos) vão para o painel de resultados.
void MainWindow::findAllIn(const QList<ScintillaEditBase*>& editors, const FindOptions& options) {
    if (!resultsPanel_ || options.text.empty()) return;
    resultsPanel_->begin(QString::fromStdString(options.text));
    int total = 0, withHits = 0;
    for (ScintillaEditBase* e : editors) {
        const auto matches = FindOps::allMatches(e, options);
        if (matches.empty()) continue;
        FindInFiles::FileHits fh;
        const auto it = docs_.find(e);
        fh.path = it != docs_.end() && !it->second.path.empty() ? QString::fromStdString(it->second.path)
                                                                : tr("new %1").arg(it != docs_.end() ? it->second.untitled : 0);
        for (const auto& m : matches) {
            const intptr_t line = e->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(m.first), 0);
            const intptr_t lineStart = e->send(SCI_POSITIONFROMLINE, static_cast<uintptr_t>(line), 0);
            const QByteArray text = lineBytes(e, line);
            FindInFiles::Hit hit;
            hit.line = static_cast<int>(line) + 1;
            hit.text = QString::fromUtf8(text);
            const int startBytes = static_cast<int>(m.first - lineStart);
            hit.start = QString::fromUtf8(text.left(startBytes)).length();
            const int lenBytes = static_cast<int>(qMin<intptr_t>(m.second - m.first, text.size() - startBytes));
            hit.length = qMax(0, QString::fromUtf8(text.mid(startBytes, lenBytes)).length());
            fh.hits.append(hit);
        }
        total += fh.hits.size();
        ++withHits;
        resultsPanel_->addFile(fh);
    }
    resultsPanel_->end(total, withHits, editors.size(), false);
    resultsDock_->show();
    resultsDock_->raise();
}

int MainWindow::replaceAllIn(ScintillaEditBase* editor, const FindOptions& options, const std::string& replacement) {
    return FindOps::replaceAll(editor, options, replacement);
}

void MainWindow::replaceAllInOpened() {
    // FindReplaceDlg.cpp (replaceInOpenDocsConfirmCheck): com confirmReplaceInAllOpenDocs, pergunta antes (OK/Cancelar, Cancelar é o padrão).
    if (Prefs::flag("confirmReplaceInAllOpenDocs")) {
        QMessageBox box(QMessageBox::Question, tr("Are you sure?"), tr("Are you sure you want to replace all occurrences in all open documents?"),
                        QMessageBox::Ok | QMessageBox::Cancel, this);
        box.setDefaultButton(QMessageBox::Cancel);
        if (box.exec() != QMessageBox::Ok) return;
    }
    FindOptions o = currentFindOptions();
    o.rangeStart = o.rangeEnd = -1;  // em todos os documentos, o intervalo não vale
    int total = 0;
    for (int pass = 0; pass < 2; ++pass) {
        QTabWidget* tabs = pass == 0 ? tabs_ : subTabs_;
        for (int i = 0; tabs && i < tabs->count(); ++i) {
            if (auto* e = qobject_cast<ScintillaEditBase*>(tabs->widget(i))) {
                if (e->send(SCI_GETREADONLY, 0, 0)) continue;
                total += replaceAllIn(e, o, findDialog_->replaceText().toStdString());
            }
        }
    }
    findDialog_->setStatus(tr("Replace All in All Opened Documents: %1 occurrences were replaced").arg(total));
}

// Notepad_plus.cpp (replaceInFiles, findInFiles, findInFinderFiles): sem FiF_ignoreunsavedChangesInOpenedFiles (padrão; Preferências >
// Pesquisa, "Find in Files: Prefer on-disk file content over open buffers"), arquivo aberto é procurado no documento, com as alterações
// não salvas, e na substituição é trocado no documento e salvo (MainFileManager.saveBuffer). Ligada, vale o conteúdo do disco.
void MainWindow::fillOpenTexts(FindInFiles::Options& o) const {
    if (Prefs::flag("FiF_ignoreunsavedChangesInOpenedFiles")) return;
    for (const auto& entry : docs_) {
        if (entry.second.path.empty()) continue;
        const QString key = QFileInfo(QString::fromStdString(entry.second.path)).canonicalFilePath();
        if (key.isEmpty() || o.openTexts.contains(key)) continue;
        o.openTexts.insert(key, documentText(entry.first));
    }
}

void MainWindow::startFindInFiles(bool replace) {
    FindInFiles::Options o;
    o.text = findDialog_->findText();
    o.replacement = findDialog_->replaceText();
    o.directory = findDialog_->directory();
    o.filters = findDialog_->filters();
    o.matchCase = findDialog_->matchCase();
    o.wholeWord = findDialog_->wholeWord();
    o.regex = findDialog_->searchMode() == 2;
    o.subfolders = findDialog_->subfolders();
    o.hidden = findDialog_->hiddenFolders();
    if (replace && QMessageBox::question(findDialog_, tr("Replace in Files"),
                                         tr("Replace \"%1\" with \"%2\" in the files of %3? This cannot be undone.")
                                             .arg(o.text, o.replacement, o.directory)) != QMessageBox::Yes) {
        return;
    }
    fillOpenTexts(o);
    findRunner_->start(o, replace);
}

// Localizar em projetos: uma busca por painel de projeto marcado, uma depois da outra.
void MainWindow::startFindInProjects(bool replace) {
    projectQueue_.clear();
    for (int index : findDialog_->checkedProjects()) {
        if (!projectPanel_[index] || projectPanel_[index]->files().isEmpty()) continue;
        FindInFiles::Options o;
        o.text = findDialog_->findText();
        o.replacement = findDialog_->replaceText();
        o.directory = QFileInfo(projectPanel_[index]->workspacePath()).absolutePath();
        o.files = projectPanel_[index]->files();
        o.filters = findDialog_->filters();
        o.matchCase = findDialog_->matchCase();
        o.wholeWord = findDialog_->wholeWord();
        o.regex = findDialog_->searchMode() == 2;
        fillOpenTexts(o);
        projectQueue_.append({o, replace});
    }
    if (projectQueue_.isEmpty()) {
        findDialog_->setStatus(tr("Choose a project panel with a folder."));
        return;
    }
    if (replace && QMessageBox::question(findDialog_, tr("Replace in Projects"),
                                         tr("Replace \"%1\" with \"%2\" in the selected projects? This cannot be undone.")
                                             .arg(findDialog_->findText(), findDialog_->replaceText())) != QMessageBox::Yes) {
        projectQueue_.clear();
        return;
    }
    runProjectSearchQueue();
}

void MainWindow::runProjectSearchQueue() {
    if (projectQueue_.isEmpty() || findRunner_->running()) return;
    const auto next = projectQueue_.takeFirst();
    findRunner_->start(next.first, next.second);
}

void MainWindow::showFindDialog(int tab) {
    if (!findDialog_) {
        findDialog_ = new FindDialog(this);
        findRunner_ = new FindInFiles::Runner(resultsPanel_, this);
        findRunner_->replaceOpen = [this](const QString& path, const FindInFiles::Options& o) {
            for (auto& entry : docs_) {
                if (entry.second.path.empty() || QFileInfo(QString::fromStdString(entry.second.path)).canonicalFilePath() != QFileInfo(path).canonicalFilePath()) continue;
                ScintillaEditBase* e = entry.first;
                FindOptions fo;
                fo.text = o.text.toStdString();
                fo.matchCase = o.matchCase;
                fo.wholeWord = o.wholeWord;
                fo.regex = o.regex;
                const int n = e->send(SCI_GETREADONLY, 0, 0) ? 0 : replaceAllIn(e, fo, o.replacement.toStdString());
                if (n > 0) saveEditor(e, entry.second.path);
                return n;
            }
            return 0;
        };
        connect(findRunner_, &FindInFiles::Runner::statusChanged, this, [this](const QString& t) { findDialog_->setStatus(t); });
        connect(findRunner_, &FindInFiles::Runner::runningChanged, this, [this](bool on) {
            findDialog_->setBusy(on);
            if (!on) QTimer::singleShot(0, this, [this]() { runProjectSearchQueue(); });
        });
        connect(findRunner_, &FindInFiles::Runner::resultsShown, this, [this]() {
            resultsDock_->show();
            resultsDock_->raise();
        });
        connect(findDialog_, &FindDialog::stopRequested, this, [this]() { projectQueue_.clear(); findRunner_->stop(); });
        connect(findDialog_, &FindDialog::findInFilesRequested, this, [this](bool replace) { startFindInFiles(replace); });
        connect(findDialog_, &FindDialog::findInProjectsRequested, this, [this](bool replace) { startFindInProjects(replace); });
        connect(findDialog_, &FindDialog::followRequested, this, [this]() {
            const Document* d = documentFor(currentEditor());
            if (d && !d->path.empty()) findDialog_->setDirectory(QFileInfo(QString::fromStdString(d->path)).absolutePath());
        });
        connect(findDialog_, &FindDialog::findNextRequested, this, [this]() {
            ScintillaEditBase* e = currentEditor();
            if (!e) return;
            const FindOptions o = currentFindOptions();
            const bool found = findDialog_->backward() ? FindOps::findPrev(e, o) : FindOps::findNext(e, o);
            findDialog_->setStatus(found ? QString() : tr("Find: Can't find the text \"%1\"").arg(findDialog_->findText()));
            if (!found) alertSound();  // FindReplaceDlg::setStatusbarMessage(FSNotFound): MessageBeep salvo muteSounds
        });
        connect(findDialog_, &FindDialog::replaceRequested, this, [this]() {
            ScintillaEditBase* e = currentEditor();
            if (!e) return;
            const FindOptions o = currentFindOptions();
            const bool stops = Prefs::flag("replaceStopsWithoutFindingNext");  // Parameters.cpp: replaceStopsWithoutFindingNext
            if (findDialog_->backward()) {
                // Substitui a seleção se for o termo e volta ao anterior.
                const bool replaced = FindOps::replaceOne(e, o, findDialog_->replaceText().toStdString(), !stops);
                if (!(stops && replaced)) FindOps::findPrev(e, o);
            } else {
                const bool replaced = FindOps::replaceOne(e, o, findDialog_->replaceText().toStdString(), !stops);
                if (stops && replaced) findDialog_->setStatus(tr("Replace: 1 occurrence was replaced."));
            }
        });
        connect(findDialog_, &FindDialog::replaceAllRequested, this, [this]() {
            ScintillaEditBase* e = currentEditor();
            if (!e) return;
            const intptr_t before = e->send(SCI_GETLENGTH, 0, 0);
            const int n = FindOps::replaceAll(e, currentFindOptions(), findDialog_->replaceText().toStdString());
            if (findRangeEnd_ > findRangeStart_) findRangeEnd_ += e->send(SCI_GETLENGTH, 0, 0) - before;
            findDialog_->setStatus(tr("Replace All: %1 occurrences were replaced").arg(n));
        });
        connect(findDialog_, &FindDialog::replaceAllOpenedRequested, this, [this]() { replaceAllInOpened(); });
        connect(findDialog_, &FindDialog::countRequested, this, [this]() {
            ScintillaEditBase* e = currentEditor();
            if (!e) return;
            const int n = FindOps::countMatches(e, currentFindOptions());
            findDialog_->setStatus(tr("Count: %1 match(es)").arg(n));
        });
        connect(findDialog_, &FindDialog::findAllCurrentRequested, this, [this]() {
            if (ScintillaEditBase* e = currentEditor()) {
                FindOptions o = currentFindOptions();
                findAllIn({e}, o);
                findDialog_->setStatus(tr("Find All: %1 match(es) in the current document").arg(FindOps::countMatches(e, o)));
            if (!Prefs::flag("findDlgAlwaysVisible")) findDialog_->hide();
            }
        });
        connect(findDialog_, &FindDialog::findAllOpenedRequested, this, [this]() {
            QList<ScintillaEditBase*> all;
            for (int pass = 0; pass < 2; ++pass) {
                QTabWidget* tabs = pass == 0 ? tabs_ : subTabs_;
                for (int i = 0; tabs && i < tabs->count(); ++i) if (auto* e = qobject_cast<ScintillaEditBase*>(tabs->widget(i))) all << e;
            }
            FindOptions o = currentFindOptions();
            o.rangeStart = o.rangeEnd = -1;
            findAllIn(all, o);
            findDialog_->setStatus(tr("Find All: search finished in %1 opened documents").arg(all.size()));
            if (!Prefs::flag("findDlgAlwaysVisible")) findDialog_->hide();
        });
        connect(findDialog_, &FindDialog::markAllRequested, this, [this]() {
            ScintillaEditBase* e = currentEditor();
            if (!e) return;
            const FindOptions o = currentFindOptions();
            if (findDialog_->purgeForEachSearch()) FindOps::unmarkAll(e, FindOps::kDefaultMarkStyle);
            FindOps::markAll(e, o, FindOps::kDefaultMarkStyle);
            const auto matches = FindOps::allMatches(e, o);
            if (findDialog_->bookmarkLine()) {
                for (const auto& m : matches) e->send(SCI_MARKERADD, static_cast<uintptr_t>(e->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(m.first), 0)), 1);
            }
            findDialog_->setStatus(tr("Mark: %1 match(es)").arg(matches.size()));
        });
        connect(findDialog_, &FindDialog::clearMarksRequested, this, [this]() {
            if (ScintillaEditBase* e = currentEditor()) FindOps::unmarkAll(e, FindOps::kDefaultMarkStyle);
        });
        connect(findDialog_, &FindDialog::copyMarkedRequested, this, [this]() {
            if (ScintillaEditBase* e = currentEditor()) {
                QGuiApplication::clipboard()->setText(QString::fromStdString(FindOps::markedText(e, FindOps::kDefaultMarkStyle)));
                findDialog_->setStatus(tr("Marked text copied to the clipboard."));
            }
        });
        connect(findDialog_, &FindDialog::inSelectionToggled, this, [this](bool on) {
            findRangeStart_ = findRangeEnd_ = -1;
            if (!on) return;
            if (ScintillaEditBase* e = currentEditor()) {
                findRangeStart_ = e->send(SCI_GETSELECTIONSTART, 0, 0);
                findRangeEnd_ = e->send(SCI_GETSELECTIONEND, 0, 0);
            }
        });
    }
    // Preferências > Pesquisa: o termo selecionado (uma linha) vai para o campo de busca.
    if (ScintillaEditBase* e = currentEditor()) {
        const intptr_t s = e->send(SCI_GETSELECTIONSTART, 0, 0);
        const intptr_t t = e->send(SCI_GETSELECTIONEND, 0, 0);
        if (s == t && Prefs::flag("selectWordUnderCaret")) {  // sem seleção: a palavra sob o cursor
            const intptr_t caret = e->send(SCI_GETCURRENTPOS, 0, 0);
            e->send(SCI_SETSEL, static_cast<uintptr_t>(e->send(SCI_WORDSTARTPOSITION, static_cast<uintptr_t>(caret), 1)), e->send(SCI_WORDENDPOSITION, static_cast<uintptr_t>(caret), 1));
        }
        const intptr_t s2 = e->send(SCI_GETSELECTIONSTART, 0, 0);
        const intptr_t t2 = e->send(SCI_GETSELECTIONEND, 0, 0);
        if (t2 > s2 && t2 - s2 < Prefs::number("fillFindWhatThreshold") && QSettings("Quill", "Quill").value("fillFindWithSelection", true).toBool()) {
            std::vector<char> buf(static_cast<size_t>(t2 - s2) + 1, '\0');
            e->send(SCI_GETSELTEXT, 0, reinterpret_cast<intptr_t>(buf.data()));
            const std::string selected(buf.data());
            if (selected.find('\n') == std::string::npos && selected.find('\r') == std::string::npos) {
                findDialog_->setFindText(QString::fromUtf8(selected.c_str()));
            }
        }
        const int autoMin = Prefs::number("inSelectionAutocheckThreshold");  // seleção grande de várias linhas: marca "Na seleção"
        const bool multiLine = e->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(t2), 0) != e->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(s2), 0);
        findDialog_->setInSelection(autoMin > 0 && multiLine && t2 - s2 >= autoMin && (tab == FindDialog::FindTab || tab == FindDialog::ReplaceTab || tab == FindDialog::MarkTab));
        const Document* d = documentFor(e);
        if (tab == FindDialog::FindInFilesTab && d && !d->path.empty() && Prefs::flag("fillDirFieldFromActiveDoc") && (findDialog_->followCurrentDocument() || findDialog_->directory().isEmpty())) {
            findDialog_->setDirectory(QFileInfo(QString::fromStdString(d->path)).absolutePath());
        }
        // Parameters.cpp (FindHistory fifFilterFollowsDoc, opção sem caixa nas Preferências) e Notepad_plus::setFindReplaceFolderFilter:
        // ao abrir a janela, o filtro de Localizar em arquivos vira as extensões da linguagem do documento ("*.c *.lex "), ou "*.*".
        if (d && QSettings("Quill", "Quill").value("find/fifFilterFollowsDoc", false).toBool()) {
            std::string exts;
            if (!d->userLanguage.empty()) {
                if (const Udl::UserLanguage* u = Udl::findByName(userLanguages_, d->userLanguage)) exts = u->extensions;
            } else {
                for (const LanguageDef& def : languageDefs()) if (d->language == def.label) { exts = def.exts; break; }
            }
            QString filter;
            for (const QString& x : QString::fromStdString(exts).split(QLatin1Char(' '), Qt::SkipEmptyParts)) filter += QStringLiteral("*.") + x + QLatin1Char(' ');
            findDialog_->setFilters(filter.isEmpty() ? QStringLiteral("*.*") : filter);
        }
    }
    QList<bool> available;
    for (int i = 0; i < 3; ++i) available << (projectPanel_[i] && !projectPanel_[i]->files().isEmpty());
    findDialog_->setProjectsAvailable(available);
    findDialog_->showTab(static_cast<FindDialog::Tab>(tab));
}

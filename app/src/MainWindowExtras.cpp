// Comandos do menu Arquivo, Editar e lista de documentos que completam a janela principal.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include <QAction>
#include <QClipboard>
#include <QDesktopServices>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QGuiApplication>
#include <QInputDialog>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPrintDialog>
#include <QPrinter>
#include <QUrlQuery>
#include <QTabWidget>
#include <QTextDocument>
#include <QUrl>

#include <QFrame>
#include <QTabBar>
#include <cctype>
#include <string>
#include <vector>

#include "EditOps.h"
#include "FileIO.h"
#include "MainWindow.h"
#include "PluginInterface.h"
#include "ScintillaEditBase.h"

namespace {

std::string pathOf(const Document* d) { return d ? d->path : std::string(); }

}  // namespace

QMenu* MainWindow::findMenu(const QString& title) const {
    for (QAction* a : menuBar()->actions()) {
        if (QString(a->text()).remove('&') == title && a->menu()) return a->menu();
    }
    return nullptr;
}

std::string MainWindow::documentText(ScintillaEditBase* e) const {
    const intptr_t length = e->send(SCI_GETLENGTH, 0, 0);
    std::string text(static_cast<size_t>(length) + 1, '\0');
    e->send(SCI_GETTEXT, static_cast<uintptr_t>(length) + 1, reinterpret_cast<intptr_t>(text.data()));
    text.resize(static_cast<size_t>(length));
    return text;
}

bool MainWindow::writeCopy(ScintillaEditBase* e, const std::string& path) {
    auto it = docs_.find(e);
    if (it == docs_.end()) return false;
    TextFile out = it->second.format;
    out.utf8 = documentText(e);
    out.eol = static_cast<Eol>(0);
    switch (static_cast<int>(e->send(SCI_GETEOLMODE, 0, 0))) {
        case SC_EOL_CRLF: out.eol = Eol::Crlf; break;
        case SC_EOL_CR: out.eol = Eol::Cr; break;
        default: out.eol = Eol::Lf; break;
    }
    std::string error;
    if (!writeTextFile(path, out, error)) {
        QMessageBox::warning(this, tr("Quill"), QString::fromStdString(error));
        return false;
    }
    return true;
}

// Borda afundada em volta do editor (a opção do Notepad++ de borda extra).
bool MainWindow::setEditorBorderEdge(bool on) {
    ScintillaEditBase* e = currentEditor();
    if (!e) return false;
    e->setFrameShape(on ? QFrame::StyledPanel : QFrame::NoFrame);
    return true;
}

// Fonte suavizada nos documentos abertos (SCI_SETFONTQUALITY).
bool MainWindow::setSmoothFont(bool on) {
    for (int i = 0; i < tabs_->count(); ++i) {
        if (ScintillaEditBase* e = editorAt(i)) {
            e->send(SCI_SETFONTQUALITY, on ? SC_EFF_QUALITY_LCD_OPTIMIZED : SC_EFF_QUALITY_DEFAULT, 0);
        }
    }
    return true;
}

bool MainWindow::tabBarIsVertical() const {
    return tabs_->tabPosition() == QTabWidget::West;
}

bool MainWindow::tabBarExpanding() const {
    return tabs_->tabBar()->expanding();
}

// Fixar aba: a aba fixada não fecha com "Fechar todas, exceto fixadas".
void MainWindow::togglePinAt(int index) {
    ScintillaEditBase* e = editorAt(index);
    if (!e) return;
    if (!pinned_.erase(e)) pinned_.insert(e);
}

void MainWindow::closeAllButPinned() {
    for (int i = tabs_->count() - 1; i >= 0; --i) {
        ScintillaEditBase* e = editorAt(i);
        if (e && pinned_.count(e) == 0) closeTab(i);
    }
    if (tabs_->count() == 0) newDocument();
}

// Menu da aba (botão direito sobre a aba).
void MainWindow::showTabMenu(const QPoint& pos) {
    const int index = tabs_->tabBar()->tabAt(pos);
    if (index < 0) return;
    QMenu menu(this);
    QAction* close = menu.addAction(tr("Close"));
    QAction* pin = menu.addAction(pinned_.count(editorAt(index)) ? tr("Unpin Tab") : tr("Pin Tab"));
    QAction* copyPath = menu.addAction(tr("Copy File Path"));
    QAction* chosen = menu.exec(tabs_->tabBar()->mapToGlobal(pos));
    if (chosen == close) {
        closeTab(index);
    } else if (chosen == pin) {
        togglePinAt(index);
    } else if (chosen == copyPath) {
        QGuiApplication::clipboard()->setText(QString::fromStdString(documentPathAt(index)));
    }
}

// Resumo do documento: caracteres, palavras, linhas e bytes.
void MainWindow::showSummary() {
    ScintillaEditBase* e = currentEditor();
    if (!e) return;
    const std::string text = documentText(e);
    long words = 0;
    bool inWord = false;
    for (const unsigned char c : text) {
        const bool space = std::isspace(c) != 0;
        if (!space && !inWord) ++words;
        inWord = !space;
    }
    const long chars = QString::fromUtf8(text.data(), static_cast<int>(text.size())).length();
    QMessageBox::information(this, tr("Summary"),
        tr("Characters: %1\nWords: %2\nLines: %3\nBytes (UTF-8): %4")
            .arg(chars)
            .arg(words)
            .arg(e->send(SCI_GETLINECOUNT, 0, 0))
            .arg(static_cast<qlonglong>(text.size())));
}

// Texto marcado com um estilo (0: todos) para a área de transferência.
void MainWindow::copyMarkedText(int style) {
    ScintillaEditBase* e = currentEditor();
    if (!e) return;
    const std::string text = FindOps::markedText(e, style);
    if (!text.empty()) QGuiApplication::clipboard()->setText(QString::fromUtf8(text.c_str()));
}

bool MainWindow::reloadAt(int index) {
    ScintillaEditBase* e = editorAt(index);
    if (!e) return false;
    auto it = docs_.find(e);
    if (it == docs_.end() || it->second.dirty) return false;
    return reloadEditor(e);
}

// Início/Fim de seleção: a primeira chamada marca o início; a segunda seleciona até o cursor.
void MainWindow::beginEndSelect(bool columnMode) {
    ScintillaEditBase* e = currentEditor();
    if (!e) return;
    const intptr_t caret = e->send(SCI_GETCURRENTPOS, 0, 0);
    if (beginSelect_ < 0) {
        beginSelect_ = caret;
        return;
    }
    const intptr_t anchor = beginSelect_;
    beginSelect_ = -1;
    if (columnMode) {
        e->send(SCI_SETSELECTIONMODE, SC_SEL_RECTANGLE, 0);
        e->send(SCI_SETRECTANGULARSELECTIONANCHOR, static_cast<uintptr_t>(anchor), 0);
        e->send(SCI_SETRECTANGULARSELECTIONCARET, static_cast<uintptr_t>(caret), 0);
    } else {
        e->send(SCI_SETSEL, static_cast<uintptr_t>(anchor), caret);
    }
    updateStatus();
}

namespace {

// Marcadores de comentário por lexer do Lexilla. Linguagem fora da tabela não tem comentário.
struct CommentTokens {
    const char* line;   // comentário de linha, com o espaço depois ("" se não há)
    const char* open;   // comentário de bloco: abertura
    const char* close;  // comentário de bloco: fechamento
};

CommentTokens commentTokensFor(const std::string& lexer) {
    if (lexer == "cpp" || lexer == "cppnocase") return {"// ", "/* ", " */"};
    if (lexer == "css") return {"", "/* ", " */"};
    if (lexer == "hypertext" || lexer == "xml") return {"", "<!-- ", " -->"};
    if (lexer == "lua" || lexer == "sql" || lexer == "vhdl" || lexer == "ada") return {"-- ", "", ""};
    if (lexer == "lisp" || lexer == "asm" || lexer == "au3") return {"; ", "", ""};
    if (lexer == "vb") return {"' ", "", ""};
    if (lexer == "batch") return {"REM ", "", ""};
    if (lexer == "python" || lexer == "bash" || lexer == "perl" || lexer == "ruby" || lexer == "props" ||
        lexer == "makefile" || lexer == "cmake" || lexer == "powershell" || lexer == "yaml" || lexer == "r" ||
        lexer == "toml") {
        return {"# ", "", ""};
    }
    return {"", "", ""};
}

std::string lexerNameOf(ScintillaEditBase* e) {
    char buf[64] = {0};
    e->send(SCI_GETLEXERLANGUAGE, 0, reinterpret_cast<intptr_t>(buf));
    return buf;
}

}  // namespace

// Comentário de linha em cada linha da seleção (ou na linha do cursor). Desfaz com a mesma ação.
void MainWindow::commentLines(bool comment) {
    ScintillaEditBase* e = currentEditor();
    if (!e) return;
    const CommentTokens t = commentTokensFor(lexerNameOf(e));
    if (t.line[0] == '\0') return;
    const std::string token = t.line;                             // "// "
    const std::string bare = token.substr(0, token.size() - 1);  // "//"
    const int index = indexOf(e);
    const intptr_t s = e->send(SCI_GETSELECTIONSTART, 0, 0);
    const intptr_t en = e->send(SCI_GETSELECTIONEND, 0, 0);
    const intptr_t first = e->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(s), 0);
    const intptr_t last = e->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(en), 0);
    e->send(SCI_BEGINUNDOACTION, 0, 0);
    // De trás para a frente: inserir ou apagar numa linha não muda a posição das anteriores.
    for (intptr_t line = last; line >= first; --line) {
        const intptr_t start = e->send(SCI_POSITIONFROMLINE, static_cast<uintptr_t>(line), 0);
        if (comment) {
            e->send(SCI_INSERTTEXT, static_cast<uintptr_t>(start), reinterpret_cast<intptr_t>(token.c_str()));
            continue;
        }
        const intptr_t end = e->send(SCI_GETLINEENDPOSITION, static_cast<uintptr_t>(line), 0);
        const std::string text = textBetweenAt(index, start, end);
        const size_t p = text.find_first_not_of(" \t");
        if (p == std::string::npos || text.compare(p, bare.size(), bare) != 0) continue;
        size_t len = bare.size();
        if (p + len < text.size() && text[p + len] == ' ') ++len;
        e->send(SCI_DELETERANGE, static_cast<uintptr_t>(start + static_cast<intptr_t>(p)), static_cast<intptr_t>(len));
    }
    e->send(SCI_ENDUNDOACTION, 0, 0);
    updateStatus();
}

// Comentário de bloco em volta da seleção. Só desfaz se a seleção começa e termina com os marcadores.
void MainWindow::commentStream(bool comment) {
    ScintillaEditBase* e = currentEditor();
    if (!e) return;
    const CommentTokens t = commentTokensFor(lexerNameOf(e));
    if (t.open[0] == '\0') return;
    const intptr_t s = e->send(SCI_GETSELECTIONSTART, 0, 0);
    const intptr_t en = e->send(SCI_GETSELECTIONEND, 0, 0);
    if (s == en) return;
    const std::string open = t.open;
    const std::string close = t.close;
    if (comment) {
        e->send(SCI_BEGINUNDOACTION, 0, 0);
        e->send(SCI_INSERTTEXT, static_cast<uintptr_t>(en), reinterpret_cast<intptr_t>(close.c_str()));
        e->send(SCI_INSERTTEXT, static_cast<uintptr_t>(s), reinterpret_cast<intptr_t>(open.c_str()));
        e->send(SCI_ENDUNDOACTION, 0, 0);
    } else {
        const std::string text = textBetweenAt(indexOf(e), s, en);
        const bool hasOpen = text.compare(0, open.size(), open) == 0;
        const bool hasClose = text.size() >= open.size() + close.size() &&
                              text.compare(text.size() - close.size(), close.size(), close) == 0;
        if (!hasOpen || !hasClose) return;
        e->send(SCI_BEGINUNDOACTION, 0, 0);
        e->send(SCI_DELETERANGE, static_cast<uintptr_t>(en - static_cast<intptr_t>(close.size())),
                static_cast<intptr_t>(close.size()));
        e->send(SCI_DELETERANGE, static_cast<uintptr_t>(s), static_cast<intptr_t>(open.size()));
        e->send(SCI_ENDUNDOACTION, 0, 0);
    }
    updateStatus();
}

// Linhas marcadas (bookmarks): copiar, recortar e apagar.
void MainWindow::copyBookmarkedLines(bool alsoDelete) {
    ScintillaEditBase* e = currentEditor();
    if (!e) return;
    const std::string text = FindOps::bookmarkedLines(e, true);
    if (text.empty()) return;
    QGuiApplication::clipboard()->setText(QString::fromUtf8(text.c_str()));
    if (alsoDelete) FindOps::deleteBookmarkedLines(e, true);
    updateStatus();
}

void MainWindow::deleteLinesByBookmark(bool marked) {
    if (ScintillaEditBase* e = currentEditor()) FindOps::deleteBookmarkedLines(e, marked);
    updateStatus();
}

bool MainWindow::reloadEditor(ScintillaEditBase* e) {
    auto it = docs_.find(e);
    if (it == docs_.end() || it->second.path.empty()) return false;
    if (it->second.dirty) {
        const auto answer = QMessageBox::question(this, tr("Quill"),
            tr("The file has unsaved changes. Discard them and reload?"));
        if (answer != QMessageBox::Yes) return false;
    }
    const int index = indexOf(e);
    if (index >= 0) notifyPlugins(NPPN_FILEBEFORELOAD, static_cast<uintptr_t>(index));
    TextFile file;
    std::string error;
    if (!readTextFile(it->second.path, file, error)) {
        QMessageBox::warning(this, tr("Quill"), QString::fromStdString(error));
        return false;
    }
    it->second.format = file;
    e->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>(file.utf8.c_str()));
    e->send(SCI_EMPTYUNDOBUFFER, 0, 0);
    e->send(SCI_SETEOLMODE, file.eol == Eol::Crlf ? SC_EOL_CRLF : file.eol == Eol::Cr ? SC_EOL_CR : SC_EOL_LF, 0);
    e->send(SCI_SETSAVEPOINT, 0, 0);
    updateTab(e);
    updateStatus();
    return true;
}

void MainWindow::copyDocumentNames(bool fullPaths) {
    QStringList items;
    for (int i = 0; i < tabs_->count(); ++i) {
        ScintillaEditBase* e = qobject_cast<ScintillaEditBase*>(tabs_->widget(i));
        const Document* d = documentFor(e);
        if (!d) continue;
        if (d->path.empty()) {
            items << tr("Untitled %1").arg(d->untitled);
        } else {
            items << (fullPaths ? QString::fromStdString(d->path) : QFileInfo(QString::fromStdString(d->path)).fileName());
        }
    }
    QGuiApplication::clipboard()->setText(items.join("\n"));
}

void MainWindow::createExtraMenus() {
    // ---- Arquivo
    if (QMenu* file = findMenu(tr("File"))) {
        auto add = [file](const QString& text, auto slot, const QKeySequence& key = QKeySequence()) {
            QAction* a = new QAction(text, file);
            a->setShortcut(key);
            QObject::connect(a, &QAction::triggered, file, slot);
            file->addAction(a);
            return a;
        };
        add(tr("Close All But Current"), [this]() {
            ScintillaEditBase* cur = currentEditor();
            for (int i = tabs_->count() - 1; i >= 0; --i) {
                if (tabs_->widget(i) != cur) closeTab(i);
            }
        });
        add(tr("Close All to the Left"), [this]() {
            const int cur = tabs_->currentIndex();
            for (int i = cur - 1; i >= 0; --i) closeTab(i);
        });
        add(tr("Close All to the Right"), [this]() {
            for (int i = tabs_->count() - 1; i > tabs_->currentIndex(); --i) closeTab(i);
        });
        add(tr("Close All Unchanged"), [this]() {
            for (int i = tabs_->count() - 1; i >= 0; --i) {
                ScintillaEditBase* e = qobject_cast<ScintillaEditBase*>(tabs_->widget(i));
                const Document* d = documentFor(e);
                if (d && !d->dirty) closeTab(i);
            }
        });
        file->addSeparator();
        add(tr("Save All"), [this]() {
            for (int i = 0; i < tabs_->count(); ++i) {
                ScintillaEditBase* e = qobject_cast<ScintillaEditBase*>(tabs_->widget(i));
                const Document* d = documentFor(e);
                if (!d || !d->dirty) continue;
                tabs_->setCurrentIndex(i);
                if (d->path.empty()) saveCurrentAs(); else saveCurrent();
            }
        }, QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_L));
        add(tr("Save a Copy As..."), [this]() {
            ScintillaEditBase* e = currentEditor();
            if (!e) return;
            const QString path = QFileDialog::getSaveFileName(this, tr("Save a Copy As"));
            if (!path.isEmpty()) writeCopy(e, QFileInfo(path).absoluteFilePath().toStdString());
        });
        add(tr("Reload from Disk"), [this]() {
            if (ScintillaEditBase* e = currentEditor()) reloadEditor(e);
        });
        add(tr("Rename..."), [this]() {
            ScintillaEditBase* e = currentEditor();
            const Document* d = documentFor(e);
            if (!d || d->path.empty()) return;
            const int index = indexOf(e);
            const QString newName = QFileDialog::getSaveFileName(this, tr("Rename"), QString::fromStdString(d->path));
            if (newName.isEmpty()) {
                notifyPlugins(NPPN_FILERENAMECANCEL, static_cast<uintptr_t>(index));
                return;
            }
            notifyPlugins(NPPN_FILEBEFORERENAME, static_cast<uintptr_t>(index));
            if (QFile::rename(QString::fromStdString(d->path), newName)) {
                docs_[e].path = QFileInfo(newName).absoluteFilePath().toStdString();
                updateTab(e);
                notifyPlugins(NPPN_FILERENAMED, static_cast<uintptr_t>(index));
            }
        });
        add(tr("Delete (Move to Trash)"), [this]() {
            ScintillaEditBase* e = currentEditor();
            const Document* d = documentFor(e);
            if (!d || d->path.empty()) return;
            const auto index = static_cast<uintptr_t>(indexOf(e));
            notifyPlugins(NPPN_FILEBEFOREDELETE, index);
            if (QFile::moveToTrash(QString::fromStdString(d->path))) {
                docs_[e].path.clear();
                docs_[e].dirty = false;
                e->send(SCI_SETSAVEPOINT, 0, 0);
                closeTab(tabs_->currentIndex());
                notifyPlugins(NPPN_FILEDELETED, index);
            } else {
                notifyPlugins(NPPN_FILEDELETEFAILED, index);
            }
        });
        add(tr("Pin Tab"), [this]() { togglePinAt(tabs_->currentIndex()); });
        add(tr("Close All But Pinned"), [this]() { closeAllButPinned(); });
        add(tr("Restore Last Closed File"), [this]() {
            if (closedPaths_.empty()) return;
            const std::string path = closedPaths_.back();
            closedPaths_.pop_back();
            openFile(QString::fromStdString(path));
        });
        file->addSeparator();
        add(tr("Open in Default Viewer"), [this]() {
            const Document* d = documentFor(currentEditor());
            if (d && !d->path.empty()) QDesktopServices::openUrl(QUrl::fromLocalFile(QString::fromStdString(d->path)));
        });
        add(tr("Open Containing Folder"), [this]() {
            const Document* d = documentFor(currentEditor());
            if (d && !d->path.empty()) {
                QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(QString::fromStdString(d->path)).absolutePath()));
            }
        });
        add(tr("Print..."), [this]() {
            ScintillaEditBase* e = currentEditor();
            if (!e) return;
            QPrinter printer;
            QPrintDialog dialog(&printer, this);
            if (dialog.exec() != QDialog::Accepted) return;
            QTextDocument doc;
            doc.setPlainText(QString::fromStdString(documentText(e)));
            doc.print(&printer);
        });
    }

    // ---- Editar
    if (QMenu* edit = findMenu(tr("Edit"))) {
        auto add = [edit](const QString& text, auto slot) {
            QAction* a = new QAction(text, edit);
            QObject::connect(a, &QAction::triggered, edit, slot);
            edit->addAction(a);
            return a;
        };
        auto selected = [this]() -> std::string {
            ScintillaEditBase* e = currentEditor();
            if (!e) return {};
            const intptr_t s = e->send(SCI_GETSELECTIONSTART, 0, 0);
            const intptr_t t = e->send(SCI_GETSELECTIONEND, 0, 0);
            if (s == t) return {};
            std::string buf(static_cast<size_t>(t - s) + 1, '\0');
            e->send(SCI_GETSELTEXT, 0, reinterpret_cast<intptr_t>(buf.data()));
            buf.resize(static_cast<size_t>(t - s));
            return buf;
        };
        add(tr("Copy All File Names"), [this]() { copyDocumentNames(false); });
        add(tr("Copy All File Paths"), [this]() { copyDocumentNames(true); });
        add(tr("Copy Link"), [this]() {
            ScintillaEditBase* e = currentEditor();
            if (!e) return;
            const intptr_t pos = e->send(SCI_GETCURRENTPOS, 0, 0);
            const intptr_t line = e->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(pos), 0);
            const std::string text = documentText(e);
            const intptr_t start = e->send(SCI_POSITIONFROMLINE, static_cast<uintptr_t>(line), 0);
            const intptr_t end = e->send(SCI_GETLINEENDPOSITION, static_cast<uintptr_t>(line), 0);
            const std::string lineText = text.substr(static_cast<size_t>(start), static_cast<size_t>(end - start));
            for (const char* prefix : {"https://", "http://"}) {
                size_t at = lineText.find(prefix);
                while (at != std::string::npos) {
                    size_t stop = at;
                    while (stop < lineText.size() && !std::isspace(static_cast<unsigned char>(lineText[stop]))) ++stop;
                    const intptr_t abs = start + static_cast<intptr_t>(at);
                    if (pos >= abs && pos <= start + static_cast<intptr_t>(stop)) {
                        QGuiApplication::clipboard()->setText(QString::fromStdString(lineText.substr(at, stop - at)));
                        return;
                    }
                    at = lineText.find(prefix, at + 1);
                }
            }
        });
        add(tr("Open Selected File to Edit"), [this, selected]() {
            const std::string path = selected();
            if (!path.empty() && QFileInfo::exists(QString::fromStdString(path))) openFile(QString::fromStdString(path));
        });
        add(tr("Open Selected File's Folder"), [selected]() {
            const std::string path = selected();
            if (!path.empty()) {
                QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(QString::fromStdString(path)).absolutePath()));
            }
        });
        add(tr("Search on Internet"), [selected]() {
            const std::string text = selected();
            if (text.empty()) return;
            QString query = QString::fromStdString(text).toHtmlEscaped();
            QUrl url("https://www.google.com/search");
            QUrlQuery q;
            q.addQueryItem("q", QString::fromStdString(text));
            url.setQuery(q);
            QDesktopServices::openUrl(url);
        });
        add(tr("Trim All Spaces"), [this]() {
            if (ScintillaEditBase* e = currentEditor()) {
                EditOps::transformLines(e, [](std::vector<std::string> l) {
                    for (auto& s : l) {
                        std::string out;
                        for (char c : s) {
                            if (c == ' ' && !out.empty() && out.back() == ' ') continue;
                            out.push_back(c);
                        }
                        s = out;
                    }
                    return trimBoth(std::move(l));
                });
            }
        });
        add(tr("EOL to Space"), [this]() {
            ScintillaEditBase* e = currentEditor();
            if (!e) return;
            std::string text = documentText(e);
            std::string out;
            for (char c : text) {
                if (c == '\r' || c == '\n') {
                    if (out.empty() || out.back() != ' ') out.push_back(' ');
                } else {
                    out.push_back(c);
                }
            }
            e->send(SCI_SETTARGETRANGE, 0, e->send(SCI_GETLENGTH, 0, 0));
            e->send(SCI_BEGINUNDOACTION, 0, 0);
            e->send(SCI_REPLACETARGET, static_cast<uintptr_t>(out.size()), reinterpret_cast<intptr_t>(out.c_str()));
            e->send(SCI_ENDUNDOACTION, 0, 0);
        });
        add(tr("Transpose Line"), [this]() {
            if (ScintillaEditBase* e = currentEditor()) e->send(SCI_LINETRANSPOSE, 0, 0);
        });
        add(tr("Blank Line Above Current"), [this]() {
            ScintillaEditBase* e = currentEditor();
            if (!e) return;
            const intptr_t line = e->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(e->send(SCI_GETCURRENTPOS, 0, 0)), 0);
            const intptr_t start = e->send(SCI_POSITIONFROMLINE, static_cast<uintptr_t>(line), 0);
            e->send(SCI_INSERTTEXT, static_cast<uintptr_t>(start), reinterpret_cast<intptr_t>("\n"));
        });
        add(tr("Blank Line Below Current"), [this]() {
            ScintillaEditBase* e = currentEditor();
            if (!e) return;
            const intptr_t line = e->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(e->send(SCI_GETCURRENTPOS, 0, 0)), 0);
            const intptr_t end = e->send(SCI_GETLINEENDPOSITION, static_cast<uintptr_t>(line), 0);
            e->send(SCI_INSERTTEXT, static_cast<uintptr_t>(end), reinterpret_cast<intptr_t>("\n"));
        });
        add(tr("System Read-Only Toggle"), [this]() {
            const Document* d = documentFor(currentEditor());
            if (!d || d->path.empty()) return;
            QFile f(QString::fromStdString(d->path));
            QFile::Permissions p = f.permissions();
            p.setFlag(QFile::WriteUser, !(p & QFile::WriteUser));
            f.setPermissions(p);
        });
        add(tr("Set All Documents Read-Only"), [this]() {
            for (int i = 0; i < tabs_->count(); ++i) {
                if (auto* e = qobject_cast<ScintillaEditBase*>(tabs_->widget(i))) e->send(SCI_SETREADONLY, 1, 0);
            }
            updateStatus();
        });
        add(tr("Clear All Documents Read-Only"), [this]() {
            for (int i = 0; i < tabs_->count(); ++i) {
                if (auto* e = qobject_cast<ScintillaEditBase*>(tabs_->widget(i))) e->send(SCI_SETREADONLY, 0, 0);
            }
            updateStatus();
        });
        add(tr("Left to Right"), [this]() {
            if (ScintillaEditBase* e = currentEditor()) e->send(SCI_SETBIDIRECTIONAL, SC_BIDIRECTIONAL_L2R, 0);
        });
        add(tr("Right to Left"), [this]() {
            if (ScintillaEditBase* e = currentEditor()) e->send(SCI_SETBIDIRECTIONAL, SC_BIDIRECTIONAL_R2L, 0);
        });
    }

    // ---- Janela (lista de documentos)
    QMenu* window = menuBar()->addMenu(tr("&Window"));
    auto add = [window](const QString& text, auto slot) {
        QAction* a = new QAction(text, window);
        QObject::connect(a, &QAction::triggered, window, slot);
        window->addAction(a);
        return a;
    };
    add(tr("Copy Current File Name"), [this]() {
        const Document* d = documentFor(currentEditor());
        if (d && !d->path.empty()) {
            QGuiApplication::clipboard()->setText(QFileInfo(QString::fromStdString(d->path)).fileName());
        }
    });
    add(tr("Copy Current File Path"), [this]() {
        const Document* d = documentFor(currentEditor());
        if (d && !d->path.empty()) QGuiApplication::clipboard()->setText(QString::fromStdString(d->path));
    });
    window->addSeparator();
    add(tr("Document List: Copy All Names"), [this]() { copyDocumentNames(false); });
    add(tr("Document List: Copy All Paths"), [this]() { copyDocumentNames(true); });
    add(tr("Document List: Close Others"), [this]() {
        ScintillaEditBase* cur = currentEditor();
        for (int i = tabs_->count() - 1; i >= 0; --i) {
            if (tabs_->widget(i) != cur) closeTab(i);
        }
    });
}

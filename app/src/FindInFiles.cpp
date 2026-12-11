// Localizar e substituir em arquivos.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include "FindInFiles.h"

#include "FileIO.h"
#include "ScintillaEditBase.h"
#include "Themes.h"

#include <QCheckBox>
#include <QDialog>
#include <QDir>
#include <QRegularExpression>
#include <QDirIterator>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPointer>
#include <QPushButton>
#include <QSettings>
#include <QThread>
#include <QVBoxLayout>

#include "Scintilla.h"

namespace FindInFiles {

// ---------------------------------------------------------------- núcleo

// Mesmo motor de expressões regulares do editor e do Notepad++ (Boost, sintaxe ECMAScript), para que a busca
// em arquivos aceite exatamente o que a busca no documento aceita.
namespace {
std::string escapeLiteral(const std::string& text) {
    static const std::string special = "\\^$.[]|()?*+{}-";
    std::string out;
    for (const char c : text) {
        if (special.find(c) != std::string::npos) out.push_back('\\');
        out.push_back(c);
    }
    return out;
}
}  // namespace

boost::regex buildPattern(const Options& o) {
    std::string pattern = o.regex ? o.text.toStdString() : escapeLiteral(o.text.toStdString());
    if (o.wholeWord) pattern = "\\b(?:" + pattern + ")\\b";
    boost::regex_constants::syntax_option_type flags = boost::regex_constants::ECMAScript;
    if (!o.matchCase) flags |= boost::regex_constants::icase;
    try {
        return boost::regex(pattern, flags);
    } catch (const boost::regex_error&) {
        return boost::regex();  // expressão inválida: nenhum achado, como no Notepad++
    }
}

QStringList collectFiles(const Options& o, const std::atomic_bool& cancel) {
    if (!o.files.isEmpty()) return o.files;
    QStringList include;
    QStringList exclude;
    for (const QString& part : o.filters.split(QRegularExpression("[;\\s]+"), Qt::SkipEmptyParts)) {
        if (part.startsWith('!')) exclude << part.mid(1);
        else include << part;
    }
    if (include.isEmpty()) include << "*";
    QDir::Filters filters = QDir::Files | QDir::NoDotAndDotDot;
    if (o.hidden) filters |= QDir::Hidden;
    QDirIterator it(o.directory, include, filters, o.subfolders ? QDirIterator::Subdirectories : QDirIterator::NoIteratorFlags);
    QStringList result;
    while (it.hasNext()) {
        if (cancel) break;
        const QString path = it.next();
        bool skip = false;
        for (const QString& pattern : exclude) {
            if (QDir::match(pattern, QFileInfo(path).fileName())) { skip = true; break; }
        }
        if (!skip) result << path;
    }
    result.sort();
    return result;
}

namespace {
constexpr qint64 kMaxFileSize = 100LL * 1024 * 1024;

bool loadText(const QString& path, TextFile& file) {
    if (QFileInfo(path).size() > kMaxFileSize) return false;
    std::string error;
    if (!readTextFile(path.toStdString(), file, error)) return false;
    return file.utf8.find('\0') == std::string::npos;  // binário: pula
}
}  // namespace

bool searchFile(const QString& path, const boost::regex& pattern, FileHits& out) {
    TextFile file;
    if (!loadText(path, file)) return false;
    return searchText(path, file.utf8, pattern, out);
}

bool searchText(const QString& path, const std::string& text, const boost::regex& pattern, FileHits& out) {
    out.path = path;
    out.hits.clear();
    int lineNo = 0;
    std::size_t pos = 0;
    while (pos <= text.size()) {
        std::size_t end = text.find('\n', pos);
        if (end == std::string::npos) end = text.size();
        ++lineNo;
        std::string line = text.substr(pos, end - pos);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        const QString shown = QString::fromUtf8(line.data(), static_cast<int>(line.size()));
        for (boost::sregex_iterator it(line.begin(), line.end(), pattern), done; it != done; ++it) {
            const boost::smatch& m = *it;
            if (m.length() == 0) continue;
            // As posições do painel de resultados são em UTF-16; o Boost trabalha nos bytes UTF-8.
            const int start = QString::fromUtf8(line.data(), static_cast<int>(m.position())).size();
            const int length = QString::fromUtf8(line.data() + m.position(), static_cast<int>(m.length())).size();
            out.hits.push_back({lineNo, shown, start, length});
        }
        pos = end + 1;
        if (end >= text.size()) break;
    }
    return !out.hits.isEmpty();
}

int replaceInFile(const QString& path, const Options& o, QString& error) {
    TextFile file;
    if (!loadText(path, file)) return 0;
    const boost::regex pattern = buildPattern(o);
    const std::string text = file.utf8;
    const std::string format = o.replacement.toStdString();  // $1 e \1 valem, como no Notepad++
    std::string result;
    std::size_t last = 0;
    int count = 0;
    for (boost::sregex_iterator it(text.begin(), text.end(), pattern, boost::regex_constants::match_not_dot_newline), done; it != done; ++it) {
        const boost::smatch& m = *it;
        if (m.length() == 0) continue;
        result.append(text, last, static_cast<std::size_t>(m.position()) - last);
        result += o.regex ? m.format(format, boost::regex_constants::format_default) : format;
        last = static_cast<std::size_t>(m.position() + m.length());
        ++count;
    }
    if (count == 0) return 0;
    result.append(text, last, std::string::npos);
    file.utf8 = result;
    std::string err;
    if (!writeTextFile(path.toStdString(), file, err)) {
        error = QString::fromStdString(err);
        return -1;
    }
    return count;
}

void Worker::run() {
    int total = 0, withHits = 0, searched = 0;
    const QStringList files = collectFiles(options_, cancel_);
    const boost::regex pattern = buildPattern(options_);
    for (const QString& path : files) {
        if (cancel_) break;
        ++searched;
        // Notepad_plus.cpp (getBufferFromName): arquivo aberto é procurado no documento, não no disco.
        auto open = options_.openTexts.constEnd();
        if (!options_.openTexts.isEmpty()) open = options_.openTexts.constFind(QFileInfo(path).canonicalFilePath());
        if (replace_ && open != options_.openTexts.constEnd()) {
            emit openFileInScope(path);
        } else if (!replace_ && open != options_.openTexts.constEnd()) {
            FileHits fh;
            if (searchText(path, open.value(), pattern, fh)) {
                total += fh.hits.size();
                ++withHits;
                emit fileDone(fh);
            }
        } else if (replace_) {
            QString error;
            const int n = replaceInFile(path, options_, error);
            if (n > 0) {
                total += n;
                ++withHits;
                FileHits fh;
                fh.path = path;
                fh.hits.push_back({0, QObject::tr("%1 replacement(s)").arg(n), 0, 0});
                emit fileDone(fh);
            }
        } else {
            FileHits fh;
            if (searchFile(path, pattern, fh)) {
                total += fh.hits.size();
                ++withHits;
                emit fileDone(fh);
            }
        }
        if (searched % 50 == 0) emit progress(searched);
    }
    emit finished(total, withHits, searched, cancel_);
}

// ---------------------------------------------------------------- painel de resultados

namespace {
enum Style { kDefault = 0, kHeader = 1, kFileHeader = 2, kLineNumber = 3, kHitWord = 4 };
}

ResultsPanel::ResultsPanel(QWidget* parent) : QWidget(parent), view_(new ScintillaEditBase(this)) {
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(view_);
    view_->send(SCI_SETREADONLY, 1, 0);
    view_->send(SCI_SETMARGINWIDTHN, 0, 0);
    view_->send(SCI_SETMARGINWIDTHN, 1, 0);
    view_->send(SCI_SETWRAPMODE, SC_WRAP_NONE, 0);
    view_->send(SCI_SETCARETLINEVISIBLE, 1, 0);
    setDefaultStyles();
    connect(view_, &ScintillaEditBase::notify, this, [this](Scintilla::NotificationData* n) {
        if (static_cast<int>(n->nmhdr.code) == SCN_DOUBLECLICK) {
            activateLine(static_cast<int>(view_->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(view_->send(SCI_GETCURRENTPOS, 0, 0)), 0)));
        }
    });
}

void ResultsPanel::setDefaultStyles() {
    view_->send(SCI_STYLESETFORE, STYLE_DEFAULT, 0x000000);
    view_->send(SCI_STYLESETBACK, STYLE_DEFAULT, 0xFFFFFF);
    view_->send(SCI_STYLECLEARALL, 0, 0);
    view_->send(SCI_STYLESETBOLD, kHeader, 1);
    view_->send(SCI_STYLESETFORE, kHeader, 0x800000);
    view_->send(SCI_STYLESETBOLD, kFileHeader, 1);
    view_->send(SCI_STYLESETFORE, kFileHeader, 0x404040);
    view_->send(SCI_STYLESETBACK, kFileHeader, 0xF0F0F0);
    view_->send(SCI_STYLESETFORE, kLineNumber, 0x0080FF);
    view_->send(SCI_STYLESETFORE, kHitWord, 0x0000D0);
    view_->send(SCI_STYLESETBOLD, kHitWord, 1);
}

void ResultsPanel::applyTheme(const std::string& themePath) {
    if (themePath.empty()) {
        setDefaultStyles();
        return;
    }
    Themes::apply(view_, themePath);
    view_->send(SCI_STYLECLEARALL, 0, 0);
    Themes::applyLexerStyles(view_, themePath, "searchResult");
}

void ResultsPanel::append(const QString& text, int style) {
    const QByteArray bytes = text.toUtf8();
    view_->send(SCI_SETREADONLY, 0, 0);
    const intptr_t start = view_->send(SCI_GETLENGTH, 0, 0);
    view_->send(SCI_APPENDTEXT, static_cast<uintptr_t>(bytes.size()), reinterpret_cast<intptr_t>(bytes.constData()));
    view_->send(SCI_STARTSTYLING, static_cast<uintptr_t>(start), 0x1F);
    view_->send(SCI_SETSTYLING, static_cast<uintptr_t>(bytes.size()), style);
    view_->send(SCI_SETREADONLY, 1, 0);
}

void ResultsPanel::clear() {
    view_->send(SCI_SETREADONLY, 0, 0);
    view_->send(SCI_CLEARALL, 0, 0);
    view_->send(SCI_SETREADONLY, 1, 0);
    lines_.clear();
}

void ResultsPanel::begin(const QString& text) {
    clear();
    searchText_ = text;
    append(tr("Search \"%1\" (searching...)\n").arg(text), kHeader);
    lines_.push_back({});
}

void ResultsPanel::appendHighlighted(const QString& prefix, const QString& lineText, int start, int length) {
    append(prefix, kLineNumber);
    append(lineText.left(start), kDefault);
    append(lineText.mid(start, length), kHitWord);
    append(lineText.mid(start + length), kDefault);
    append("\n", kDefault);
}

void ResultsPanel::addFile(const FileHits& fh) {
    append(QString("%1 (%2)\n").arg(fh.path).arg(tr("%n hit(s)", nullptr, fh.hits.size())), kFileHeader);
    lines_.push_back({fh.path, 0, 0, 0, false});
    static int shownThisRun = 0;
    if (lines_.size() <= 1) shownThisRun = 0;
    const int maxEntries = QSettings("Quill", "Quill").value("resultsMaxEntries", 0).toInt();
    const bool onePerLine = QSettings("Quill", "Quill").value("showOnlyOneEntryPerFoundLine", false).toBool();
    int lastLine = -1;
    for (const Hit& h : fh.hits) {
        if (maxEntries > 0 && shownThisRun >= maxEntries) break;
        if (onePerLine && h.line != 0 && h.line == lastLine) continue;
        lastLine = h.line;
        ++shownThisRun;
        if (h.line == 0) {  // resultado de substituição: só o texto
            append("    " + h.text + "\n", kDefault);
            lines_.push_back({fh.path, 0, 0, 0, false});
            continue;
        }
        // Linhas muito longas são cortadas ao redor do achado.
        QString text = h.text;
        int start = h.start;
        if (text.size() > 400) {
            const int from = qMax(0, h.start - 100);
            text = text.mid(from, 400);
            start = h.start - from;
        }
        text.replace('\t', ' ');
        const QString prefix = QString("    %1: ").arg(tr("Line %1").arg(h.line));
        // O prefixo conta como "texto"; o início do achado vira posição no painel só para selecionar depois.
        appendHighlighted(prefix, text, start, h.length);
        lines_.push_back({fh.path, h.line, h.start, h.length, true});
    }
}

void ResultsPanel::end(int totalHits, int filesWithHits, int filesSearched, bool cancelled) {
    const QString header = tr("Search \"%1\" (%2 hits in %3 files of %4 searched)%5")
                               .arg(searchText_).arg(totalHits).arg(filesWithHits).arg(filesSearched).arg(cancelled ? tr(" - stopped") : QString());
    const QByteArray bytes = header.toUtf8();
    view_->send(SCI_SETREADONLY, 0, 0);
    const intptr_t lineEnd = view_->send(SCI_GETLINEENDPOSITION, 0, 0);
    view_->send(SCI_SETTARGETRANGE, 0, static_cast<intptr_t>(lineEnd));
    view_->send(SCI_REPLACETARGET, static_cast<uintptr_t>(bytes.size()), reinterpret_cast<intptr_t>(bytes.constData()));
    view_->send(SCI_STARTSTYLING, 0, 0x1F);
    view_->send(SCI_SETSTYLING, static_cast<uintptr_t>(bytes.size()), kHeader);
    view_->send(SCI_SETREADONLY, 1, 0);
}

QString ResultsPanel::plainText() const {
    const intptr_t length = view_->send(SCI_GETLENGTH, 0, 0);
    QByteArray bytes(static_cast<int>(length) + 1, '\0');
    view_->send(SCI_GETTEXT, static_cast<uintptr_t>(length + 1), reinterpret_cast<intptr_t>(bytes.data()));
    return QString::fromUtf8(bytes.constData(), static_cast<int>(length));
}

bool ResultsPanel::activateLine(int line) {
    if (line < 0 || line >= lines_.size() || !lines_[line].isHit) return false;
    const LineInfo& info = lines_[line];
    emit openRequested(info.path, info.line, info.start, info.length);
    return true;
}

int ResultsPanel::gotoNextHit(int direction) {
    const int total = static_cast<int>(lines_.size());
    if (total == 0) return -1;
    const int step = direction < 0 ? -1 : 1;
    const int from = static_cast<int>(view_->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(view_->send(SCI_GETCURRENTPOS, 0, 0)), 0));
    int line = from;
    for (int i = 0; i < total; ++i) {
        line = (line + step + total) % total;
        if (lines_[line].isHit) {
            view_->send(SCI_GOTOLINE, static_cast<uintptr_t>(line), 0);
            activateLine(line);
            return line;
        }
    }
    return -1;
}

// ---------------------------------------------------------------- execução

Runner::Runner(ResultsPanel* panel, QObject* parent) : QObject(parent), panel_(panel) {}

void Runner::stop() {
    if (worker_) worker_->cancel();
}

void Runner::start(const Options& o, bool doReplace) {
    if (worker_) return;
    if (o.text.isEmpty() || (o.files.isEmpty() && !QDir(o.directory).exists())) {
        emit statusChanged(tr("Type a text and choose an existing folder."));
        return;
    }
    if (buildPattern(o).empty()) {  // o Boost devolve uma expressão vazia quando a sintaxe é inválida
        emit statusChanged(tr("The regular expression is not valid."));
        return;
    }
    if (panel_) {
        panel_->begin(doReplace ? tr("%1 -> %2").arg(o.text, o.replacement) : o.text);
        emit resultsShown();
    }
    Worker* w = new Worker(o, doReplace);
    worker_ = w;
    openTotal_ = openFiles_ = 0;
    QThread* thread = new QThread;
    w->moveToThread(thread);
    qRegisterMetaType<FindInFiles::FileHits>("FindInFiles::FileHits");
    connect(thread, &QThread::started, w, &Worker::run);
    QPointer<ResultsPanel> results(panel_);
    connect(w, &Worker::fileDone, this, [results](const FileHits& fh) { if (results) results->addFile(fh); });
    connect(w, &Worker::openFileInScope, this, [this, results, o](const QString& path) {
        const int n = replaceOpen ? replaceOpen(path, o) : 0;
        if (n <= 0) return;
        openTotal_ += n;
        ++openFiles_;
        FileHits fh;
        fh.path = path;
        fh.hits.push_back({0, tr("%1 replacement(s)").arg(n), 0, 0});
        if (results) results->addFile(fh);
    });
    connect(w, &Worker::progress, this, [this](int n) { emit statusChanged(tr("%1 files searched...").arg(n)); });
    connect(w, &Worker::finished, this, [this, results, thread](int total, int withHits, int searched, bool cancelled) {
        total += openTotal_;
        withHits += openFiles_;
        if (results) results->end(total, withHits, searched, cancelled);
        emit statusChanged(tr("%1 hits in %2 files of %3 searched.").arg(total).arg(withHits).arg(searched));
        emit runningChanged(false);
        thread->quit();
    });
    connect(thread, &QThread::finished, w, &QObject::deleteLater);
    connect(thread, &QThread::finished, thread, &QObject::deleteLater);
    emit runningChanged(true);
    emit statusChanged(tr("Searching..."));
    thread->start();
}

}  // namespace FindInFiles

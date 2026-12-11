// Localizar e substituir em arquivos: busca numa thread, com filtros, pastas e opções, e painel de resultados
// com o estilo `searchResult` do tema.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QHash>
#include <QObject>
#include <QPointer>
#include <boost/regex.hpp>
#include <QString>
#include <QStringList>
#include <QVector>
#include <QWidget>

#include <atomic>
#include <functional>
#include <string>

class ScintillaEditBase;

namespace FindInFiles {

struct Options {
    QString text;
    QString replacement;
    QString directory;
    QString filters = "*.*";  // padrões separados por espaço ou ponto e vírgula; "!*.o" exclui
    bool matchCase = false;
    bool wholeWord = false;
    bool regex = false;
    bool subfolders = true;
    bool hidden = false;
    QStringList files;  // se não vazia, só estes arquivos (Localizar em projetos)
    // Documentos abertos (caminho canônico -> texto UTF-8 do editor, com as alterações não salvas). Vazio quando
    // FiF_ignoreunsavedChangesInOpenedFiles está ligado: aí vale só o conteúdo do disco (Notepad_plus.cpp).
    QHash<QString, std::string> openTexts;
};

struct Hit {
    int line = 0;       // base 1
    QString text;       // a linha inteira
    int start = 0;      // posição do achado na linha (UTF-16)
    int length = 0;
};

struct FileHits {
    QString path;
    QVector<Hit> hits;
};

// Padrão de busca das opções (vazio e inválido se o texto não é uma expressão válida).
boost::regex buildPattern(const Options& options);  // mesmo motor e mesmas opções do Notepad++ (Boost, ECMAScript)

// Arquivos que as opções alcançam (filtros, subpastas e ocultos). Para quando `cancel` vira verdadeiro.
QStringList collectFiles(const Options& options, const std::atomic_bool& cancel);

// Procura em um arquivo de texto. Arquivos binários (com byte nulo) e maiores que 100 MB são pulados: devolve falso.
bool searchFile(const QString& path, const boost::regex& pattern, FileHits& out);
bool searchText(const QString& path, const std::string& utf8, const boost::regex& pattern, FileHits& out);

// Substitui em um arquivo, mantendo codificação e fim de linha. Devolve quantas trocas fez; -1 em erro.
int replaceInFile(const QString& path, const Options& options, QString& error);

// Faz a busca (ou a substituição) fora da thread da interface.
class Worker : public QObject {
    Q_OBJECT
public:
    explicit Worker(const Options& options, bool replace) : options_(options), replace_(replace) {}
    void cancel() { cancel_ = true; }

public slots:
    void run();

signals:
    void fileDone(const FindInFiles::FileHits& hits);        // arquivo com achados
    void openFileInScope(const QString& path);                // substituir: arquivo aberto, trocado no documento pela janela
    void progress(int filesSearched);
    void finished(int totalHits, int filesWithHits, int filesSearched, bool cancelled);

private:
    Options options_;
    bool replace_;
    std::atomic_bool cancel_{false};
};

// Painel de resultados: um Scintilla somente leitura, estilizado como `searchResult`.
class ResultsPanel : public QWidget {
    Q_OBJECT
public:
    explicit ResultsPanel(QWidget* parent = nullptr);
    ScintillaEditBase* view() const { return view_; }
    void clear();
    void begin(const QString& text);
    void addFile(const FileHits& hits);
    void end(int totalHits, int filesWithHits, int filesSearched, bool cancelled);
    void applyTheme(const std::string& themePath);  // "" : estilos padrão
    QString plainText() const;
    // Abre o arquivo e a linha do resultado em `line` do painel (índice base 0). Falso se a linha não é um achado.
    bool activateLine(int line);
    // Finder::gotoNextFoundResult (Notepad++): do cursor do painel, vai ao PRÓXIMO (direction > 0) ou ANTERIOR achado, dando a volta, e o abre.
    // Devolve o número da linha do painel, ou -1 se não há achados.
    int gotoNextHit(int direction);

signals:
    void openRequested(const QString& path, int line, int start, int length);

private:
    struct LineInfo {
        QString path;
        int line = 0;
        int start = 0;
        int length = 0;
        bool isHit = false;
    };
    void append(const QString& text, int style);
    void appendHighlighted(const QString& prefix, const QString& lineText, int start, int length);
    void setDefaultStyles();

    ScintillaEditBase* view_;
    QVector<LineInfo> lines_;
    QString searchText_;
};

// Executa a busca (ou a substituição) numa thread e entrega os resultados ao painel.
class Runner : public QObject {
    Q_OBJECT
public:
    explicit Runner(ResultsPanel* panel, QObject* parent = nullptr);
    bool running() const { return !worker_.isNull(); }
    void start(const Options& options, bool replace);
    void stop();
    // Substituir em arquivo aberto (chamado na linha principal): devolve quantas trocas fez no documento, que é salvo.
    std::function<int(const QString& path, const Options& options)> replaceOpen;

signals:
    void statusChanged(const QString& text);
    void runningChanged(bool running);
    void resultsShown();

private:
    ResultsPanel* panel_;
    QPointer<Worker> worker_;
    int openTotal_ = 0;  // trocas e arquivos dos documentos abertos, somados ao resultado do trabalho
    int openFiles_ = 0;
};

}  // namespace FindInFiles

Q_DECLARE_METATYPE(FindInFiles::FileHits)

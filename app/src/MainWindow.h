// Janela principal do Quill para Linux: abas, menus e barra de status.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QMainWindow>
#include <QString>

#include <map>
#include <string>

#include "FileIO.h"
#include "FindOps.h"

class ScintillaEditBase;
class QTabWidget;
class QLabel;
class QCloseEvent;
class QMenu;
class FindDialog;
struct EncodingChoice;

// Estado de cada aba que não fica dentro do editor.
struct Document {
    std::string path;     // vazio enquanto o documento não tem nome
    TextFile format;      // codificação, BOM e fim de linha
    int untitled = 0;     // número de "Sem título N"
    bool dirty = false;   // há alterações não salvas
    std::string language = "Normal text";  // rótulo da linguagem na barra de status
};

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

    ScintillaEditBase* newDocument();
    bool openFile(const QString& path);
    bool saveCurrent();
    bool saveCurrentAs();
    bool saveCurrentTo(const QString& path);
    bool closeTab(int index);
    bool closeAll();
    // Dispara uma ação de menu pelo texto (sem &). Usado pelo autoteste.
    bool triggerAction(const QString& text);

    ScintillaEditBase* currentEditor() const;
    int tabCount() const;
    const Document* documentFor(ScintillaEditBase* editor) const;

protected:
    void closeEvent(QCloseEvent* event) override;

private:
    void createMenus();
    void createEditSubmenus(QMenu* edit);
    void createSearchMenu();
    void createViewMenu();
    void createFormatMenu();
    void createLanguageMenu();
    void setLanguage(const std::string& lexer, const std::string& label);
    std::string languageForPath(const std::string& path, std::string& label);
    void setDocumentEncoding(const std::string& iconvName, bool bom);
    void addEncodingActions(QMenu* menu, const std::vector<struct EncodingChoice>& list);
    void foldLevel(ScintillaEditBase* editor, int level, bool expand);
    void setTabColour(int colour);
    bool toggleTabBarOption(const char* which);
    FindOptions currentFindOptions();
    void showFindDialog();
    void connectEditor(ScintillaEditBase* editor);
    void updateTab(ScintillaEditBase* editor);
    void updateStatus();
    bool saveEditor(ScintillaEditBase* editor, const std::string& path);
    bool promptSaveIfDirty(ScintillaEditBase* editor);
    int indexOf(ScintillaEditBase* editor) const;

    QTabWidget* tabs_;
    QLabel* posLabel_;
    QLabel* lengthLabel_;
    QLabel* eolLabel_;
    QLabel* encodingLabel_;
    QLabel* modeLabel_;
    QLabel* languageLabel_ = nullptr;
    std::map<ScintillaEditBase*, Document> docs_;
    int untitledCounter_ = 0;
    FindDialog* findDialog_ = nullptr;
    bool distractionFree_ = false;
    FindOptions lastFind_;
};

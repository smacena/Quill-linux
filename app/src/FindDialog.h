// Janela Localizar / Substituir / Localizar em arquivos / Localizar em projetos / Marcar (IDD_FIND_REPLACE_DLG).
// Uma janela só, não modal, com abas; os controles mudam conforme a aba, como no Notepad++.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QDialog>
#include <QStringList>

class QCheckBox;
class QComboBox;
class QGroupBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QRadioButton;
class QSlider;
class QTabBar;

class FindDialog : public QDialog {
    Q_OBJECT

public:
    enum Tab { FindTab = 0, ReplaceTab = 1, FindInFilesTab = 2, FindInProjectsTab = 3, MarkTab = 4 };

    explicit FindDialog(QWidget* parent = nullptr);

    void showTab(Tab tab);
    Tab currentTab() const;

    QString findText() const;
    QString replaceText() const;
    QString filters() const;
    QString directory() const;
    bool matchCase() const;
    bool wholeWord() const;
    bool wrap() const;
    bool backward() const;
    bool inSelection() const;
    bool dotMatchesNewline() const;
    int searchMode() const;  // 0 normal, 1 estendida, 2 expressão regular
    bool subfolders() const;
    bool hiddenFolders() const;
    bool bookmarkLine() const;
    bool purgeForEachSearch() const;
    QList<int> checkedProjects() const;  // 0 a 2
    bool followCurrentDocument() const;

    void setFindText(const QString& text);
    void setDirectory(const QString& directory);
    void setFilters(const QString& filters);
    void setProjectsAvailable(const QList<bool>& available);
    void setStatus(const QString& text);
    void setInSelection(bool on);
    void setBusy(bool busy);  // Localizar em arquivos em andamento
    void rememberSearch();    // guarda o termo no histórico

signals:
    void findNextRequested();
    void countRequested();
    void findAllCurrentRequested();
    void findAllOpenedRequested();
    void replaceRequested();
    void replaceAllRequested();
    void replaceAllOpenedRequested();
    void findInFilesRequested(bool replace);
    void findInProjectsRequested(bool replace);
    void markAllRequested();
    void clearMarksRequested();
    void copyMarkedRequested();
    void inSelectionToggled(bool on);
    void stopRequested();
    void followRequested();  // "Follow current doc.": pede a pasta do documento atual

protected:
    void changeEvent(QEvent* event) override;
    void closeEvent(QCloseEvent* event) override;

private:
    void applyTab();
    void loadHistory();
    void updateTransparency(bool active);

    QTabBar* tabs_;
    QComboBox* find_;
    QComboBox* replace_;
    QComboBox* filters_;
    QComboBox* directory_;
    QLabel* replaceLabel_;
    QLabel* filtersLabel_;
    QLabel* directoryLabel_;
    QPushButton* browse_;
    QCheckBox* follow_;
    QCheckBox* backward_;
    QCheckBox* wholeWord_;
    QCheckBox* matchCase_;
    QCheckBox* wrap_;
    QCheckBox* inSelection_;
    QCheckBox* subfolders_;
    QCheckBox* hidden_;
    QCheckBox* bookmarkLine_;
    QCheckBox* purge_;
    QCheckBox* projects_[3];
    QGroupBox* modeBox_;
    QRadioButton* normal_;
    QRadioButton* extended_;
    QRadioButton* regex_;
    QCheckBox* dotNewline_;
    QGroupBox* transparencyBox_;
    QRadioButton* transOnBlur_;
    QRadioButton* transAlways_;
    QSlider* transSlider_;
    QCheckBox* transparencyOn_;
    QLabel* status_;
    QPushButton* findNext_;
    QPushButton* count_;
    QPushButton* findAllCurrent_;
    QPushButton* findAllOpened_;
    QPushButton* replace_btn_;
    QPushButton* replaceAll_;
    QPushButton* replaceAllOpened_;
    QPushButton* findAllFiles_;
    QPushButton* replaceInFiles_;
    QPushButton* stop_;
    QPushButton* markAll_;
    QPushButton* clearMarks_;
    QPushButton* copyMarked_;
    QPushButton* close_;
};

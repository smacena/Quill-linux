// Diálogo Localizar e Substituir (não modal).
//
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QDialog>

class QCheckBox;
class QComboBox;
class QLineEdit;
class QPushButton;

class FindDialog : public QDialog {
    Q_OBJECT

public:
    explicit FindDialog(QWidget* parent = nullptr);

    QString findText() const;
    QString replaceText() const;
    bool matchCase() const;
    bool wholeWord() const;
    bool wrap() const;
    bool dotMatchesNewline() const;
    int searchMode() const;  // 0 normal, 1 estendida, 2 expressão regular
    void setFindText(const QString& text);

signals:
    void findNextRequested();
    void findPrevRequested();
    void replaceRequested();
    void replaceAllRequested();
    void markAllRequested(int style);
    void countRequested();
    void unmarkAllRequested(int style);

private:
    QLineEdit* find_;
    QLineEdit* replace_;
    QCheckBox* matchCase_;
    QCheckBox* wholeWord_;
    QCheckBox* dotNewline_;
    QCheckBox* wrap_;
    QComboBox* mode_;
};

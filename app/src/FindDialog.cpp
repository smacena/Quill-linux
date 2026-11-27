// Diálogo Localizar e Substituir (não modal).
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include "FindDialog.h"

#include <QCheckBox>
#include <QComboBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

FindDialog::FindDialog(QWidget* parent) : QDialog(parent) {
    setWindowTitle(tr("Find / Replace"));

    find_ = new QLineEdit(this);
    replace_ = new QLineEdit(this);
    matchCase_ = new QCheckBox(tr("Match case"), this);
    wholeWord_ = new QCheckBox(tr("Whole word"), this);
    wrap_ = new QCheckBox(tr("Wrap around"), this);
    dotNewline_ = new QCheckBox(tr(". matches newline"), this);
    mode_ = new QComboBox(this);
    mode_->addItems({tr("Normal"), tr("Extended"), tr("Regular expression")});
    mode_->setToolTip(tr("Search mode"));
    wrap_->setChecked(true);

    QGridLayout* grid = new QGridLayout;
    grid->addWidget(new QLabel(tr("Find what:"), this), 0, 0);
    grid->addWidget(find_, 0, 1);
    grid->addWidget(new QLabel(tr("Replace with:"), this), 1, 0);
    grid->addWidget(replace_, 1, 1);

    auto button = [this](const QString& text, auto slot) {
        QPushButton* b = new QPushButton(text, this);
        connect(b, &QPushButton::clicked, this, slot);
        return b;
    };

    QVBoxLayout* buttons = new QVBoxLayout;
    buttons->addWidget(button(tr("Find Next"), [this]() { emit findNextRequested(); }));
    buttons->addWidget(button(tr("Find Previous"), [this]() { emit findPrevRequested(); }));
    buttons->addWidget(button(tr("Replace"), [this]() { emit replaceRequested(); }));
    buttons->addWidget(button(tr("Replace All"), [this]() { emit replaceAllRequested(); }));
    buttons->addWidget(button(tr("Count"), [this]() { emit countRequested(); }));
    buttons->addWidget(button(tr("Close"), [this]() { hide(); }));
    buttons->addStretch();

    QHBoxLayout* options = new QHBoxLayout;
    options->addWidget(matchCase_);
    options->addWidget(wholeWord_);
    options->addWidget(wrap_);
    options->addWidget(mode_);
    options->addWidget(dotNewline_);

    QVBoxLayout* left = new QVBoxLayout;
    left->addLayout(grid);
    left->addLayout(options);

    QHBoxLayout* root = new QHBoxLayout(this);
    root->addLayout(left);
    root->addLayout(buttons);
}

QString FindDialog::findText() const { return find_->text(); }
QString FindDialog::replaceText() const { return replace_->text(); }
bool FindDialog::matchCase() const { return matchCase_->isChecked(); }
bool FindDialog::wholeWord() const { return wholeWord_->isChecked(); }
bool FindDialog::wrap() const { return wrap_->isChecked(); }
bool FindDialog::dotMatchesNewline() const { return dotNewline_->isChecked(); }
int FindDialog::searchMode() const { return mode_->currentIndex(); }
void FindDialog::setFindText(const QString& text) { find_->setText(text); }

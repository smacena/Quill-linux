// Janela Localizar / Substituir / Localizar em arquivos / Localizar em projetos / Marcar.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include "FindDialog.h"
#include "Preferences.h"

#include <QCheckBox>
#include <QCloseEvent>
#include <QComboBox>
#include <QDir>
#include <QEvent>
#include <QFontDatabase>
#include <QFileDialog>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QSettings>
#include <QSlider>
#include <QTabBar>
#include <QVBoxLayout>

namespace {

QComboBox* historyCombo(QWidget* parent) {
    QComboBox* c = new QComboBox(parent);
    c->setEditable(true);
    c->setInsertPolicy(QComboBox::NoInsert);
    c->setMinimumWidth(300);
    c->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    return c;
}

// Parameters.cpp (feedFindHistoryParameters): nbMaxFindHistoryPath/Filter/Find/Replace, padrão 10, no máximo NB_MAX_FINDHISTORY_* = 30.
int historyLimit(const char* key) {
    return qBound(1, QSettings("Quill", "Quill").value(QStringLiteral("find/") + QLatin1String(key), 10).toInt(), 30);
}

void trimHistory(QComboBox* c, const char* limitKey) {
    const int limit = historyLimit(limitKey);
    while (c->count() > limit) c->removeItem(c->count() - 1);
}

void remember(QComboBox* c, const char* limitKey) {
    const QString text = c->currentText();
    if (text.isEmpty()) return;
    const int at = c->findText(text);
    if (at >= 0) c->removeItem(at);
    c->insertItem(0, text);
    c->setCurrentIndex(0);
    trimHistory(c, limitKey);
}

QStringList items(const QComboBox* c) {
    QStringList l;
    for (int i = 0; i < c->count(); ++i) l << c->itemText(i);
    return l;
}

}  // namespace

FindDialog::FindDialog(QWidget* parent) : QDialog(parent) {
    setWindowTitle(tr("Find"));
    tabs_ = new QTabBar(this);
    for (const QString& t : {tr("Find"), tr("Replace"), tr("Find in Files"), tr("Find in Projects"), tr("Mark")}) tabs_->addTab(t);
    tabs_->setExpanding(false);

    find_ = historyCombo(this);
    replace_ = historyCombo(this);
    filters_ = historyCombo(this);
    directory_ = historyCombo(this);
    replaceLabel_ = new QLabel(tr("Replace with :"), this);
    filtersLabel_ = new QLabel(tr("Filters :"), this);
    directoryLabel_ = new QLabel(tr("Directory :"), this);
    browse_ = new QPushButton(tr("..."), this);
    browse_->setFixedWidth(30);
    follow_ = new QCheckBox(tr("Follow current doc."), this);
    backward_ = new QCheckBox(tr("Backward direction"), this);
    wholeWord_ = new QCheckBox(tr("Match whole word only"), this);
    matchCase_ = new QCheckBox(tr("Match case"), this);
    wrap_ = new QCheckBox(tr("Wrap around"), this);
    wrap_->setChecked(true);
    inSelection_ = new QCheckBox(tr("In selection"), this);
    subfolders_ = new QCheckBox(tr("In all sub-folders"), this);
    subfolders_->setChecked(true);
    hidden_ = new QCheckBox(tr("In hidden folders"), this);
    bookmarkLine_ = new QCheckBox(tr("Bookmark line"), this);
    purge_ = new QCheckBox(tr("Purge for each search"), this);
    for (int i = 0; i < 3; ++i) projects_[i] = new QCheckBox(tr("Project Panel %1").arg(i + 1), this);

    modeBox_ = new QGroupBox(tr("Search Mode"), this);
    normal_ = new QRadioButton(tr("Normal"), modeBox_);
    extended_ = new QRadioButton(tr("Extended (\\n, \\r, \\t, \\0, \\x...)"), modeBox_);
    regex_ = new QRadioButton(tr("Regular expression"), modeBox_);
    dotNewline_ = new QCheckBox(tr(". matches newline"), modeBox_);
    normal_->setChecked(true);
    QVBoxLayout* modeLayout = new QVBoxLayout(modeBox_);
    modeLayout->addWidget(normal_);
    modeLayout->addWidget(extended_);
    QHBoxLayout* regexRow = new QHBoxLayout;
    regexRow->addWidget(regex_);
    regexRow->addWidget(dotNewline_);
    modeLayout->addLayout(regexRow);
    dotNewline_->setEnabled(false);
    connect(regex_, &QRadioButton::toggled, dotNewline_, &QCheckBox::setEnabled);

    transparencyBox_ = new QGroupBox(tr("Transparency"), this);
    transparencyBox_->setCheckable(true);
    transparencyBox_->setChecked(false);
    transOnBlur_ = new QRadioButton(tr("On losing focus"), transparencyBox_);
    transAlways_ = new QRadioButton(tr("Always"), transparencyBox_);
    transOnBlur_->setChecked(true);
    transSlider_ = new QSlider(Qt::Horizontal, transparencyBox_);
    transSlider_->setRange(20, 255);
    transSlider_->setValue(150);
    QGridLayout* transLayout = new QGridLayout(transparencyBox_);
    transLayout->addWidget(transOnBlur_, 0, 0);
    transLayout->addWidget(transAlways_, 0, 1);
    transLayout->addWidget(transSlider_, 1, 0, 1, 2);
    connect(transparencyBox_, &QGroupBox::toggled, this, [this]() { updateTransparency(isActiveWindow()); });
    connect(transAlways_, &QRadioButton::toggled, this, [this]() { updateTransparency(isActiveWindow()); });
    connect(transSlider_, &QSlider::valueChanged, this, [this]() { updateTransparency(isActiveWindow()); });

    status_ = new QLabel(this);
    status_->setWordWrap(true);

    auto button = [this](const QString& text) {
        QPushButton* b = new QPushButton(text, this);
        b->setAutoDefault(false);
        return b;
    };
    findNext_ = button(tr("Find Next"));
    count_ = button(tr("Count"));
    findAllCurrent_ = button(tr("Find All in Current Document"));
    findAllOpened_ = button(tr("Find All in All Opened Documents"));
    replace_btn_ = button(tr("Replace"));
    replaceAll_ = button(tr("Replace All"));
    replaceAllOpened_ = button(tr("Replace All in All Opened Documents"));
    findAllFiles_ = button(tr("Find All"));
    replaceInFiles_ = button(tr("Replace in Files"));
    stop_ = button(tr("Stop"));
    markAll_ = button(tr("Mark All"));
    clearMarks_ = button(tr("Clear all marks"));
    copyMarked_ = button(tr("Copy Marked Text"));
    close_ = button(tr("Close"));
    findNext_->setDefault(true);
    stop_->setEnabled(false);

    // Posições: o campo ocupa as colunas 1 e 2; os botões ficam na coluna 3.
    QGridLayout* grid = new QGridLayout;
    grid->addWidget(new QLabel(tr("Find what :"), this), 0, 0);
    grid->addWidget(find_, 0, 1, 1, 2);
    grid->addWidget(replaceLabel_, 1, 0);
    grid->addWidget(replace_, 1, 1, 1, 2);
    grid->addWidget(filtersLabel_, 2, 0);
    grid->addWidget(filters_, 2, 1, 1, 2);
    grid->addWidget(directoryLabel_, 3, 0);
    grid->addWidget(directory_, 3, 1);
    grid->addWidget(browse_, 3, 2);
    grid->addWidget(follow_, 4, 1, 1, 2);
    for (int i = 0; i < 3; ++i) grid->addWidget(projects_[i], 3 + i, 1, 1, 2);

    QVBoxLayout* checks = new QVBoxLayout;
    for (QWidget* w : std::initializer_list<QWidget*>{backward_, wholeWord_, matchCase_, wrap_, inSelection_, subfolders_, hidden_, bookmarkLine_, purge_}) checks->addWidget(w);
    checks->addStretch();

    QVBoxLayout* right = new QVBoxLayout;
    for (QWidget* w : std::initializer_list<QWidget*>{findNext_, count_, findAllCurrent_, findAllOpened_, replace_btn_, replaceAll_, replaceAllOpened_,
                                                      findAllFiles_, replaceInFiles_, stop_, markAll_, clearMarks_, copyMarked_}) right->addWidget(w);
    right->addStretch();
    right->addWidget(close_);

    QVBoxLayout* leftColumn = new QVBoxLayout;
    leftColumn->addLayout(grid);
    QHBoxLayout* middle = new QHBoxLayout;
    middle->addLayout(checks);
    QVBoxLayout* groups = new QVBoxLayout;
    groups->addWidget(modeBox_);
    groups->addWidget(transparencyBox_);
    middle->addLayout(groups, 1);
    leftColumn->addLayout(middle);

    QHBoxLayout* body = new QHBoxLayout;
    body->addLayout(leftColumn, 1);
    body->addLayout(right);
    QVBoxLayout* root = new QVBoxLayout(this);
    root->addWidget(tabs_);
    root->addLayout(body, 1);
    root->addWidget(status_);

    connect(tabs_, &QTabBar::currentChanged, this, [this]() { applyTab(); });
    connect(findNext_, &QPushButton::clicked, this, [this]() { rememberSearch(); emit findNextRequested(); });
    connect(count_, &QPushButton::clicked, this, [this]() { rememberSearch(); emit countRequested(); });
    connect(findAllCurrent_, &QPushButton::clicked, this, [this]() { rememberSearch(); emit findAllCurrentRequested(); });
    connect(findAllOpened_, &QPushButton::clicked, this, [this]() { rememberSearch(); emit findAllOpenedRequested(); });
    connect(replace_btn_, &QPushButton::clicked, this, [this]() { rememberSearch(); emit replaceRequested(); });
    connect(replaceAll_, &QPushButton::clicked, this, [this]() { rememberSearch(); emit replaceAllRequested(); });
    connect(replaceAllOpened_, &QPushButton::clicked, this, [this]() { rememberSearch(); emit replaceAllOpenedRequested(); });
    connect(findAllFiles_, &QPushButton::clicked, this, [this]() {
        rememberSearch();
        if (currentTab() == FindInProjectsTab) emit findInProjectsRequested(false);
        else emit findInFilesRequested(false);
    });
    connect(replaceInFiles_, &QPushButton::clicked, this, [this]() {
        rememberSearch();
        if (currentTab() == FindInProjectsTab) emit findInProjectsRequested(true);
        else emit findInFilesRequested(true);
    });
    connect(stop_, &QPushButton::clicked, this, &FindDialog::stopRequested);
    connect(markAll_, &QPushButton::clicked, this, [this]() { rememberSearch(); emit markAllRequested(); });
    connect(clearMarks_, &QPushButton::clicked, this, &FindDialog::clearMarksRequested);
    connect(copyMarked_, &QPushButton::clicked, this, &FindDialog::copyMarkedRequested);
    connect(close_, &QPushButton::clicked, this, [this]() { hide(); });
    connect(inSelection_, &QCheckBox::toggled, this, &FindDialog::inSelectionToggled);
    connect(follow_, &QCheckBox::toggled, this, [this](bool on) { directory_->setEnabled(!on); browse_->setEnabled(!on); if (on) emit followRequested(); });
    connect(browse_, &QPushButton::clicked, this, [this]() {
        const QString d = QFileDialog::getExistingDirectory(this, tr("Folder"), directory_->currentText());
        if (!d.isEmpty()) directory_->setCurrentText(d);
    });
    connect(find_->lineEdit(), &QLineEdit::returnPressed, this, [this]() {
        switch (currentTab()) {
            case FindTab: case ReplaceTab: findNext_->click(); break;
            case FindInFilesTab: case FindInProjectsTab: findAllFiles_->click(); break;
            case MarkTab: markAll_->click(); break;
        }
    });

    if (QSettings("Quill", "Quill").value("monospacedFontFindDlg", false).toBool()) {  // fonte de largura fixa nos campos
        QFont mono = QFontDatabase::systemFont(QFontDatabase::FixedFont);
        for (QComboBox* c : {find_, replace_, filters_, directory_}) c->setFont(mono);
    }
    loadHistory();
    // FindReplaceDlg.cpp: a busca para trás com expressão regular fica desligada, a menos que regexBackward4PowerUser esteja ligado.
    auto updateBackwardAllowed = [this]() {
        const bool allowed = !regex_->isChecked() || Prefs::flag("regexBackward4PowerUser");
        backward_->setEnabled(allowed);
        if (!allowed) backward_->setChecked(false);
    };
    connect(regex_, &QRadioButton::toggled, this, updateBackwardAllowed);
    updateBackwardAllowed();
    resize(640, 360);
    applyTab();
}

void FindDialog::loadHistory() {
    QSettings s("Quill", "Quill");
    find_->addItems(s.value("find/history").toStringList());
    replace_->addItems(s.value("find/replaceHistory").toStringList());
    filters_->addItems(s.value("find/filterHistory", QStringList{"*.*"}).toStringList());
    directory_->addItems(s.value("find/directoryHistory").toStringList());
    trimHistory(find_, "nbMaxFindHistoryFind");
    trimHistory(replace_, "nbMaxFindHistoryReplace");
    trimHistory(filters_, "nbMaxFindHistoryFilter");
    trimHistory(directory_, "nbMaxFindHistoryPath");
    // Parameters.cpp (FindHistory): transparencyMode 0 nenhuma, 1 ao perder o foco, 2 sempre; transparency (volume).
    {
        const int mode = qBound(0, s.value("find/transparencyMode", 0).toInt(), 2);
        transSlider_->setValue(qBound(transSlider_->minimum(), s.value("find/transparency", transSlider_->value()).toInt(), transSlider_->maximum()));
        transAlways_->setChecked(mode == 2);
        transOnBlur_->setChecked(mode != 2);
        transparencyBox_->setChecked(mode != 0);
    }
    find_->setCurrentText(QString());
    replace_->setCurrentText(QString());
    if (filters_->count()) filters_->setCurrentIndex(0);
    if (directory_->count()) directory_->setCurrentIndex(0);
    else directory_->setCurrentText(QDir::homePath());
    matchCase_->setChecked(s.value("find/matchCase", false).toBool());
    wholeWord_->setChecked(s.value("find/matchWord", false).toBool());
    wrap_->setChecked(s.value("find/wrap", true).toBool());
    subfolders_->setChecked(s.value("find/fifRecuisive", true).toBool());
    hidden_->setChecked(s.value("find/fifInHiddenFolder", false).toBool());
    const int mode = s.value("find/mode", 0).toInt();
    (mode == 1 ? extended_ : mode == 2 ? regex_ : normal_)->setChecked(true);
    dotNewline_->setChecked(s.value("find/dotNewline", false).toBool());
    purge_->setChecked(s.value("find/purge", false).toBool());
    bookmarkLine_->setChecked(s.value("find/bookmarkLine", false).toBool());
    // Parameters.cpp (FindHistory): directionDown (padrão sim) e fifProjectPanel1..3; FindReplaceDlg.cpp marca
    // IDC_BACKWARDDIRECTION com !_isDirectionDown e as caixas dos painéis de projeto com _isFifProjectPanel_N.
    backward_->setChecked(!s.value("find/directionDown", true).toBool());
    for (int i = 0; i < 3; ++i) projects_[i]->setChecked(s.value(QStringLiteral("find/fifProjectPanel%1").arg(i + 1), false).toBool());
}

void FindDialog::rememberSearch() {
    remember(find_, "nbMaxFindHistoryFind");
    remember(replace_, "nbMaxFindHistoryReplace");
    remember(filters_, "nbMaxFindHistoryFilter");
    remember(directory_, "nbMaxFindHistoryPath");
    QSettings s("Quill", "Quill");
    s.setValue("find/history", items(find_));
    s.setValue("find/replaceHistory", items(replace_));
    s.setValue("find/filterHistory", items(filters_));
    s.setValue("find/directoryHistory", items(directory_));
    s.setValue("find/matchCase", matchCase());
    s.setValue("find/matchWord", wholeWord());
    s.setValue("find/wrap", wrap());
    s.setValue("find/fifRecuisive", subfolders());
    s.setValue("find/fifInHiddenFolder", hiddenFolders());
    s.setValue("find/mode", searchMode());
    s.setValue("find/dotNewline", dotMatchesNewline());
    s.setValue("find/purge", purgeForEachSearch());
    s.setValue("find/transparencyMode", !transparencyBox_->isChecked() ? 0 : (transAlways_->isChecked() ? 2 : 1));
    s.setValue("find/transparency", transSlider_->value());
    s.setValue("find/bookmarkLine", bookmarkLine());
    s.setValue("find/directionDown", !backward());
    for (int i = 0; i < 3; ++i) s.setValue(QStringLiteral("find/fifProjectPanel%1").arg(i + 1), projects_[i]->isChecked());
}

void FindDialog::showTab(Tab tab) {
    tabs_->setCurrentIndex(tab);
    applyTab();
    show();
    raise();
    activateWindow();
    find_->setFocus();
    find_->lineEdit()->selectAll();
}

FindDialog::Tab FindDialog::currentTab() const { return static_cast<Tab>(tabs_->currentIndex()); }

// Mostra só os controles da aba.
void FindDialog::applyTab() {
    const Tab t = currentTab();
    const bool find = t == FindTab, replace = t == ReplaceTab, files = t == FindInFilesTab, projects = t == FindInProjectsTab, mark = t == MarkTab;
    const bool anyFiles = files || projects;
    setWindowTitle(tabs_->tabText(t));
    replaceLabel_->setVisible(replace || anyFiles);
    replace_->setVisible(replace || anyFiles);
    filtersLabel_->setVisible(anyFiles);
    filters_->setVisible(anyFiles);
    directoryLabel_->setVisible(files);
    directory_->setVisible(files);
    browse_->setVisible(files);
    follow_->setVisible(files);
    for (int i = 0; i < 3; ++i) projects_[i]->setVisible(projects);
    backward_->setVisible(find || replace);
    wrap_->setVisible(find || replace || mark);
    inSelection_->setVisible(find || replace || mark);
    wholeWord_->setVisible(true);
    matchCase_->setVisible(true);
    subfolders_->setVisible(files);
    hidden_->setVisible(files);
    bookmarkLine_->setVisible(mark);
    purge_->setVisible(mark);
    findNext_->setVisible(find || replace);
    count_->setVisible(find || mark);
    findAllCurrent_->setVisible(find);
    findAllOpened_->setVisible(find);
    replace_btn_->setVisible(replace);
    replaceAll_->setVisible(replace);
    replaceAllOpened_->setVisible(replace);
    findAllFiles_->setVisible(anyFiles);
    replaceInFiles_->setVisible(anyFiles);
    stop_->setVisible(anyFiles);
    markAll_->setVisible(mark);
    clearMarks_->setVisible(mark);
    copyMarked_->setVisible(mark);
    if (!anyFiles) status_->clear();
    adjustSize();
}

QString FindDialog::findText() const { return find_->currentText(); }
QString FindDialog::replaceText() const { return replace_->currentText(); }
QString FindDialog::filters() const { return filters_->currentText().isEmpty() ? QStringLiteral("*.*") : filters_->currentText(); }
QString FindDialog::directory() const { return directory_->currentText(); }
bool FindDialog::matchCase() const { return matchCase_->isChecked(); }
bool FindDialog::wholeWord() const { return wholeWord_->isChecked(); }
bool FindDialog::wrap() const { return wrap_->isChecked(); }
bool FindDialog::backward() const { return backward_->isChecked(); }
bool FindDialog::inSelection() const { return inSelection_->isChecked() && inSelection_->isVisible(); }
bool FindDialog::dotMatchesNewline() const { return dotNewline_->isChecked(); }
int FindDialog::searchMode() const { return extended_->isChecked() ? 1 : regex_->isChecked() ? 2 : 0; }
bool FindDialog::subfolders() const { return subfolders_->isChecked(); }
bool FindDialog::hiddenFolders() const { return hidden_->isChecked(); }
bool FindDialog::bookmarkLine() const { return bookmarkLine_->isChecked(); }
bool FindDialog::purgeForEachSearch() const { return purge_->isChecked(); }
bool FindDialog::followCurrentDocument() const { return follow_->isChecked(); }
QList<int> FindDialog::checkedProjects() const {
    QList<int> l;
    for (int i = 0; i < 3; ++i) if (projects_[i]->isChecked()) l << i;
    return l;
}
void FindDialog::setFindText(const QString& text) { find_->setCurrentText(text); }
void FindDialog::setDirectory(const QString& directory) { directory_->setCurrentText(directory); }
void FindDialog::setFilters(const QString& filters) { filters_->setCurrentText(filters); }
void FindDialog::setProjectsAvailable(const QList<bool>& available) {
    // FindReplaceDlg::enableProjectCheckmarks: painel de projeto fechado desmarca e desliga a caixa dele.
    for (int i = 0; i < 3 && i < available.size(); ++i) {
        projects_[i]->setEnabled(available[i]);
        if (!available[i]) projects_[i]->setChecked(false);
    }
}
void FindDialog::setStatus(const QString& text) { status_->setText(text); }
void FindDialog::setInSelection(bool on) { inSelection_->setChecked(on); }
void FindDialog::setBusy(bool busy) {
    findAllFiles_->setEnabled(!busy);
    replaceInFiles_->setEnabled(!busy);
    stop_->setEnabled(busy);
}

// Transparência: ao perder o foco ou sempre.
void FindDialog::updateTransparency(bool active) {
    if (!transparencyBox_->isChecked()) {
        setWindowOpacity(1.0);
        return;
    }
    const bool translucent = transAlways_->isChecked() || !active;
    setWindowOpacity(translucent ? transSlider_->value() / 255.0 : 1.0);
}

void FindDialog::changeEvent(QEvent* event) {
    QDialog::changeEvent(event);
    if (event->type() == QEvent::ActivationChange) updateTransparency(isActiveWindow());
}

void FindDialog::closeEvent(QCloseEvent* event) {
    rememberSearch();
    QDialog::closeEvent(event);
}

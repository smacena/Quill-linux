// Painel de projeto: lê e grava o XML de espaço de trabalho do Notepad++ (Project > Folder > File).
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include "ProjectPanel.h"

#include <QDir>
#include <QSettings>
#include "ExternalOpen.h"
#include <QDirIterator>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QInputDialog>
#include <QMenu>
#include <QMessageBox>
#include <QToolButton>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>

namespace {
constexpr int kKind = Qt::UserRole;      // 0 raiz, 1 pasta, 2 arquivo
constexpr int kPath = Qt::UserRole + 1;  // caminho absoluto do arquivo
}  // namespace

namespace {

// Preferências > Diversos > "Workspace file ext." (padrão xml): a extensão das janelas de abrir e salvar o espaço de trabalho, e a que se acrescenta a um nome sem extensão.
QString workspaceExtension() {
    QString ext = QSettings("Quill", "Quill").value("workspaceExt", "xml").toString().trimmed();
    if (ext.startsWith(QLatin1Char('.'))) ext.remove(0, 1);
    return ext.isEmpty() ? QStringLiteral("xml") : ext;
}

QString withWorkspaceExtension(QString file) {
    if (!file.isEmpty() && QFileInfo(file).suffix().isEmpty()) file += QLatin1Char('.') + workspaceExtension();
    return file;
}

}  // namespace

ProjectPanel::ProjectPanel(QWidget* parent) : QWidget(parent) {
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    QToolButton* workspace = new QToolButton(this);
    workspace->setText(tr("Workspace"));
    workspace->setPopupMode(QToolButton::InstantPopup);
    workspace->setAccessibleName(tr("Workspace menu"));
    QMenu* menu = new QMenu(workspace);
    connect(menu->addAction(tr("New Workspace")), &QAction::triggered, this, [this]() { newWorkspace(); });
    connect(menu->addAction(tr("Open Workspace...")), &QAction::triggered, this, [this]() {
        const QString file = External::openFile(this, tr("Open Workspace"), QString(), tr("Workspace (*.%1)").arg(workspaceExtension()));
        if (!file.isEmpty() && !openWorkspace(file)) QMessageBox::warning(this, tr("Workspace"), tr("The workspace file could not be read."));
    });
    connect(menu->addAction(tr("Reload Workspace")), &QAction::triggered, this, [this]() { if (!path_.isEmpty()) openWorkspace(path_); });
    menu->addSeparator();
    connect(menu->addAction(tr("Save")), &QAction::triggered, this, [this]() {
        if (!saveWorkspace()) {
            const QString file = withWorkspaceExtension(External::saveFile(this, tr("Save Workspace"), QString(), tr("Workspace (*.%1)").arg(workspaceExtension())));
            if (!file.isEmpty()) saveWorkspaceAs(file);
        }
    });
    connect(menu->addAction(tr("Save As...")), &QAction::triggered, this, [this]() {
        const QString file = withWorkspaceExtension(External::saveFile(this, tr("Save Workspace As"), path_, tr("Workspace (*.%1)").arg(workspaceExtension())));
        if (!file.isEmpty()) saveWorkspaceAs(file);
    });
    workspace->setMenu(menu);
    layout->addWidget(workspace);

    tree_ = new QTreeWidget(this);
    tree_->setHeaderHidden(true);
    tree_->setContextMenuPolicy(Qt::CustomContextMenu);
    tree_->setAccessibleName(tr("Project tree"));
    layout->addWidget(tree_, 1);
    connect(tree_, &QWidget::customContextMenuRequested, this, [this](const QPoint& p) { showMenu(p); });
    connect(tree_, &QTreeWidget::itemActivated, this, [this](QTreeWidgetItem* item) {
        if (item->data(0, kKind).toInt() == FileItem) emit openRequested(item->data(0, kPath).toString());
    });
    newWorkspace();
}

void ProjectPanel::newWorkspace() {
    tree_->clear();
    path_.clear();
    auto* root = new QTreeWidgetItem(tree_, QStringList(tr("Workspace")));
    root->setData(0, kKind, Root);
    root->setExpanded(true);
    dirty_ = false;
    emit workspaceChanged();
}

QString ProjectPanel::projectName() const { return tree_->topLevelItemCount() ? tree_->topLevelItem(0)->text(0) : QString(); }

QTreeWidgetItem* ProjectPanel::addFolder(QTreeWidgetItem* parent, const QString& name) {
    if (!parent) parent = tree_->topLevelItem(0);
    auto* item = new QTreeWidgetItem(parent, QStringList(name));
    item->setData(0, kKind, FolderItem);
    parent->setExpanded(true);
    markDirty();
    return item;
}

QTreeWidgetItem* ProjectPanel::addFile(QTreeWidgetItem* parent, const QString& absolutePath) {
    if (!parent) parent = tree_->topLevelItem(0);
    if (parent->data(0, kKind).toInt() == FileItem) parent = parent->parent();
    auto* item = new QTreeWidgetItem(parent, QStringList(QFileInfo(absolutePath).fileName()));
    item->setData(0, kKind, FileItem);
    item->setData(0, kPath, absolutePath);
    item->setToolTip(0, absolutePath);
    parent->setExpanded(true);
    markDirty();
    return item;
}

void ProjectPanel::addFilesFromDirectory(QTreeWidgetItem* parent, const QString& directory) {
    QDirIterator it(directory, QDir::Files | QDir::NoDotAndDotDot, QDirIterator::NoIteratorFlags);
    QStringList names;
    while (it.hasNext()) names << it.next();
    names.sort();
    for (const QString& f : names) addFile(parent, f);
}

void ProjectPanel::removeItem(QTreeWidgetItem* item) {
    if (!item || item->data(0, kKind).toInt() == Root) return;
    delete item;
    markDirty();
}

void ProjectPanel::moveItem(QTreeWidgetItem* item, int delta) {
    if (!item || !item->parent()) return;
    QTreeWidgetItem* parent = item->parent();
    const int index = parent->indexOfChild(item);
    const int target = index + delta;
    if (target < 0 || target >= parent->childCount()) return;
    parent->takeChild(index);
    parent->insertChild(target, item);
    tree_->setCurrentItem(item);
    markDirty();
}

void ProjectPanel::markDirty() {
    dirty_ = true;
    if (!path_.isEmpty()) saveWorkspace();  // com arquivo definido, grava a cada mudança
    emit workspaceChanged();
}

void ProjectPanel::collect(QTreeWidgetItem* item, QStringList& out) const {
    if (item->data(0, kKind).toInt() == FileItem) out << item->data(0, kPath).toString();
    for (int i = 0; i < item->childCount(); ++i) collect(item->child(i), out);
}

QStringList ProjectPanel::files() const {
    QStringList out;
    for (int i = 0; i < tree_->topLevelItemCount(); ++i) collect(tree_->topLevelItem(i), out);
    return out;
}

void ProjectPanel::writeNode(QXmlStreamWriter& xml, QTreeWidgetItem* item, const QString& base) const {
    for (int i = 0; i < item->childCount(); ++i) {
        QTreeWidgetItem* child = item->child(i);
        if (child->data(0, kKind).toInt() == FolderItem) {
            xml.writeStartElement(QStringLiteral("Folder"));
            xml.writeAttribute(QStringLiteral("name"), child->text(0));
            writeNode(xml, child, base);
            xml.writeEndElement();
        } else {
            xml.writeEmptyElement(QStringLiteral("File"));
            xml.writeAttribute(QStringLiteral("name"), QDir(base).relativeFilePath(child->data(0, kPath).toString()));
        }
    }
}

bool ProjectPanel::saveWorkspaceAs(const QString& path) {
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) return false;
    QXmlStreamWriter xml(&file);
    xml.setAutoFormatting(true);
    xml.writeStartDocument();
    xml.writeStartElement(QStringLiteral("NotepadPlus"));
    xml.writeStartElement(QStringLiteral("Project"));
    xml.writeAttribute(QStringLiteral("name"), projectName());
    if (tree_->topLevelItemCount()) writeNode(xml, tree_->topLevelItem(0), QFileInfo(path).absolutePath());
    xml.writeEndElement();
    xml.writeEndElement();
    xml.writeEndDocument();
    path_ = path;
    dirty_ = false;
    return true;
}

bool ProjectPanel::saveWorkspace() { return !path_.isEmpty() && saveWorkspaceAs(path_); }

bool ProjectPanel::openWorkspace(const QString& path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return false;
    QXmlStreamReader xml(&file);
    tree_->clear();
    const QString base = QFileInfo(path).absolutePath();
    QTreeWidgetItem* root = nullptr;
    QList<QTreeWidgetItem*> stack;
    while (!xml.atEnd()) {
        xml.readNext();
        if (xml.isStartElement()) {
            if (xml.name() == QLatin1String("Project")) {
                root = new QTreeWidgetItem(tree_, QStringList(xml.attributes().value(QLatin1String("name")).toString()));
                root->setData(0, kKind, Root);
                stack = {root};
            } else if (xml.name() == QLatin1String("Folder") && !stack.isEmpty()) {
                auto* f = new QTreeWidgetItem(stack.last(), QStringList(xml.attributes().value(QLatin1String("name")).toString()));
                f->setData(0, kKind, FolderItem);
                stack << f;
            } else if (xml.name() == QLatin1String("File") && !stack.isEmpty()) {
                const QString rel = xml.attributes().value(QLatin1String("name")).toString();
                const QString abs = QDir::isAbsolutePath(rel) ? rel : QDir::cleanPath(base + "/" + rel);
                auto* f = new QTreeWidgetItem(stack.last(), QStringList(QFileInfo(abs).fileName()));
                f->setData(0, kKind, FileItem);
                f->setData(0, kPath, abs);
                f->setToolTip(0, abs);
            }
        } else if (xml.isEndElement() && xml.name() == QLatin1String("Folder") && stack.size() > 1) {
            stack.removeLast();
        }
    }
    if (xml.hasError() || !root) {
        newWorkspace();
        return false;
    }
    tree_->expandAll();
    path_ = path;
    dirty_ = false;
    emit workspaceChanged();
    return true;
}

void ProjectPanel::showMenu(const QPoint& pos) {
    QTreeWidgetItem* item = tree_->itemAt(pos);
    if (!item) item = tree_->topLevelItem(0);
    const int kind = item->data(0, kKind).toInt();
    QMenu menu(this);
    QAction* addFolderAction = nullptr;
    QAction* addFilesAction = nullptr;
    QAction* addDirAction = nullptr;
    if (kind != FileItem) {
        addFolderAction = menu.addAction(tr("Add Folder"));
        addFilesAction = menu.addAction(tr("Add Files..."));
        addDirAction = menu.addAction(tr("Add Files from Directory..."));
    }
    QAction* renameAction = menu.addAction(tr("Rename"));
    QAction* upAction = kind == Root ? nullptr : menu.addAction(tr("Move Up"));
    QAction* downAction = kind == Root ? nullptr : menu.addAction(tr("Move Down"));
    QAction* removeAction = kind == Root ? nullptr : menu.addAction(tr("Remove"));
    QAction* chosen = menu.exec(tree_->viewport()->mapToGlobal(pos));
    if (!chosen) return;
    if (chosen == addFolderAction) {
        bool ok = false;
        const QString name = QInputDialog::getText(this, tr("Add Folder"), tr("Name:"), QLineEdit::Normal, QString(), &ok);
        if (ok && !name.isEmpty()) addFolder(item, name);
    } else if (chosen == addFilesAction) {
        for (const QString& f : QFileDialog::getOpenFileNames(this, tr("Add Files"))) addFile(item, f);
    } else if (chosen == addDirAction) {
        const QString dir = QFileDialog::getExistingDirectory(this, tr("Add Files from Directory"));
        if (!dir.isEmpty()) addFilesFromDirectory(item, dir);
    } else if (chosen == renameAction) {
        bool ok = false;
        const QString name = QInputDialog::getText(this, tr("Rename"), tr("Name:"), QLineEdit::Normal, item->text(0), &ok);
        if (ok && !name.isEmpty()) { item->setText(0, name); markDirty(); }
    } else if (chosen == upAction) {
        moveItem(item, -1);
    } else if (chosen == downAction) {
        moveItem(item, 1);
    } else if (chosen == removeAction) {
        removeItem(item);
    }
}

// Painel de projeto no formato de espaço de trabalho do Notepad++ (XML): projeto com pastas e arquivos.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QStringList>
#include <QWidget>

class QTreeWidget;
class QTreeWidgetItem;
class QMenu;

class ProjectPanel : public QWidget {
    Q_OBJECT

public:
    explicit ProjectPanel(QWidget* parent = nullptr);

    QTreeWidget* tree() const { return tree_; }
    QString workspacePath() const { return path_; }
    bool isDirty() const { return dirty_; }
    QStringList files() const;       // todos os arquivos do projeto, caminhos absolutos
    QString projectName() const;

    // Operações (também usadas pelos menus e pelos testes).
    void newWorkspace();
    bool openWorkspace(const QString& path);
    bool saveWorkspace();
    bool saveWorkspaceAs(const QString& path);
    QTreeWidgetItem* addFolder(QTreeWidgetItem* parent, const QString& name);
    QTreeWidgetItem* addFile(QTreeWidgetItem* parent, const QString& absolutePath);
    void addFilesFromDirectory(QTreeWidgetItem* parent, const QString& directory);
    void removeItem(QTreeWidgetItem* item);
    void moveItem(QTreeWidgetItem* item, int delta);

signals:
    void openRequested(const QString& path);
    void workspaceChanged();

private:
    enum Kind { Root = 0, FolderItem = 1, FileItem = 2 };
    void showMenu(const QPoint& pos);
    void markDirty();
    void writeNode(class QXmlStreamWriter& xml, QTreeWidgetItem* item, const QString& base) const;
    void collect(QTreeWidgetItem* item, QStringList& out) const;
    void setTitle();

    QTreeWidget* tree_;
    QString path_;
    bool dirty_ = false;
};

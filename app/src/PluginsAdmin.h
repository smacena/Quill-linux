// Gerenciador de plugins: plugins instalados (ativar, desativar, remover, instalar de um arquivo) e catálogo
// com base na lista oficial do Notepad++ (nppPluginList).
//
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QByteArray>
#include <QList>
#include <QString>
#include <QStringList>

class QWidget;

namespace PluginsAdmin {

struct CatalogEntry {
    QString name;
    QString version;
    QString description;
    QString homepage;
    QString bundled;  // plugin do Quill que faz o mesmo (arquivo, sem .so); vazio: só existe em DLL do Windows
};

// Lista oficial (JSON do nppPluginList: campo "npp-plugins").
QList<CatalogEntry> parseCatalog(const QByteArray& json);

// Plugin do Quill que equivale ao plugin do catálogo; vazio se não houver.
QString bundledFor(const QString& catalogName);

// Plugins desativados pelo usuário (nomes de arquivo .so), guardados nas configurações.
QStringList disabledPlugins();
void setPluginEnabled(const QString& file, bool enabled);

// Pasta dos plugins do usuário.
QString userPluginDirectory();

// Atualização de plugins do usuário: cada plugin pode ter ao lado um <nome>.json com {"name","version","manifestUrl"};
// o manifesto remoto traz {"version","url"}. Procura as versões novas (curl) e baixa o .so novo, guardando o antigo em .old.
struct UpdateInfo {
    QString name;
    QString file;           // caminho do .so instalado
    QString installed;
    QString available;      // versão do manifesto remoto
    QString downloadUrl;
    bool newer = false;
};
QList<UpdateInfo> checkUpdates(const QString& directory);
bool applyUpdate(const UpdateInfo& update, QString& error);

// Janela do gerenciador. `loaded`: nomes dos plugins carregados agora, com o arquivo de cada um ("Nome\tarquivo.so").
void showDialog(QWidget* parent, const QStringList& loaded);

}  // namespace PluginsAdmin

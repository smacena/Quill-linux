// Gerenciador de plugins.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include "PluginsAdmin.h"

#include <QCoreApplication>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QProcess>
#include <QPushButton>
#include <QSettings>
#include <QStandardPaths>
#include <QTabWidget>
#include <QTabBar>
#include <QTableWidget>
#include <QVBoxLayout>

namespace PluginsAdmin {

namespace {

const char* kCatalogUrl = "https://raw.githubusercontent.com/notepad-plus-plus/nppPluginList/master/src/pl.x64.json";

QString cacheFile() { return QDir::homePath() + QStringLiteral("/.cache/quill/pluginlist.json"); }

}  // namespace

QString bundledFor(const QString& name) {
    static const QList<QPair<QString, QString>> table = {
        {"Mime tools", "mimetools"},   {"Npp Converter", "converter"}, {"NppExport", "nppexport"},  {"ComparePlus", "compare"},
        {"XML Tools", "xmltools"},     {"HEX-Editor", "hexeditor"},    {"DSpellCheck", "spellcheck"}, {"NppExec", "exec"},
        {"exec++", "exec"},            {"Explorer", "explorer"},       {"JSON Viewer", "jsonviewer"}, {"NppFTP", "ftp"},
        {"JSON Tools", "jsonviewer"},  {"Simplify Json", "jsonviewer"}, {"Markdown Panel", "markdownviewer"},
        {"Modern Markdown viewer", "markdownviewer"}, {"MarkdownReader", "markdownviewer"}, {"Preview HTML", "markdownviewer"}};
    for (const auto& pair : table) {
        if (pair.first.compare(name, Qt::CaseInsensitive) == 0) return pair.second;
    }
    return {};
}

QList<CatalogEntry> parseCatalog(const QByteArray& json) {
    QList<CatalogEntry> entries;
    const QJsonDocument doc = QJsonDocument::fromJson(json);
    for (const QJsonValue& v : doc.object().value("npp-plugins").toArray()) {
        const QJsonObject o = v.toObject();
        CatalogEntry e;
        e.name = o.value("display-name").toString();
        if (e.name.isEmpty()) continue;
        e.version = o.value("version").toString();
        e.description = o.value("description").toString().simplified();
        e.homepage = o.value("homepage").toString();
        e.bundled = bundledFor(e.name);
        entries.push_back(e);
    }
    return entries;
}

QStringList disabledPlugins() { return QSettings("Quill", "Quill").value("disabledPlugins").toStringList(); }

void setPluginEnabled(const QString& file, bool enabled) {
    QSettings settings("Quill", "Quill");
    QStringList list = settings.value("disabledPlugins").toStringList();
    list.removeAll(file);
    if (!enabled) list << file;
    settings.setValue("disabledPlugins", list);
}

QString userPluginDirectory() { return QDir::homePath() + QStringLiteral("/.local/share/quill/plugins"); }

void showDialog(QWidget* parent, const QStringList& loaded) {
    QDialog* dialog = new QDialog(parent);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setWindowTitle(QObject::tr("Plugins Admin"));
    dialog->resize(760, 520);
    QVBoxLayout* root = new QVBoxLayout(dialog);
    QTabWidget* tabs = new QTabWidget(dialog);
    tabs->tabBar()->setAccessibleName(QObject::tr("Plugin lists"));
    root->addWidget(tabs);

    // ----- Instalados
    QWidget* installedPage = new QWidget;
    QVBoxLayout* installedLayout = new QVBoxLayout(installedPage);
    QTableWidget* installed = new QTableWidget(0, 3, installedPage);
    installed->setObjectName("installedPlugins");
    installed->setHorizontalHeaderLabels({QObject::tr("Plugin"), QObject::tr("File"), QObject::tr("State")});
    installed->horizontalHeader()->setStretchLastSection(true);
    installed->setSelectionBehavior(QAbstractItemView::SelectRows);
    installed->setEditTriggers(QAbstractItemView::NoEditTriggers);
    installedLayout->addWidget(installed);
    QHBoxLayout* installedButtons = new QHBoxLayout;
    QPushButton* toggle = new QPushButton(QObject::tr("Enable / Disable"), installedPage);
    QPushButton* remove = new QPushButton(QObject::tr("Remove"), installedPage);
    QPushButton* install = new QPushButton(QObject::tr("Install from file..."), installedPage);
    installedButtons->addWidget(toggle);
    installedButtons->addWidget(remove);
    installedButtons->addWidget(install);
    installedButtons->addStretch();
    installedLayout->addLayout(installedButtons);
    QLabel* note = new QLabel(QObject::tr("Changes take effect the next time Quill starts."), installedPage);
    installedLayout->addWidget(note);
    tabs->addTab(installedPage, QObject::tr("Installed"));

    auto refreshInstalled = [installed, loaded]() {
        installed->setRowCount(0);
        QMap<QString, QString> names;  // arquivo -> nome do plugin
        for (const QString& entry : loaded) {
            const QStringList parts = entry.split('\t');
            if (parts.size() == 2) names[parts[1]] = parts[0];
        }
        QSet<QString> seen;
        const QStringList disabled = disabledPlugins();
        for (const QString& folder : {userPluginDirectory(), QCoreApplication::applicationDirPath() + "/../share/quill/plugins"}) {
            for (const QString& file : QDir(folder).entryList({"*.so"}, QDir::Files, QDir::Name)) {
                if (seen.contains(file)) continue;
                seen.insert(file);
                const int row = installed->rowCount();
                installed->insertRow(row);
                installed->setItem(row, 0, new QTableWidgetItem(names.value(file, file.left(file.size() - 3))));
                installed->setItem(row, 1, new QTableWidgetItem(file));
                installed->item(row, 1)->setData(Qt::UserRole, QDir(folder).absoluteFilePath(file));
                installed->setItem(row, 2, new QTableWidgetItem(disabled.contains(file) ? QObject::tr("Disabled") : QObject::tr("Enabled")));
            }
        }
    };
    refreshInstalled();
    QObject::connect(toggle, &QPushButton::clicked, dialog, [installed, refreshInstalled]() {
        const int row = installed->currentRow();
        if (row < 0) return;
        const QString file = installed->item(row, 1)->text();
        setPluginEnabled(file, disabledPlugins().contains(file));
        refreshInstalled();
    });
    QObject::connect(remove, &QPushButton::clicked, dialog, [dialog, installed, refreshInstalled]() {
        const int row = installed->currentRow();
        if (row < 0) return;
        const QString path = installed->item(row, 1)->data(Qt::UserRole).toString();
        if (!path.startsWith(userPluginDirectory())) {
            QMessageBox::information(dialog, QObject::tr("Plugins Admin"), QObject::tr("Plugins that come with Quill cannot be removed; disable them instead."));
            return;
        }
        if (QMessageBox::question(dialog, QObject::tr("Plugins Admin"), QObject::tr("Remove %1?").arg(path)) == QMessageBox::Yes) {
            QFile::remove(path);
            setPluginEnabled(QFileInfo(path).fileName(), true);
            refreshInstalled();
        }
    });
    QObject::connect(install, &QPushButton::clicked, dialog, [dialog, refreshInstalled]() {
        const QString source = QFileDialog::getOpenFileName(dialog, QObject::tr("Install plugin"), QDir::homePath(), QObject::tr("Plugins (*.so)"));
        if (source.isEmpty()) return;
        QDir().mkpath(userPluginDirectory());
        const QString target = userPluginDirectory() + "/" + QFileInfo(source).fileName();
        QFile::remove(target);
        if (!QFile::copy(source, target)) {
            QMessageBox::warning(dialog, QObject::tr("Plugins Admin"), QObject::tr("Could not copy the plugin to %1.").arg(target));
            return;
        }
        refreshInstalled();
    });

    // ----- Catálogo
    QWidget* availablePage = new QWidget;
    QVBoxLayout* availableLayout = new QVBoxLayout(availablePage);
    QHBoxLayout* top = new QHBoxLayout;
    QLineEdit* filter = new QLineEdit(availablePage);
    filter->setPlaceholderText(QObject::tr("Search"));
    QPushButton* refresh = new QPushButton(QObject::tr("Update the list"), availablePage);
    top->addWidget(filter, 1);
    top->addWidget(refresh);
    availableLayout->addLayout(top);
    QTableWidget* available = new QTableWidget(0, 4, availablePage);
    available->setObjectName("catalogPlugins");
    available->setHorizontalHeaderLabels({QObject::tr("Plugin"), QObject::tr("Version"), QObject::tr("Status"), QObject::tr("Description")});
    available->horizontalHeader()->setStretchLastSection(true);
    available->setSelectionBehavior(QAbstractItemView::SelectRows);
    available->setEditTriggers(QAbstractItemView::NoEditTriggers);
    availableLayout->addWidget(available);
    QLabel* status = new QLabel(availablePage);
    availableLayout->addWidget(status);
    tabs->addTab(availablePage, QObject::tr("Available"));

    auto fill = [available, status, filter](const QByteArray& json) {
        const QList<CatalogEntry> entries = parseCatalog(json);
        available->setRowCount(0);
        const QString needle = filter->text();
        int bundled = 0;
        for (const CatalogEntry& e : entries) {
            if (!needle.isEmpty() && !e.name.contains(needle, Qt::CaseInsensitive) && !e.description.contains(needle, Qt::CaseInsensitive)) continue;
            const int row = available->rowCount();
            available->insertRow(row);
            available->setItem(row, 0, new QTableWidgetItem(e.name));
            available->setItem(row, 1, new QTableWidgetItem(e.version));
            const bool have = !e.bundled.isEmpty();
            bundled += have;
            available->setItem(row, 2, new QTableWidgetItem(have ? QObject::tr("Included in Quill (%1)").arg(e.bundled)
                                                                 : QObject::tr("Windows only (unavailable)")));
            available->setItem(row, 3, new QTableWidgetItem(e.description));
        }
        status->setText(QObject::tr("%1 plugins in the official list, %2 shown; %3 have an equivalent in Quill.")
                            .arg(entries.size()).arg(available->rowCount()).arg(bundled));
    };
    auto loadCached = [fill]() {
        QFile cache(cacheFile());
        if (cache.open(QIODevice::ReadOnly)) fill(cache.readAll());
    };
    loadCached();
    QObject::connect(filter, &QLineEdit::textChanged, dialog, [loadCached](const QString&) { loadCached(); });
    QObject::connect(refresh, &QPushButton::clicked, dialog, [dialog, status, refresh, loadCached]() {
        const QString curl = QStandardPaths::findExecutable("curl");
        if (curl.isEmpty()) {
            status->setText(QObject::tr("The 'curl' program is needed to download the list."));
            return;
        }
        QDir().mkpath(QFileInfo(cacheFile()).absolutePath());
        refresh->setEnabled(false);
        status->setText(QObject::tr("Downloading the list..."));
        QProcess* process = new QProcess(dialog);
        QObject::connect(process, &QProcess::finished, dialog, [process, status, refresh, loadCached](int code, QProcess::ExitStatus) {
            refresh->setEnabled(true);
            if (code != 0) {
                status->setText(QObject::tr("Could not download the list."));
            } else {
                QFile::remove(cacheFile());
                QFile::rename(cacheFile() + ".part", cacheFile());
                loadCached();
            }
            process->deleteLater();
        });
        process->start(curl, {"-sS", "--connect-timeout", "15", "-m", "60", "-o", cacheFile() + ".part", kCatalogUrl});
    });
    dialog->show();
}

}  // namespace PluginsAdmin

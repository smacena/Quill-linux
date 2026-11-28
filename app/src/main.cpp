// Ponto de entrada do Quill para Linux.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include <QApplication>
#include <QListWidget>
#include <QRegularExpression>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QFile>
#include <string>
#include <QSettings>
#include <cctype>
#include <cstdlib>
#include <QTimer>
#include <cstring>

#include "MainWindow.h"
#include "SelfTest.h"
#include "Translations.h"
#include "Accessibility.h"
#include "QuillSdkVersion.h"
#include "SingleInstance.h"
#include "ScintillaEditBase.h"
#include "Scintilla.h"

#include <QDir>
#include <QMenu>
#include <QMenuBar>
#include <filesystem>
#include <functional>
#include <memory>

#include <cstdio>

int main(int argc, char* argv[]) {
    // -v e -options (ou --help): respondem e saem antes de abrir a janela, mesmo sem tela.
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "-v") == 0) {
            std::printf("Quill %s (API de plugins %d)\n", QUILL_SDK_VERSION_STRING, QUILL_SDK_API_VERSION);
            return 0;
        }
        if (std::strcmp(argv[i], "-options") == 0 || std::strcmp(argv[i], "--help") == 0) {
            std::printf(
                "Uso: quill [opções] [arquivos ou pastas]\n"
                "  -nosession            não restaura a sessão\n"
                "  -ro                   abre os arquivos somente leitura\n"
                "  -r                    expande pastas e curingas\n"
                "  -nLINHA -cCOLUNA      posiciona o cursor\n"
                "  -noPlugin             não carrega plugins\n"
                "  -multiInst            nova janela por execução\n"
                "  -alwaysOnTop          janela sempre no topo\n"
                "  -notabbar             esconde a barra de abas\n"
                "  -systemtray           mostra o ícone na bandeja\n"
                "  -fullReadOnly         tudo somente leitura\n"
                "  -fullReadOnlySavingForbidden  proíbe salvar\n"
                "  -monitor              modo de monitoramento\n"
                "  -titleAdd=TEXTO       acrescenta texto ao título\n"
                "  -openSession ARQUIVO  abre uma sessão\n"
                "  -udl=NOME             linguagem definida pelo usuário\n"
                "  -pluginMessage=TEXTO  mensagem para os plugins\n"
                "  -settingsDir PASTA    pasta de configurações (portátil)\n"
                "  -export=functionList -outFilePath=ARQUIVO\n"
                "  -quickPrint           imprime e sai\n"
                "  -qt=TEXTO -qf=ARQUIVO -qSpeed=1..3  digitação automática\n"
                "  -z ARGUMENTO          ignora o argumento seguinte\n"
                "  -loadingTime          mostra o tempo de carregamento\n"
                "  -v                    mostra a versão\n"
                "  -options              mostra esta lista\n");
            return 0;
        }
    }

    // Operações de arquivos pedidas pela linha de comando, sem abrir a janela (o gerenciador de plugins do Notepad++ as usa).
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "-unzipTo") == 0 && i + 2 < argc) {  // -unzipTo ARQUIVO.zip PASTA
            return std::system((std::string("unzip -o -q '") + argv[i + 1] + "' -d '" + argv[i + 2] + "'").c_str()) == 0 ? 0 : 1;
        }
        if (std::strcmp(argv[i], "-moveFolder") == 0 && i + 2 < argc) {  // -moveFolder ORIGEM DESTINO
            std::error_code ec;
            std::filesystem::rename(argv[i + 1], argv[i + 2], ec);
            return ec ? 1 : 0;
        }
        if (std::strcmp(argv[i], "-clean") == 0) {  // apaga as pastas temporárias de plugins
            std::error_code ec;
            const char* home = std::getenv("HOME");
            if (home) std::filesystem::remove_all(std::string(home) + "/.cache/quill/plugins-tmp", ec);
            return 0;
        }
    }
    // Onde ficam as configurações: precisa vir antes do QApplication, que já abre um QSettings.
    const QString exeDir = QFileInfo(QStringLiteral("/proc/self/exe")).canonicalPath();
    // doLocalConf.xml ao lado do executável: modo portátil, com as configurações numa pasta ao lado dele.
    if (QFileInfo::exists(exeDir + QStringLiteral("/doLocalConf.xml"))) {
        qputenv("XDG_CONFIG_HOME", (exeDir + QStringLiteral("/config")).toLocal8Bit());
        qputenv("QUILL_CONFIG_DIR", (exeDir + QStringLiteral("/config/quill")).toLocal8Bit());  // o Qt guarda as configurações aqui
    }

    // Vinculação na nuvem (Preferências): as configurações ficam numa pasta sincronizada, em formato INI.
    {
        QFile link(QDir::homePath() + QStringLiteral("/.config/quill/cloudLink.txt"));
        if (link.open(QIODevice::ReadOnly | QIODevice::Text)) {
            const QString folder = QString::fromUtf8(link.readLine()).trimmed();
            if (!folder.isEmpty() && QDir(folder).exists()) {
                qputenv("XDG_CONFIG_HOME", folder.toLocal8Bit());
                qputenv("QUILL_CONFIG_DIR", (folder + QStringLiteral("/quill")).toLocal8Bit());
            }
        }
    }

    // -settingsDir PASTA: guarda as configurações (modo portátil) na pasta indicada, em formato INI.
    for (int i = 1; i + 1 < argc; ++i) {
        if (std::strcmp(argv[i], "-settingsDir") == 0) {
            qputenv("XDG_CONFIG_HOME", QByteArray(argv[i + 1]));
            qputenv("QUILL_CONFIG_DIR", QByteArray(argv[i + 1]) + "/quill");
        }
    }

    QApplication app(argc, argv);
    QuillAccessibility::install();

    // --selftest: roda o autoteste e sai com o resultado.
    if (argc > 1 && std::strcmp(argv[1], "--selftest") == 0) {
        return runSelfTest();
    }

    // --smoke: abre a janela e fecha logo em seguida (usado pelo teste de fumaça).
    const bool smoke = argc > 1 && std::strcmp(argv[1], "--smoke") == 0;
    {   // Preferências > Geral: fonte dos diálogos e menus (vale ao reiniciar)
        QSettings fontPrefs("Quill", "Quill");
        const QString family = fontPrefs.value("dialogFontName").toString();
        const int size = fontPrefs.value("dialogFontSize", 0).toInt();
        if (!family.isEmpty() || size > 0) {
            QFont font = QApplication::font();
            if (!family.isEmpty()) font.setFamily(family);
            if (size > 0) font.setPointSize(size);
            QApplication::setFont(font);
        }
    }
    installInterfaceLanguage(&app);  // antes da janela: o texto já sai no idioma escolhido

    // Instância única (padrão): os arquivos vão para a janela que já está aberta. -multiInst, o modo multi-instância
    // das Preferências e as configurações portáteis (-settingsDir, doLocalConf.xml) abrem uma janela própria.
    bool portable = QFileInfo::exists(QCoreApplication::applicationDirPath() + QStringLiteral("/doLocalConf.xml"));
    bool multiInstance = QSettings("Quill", "Quill").value("multiInstance", 0).toInt() == 2;
    const bool sessionNewInstance = QSettings("Quill", "Quill").value("sessionNewInstance", true).toBool();
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "-multiInst") == 0) multiInstance = true;
        if (std::strcmp(argv[i], "-settingsDir") == 0) portable = true;
        if (std::strcmp(argv[i], "-openSession") == 0 && sessionNewInstance) multiInstance = true;
        if (std::strcmp(argv[i], "-export=functionList") == 0 || std::strcmp(argv[i], "-quickPrint") == 0) multiInstance = true;
    }
    const bool shareWindow = !smoke && !multiInstance && !portable;
    if (shareWindow) {
        QStringList forwarded;
        for (int i = 1; i < argc; ++i) {
            const QString arg = QString::fromLocal8Bit(argv[i]);
            forwarded << (arg.startsWith('-') || arg.isEmpty() ? arg : QDir::current().absoluteFilePath(arg));
        }
        if (SingleInstance::sendToRunning(SingleInstance::defaultName(), forwarded)) return 0;
    }

    MainWindow window;
    window.show();
    std::unique_ptr<SingleInstance::Listener> listener;
    if (shareWindow) {
        listener = std::make_unique<SingleInstance::Listener>(SingleInstance::defaultName());
        if (listener->listen()) {
            QObject::connect(listener.get(), &SingleInstance::Listener::received, &window, [&window](const QStringList& args) {
                QStringList files;
                bool readOnly = false;
                int line = 0, column = 0;
                for (int i = 0; i < args.size(); ++i) {
                    const QString& a = args[i];
                    if (a == "-z") { ++i; continue; }
                    if (a == "-ro") readOnly = true;
                    else if (a.size() > 2 && a[0] == '-' && a[2].isDigit() && a[1] == 'n') line = a.mid(2).toInt();
                    else if (a.size() > 2 && a[0] == '-' && a[2].isDigit() && a[1] == 'c') column = a.mid(2).toInt();
                    else if (!a.startsWith('-') && !a.isEmpty()) files << a;
                }
                for (int i = files.size() - 1; i >= 0; --i) {
                    if (QFileInfo(files[i]).isDir()) { window.openFolderAsWorkspace(files[i]); files.removeAt(i); }
                }
                window.openFilesFromCommandLine(files, readOnly);
    if (QSettings("Quill", "Quill").value("alwaysNewAtStartup", false).toBool()) window.newDocument();
                if (line > 0) window.gotoLineColumn(line, column);
                window.setWindowState(window.windowState() & ~Qt::WindowMinimized);
                window.raise();
                window.activateWindow();
            });
        }
    }

    // Opções: -nosession (não restaura a sessão) e -ro (arquivos seguintes somente leitura).
    bool noSession = false;
    bool readOnly = false;
    QStringList files;
    bool recursive = false;
    bool exportFunctions = false;
    bool quickPrint = false;
    std::string userLanguage;
    std::string pluginMessage;
    std::string quoteName;  // -qn=NOME: abre um documento com a citação pelo nome
    QString outFile;
    QString ghostText;
    QString ghostFile;
    int ghostSpeed = 2;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "-r") recursive = true;
        if (arg == "-quickPrint") quickPrint = true;
        if (arg == "-export=functionList") exportFunctions = true;
        if (arg.rfind("-outFilePath=", 0) == 0) outFile = QString::fromLocal8Bit(argv[i] + 13);
        if (arg.rfind("-udl=", 0) == 0) userLanguage = arg.substr(5);
        if (arg.rfind("-pluginMessage=", 0) == 0) pluginMessage = arg.substr(15);
        if (arg.rfind("-qn=", 0) == 0) quoteName = arg.substr(4);
        if (arg.rfind("-qt=", 0) == 0) ghostText = QString::fromLocal8Bit(argv[i] + 4);
        if (arg.rfind("-qf=", 0) == 0) ghostFile = QString::fromLocal8Bit(argv[i] + 4);
        if (arg.rfind("-qSpeed=", 0) == 0) ghostSpeed = std::atoi(argv[i] + 8);
    }
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "-z") == 0) {
            ++i;  // -z: o argumento seguinte não é arquivo nem opção
        } else if (std::strcmp(argv[i], "-nosession") == 0) {
            noSession = true;
        } else if (std::strcmp(argv[i], "-ro") == 0) {
            readOnly = true;
        } else if (argv[i][0] != '-') {
            files << QString::fromLocal8Bit(argv[i]);
        }
    }
    window.setSessionEnabled(!noSession);
    bool noPlugins = false;
    for (int i = 1; i < argc; ++i) if (std::strcmp(argv[i], "-noPlugin") == 0) noPlugins = true;
    window.setPluginsEnabled(!noPlugins);
    window.startPlugins();
    if (!pluginMessage.empty()) window.notifyCommandLineMessage(pluginMessage);
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "-v") == 0) {
            std::printf("Quill %s (API de plugins %d)\n", QUILL_SDK_VERSION_STRING, QUILL_SDK_API_VERSION);
            return 0;
        }
        if (std::strcmp(argv[i], "-alwaysOnTop") == 0) window.setAlwaysOnTop(true);
        if (std::strcmp(argv[i], "-notabbar") == 0) window.setTabBarHidden(true);
        if (std::strcmp(argv[i], "-systemtray") == 0) window.setTrayVisible(true);
        if (std::strcmp(argv[i], "-fullReadOnly") == 0) window.setFullReadOnly(true);
        if (std::strncmp(argv[i], "-titleAdd=", 10) == 0) window.setTitleSuffix(QString::fromLocal8Bit(argv[i] + 10));
        if (std::strcmp(argv[i], "-monitor") == 0 || std::strcmp(argv[i], "-monitoringMode") == 0) window.setMonitoring(true);
        if (std::strcmp(argv[i], "-fullReadOnlySavingForbidden") == 0) window.setSaveForbidden(true);
        // -multiInst: cada execução já abre a própria janela, então a opção não muda nada.
    }
    if (files.isEmpty() && !noSession) {
        window.restoreLastSession();
    }
    const bool loadingTime = [&]() {
        for (int i = 1; i < argc; ++i) if (std::strcmp(argv[i], "-loadingTime") == 0) return true;
        return false;
    }();
    QElapsedTimer loadTimer;
    loadTimer.start();
    if (recursive) files = MainWindow::expandRecursive(files);  // -r: pastas e curingas viram arquivos
    // Pastas na linha de comando viram o espaço de trabalho (navegador de arquivos).
    for (int i = files.size() - 1; i >= 0; --i) {
        if (QFileInfo(files[i]).isDir()) {
            window.openFolderAsWorkspace(files[i]);
            files.removeAt(i);
        }
    }
    for (int i = 1; i + 1 < argc; ++i) {
        if (std::strcmp(argv[i], "-openSession") == 0) window.loadSessionFile(QString::fromLocal8Bit(argv[i + 1]));
    }
    window.openFilesFromCommandLine(files, readOnly);
    // -nLINHA e -cCOLUNA (estilo do Notepad++): posiciona o cursor no último arquivo aberto.
    int gotoLine = 0;
    int gotoColumn = 0;
    for (int i = 1; i < argc; ++i) {
        if (argv[i][0] == '-' && std::isdigit(static_cast<unsigned char>(argv[i][2]))) {
            if (argv[i][1] == 'n') gotoLine = std::atoi(argv[i] + 2);
            if (argv[i][1] == 'c') gotoColumn = std::atoi(argv[i] + 2);
        }
    }
    if (gotoLine > 0) window.gotoLineColumn(gotoLine, gotoColumn);
    if (!userLanguage.empty()) window.setCurrentUserLanguage(userLanguage);
    if (exportFunctions) return window.exportFunctionList(outFile) ? 0 : 1;  // -export=functionList: grava e sai
    if (quickPrint) {  // -quickPrint: imprime cada arquivo na impressora padrão e sai
        for (int i = 0; i < window.tabCount(); ++i) {
            window.activateIndex(i);
            window.printQuiet();
        }
        return 0;
    }
    if (!quoteName.empty()) {
        static const std::pair<const char*, const char*> quotes[] = {
            {"Quill", "Quill: um editor de texto e código para Linux, com o comportamento do Notepad++."},
            {"Penna", "Escrever é riscar, apagar, recomeçar. Um bom editor ajuda a não perder o fio."},
            {"Unix", "Faça uma coisa e faça bem feita."},
            {"Linux", "Talk is cheap. Show me the code. (Linus Torvalds)"}};
        QString text = QString::fromLocal8Bit("Citação não encontrada: ") + QString::fromStdString(quoteName);
        for (const auto& q : quotes) if (quoteName == q.first) text = QString::fromUtf8(q.second);
        ScintillaEditBase* quoteDoc = window.newDocument();
        const QByteArray bytes = text.toUtf8();
        quoteDoc->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>(bytes.constData()));
    }
    if (!ghostFile.isEmpty()) {
        QFile file(ghostFile);
        if (file.open(QIODevice::ReadOnly)) ghostText = QString::fromUtf8(file.readAll());
    }
    if (!ghostText.isEmpty()) window.ghostType(ghostText, ghostSpeed);
    if (loadingTime) std::fprintf(stderr, "[quill] carregamento: %lld ms\n", static_cast<long long>(loadTimer.elapsed()));
    if (smoke) {
        QTimer::singleShot(0, &app, &QCoreApplication::quit);
    }
    // QUILL_DUMP_MENUS=1: lista os menus e atalhos (texto da ação) e sai; usado para conferir tabelas de comandos.
    if (std::getenv("QUILL_DUMP_MENUS")) {
        std::function<void(QMenu*, const QString&)> dump = [&](QMenu* menu, const QString& path) {
            for (QAction* a : menu->actions()) {
                if (a->isSeparator()) continue;
                const QString name = path + "/" + QString(a->text()).remove('&');
                if (a->menu()) dump(a->menu(), name);
                else {  // todos os atalhos da ação, não só o primeiro: o Quill mantém o antigo ao lado do do Notepad++
                    QStringList teclas;
                    for (const QKeySequence& seq : a->shortcuts()) teclas << seq.toString();
                    std::printf("%s\t%s\n", name.toUtf8().constData(), teclas.join('\t').toUtf8().constData());
                }
            }
        };
        for (QAction* top : window.menuBar()->actions()) if (top->menu()) dump(top->menu(), QString(top->text()).remove('&'));
        return 0;
    }
    // QUILL_SHOT_DIALOGS=pasta: abre cada janela do programa, grava uma imagem dela e fecha (conferência visual sem tela).
    if (const char* dir = std::getenv("QUILL_SHOT_DIALOGS")) {
        const QString out = QString::fromLocal8Bit(dir);
        QDir().mkpath(out);
        window.resize(1000, 640);
        window.show();
        const QStringList actions = {"Find...", "Replace...", "Find in Files...", "Mark...", "Go To...", "Column Editor...", "Preferences...",
                                     "Style Configurator...", "Shortcut Mapper...", "Define your language...", "Run...", "Summary...", "About Quill",
                                     "Save Currently Recorded Macro...", "Run a Macro Multiple Times...", "Modify Shortcut/Delete Macro...",
                                     "Modify Shortcut/Delete Command...", "Windows...", "Plugins...", "Insert Date Time Customized...", "Docking Manager...",
                                     "Find Characters in Range...", "Set Block Comment..."};
        if (std::getenv("QUILL_SHOT_PREFS")) {
        // Todas as páginas das Preferências.
        QTimer::singleShot(500, &app, [out]() {
            QWidget* dlg = QApplication::activeModalWidget();
            if (!dlg) return;
            QListWidget* list = dlg->findChild<QListWidget*>();
            for (int r = 0; list && r < list->count(); ++r) {
                list->setCurrentRow(r);
                QApplication::processEvents();
                dlg->grab().save(out + QString("/prefs-%1.png").arg(r, 2, 10, QChar('0')));
            }
            dlg->close();
        });
        window.triggerAction("Preferences...");
        return 0;
        }
        int n = 0;
        for (const QString& name : actions) {
            QTimer::singleShot(400, &app, [out, name, &n]() {
                QWidget* w = QApplication::activeModalWidget();
                if (!w) w = QApplication::activeWindow();
                if (w) w->grab().save(out + QString("/%1-%2.png").arg(n, 2, 10, QChar('0')).arg(QString(name).remove(QRegularExpression("[^A-Za-z0-9]"))));
                if (w) w->close();
            });
            const bool found = window.triggerAction(name);
            std::fprintf(stderr, "%s: %s\n", name.toUtf8().constData(), found ? "aberto" : "SEM AÇÃO");
            ++n;
        }
        // Janelas que não são modais (Localizar, Substituir...): fica aberta e todas as visíveis são gravadas.
        for (const QString& name : QStringList{"Find...", "Replace...", "Find in Files...", "Mark..."}) {
            window.triggerAction(name);
            QApplication::processEvents();
            for (QWidget* w : QApplication::topLevelWidgets()) {
                if (w == &window || !w->isVisible()) continue;
                w->grab().save(out + QString("/modeless-%1-%2.png").arg(QString(name).remove(QRegularExpression("[^A-Za-z0-9]"))).arg(QString(w->metaObject()->className())));
            }
        }
        return 0;
    }
    // QUILL_SCREENSHOT=arquivo.png: grava uma imagem da janela e sai (usado para conferir a aparência sem tela).
    if (const char* shot = std::getenv("QUILL_SCREENSHOT")) {
        window.resize(1000, 640);
        QTimer::singleShot(700, &app, [&window, &app, shot]() {
            if (std::getenv("QUILL_SHOT_DEBUG")) std::fprintf(stderr, "linenumber back=%lx default back=%lx\n", (long)window.currentEditor()->send(SCI_STYLEGETBACK, STYLE_LINENUMBER, 0), (long)window.currentEditor()->send(SCI_STYLEGETBACK, STYLE_DEFAULT, 0));
            window.grab().save(QString::fromLocal8Bit(shot));
            app.quit();
        });
    }
    return app.exec();
}

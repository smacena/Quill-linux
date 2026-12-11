// Reorganiza os menus na estrutura do Notepad++ (nomes, submenus e ordem do Notepad_plus.rc).
// A tabela vem de tools/gen_menu_layout.py. Os comandos do Quill sem lugar no original ficam no submenu "More"
// no fim do menu. Os menus Linguagem, Plugins e Janela têm montagem própria e não mudam.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include "MainWindow.h"
#include "Translations.h"
#include "menuCmdID.h"
#include "Languages.h"

#include <cstdlib>
#include <functional>

#include <QAction>
#include <QCoreApplication>
#include <QHash>
#include <QMenu>
#include <QMenuBar>
#include <QSet>

namespace {

struct Row {
    int depth;
    char kind;  // P submenu, I item, S separador
    const char* text;
    const char* quill;
};

const Row kRows[] = {
#include "NppMenuLayout.inc"
};

struct IdmRow {
    int idm;
    const char* quill;
};
const IdmRow kLangIdm[] = {
#include "NppLangIdm.inc"
};
struct KeyRow {
    int idm;
    int key;
};
const KeyRow kDefaultKeys[] = {
#include "NppDefaultShortcuts.inc"
};
const IdmRow kIdm[] = {
#include "NppMenuLayoutCommands.inc"
};

QString plain(const QString& s) { return QString(s).remove('&'); }
// O texto de um widget do menu, em inglês, mesmo com a interface traduzida.
// Nomes em inglês que o layout conhece (menus e comandos do Notepad++): desempatam textos que várias palavras traduzem igual.
const QSet<QString>& knownEnglish() {
    static const QSet<QString> known = [] {
        QSet<QString> k;
        for (const Row& r : kRows) {
            k.insert(QString::fromUtf8(r.text).remove('&'));
            for (const QString& part : QString::fromUtf8(r.quill).split('/')) k.insert(QString(part).remove('&'));
        }
        return k;
    }();
    return known;
}
QString english(const QString& shown) { return interfaceEnglish(shown, knownEnglish()); }

}  // namespace

// Texto original do comando (antes de o menu ganhar o nome do Notepad++), para atalhos e buscas por nome.
QString MainWindow::commandKey(const QAction* action) {
    const QVariant original = action->property("quillText");
    if (original.isValid()) return original.toString();
    const QString english = interfaceEnglish(action->text(), knownEnglish());
    return plain(english) == plain(action->text()) ? action->text() : english;  // sem tradução: o texto como está (com o atalho &)
}

// NPPM_MENUCOMMAND com um IDM_LANG_*: define a linguagem do documento atual. Devolve false se o IDM não é de linguagem.
bool MainWindow::runLanguageIdm(int idm) {
    for (const IdmRow& r : kLangIdm) {
        if (r.idm != idm) continue;
        for (const LanguageDef& def : languageDefs()) {
            if (std::string(def.idm) == r.quill) {
                setLanguage(def.lexer, def.label);
                return true;
            }
        }
    }
    return false;
}

// Número do comando de linguagem a partir do nome em menuCmdID.h, para os testes e para os plugins
// que mandam o nome em vez do número.
int MainWindow::langIdmByName(const std::string& idmName) const {
    for (const IdmRow& r : kLangIdm) {
        if (idmName == r.quill) return r.idm;
    }
    return 0;
}

// rebuildMacroMenu e rebuildRunMenu criam ações novas; o mapa IDM -> ação e os atalhos padrão do Notepad++ daquele menu apontavam para as
// antigas, e depois de salvar uma macro ou um comando do menu Executar os comandos IDM_MACRO_* / IDM_EXECUTE (menu, teclado, plugins)
// deixavam de responder.
void MainWindow::bindPluginsAdminIdm(QAction* admin) {
    if (!idmActions_.isEmpty()) idmActions_.insert(IDM_SETTING_PLUGINADM, admin);
}

void MainWindow::rebindMenuIdms(QMenu* menu, const char* top) {
    if (!menu || idmActions_.isEmpty()) return;
    QHash<QString, QAction*> byName;
    for (QAction* a : menu->actions()) {
        if (!a->isSeparator() && !a->menu()) byName.insert(plain(commandKey(a)), a);
    }
    const QString prefix = QString::fromLatin1(top) + QLatin1Char('/');
    QSet<int> rebound;
    for (const IdmRow& r : kIdm) {
        const QString path = QString::fromUtf8(r.quill);
        if (!path.startsWith(prefix)) continue;
        if (QAction* a = byName.value(path.mid(prefix.size()))) {
            idmActions_.insert(r.idm, a);
            rebound.insert(r.idm);
        }
    }
    for (const KeyRow& r : kDefaultKeys) {
        if (rebound.contains(r.idm)) {
            if (QAction* a = idmActions_.value(r.idm)) a->setShortcut(QKeySequence(r.key));
        }
    }
}

void MainWindow::applyNppMenuLayout() {
    if (std::getenv("QUILL_NO_NPP_LAYOUT")) return;
    static const char* const kSkip[] = {"Language", "Plugins", "Window"};
    auto skipped = [](const QString& title) {
        for (const char* s : kSkip) if (english(title) == QLatin1String(s)) return true;
        return false;
    };

    // 1. Todas as ações folha, por caminho (o mesmo do QUILL_DUMP_MENUS), antes de mexer.
    QHash<QString, QAction*> byPath;
    QHash<QAction*, QString> pathOf;
    std::function<void(QMenu*, const QString&)> collect = [&](QMenu* menu, const QString& path) {
        for (QAction* a : menu->actions()) {
            if (a->isSeparator()) continue;
            const QString name = path + "/" + plain(commandKey(a));
            if (a->menu()) collect(a->menu(), name);
            else if (!byPath.contains(name)) { byPath.insert(name, a); pathOf.insert(a, name); }
        }
    };
    QHash<QString, QMenu*> tops;  // título atual do Quill -> menu
    for (QAction* top : menuBar()->actions()) {
        if (!top->menu()) continue;
        const QString topName = plain(commandKey(top));
        if (skipped(topName)) {
            // Os menus Janela, Plugins e Linguagem não são reorganizados, mas os comandos deles (IDM_WINDOW_*, IDM_SETTING_PLUGINADM, IDM_LANG_USER_DLG...) têm que responder ao NPPM_MENUCOMMAND.
            if (english(topName) == QLatin1String("Window") || english(topName) == QLatin1String("Plugins") || english(topName) == QLatin1String("Language")) {
                std::function<void(QMenu*, const QString&)> coletaJanela = [&](QMenu* menu, const QString& path) {
                    for (QAction* a : menu->actions()) {
                        if (a->isSeparator()) continue;
                        const QString name = path + "/" + plain(commandKey(a));
                        if (a->menu()) { coletaJanela(a->menu(), name); continue; }
                        // Linguagem: só os comandos de linguagem definida pelo usuário; as linguagens em si seguem pelo caminho próprio (runLanguageIdm).
                        if (english(topName) == QLatin1String("Language") && name != QLatin1String("Language/Define your language...") &&
                            name != QLatin1String("Language/Open user defined languages folder") && name != QLatin1String("Language/User Defined Language Collection Site")) continue;
                        if (!byPath.contains(name)) byPath.insert(name, a);
                    }
                };
                coletaJanela(top->menu(), topName);
            }
            continue;
        }
        tops.insert(topName, top->menu());
        collect(top->menu(), topName);
    }

    // Comando do Notepad++ (IDM_) -> ação, para NPPM_MENUCOMMAND.
    idmActions_.clear();
    for (const IdmRow& r : kIdm) {
        if (QAction* a = byPath.value(QString::fromUtf8(r.quill))) idmActions_.insert(r.idm, a);
    }

    // Atalhos padrão do Notepad++. Nos comandos do teclado "de sempre" (recortar, copiar, colar, fechar, trocar de aba,
    // completar) o atalho antigo continua valendo ao lado do novo; nos demais o do Notepad++ substitui o do Quill, e quem
    // usava a mesma tecla fica sem ela.
    {
        static const QSet<int> keepOld = {IDM_EDIT_CUT, IDM_EDIT_COPY, IDM_EDIT_PASTE, IDM_FILE_CLOSE, IDM_VIEW_TAB_NEXT, IDM_VIEW_TAB_PREV, IDM_EDIT_AUTOCOMPLETE};
        QSet<QAction*> assigned;
        QHash<QKeySequence, QAction*> taken;
        for (const KeyRow& r : kDefaultKeys) {
            QAction* a = idmActions_.value(r.idm);
            if (!a) continue;
            const QKeySequence seq(r.key);
            QList<QKeySequence> list;
            list << seq;
            if (keepOld.contains(r.idm)) for (const QKeySequence& old : a->shortcuts()) if (old != seq) list << old;
            a->setShortcuts(list);
            assigned.insert(a);
            taken.insert(seq, a);
        }
        for (auto it = byPath.begin(); it != byPath.end(); ++it) {
            QAction* other = it.value();
            if (assigned.contains(other) || other->shortcuts().isEmpty()) continue;
            QList<QKeySequence> keep;
            for (const QKeySequence& s : other->shortcuts()) if (!taken.contains(s)) keep << s;
            if (keep.size() != other->shortcuts().size()) other->setShortcuts(keep);
        }
    }

    // 2. Menus do Notepad++ e o que no Quill tem outro título.
    auto quillTitle = [](const QString& npp) {
        const QString t = plain(npp);
        if (t == QLatin1String("Encoding")) return QStringLiteral("Format");
        if (t == QLatin1String("?")) return QStringLiteral("Help");
        return t;
    };
    // O QMenu antigo continua vivo (ele é o contexto das conexões das ações; tirar ações dele as desconectaria).
    // Em seu lugar entra um QMenu novo na barra de menus.
    QHash<QMenu*, QList<QAction*>> oldChildren;  // menu novo -> ações do menu antigo
    QHash<QString, QMenu*> newTops;
    QSet<QMenu*> used;
    for (const Row& r : kRows) {
        if (r.depth != 1 || r.kind != 'P') continue;
        const QString title = quillTitle(r.text);
        QMenu* oldTop = tops.value(title);
        if (!oldTop || newTops.contains(title)) continue;
        QAction* oldAction = oldTop->menuAction();
        QMenu* top = new QMenu(QCoreApplication::translate("NppMenu", r.text), menuBar());
        menuBar()->insertMenu(oldAction, top);
        menuBar()->removeAction(oldAction);
        newTops.insert(title, top);
        used.insert(top);
        if (title == QStringLiteral("\u25BC")) connect(top, &QMenu::aboutToShow, this, [this, top]() { fillDropList(top); });
        oldChildren.insert(top, oldTop->actions());
    }

    // 3. Monta a estrutura do Notepad++.
    QSet<QAction*> placed;
    QList<QMenu*> stack;
    QList<QMenu*> built;
    QAction* recentAction = nullptr;
    if (QMenu* file = newTops.value(QStringLiteral("File"))) {
        for (QAction* a : oldChildren.value(file)) if (a->menu() && english(a->text()) == QLatin1String("Recent Files")) recentAction = a;
    }
    for (const Row& r : kRows) {
        if (r.depth == 1) {
            stack.clear();
            QMenu* top = newTops.value(quillTitle(r.text));
            if (!top) continue;
            stack << top;
            continue;
        }
        if (stack.isEmpty()) continue;
        while (stack.size() > r.depth - 1) stack.removeLast();
        if (stack.isEmpty()) continue;
        QMenu* parent = stack.last();
        if (r.kind == 'P') {
            QMenu* sub = new QMenu(QCoreApplication::translate("NppMenu", r.text), parent);
            parent->addMenu(sub);
            built << sub;
            stack << sub;
        } else if (r.kind == 'S') {
            parent->addSeparator();
        } else {
            QAction* a = byPath.value(QString::fromUtf8(r.quill));
            if (!a) continue;
            if (recentAction && QString::fromUtf8(r.text).remove('&') == QLatin1String("Exit")) {
                parent->addAction(recentAction);
                placed.insert(recentAction);
                parent->addSeparator();
            }
            if (!a->property("quillText").isValid()) a->setProperty("quillText", commandKey(a));
            a->setText(QCoreApplication::translate("NppMenu", r.text));
            parent->addAction(a);
            placed.insert(a);
        }
    }

    // 4. O que o Quill tem a mais: submenus inteiros sem uso voltam como estão; folhas soltas vão para "More".
    for (QMenu* top : used) {
        QMenu* more = nullptr;
        // No menu Arquivo o "Sair" fica por último, como no original: os extras entram antes dele.
        QAction* before = (!top->actions().isEmpty() && QString(top->actions().last()->text()).remove('&') == QCoreApplication::translate("NppMenu", "E&xit").remove('&'))
                              ? top->actions().last() : nullptr;
        auto makeMore = [&]() {
            if (before) {
                top->insertSeparator(before);
                more = new QMenu(tr("More"), top);
                top->insertMenu(before, more);
            } else {
                top->addSeparator();
                more = top->addMenu(tr("More"));
            }
        };
        std::function<void(QAction*, const QString&)> leftovers = [&](QAction* a, const QString& group) {
            if (a->isSeparator()) return;
            if (a->menu()) {
                for (QAction* child : a->menu()->actions()) leftovers(child, english(a->text()));
                return;
            }
            if (placed.contains(a)) return;
            if (!more) makeMore();
            QMenu* into = more;
            if (!group.isEmpty()) {
                for (QAction* e : more->actions()) if (e->menu() && e->text() == group) into = e->menu();
                if (into == more) into = more->addMenu(group);
            }
            into->addAction(a);
        };
        for (QAction* child : oldChildren.value(top)) {
            if (placed.contains(child)) continue;
            if (child->menu()) {
                bool anyPlaced = false;
                std::function<void(QMenu*)> scan = [&](QMenu* m) {
                    for (QAction* x : m->actions()) {
                        if (x->menu()) scan(x->menu());
                        else if (placed.contains(x)) anyPlaced = true;
                    }
                };
                scan(child->menu());
                if (!anyPlaced) {  // o submenu inteiro é do Quill: volta como estava
                    if (!more) makeMore();
                    more->addAction(child);
                    continue;
                }
            }
            leftovers(child, QString());
        }
    }

    // 5. Sem submenus vazios nem separadores sobrando.
    std::function<void(QMenu*)> tidy = [&](QMenu* menu) {
        for (QAction* a : menu->actions()) if (a->menu()) tidy(a->menu());
        for (QAction* a : menu->actions()) {
            if (a->menu() && a->menu()->actions().isEmpty()) menu->removeAction(a);
        }
        QList<QAction*> acts = menu->actions();
        bool previousSeparator = true;
        for (QAction* a : acts) {
            if (a->isSeparator()) {
                if (previousSeparator) menu->removeAction(a);
                previousSeparator = true;
            } else {
                previousSeparator = false;
            }
        }
        acts = menu->actions();
        if (!acts.isEmpty() && acts.last()->isSeparator()) menu->removeAction(acts.last());
    };
    for (QMenu* top : used) tidy(top);
    orderMenuBar();
}

// Ordem da barra de menus do Notepad++. Menus de plugins (outros nomes) ficam entre Executar e Plugins.
void MainWindow::orderMenuBar() {
    static const char* const kOrder[] = {"File", "Edit", "Search", "View", "Encoding", "Language", "Settings", "Tools", "Macro", "Run", "Plugins", "Window", "?"};
    QList<QAction*> all = menuBar()->actions();
    QList<QAction*> ordered;
    for (const char* name : kOrder) {
        for (QAction* a : all) if (english(a->text()) == QLatin1String(name) && !ordered.contains(a)) ordered << a;
    }
    QList<QAction*> others, right;
    for (QAction* a : all) if (!ordered.contains(a)) (isMenuBarShortcut(a) ? right : others) << a;
    // Plugins fora da lista entram antes de Plugins.
    int pluginsAt = -1;
    for (int i = 0; i < ordered.size(); ++i) if (english(ordered[i]->text()) == QLatin1String("Plugins")) pluginsAt = i;
    for (QAction* a : others) ordered.insert(pluginsAt < 0 ? ordered.size() : pluginsAt, a);
    ordered << right;  // ＋ ▼ ✕ por último, como no Notepad_plus.rc
    for (QAction* a : ordered) menuBar()->removeAction(a);
    for (QAction* a : ordered) menuBar()->addAction(a);
}

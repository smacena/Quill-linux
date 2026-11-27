// Idioma da interface: português (Brasil) por dicionário, sobre o inglês do código.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QList>
#include <QPair>
#include <QSet>
#include <QStringList>
#include <QString>

class QCoreApplication;
class QMenu;
class QMenuBar;
class QTranslator;

// Tradutor com o dicionário inglês -> português. Texto sem tradução continua em inglês.
QTranslator* createPortugueseTranslator();

// Instala o tradutor conforme a preferência "uiLanguage" (pt_BR, en ou automático pelo sistema).
void installInterfaceLanguage(QCoreApplication* app);

// Texto de menu mostrado -> o original em inglês (o próprio texto se não foi traduzido).
QStringList interfaceEnglishCandidates(const QString& shown);
// Entre os candidatos, o que está em 'known' (nomes que o programa conhece); sem nenhum, o primeiro.
QString interfaceEnglish(const QString& shown, const QSet<QString>& known = {});

// Idiomas do Notepad++ (nativeLang/*.xml): pasta, lista (nome do arquivo, nome do idioma) e tradutor de um deles.
QString nativeLangDirectory();
QList<QPair<QString, QString>> nativeLanguages();
QTranslator* createNativeLangTranslator(const QString& fileStem);

// Menu da barra de menus com o título traduzido e o original em inglês guardado (propriedade "quillText"), para o layout dos menus.
QMenu* addTopMenu(QMenuBar* bar, const char* english);

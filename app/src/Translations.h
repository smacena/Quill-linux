// Idioma da interface: português (Brasil) por dicionário, sobre o inglês do código.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

class QCoreApplication;
class QTranslator;

// Tradutor com o dicionário inglês -> português. Texto sem tradução continua em inglês.
QTranslator* createPortugueseTranslator();

// Instala o tradutor conforme a preferência "uiLanguage" (pt_BR, en ou automático pelo sistema).
void installInterfaceLanguage(QCoreApplication* app);

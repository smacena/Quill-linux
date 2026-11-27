// Configurador de estilos: edita cores e fontes dos estilos de cada linguagem e os globais de um tema.
// O tema editado é gravado na pasta de temas do usuário, sem mexer no arquivo original.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <functional>
#include <string>

class QWidget;

namespace StyleConfigurator {

struct StyleValues {
    std::string foreground;  // "RRGGBB"; vazio: não muda
    std::string background;
    int fontStyle = 0;       // 1 negrito, 2 itálico, 4 sublinhado (como o Notepad++)
    std::string fontName;
    std::string fontSize;
};

// Pasta dos temas do usuário.
std::string userThemeFolder();

// Troca os valores de um estilo (styleID) da linguagem `lexer` ("" para os estilos globais, por nome em `widgetName`)
// e grava o tema na pasta do usuário. Devolve o caminho gravado; falso se o estilo não existe.
bool saveEditedStyle(const std::string& sourceTheme, const std::string& lexer, int styleId, const std::string& widgetName,
                     const StyleValues& values, std::string& savedPath);

// Janela do configurador. `applied` recebe o caminho do tema gravado, para o editor aplicá-lo.
void showDialog(QWidget* parent, const std::string& currentTheme, const std::function<void(const std::string&)>& applied);

}  // namespace StyleConfigurator

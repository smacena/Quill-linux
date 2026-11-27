// Acessibilidade (AT-SPI): o editor Scintilla se apresenta aos leitores de tela como campo de texto editável.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

namespace QuillAccessibility {

// Registra a fábrica de interfaces acessíveis (chamar uma vez, antes de criar janelas).
void install();

}  // namespace QuillAccessibility

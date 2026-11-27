// Acessibilidade (AT-SPI): o editor Scintilla se apresenta aos leitores de tela como campo de texto editável.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

class ScintillaEditBase;
namespace Scintilla { struct NotificationData; }

namespace QuillAccessibility {

// Registra a fábrica de interfaces acessíveis (chamar uma vez, antes de criar janelas).
void install();

// Avisa o leitor de tela do que mudou no editor: texto inserido ou removido, cursor e seleção. Sem leitor ativo, não faz nada.
void notify(ScintillaEditBase* editor, const Scintilla::NotificationData* n);

}  // namespace QuillAccessibility

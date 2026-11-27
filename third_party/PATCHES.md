# Alterações locais em third_party/

Scintilla 569 e Lexilla 555 são cópias do Notepad++ (`scintilla/` e `lexilla/`).
Mudanças feitas aqui, para o build em Linux:

- `scintilla/include/Sci_Position.h`: adicionado `#include <stdint.h>` (intptr_t).
- `lexilla/lexers/LexUser.cxx`: removido `#include <windows.h>` (o arquivo não usa API do Windows).
- Scintilla Qt usa `QTextCodec`, que no Qt 6 fica em `Qt6::Core5Compat`. Ligado no CMake, sem alteração no código.
- Wrapper `ScintillaEdit` (gerado por `WidgetGen.py`) não é usado: ele referencia `SCI_FINDTEXT` e `Sci_TextToFind`, que a 569 não tem mais. O app usa `ScintillaEditBase` direto, com `send()`.
- `scintilla/qt/ScintillaEdit/ScintillaDocument.cpp`: fora do build, pelo mesmo motivo.

- `scintilla/src/BoostRegExSearch.cxx`, `UTF8DocumentIterator.{cxx,h}`, `AnsiDocumentIterator.h`: cópia de `boostregex/` do Notepad++ (motor de expressões regulares Boost.Regex, ligado com `SCI_OWNREGEX`).

Todo o resto é cópia sem alteração.

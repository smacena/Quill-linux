# Avisos de terceiros

Este projeto é distribuído sob a GNU GPL v3 (arquivo `LICENSE`).

## Notepad++

Os arquivos abaixo são cópias ou adaptações de cabeçalhos do Notepad++, que é GPL-3.0:

- `sdk/include/menuCmdID.h`
- `sdk/include/Notepad_plus_msgs.h` (adaptado: `<windows.h>` trocado por `QuillPlatform.h`)
- `sdk/include/PluginInterface.h` (adaptado: exportações sem `__declspec`)

Copyright do Notepad++ conforme o cabeçalho: `Copyright (C)2025 Don HO`.

## Scintilla

- `sdk/include/Scintilla.h` e `sdk/include/Sci_Position.h`
- Licença: `sdk/licenses/Scintilla-License.txt`

## Outros arquivos do Notepad++ incluídos (GPL-3.0, Don HO e colaboradores)

- `app/nativeLang/*.xml`: arquivos de idioma (tradução da interface).
- `app/langs/langs.model.xml`, `app/themes/*.xml`, `app/functionList/*.xml`, `app/apis/*.xml`: listas de palavras, temas, regras da lista de funções e listas de autocompletar.
- `app/icons/`: ícones da barra de ferramentas (Fluent regular e cheio, claro e escuro, e o conjunto padrão), convertidos de `.ico`/`.bmp` para PNG por `tools/make_toolbar_icons.py`.
- `app/tests/filesForTesting/`: arquivos de teste de `installer/filesForTesting`.
- `app/src/NppDefaultShortcuts.inc`, `NppMenuLayout.inc`, `NppMenuLayoutCommands.inc`: tabelas geradas a partir de `Parameters.cpp` e `Notepad_plus.rc`.
- Adaptações de código: o motor de busca por expressões regulares (`BoostRegExSearch`) e o algoritmo da lista de funções (`functionParser`).

## Markdown-plus-plus (MIT, Edditoria)

- `app/udl/markdown._preinstalled.udl.xml`: linguagem definida pelo usuário "Markdown (preinstalled)". Veja o cabeçalho do arquivo.
- `app/udl/markdown._preinstalled_DM.udl.xml`: a mesma linguagem, para o modo escuro.

## Componentes ligados ao programa

Qt 6 (LGPL-3.0), Scintilla e Lexilla (licença HistoryPermissionNotice), Boost.Regex (Boost Software License), pugixml (MIT), uchardet (MPL-1.1/GPL/LGPL).

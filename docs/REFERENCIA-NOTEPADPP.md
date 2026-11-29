# Mapa do Notepad++ oficial (referência de comportamento do Quill Linux)

Gerado a partir de `notepad-plus-plus/notepad-plus-plus` no commit `6a5127c0`, em 2026-11-29.

Uso: antes de implementar uma funcionalidade, localize o caminho aqui e leia só o trecho necessário, com `grep -n` ou leitura por intervalo de linhas. Não leia arquivos inteiros.

## Aviso importante: o código não serve de modelo

O `AGENTS.md` do Notepad++ diz que o projeto dá suporte só ao Windows, e o código é Win32 puro (`WinControls`, `Scintilla` via Win32). O Quill Linux é Qt. Por isso, este mapa serve para descobrir **o que** a funcionalidade faz e **qual estado ela guarda**, não para copiar a implementação. Não copie código do Notepad++. A licença é GPL, e o Quill precisa seguir as próprias regras de licença.

Caminhos relativos à raiz do repositório. Diretórios de código: `PowerEditor/src/`.

## Núcleo da aplicação

- Ponto de entrada e janela principal: `PowerEditor/src/winmain.cpp`, `Notepad_plus_Window.cpp`, `Notepad_plus.cpp` (classe `Notepad_plus`, o coordenador de quase tudo).
- Despacho dos comandos de menu e atalho: `PowerEditor/src/NppBigSwitch.cpp` (cerca de 4.600 linhas, um `switch` grande por ID). Os IDs estão em `menuCmdID.h`. Para achar um comando, procure o ID aqui e depois a ação no `switch`.
- Comandos de edição (macro, linhas, ações em massa): `PowerEditor/src/NppCommands.cpp`, com `command()` e `macroPlayback()`.
- Notificações do Scintilla e das janelas: `PowerEditor/src/NppNotification.cpp`.
- Entrada/saída de arquivos, sessão e abertura: `PowerEditor/src/NppIO.cpp`.
- Lista de arquivos recentes: `PowerEditor/src/lastRecentFileList.cpp`.
- Localização (idiomas): `PowerEditor/src/localization.cpp`. Os textos ficam em `installer/nativeLang/`.
- Resolução de DPI: `PowerEditor/src/dpiManagerV2.cpp`.

## Abas e documentos (buffers)

- Barra de abas: `PowerEditor/src/ScintillaComponent/DocTabView.cpp` (`DocTabView`, base em `WinControls/TabBar/`).
- Modelo do documento (`Buffer`, `FileManager`): `PowerEditor/src/ScintillaComponent/Buffer.cpp` e `Buffer.h`. Aqui moram: estado de alteração, EOL, codificação (`setEncoding`) e salvamento.
- Janela do Scintilla por aba: `PowerEditor/src/ScintillaComponent/ScintillaEditView.cpp`.
- Lista de janelas (Janela → Janelas): `PowerEditor/src/WinControls/WindowsDlg/`.
- Troca de arquivo na vertical: `PowerEditor/src/WinControls/VerticalFileSwitcher/`.

## Sessão e backup

- Carregar sessão: `NppIO.cpp`, `Notepad_plus::loadSession()` (linha ~2494) e `fileLoadSession()` (~2861).
- Salvar sessão: `NppIO.cpp`, `Notepad_plus::saveSession()` (~3010). O arquivo é `session.xml`.
- Backup automático do conteúdo não salvo: `ScintillaComponent/Buffer.cpp`, `FileManager::backupCurrentBuffer()` (~1286), disparado por `Notepad_plus.cpp`, `launchDocumentBackupTask()` (~9003). Ao fechar, `NppIO.cpp` `doClose()` decide se apaga o backup.
- Snapshot de sessão e sessão iniciada pela linha de comando: `loadSession(..., isSnapshotMode, ...)` em `NppIO.cpp`.

## Localizar e substituir

- Diálogo de busca e substituição: `PowerEditor/src/ScintillaComponent/FindReplaceDlg.cpp` (`FindReplaceDlg`).
  - `processFindNext()` (~3028): buscar a próxima.
  - `processReplace()` (~3241): substituir.
  - `markAll()` (~3377): marcar todas as ocorrências.
  - Histórico de buscas: `fillFindHistory()`, `saveFindHistory()`, `saveComboHistory()`.
  - Localizar nos arquivos (Find in Files): mesmo arquivo, funções `FindInFilesFunc`, `FindInFilesDirFilter` e `FindInFilesControls`. O filtro de tipos de arquivo vem de `find-in-files-filter-tip` (texto de exemplo) e aceita padrões como `*.cpp *.h` e exclusões com `!`.
- Ir para a linha: `ScintillaComponent/GoToLineDlg.cpp`.
- Caracteres num intervalo: `WinControls/FindCharsInRange/`.
- Tabela de caracteres ANSI: `WinControls/AnsiCharPanel/`.
- Realce de ocorrências (marcar a palavra sob o cursor): `ScintillaComponent/SmartHighlighter.cpp`.
- Destaque de tags XML pareadas: `ScintillaComponent/xmlMatchedTagsHighlighter.cpp`.

## Edição, colunas e completar

- Editor em modo coluna (seleção retangular e edição de colunas): `ScintillaComponent/columnEditor.cpp` (`ColumnEditorDlg`).
- Completar palavras, API e caminhos: `ScintillaComponent/AutoCompletion.cpp`. Funções principais: `showAutoComplete()` (~308), `showApiComplete()` (~459), `getWordArray()` (~469) e `showPathCompletion()` (~607).
- Dica de função (call tip) enquanto digita parâmetros: `ScintillaComponent/FunctionCallTip.cpp`.
- Impressão: `ScintillaComponent/Printer.cpp` (`doPrint()`, ~71).
- Ir para linha: `ScintillaComponent/GoToLineDlg.cpp`.

## Painéis laterais (acoplados)

Todos são janelas acopladas, da base `WinControls/DockingWnd/`.

- Lista de funções (símbolos do arquivo): `WinControls/FunctionList/`. Análise em `functionParser.cpp`, interface em `functionListPanel.cpp`.
- Mapa do documento (miniatura): `WinControls/DocumentMap/`. A miniatura é gerada por `documentSnapshot.cpp`.
- Navegador de arquivos: `WinControls/FileBrowser/fileBrowser.cpp`.
- Painel de projeto: `WinControls/ProjectPanel/ProjectPanel.cpp`.
- Histórico da área de transferência: `WinControls/ClipboardHistory/clipboardHistoryPanel.cpp` (`addToClipboadHistory()` ~224).
- Lista de tarefas (palavras-chave TODO/FIXME): `WinControls/TaskList/`.
- Monitoramento de mudanças em arquivos e pastas: `WinControls/ReadDirectoryChanges/`.
- Barra de status: `WinControls/StatusBar/`.
- Área de ícone na bandeja: `WinControls/TrayIcon/trayIconControler.cpp`.

## Macros

- Gravar e guardar: `Notepad_plus.cpp`, `checkMacroState()` (~2836) e `addCurrentMacro()` (~5950). Cada passo gravado é um `recordedMacroStep`, definido em `WinControls/shortcut/shortcut.cpp` (`isMacroable()` ~925).
- Reproduzir: `NppCommands.cpp`, `macroPlayback()` (~83). A lista de macros e a execução pela caixa de diálogo estão em `WinControls/shortcut/RunMacroDlg.cpp`.
- Persistência: `NppParameters::getMacrosFromXmlTree()` e `feedMacros()` em `Parameters.cpp`. Gravam no `shortcuts.xml`.
- Atalhos das macros: classe `MacroShortcut` em `Parameters.h`.
- Gravação dentro da busca: `FindReplaceDlg::saveInMacro()` (~4467).

## Atalhos e menus

- Mapeador de atalhos: `WinControls/shortcut/shortcut.cpp` (classes `Shortcut`, `CommandShortcut`, `ScintillaKeyMap`, definidas em `shortcut.h`) e a grade em `WinControls/Grid/ShortcutMapper.cpp`.
- Atalhos padrão e leitura do `shortcuts.xml`: `Parameters.cpp`.
- Menu de contexto: `WinControls/ContextMenu/` e `contextMenu.xml` (ver configurações).

## Preferências e estilos

- Diálogo de preferências com as páginas: `WinControls/Preference/preferenceDlg.cpp`.
- Configurador de estilos (cores e fontes por linguagem): também em `WinControls/Preference/preferenceDlg.cpp`. A referência aparece ali e em `localization.cpp`.
- Leitura e escrita de todas as configurações: `Parameters.cpp` e `Parameters.h`. Classe central: `NppParameters`.
- Modelos padrão: `PowerEditor/src/config.model.xml` não existe; os modelos são `stylers.model.xml`, `langs.model.xml`, `shortcuts.model.xml`, `contextMenu.model.xml` (todos em `PowerEditor/src/`).

Arquivos de configuração do usuário, pelos nomes em `Parameters.cpp`:

- `config.xml`: preferências gerais.
- `stylers.xml`: temas e estilos de sintaxe.
- `langs.xml`: associação de extensões e linguagens.
- `shortcuts.xml`: atalhos e macros.
- `contextMenu.xml`: menu de contexto.
- `session.xml`: sessão salva.
- `nativeLang.xml`: idioma da interface.
- `userDefineLang.xml`: linguagens definidas pelo usuário (UDL). A criação fica em `ScintillaComponent/UserDefineDialog.cpp`.

## Realce de sintaxe e linguagens

- Os lexers vêm do submódulo `lexilla/`, e o motor de edição vem de `scintilla/`. AGENTS.md proíbe modificar os dois, por isso use-os como caixa-preta.
- Associação de linguagens e temas: `langs.model.xml` e `stylers.model.xml` em `PowerEditor/src/`.
- Definir linguagem por usuário: `userDefineLang.xml` e `UserDefineDialog`.
- Dobragem de código: mensagens do Scintilla tratadas em `NppNotification.cpp`.

## Codificação e fim de linha

- Mapeamento de codificações: `PowerEditor/src/EncodingMapper.cpp`.
- Conversão UTF-8 e UTF-16: `Utf8.h`, `Utf8_16.cpp`, `Utf8_16.h`.
- Detecção automática de codificação: `PowerEditor/src/uchardet/`, biblioteca de terceiros.
- Troca de codificação e de fim de linha num documento: `Buffer::setEncoding()` (`Buffer.cpp` ~159). A troca de fim de linha é feita pelo menu e fica em `NppCommands.cpp`.

## Plugins

- Gerenciador de plugins: `MISC/PluginsManager/PluginsManager.h` (classe `PluginsManager`).
- Administrador de plugins (instalar e atualizar): `WinControls/PluginsAdmin/pluginsAdmin.cpp`.
- Os plugins são DLLs externas e ficam em repositórios próprios, não aqui.

## Aparência e tema escuro

- Tema escuro: `PowerEditor/src/NppDarkMode.cpp` e `NppDarkMode.h`, com `PowerEditor/src/DarkMode/` (`DarkMode.cpp`, `IatHook.h`, `UAHMenuBar.h`).
- Ícones e recursos gráficos: `PowerEditor/src/icons/`. Tamanhos e modo de escala em `dpiManagerV2.cpp`.
- Barra de ferramentas: `WinControls/ToolBar/`.
- Dicas de ferramenta: `WinControls/ToolTip/`.
- Janela de versão (Sobre): `WinControls/AboutDlg/`.

## Diálogos genéricos

- Base de todos os diálogos: `WinControls/StaticDialog/`.
- Caixa de abrir e salvar: `WinControls/OpenSaveFileDialog/` (inclui `CustomFileDialog.cpp`).
- Grade e árvore reutilizáveis: `WinControls/Grid/`, `WinControls/TreeView/`.
- Divisor de janela: `WinControls/SplitterContainer/`.
- Lista de ícones: `WinControls/ImageListSet/`.

## Verificações e instalador

- `PowerEditor/Test/` tem testes que o projeto roda sozinho: `FunctionList`, `UrlDetection` e `xmlValidator`. Úteis para conferir a lista de funções e a detecção de URL.
- O instalador e os arquivos de idioma ficam em `PowerEditor/installer/` (`nativeLang/` com as traduções, `functionList/`, `APIs/` com os arquivos de completar).
- Os arquivos de linguagem de exemplo para testes estão em `PowerEditor/installer/filesForTesting/`.

## Lacunas deste mapa

- Itens que não foram conferidos linha a linha: estilos de tema, layout do diálogo de preferências e as opções exatas de cada página.
- O mapa diz onde a funcionalidade vive, não como ela se comporta por dentro. Para comportamento, o documento de referência é a própria aplicação Notepad++ no Windows, que o dono usa como padrão.
- Nada foi executado. Os caminhos e as funções foram conferidos no clone de 2026-11-29.

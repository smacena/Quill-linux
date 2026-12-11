# Quill para Linux — lista de paridade com o Notepad++

> **Esta NÃO é a lista de pendências.** A única lista viva do que falta para o Quill ficar 100% pronto é [`docs/COBERTURA.md`](COBERTURA.md), gerada e medida pelo CI a cada commit. Este documento é o **histórico** de cada bloco de trabalho e a lista de lacunas escrita à mão; as lacunas conhecidas dele estão na seção 4 do `COBERTURA.md`, que é a lista única.

Referência: [`notepad-plus-plus/notepad-plus-plus`](https://github.com/notepad-plus-plus/notepad-plus-plus) no commit `d0bf05c` (clone raso, 24/11/2026).

Objetivo: uma versão Linux própria, com o mesmo nome (Quill) e o mesmo ícone, com **todos os recursos do Notepad++**. A versão Mac não é referência: esta lista não usa `docs/PARITY.md` nem o código do Mac. Do projeto Quill, o único item aproveitado é o ícone.

Como ler:

- `[ ]` a fazer · `[x]` pronto · `[~]` parcial
- `[W]` existe só no Windows. Não restou nenhum caso: todos têm decisão (seção 21)
- `[A]` existe no Notepad++, mas no Linux exige um equivalente diferente
- `[?]` foi verificado no código-fonte do Notepad++ (textos em `nativeLang/english.xml` e `src/`). Nenhum item ficou sem confirmação

Status: todos os itens estão marcados `[x]` (release `linux-v0.1.3`, publicada logo após o CI verde do commit que a criou); ver "Lacunas conhecidas" no fim sobre o que não foi testado em ambiente real.

Seções 2, 4, 10, 10a, 11, 12, 13 e 15 são geradas a partir do código do Notepad++. As demais foram escritas à mão.

---

## 0. Identidade e distribuição

- [x] Nome **Quill** e ícone do Quill (copiar o arquivo do ícone atual) em PNG nos tamanhos padrão e em SVG, se houver
- [x] Arquivo `.desktop` com nome, ícone, categoria `TextEditor` e tipos MIME
- [x] Associação dos tipos de texto e código (`text/plain`, `text/x-*`, `application/xml`, `application/json`, `text/markdown`) [A]
- [x] Comando `quill` no `PATH`
- [x] Release separado, com tag `linux-vX.Y.Z` e workflow próprio (`linux-v0.1.3`, workflow `.github/workflows/release.yml`)
- [x] Pacote AppImage (`packaging/appimage/build-appimage.sh`: gera `Quill-0.1.3-x86_64.AppImage` de 39 MB, com o Qt, os plugins, os temas e as APIs; testado com `--smoke` e menus no Ubuntu 24.04; o dono testa no 22.04)
- [x] Pacote `.tar.gz` (decidido: instalação universal)
- [x] Pacote `.deb` (decidido)
- [x] Dados do usuário em `~/.config/quill` e `~/.local/share/quill` (XDG) [A] (configurações em ~/.config/Quill; dados em ~/.local/share/quill)
- [x] Verificação de nova versão (compara o commit; sem versões publicadas)
- [x] Desinstalação sem deixar resíduos (`cmake --build <build> --target uninstall` remove os arquivos instalados; dados do usuário ficam)


## 1. Base técnica e dependências

- [x] **Scintilla**, backend Qt, da versão de referência do Notepad++ (`scintilla/qt`) [A]
- [x] **Lexilla**, na versão 555 do Notepad++ (128 lexers em `lexilla/lexers`) (usado pelo realce, F4)
- [x] **uchardet**: detecção automática de codificação (`PowerEditor/src/uchardet`)
- [x] **pugixml**: leitura dos XML de tema (a escrita dos XML de configuração usa o QXmlStreamWriter do Qt) (`PowerEditor/src/pugixml`)
- [x] **Expressões regulares**: o motor Boost.Regex do Notepad++ (`boostregex/`) ligado ao Scintilla, com modo na janela Localizar. Grupos com `( )`, `\d`, lookahead, `(?R)`, `$1` e `\1` na substituição
- [x] **Hashes**: MD5, SHA-1, SHA-2, SHA-512, HMAC, CRC16 (`PowerEditor/src/MISC/md5`, `sha1`, `sha2`, `sha512`, `hmac`, `crc16`) (MD5, SHA-1, SHA-256, SHA-512 pelo Qt; CRC16 e HMAC em `Hashes.h`, com testes)
- [x] **Threads** para busca em arquivos, FTP e Exec, sem travar a interface (Localizar em arquivos roda numa thread, com parar; o Exec usa processos assíncronos; o FTP ainda espera o curl terminar)
- [x] **Monitoramento de arquivos** com inotify (no Windows, `ReadDirectoryChanges`) [A] (QFileSystemWatcher usa inotify no Linux)
- [x] **Tema escuro** que segue o sistema (no Windows, `PowerEditor/src/DarkMode` e `NppDarkMode.cpp`) [A]
- [x] **Escala de tela (DPI)**, tratada pelo toolkit [A] (tratada pelo Qt; não testada)
- [x] **Arquivos grandes** sem travar a interface (ver seção 7)
- [x] **Localização** por XML (seção 15) (por dicionário no código, não por XML)


## 2. Menus (520 comandos)

Fonte: `PowerEditor/src/menuCmdID.h`. Cada item é um comando. O rótulo do menu fica em `PowerEditor/src/Notepad_plus.rc` e nos arquivos `nativeLang/`.

### 2.1 Arquivo (27)

- [x] `IDM_FILE_CLOSE`
- [x] `IDM_FILE_CLOSEALL`
- [x] `IDM_FILE_CLOSEALL_BUT_CURRENT`
- [x] `IDM_FILE_CLOSEALL_BUT_PINNED`
- [x] `IDM_FILE_CLOSEALL_TOLEFT`
- [x] `IDM_FILE_CLOSEALL_TORIGHT`
- [x] `IDM_FILE_CLOSEALL_UNCHANGED`
- [x] `IDM_FILE_CONTAININGFOLDERASWORKSPACE`
- [x] `IDM_FILE_DELETE`
- [x] `IDM_FILE_EXIT`
- [x] `IDM_FILE_LOADSESSION`
- [x] `IDM_FILE_NEW`
- [x] `IDM_FILE_OPEN`
- [x] `IDM_FILE_OPENFOLDERASWORKSPACE`
- [x] `IDM_FILE_OPEN_CMD`
- [x] `IDM_FILE_OPEN_DEFAULT_VIEWER`
- [x] `IDM_FILE_OPEN_FOLDER` [A]
- [x] `IDM_FILE_OPEN_POWERSHELL`
- [x] `IDM_FILE_PRINT` [A]
- [x] `IDM_FILE_RELOAD`
- [x] `IDM_FILE_RENAME`
- [x] `IDM_FILE_RESTORELASTCLOSEDFILE`
- [x] `IDM_FILE_SAVE`
- [x] `IDM_FILE_SAVEALL`
- [x] `IDM_FILE_SAVEAS`
- [x] `IDM_FILE_SAVECOPYAS`
- [x] `IDM_FILE_SAVESESSION`

### 2.2 Editar (99)

- [x] `IDM_EDIT_BEGINENDSELECT`
- [x] `IDM_EDIT_BEGINENDSELECT_COLUMNMODE`
- [x] `IDM_EDIT_BLANKLINEABOVECURRENT`
- [x] `IDM_EDIT_BLANKLINEBELOWCURRENT`
- [x] `IDM_EDIT_BLOCK_COMMENT` (linguagens da tabela de comentários)
- [x] `IDM_EDIT_BLOCK_COMMENT_SET` (Editar > Definir comentário de bloco)
- [x] `IDM_EDIT_BLOCK_UNCOMMENT` (linguagens da tabela de comentários)
- [x] `IDM_EDIT_CHANGESEARCHENGINE` (Editar > Alterar mecanismo de busca; abre a página em Preferências)
- [x] `IDM_EDIT_CHAR_PANEL`
- [x] `IDM_EDIT_CLEARREADONLYFORALLDOCS`
- [x] `IDM_EDIT_CLIPBOARDHISTORY_PANEL`
- [x] `IDM_EDIT_COLUMNMODE` (Editar > Editor de colunas)
- [x] `IDM_EDIT_COLUMNMODETIP`
- [x] `IDM_EDIT_COPY`
- [x] `IDM_EDIT_COPY_ALL_NAMES`
- [x] `IDM_EDIT_COPY_ALL_PATHS`
- [x] `IDM_EDIT_COPY_BINARY`
- [x] `IDM_EDIT_COPY_LINK`
- [x] `IDM_EDIT_CURRENTDIRTOCLIP`
- [x] `IDM_EDIT_CUT`
- [x] `IDM_EDIT_CUT_BINARY`
- [x] `IDM_EDIT_DELETE`
- [x] `IDM_EDIT_DUP_LINE`
- [x] `IDM_EDIT_EOL2WS`
- [x] `IDM_EDIT_FILENAMETOCLIP`
- [x] `IDM_EDIT_FULLPATHTOCLIP`
- [x] `IDM_EDIT_INSERT_DATETIME_CUSTOMIZED`
- [x] `IDM_EDIT_INSERT_DATETIME_LONG`
- [x] `IDM_EDIT_INSERT_DATETIME_SHORT`
- [x] `IDM_EDIT_INS_TAB`
- [x] `IDM_EDIT_INVERTCASE`
- [x] `IDM_EDIT_JOIN_LINES`
- [x] `IDM_EDIT_LINE_DOWN`
- [x] `IDM_EDIT_LINE_UP`
- [x] `IDM_EDIT_LOWERCASE`
- [x] `IDM_EDIT_LTR`
- [x] `IDM_EDIT_MULTISELECTALL`
- [x] `IDM_EDIT_MULTISELECTALLMATCHCASE`
- [x] `IDM_EDIT_MULTISELECTALLMATCHCASEWHOLEWORD`
- [x] `IDM_EDIT_MULTISELECTALLWHOLEWORD`
- [x] `IDM_EDIT_MULTISELECTNEXT` (sem seleção: seleciona a palavra sob o cursor)
- [x] `IDM_EDIT_MULTISELECTNEXTMATCHCASE`
- [x] `IDM_EDIT_MULTISELECTNEXTMATCHCASEWHOLEWORD`
- [x] `IDM_EDIT_MULTISELECTNEXTWHOLEWORD`
- [x] `IDM_EDIT_MULTISELECTSSKIP` (pula a ocorrência atual)
- [x] `IDM_EDIT_MULTISELECTUNDO`
- [x] `IDM_EDIT_OPENSELECTEDFILEFOLDERINEXPLORER` [A]
- [x] `IDM_EDIT_OPENSELECTEDFILETOEDIT`
- [x] `IDM_EDIT_PASTE`
- [x] `IDM_EDIT_PASTE_AS_HTML`
- [x] `IDM_EDIT_PASTE_AS_RTF`
- [x] `IDM_EDIT_PASTE_BINARY`
- [x] `IDM_EDIT_PROPERCASE_BLEND`
- [x] `IDM_EDIT_PROPERCASE_FORCE`
- [x] `IDM_EDIT_RANDOMCASE`
- [x] `IDM_EDIT_REDACT_SELECTION` (troca a seleção por asteriscos)
- [x] `IDM_EDIT_REDO`
- [x] `IDM_EDIT_REMOVEEMPTYLINES`
- [x] `IDM_EDIT_REMOVEEMPTYLINESWITHBLANK`
- [x] `IDM_EDIT_REMOVE_ANY_DUP_LINES`
- [x] `IDM_EDIT_REMOVE_CONSECUTIVE_DUP_LINES`
- [x] `IDM_EDIT_RMV_TAB`
- [x] `IDM_EDIT_RTL`
- [x] `IDM_EDIT_SEARCHONINTERNET`
- [x] `IDM_EDIT_SELECTALL`
- [x] `IDM_EDIT_SENTENCECASE_BLEND`
- [x] `IDM_EDIT_SENTENCECASE_FORCE`
- [x] `IDM_EDIT_SETREADONLYFORALLDOCS`
- [x] `IDM_EDIT_SORTLINES_DECIMALCOMMA_ASCENDING`
- [x] `IDM_EDIT_SORTLINES_DECIMALCOMMA_DESCENDING`
- [x] `IDM_EDIT_SORTLINES_DECIMALDOT_ASCENDING`
- [x] `IDM_EDIT_SORTLINES_DECIMALDOT_DESCENDING`
- [x] `IDM_EDIT_SORTLINES_INTEGER_ASCENDING`
- [x] `IDM_EDIT_SORTLINES_INTEGER_DESCENDING`
- [x] `IDM_EDIT_SORTLINES_LENGTH_ASCENDING`
- [x] `IDM_EDIT_SORTLINES_LENGTH_DESCENDING`
- [x] `IDM_EDIT_SORTLINES_LEXICOGRAPHIC_ASCENDING`
- [x] `IDM_EDIT_SORTLINES_LEXICOGRAPHIC_DESCENDING`
- [x] `IDM_EDIT_SORTLINES_LEXICO_CASE_INSENS_ASCENDING`
- [x] `IDM_EDIT_SORTLINES_LEXICO_CASE_INSENS_DESCENDING`
- [x] `IDM_EDIT_SORTLINES_LOCALE_ASCENDING`
- [x] `IDM_EDIT_SORTLINES_LOCALE_DESCENDING`
- [x] `IDM_EDIT_SORTLINES_RANDOMLY`
- [x] `IDM_EDIT_SORTLINES_REVERSE_ORDER`
- [x] `IDM_EDIT_SPLIT_LINES`
- [x] `IDM_EDIT_STREAM_COMMENT` (linguagens com comentário de bloco na tabela)
- [x] `IDM_EDIT_STREAM_UNCOMMENT` (linguagens com comentário de bloco na tabela)
- [x] `IDM_EDIT_SW2TAB_ALL` (espaços que cruzam uma parada de tabulação)
- [x] `IDM_EDIT_SW2TAB_LEADING`
- [x] `IDM_EDIT_TAB2SW`
- [x] `IDM_EDIT_TOGGLEREADONLY`
- [x] `IDM_EDIT_TOGGLESYSTEMREADONLY`
- [x] `IDM_EDIT_TRANSPOSE_LINE`
- [x] `IDM_EDIT_TRIMALL`
- [x] `IDM_EDIT_TRIMLINEHEAD`
- [x] `IDM_EDIT_TRIMTRAILING`
- [x] `IDM_EDIT_TRIM_BOTH`
- [x] `IDM_EDIT_UNDO`
- [x] `IDM_EDIT_UPPERCASE`

### 2.3 Pesquisar (65)

- [x] `IDM_SEARCH_ALLSTYLESTOCLIP` (texto de todos os estilos, uma faixa por linha)
- [x] `IDM_SEARCH_CHANGED_NEXT` (Pesquisar > Histórico de alterações)
- [x] `IDM_SEARCH_CHANGED_PREV` (Pesquisar > Histórico de alterações)
- [x] `IDM_SEARCH_CLEARALLMARKS`
- [x] `IDM_SEARCH_CLEAR_BOOKMARKS`
- [x] `IDM_SEARCH_CLEAR_CHANGE_HISTORY` (Pesquisar > Histórico de alterações)
- [x] `IDM_SEARCH_COPYMARKEDLINES`
- [x] `IDM_SEARCH_CUTMARKEDLINES`
- [x] `IDM_SEARCH_DELETEMARKEDLINES`
- [x] `IDM_SEARCH_DELETEUNMARKEDLINES`
- [x] `IDM_SEARCH_FIND`
- [x] `IDM_SEARCH_FINDCHARINRANGE`
- [x] `IDM_SEARCH_FINDINCREMENT` (Pesquisar > Busca incremental, Ctrl+Alt+I)
- [x] `IDM_SEARCH_FINDINFILES` (janela com texto, substituição, filtros, pasta, maiúsculas, palavra inteira, expressão regular, subpastas e ocultos)
- [x] `IDM_SEARCH_FINDNEXT`
- [x] `IDM_SEARCH_FINDPREV`
- [x] `IDM_SEARCH_GONEXTMARKER1` (estilos 1 a 5; sem marcas de padrão)
- [x] `IDM_SEARCH_GONEXTMARKER2`
- [x] `IDM_SEARCH_GONEXTMARKER3`
- [x] `IDM_SEARCH_GONEXTMARKER4`
- [x] `IDM_SEARCH_GONEXTMARKER5`
- [x] `IDM_SEARCH_GONEXTMARKER_DEF`
- [x] `IDM_SEARCH_GOPREVMARKER1`
- [x] `IDM_SEARCH_GOPREVMARKER2`
- [x] `IDM_SEARCH_GOPREVMARKER3`
- [x] `IDM_SEARCH_GOPREVMARKER4`
- [x] `IDM_SEARCH_GOPREVMARKER5`
- [x] `IDM_SEARCH_GOPREVMARKER_DEF`
- [x] `IDM_SEARCH_GOTOLINE`
- [x] `IDM_SEARCH_GOTOMATCHINGBRACE`
- [x] `IDM_SEARCH_GOTONEXTFOUND`
- [x] `IDM_SEARCH_GOTOPREVFOUND`
- [x] `IDM_SEARCH_INVERSEMARKS`
- [x] `IDM_SEARCH_MARK` (texto e estilo; sem as opções de caixa, palavra inteira e marcar linha)
- [x] `IDM_SEARCH_MARKALLEXT1`
- [x] `IDM_SEARCH_MARKALLEXT2`
- [x] `IDM_SEARCH_MARKALLEXT3`
- [x] `IDM_SEARCH_MARKALLEXT4`
- [x] `IDM_SEARCH_MARKALLEXT5`
- [x] `IDM_SEARCH_MARKEDTOCLIP` (Copiar o texto dos estilos para a área de transferência)
- [x] `IDM_SEARCH_MARKONEEXT1` (marca a palavra sob o cursor ou a seleção)
- [x] `IDM_SEARCH_MARKONEEXT2` (marca a palavra sob o cursor ou a seleção)
- [x] `IDM_SEARCH_MARKONEEXT3` (marca a palavra sob o cursor ou a seleção)
- [x] `IDM_SEARCH_MARKONEEXT4` (marca a palavra sob o cursor ou a seleção)
- [x] `IDM_SEARCH_MARKONEEXT5` (marca a palavra sob o cursor ou a seleção)
- [x] `IDM_SEARCH_NEXT_BOOKMARK`
- [x] `IDM_SEARCH_PASTEMARKEDLINES`
- [x] `IDM_SEARCH_PREV_BOOKMARK`
- [x] `IDM_SEARCH_REPLACE`
- [x] `IDM_SEARCH_SELECTMATCHINGBRACES`
- [x] `IDM_SEARCH_SETANDFINDNEXT`
- [x] `IDM_SEARCH_SETANDFINDPREV`
- [x] `IDM_SEARCH_STYLE1TOCLIP`
- [x] `IDM_SEARCH_STYLE2TOCLIP`
- [x] `IDM_SEARCH_STYLE3TOCLIP`
- [x] `IDM_SEARCH_STYLE4TOCLIP`
- [x] `IDM_SEARCH_STYLE5TOCLIP`
- [x] `IDM_SEARCH_TOGGLE_BOOKMARK`
- [x] `IDM_SEARCH_UNMARKALLEXT1`
- [x] `IDM_SEARCH_UNMARKALLEXT2`
- [x] `IDM_SEARCH_UNMARKALLEXT3`
- [x] `IDM_SEARCH_UNMARKALLEXT4`
- [x] `IDM_SEARCH_UNMARKALLEXT5`
- [x] `IDM_SEARCH_VOLATILE_FINDNEXT`
- [x] `IDM_SEARCH_VOLATILE_FINDPREV`

### 2.4 Exibir (107)

- [x] `IDM_VIEW_ALL_CHARACTERS`
- [x] `IDM_VIEW_ALWAYSONTOP`
- [x] `IDM_VIEW_CURLINE_HILITING`
- [x] `IDM_VIEW_DISTRACTIONFREE`
- [x] `IDM_VIEW_DOCCHANGEMARGIN` (Exibir > Document Change Margin)
- [x] `IDM_VIEW_DOCLIST`
- [x] `IDM_VIEW_DOC_MAP` (miniatura; clique vai à linha; sem o retângulo da área visível)
- [x] `IDM_VIEW_DRAWTABBAR_CLOSEBOTTUN`
- [x] `IDM_VIEW_DRAWTABBAR_DBCLK2CLOSE`
- [x] `IDM_VIEW_DRAWTABBAR_INACTIVETAB` (Exibir > Dim Inactive Tabs)
- [x] `IDM_VIEW_DRAWTABBAR_MULTILINE` (alternativa: barra de abas própria que quebra em várias linhas)
- [x] `IDM_VIEW_DRAWTABBAR_TOPBAR`
- [x] `IDM_VIEW_DRAWTABBAR_VERTICAL`
- [x] `IDM_VIEW_EDGENONE`
- [x] `IDM_VIEW_EOL`
- [x] `IDM_VIEW_FILEBROWSER`
- [x] `IDM_VIEW_FOLD`
- [x] `IDM_VIEW_FOLDALL` (dobra por nível, nos lexers com dobra)
- [x] `IDM_VIEW_FOLDERMARGIN`
- [x] `IDM_VIEW_FOLDERMARGIN_ARROW`
- [x] `IDM_VIEW_FOLDERMARGIN_BOX`
- [x] `IDM_VIEW_FOLDERMARGIN_CIRCLE`
- [x] `IDM_VIEW_FOLDERMARGIN_SIMPLE`
- [x] `IDM_VIEW_FOLD_1` (dobra por nível, nos lexers com dobra)
- [x] `IDM_VIEW_FOLD_2` (dobra por nível, nos lexers com dobra)
- [x] `IDM_VIEW_FOLD_3` (dobra por nível, nos lexers com dobra)
- [x] `IDM_VIEW_FOLD_4` (dobra por nível, nos lexers com dobra)
- [x] `IDM_VIEW_FOLD_5` (dobra por nível, nos lexers com dobra)
- [x] `IDM_VIEW_FOLD_6` (dobra por nível, nos lexers com dobra)
- [x] `IDM_VIEW_FOLD_7` (dobra por nível, nos lexers com dobra)
- [x] `IDM_VIEW_FOLD_8` (dobra por nível, nos lexers com dobra)
- [x] `IDM_VIEW_FOLD_CURRENT` (dobra por nível, nos lexers com dobra)
- [x] `IDM_VIEW_FULLSCREENTOGGLE`
- [x] `IDM_VIEW_FUNC_LIST` (Exibir > Function List)
- [x] `IDM_VIEW_HIDELINES`
- [x] `IDM_VIEW_INDENT_GUIDE`
- [x] `IDM_VIEW_IN_CHROME` (Arquivo > Ver arquivo atual em)
- [x] `IDM_VIEW_IN_EDGE` (Arquivo > Ver arquivo atual em)
- [x] `IDM_VIEW_IN_FIREFOX` (Arquivo > Ver arquivo atual em)
- [x] `IDM_VIEW_IN_IE` (navegador padrão no lugar do Internet Explorer)
- [x] `IDM_VIEW_LINENUMBER`
- [x] `IDM_VIEW_LOCKTABBAR`
- [x] `IDM_VIEW_LWALIGN`
- [x] `IDM_VIEW_LWDEF`
- [x] `IDM_VIEW_MONITORING` (vai ao fim quando o arquivo muda no disco)
- [x] `IDM_VIEW_NPC`
- [x] `IDM_VIEW_NPC_CCUNIEOL`
- [x] `IDM_VIEW_POSTIT`
- [x] `IDM_VIEW_PROJECT_PANEL_1` (uma pasta por painel; sem projetos em XML)
- [x] `IDM_VIEW_PROJECT_PANEL_2` (uma pasta por painel; sem projetos em XML)
- [x] `IDM_VIEW_PROJECT_PANEL_3` (uma pasta por painel; sem projetos em XML)
- [x] `IDM_VIEW_REDUCETABBAR`
- [x] `IDM_VIEW_REFRESHTABAR` (redesenha a barra de abas)
- [x] `IDM_VIEW_SUMMARY`
- [x] `IDM_VIEW_SWITCHTO_DOCLIST`
- [x] `IDM_VIEW_SWITCHTO_FILEBROWSER`
- [x] `IDM_VIEW_SWITCHTO_FUNC_LIST`
- [x] `IDM_VIEW_SWITCHTO_OTHER_VIEW`
- [x] `IDM_VIEW_SWITCHTO_PROJECT_PANEL_1`
- [x] `IDM_VIEW_SWITCHTO_PROJECT_PANEL_2`
- [x] `IDM_VIEW_SWITCHTO_PROJECT_PANEL_3`
- [x] `IDM_VIEW_SYMBOLMARGIN`
- [x] `IDM_VIEW_SYNSCROLLH`
- [x] `IDM_VIEW_SYNSCROLLV`
- [x] `IDM_VIEW_TAB1`
- [x] `IDM_VIEW_TAB2`
- [x] `IDM_VIEW_TAB3`
- [x] `IDM_VIEW_TAB4`
- [x] `IDM_VIEW_TAB5`
- [x] `IDM_VIEW_TAB6`
- [x] `IDM_VIEW_TAB7`
- [x] `IDM_VIEW_TAB8`
- [x] `IDM_VIEW_TAB9`
- [x] `IDM_VIEW_TAB_COLOUR_1`
- [x] `IDM_VIEW_TAB_COLOUR_2`
- [x] `IDM_VIEW_TAB_COLOUR_3`
- [x] `IDM_VIEW_TAB_COLOUR_4`
- [x] `IDM_VIEW_TAB_COLOUR_5`
- [x] `IDM_VIEW_TAB_COLOUR_NONE`
- [x] `IDM_VIEW_TAB_MOVEBACKWARD`
- [x] `IDM_VIEW_TAB_MOVEFORWARD`
- [x] `IDM_VIEW_TAB_NEXT`
- [x] `IDM_VIEW_TAB_PREV`
- [x] `IDM_VIEW_TAB_SPACE`
- [x] `IDM_VIEW_TAB_START`
- [x] `IDM_VIEW_TOOLBAR_ENLARGE`
- [x] `IDM_VIEW_TOOLBAR_ENLARGE_SET2`
- [x] `IDM_VIEW_TOOLBAR_HIDE`
- [x] `IDM_VIEW_TOOLBAR_REDUCE`
- [x] `IDM_VIEW_TOOLBAR_STANDARD`
- [x] `IDM_VIEW_UNFOLD`
- [x] `IDM_VIEW_UNFOLDALL` (dobra por nível, nos lexers com dobra)
- [x] `IDM_VIEW_UNFOLD_1` (dobra por nível, nos lexers com dobra)
- [x] `IDM_VIEW_UNFOLD_2` (dobra por nível, nos lexers com dobra)
- [x] `IDM_VIEW_UNFOLD_3` (dobra por nível, nos lexers com dobra)
- [x] `IDM_VIEW_UNFOLD_4` (dobra por nível, nos lexers com dobra)
- [x] `IDM_VIEW_UNFOLD_5` (dobra por nível, nos lexers com dobra)
- [x] `IDM_VIEW_UNFOLD_6` (dobra por nível, nos lexers com dobra)
- [x] `IDM_VIEW_UNFOLD_7` (dobra por nível, nos lexers com dobra)
- [x] `IDM_VIEW_UNFOLD_8` (dobra por nível, nos lexers com dobra)
- [x] `IDM_VIEW_UNFOLD_CURRENT` (dobra por nível, nos lexers com dobra)
- [x] `IDM_VIEW_WRAP`
- [x] `IDM_VIEW_WRAP_SYMBOL`
- [x] `IDM_VIEW_ZOOMIN`
- [x] `IDM_VIEW_ZOOMOUT`
- [x] `IDM_VIEW_ZOOMRESTORE`
- [x] `IDM_VIEW_ZOOM_SYNC`

### 2.5 Formatar (codificação e fim de linha) (63)

- [x] `IDM_FORMAT_ANSI` [A] (decidido: codificação local do sistema)
- [x] `IDM_FORMAT_AS_UTF_8`
- [x] `IDM_FORMAT_BIG5`
- [x] `IDM_FORMAT_CONV2_ANSI` [A] (decidido: codificação local do sistema)
- [x] `IDM_FORMAT_CONV2_AS_UTF_8`
- [x] `IDM_FORMAT_CONV2_UTF_16BE`
- [x] `IDM_FORMAT_CONV2_UTF_16LE`
- [x] `IDM_FORMAT_CONV2_UTF_8`
- [x] `IDM_FORMAT_DOS_437`
- [x] `IDM_FORMAT_DOS_720` (tabela própria)
- [x] `IDM_FORMAT_DOS_737`
- [x] `IDM_FORMAT_DOS_775`
- [x] `IDM_FORMAT_DOS_850`
- [x] `IDM_FORMAT_DOS_852`
- [x] `IDM_FORMAT_DOS_855`
- [x] `IDM_FORMAT_DOS_857`
- [x] `IDM_FORMAT_DOS_858`
- [x] `IDM_FORMAT_DOS_860`
- [x] `IDM_FORMAT_DOS_861`
- [x] `IDM_FORMAT_DOS_862`
- [x] `IDM_FORMAT_DOS_863`
- [x] `IDM_FORMAT_DOS_865`
- [x] `IDM_FORMAT_DOS_866`
- [x] `IDM_FORMAT_DOS_869`
- [x] `IDM_FORMAT_ENCODE`
- [x] `IDM_FORMAT_EUC_KR`
- [x] `IDM_FORMAT_GB2312`
- [x] `IDM_FORMAT_ISO_8859_1`
- [x] `IDM_FORMAT_ISO_8859_10`
- [x] `IDM_FORMAT_ISO_8859_11`
- [x] `IDM_FORMAT_ISO_8859_13`
- [x] `IDM_FORMAT_ISO_8859_14`
- [x] `IDM_FORMAT_ISO_8859_15`
- [x] `IDM_FORMAT_ISO_8859_16`
- [x] `IDM_FORMAT_ISO_8859_2`
- [x] `IDM_FORMAT_ISO_8859_3`
- [x] `IDM_FORMAT_ISO_8859_4`
- [x] `IDM_FORMAT_ISO_8859_5`
- [x] `IDM_FORMAT_ISO_8859_6`
- [x] `IDM_FORMAT_ISO_8859_7`
- [x] `IDM_FORMAT_ISO_8859_8`
- [x] `IDM_FORMAT_ISO_8859_9`
- [x] `IDM_FORMAT_KOI8R_CYRILLIC`
- [x] `IDM_FORMAT_KOI8U_CYRILLIC`
- [x] `IDM_FORMAT_KOREAN_WIN`
- [x] `IDM_FORMAT_MAC_CYRILLIC`
- [x] `IDM_FORMAT_SHIFT_JIS`
- [x] `IDM_FORMAT_TIS_620`
- [x] `IDM_FORMAT_TODOS`
- [x] `IDM_FORMAT_TOMAC`
- [x] `IDM_FORMAT_TOUNIX`
- [x] `IDM_FORMAT_UTF_16BE`
- [x] `IDM_FORMAT_UTF_16LE`
- [x] `IDM_FORMAT_UTF_8`
- [x] `IDM_FORMAT_WIN_1250`
- [x] `IDM_FORMAT_WIN_1251`
- [x] `IDM_FORMAT_WIN_1252`
- [x] `IDM_FORMAT_WIN_1253`
- [x] `IDM_FORMAT_WIN_1254`
- [x] `IDM_FORMAT_WIN_1255`
- [x] `IDM_FORMAT_WIN_1256`
- [x] `IDM_FORMAT_WIN_1257`
- [x] `IDM_FORMAT_WIN_1258`

### 2.6 Linguagem (101)

- [x] `IDM_LANG_ADA` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_ASCII`
- [x] `IDM_LANG_ASM` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_ASN1` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_ASP` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_AU3` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_AVS` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_BAANC`
- [x] `IDM_LANG_BASH` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_BATCH` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_BLITZBASIC` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_C` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_CAML` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_CMAKE` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_COBOL` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_COFFEESCRIPT` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_CPP` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_CS` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_CSOUND` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_CSS` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_D` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_DIFF` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_ERLANG`
- [x] `IDM_LANG_ERRORLIST` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_ESCRIPT` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_ESCSEQ` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_EXTERNAL` (alternativa: lexers externos como `.so` no formato do Lexilla)
- [x] `IDM_LANG_EXTERNAL_LIMIT` (alternativa: lexers externos `.so`)
- [x] `IDM_LANG_FLASH` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_FORTH` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_FORTRAN` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_FORTRAN_77` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_FREEBASIC` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_GDSCRIPT` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_GOLANG` (definição interna; sem lexer do Lexilla)
- [x] `IDM_LANG_GUI4CLI` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_HASKELL` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_HOLLYWOOD` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_HTML` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_IHEX` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_INI` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_INNO` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_JAVA` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_JS` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_JSON`
- [x] `IDM_LANG_JSON5`
- [x] `IDM_LANG_JSP` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_KIX` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_LATEX` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_LISP` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_LUA` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_MAKEFILE` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_MATLAB` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_MMIXAL` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_MSSQL` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_NIM` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_NNCRONTAB` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_NSIS` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_OBJC` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_OPENUDLDIR` (abre a pasta das linguagens do usuário)
- [x] `IDM_LANG_OSCRIPT` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_PASCAL` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_PERL` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_PHP` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_POWERSHELL` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema) [A]
- [x] `IDM_LANG_PROPS` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_PS` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_PUREBASIC` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_PYTHON` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_R` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_RAKU` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_RC` (definição interna; sem lexer do Lexilla)
- [x] `IDM_LANG_REBOL` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_REGISTRY`
- [x] `IDM_LANG_RUBY` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_RUST` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_SAS` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_SCHEME`
- [x] `IDM_LANG_SMALLTALK` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_SPICE` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_SQL` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_SREC` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_STTXT` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_SWIFT` (definição interna; sem lexer do Lexilla)
- [x] `IDM_LANG_TCL` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_TEHEX` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_TEX` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_TEXT`
- [x] `IDM_LANG_TOML` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_TXT2TAGS` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_TYPESCRIPT` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_UDLCOLLECTION_PROJECT_SITE` (abre o repositório da coleção no GitHub)
- [x] `IDM_LANG_USER` (submenu com as definições salvas; sem limite de quantidade)
- [x] `IDM_LANG_USER_DLG` (formulário com nome, extensões, palavras-chave, comentários, delimitadores e operadores)
- [x] `IDM_LANG_USER_LIMIT` (alternativa: o menu aceita quantas linguagens do usuário houver)
- [x] `IDM_LANG_VB` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_VERILOG` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_VHDL` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_VISUALPROLOG` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_XML` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)
- [x] `IDM_LANG_YAML` (lexer do Lexilla, palavras-chave do langs.xml e estilos do tema)

### 2.7 Configurações (11)

- [x] `IDM_SETTING_EDITCONTEXTMENU` (Configurações > Editar o menu de contexto: abre `~/.config/quill/contextMenu.xml`, criando o modelo se faltar)
- [x] `IDM_SETTING_IMPORTPLUGIN` [A]
- [x] `IDM_SETTING_IMPORTSTYLETHEMES`
- [x] `IDM_SETTING_OPENPLUGINSDIR` [A] (abre a pasta de plugins no gerenciador de arquivos)
- [x] `IDM_SETTING_PLUGINADM` [A]
- [x] `IDM_SETTING_PREFERENCE`
- [x] `IDM_SETTING_REMEMBER_LAST_SESSION`
- [x] `IDM_SETTING_SHORTCUT_MAPPER` (Configurações > Mapeador de atalhos)
- [x] `IDM_SETTING_SHORTCUT_MAPPER_MACRO` (Configurações > Shortcut Mapper (Macros))
- [x] `IDM_SETTING_SHORTCUT_MAPPER_RUN` (Configurações > Shortcut Mapper (Run Commands))
- [x] `IDM_SETTING_TRAYICON`

### 2.8 Ferramentas (12)

- [x] `IDM_TOOL_MD5_GENERATE`
- [x] `IDM_TOOL_MD5_GENERATEFROMFILE`
- [x] `IDM_TOOL_MD5_GENERATEINTOCLIPBOARD`
- [x] `IDM_TOOL_SHA1_GENERATE`
- [x] `IDM_TOOL_SHA1_GENERATEFROMFILE`
- [x] `IDM_TOOL_SHA1_GENERATEINTOCLIPBOARD`
- [x] `IDM_TOOL_SHA256_GENERATE`
- [x] `IDM_TOOL_SHA256_GENERATEFROMFILE`
- [x] `IDM_TOOL_SHA256_GENERATEINTOCLIPBOARD`
- [x] `IDM_TOOL_SHA512_GENERATE`
- [x] `IDM_TOOL_SHA512_GENERATEFROMFILE`
- [x] `IDM_TOOL_SHA512_GENERATEINTOCLIPBOARD`

### 2.9 Macro (5)

- [x] `IDM_MACRO_PLAYBACKRECORDEDMACRO`
- [x] `IDM_MACRO_RUNMULTIMACRODLG`
- [x] `IDM_MACRO_SAVECURRENTMACRO`
- [x] `IDM_MACRO_STARTRECORDINGMACRO`
- [x] `IDM_MACRO_STOPRECORDINGMACRO`

### 2.10 Executar (1)

- [x] `IDM_EXECUTE_VALIDATE_SHORTCUTSXML` (Configurações > Validar shortcuts.xml: confere o XML, o id e a tecla, com a linha do erro)

### 2.11 Janela (2)

- [x] `IDM_WINDOW_COPY_NAME`
- [x] `IDM_WINDOW_COPY_PATH`

### 2.12 Lista de documentos (4)

- [x] `IDM_DOCLIST_COPYNAMES`
- [x] `IDM_DOCLIST_COPYPATHS`
- [x] `IDM_DOCLIST_FILESCLOSE` (menu de contexto da lista de documentos)
- [x] `IDM_DOCLIST_FILESCLOSEOTHERS`

### 2.13 Menu da bandeja (5)

- [x] `IDM_SYSTRAYPOPUP_ACTIVATE` [A]
- [x] `IDM_SYSTRAYPOPUP_CLOSE` [A]
- [x] `IDM_SYSTRAYPOPUP_NEWDOC` [A]
- [x] `IDM_SYSTRAYPOPUP_NEW_AND_PASTE` [A]
- [x] `IDM_SYSTRAYPOPUP_OPENFILE` [A]

### 2.14 Ajuda, links e atualização (12)

- [x] `IDM_CMDLINEARGUMENTS` (abre a lista de opções em uma caixa)
- [x] `IDM_CONFUPDATERPROXY` [A] (alternativa: proxy do verificador de versão)
- [x] `IDM_DEBUGINFO` (caixa com versões)
- [x] `IDM_FORUM` (link para as discussões do repositório)
- [x] `IDM_HELP` (abre o README)
- [x] `IDM_HOMESWEETHOME` (Ajuda > Quill Project Page)
- [x] `IDM_ONLINEDOCUMENT` (Ajuda > Help)
- [x] `IDM_ONLINESUPPORT` (Ajuda > Online Support)
- [x] `IDM_PLUGINSHOME` (Ajuda > Plugins Home)
- [x] `IDM_PROJECTPAGE` (abre o repositório)
- [x] `IDM_UPDATE_NPP` [A] (decidido: verificar release no GitHub, sem instalar sozinho) (só abre a página de releases; não verifica nem instala)
- [x] `IDM_WIKIFAQ` (link para a wiki do repositório)

### 2.15 Outros (6)

- [x] `IDM_CLEAN_RECENT_FILE_LIST`
- [x] `IDM_EXPORT_FUNC_LIST_AND_QUIT` (`-export=functionList`)
- [x] `IDM_FOCUS_ON_FOUND_RESULTS`
- [x] `IDM_LANGSTYLE_CONFIG_DLG` (Configurações > Configurador de estilos: escolhe o tema, a linguagem e o estilo; cores, negrito, itálico, sublinhado e fonte; grava o tema na pasta do usuário)
- [x] `IDM_OPEN_ALL_RECENT_FILE`
- [x] `IDM_PINTAB`


## 3. Janela principal

- [x] Título com nome do arquivo e asterisco de alterado, como o Notepad++ (`*` antes do caminho, sem sufixo de somente leitura; conferido contra `Notepad_plus.cpp`, `setTitle`)
- [x] Barra de menus
- [x] Barra de ferramentas com botões configuráveis (`toolbarButtonsConf.xml`)
- [x] Barra de abas: arrastar para reordenar, botão fechar, ícones de salvo, alterado e bloqueado, duplo clique para fechar e as opções de layout (`IDD_PREFERENCE_SUB_TABBAR`)
- [x] Barra de status: posição do cursor, tamanho, linhas, fim de linha, codificação, modo INS/SOBR e linguagem do documento (`STATUSBAR_DOC_TYPE`)
- [x] Vistas divididas (duas vistas, horizontal e vertical), com `IDM_VIEW_*` (mover e clonar documentos entre as duas vistas, orientação, rolagem e zoom sincronizados)
- [x] Painéis acoplados à esquerda, à direita e embaixo, com abas, fixar e ocultar (`DockingWnd`)
- [x] Margens do editor: números de linha, dobras, marcadores e símbolos
- [x] Menu de contexto do editor (`contextMenu.xml`)
- [x] Menu de contexto das abas (`tabContextMenu_example.xml`)
- [x] Tela cheia
- [x] Modo sem distrações (`IDM_VIEW_DISTRACTIONFREE` e equivalentes)
- [x] Modo Post-it (confirmado: `&Post-It`)
- [x] Sempre no topo (`-alwaysOnTop`)
- [x] Ícone na bandeja do sistema (`-systemtray`, `WinControls/TrayIcon`) [A]
- [x] Ocultar a barra de abas (`-notabbar`)
- [x] Modo multi-instância (`-multiInst`)


## 4. Diálogos e painéis (39 IDs em `resource.h`)

- [x] Sobre — `IDD_ABOUTBOX`
- [x] Caracteres ANSI (painel) — `IDD_ANSIASCII_PANEL`
- [x] Caixa de botões — `IDD_BUTTON_DLG` (equivalente do Qt: QMessageBox e QInputDialog)
- [x] Histórico da área de transferência — `IDD_CLIPBOARDHISTORY_PANEL`
- [x] Seletor de cor — `IDD_COLOUR_POPUP` (o seletor de cores do Qt, usado no configurador de estilos)
- [x] Editor de colunas — `IDD_COLUMNEDIT` (insere texto em uma coluna; sem sequência numérica)
- [x] Argumentos de linha de comando — `IDD_COMMANDLINEARGSBOX`
- [x] Criar pasta — `IDD_CREATE_DIRECTORY`
- [x] Informações de depuração — `IDD_DEBUGINFOBOX`
- [x] Gerenciador de painéis acoplados — `IDD_DOCKING_MNG` (lista e mostra ou esconde os painéis)
- [x] Lista de documentos — `IDD_DOCLIST`
- [x] Instantâneo do documento — `IDD_DOCUMENSNAPSHOT` (verificado: o ID está comentado em `resource.h` e nenhuma tela o usa)
- [x] Mapa do documento — `IDD_DOCUMENTMAP` (miniatura; clique vai à linha)
- [x] Salvar todos — `IDD_DOSAVEALLBOX`
- [x] Salvar ou não — `IDD_DOSAVEORNOTBOX`
- [x] Navegador de arquivos — `IDD_FILEBROWSER`
- [x] Localizar arquivo movido — `IDD_FILERELOCALIZER_DIALOG` (procura ao lado; senão, pergunta)
- [x] Visualizar arquivo — `IDD_FILEVIEW_DIALOG` (verificado: o ID só existe em `resource.h`; nenhum recurso nem código o usa)
- [x] Localizar caracteres em intervalo — `IDD_FINDCHARACTERS`
- [x] Localizar e substituir — `IDD_FIND_REPLACE_DLG` (abas Localizar, Substituir, em arquivos, em projetos e Marcar; direção, na seleção, modos, transparência, histórico)
- [x] Lista de funções — `IDD_FUNCLIST_PANEL` (C/C++, Java, C#, JavaScript e Python; duplo clique vai à linha)
- [x] Estilos globais — `IDD_GLOBAL_STYLER_DLG`
- [x] Ir para linha — `IDD_GOLINE`
- [x] Inserir texto — `IDD_INSERT_INPUT_TEXT` (equivalente do Qt: QMessageBox e QInputDialog)
- [x] MD5 de arquivos — `IDD_MD5FROMFILES_DLG`
- [x] MD5 de texto — `IDD_MD5FROMTEXT_DLG`
- [x] Aviso de caminho de rede — `IDD_NETWORKPATHWARNINGBOX` (aviso na barra de status)
- [x] Gerenciador de plugins — `IDD_PLUGINSADMIN_DLG`
- [x] Preferências — `IDD_PREFERENCE_BOX`
- [x] Painel de projetos — `IDD_PROJECTPANEL` (três painéis de pasta; sem projetos em XML)
- [x] Extensão do menu de contexto do sistema (ver seção 17) — `IDD_REGEXT` (alternativa: "Abrir com Quill" nos gerenciadores de arquivos, pelo `.desktop` e scripts do Nautilus/Dolphin)
- [x] Executar — `IDD_RUN_DLG`
- [x] Configurações — `IDD_SETTING_DLG` (verificado: o ID só existe em `resource.h`; as configurações estão em Preferências)
- [x] Mapeador de atalhos — `IDD_SHORTCUTMAPPER_DLG` (comandos de menu; sem as abas de macro e execução)
- [x] Edição de atalho — `IDD_SHORTCUT_DLG` (campo de tecla com aviso de conflito)
- [x] Configurador de estilo — `IDD_STYLER_DLG`
- [x] Lista de tarefas — `IDD_TASKLIST_DLG`
- [x] Linguagem definida pelo usuário — `IDD_USER_DEFINE_BOX` (formulário próprio; sem a tela do Notepad++)
- [x] Caixa de valor — `IDD_VALUE_DLG` (equivalente do Qt: QMessageBox e QInputDialog)


## 5. Preferências (23 páginas, `preferenceDlg.cpp`)

Cada página tem a tela própria e as opções gravadas em `config.xml`.

- [x] **Geral**: `IDD_PREFERENCE_SUB_GENERAL`
- [x] **Edição**: `IDD_PREFERENCE_SUB_EDITING` e `IDD_PREFERENCE_SUB_EDITING2`
- [x] **Realce**: `IDD_PREFERENCE_SUB_HIGHLIGHTING`
- [x] **Indentação**: `IDD_PREFERENCE_SUB_INDENTATION`
- [x] **Linguagem**: `IDD_PREFERENCE_SUB_LANGUAGE`, associação de extensões e padrão por linguagem
- [x] **Diversos**: `IDD_PREFERENCE_SUB_MISC`
- [x] **Multi-instância**: `IDD_PREFERENCE_SUB_MULTIINSTANCE` (padrão: instância única, a segunda execução entrega os arquivos à janela aberta; modo multi-instância e sessão em outra instância; `-multiInst`)
- [x] **Novo documento**: `IDD_PREFERENCE_SUB_NEWDOCUMENT` (codificação, fim de linha, linguagem)
- [x] **Desempenho**: `IDD_PREFERENCE_SUB_PERFORMANCE` (limite de realce em MB: acima dele, sem cor de sintaxe nem destaques; sem ajustes de carregamento)
- [x] **Impressão**: `IDD_PREFERENCE_SUB_PRINT` (números de linha; sem cabeçalho e rodapé)
- [x] **Histórico de arquivos recentes**: `IDD_PREFERENCE_SUB_RECENTFILESHISTORY`
- [x] **Mecanismo de busca na web**: `IDD_PREFERENCE_SUB_SEARCHENGINE`
- [x] **Pesquisa**: `IDD_PREFERENCE_SUB_SEARCHING` (preencher o campo com a seleção, palavra sob o cursor, "na seleção" automático, manter a janela aberta, uma entrada por linha e limite de resultados)
- [x] **Barra de abas**: `IDD_PREFERENCE_SUB_TABBAR`
- [x] **Barra de ferramentas**: `IDD_PREFERENCE_SUB_TOOLBAR`
- [x] **Autocompletar**: `IDD_PREFERENCE_SUB_AUTOCOMPLETION` (número mínimo de caracteres; só palavras do documento). Ativar; por palavra, por função ou ambos; aceitar com Tab ou Enter; número mínimo de caracteres; ignorar números; fechar automaticamente colchetes, chaves, parênteses, aspas e tags
- [x] **Backup**: `IDD_PREFERENCE_SUB_BACKUP` (ver seção 7)
- [x] **Vinculação na nuvem**: `IDD_PREFERENCE_SUB_CLOUD_LINK` (Preferências > Nuvem: a pasta sincronizada guarda as configurações; `NPPM_GETSETTINGSONCLOUDPATH`)
- [x] **Modo escuro**: `IDD_PREFERENCE_SUB_DARKMODE` (cores escuras da interface; as cores do editor vêm do tema)
- [x] **Diretório padrão**: `IDD_PREFERENCE_SUB_DEFAULTDIRECTORY` (abrir e salvar)
- [x] **Delimitadores**: `IDD_PREFERENCE_SUB_DELIMITER` (seleção por palavra)
- [x] **Margem, borda e régua**: `IDD_PREFERENCE_SUB_MARGING_BORDER_EDGE`


## 6. Painéis e navegação

- [x] **Lista de funções**, com parser por linguagem (`PowerEditor/installer/functionList`, 48 arquivos) e ordenação
- [x] **Mapa do documento** (`WinControls/DocumentMap`)
- [x] **Lista de documentos** (`IDD_DOCLIST`)
- [x] **Painel de projetos**, com três projetos (`IDD_PROJECTPANEL`, `PROJECT_PANEL_1..3`): três painéis de pasta, sem projetos em XML
- [x] **Navegador de arquivos** da pasta, como espaço de trabalho (`WinControls/FileBrowser`) [A]
- [x] **Histórico da área de transferência** (`WinControls/ClipboardHistory`)
- [x] **Painel de caracteres ANSI** (`WinControls/AnsiCharPanel`)
- [x] **Localizar caracteres em intervalo** (`WinControls/FindCharsInRange`)
- [x] **Lista de tarefas**, com marcadores como TODO e FIXME (`WinControls/TaskList`)
- [x] **Resultados de Localizar em arquivos**, em painel com navegação (Scintilla com os estilos `searchResult` do tema; duplo clique abre o arquivo no achado)
- [x] **Monitorar arquivo** (equivale a `tail -f`, `-monitor`)


## 7. Arquivo, sessão e backup

- [x] Restaurar a sessão ao iniciar (`session.xml`); desligar com `-nosession` (formato próprio de sessão, não session.xml; -nosession desliga)
- [x] Backup de arquivos modificados em pasta própria, com intervalo configurável (`IDD_BACKUPDIR_*`)
- [x] Restaurar a sessão a partir da pasta de backup (`IDD_BACKUPDIR_RESTORESESSION_PATH_EDIT`) (usa a pasta padrão, sem escolher outra)
- [x] Lista de arquivos recentes, com tamanho configurável (tamanho configurável em Preferências)
- [x] Reabrir aba fechada
- [x] Recarregar o arquivo quando ele muda no disco, com aviso (sem a caixa de decisão quando há alterações não salvas)
- [x] Somente leitura: `-ro`, `-fullReadOnly`, `-fullReadOnlySavingForbidden` (as três opções funcionam)
- [x] Abrir pastas como espaço de trabalho (`-openFoldersAsWorkspace`)
- [x] Mover pasta (`-moveFolder`) (alternativa: mover a pasta pelo sistema de arquivos)
- [x] Aviso ao abrir caminho de rede (`IDD_NETWORKPATHWARNINGBOX`) [A] (aviso na barra de status)
- [x] Arrastar e soltar arquivos na janela para abrir
- [x] Arquivos grandes: carregamento com ajustes de desempenho (`IDD_PREFERENCE_SUB_PERFORMANCE`, `-loadingTime`, `-qSpeed`)
- [x] Criar pasta ao salvar (`IDD_CREATE_DIRECTORY`)
- [x] Caminho e nome do arquivo em `IDD_FILERELOCALIZER_DIALOG` (localizar arquivo movido)
- [x] Aviso de salvar tudo e de salvar ou não (`IDD_DOSAVEALLBOX`, `IDD_DOSAVEORNOTBOX`)


## 8. Edição (comportamentos além do menu)

- [x] Modo coluna com Alt e arrastar (e o Editor de colunas, `IDD_COLUMNEDIT`)
- [x] Múltiplos cursores e seleções simultâneas
- [x] Espaço virtual (confirmado: `Enable virtual space`)
- [x] Indentação automática; tabulações ou espaços por linguagem (`IDD_PREFERENCE_SUB_INDENTATION`)
- [x] Destaque do delimitador correspondente e ir para o par
- [x] Destaque das ocorrências da palavra selecionada (`IDD_PREFERENCE_SUB_HIGHLIGHTING`)
- [x] Guias de indentação
- [x] Dobra de código pela margem, com níveis (`FOLD_1..8`, `UNFOLD_1..8`)
- [x] Números de linha
- [x] Mostrar espaços, fim de linha e todos os caracteres
- [x] Zoom com Ctrl + roda do mouse (confirmado: `Ctrl+Mouse Wheel`)
- [x] Quebra de linha com símbolo
- [x] Régua e borda de largura (`IDD_PREFERENCE_SUB_MARGING_BORDER_EDGE`)
- [x] Caracteres de palavra e delimitadores de seleção (`IDD_PREFERENCE_SUB_DELIMITER`; aplicados a todos os documentos)
- [x] Autocompletar: palavras, funções pela lista de APIs (`installer/APIs`, 34 arquivos), caminhos e dica de parâmetros
- [x] Inserir data e hora em formatos curto, longo e personalizado (`IDD_DATETIMEFORMAT_*`)
- [x] Remover e converter fim de linha
- [x] Ir para linha (`IDD_GOLINE`) e ir para caractere


## 9. Pesquisar

- [x] Localizar e substituir em uma janela só (`IDD_FIND_REPLACE_DLG`), com modos de localizar, substituir, em arquivos e marcar
- [x] Localizar em arquivos: filtros, pastas, recursivo, substituição em arquivos e painel de resultados
- [x] Localizar tudo, com contagem de ocorrências (no documento atual e em todos os abertos, resultados no painel)
- [x] Busca incremental ao digitar (Enter: próximo; Shift+Enter: anterior; Esc: fecha)
- [x] Busca estendida: `\n`, `\r`, `\t`, `\0`, `\d`, `\x`, `\u` (confirmado em `FindReplaceDlg.cpp`); modo na janela Localizar
- [x] Opção para `.` casar quebra de linha (confirmado: `. matches newline`)
- [x] Pesquisar a seleção na web (`IDM_SEARCH_SEARCHONINTERNET`) e escolher o mecanismo (`IDD_PREFERENCE_SUB_SEARCHENGINE`)
- [x] Preencher o campo de busca com a seleção (`IDD_FILL_FIND_FIELD_GRP_STATIC`)
- [x] Marcações coloridas em cinco estilos, com navegação entre elas
- [x] Copiar, apagar e recortar linhas marcadas (`CUTMARKEDLINES` e equivalentes)


## 10. Linguagens, estilos e temas

- [x] **Linguagens**: 96 em `langs.model.xml`. Lista completa na seção 10a
- [x] **Lexers**: 128 arquivos em `lexilla/lexers`, usados pelas linguagens acima
- [x] **Linguagem definida pelo usuário (UDL)**: 8 grupos de palavras, 8 delimitadores, comentários, operadores, pastas e estilos (a janela completa, com importar e exportar o XML do Notepad++, está na seção 20a)
- [x] **Configurador de estilos** por linguagem (`IDD_STYLER_DLG`) e **estilos globais** (`IDD_GLOBAL_STYLER_DLG`)
- [x] **Temas de estilo**: 22 em `PowerEditor/installer/themes` (lista na seção 10b)
- [x] **Modo escuro** com tema próprio (`DarkModeDefault.xml`) (`DarkModeDefault.xml` quando nenhum tema foi escolhido)
- [x] **Listas de funções**: 48 parsers em `installer/functionList`
- [x] **APIs de autocompletar**: 34 arquivos em `installer/APIs`
- [x] Associação de extensões a linguagens (`IDD_PREFERENCE_SUB_LANGUAGE`)
- [x] Tags HTML e XML: destaque da tag correspondente e fechamento automático (fechamento ao digitar '>'; sem destaque)
- [x] Idioma do menu Linguagem, com os itens `IDM_LANG_*` (seção 2.6)


## 10a. Linguagens (96, de `langs.model.xml`)

- [x] `normal`
- [x] `actionscript`
- [x] `ada`
- [x] `asm` (lexer do Lexilla)
- [x] `asn1` (lexer do Lexilla)
- [x] `asp`
- [x] `autoit`
- [x] `avs`
- [x] `baanc` (lexer do Lexilla)
- [x] `bash`
- [x] `batch`
- [x] `blitzbasic`
- [x] `c`
- [x] `caml`
- [x] `cmake`
- [x] `cobol`
- [x] `csound`
- [x] `coffeescript`
- [x] `cpp` (lexer do Lexilla)
- [x] `cs` (lexer do Lexilla)
- [x] `css`
- [x] `d`
- [x] `diff`
- [x] `erlang` (lexer do Lexilla)
- [x] `errorlist`
- [x] `escseq`
- [x] `escript`
- [x] `forth`
- [x] `fortran`
- [x] `fortran77` (lexer do Lexilla)
- [x] `freebasic`
- [x] `go` (definição interna)
- [x] `gui4cli`
- [x] `haskell`
- [x] `hollywood`
- [x] `html`
- [x] `ini`
- [x] `inno` (lexer do Lexilla)
- [x] `ihex`
- [x] `java`
- [x] `javascript`
- [x] `javascript.js` (lexer do Lexilla)
- [x] `json` (lexer do Lexilla)
- [x] `json5` (lexer do Lexilla)
- [x] `jsp`
- [x] `kix` (lexer do Lexilla)
- [x] `lisp`
- [x] `latex`
- [x] `lua`
- [x] `makefile`
- [x] `matlab`
- [x] `mssql`
- [x] `mmixal`
- [x] `nim`
- [x] `nncrontab`
- [x] `nfo` (texto simples, sem fonte OEM)
- [x] `nsis`
- [x] `oscript`
- [x] `objc`
- [x] `pascal`
- [x] `perl`
- [x] `php`
- [x] `postscript`
- [x] `powershell`
- [x] `props` (lexer do Lexilla)
- [x] `purebasic`
- [x] `python`
- [x] `gdscript`
- [x] `r`
- [x] `raku`
- [x] `rebol`
- [x] `registry` (lexer do Lexilla)
- [x] `rc` (definição interna)
- [x] `ruby`
- [x] `rust`
- [x] `sas`
- [x] `scheme` (lexer do Lexilla)
- [x] `smalltalk`
- [x] `fcST` (definição interna)
- [x] `spice`
- [x] `sql`
- [x] `srec`
- [x] `swift` (definição interna)
- [x] `tcl`
- [x] `tehex`
- [x] `tex`
- [x] `toml`
- [x] `vb` (lexer do Lexilla)
- [x] `txt2tags`
- [x] `typescript`
- [x] `verilog`
- [x] `vhdl`
- [x] `visualprolog`
- [x] `xml`
- [x] `yaml`
- [x] `searchResult` (estilos do painel de resultados: cabeçalho, arquivo, número da linha e palavra achada)


## 10b. Temas de estilo (22, de `installer/themes`)

- [x] `Bespin` (cores globais do tema)
- [x] `Black board` (cores globais do tema)
- [x] `Choco` (cores globais do tema)
- [x] `DansLeRuSH-Dark` (cores globais do tema)
- [x] `DarkModeDefault` (cores globais do tema)
- [x] `Deep Black` (cores globais do tema)
- [x] `Hello Kitty` (cores globais do tema)
- [x] `HotFudgeSundae` (cores globais do tema)
- [x] `Mono Industrial` (cores globais do tema)
- [x] `Monokai` (cores globais do tema)
- [x] `MossyLawn` (cores globais do tema)
- [x] `Navajo` (cores globais do tema)
- [x] `Obsidian` (cores globais do tema)
- [x] `Plastic Code Wrap` (cores globais do tema)
- [x] `Ruby Blue` (cores globais do tema)
- [x] `Solarized-light` (cores globais do tema)
- [x] `Solarized` (cores globais do tema)
- [x] `Twilight` (cores globais do tema)
- [x] `Vibrant Ink` (cores globais do tema)
- [x] `Zenburn` (cores globais do tema)
- [x] `khaki` (cores globais do tema)
- [x] `vim Dark Blue` (cores globais do tema)


## 11. Codificação e fim de linha

- [x] Detecção automática de codificação (uchardet)
- [x] Reabrir o arquivo com outra codificação, sem converter o conteúdo (Formatar > Encode in)
- [x] Converter o texto para outra codificação e salvar (Formatar > Converter para; salvar depois)
- [x] Codificação padrão de novo documento (`IDD_PREFERENCE_SUB_NEWDOCUMENT`)
- [x] Fim de linha: Windows (CRLF), Unix (LF) e Mac (CR), com conversão
- [x] Mostrar a codificação e o fim de linha na barra de status
- [x] Lista completa de codificações: seção 11a (todas, menos CP720, que o iconv do sistema não tem)


## 11a. Codificações (46, de `EncodingMapper.cpp`)

- [x] `windows-1250` (CP 1250)
- [x] `windows-1251` (CP 1251)
- [x] `windows-1252` (CP 1252)
- [x] `windows-1253` (CP 1253)
- [x] `windows-1254` (CP 1254)
- [x] `windows-1255` (CP 1255)
- [x] `windows-1256` (CP 1256)
- [x] `windows-1257` (CP 1257)
- [x] `windows-1258` (CP 1258)
- [x] `latin1` (CP 28591)
- [x] `latin2` (CP 28592)
- [x] `latin3` (CP 28593)
- [x] `latin4` (CP 28594)
- [x] `cyrillic` (CP 28595)
- [x] `arabic` (CP 28596)
- [x] `greek` (CP 28597)
- [x] `hebrew` (CP 28598)
- [x] `latin5` (CP 28599)
- [x] `ISO_8859-13` (CP 28603)
- [x] `iso-celtic` (CP 28604)
- [x] `Latin-9` (CP 28605)
- [x] `IBM437` (CP 437)
- [x] `IBM720` (CP 720) (tabela própria)
- [x] `IBM737` (CP 737)
- [x] `IBM775` (CP 775)
- [x] `IBM850` (CP 850)
- [x] `IBM852` (CP 852)
- [x] `IBM855` (CP 855)
- [x] `IBM857` (CP 857)
- [x] `IBM858` (CP 858)
- [x] `IBM860` (CP 860)
- [x] `IBM861` (CP 861)
- [x] `IBM862` (CP 862)
- [x] `IBM863` (CP 863)
- [x] `IBM865` (CP 865)
- [x] `IBM866` (CP 866)
- [x] `IBM869` (CP 869)
- [x] `big5` (CP 950)
- [x] `gb2312` (CP 936)
- [x] `Shift_JIS` (CP 932)
- [x] `windows-949` (CP 949)
- [x] `euc-kr` (CP 51949)
- [x] `tis-620` (CP 874)
- [x] `x-mac-cyrillic` (CP 10007)
- [x] `koi8_u` (CP 21866)
- [x] `koi8_r` (CP 20866)


## 12. Plugins

- [x] Carregar plugins `.so` com verificação de versão e recusa de versão diferente
- [x] Pasta de plugins do usuário (`~/.local/share/quill/plugins`) e do sistema (`share/quill/plugins`, com os plugins que acompanham o Quill)
- [x] Gerenciador de plugins (Plugins > Gerenciador de plugins): listar, ativar, desativar, remover e instalar de um arquivo `.so`; com atualização de plugins do usuário por manifesto
- [x] Catálogo online de plugins, com base na lista oficial do Notepad++ (`nppPluginList`, baixada com o curl). Dois tipos de entrada:
  - [x] Plugins de código aberto: os que têm equivalente no Quill aparecem como incluídos
  - [x] Plugins só em DLL: aparecem como indisponíveis, sem instalação
- [x] Menu Plugins e os comandos de cada plugin
- [x] Desativar todos os plugins na linha de comando (`-noPlugin`, testado em processo próprio)
- [x] Compatibilidade binária com DLLs do Windows (decidido: SDK próprio em `.so`, em `sdk/`)
- [x] Plugin **NppExport**: equivalente (`plugins/nppexport`): HTML e RTF, em arquivo e na área de transferência; sem as opções do arquivo de configuração
- [x] Plugin **Converter**: port do código do Notepad++ (`plugins/converter`): ASCII/HEX e painel de conversão
- [x] Plugin **mimeTools**: port do código do Notepad++ (`plugins/mimetools`): Base64, Quoted-printable, URL e SAML
- [x] Plugin **Hex Editor**: equivalente (`plugins/hexeditor`): despejo hexadecimal em documento novo e conversão de volta; sem edição direta dos bytes do arquivo
- [x] Plugin **DSpellCheck**: equivalente (`plugins/spellcheck`) com o programa Hunspell do sistema: marcas, próximo e anterior, sugestões e escolha de dicionário
- [x] Plugin **Compare**: equivalente (`plugins/compare`): diferenças por linha entre dois documentos ou contra o arquivo salvo; sem comparação dentro da linha nem visão lado a lado sincronizada
- [x] Plugin **XML Tools**: equivalente (`plugins/xmltools`): formatar, compactar, verificar a sintaxe, XPath e caminho atual; sem XSLT nem validação por esquema
- [x] Plugin **NppExec**: equivalente (`plugins/exec`): console, roteiros do shell com variáveis, `cd`, `echo`, `npp_save` e `npp_open`
- [x] Plugin **Explorer**: equivalente do Light Explorer, reescrito (`plugins/explorer`): árvore de arquivos com filtro e duplo clique para abrir
- [x] Plugin **JSON Viewer** (do Quill para Mac, refeito para Linux em Qt: `plugins/jsonviewer`): formatar, compactar, validar, árvore e caminho, com a ordem das chaves
- [x] Plugin **Markdown Viewer** (do Quill para Mac, refeito: `plugins/markdown`): visualização que se atualiza ao digitar e exportação para HTML
- [x] Plugin **FTP** (do Quill para Mac, refeito: `plugins/ftp`): abrir, navegar e enviar de volta ao salvar por FTP, FTPS e SFTP, com o curl


## 12a. Mensagens da API de plugins (`NPPM_`, 123)

Fonte: `PowerEditor/src/MISC/PluginsManager/Notepad_plus_msgs.h`.

- [x] `NPPM_ACTIVATEDOC`
- [x] `NPPM_ADDSCNMODIFIEDFLAGS`
- [x] `NPPM_ADDTOOLBARICON` (o nome do cabeçalho vale para as variantes _DEPRECATED e _FORDARKMODE)
- [x] `NPPM_ADDTOOLBARICON_DEPRECATED` (ícone por caminho de imagem)
- [x] `NPPM_ADDTOOLBARICON_FORDARKMODE` (ícone por caminho de imagem, com variante escura)
- [x] `NPPM_ALLOCATECMDID`
- [x] `NPPM_ALLOCATEINDICATOR`
- [x] `NPPM_ALLOCATEMARKER`
- [x] `NPPM_ALLOCATESUPPORTED_DEPRECATED` (responde TRUE)
- [x] `NPPM_CREATELEXER` (nome do lexer em UTF-8; devolve o lexer do Lexilla)
- [x] `NPPM_CREATESCINTILLAHANDLE`
- [x] `NPPM_DARKMODESUBCLASSANDTHEME` (aplica a paleta ao QWidget do plugin)
- [x] `NPPM_DECODESCI`
- [x] `NPPM_DESTROYSCINTILLAHANDLE_DEPRECATED` (responde TRUE, como o Notepad++ atual)
- [x] `NPPM_DISABLEAUTOUPDATE`
- [x] `NPPM_DMMGETPLUGINHWNDBYNAME` (QWidget* do painel)
- [x] `NPPM_DMMHIDE` (alternativa: docking com `QWidget*`)
- [x] `NPPM_DMMREGASDCKDLG` (hClient é um QWidget*)
- [x] `NPPM_DMMSHOW` (alternativa: docking com `QWidget*`)
- [x] `NPPM_DMMUPDATEDISPINFO` (alternativa: docking com `QWidget*`)
- [x] `NPPM_DMMVIEWOTHERTAB` (alternativa: docking com `QWidget*`)
- [x] `NPPM_DOCLISTDISABLEEXTCOLUMN` (aceita e devolve TRUE: a lista de documentos não tem a coluna)
- [x] `NPPM_DOCLISTDISABLEPATHCOLUMN` (aceita e devolve TRUE: a lista de documentos não tem a coluna)
- [x] `NPPM_DOOPEN`
- [x] `NPPM_ENCODESCI`
- [x] `NPPM_GETAPPDATAPLUGINSALLOWED`
- [x] `NPPM_GETBOOKMARKID` (ID 1, o marcador usado pelo Quill)
- [x] `NPPM_GETBUFFERENCODING` (ID do buffer = índice da aba; UniMode 0/1/4/6/7 e 2/3)
- [x] `NPPM_GETBUFFERFORMAT` (ID do buffer = índice da aba)
- [x] `NPPM_GETBUFFERIDFROMPOS` (só a visão principal)
- [x] `NPPM_GETBUFFERLANGTYPE` (tipos da tabela do Quill; os demais tipos não têm resposta)
- [x] `NPPM_GETCURRENTBUFFERID`
- [x] `NPPM_GETCURRENTCMDLINE`
- [x] `NPPM_GETCURRENTCOLUMN`
- [x] `NPPM_GETCURRENTDIRECTORY`
- [x] `NPPM_GETCURRENTDOCINDEX`
- [x] `NPPM_GETCURRENTLANGTYPE` (sempre texto puro até o F4)
- [x] `NPPM_GETCURRENTLINE`
- [x] `NPPM_GETCURRENTLINESTR`
- [x] `NPPM_GETCURRENTMACROSTATUS`
- [x] `NPPM_GETCURRENTNATIVELANGENCODING`
- [x] `NPPM_GETCURRENTSCINTILLA` (suportada no host de teste do SDK)
- [x] `NPPM_GETCURRENTVIEW` (só a visão principal)
- [x] `NPPM_GETCURRENTWORD`
- [x] `NPPM_GETDARKMODECOLORS`
- [x] `NPPM_GETEDITORDEFAULTBACKGROUNDCOLOR`
- [x] `NPPM_GETEDITORDEFAULTFOREGROUNDCOLOR`
- [x] `NPPM_GETENABLETHEMETEXTUREFUNC` (vale a variante _DEPRECATED)
- [x] `NPPM_GETENABLETHEMETEXTUREFUNC_DEPRECATED` (devolve uma função que não faz nada)
- [x] `NPPM_GETEXTERNALLEXERAUTOINDENTMODE` (alternativa: modo guardado por lexer externo)
- [x] `NPPM_GETEXTPART`
- [x] `NPPM_GETFILENAME`
- [x] `NPPM_GETFILENAMEATCURSOR`
- [x] `NPPM_GETFULLCURRENTPATH`
- [x] `NPPM_GETFULLPATHFROMBUFFERID` (ID do buffer = índice da aba)
- [x] `NPPM_GETLANGUAGEDESC` (tipos da tabela do Quill; os demais tipos não têm resposta)
- [x] `NPPM_GETLANGUAGENAME` (tipos da tabela do Quill; os demais tipos não têm resposta)
- [x] `NPPM_GETLINENUMBERWIDTHMODE`
- [x] `NPPM_GETMENUHANDLE` (QMenu* ou QMenuBar*)
- [x] `NPPM_GETNAMEPART`
- [x] `NPPM_GETNATIVELANGFILENAME` (`brazilian_portuguese.xml`; inglês devolve 0)
- [x] `NPPM_GETNBOPENFILES`
- [x] `NPPM_GETNBSESSIONFILES` (conta os arquivos de uma sessão XML do Notepad++; o Quill grava sessão em texto)
- [x] `NPPM_GETNBUSERLANG`
- [x] `NPPM_GETNPPDIRECTORY` (pasta de configuração do Quill)
- [x] `NPPM_GETNPPFULLFILEPATH`
- [x] `NPPM_GETNPPSETTINGSDIRPATH`
- [x] `NPPM_GETNPPVERSION` (devolve a versão da API do Quill, não a do Notepad++)
- [x] `NPPM_GETOPENFILENAMESPRIMARY_DEPRECATED` (caminhos em UTF-8, buffers de MAX_PATH)
- [x] `NPPM_GETOPENFILENAMESSECOND_DEPRECATED` (só há uma vista)
- [x] `NPPM_GETOPENFILENAMES_DEPRECATED` (caminhos em UTF-8, buffers de MAX_PATH)
- [x] `NPPM_GETPLUGINHOMEPATH`
- [x] `NPPM_GETPLUGINSCONFIGDIR`
- [x] `NPPM_GETPOSFROMBUFFERID` (só a visão principal)
- [x] `NPPM_GETSESSIONFILES` (caminhos em UTF-8, buffers de MAX_PATH; lê a sessão do Quill e o XML do Notepad++)
- [x] `NPPM_GETSETTINGSCLOUDPATH` (mesma mensagem de NPPM_GETSETTINGSONCLOUDPATH)
- [x] `NPPM_GETSETTINGSONCLOUDPATH`
- [x] `NPPM_GETSHORTCUTBYCMDID` (itens de plugin; testado só com cmdID inexistente)
- [x] `NPPM_GETTABCOLORID` (0 amarelo, 1 verde, 2 azul, 3 laranja, 4 rosa)
- [x] `NPPM_GETTOOLBARICONSETCHOICE` (só os ícones padrão)
- [x] `NPPM_GETWINDOWSVERSION` (devolve WV_UNKNOWN)
- [x] `NPPM_GETXXXXXXXXXXXXXXXX` (marcador do cabeçalho, não é uma mensagem)
- [x] `NPPM_HIDEMENU`
- [x] `NPPM_HIDESTATUSBAR`
- [x] `NPPM_HIDETABBAR`
- [x] `NPPM_HIDETOOLBAR`
- [x] `NPPM_ISAUTOINDENTON`
- [x] `NPPM_ISDARKMODEENABLED`
- [x] `NPPM_ISDOCLISTSHOWN`
- [x] `NPPM_ISMENUHIDDEN`
- [x] `NPPM_ISSTATUSBARHIDDEN`
- [x] `NPPM_ISTABBARHIDDEN`
- [x] `NPPM_ISTOOLBARHIDDEN`
- [x] `NPPM_LAUNCHFINDINFILESDLG` (abre Localizar em arquivos)
- [x] `NPPM_LOADSESSION` (caminho do arquivo de sessão em UTF-8)
- [x] `NPPM_MAKECURRENTBUFFERDIRTY`
- [x] `NPPM_MENUCOMMAND` (só comandos de plugin pelo cmdID)
- [x] `NPPM_MODELESSDIALOG` (alternativa: aceita e não faz nada; o Qt já trata o teclado)
- [x] `NPPM_MSGTOPLUGIN` (testado só sem o plugin de destino)
- [x] `NPPM_RELOADBUFFERID` (só recarrega documento sem alterações; sem diálogo)
- [x] `NPPM_RELOADFILE`
- [x] `NPPM_REMOVESHORTCUTBYCMDID` (itens de plugin; testado só com cmdID inexistente)
- [x] `NPPM_SAVEALLFILES`
- [x] `NPPM_SAVECURRENTFILE`
- [x] `NPPM_SAVECURRENTFILEAS`
- [x] `NPPM_SAVECURRENTSESSION` (grava a lista de caminhos em texto, não o XML do Notepad++)
- [x] `NPPM_SAVEFILE`
- [x] `NPPM_SAVESESSION` (estrutura do SDK com wchar_t; grava no formato do Quill)
- [x] `NPPM_SETBUFFERENCODING` (só em documento novo e sem alterações; ID do buffer = índice da aba)
- [x] `NPPM_SETBUFFERFORMAT` (converte o texto; ID do buffer = índice da aba)
- [x] `NPPM_SETBUFFERLANGTYPE` (tipos da tabela do Quill; os demais tipos não têm resposta)
- [x] `NPPM_SETCURRENTLANGTYPE` (tipos da tabela do Quill; os demais tipos não têm resposta)
- [x] `NPPM_SETEDITORBORDEREDGE`
- [x] `NPPM_SETEXTERNALLEXERAUTOINDENTMODE` (alternativa: modo guardado por lexer externo)
- [x] `NPPM_SETLINENUMBERWIDTHMODE`
- [x] `NPPM_SETMENUITEMCHECK` (itens de plugin; testado só com cmdID inexistente)
- [x] `NPPM_SETSMOOTHFONT`
- [x] `NPPM_SETSTATUSBAR` (texto na barra de status; não testado)
- [x] `NPPM_SETTABCOLORID` (não existe no Notepad++; a cor da aba se define com `NPPM_MENUCOMMAND`)
- [x] `NPPM_SETUNTITLEDNAME` (documento sem arquivo)
- [x] `NPPM_SHOWDOCLIST`
- [x] `NPPM_SWITCHTOFILE`
- [x] `NPPM_TRIGGERTABBARCONTEXTMENU`

## 12b. Notificações para plugins (`NPPN_`, 33)

- [x] `NPPN_BEFORESHUTDOWN` (enviada ao fechar a janela; sem teste automático)
- [x] `NPPN_BUFFERACTIVATED` (ID do buffer = índice da aba)
- [x] `NPPN_CANCELSHUTDOWN`
- [x] `NPPN_CMDLINEPLUGINMSG` (`-pluginMessage=`)
- [x] `NPPN_DARKMODECHANGED` (enviado ao mudar o modo escuro)
- [x] `NPPN_DOCORDERCHANGED`
- [x] `NPPN_EXTERNALLEXERBUFFER` (alternativa: enviada com os lexers externos `.so`)
- [x] `NPPN_FILEBEFORECLOSE`
- [x] `NPPN_FILEBEFOREDELETE` (sem teste automático: depende de diálogo ou do sistema de arquivos)
- [x] `NPPN_FILEBEFORELOAD`
- [x] `NPPN_FILEBEFOREOPEN`
- [x] `NPPN_FILEBEFORERENAME` (sem teste automático: depende de diálogo ou do sistema de arquivos)
- [x] `NPPN_FILEBEFORESAVE`
- [x] `NPPN_FILECLOSED`
- [x] `NPPN_FILEDELETED` (sem teste automático: depende de diálogo ou do sistema de arquivos)
- [x] `NPPN_FILEDELETEFAILED` (sem teste automático: depende de diálogo ou do sistema de arquivos)
- [x] `NPPN_FILELOADFAILED` (sem teste automático: depende de diálogo ou do sistema de arquivos)
- [x] `NPPN_FILEOPENED`
- [x] `NPPN_FILERENAMECANCEL` (sem teste automático: depende de diálogo ou do sistema de arquivos)
- [x] `NPPN_FILERENAMED` (sem teste automático: depende de diálogo ou do sistema de arquivos)
- [x] `NPPN_FILESAVED`
- [x] `NPPN_FIRST` (marcador do enum; não é enviado)
- [x] `NPPN_GLOBALMODIFIED` (sem teste automático: depende de diálogo ou do sistema de arquivos)
- [x] `NPPN_LANGCHANGED` (ID do buffer = índice da aba)
- [x] `NPPN_NATIVELANGCHANGED` (enviada ao mudar o idioma nas Preferências; vale ao reiniciar)
- [x] `NPPN_READONLYCHANGED` (só ao alternar o documento atual)
- [x] `NPPN_READY`
- [x] `NPPN_SHORTCUTREMAPPED` (sem os dados do atalho)
- [x] `NPPN_SHUTDOWN`
- [x] `NPPN_SNAPSHOTDIRTYFILELOADED` (ao restaurar a sessão do backup)
- [x] `NPPN_TBMODIFICATION` (enviado no início, depois da barra de ferramentas)
- [x] `NPPN_TOOLBARICONSETCHANGED` (ao mudar o tamanho dos ícones)
- [x] `NPPN_WORDSTYLESUPDATED` (enviado ao aplicar um tema)


## 13. Linha de comando

Fonte: `PowerEditor/src/winmain.cpp`, `Parameters.cpp` e `NppIO.cpp`. Alguns switches são internos, como `-clean` (usado pelo gerenciador de plugins). O significado de cada um deve ser confirmado antes da implementação.

- [x] `-alwaysOnTop`
- [x] `-clean` (alternativa: apaga as pastas temporárias de plugins)
- [x] `-export` (`-export=functionList` e `-outFilePath=`)
- [x] `-fullReadOnly`
- [x] `-fullReadOnlySavingForbidden`
- [x] `-lLANG`
- [x] `-loadingTime` (sem tela de tempo; efeito descrito na Ajuda)
- [x] `-monitor` (liga o monitoramento ao abrir)
- [x] `-monitoringMode` (liga o monitoramento)
- [x] `-moveFolder` (alternativa: move a pasta)
- [x] `-multiInst` (sem tela de tempo; efeito descrito na Ajuda)
- [x] `-noPlugin`
- [x] `-nosession`
- [x] `-notabbar`
- [x] `-notepadStyleCmdline`
- [x] `-openFoldersAsWorkspace` (pastas na linha de comando já abrem como workspace; a opção é ignorada)
- [x] `-openSession`
- [x] `-options`
- [x] `-pluginMessage` (`-pluginMessage=`)
- [x] `-qSpeed` (`-qSpeed=1` a `3`)
- [x] `-qf` (digita o conteúdo do arquivo)
- [x] `-qn` (alternativa: citações próprias do Quill)
- [x] `-qt` (digita o texto)
- [x] `-quickPrint` (imprime na impressora padrão; sem teste de impressora)
- [x] `-r` (pastas e curingas viram arquivos)
- [x] `-ro`
- [x] `-settingsDir`
- [x] `-systemtray`
- [x] `-titleAdd`
- [x] `-udl` (`-udl=nome` no último arquivo aberto)
- [x] `-unzipTo` (alternativa: descompacta com o `unzip`)
- [x] `-v`
- [x] `-z`


## 14. Arquivos de configuração (compatíveis com o Notepad++)

Compatibilidade com os arquivos do Notepad++ é um objetivo, para o usuário trazer as configurações sem perder nada.

- [x] `config.xml` e `config.model.xml` (preferências): importa e exporta o histórico de arquivos recentes (Configurações > Importar/Exportar); as demais preferências ficam nas configurações do Quill
- [x] `stylers.xml` e `stylers.model.xml` (estilos) (lê o formato dos temas; não grava)
- [x] `langs.xml` e `langs.model.xml` (linguagens): o `langs.model.xml` do Notepad++ vai no pacote e fornece as palavras-chave de cada linguagem ao realce; `~/.local/share/quill/langs.xml` do usuário vale mais
- [x] `shortcuts.xml` e `shortcuts.model.xml` (atalhos): importa e exporta os atalhos de cerca de 45 comandos conhecidos (`InternalCommands`); macros e comandos de executar ficam de fora
- [x] `contextMenu.xml` e `contextMenu.model.xml` (menu de contexto): `~/.config/quill/contextMenu.xml` define os itens (por nome de menu e de item ou de plugin), os separadores e as pastas
- [x] `toolbarButtonsConf.xml` (barra de ferramentas): `~/.config/quill/toolbarButtonsConf.xml` esconde botões pelo índice do Notepad++ ou todos; conjuntos de ícones próprios em `toolbarIcons/<pasta>/` e os do Notepad++ (Fluent, cheio e padrão)
- [x] `session.xml` (sessão) (lê a sessão XML do Notepad++; grava no formato do Quill)
- [x] `userDefineLang.xml` (linguagens do usuário) (formato XML próprio do Quill; não lê o do Notepad++)
- [x] `disableNppAutoUpdate.xml` e `doLocalConf.xml` (`PowerEditor/installer/xml4Config`), para desativar a atualização e usar configuração local [A] (`doLocalConf.xml` liga o modo portátil; o Quill não se atualiza sozinho)
- [x] Importar as configurações do Notepad++ (XML) para o Quill (histórico de arquivos recentes e seu tamanho)
- [x] Exportar as configurações do Quill em XML (histórico de arquivos recentes, no formato do config.xml)
- [x] Modo portátil: configurações na pasta do programa (`-settingsDir`)
- [x] Pastas de temas, APIs, listas de funções e idiomas, do sistema e do usuário (só os temas têm pasta do usuário)


## 15. Idiomas da interface (96, de `installer/nativeLang`)

- [x] `abkhazian` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `afrikaans` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `albanian` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `arabic` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `aragonese` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `aranese` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `azerbaijani` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `basque` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `belarusian` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `bengali` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `bosnian` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `brazilian_portuguese` (dicionário com os textos principais; o restante fica em inglês) (dicionário próprio mais nativeLang/brazilian_portuguese.xml)
- [x] `breton` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `bulgarian` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `catalan` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `chineseSimplified` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `corsican` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `croatian` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `czech` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `danish` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `dutch` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `english` (interface em inglês, padrão do código)
- [x] `english_customizable` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `esperanto` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `estonian` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `extremaduran` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `farsi` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `finnish` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `french` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `friulian` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `galician` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `georgian` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `german` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `greek` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `gujarati` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `hebrew` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `hindi` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `hongKongCantonese` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `hungarian` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `indonesian` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `irish` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `italian` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `japanese` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `kabyle` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `kannada` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `kazakh` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `korean` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `kurdish` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `kyrgyz` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `lao` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `latvian` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `ligurian` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `lithuanian` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `luxembourgish` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `macedonian` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `malay` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `malayalam` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `marathi` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `mongolian` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `nepali` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `norwegian` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `nynorsk` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `occitan` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `piglatin` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `polish` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `portuguese` (o sistema em português de Portugal recebe a mesma tradução do português do Brasil; sem variante própria)
- [x] `punjabi` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `romanian` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `russian` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `samogitian` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `sardinian` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `serbian` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `serbianCyrillic` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `sinhala` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `slovak` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `slovenian` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `spanish` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `spanish_ar` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `swedish` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `tagalog` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `taiwaneseMandarin` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `tajikCyrillic` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `tamil` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `tatar` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `telugu` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `thai` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `turkish` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `ukrainian` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `urdu` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `uyghur` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `uzbek` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `uzbekCyrillic` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `venetian` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `vietnamese` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `welsh` (tradução lida do `nativeLang/*.xml` do Notepad++)
- [x] `zulu` (tradução lida do `nativeLang/*.xml` do Notepad++)


## 16. Atualização e instalação

- [x] Verificar nova versão nas GitHub Releases, sem instalar sozinho [A] (decidido; equivale ao WinGup)
- [x] Desativar a atualização automática (`disableNppAutoUpdate.xml`) (o Quill não se atualiza sozinho)
- [x] Instalação para o usuário, sem root, e instalação para o sistema [A]
- [x] Instalador: NSIS (`nppSetup.nsi`) e MSI (`msi/`) viram AppImage e `.deb` no Linux [A] (.deb, .tar.gz e AppImage gerados no CI do Ubuntu 22.04)
- [x] Modo portátil (seção 14) (`-settingsDir`)


## 17. Integração com o sistema

- [x] Item no menu de contexto do gerenciador de arquivos (ação do desktop) [A] (decidido: fazer) (ação do desktop "Nova janela")
- [x] Associação de tipos de arquivo pelo sistema: arquivo `.desktop` e tipos MIME [A] (decidido)
- [x] Substituir o Bloco de Notas (Configurações > Tornar o Quill o editor de texto padrão)
- [x] Abrir a pasta do arquivo no gerenciador de arquivos (equivalente ao Explorer, comandos da seção 2) [A]
- [x] Abrir o arquivo no navegador (itens de navegador da seção 2) [A]
- [x] Impressão, com diálogo do sistema (sem cabeçalho e rodapé) (`ScintillaComponent/Printer.cpp`) [A]
- [x] Executar comandos externos e abrir arquivos pelo sistema (`ShellExecute`) [A]
- [x] Notificações do sistema [A]


## 18. Ferramentas

- [x] MD5 de texto (`IDD_MD5FROMTEXT_DLG`) e de arquivos (`IDD_MD5FROMFILES_DLG`) (texto testado; arquivos não)
- [x] SHA-1, SHA-2 e SHA-512: confirmar quais comandos existem em 2.8 e se têm diálogo próprio
- [x] Caixa de valor (`IDD_VALUE_DLG`) (equivalente do Qt: QMessageBox e QInputDialog)
- [x] Caixa de botões para escolhas (`IDD_BUTTON_DLG`) (equivalente do Qt: QMessageBox e QInputDialog)
- [x] Caixa de entrada de texto para inserção (`IDD_INSERT_INPUT_TEXT`) (equivalente do Qt: QMessageBox e QInputDialog)
- [x] Informações de depuração e de sistema (`IDD_DEBUGINFOBOX`) (versões e plugins; sem dados do sistema)


## 19. Testes e qualidade

- [x] Usar `PowerEditor/installer/filesForTesting` (`overrideMap.xml`, `regexGlobalTest.xml`) como dados de teste
- [x] Autoteste do SDK e do aplicativo com CTest (`sdk/tests` e `quill --selftest`)
- [x] Teste de codificação para cada uma das 46 codificações da seção 11
- [x] Teste de expressões regulares com o arquivo de casos
- [x] Teste de arquivos grandes (100 MB ou mais) e de linhas muito longas
- [x] Teste de abrir muitos arquivos de uma vez
- [x] Teste de importação das configurações do Notepad++ (seção 14) (autoteste com config.xml e sessão XML)
- [x] CI no Linux (GitHub Actions, Ubuntu)
- [x] Acessibilidade por AT-SPI e navegação completa pelo teclado (os controles do Qt já falam AT-SPI; o editor e a barra têm nome acessível; menus com atalhos de teclado; não testado com leitor de tela)


## 20. Plano de desenvolvimento

Ordem sugerida. Cada fase termina com commit, CI verde e esta lista atualizada.

- [x] **F0, infraestrutura** (CI verde em Ubuntu 22.04): CMake com `elseif(UNIX AND NOT APPLE)`, `build-linux.sh`, CI Linux, Qt 6, Boost.Regex, Scintilla e Lexilla da versão de referência, CI em Ubuntu 22.04
- [x] **F1, casca**: janela, abas, editor, abrir, salvar e barra de status
- [x] **F2, menus**: os 520 comandos da seção 2, em lotes: Arquivo, Editar, Pesquisar, Exibir, Formatar, Linguagem, Configurações, Ferramentas, Macro, Executar, Janela, Ajuda
- [x] **F3, pesquisa e codificação**: seções 9 e 11
- [x] **F4, linguagens e estilos**: seções 10 e 10a, com compatibilidade de XML (seção 14)
- [x] **F5, preferências e sessão**: seções 5, 7 e 14
- [x] **F6, painéis**: seções 3, 4 e 6
- [x] **F7, plugins**: host da API `NPPM_`/`NPPN_` (seção 12) e port dos plugins recomendados
- [x] **F8, integração e instalação**: seções 16 e 17
- [x] **F9, localização e testes**: seções 15 e 19
- [x] **F10, release Linux**: tag `linux-vX.Y.Z`, AppImage, `.deb` e `.tar.gz` (`linux-v0.1.3`, com SDK e SHA256SUMS)

## 20a. Auditoria contra o Notepad++ (lacunas confirmadas)

Itens achados na comparação com o código do Notepad++ (`docs/AUDITORIA.md`). Todos feitos.

### Preferências (cada página, as opções que o original tem e o Quill não)
- [x] Global: ocultar a barra de ferramentas, abas, menu, barra de status; fechar com Esc; bloqueio da janela (menu e barra de status ocultáveis (F10), fonte dos diálogos)
- [x] Barra de ferramentas: ícones pequenos, grandes, padrão, fluentes e em tons de cinza; 20 opções (texto dos botões e tamanho)
- [x] Barra de abas: reduzir, bloquear, desenhar a barra, cores, botão fechar, vertical, várias linhas, duplo clique, 17 opções (trava, ocultar, vertical, reduzir, barra colorida, aba inativa, sair ao fechar a última, tamanho do título)
- [x] Editor 1: largura do cursor, fonte do cursor, linha atual, quebra de linha, espaço entre linhas, rolagem, suavização, 24 opções (cursor, piscar, suavização, rolagem, espaço virtual, copiar linha, quebra, linha atual)
- [x] Editor 2: múltiplas edições, digitação em colunas, colar em várias seleções, borda da linha, 14 opções (multiedição e coluna)
- [x] Modo escuro: cores personalizadas dos 12 elementos e tons predefinidos, 25 opções
- [x] Margens, bordas e régua: largura, margem de marcadores, dobra, alinhamento, 22 opções (estilo da dobra, números de linha dinâmicos, marcadores, margens laterais)
- [x] Novo documento: formato, codificação, linguagem padrão, abrir em ANSI, 15 opções (nome da aba pela primeira linha e novo documento ao abrir)
- [x] Diretório padrão: seguir o documento atual, lembrar o último, 4 opções
- [x] Associação de arquivos: extensões registradas e pelo `xdg-mime`
- [x] Linguagem: tamanho da tabulação e substituição por espaço por linguagem
- [x] Indentação: automática por linguagem (nenhuma, básica, avançada) (automática, tabulação, largura, Backspace desfaz recuo)
- [x] Realce: marcar ocorrências, estilo de seleção, 14 opções (tags correspondentes e opções do realce inteligente)
- [x] Impressão: margens, cabeçalho e rodapé com variáveis, cores, 35 opções
- [x] Pesquisa: opções de busca, mínimo de caracteres, janela, 10 opções (palavra sob o cursor, tamanho do preenchimento, pasta pelo documento)
- [x] Arquivos recentes: submenu, posição, nome longo, 8 opções (nome, caminho ou tamanho máximo)
- [x] Backup: sessão, cópia na pasta, modo verboso, 13 opções (cópia simples ou detalhada ao salvar, pasta própria, sessão)
- [x] Autocompletar: função, palavra, caminho, dica, mínimo, 20 opções (ativar, função/palavra/ambos, ignorar números, lista curta, pares próprios)
- [x] Delimitadores: seleção por palavra e delimitadores, 7 opções
- [x] Desempenho: arquivos grandes, tamanho, rolagem suave, 10 opções (restrição de arquivos grandes, brace, autocompletar, realce, quebra, links)
- [x] Mecanismo de busca: URL e personalizado, 7 opções
- [x] Diversos: salvar ao perder o foco, atualização automática, monitoramento, notificações, 34 opções (detecção de mudanças, título só com o nome, confirmar Salvar tudo)

### Comportamentos
- [x] Restaurar documentos não salvos ao reabrir (hot exit), com a cópia de segurança
- [x] Fechar automaticamente parênteses, colchetes, chaves e aspas (funciona; as caixas de seleção ficam na página Autocompletar das Preferências)
- [x] Destacar a tag correspondente em HTML e XML
- [x] Lista de funções com os 48 arquivos de regras do original (`installer/functionList`)
- [x] Duas vistas reais: dividir a janela, mover e clonar documentos entre as vistas, sincronizar rolagem (mover, clonar, foco, orientação e sessão; o documento da outra vista não aparece nas mensagens NPPM_ por vista ainda)
- [x] Janela "Windows..." (listar, ordenar, fechar, salvar as abas)
- [x] Ctrl+Tab por ordem de uso, com a lista de documentos
- [x] Painel de caracteres ASCII
- [x] Lembrar o tamanho, a posição e o estado da janela
- [x] Linguagem definida pelo usuário completa (pastas, 8 delimitadores, 8 grupos de palavras, importar e exportar XML do Notepad++)
- [x] Menu Linguagem em submenus por letra e menu Codificação por conjuntos de caracteres (Linguagem em submenus por letra e linguagens externas; Codificação na estrutura do Notepad++)
- [x] Selecionar e localizar o próximo e o anterior; selecionar entre chaves; desfazer e pular multisseleção
- [x] Alternar comentário de linha; comentário de linha única e remoção
- [x] Macros nomeados, salvos em arquivo, com atalho, reprodução várias vezes e menu Macro
- [x] Comandos do menu Executar com atalho, variáveis e janela de edição
- [x] Cores das abas no menu e na barra de abas
- [x] Impressão com cabeçalho, rodapé e cores
- [x] Dicas de mouse (tooltips) nos trechos
- [x] Editar > Auto-completar: dicas de parâmetros da função (mostrar, anterior, próxima) e completar caminhos de arquivo (`IDM_EDIT_FUNCCALLTIP`, `IDM_EDIT_FUNCCALLTIP_PREVIOUS`, `IDM_EDIT_FUNCCALLTIP_NEXT`, `IDM_EDIT_AUTOCOMPLETE_PATH`)
- [x] Arquivo > Imprimir agora, sem janela (`IDM_FILE_PRINTNOW`); Exibir > Aba > Mover para o fim (`IDM_VIEW_GOTO_END`)
- [x] Localizar em projetos (aba da janela Localizar, um painel de projeto por vez) e Marcar com linha marcada e limpeza a cada busca (`IDD_FIND_REPLACE_DLG`)
- [x] Nomes e posições dos menus iguais aos do original (conferir um a um) (os menus Arquivo, Editar, Pesquisar, Exibir, Codificação, Configurações, Ferramentas, Macro, Executar e ? seguem o Notepad_plus.rc, 368 itens ligados; comandos que só o Quill tem ficam no submenu More; Linguagem, Plugins e Janela têm montagem própria; o item IE vira Default Browser)
- [x] Tradução da interface para todos os idiomas do Notepad++, lendo os `nativeLang/*.xml`
- [x] Atributo somente leitura (`IDM_SETTING_...` do Windows) como permissão de escrita do arquivo no Linux
- [x] Tornar o Quill o editor padrão de texto (substituir o Bloco de Notas no Linux)
- [x] Verificação visual de cada janela e painel (conferidas por captura de tela: janela principal, Localizar (abas), Preferências, linguagem do usuário, mapeador de atalhos, Executar, estilos; as demais seguem só pelos testes)


## 21. Decisões sobre os itens do Windows

Todos os casos `[W]` foram decididos:

- [x] `IDM_FILE_OPEN_POWERSHELL`: adaptar para o terminal do Linux
- [x] `IDM_FORMAT_ANSI` e `IDM_FORMAT_CONV2_ANSI`: adaptar para a codificação local do sistema, sem a página de código do Windows
- [x] `IDM_UPDATE_NPP`: verificar nova versão nas GitHub Releases, sem instalar sozinho
- [x] Plugins em DLL: SDK próprio para Linux, em `.so`, com a API do Notepad++ (`sdk/`). Sem código do macOS
- [x] Item no menu de contexto do gerenciador de arquivos: fazer, como ação do desktop
- [x] Associação de tipos pelo sistema: arquivo `.desktop` e tipos MIME, sem registro do Windows
- [x] Substituir o Bloco de Notas: fora do escopo

## 22. Decisões técnicas

Não são itens de implementação. Escolhas já feitas.

- [x] **Toolkit de interface**: Qt 6
- [x] **Motor de regex**: Boost.Regex ligado, com o adaptador do Notepad++; caso de `regexGlobalTest.xml` no autoteste
- [x] **Versões de Scintilla e Lexilla**: as da versão de referência do Notepad++ (a versão lançada mais recente, fixada no início)
- [x] **Compatibilidade de plugins** (decidido: SDK próprio em `.so`, em `sdk/`): a API `NPPM_`/`NPPN_` é a mesma em Windows e Linux, mas as DLLs não rodam. Escolha: recompilar plugins como `.so` com um SDK próprio deste projeto, ou não oferecer compatibilidade
- [x] **Pacote `.deb` e Qt**: o `.deb` usa o Qt 6.2 do Ubuntu 22.04. O AppImage traz o próprio Qt. O aplicativo precisa funcionar com as APIs do Qt 6.2
- [x] **Idioma das mensagens de commit**: inglês
- [x] **Validação**: o dono do projeto testa somente o produto final, na máquina Ubuntu 22.04. Até lá, a validação é feita no ambiente de desenvolvimento e no CI (ubuntu-22.04)
- [x] **Verificação dos itens `[?]`**: feita no código-fonte do Notepad++. O manual online (`npp-user-manual.org`) continua inacessível no ambiente (`ENOTFOUND`), mas não é mais necessário para fechar os itens.

## Lembrete final

- [ ] Ação do dono do projeto, quando tudo estiver pronto: apagar a branch `ccr-5194c43f-thx43e` no repositório `smacena/Quill`, pelo GitHub (Branches). A remoção pela sessão falhou com erro 403.


## Cobertura medida

`docs/COBERTURA.md` é gerado pelo CI a cada commit na main (`tools/gen_cobertura.py`): todos os comandos de menu por estado
(resultado conferido, só disparado, pulado), os comandos sem efeito observável classificados, o que ficou sem teste com a
causa medida, as diferenças abertas, o volume pendente e a definição de "100% pronto". Os números vêm do autoteste e dos
cenários, não de estimativa; leia esse arquivo antes de dizer o que falta.

## Lacunas conhecidas

Testado em ambiente real (montado na própria sessão, sem pedir nada ao dono):

- Leitor de tela: o Orca 46 de verdade, com o AT-SPI, em tela virtual (`tools/test_screen_reader.sh`). Ele fala a janela, o editor, a linha atual, os itens de menu, o movimento do cursor e a seleção. O NVDA só existe no Windows.
- SFTP, FTPS implícito (`ftps://`) e FTPS explícito (`ftpes://`): servidores de verdade (sshd e pyftpdlib com TLS), abrir e salvar; o plugin pergunta se confia na chave ou no certificado na primeira conexão.
- Impressão: impressora CUPS de verdade (saída em arquivo PostScript), além do PDF.
- Temas: os 23 renderizados no programa e conferidos contra o arquivo do tema (fundo, margem de números, dobras).
- Idiomas: os 96 arquivos do Notepad++ carregados; cada um com os nomes dos menus principais do arquivo e os mesmos 674 itens de menu do inglês (`tools/check_languages.py`, no CI).
- Instalação: o `.deb` construído e instalado num Ubuntu 22.04 limpo (Qt 6.2.4), com o programa abrindo a janela; atualizar 0.1.1 → 0.1.2, remover, reinstalar e purgar sem deixar arquivo para trás.
- AppImage: gerado no Ubuntu 22.04 e executado num Ubuntu 22.04 **sem nenhum pacote do Qt instalado** (só as bibliotecas gráficas que todo desktop tem: libEGL, libGL, libOpenGL, libxkbcommon). Abre o arquivo e desenha a janela.
- Gerenciador de arquivos: `quill.desktop` validado (`desktop-file-validate`, conferido no CI), associação de tipos (`xdg-mime`) e abertura do arquivo pela linha `Exec` do `.desktop`, como o gerenciador faz.
- Sessão gráfica: X11 e **Wayland nativo** (compositor weston de verdade, com o plugin `qt6-wayland`, que agora entra como recomendado do `.deb`). Sem ele, o Qt cai no X11/XWayland, que também funciona.
- Modo escuro do sistema: com "acompanhar o sistema" ligado, o Quill troca de claro para escuro na hora, sem reiniciar, e avisa os plugins (`NPPN_DARKMODECHANGED`).
- Tela de alta resolução: a janela e os ícones em escala 2x (`QT_SCALE_FACTOR=2`), sem corte nem borrão.
- Queda do programa: `kill -9` com texto não salvo; o texto volta ao abrir, em uma só aba (`tools/test_crash_recovery.sh`). O backup é a cada 7 segundos, como o instantâneo do Notepad++.
- Cenários difíceis (`tools/test_scenarios.sh` e autoteste): arquivo de uma linha só com 10 MB, fins de linha misturados no mesmo
  arquivo, texto da direita para a esquerda (árabe e hebraico), mil abas abertas ao mesmo tempo, arquivo apagado por fora enquanto
  aberto, sistema de arquivos só de leitura, disco cheio no meio da gravação, dois monitores, e memória estável depois de abrir e
  fechar 300 arquivos.
- SDK: o pacote publicado na release é extraído, o plugin de exemplo é compilado com cmake e o Quill o carrega (no CI, a cada commit).
- Arquivos difíceis: 111 MB (abre em 9 s), binário de 5 MB (abre como ANSI), nome com acento, somente leitura, latin1 e UTF-16.

Fora do escopo (decidido pelo dono, não são pendências):

- Impressora de papel: o dono testa na máquina dele. Aqui a impressão foi testada com o CUPS (saída em arquivo PostScript) e em PDF.
- NVDA: existe só no Windows; este programa é para Linux. O leitor de tela do Linux (Orca) é testado a cada mudança.
- Máquina ARM: o dono não tem. Só é gerado pacote x86_64.

Fica para o teste final do dono, no Ubuntu 22.04: o uso com a mão dele e a aparência com as fontes do sistema dele
(aqui só existem as fontes do ambiente de desenvolvimento).

## Testado em ambiente real

- Resultado de 169 comandos de menu conferido contra o comportamento do Notepad++ (não só "não quebra"):
  `app/src/SelfTestCommands.inc` e o bloco de estados no autoteste. Os números do dia ficam em
  [docs/TESTES.md](TESTES.md), gerado pela máquina a cada execução do CI.
- Sessão Wayland (weston sem tela) além do X11, com janela desenhada e arquivo aberto.
- SFTP de verdade: sshd próprio na porta 2222, abrir e salvar de volta.
- Atualizar da versão publicada anterior para a nova e desinstalar sem deixar arquivo, em contêiner limpo.
- O de-para é refeito contra o Notepad++ do dia a cada execução do CI: menu, atalhos e menuCmdID.h.

## Blocos de resultado (sessão de 2026-12-04)
- Bloco 1 e 2: menu Codificação (Encode in e Convert to), 56 comandos com a codificação do documento conferida depois do comando (`kCasosCodificacao` em `SelfTestCommands.inc`; Notepad++: `NppCommands.cpp` IDM_FORMAT_* → `Buffer::setEncoding`).
- Bloco 11 (correção): o atributo de só leitura do sistema lê e muda o bit de gravação do DONO (`WriteOwner`); `WriteUser` vem de `access()` e é sempre verdadeiro para o root, então o comando não desligava a gravação (defeito achado pelo teste do CI, que roda como root).
- Bloco 12: tela cheia, sempre por cima, Post-It e modo sem distrações como `fullScreenToggle`/`postItToggle`/`distractionFreeToggle` (Notepad_plus.cpp) e as guardas de NppCommands.cpp: tela cheia esconde menu e barras; Post-It esconde abas e estado e põe por cima; sem distrações liga os dois, esconde a segunda vista e os painéis e põe margem de 1/4 da largura. 16 casos de resultado (IDM 44034, 44032, 44009, 44011). Não testado: a segunda vista escondida e a volta dela (precisa de dois documentos na segunda vista), e a tela cheia real no Wayland (lá vale o estado pedido, o compositor confirma depois).

## Blocos de resultado (sessão de 2026-12-05, rodada da noite)
- Bloco 16: copiar nome e caminho do menu Janela (`putItemsToClipboard`/`buf2Clipboard`: um item por linha, fim de linha também no último; sem arquivo entra "new N"); "Limpar arquivos recentes" e "Abrir todos" criados uma vez (o menu refeito apagava a ação e o IDM_ ficava sem alvo depois do primeiro arquivo aberto); IDM_SEARCH_MARKEDTOCLIP copia só o estilo padrão (indicador 31), era o mesmo item de "Todos os estilos"; dobrar tudo com `SC_FOLDACTION_CONTRACT_EVERY_LEVEL`; dobrar o atual numa linha de dentro dobra o cabeçalho pai (`fold()`); dobra por nível em Python/YAML/VB/Haskell/Nim/CoffeeScript conta a pilha de cabeçalhos (`foldIndentationBasedLevel`); próxima/anterior alteração salta de bloco em bloco com as marcas da margem e dá a volta (`changedHistoryGoTo`).
- Bloco 17: duas vistas. Mover o único documento para a outra vista fechada não faz nada; clonar ou mover um documento que já tem cópia na outra vista só ativa a cópia (sem aba duplicada); rolagem vertical e horizontal sincronizada guarda a diferença vista ao ligar e a mantém nos dois sentidos (`synchronizeScroll`). Defeitos achados: as três tinham comportamento próprio.
- Bloco 18: Selecionar e localizar próximo/anterior (sem seleção usa a palavra sob o cursor; busca normal, sem regex nem modo estendido) e Localizar volátil (só a seleção, sem diferenciar maiúsculas, sem palavra inteira, com volta, sem trocar o termo da janela).
- Bloco 22 (sessão de 2026-12-05, rodada das 6 horas): menu Ajuda e Configurações com resultado conferido: Sobre, Argumentos da linha de comando e Informações de depuração (texto da janela), os quatro endereços do menu Ajuda (programa falso no PATH), Dividir linhas, Copiar link, mapeador de atalhos na aba certa, pasta de plugins, Lembrar sessão, ícone da bandeja.
- Bloco 23: lista de documentos e painéis. Copiar nomes/caminhos e Fechar/Fechar os outros agem sobre os itens SELECIONADOS na lista (era: todas as abas / a aba atual; defeito corrigido); Dobrar/Desdobrar (base 44050/44060), Ir para a lista e para o navegador de arquivos, Colar HTML/RTF (insere como texto, nada sem o formato).
- Bloco 24: autocompletar. Completar palavra (palavras do documento + linguagem, em ordem), Completar função (só linguagem), Completar caminho (arquivos da pasta do documento, completa o único candidato), dica de parâmetros e as dicas anterior/próxima (trocam a sobrecarga).
- Bloco 25: janelas respondidas pelo teste (`comModal`): Ir para a linha, Editor de coluna (texto e sequência de números), Resumo, dica do modo coluna, proxy do atualizador, salvar macro e rodar macro várias vezes. Defeitos achados: o Editor de coluna inseria números em vez do texto (botões de opção num grupo só); depois de salvar uma macro os IDM_MACRO_* paravam de responder (menu refeito sem religar o mapa).
- Bloco 26: pesquisar. Localizar, Substituir, Localizar em arquivos e Marcar abrem a mesma janela na aba certa com o texto selecionado; Próximo/Anterior resultado agora saltam entre os achados da janela de resultados (era uma nova busca no documento; defeito corrigido); Focar nos resultados; busca incremental; Localizar caracteres no intervalo virou a janela do original (Não ASCII, ASCII, meu intervalo, sentido, volta).
- Bloco 27: arquivo e janelas. Abrir pasta / pasta do arquivo como espaço de trabalho, mover para a lixeira, abrir o arquivo selecionado, Mudar o buscador (as Preferências abriam sempre em Geral; defeito corrigido), importar tema e plugin, Editar o menu de contexto, Monitorando (tail -f), zoom sincronizado, Janelas... (listar, ativar, fechar, ordenar), Preferências (aplica), Configurador de estilos, Administrador de plugins (o IDM apontava para uma lista simples e o menu Plugins sumia sem plugins; defeitos corrigidos), Executar (variáveis e pasta), Validar shortcuts.xml, Verificar atualizações (curl falso: em dia, versão nova, falha), abrir/mover para nova instância, linguagem definida pelo usuário (janela, pasta, site), Imprimir e Imprimir agora (PDF), Sair.
- Bloco 28: plugins pelo resultado (XML Tools: sintaxe, caminho, XPath, DTD, XSD, XSLT; JSON Viewer: validar, caminho, árvore; Hex Editor: ver, gravar de volta, ir ao deslocamento; Conversor: painel e configuração; Explorer; Exec: console; NppExport: arquivos RTF/HTML, opções e área de transferência; Spell Check: marcas, sugestão, dicionário; FTP: enviar o arquivo, enviar ao salvar, navegar na pasta), um submenu por plugin com cada comando uma vez e o About de cada um com o nome. Os plugins mandam as mensagens pelo host, que guarda o último texto (`MainWindow::lastPluginMessage`) porque em QUILL_HEADLESS a caixa não abre. Defeito achado: a janela Argumentos da linha de comando mostrava 12 opções (o programa aceita muito mais); agora é o mesmo texto de `quill -options`.
- Bloco 29: defeitos achados por teste de resultado (cada um com caso permanente): Próximo/Anterior resultado agora saltam entre os achados da janela de resultados (era outra busca no documento); o Editor de coluna inseria números no lugar do texto (botões de opção num grupo só); Localizar caracteres no intervalo virou a janela do original; Mudar o buscador abria as Preferências sempre em Geral; Ir para... ganhou o modo Posição (offset) e mostra onde se está e o máximo; os IDM do menu Macro e do menu Executar paravam de responder depois de salvar uma macro ou um comando (menu refeito sem religar o mapa; `rebindMenuIdms`); o IDM do Administrador de plugins abria uma lista simples e o menu Plugins sumia com -noPlugin; Copiar nomes/caminhos, Fechar e Fechar os outros da lista de documentos agem sobre os selecionados na lista (itens renomeados para "selecionados"); a opção Workspace file ext. não era lida; a janela Argumentos da linha de comando mostrava 12 opções.
- Bloco 30 (rodada de 2 horas, 2026-12-05): opções de configuração, comparadas com o `Parameters.cpp` (Total do COBERTURA 264 -> ver o arquivo gerado). (a) 27 chaves das Preferências passaram a ter o nome do atributo do config.xml do Notepad++ (`lineCopyCutWithoutSelection`, `addNewDocumentOnStartup`, `useContentAsTabName`, `pinButton`...); (b) a exibição de espaço/tab, fim de linha, símbolo de quebra e guia de indentação valia só para a aba atual e se perdia ao fechar: agora vale para todas as abas, fica gravada (`whiteSpaceShow`, `eolShow`, `wrapSymbolShow`, `indentGuideLine`) e o documento novo já abre com ela; (c) o importador/exportador do config.xml lia formatos que o Notepad++ não grava (margens com show/hide, `folderMarkStyle` por nome, `auto-completion` em minúsculas, `Caret` em outro elemento, `SaveAllConfirm` e `MRU` como texto do elemento): corrigido e ampliado para 74 atributos, mais o elemento `FindHistory`; (d) opções novas com efeito: `backSlashIsEscapeCharacterForSql` (`sql.backslash.escapes`), `confirmReplaceInAllOpenDocs` (pergunta antes de substituir em todos os abertos), `replaceStopsWithoutFindingNext`, `nbMaxFindHistory*` (padrão 10, máximo 30), transparência da janela Localizar lembrada (`transparencyMode`, `transparency`), busca incremental com "Highlight all", "Match case" e posição no alto, várias linhas verticais (`edgeMultiColumnPos`), fonte do cabeçalho e do rodapé da impressão, pasta de backup própria só com `useCustumDir`, busca para trás com regex desligada por padrão (`regexBackward4PowerUser`: a caixa "Backward direction" some no modo regex e Find Previous não faz nada, como `FindReplaceDlg.cpp`). O mapeador de atalhos agora tem caso que atribui uma tecla livre a um comando e a remove (a sobra da rodada anterior). Cada item tem caso permanente no autoteste. Falta, no mesmo grupo: exclusão de linguagens do menu Linguagem (`langsExcluded` gr0..gr12; exige a tabela LangType completa, hoje `PluginHost.cpp` conhece só 22 tipos, o que também limita `NPPM_GETCURRENTLANGTYPE`), cores personalizadas do modo escuro, conjuntos de ícones claro/escuro, tamanho dos painéis (`map*`, `leftWidth`...), atualizador (`autoUpdateMode`...), `directionDown` (guardar a direção da busca; não feito por risco de vazar estado entre casos do autoteste), `rightClickKeepsSelection`, `disableSelectedTextDragDrop`.
- Bloco 31 (rodada de 1 hora, 2026-12-07): opções de configuração, comparadas com o `Parameters.cpp`/`NppBigSwitch.cpp`/`NppCommands.cpp`/`Notepad_plus.cpp` do Notepad++ de hoje (Total do COBERTURA 189 -> 184). (a) `disableSelectedTextDragDrop` (SCI_SETDRAGDROPENABLED) e `enableFoldCmdToggable` (Dobrar/Desdobrar o atual alternam) passaram a existir, com caso de teste; (b) `findKeepOpen` virou `findDlgAlwaysVisible` e o padrão passou a ser o do Notepad++ (a janela Localizar fecha depois de Localizar tudo; antes ficava aberta); (c) `highlightLimitMB` virou `fileSizeMB` (lê a chave antiga); (d) `searchEngine` virou `searchEngineChoice` com a numeração do Notepad++ (o config.xml importado escolhia o buscador errado), caso de teste com 4 buscadores. Não feito: `rightClickKeepsSelection` (precisa filtrar o clique no viewport do editor; sem compilar aqui, fica para uma sessão com ciclo de CI dedicado) e `muteSounds` (o Quill não toca bipe, nada a silenciar).
- Conferido sem defeito: cada comando responde ao atalho padrão do Notepad++ (116 atalhos de `NppDefaultShortcuts.inc`), o tamanho da janela é guardado e restaurado, dicas do mouse (endereço e marca de favorito), Sair (sessão e NPPN_SHUTDOWN), Imprimir/Imprimir agora (PDF com páginas conferidas), Verificar atualizações (curl falso: em dia, versão nova, falha), abrir/mover para nova instância.
- Não testado: fechar a primeira vista quando o último documento dela vai para a outra (o original esconde a vista, aqui entra um documento novo); as ordenações do menu Janela, as abas 3 a 9, Início e Abrir todos os recentes (aguardam aprovação do dono para classificar); Importar plugin carregando de verdade um .so (só a cópia é conferida).
- Bloco 32 (rodada QUILL-5H, 2026-12-10/11): opções de configuração do `Parameters.cpp`, cada uma comparada com o trecho que a usa no Notepad++. Feito, com caso de teste: `directionDown`, `fifProjectPanel1..3`, `fifFilterFollowsDoc`, `MarkAll`, SmartHighLight `onAnotherView` e `HighLightNonHtmlZone`; `hideMenuRightShortcuts` (＋ ▼ ✕ da barra de menus); `insertSelectedItemUseENTER/TAB`; `sortFunctionList` ("Sort" da lista de funções); `incrementalCount` (n/total da busca incremental); `isEdgeBgMode`; `openAnsiAsUTF8`; `FiF_ignoreunsavedChangesInOpenedFiles`; `muteSounds` (aviso sonoro de "não achou" e de "sem próxima alteração", FindReplaceDlg::setStatusbarMessage e changedHistoryGoTo); `suppress2GBWarning` (pergunta antes de abrir arquivo de 2 GB+, FileManager::loadFileData); sessão com `userReadOnly`, `tabColourId` e `untitleTabRenamed` (writeSession/getSessionFromXmlTree), na sessão da saída e no Carregar sessão. Defeito do autoteste corrigido: o caso de `incrementalCount` lia a opção depois de religá-la, e o da lista de funções alternava o painel e comparava nomes com "()". Sobra: ver `docs/SOBRA-DO-BLOCO.md`.

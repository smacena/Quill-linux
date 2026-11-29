# Cobertura medida do Quill

> **Resumo em linguagem simples.** Faltam **609 itens** para o Quill ficar completo pela definição do dono: **278 de código** e **331 de teste** (se sobrepõem, então o real é igual ou menor). Hoje **180 de 503 comandos de menu** têm o resultado conferido contra o Notepad++. O programa estará completo quando este arquivo mostrar **0** (seção 6); o que este arquivo não mede está na seção 8.

Gerado pelo CI (`tools/gen_cobertura.py`) a partir do que o autoteste e os cenários mediram nesta execução. Não editar à mão. Onde há texto de classificação (motivos, precondições) ele é escrito à mão e está dito; os números são contagens.

- Data: 2026-11-29
- Autoteste: **730 verificações passaram**, 0 falharam
- Ambiente do autoteste: `plataforma=offscreen teclados=0 janela_ativa=1 area_ida_volta=1`

## Números

| Medida | Valor |
|---|---|
| Itens da lista (folhas do menu do Notepad++ mais IDMs ligados sem folha própria) | 503 |
| ... com IDM ligado (comandos distintos) | 503 |
| ... sem IDM (dinâmicos, de plugin, de lista, de barra) | 0 |
| Comandos distintos em (a) resultado conferido | 180 |
| Comandos distintos em (b) só disparado sem quebrar | 290 |
| Comandos distintos em (c) pulado, desligado ou sem ação | 33 |
| Disparados sem efeito observável | 157 |
| ... classificados | 155 |
| ... NÃO classificados | 2 |
| Cenários sem teste nesta execução | 1 |
| Testes de área de transferência aceitos como não aplicáveis no Wayland | 15 |

## 1. Todos os comandos de menu

Estado: **(a)** resultado conferido contra o código do Notepad++ (só conta o que passa pelas tabelas `SelfTestCommands.inc`, pelo bloco de estados e pelos comandos de linguagem; testes antigos que conferem resultado chamando a ação pelo nome NÃO são atribuídos aqui, então (a) é um piso); **(b)** só disparado sem quebrar; **(c)** pulado, desligado ou sem ação.

| IDM | Item no Notepad++ | Estado | Por que não está em (a) | O que um teste de resultado precisaria |
|---|---|---|---|---|
| 41001 IDM_FILE_NEW | File > New | (b) | operação sobre arquivo, aba ou sessão. | arquivo temporário e conferir o conteúdo no disco, as abas e a lista de recentes |
| 41002 IDM_FILE_OPEN | File > Open... | (b) | abre uma janela (o fechador do teste a cancela, então só se sabe que abriu). | preencher os campos da janela, confirmar e conferir o efeito; hoje nada é preenchido |
| 41019 IDM_FILE_OPEN_FOLDER | File > Open Containing Folder > Explorer | (b) | operação sobre arquivo, aba ou sessão. Também não mudou nada observável no documento de teste (ver seção 2). | arquivo temporário e conferir o conteúdo no disco, as abas e a lista de recentes |
| 41020 IDM_FILE_OPEN_CMD | File > Open Containing Folder > cmd | (b) | operação sobre arquivo, aba ou sessão. | arquivo temporário e conferir o conteúdo no disco, as abas e a lista de recentes |
| 41027 IDM_FILEMENU_LASTONE | File > Open Containing Folder > PowerShell | (b) | operação sobre arquivo, aba ou sessão. | arquivo temporário e conferir o conteúdo no disco, as abas e a lista de recentes |
| 41025 IDM_FILE_CONTAININGFOLDERASWORKSPACE | File > Open Containing Folder > Folder as Workspace | (b) | operação sobre arquivo, aba ou sessão. Também não mudou nada observável no documento de teste (ver seção 2). | arquivo temporário e conferir o conteúdo no disco, as abas e a lista de recentes |
| 41023 IDM_FILE_OPEN_DEFAULT_VIEWER | File > Open in Default Viewer | (c) | abre o visualizador padrão | xdg-open falso e conferir o arquivo |
| 41022 IDM_FILE_OPENFOLDERASWORKSPACE | File > Open Folder as Workspace... | (b) | abre uma janela (o fechador do teste a cancela, então só se sabe que abriu). | preencher os campos da janela, confirmar e conferir o efeito; hoje nada é preenchido |
| 41014 IDM_FILE_RELOAD | File > Reload from Disk | (b) | operação sobre arquivo, aba ou sessão. Também não mudou nada observável no documento de teste (ver seção 2). | arquivo temporário e conferir o conteúdo no disco, as abas e a lista de recentes |
| 41006 IDM_FILE_SAVE | File > Save | (b) | operação sobre arquivo, aba ou sessão. | arquivo temporário e conferir o conteúdo no disco, as abas e a lista de recentes |
| 41008 IDM_FILE_SAVEAS | File > Save As... | (b) | abre uma janela (o fechador do teste a cancela, então só se sabe que abriu). | preencher os campos da janela, confirmar e conferir o efeito; hoje nada é preenchido |
| 41015 IDM_FILE_SAVECOPYAS | File > Save a Copy As... | (b) | abre uma janela (o fechador do teste a cancela, então só se sabe que abriu). | preencher os campos da janela, confirmar e conferir o efeito; hoje nada é preenchido |
| 41007 IDM_FILE_SAVEALL | File > Save All | (b) | operação sobre arquivo, aba ou sessão. | arquivo temporário e conferir o conteúdo no disco, as abas e a lista de recentes |
| 41017 IDM_FILE_RENAME | File > Rename... | (b) | abre uma janela (o fechador do teste a cancela, então só se sabe que abriu). Também não mudou nada observável no documento de teste (ver seção 2). | preencher os campos da janela, confirmar e conferir o efeito; hoje nada é preenchido |
| 41003 IDM_FILE_CLOSE | File > Close | (b) | operação sobre arquivo, aba ou sessão. | arquivo temporário e conferir o conteúdo no disco, as abas e a lista de recentes |
| 41004 IDM_FILE_CLOSEALL | File > Close All | (b) | operação sobre arquivo, aba ou sessão. | arquivo temporário e conferir o conteúdo no disco, as abas e a lista de recentes |
| 41005 IDM_FILE_CLOSEALL_BUT_CURRENT | File > Close Multiple Documents > Close All but Active Document | (b) | operação sobre arquivo, aba ou sessão. | arquivo temporário e conferir o conteúdo no disco, as abas e a lista de recentes |
| 41026 IDM_FILE_CLOSEALL_BUT_PINNED | File > Close Multiple Documents > Close All but Pinned Documents | (b) | operação sobre arquivo, aba ou sessão. | arquivo temporário e conferir o conteúdo no disco, as abas e a lista de recentes |
| 41009 IDM_FILE_CLOSEALL_TOLEFT | File > Close Multiple Documents > Close All to the Left | (b) | operação sobre arquivo, aba ou sessão. | arquivo temporário e conferir o conteúdo no disco, as abas e a lista de recentes |
| 41018 IDM_FILE_CLOSEALL_TORIGHT | File > Close Multiple Documents > Close All to the Right | (b) | operação sobre arquivo, aba ou sessão. Também não mudou nada observável no documento de teste (ver seção 2). | arquivo temporário e conferir o conteúdo no disco, as abas e a lista de recentes |
| 41024 IDM_FILE_CLOSEALL_UNCHANGED | File > Close Multiple Documents > Close All Unchanged | (b) | operação sobre arquivo, aba ou sessão. Também não mudou nada observável no documento de teste (ver seção 2). | arquivo temporário e conferir o conteúdo no disco, as abas e a lista de recentes |
| 41016 IDM_FILE_DELETE | File > Move to Recycle Bin | (b) | operação sobre arquivo, aba ou sessão. Também não mudou nada observável no documento de teste (ver seção 2). | arquivo temporário e conferir o conteúdo no disco, as abas e a lista de recentes |
| 41012 IDM_FILE_LOADSESSION | File > Load Session... | (b) | abre uma janela (o fechador do teste a cancela, então só se sabe que abriu). | preencher os campos da janela, confirmar e conferir o efeito; hoje nada é preenchido |
| 41013 IDM_FILE_SAVESESSION | File > Save Session... | (b) | abre uma janela (o fechador do teste a cancela, então só se sabe que abriu). | preencher os campos da janela, confirmar e conferir o efeito; hoje nada é preenchido |
| 41010 IDM_FILE_PRINT | File > Print... | (b) | abre uma janela (o fechador do teste a cancela, então só se sabe que abriu). | preencher os campos da janela, confirmar e conferir o efeito; hoje nada é preenchido |
| 1001 IDM_FILE_PRINTNOW | File > Print Now | (c) | manda para a impressora | fila cups-pdf funcionando no CI e conferir o PDF gerado |
| 41011 IDM_FILE_EXIT | File > Exit | (c) | encerra o programa | chamar o fechamento com documentos limpos e conferir a sessão gravada e o aviso aos plugins (NPPN_SHUTDOWN) |
| 42003 IDM_EDIT_UNDO | Edit > Undo | (a) |  |  |
| 42004 IDM_EDIT_REDO | Edit > Redo | (a) |  |  |
| 42001 IDM_EDIT_CUT | Edit > Cut | (b) | edita texto, linha, área de transferência ou seleção. | entrada e saída esperadas, comparadas com o código do Notepad++ (SelfTestCommands.inc) |
| 42002 IDM_EDIT_COPY | Edit > Copy | (a) |  |  |
| 42005 IDM_EDIT_PASTE | Edit > Paste | (a) |  |  |
| 42006 IDM_EDIT_DELETE | Edit > Delete | (a) |  |  |
| 42007 IDM_EDIT_SELECTALL | Edit > Select All | (a) |  |  |
| 42020 IDM_EDIT_BEGINENDSELECT | Edit > Begin/End Select | (b) | edita texto, linha, área de transferência ou seleção. Também não mudou nada observável no documento de teste (ver seção 2). | entrada e saída esperadas, comparadas com o código do Notepad++ (SelfTestCommands.inc) |
| 42089 IDM_EDIT_BEGINENDSELECT_COLUMNMODE | Edit > Begin/End Select in Column Mode | (b) | edita texto, linha, área de transferência ou seleção. | entrada e saída esperadas, comparadas com o código do Notepad++ (SelfTestCommands.inc) |
| 42084 IDM_EDIT_INSERT_DATETIME_SHORT | Edit > Insert > Date Time (short) | (b) | edita texto, linha, área de transferência ou seleção. | entrada e saída esperadas, comparadas com o código do Notepad++ (SelfTestCommands.inc) |
| 42085 IDM_EDIT_INSERT_DATETIME_LONG | Edit > Insert > Date Time (long) | (b) | edita texto, linha, área de transferência ou seleção. | entrada e saída esperadas, comparadas com o código do Notepad++ (SelfTestCommands.inc) |
| 42086 IDM_EDIT_INSERT_DATETIME_CUSTOMIZED | Edit > Insert > Date Time (customized) | (b) | edita texto, linha, área de transferência ou seleção. | entrada e saída esperadas, comparadas com o código do Notepad++ (SelfTestCommands.inc) |
| 42029 IDM_EDIT_FULLPATHTOCLIP | Edit > Copy to Clipboard > Copy Current Full File path | (b) | edita texto, linha, área de transferência ou seleção. | entrada e saída esperadas, comparadas com o código do Notepad++ (SelfTestCommands.inc) |
| 42030 IDM_EDIT_FILENAMETOCLIP | Edit > Copy to Clipboard > Copy Current Filename | (a) |  |  |
| 42031 IDM_EDIT_CURRENTDIRTOCLIP | Edit > Copy to Clipboard > Copy Current Dir. Path | (b) | edita texto, linha, área de transferência ou seleção. Também não mudou nada observável no documento de teste (ver seção 2). | entrada e saída esperadas, comparadas com o código do Notepad++ (SelfTestCommands.inc) |
| 42087 IDM_EDIT_COPY_ALL_NAMES | Edit > Copy to Clipboard > Copy All Filenames | (b) | edita texto, linha, área de transferência ou seleção. | entrada e saída esperadas, comparadas com o código do Notepad++ (SelfTestCommands.inc) |
| 42088 IDM_EDIT_COPY_ALL_PATHS | Edit > Copy to Clipboard > Copy All File Paths | (b) | edita texto, linha, área de transferência ou seleção. | entrada e saída esperadas, comparadas com o código do Notepad++ (SelfTestCommands.inc) |
| 42008 IDM_EDIT_INS_TAB | Edit > Indent > Increase Line Indent | (a) |  |  |
| 42009 IDM_EDIT_RMV_TAB | Edit > Indent > Decrease Line Indent | (a) |  |  |
| 42016 IDM_EDIT_UPPERCASE | Edit > Convert Case to > UPPERCASE | (a) |  |  |
| 42017 IDM_EDIT_LOWERCASE | Edit > Convert Case to > lowercase | (a) |  |  |
| 42067 IDM_EDIT_PROPERCASE_FORCE | Edit > Convert Case to > Proper Case | (a) |  |  |
| 42068 IDM_EDIT_PROPERCASE_BLEND | Edit > Convert Case to > Proper Case (blend) | (a) |  |  |
| 42069 IDM_EDIT_SENTENCECASE_FORCE | Edit > Convert Case to > Sentence case | (a) |  |  |
| 42070 IDM_EDIT_SENTENCECASE_BLEND | Edit > Convert Case to > Sentence case (blend) | (a) |  |  |
| 42071 IDM_EDIT_INVERTCASE | Edit > Convert Case to > iNVERT cASE | (a) |  |  |
| 42072 IDM_EDIT_RANDOMCASE | Edit > Convert Case to > ranDOm CasE | (b) | edita texto, linha, área de transferência ou seleção. | entrada e saída esperadas, comparadas com o código do Notepad++ (SelfTestCommands.inc) |
| 42010 IDM_EDIT_DUP_LINE | Edit > Line Operations > Duplicate Current Line | (a) |  |  |
| 42079 IDM_EDIT_REMOVE_ANY_DUP_LINES | Edit > Line Operations > Remove Duplicate Lines | (a) |  |  |
| 42077 IDM_EDIT_REMOVE_CONSECUTIVE_DUP_LINES | Edit > Line Operations > Remove Consecutive Duplicate Lines | (a) |  |  |
| 42012 IDM_EDIT_SPLIT_LINES | Edit > Line Operations > Split Lines | (b) | edita texto, linha, área de transferência ou seleção. Também não mudou nada observável no documento de teste (ver seção 2). | entrada e saída esperadas, comparadas com o código do Notepad++ (SelfTestCommands.inc) |
| 42013 IDM_EDIT_JOIN_LINES | Edit > Line Operations > Join Lines | (a) |  |  |
| 42014 IDM_EDIT_LINE_UP | Edit > Line Operations > Move Up Current Line | (a) |  |  |
| 42015 IDM_EDIT_LINE_DOWN | Edit > Line Operations > Move Down Current Line | (a) |  |  |
| 42055 IDM_EDIT_REMOVEEMPTYLINES | Edit > Line Operations > Remove Empty Lines | (a) |  |  |
| 42056 IDM_EDIT_REMOVEEMPTYLINESWITHBLANK | Edit > Line Operations > Remove Empty Lines (Containing Blank characters) | (a) |  |  |
| 42057 IDM_EDIT_BLANKLINEABOVECURRENT | Edit > Line Operations > Insert Blank Line Above Current | (a) |  |  |
| 42058 IDM_EDIT_BLANKLINEBELOWCURRENT | Edit > Line Operations > Insert Blank Line Below Current | (a) |  |  |
| 42083 IDM_EDIT_SORTLINES_REVERSE_ORDER | Edit > Line Operations > Reverse Line Order | (a) |  |  |
| 42078 IDM_EDIT_SORTLINES_RANDOMLY | Edit > Line Operations > Randomize Line Order | (b) | edita texto, linha, área de transferência ou seleção. | entrada e saída esperadas, comparadas com o código do Notepad++ (SelfTestCommands.inc) |
| 42059 IDM_EDIT_SORTLINES_LEXICOGRAPHIC_ASCENDING | Edit > Line Operations > Sort Lines Lexicographically Ascending | (a) |  |  |
| 42080 IDM_EDIT_SORTLINES_LEXICO_CASE_INSENS_ASCENDING | Edit > Line Operations > Sort Lines Lex. Ascending Ignoring Case | (a) |  |  |
| 42100 IDM_EDIT_SORTLINES_LOCALE_ASCENDING | Edit > Line Operations > Sort Lines In Locale Order Ascending | (a) |  |  |
| 42061 IDM_EDIT_SORTLINES_INTEGER_ASCENDING | Edit > Line Operations > Sort Lines As Integers Ascending | (a) |  |  |
| 42063 IDM_EDIT_SORTLINES_DECIMALCOMMA_ASCENDING | Edit > Line Operations > Sort Lines As Decimals (Comma) Ascending | (a) |  |  |
| 42065 IDM_EDIT_SORTLINES_DECIMALDOT_ASCENDING | Edit > Line Operations > Sort Lines As Decimals (Dot) Ascending | (a) |  |  |
| 42104 IDM_EDIT_SORTLINES_LENGTH_ASCENDING | Edit > Line Operations > Sort Lines By Length Ascending | (a) |  |  |
| 42060 IDM_EDIT_SORTLINES_LEXICOGRAPHIC_DESCENDING | Edit > Line Operations > Sort Lines Lexicographically Descending | (a) |  |  |
| 42081 IDM_EDIT_SORTLINES_LEXICO_CASE_INSENS_DESCENDING | Edit > Line Operations > Sort Lines Lex. Descending Ignoring Case | (a) |  |  |
| 42101 IDM_EDIT_SORTLINES_LOCALE_DESCENDING | Edit > Line Operations > Sort Lines In Locale Order Descending | (a) |  |  |
| 42062 IDM_EDIT_SORTLINES_INTEGER_DESCENDING | Edit > Line Operations > Sort Lines As Integers Descending | (a) |  |  |
| 42064 IDM_EDIT_SORTLINES_DECIMALCOMMA_DESCENDING | Edit > Line Operations > Sort Lines As Decimals (Comma) Descending | (a) |  |  |
| 42066 IDM_EDIT_SORTLINES_DECIMALDOT_DESCENDING | Edit > Line Operations > Sort Lines As Decimals (Dot) Descending | (a) |  |  |
| 42105 IDM_EDIT_SORTLINES_LENGTH_DESCENDING | Edit > Line Operations > Sort Lines By Length Descending | (a) |  |  |
| 42022 IDM_EDIT_BLOCK_COMMENT | Edit > Comment/Uncomment > Toggle Single Line Comment | (a) |  |  |
| 42035 IDM_EDIT_BLOCK_COMMENT_SET | Edit > Comment/Uncomment > Single Line Comment | (a) |  |  |
| 42036 IDM_EDIT_BLOCK_UNCOMMENT | Edit > Comment/Uncomment > Single Line Uncomment | (a) |  |  |
| 42023 IDM_EDIT_STREAM_COMMENT | Edit > Comment/Uncomment > Block Comment | (a) |  |  |
| 42047 IDM_EDIT_STREAM_UNCOMMENT | Edit > Comment/Uncomment > Block Uncomment | (a) |  |  |
| 50000 IDM_EDIT_AUTOCOMPLETE | Edit > Auto-Completion > Function Completion | (b) | edita texto, linha, área de transferência ou seleção. | entrada e saída esperadas, comparadas com o código do Notepad++ (SelfTestCommands.inc) |
| 50001 IDM_EDIT_AUTOCOMPLETE_CURRENTFILE | Edit > Auto-Completion > Word Completion | (b) | edita texto, linha, área de transferência ou seleção. Também não mudou nada observável no documento de teste (ver seção 2). | entrada e saída esperadas, comparadas com o código do Notepad++ (SelfTestCommands.inc) |
| 50002 IDM_EDIT_FUNCCALLTIP | Edit > Auto-Completion > Function Parameters Hint | (b) | edita texto, linha, área de transferência ou seleção. Também não mudou nada observável no documento de teste (ver seção 2). | entrada e saída esperadas, comparadas com o código do Notepad++ (SelfTestCommands.inc) |
| 50010 IDM_EDIT_FUNCCALLTIP_PREVIOUS | Edit > Auto-Completion > Function Parameters Previous Hint | (b) | edita texto, linha, área de transferência ou seleção. Também não mudou nada observável no documento de teste (ver seção 2). | entrada e saída esperadas, comparadas com o código do Notepad++ (SelfTestCommands.inc) |
| 50011 IDM_EDIT_FUNCCALLTIP_NEXT | Edit > Auto-Completion > Function Parameters Next Hint | (b) | edita texto, linha, área de transferência ou seleção. Também não mudou nada observável no documento de teste (ver seção 2). | entrada e saída esperadas, comparadas com o código do Notepad++ (SelfTestCommands.inc) |
| 50006 IDM_EDIT_AUTOCOMPLETE_PATH | Edit > Auto-Completion > Path Completion | (b) | edita texto, linha, área de transferência ou seleção. Também não mudou nada observável no documento de teste (ver seção 2). | entrada e saída esperadas, comparadas com o código do Notepad++ (SelfTestCommands.inc) |
| 45001 IDM_FORMAT_TODOS | Edit > EOL Conversion > Windows (CR LF) | (a) |  |  |
| 45002 IDM_FORMAT_TOUNIX | Edit > EOL Conversion > Unix (LF) | (a) |  |  |
| 45003 IDM_FORMAT_TOMAC | Edit > EOL Conversion > Macintosh (CR) | (a) |  |  |
| 42024 IDM_EDIT_TRIMTRAILING | Edit > Blank Operations > Trim Trailing Space | (a) |  |  |
| 42042 IDM_EDIT_TRIMLINEHEAD | Edit > Blank Operations > Trim Leading Space | (a) |  |  |
| 42043 IDM_EDIT_TRIM_BOTH | Edit > Blank Operations > Trim Leading and Trailing Space | (a) |  |  |
| 42044 IDM_EDIT_EOL2WS | Edit > Blank Operations > EOL to Space | (b) | edita texto, linha, área de transferência ou seleção. | entrada e saída esperadas, comparadas com o código do Notepad++ (SelfTestCommands.inc) |
| 42045 IDM_EDIT_TRIMALL | Edit > Blank Operations > Trim both and EOL to Space | (b) | edita texto, linha, área de transferência ou seleção. | entrada e saída esperadas, comparadas com o código do Notepad++ (SelfTestCommands.inc) |
| 42046 IDM_EDIT_TAB2SW | Edit > Blank Operations > TAB to Space | (a) |  |  |
| 42054 IDM_EDIT_SW2TAB_ALL | Edit > Blank Operations > Space to TAB (All) | (a) |  |  |
| 42053 IDM_EDIT_SW2TAB_LEADING | Edit > Blank Operations > Space to TAB (Leading) | (a) |  |  |
| 42038 IDM_EDIT_PASTE_AS_HTML | Edit > Paste Special > Paste HTML Content | (b) | edita texto, linha, área de transferência ou seleção. Também não mudou nada observável no documento de teste (ver seção 2). | entrada e saída esperadas, comparadas com o código do Notepad++ (SelfTestCommands.inc) |
| 42039 IDM_EDIT_PASTE_AS_RTF | Edit > Paste Special > Paste RTF Content | (b) | edita texto, linha, área de transferência ou seleção. Também não mudou nada observável no documento de teste (ver seção 2). | entrada e saída esperadas, comparadas com o código do Notepad++ (SelfTestCommands.inc) |
| 42048 IDM_EDIT_COPY_BINARY | Edit > Paste Special > Copy Binary Content | (b) | edita texto, linha, área de transferência ou seleção. Também não mudou nada observável no documento de teste (ver seção 2). | entrada e saída esperadas, comparadas com o código do Notepad++ (SelfTestCommands.inc) |
| 42049 IDM_EDIT_CUT_BINARY | Edit > Paste Special > Cut Binary Content | (b) | edita texto, linha, área de transferência ou seleção. | entrada e saída esperadas, comparadas com o código do Notepad++ (SelfTestCommands.inc) |
| 42050 IDM_EDIT_PASTE_BINARY | Edit > Paste Special > Paste Binary Content | (b) | edita texto, linha, área de transferência ou seleção. | entrada e saída esperadas, comparadas com o código do Notepad++ (SelfTestCommands.inc) |
| 42073 IDM_EDIT_OPENSELECTEDFILETOEDIT | Edit > On Selection > Open File | (c) | abre arquivo com o caminho selecionado | arquivo temporário com o caminho selecionado e conferir a aba aberta |
| 42074 IDM_EDIT_OPENSELECTEDFILEFOLDERINEXPLORER | Edit > On Selection > Open Containing Folder in Explorer | (c) | abre o gerenciador de arquivos | xdg-open falso e conferir a pasta |
| 42106 IDM_EDIT_REDACT_SELECTION | Edit > On Selection > Redact Selection █ (Shift: ●) | (b) | edita texto, linha, área de transferência ou seleção. | entrada e saída esperadas, comparadas com o código do Notepad++ (SelfTestCommands.inc) |
| 42075 IDM_EDIT_SEARCHONINTERNET | Edit > On Selection > Search on Internet | (c) | abre o navegador com o texto selecionado | xdg-open falso e conferir a URL montada com o motor de busca configurado |
| 42076 IDM_EDIT_CHANGESEARCHENGINE | Edit > On Selection > Change Search Engine... | (b) | abre uma janela (o fechador do teste a cancela, então só se sabe que abriu). | preencher os campos da janela, confirmar e conferir o efeito; hoje nada é preenchido |
| 42090 IDM_EDIT_MULTISELECTALL | Edit > Multi-select All > Ignore Case  Whole Word | (b) | edita texto, linha, área de transferência ou seleção. Também não mudou nada observável no documento de teste (ver seção 2). | entrada e saída esperadas, comparadas com o código do Notepad++ (SelfTestCommands.inc) |
| 42091 IDM_EDIT_MULTISELECTALLMATCHCASE | Edit > Multi-select All > Match Case Only | (b) | edita texto, linha, área de transferência ou seleção. Também não mudou nada observável no documento de teste (ver seção 2). | entrada e saída esperadas, comparadas com o código do Notepad++ (SelfTestCommands.inc) |
| 42092 IDM_EDIT_MULTISELECTALLWHOLEWORD | Edit > Multi-select All > Match Whole Word Only | (b) | edita texto, linha, área de transferência ou seleção. Também não mudou nada observável no documento de teste (ver seção 2). | entrada e saída esperadas, comparadas com o código do Notepad++ (SelfTestCommands.inc) |
| 42093 IDM_EDIT_MULTISELECTALLMATCHCASEWHOLEWORD | Edit > Multi-select All > Match Case  Whole Word | (b) | edita texto, linha, área de transferência ou seleção. Também não mudou nada observável no documento de teste (ver seção 2). | entrada e saída esperadas, comparadas com o código do Notepad++ (SelfTestCommands.inc) |
| 42094 IDM_EDIT_MULTISELECTNEXT | Edit > Multi-select Next > Ignore Case  Whole Word | (b) | edita texto, linha, área de transferência ou seleção. Também não mudou nada observável no documento de teste (ver seção 2). | entrada e saída esperadas, comparadas com o código do Notepad++ (SelfTestCommands.inc) |
| 42095 IDM_EDIT_MULTISELECTNEXTMATCHCASE | Edit > Multi-select Next > Match Case Only | (b) | edita texto, linha, área de transferência ou seleção. Também não mudou nada observável no documento de teste (ver seção 2). | entrada e saída esperadas, comparadas com o código do Notepad++ (SelfTestCommands.inc) |
| 42096 IDM_EDIT_MULTISELECTNEXTWHOLEWORD | Edit > Multi-select Next > Match Whole Word Only | (b) | edita texto, linha, área de transferência ou seleção. Também não mudou nada observável no documento de teste (ver seção 2). | entrada e saída esperadas, comparadas com o código do Notepad++ (SelfTestCommands.inc) |
| 42097 IDM_EDIT_MULTISELECTNEXTMATCHCASEWHOLEWORD | Edit > Multi-select Next > Match Case  Whole Word | (b) | edita texto, linha, área de transferência ou seleção. Também não mudou nada observável no documento de teste (ver seção 2). | entrada e saída esperadas, comparadas com o código do Notepad++ (SelfTestCommands.inc) |
| 42098 IDM_EDIT_MULTISELECTUNDO | Edit > Undo the Latest Added Multi-Select | (b) | edita texto, linha, área de transferência ou seleção. Também não mudou nada observável no documento de teste (ver seção 2). | entrada e saída esperadas, comparadas com o código do Notepad++ (SelfTestCommands.inc) |
| 42099 IDM_EDIT_MULTISELECTSSKIP | Edit > Skip Current  Go to Next Multi-select | (b) | edita texto, linha, área de transferência ou seleção. Também não mudou nada observável no documento de teste (ver seção 2). | entrada e saída esperadas, comparadas com o código do Notepad++ (SelfTestCommands.inc) |
| 42037 IDM_EDIT_COLUMNMODETIP | Edit > Column Mode... | (b) | abre uma janela (o fechador do teste a cancela, então só se sabe que abriu). | preencher os campos da janela, confirmar e conferir o efeito; hoje nada é preenchido |
| 42034 IDM_EDIT_COLUMNMODE | Edit > Column Editor... | (b) | abre uma janela (o fechador do teste a cancela, então só se sabe que abriu). | preencher os campos da janela, confirmar e conferir o efeito; hoje nada é preenchido |
| 42051 IDM_EDIT_CHAR_PANEL | Edit > Character Panel | (b) | edita texto, linha, área de transferência ou seleção. | entrada e saída esperadas, comparadas com o código do Notepad++ (SelfTestCommands.inc) |
| 42052 IDM_EDIT_CLIPBOARDHISTORY_PANEL | Edit > Clipboard History | (b) | edita texto, linha, área de transferência ou seleção. | entrada e saída esperadas, comparadas com o código do Notepad++ (SelfTestCommands.inc) |
| 42028 IDM_EDIT_TOGGLEREADONLY | Edit > Read-Only in Notepad++ > Read-Only on Current Document | (a) |  |  |
| 42102 IDM_EDIT_SETREADONLYFORALLDOCS | Edit > Read-Only in Notepad++ > Read-Only for All Documents | (b) | edita texto, linha, área de transferência ou seleção. | entrada e saída esperadas, comparadas com o código do Notepad++ (SelfTestCommands.inc) |
| 42103 IDM_EDIT_CLEARREADONLYFORALLDOCS | Edit > Read-Only in Notepad++ > Clear Read-Only for All Documents | (b) | edita texto, linha, área de transferência ou seleção. Também não mudou nada observável no documento de teste (ver seção 2). | entrada e saída esperadas, comparadas com o código do Notepad++ (SelfTestCommands.inc) |
| 42033 IDM_EDIT_TOGGLESYSTEMREADONLY | Edit > Read-Only Attribute in Windows | (b) | edita texto, linha, área de transferência ou seleção. Também não mudou nada observável no documento de teste (ver seção 2). | entrada e saída esperadas, comparadas com o código do Notepad++ (SelfTestCommands.inc) |
| 43001 IDM_SEARCH_FIND | Search > Find... | (b) | abre uma janela (o fechador do teste a cancela, então só se sabe que abriu). | preencher os campos da janela, confirmar e conferir o efeito; hoje nada é preenchido |
| 43013 IDM_SEARCH_FINDINFILES | Search > Find in Files... | (b) | abre uma janela (o fechador do teste a cancela, então só se sabe que abriu). Também não mudou nada observável no documento de teste (ver seção 2). | preencher os campos da janela, confirmar e conferir o efeito; hoje nada é preenchido |
| 43002 IDM_SEARCH_FINDNEXT | Search > Find Next | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43010 IDM_SEARCH_FINDPREV | Search > Find Previous | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43048 IDM_SEARCH_SETANDFINDNEXT | Search > Select and Find Next | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43049 IDM_SEARCH_SETANDFINDPREV | Search > Select and Find Previous | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43014 IDM_SEARCH_VOLATILE_FINDNEXT | Search > Find (Volatile) Next | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43015 IDM_SEARCH_VOLATILE_FINDPREV | Search > Find (Volatile) Previous | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43003 IDM_SEARCH_REPLACE | Search > Replace... | (b) | abre uma janela (o fechador do teste a cancela, então só se sabe que abriu). Também não mudou nada observável no documento de teste (ver seção 2). | preencher os campos da janela, confirmar e conferir o efeito; hoje nada é preenchido |
| 43011 IDM_SEARCH_FINDINCREMENT | Search > Incremental Search | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43045 IDM_FOCUS_ON_FOUND_RESULTS | Search > Search Results Window | (b) | busca, marca, favorito ou salto. | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43046 IDM_SEARCH_GOTONEXTFOUND | Search > Next Search Result | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43047 IDM_SEARCH_GOTOPREVFOUND | Search > Previous Search Result | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43004 IDM_SEARCH_GOTOLINE | Search > Go to... | (b) | abre uma janela (o fechador do teste a cancela, então só se sabe que abriu). | preencher os campos da janela, confirmar e conferir o efeito; hoje nada é preenchido |
| 43009 IDM_SEARCH_GOTOMATCHINGBRACE | Search > Go to Matching Brace | (b) | busca, marca, favorito ou salto. | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43053 IDM_SEARCH_SELECTMATCHINGBRACES | Search > Select All In-between {} [] or () | (b) | busca, marca, favorito ou salto. | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43054 IDM_SEARCH_MARK | Search > Mark... | (b) | abre uma janela (o fechador do teste a cancela, então só se sabe que abriu). Também não mudou nada observável no documento de teste (ver seção 2). | preencher os campos da janela, confirmar e conferir o efeito; hoje nada é preenchido |
| 43067 IDM_SEARCH_CHANGED_NEXT | Search > Change History > Go to Next Change | (b) | busca, marca, favorito ou salto. | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43068 IDM_SEARCH_CHANGED_PREV | Search > Change History > Go to Previous Change | (b) | busca, marca, favorito ou salto. | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43069 IDM_SEARCH_CLEAR_CHANGE_HISTORY | Search > Change History > Clear Change History | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43022 IDM_SEARCH_MARKALLEXT1 | Search > Style All Occurrences of Token > Using 1st Style | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43024 IDM_SEARCH_MARKALLEXT2 | Search > Style All Occurrences of Token > Using 2nd Style | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43026 IDM_SEARCH_MARKALLEXT3 | Search > Style All Occurrences of Token > Using 3rd Style | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43028 IDM_SEARCH_MARKALLEXT4 | Search > Style All Occurrences of Token > Using 4th Style | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43030 IDM_SEARCH_MARKALLEXT5 | Search > Style All Occurrences of Token > Using 5th Style | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43062 IDM_SEARCH_MARKONEEXT1 | Search > Style One Token > Using 1st Style | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43063 IDM_SEARCH_MARKONEEXT2 | Search > Style One Token > Using 2nd Style | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43064 IDM_SEARCH_MARKONEEXT3 | Search > Style One Token > Using 3rd Style | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43065 IDM_SEARCH_MARKONEEXT4 | Search > Style One Token > Using 4th Style | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43066 IDM_SEARCH_MARKONEEXT5 | Search > Style One Token > Using 5th Style | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43023 IDM_SEARCH_UNMARKALLEXT1 | Search > Clear Style > Clear 1st Style | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43025 IDM_SEARCH_UNMARKALLEXT2 | Search > Clear Style > Clear 2nd Style | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43027 IDM_SEARCH_UNMARKALLEXT3 | Search > Clear Style > Clear 3rd Style | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43029 IDM_SEARCH_UNMARKALLEXT4 | Search > Clear Style > Clear 4th Style | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43031 IDM_SEARCH_UNMARKALLEXT5 | Search > Clear Style > Clear 5th Style | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43032 IDM_SEARCH_CLEARALLMARKS | Search > Clear Style > Clear all Styles | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43033 IDM_SEARCH_GOPREVMARKER1 | Search > Jump Up > 1st Style | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43034 IDM_SEARCH_GOPREVMARKER2 | Search > Jump Up > 2nd Style | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43035 IDM_SEARCH_GOPREVMARKER3 | Search > Jump Up > 3rd Style | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43036 IDM_SEARCH_GOPREVMARKER4 | Search > Jump Up > 4th Style | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43037 IDM_SEARCH_GOPREVMARKER5 | Search > Jump Up > 5th Style | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43038 IDM_SEARCH_GOPREVMARKER_DEF | Search > Jump Up > Find Mark Style | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43039 IDM_SEARCH_GONEXTMARKER1 | Search > Jump Down > 1st Style | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43040 IDM_SEARCH_GONEXTMARKER2 | Search > Jump Down > 2nd Style | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43041 IDM_SEARCH_GONEXTMARKER3 | Search > Jump Down > 3rd Style | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43042 IDM_SEARCH_GONEXTMARKER4 | Search > Jump Down > 4th Style | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43043 IDM_SEARCH_GONEXTMARKER5 | Search > Jump Down > 5th Style | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43044 IDM_SEARCH_GONEXTMARKER_DEF | Search > Jump Down > Find Mark Style | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43055 IDM_SEARCH_STYLE1TOCLIP | Search > Copy Styled Text > 1st Style | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43056 IDM_SEARCH_STYLE2TOCLIP | Search > Copy Styled Text > 2nd Style | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43057 IDM_SEARCH_STYLE3TOCLIP | Search > Copy Styled Text > 3rd Style | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43058 IDM_SEARCH_STYLE4TOCLIP | Search > Copy Styled Text > 4th Style | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43059 IDM_SEARCH_STYLE5TOCLIP | Search > Copy Styled Text > 5th Style | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43060 IDM_SEARCH_ALLSTYLESTOCLIP | Search > Copy Styled Text > All Styles | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43005 IDM_SEARCH_TOGGLE_BOOKMARK | Search > Bookmark > Toggle Bookmark | (a) |  |  |
| 43006 IDM_SEARCH_NEXT_BOOKMARK | Search > Bookmark > Next Bookmark | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43007 IDM_SEARCH_PREV_BOOKMARK | Search > Bookmark > Previous Bookmark | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43008 IDM_SEARCH_CLEAR_BOOKMARKS | Search > Bookmark > Clear All Bookmarks | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43018 IDM_SEARCH_CUTMARKEDLINES | Search > Bookmark > Cut Bookmarked Lines | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43019 IDM_SEARCH_COPYMARKEDLINES | Search > Bookmark > Copy Bookmarked Lines | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43020 IDM_SEARCH_PASTEMARKEDLINES | Search > Bookmark > Paste to (Replace) Bookmarked Lines | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43021 IDM_SEARCH_DELETEMARKEDLINES | Search > Bookmark > Remove Bookmarked Lines | (b) | busca, marca, favorito ou salto. Também não mudou nada observável no documento de teste (ver seção 2). | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43051 IDM_SEARCH_DELETEUNMARKEDLINES | Search > Bookmark > Remove Non-Bookmarked Lines | (b) | busca, marca, favorito ou salto. | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43050 IDM_SEARCH_INVERSEMARKS | Search > Bookmark > Inverse Bookmarks | (b) | busca, marca, favorito ou salto. | texto com ocorrências, termo definido, conferir marcas, seleção e contagem |
| 43052 IDM_SEARCH_FINDCHARINRANGE | Search > Find characters in range... | (b) | abre uma janela (o fechador do teste a cancela, então só se sabe que abriu). | preencher os campos da janela, confirmar e conferir o efeito; hoje nada é preenchido |
| 44034 IDM_VIEW_ALWAYSONTOP | View > Always on Top | (b) | alterna exibição, painel, zoom, dobra ou janela. Também não mudou nada observável no documento de teste (ver seção 2). | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 44032 IDM_VIEW_FULLSCREENTOGGLE | View > Toggle Full Screen Mode | (b) | alterna exibição, painel, zoom, dobra ou janela. Também não mudou nada observável no documento de teste (ver seção 2). | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 44009 IDM_VIEW_POSTIT | View > Post-It | (b) | alterna exibição, painel, zoom, dobra ou janela. | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 44011 IDM_VIEW_DISTRACTIONFREE | View > Distraction Free Mode | (b) | alterna exibição, painel, zoom, dobra ou janela. Também não mudou nada observável no documento de teste (ver seção 2). | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 44100 IDM_VIEW_IN_FIREFOX | View > View Current File in > Firefox | (b) | alterna exibição, painel, zoom, dobra ou janela. Também não mudou nada observável no documento de teste (ver seção 2). | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 44101 IDM_VIEW_IN_CHROME | View > View Current File in > Chrome | (b) | alterna exibição, painel, zoom, dobra ou janela. Também não mudou nada observável no documento de teste (ver seção 2). | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 44102 IDM_VIEW_IN_EDGE | View > View Current File in > Edge | (b) | alterna exibição, painel, zoom, dobra ou janela. Também não mudou nada observável no documento de teste (ver seção 2). | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 44103 IDM_VIEW_IN_IE | View > View Current File in > Default Browser | (b) | alterna exibição, painel, zoom, dobra ou janela. Também não mudou nada observável no documento de teste (ver seção 2). | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 44025 IDM_VIEW_TAB_SPACE | View > Show Symbol > Show Space and Tab | (a) |  |  |
| 44026 IDM_VIEW_EOL | View > Show Symbol > Show End of Line | (a) |  |  |
| 44130 IDM_VIEW_NPC | View > Show Symbol > Show Non-Printing Characters | (b) | alterna exibição, painel, zoom, dobra ou janela. Também não mudou nada observável no documento de teste (ver seção 2). | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 44131 IDM_VIEW_NPC_CCUNIEOL | View > Show Symbol > Show Control Characters  Unicode EOL | (b) | alterna exibição, painel, zoom, dobra ou janela. | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 44019 IDM_VIEW_ALL_CHARACTERS | View > Show Symbol > Show All Characters | (a) |  |  |
| 44020 IDM_VIEW_INDENT_GUIDE | View > Show Symbol > Show Indent Guide | (a) |  |  |
| 44041 IDM_VIEW_WRAP_SYMBOL | View > Show Symbol > Show Wrap Symbol | (b) | alterna exibição, painel, zoom, dobra ou janela. Também não mudou nada observável no documento de teste (ver seção 2). | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 44023 IDM_VIEW_ZOOMIN | View > Zoom > Zoom In (Ctrl+Mouse Wheel Up) | (a) |  |  |
| 44024 IDM_VIEW_ZOOMOUT | View > Zoom > Zoom Out (Ctrl+Mouse Wheel Down) | (a) |  |  |
| 44033 IDM_VIEW_ZOOMRESTORE | View > Zoom > Restore Default Zoom | (a) |  |  |
| 44027 IDM_VIEW_ZOOM_SYNC | View > Zoom > Synchronize Across Views | (b) | alterna exibição, painel, zoom, dobra ou janela. Também não mudou nada observável no documento de teste (ver seção 2). | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 10001 IDM_VIEW_GOTO_ANOTHER_VIEW | View > Move/Clone Current Document > Move to Other View | (b) | alterna exibição, painel, zoom, dobra ou janela. Também não mudou nada observável no documento de teste (ver seção 2). | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 10002 IDM_VIEW_CLONE_TO_ANOTHER_VIEW | View > Move/Clone Current Document > Clone to Other View | (b) | alterna exibição, painel, zoom, dobra ou janela. | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 10003 IDM_VIEW_GOTO_NEW_INSTANCE | View > Move/Clone Current Document > Move to New Instance | (b) | alterna exibição, painel, zoom, dobra ou janela. Também não mudou nada observável no documento de teste (ver seção 2). | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 10004 IDM_VIEW_LOAD_IN_NEW_INSTANCE | View > Move/Clone Current Document > Open in New Instance | (b) | alterna exibição, painel, zoom, dobra ou janela. Também não mudou nada observável no documento de teste (ver seção 2). | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 44086 IDM_VIEW_TAB1 | View > Tab > 1st Tab | (a) |  |  |
| 44087 IDM_VIEW_TAB2 | View > Tab > 2nd Tab | (a) |  |  |
| 44088 IDM_VIEW_TAB3 | View > Tab > 3rd Tab | (a) |  |  |
| 44089 IDM_VIEW_TAB4 | View > Tab > 4th Tab | (a) |  |  |
| 44090 IDM_VIEW_TAB5 | View > Tab > 5th Tab | (a) |  |  |
| 44091 IDM_VIEW_TAB6 | View > Tab > 6th Tab | (a) |  |  |
| 44092 IDM_VIEW_TAB7 | View > Tab > 7th Tab | (a) |  |  |
| 44093 IDM_VIEW_TAB8 | View > Tab > 8th Tab | (a) |  |  |
| 44094 IDM_VIEW_TAB9 | View > Tab > 9th Tab | (a) |  |  |
| 44116 IDM_VIEW_TAB_START | View > Tab > First Tab | (a) |  |  |
| 44117 IDM_VIEW_TAB_END | View > Tab > Last Tab | (a) |  |  |
| 44095 IDM_VIEW_TAB_NEXT | View > Tab > Next Tab | (a) |  |  |
| 44096 IDM_VIEW_TAB_PREV | View > Tab > Previous Tab | (a) |  |  |
| 10005 IDM_VIEW_GOTO_START | View > Tab > Move to Start | (b) | alterna exibição, painel, zoom, dobra ou janela. | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 10006 IDM_VIEW_GOTO_END | View > Tab > Move to End | (a) |  |  |
| 44098 IDM_VIEW_TAB_MOVEFORWARD | View > Tab > Move Tab Forward | (a) |  |  |
| 44099 IDM_VIEW_TAB_MOVEBACKWARD | View > Tab > Move Tab Backward | (a) |  |  |
| 44111 IDM_VIEW_TAB_COLOUR_1 | View > Tab > Apply Color 1 | (b) | alterna exibição, painel, zoom, dobra ou janela. Também não mudou nada observável no documento de teste (ver seção 2). | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 44112 IDM_VIEW_TAB_COLOUR_2 | View > Tab > Apply Color 2 | (b) | alterna exibição, painel, zoom, dobra ou janela. Também não mudou nada observável no documento de teste (ver seção 2). | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 44113 IDM_VIEW_TAB_COLOUR_3 | View > Tab > Apply Color 3 | (b) | alterna exibição, painel, zoom, dobra ou janela. Também não mudou nada observável no documento de teste (ver seção 2). | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 44114 IDM_VIEW_TAB_COLOUR_4 | View > Tab > Apply Color 4 | (b) | alterna exibição, painel, zoom, dobra ou janela. Também não mudou nada observável no documento de teste (ver seção 2). | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 44115 IDM_VIEW_TAB_COLOUR_5 | View > Tab > Apply Color 5 | (b) | alterna exibição, painel, zoom, dobra ou janela. Também não mudou nada observável no documento de teste (ver seção 2). | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 44110 IDM_VIEW_TAB_COLOUR_NONE | View > Tab > Remove Color | (b) | alterna exibição, painel, zoom, dobra ou janela. Também não mudou nada observável no documento de teste (ver seção 2). | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 44022 IDM_VIEW_WRAP | View > Word wrap | (a) |  |  |
| 44072 IDM_VIEW_SWITCHTO_OTHER_VIEW | View > Focus on Another View | (b) | alterna exibição, painel, zoom, dobra ou janela. Também não mudou nada observável no documento de teste (ver seção 2). | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 44042 IDM_VIEW_HIDELINES | View > Hide Lines | (b) | alterna exibição, painel, zoom, dobra ou janela. | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 44010 IDM_VIEW_FOLDALL | View > Fold All | (a) |  |  |
| 44029 IDM_VIEW_UNFOLDALL | View > Unfold All | (a) |  |  |
| 44030 IDM_VIEW_FOLD_CURRENT | View > Fold Current Level | (b) | alterna exibição, painel, zoom, dobra ou janela. Também não mudou nada observável no documento de teste (ver seção 2). | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 44031 IDM_VIEW_UNFOLD_CURRENT | View > Unfold Current Level | (b) | alterna exibição, painel, zoom, dobra ou janela. Também não mudou nada observável no documento de teste (ver seção 2). | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 44051 IDM_VIEW_FOLD_1 | View > Fold Level > 1 | (b) | alterna exibição, painel, zoom, dobra ou janela. Também não mudou nada observável no documento de teste (ver seção 2). | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 44052 IDM_VIEW_FOLD_2 | View > Fold Level > 2 | (b) | alterna exibição, painel, zoom, dobra ou janela. Também não mudou nada observável no documento de teste (ver seção 2). | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 44053 IDM_VIEW_FOLD_3 | View > Fold Level > 3 | (b) | alterna exibição, painel, zoom, dobra ou janela. Também não mudou nada observável no documento de teste (ver seção 2). | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 44054 IDM_VIEW_FOLD_4 | View > Fold Level > 4 | (b) | alterna exibição, painel, zoom, dobra ou janela. Também não mudou nada observável no documento de teste (ver seção 2). | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 44055 IDM_VIEW_FOLD_5 | View > Fold Level > 5 | (b) | alterna exibição, painel, zoom, dobra ou janela. Também não mudou nada observável no documento de teste (ver seção 2). | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 44056 IDM_VIEW_FOLD_6 | View > Fold Level > 6 | (b) | alterna exibição, painel, zoom, dobra ou janela. Também não mudou nada observável no documento de teste (ver seção 2). | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 44057 IDM_VIEW_FOLD_7 | View > Fold Level > 7 | (b) | alterna exibição, painel, zoom, dobra ou janela. Também não mudou nada observável no documento de teste (ver seção 2). | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 44058 IDM_VIEW_FOLD_8 | View > Fold Level > 8 | (b) | alterna exibição, painel, zoom, dobra ou janela. Também não mudou nada observável no documento de teste (ver seção 2). | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 44061 IDM_VIEW_UNFOLD_1 | View > Unfold Level > 1 | (b) | alterna exibição, painel, zoom, dobra ou janela. Também não mudou nada observável no documento de teste (ver seção 2). | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 44062 IDM_VIEW_UNFOLD_2 | View > Unfold Level > 2 | (b) | alterna exibição, painel, zoom, dobra ou janela. Também não mudou nada observável no documento de teste (ver seção 2). | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 44063 IDM_VIEW_UNFOLD_3 | View > Unfold Level > 3 | (b) | alterna exibição, painel, zoom, dobra ou janela. Também não mudou nada observável no documento de teste (ver seção 2). | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 44064 IDM_VIEW_UNFOLD_4 | View > Unfold Level > 4 | (b) | alterna exibição, painel, zoom, dobra ou janela. Também não mudou nada observável no documento de teste (ver seção 2). | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 44065 IDM_VIEW_UNFOLD_5 | View > Unfold Level > 5 | (b) | alterna exibição, painel, zoom, dobra ou janela. Também não mudou nada observável no documento de teste (ver seção 2). | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 44066 IDM_VIEW_UNFOLD_6 | View > Unfold Level > 6 | (b) | alterna exibição, painel, zoom, dobra ou janela. Também não mudou nada observável no documento de teste (ver seção 2). | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 44067 IDM_VIEW_UNFOLD_7 | View > Unfold Level > 7 | (b) | alterna exibição, painel, zoom, dobra ou janela. Também não mudou nada observável no documento de teste (ver seção 2). | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 44068 IDM_VIEW_UNFOLD_8 | View > Unfold Level > 8 | (b) | alterna exibição, painel, zoom, dobra ou janela. Também não mudou nada observável no documento de teste (ver seção 2). | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 44049 IDM_VIEW_SUMMARY | View > Summary... | (b) | abre uma janela (o fechador do teste a cancela, então só se sabe que abriu). | preencher os campos da janela, confirmar e conferir o efeito; hoje nada é preenchido |
| 44081 IDM_VIEW_PROJECT_PANEL_1 | View > Project Panels > Project Panel 1 | (b) | alterna exibição, painel, zoom, dobra ou janela. | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 44082 IDM_VIEW_PROJECT_PANEL_2 | View > Project Panels > Project Panel 2 | (b) | alterna exibição, painel, zoom, dobra ou janela. | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 44083 IDM_VIEW_PROJECT_PANEL_3 | View > Project Panels > Project Panel 3 | (b) | alterna exibição, painel, zoom, dobra ou janela. | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 44085 IDM_VIEW_FILEBROWSER | View > Folder as Workspace | (b) | alterna exibição, painel, zoom, dobra ou janela. | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 44080 IDM_VIEW_DOC_MAP | View > Document Map | (b) | alterna exibição, painel, zoom, dobra ou janela. | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 44070 IDM_VIEW_DOCLIST | View > Document List | (b) | alterna exibição, painel, zoom, dobra ou janela. | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 44084 IDM_VIEW_FUNC_LIST | View > Function List | (b) | alterna exibição, painel, zoom, dobra ou janela. | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 44035 IDM_VIEW_SYNSCROLLV | View > Synchronize Vertical Scrolling | (b) | alterna exibição, painel, zoom, dobra ou janela. Também não mudou nada observável no documento de teste (ver seção 2). | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 44036 IDM_VIEW_SYNSCROLLH | View > Synchronize Horizontal Scrolling | (b) | alterna exibição, painel, zoom, dobra ou janela. Também não mudou nada observável no documento de teste (ver seção 2). | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 42026 IDM_EDIT_RTL | View > Text Direction RTL | (a) |  |  |
| 42027 IDM_EDIT_LTR | View > Text Direction LTR | (a) |  |  |
| 44097 IDM_VIEW_MONITORING | View > Monitoring (tail -f) | (b) | alterna exibição, painel, zoom, dobra ou janela. Também não mudou nada observável no documento de teste (ver seção 2). | ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível |
| 45004 IDM_FORMAT_ANSI | Encoding > ANSI | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45008 IDM_FORMAT_AS_UTF_8 | Encoding > UTF-8 | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45005 IDM_FORMAT_UTF_8 | Encoding > UTF-8-BOM | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45006 IDM_FORMAT_UTF_16BE | Encoding > UTF-16 BE BOM | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45007 IDM_FORMAT_UTF_16LE | Encoding > UTF-16 LE BOM | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45034 IDM_FORMAT_ISO_8859_6 | Encoding > Character sets > Arabic > ISO 8859-6 | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45045 IDM_FORMAT_DOS_720 | Encoding > Character sets > Arabic > OEM 720 | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45026 IDM_FORMAT_WIN_1256 | Encoding > Character sets > Arabic > Windows-1256 | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45032 IDM_FORMAT_ISO_8859_4 | Encoding > Character sets > Baltic > ISO 8859-4 | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45040 IDM_FORMAT_ISO_8859_13 | Encoding > Character sets > Baltic > ISO 8859-13 | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45047 IDM_FORMAT_DOS_775 | Encoding > Character sets > Baltic > OEM 775 | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45027 IDM_FORMAT_WIN_1257 | Encoding > Character sets > Baltic > Windows-1257 | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45041 IDM_FORMAT_ISO_8859_14 | Encoding > Character sets > Celtic > ISO 8859-14 | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45033 IDM_FORMAT_ISO_8859_5 | Encoding > Character sets > Cyrillic > ISO 8859-5 | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45068 IDM_FORMAT_ENCODE_END | Encoding > Character sets > Cyrillic > KOI8-R | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45067 IDM_FORMAT_KOI8U_CYRILLIC | Encoding > Character sets > Cyrillic > KOI8-U | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45066 IDM_FORMAT_MAC_CYRILLIC | Encoding > Character sets > Cyrillic > Macintosh | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45050 IDM_FORMAT_DOS_855 | Encoding > Character sets > Cyrillic > OEM 855 | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45058 IDM_FORMAT_DOS_866 | Encoding > Character sets > Cyrillic > OEM 866 | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45021 IDM_FORMAT_WIN_1251 | Encoding > Character sets > Cyrillic > Windows-1251 | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45049 IDM_FORMAT_DOS_852 | Encoding > Character sets > Central European > OEM 852 | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45020 IDM_FORMAT_WIN_1250 | Encoding > Character sets > Central European > Windows-1250 | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45060 IDM_FORMAT_BIG5 | Encoding > Character sets > Chinese > Big5 (Traditional) | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45061 IDM_FORMAT_GB2312 | Encoding > Character sets > Chinese > GB2312 (Simplified) | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45030 IDM_FORMAT_ISO_8859_2 | Encoding > Character sets > Eastern European > ISO 8859-2 | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45035 IDM_FORMAT_ISO_8859_7 | Encoding > Character sets > Greek > ISO 8859-7 | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45046 IDM_FORMAT_DOS_737 | Encoding > Character sets > Greek > OEM 737 | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45059 IDM_FORMAT_DOS_869 | Encoding > Character sets > Greek > OEM 869 | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45023 IDM_FORMAT_WIN_1253 | Encoding > Character sets > Greek > Windows-1253 | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45036 IDM_FORMAT_ISO_8859_8 | Encoding > Character sets > Hebrew > ISO 8859-8 | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45055 IDM_FORMAT_DOS_862 | Encoding > Character sets > Hebrew > OEM 862 | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45025 IDM_FORMAT_WIN_1255 | Encoding > Character sets > Hebrew > Windows-1255 | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45062 IDM_FORMAT_SHIFT_JIS | Encoding > Character sets > Japanese > Shift-JIS | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45063 IDM_FORMAT_KOREAN_WIN | Encoding > Character sets > Korean > Windows 949 | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45064 IDM_FORMAT_EUC_KR | Encoding > Character sets > Korean > EUC-KR | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45054 IDM_FORMAT_DOS_861 | Encoding > Character sets > North European > OEM 861 : Icelandic | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45057 IDM_FORMAT_DOS_865 | Encoding > Character sets > North European > OEM 865 : Nordic | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45065 IDM_FORMAT_TIS_620 | Encoding > Character sets > Thai > TIS-620 | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45031 IDM_FORMAT_ISO_8859_3 | Encoding > Character sets > Turkish > ISO 8859-3 | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45037 IDM_FORMAT_ISO_8859_9 | Encoding > Character sets > Turkish > ISO 8859-9 | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45051 IDM_FORMAT_DOS_857 | Encoding > Character sets > Turkish > OEM 857 | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45024 IDM_FORMAT_WIN_1254 | Encoding > Character sets > Turkish > Windows-1254 | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45029 IDM_FORMAT_ISO_8859_1 | Encoding > Character sets > Western European > ISO 8859-1 | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45042 IDM_FORMAT_ISO_8859_15 | Encoding > Character sets > Western European > ISO 8859-15 | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45048 IDM_FORMAT_DOS_850 | Encoding > Character sets > Western European > OEM 850 | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45052 IDM_FORMAT_DOS_858 | Encoding > Character sets > Western European > OEM 858 | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45053 IDM_FORMAT_DOS_860 | Encoding > Character sets > Western European > OEM 860 : Portuguese | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45056 IDM_FORMAT_DOS_863 | Encoding > Character sets > Western European > OEM 863 : French | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45044 IDM_FORMAT_DOS_437 | Encoding > Character sets > Western European > OEM-US : CP437 | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45022 IDM_FORMAT_WIN_1252 | Encoding > Character sets > Western European > Windows-1252 | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45028 IDM_FORMAT_WIN_1258 | Encoding > Character sets > Vietnamese > Windows-1258 | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45009 IDM_FORMAT_CONV2_ANSI | Encoding > Convert to ANSI | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45010 IDM_FORMAT_CONV2_AS_UTF_8 | Encoding > Convert to UTF-8 | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45011 IDM_FORMAT_CONV2_UTF_8 | Encoding > Convert to UTF-8-BOM | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45012 IDM_FORMAT_CONV2_UTF_16BE | Encoding > Convert to UTF-16 BE BOM | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 45013 IDM_FORMAT_CONV2_UTF_16LE | Encoding > Convert to UTF-16 LE BOM | (b) | define ou converte a codificação; o disparo não confere os bytes. | texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++ |
| 48011 IDM_SETTING_PREFERENCE | Settings > Preferences... | (b) | abre uma janela (o fechador do teste a cancela, então só se sabe que abriu). | preencher os campos da janela, confirmar e conferir o efeito; hoje nada é preenchido |
| 46001 IDM_LANGSTYLE_CONFIG_DLG | Settings > Style Configurator... | (b) | abre uma janela (o fechador do teste a cancela, então só se sabe que abriu). | preencher os campos da janela, confirmar e conferir o efeito; hoje nada é preenchido |
| 48009 IDM_SETTING_SHORTCUT_MAPPER | Settings > Shortcut Mapper... | (b) | abre uma janela (o fechador do teste a cancela, então só se sabe que abriu). | preencher os campos da janela, confirmar e conferir o efeito; hoje nada é preenchido |
| 48005 IDM_SETTING_IMPORTPLUGIN | Settings > Import > Import plugin(s)... | (b) | abre uma janela (o fechador do teste a cancela, então só se sabe que abriu). | preencher os campos da janela, confirmar e conferir o efeito; hoje nada é preenchido |
| 48006 IDM_SETTING_IMPORTSTYLETHEMES | Settings > Import > Import style theme(s)... | (b) | abre uma janela (o fechador do teste a cancela, então só se sabe que abriu). | preencher os campos da janela, confirmar e conferir o efeito; hoje nada é preenchido |
| 48018 IDM_SETTING_EDITCONTEXTMENU | Settings > Edit Popup ContextMenu | (b) | abre as Preferências ou alterna uma opção. | alternar, conferir o QSettings e o efeito no editor; nos diálogos, preencher os campos e aceitar |
| 48501 IDM_TOOL_MD5_GENERATE | Tools > MD5 > Generate... | (b) | abre uma janela (o fechador do teste a cancela, então só se sabe que abriu). | preencher os campos da janela, confirmar e conferir o efeito; hoje nada é preenchido |
| 48502 IDM_TOOL_MD5_GENERATEFROMFILE | Tools > MD5 > Generate from files... | (b) | abre uma janela (o fechador do teste a cancela, então só se sabe que abriu). | preencher os campos da janela, confirmar e conferir o efeito; hoje nada é preenchido |
| 48503 IDM_TOOL_MD5_GENERATEINTOCLIPBOARD | Tools > MD5 > Generate from selection into clipboard | (b) | hash, cópia ou ferramenta de texto. | entrada conhecida e comparar a saída com o valor do Notepad++ |
| 48507 IDM_TOOL_SHA1_GENERATE | Tools > SHA-1 > Generate... | (b) | abre uma janela (o fechador do teste a cancela, então só se sabe que abriu). | preencher os campos da janela, confirmar e conferir o efeito; hoje nada é preenchido |
| 48508 IDM_TOOL_SHA1_GENERATEFROMFILE | Tools > SHA-1 > Generate from files... | (b) | abre uma janela (o fechador do teste a cancela, então só se sabe que abriu). | preencher os campos da janela, confirmar e conferir o efeito; hoje nada é preenchido |
| 48509 IDM_TOOL_SHA1_GENERATEINTOCLIPBOARD | Tools > SHA-1 > Generate from selection into clipboard | (b) | hash, cópia ou ferramenta de texto. | entrada conhecida e comparar a saída com o valor do Notepad++ |
| 48504 IDM_TOOL_SHA256_GENERATE | Tools > SHA-256 > Generate... | (b) | abre uma janela (o fechador do teste a cancela, então só se sabe que abriu). | preencher os campos da janela, confirmar e conferir o efeito; hoje nada é preenchido |
| 48505 IDM_TOOL_SHA256_GENERATEFROMFILE | Tools > SHA-256 > Generate from files... | (b) | abre uma janela (o fechador do teste a cancela, então só se sabe que abriu). | preencher os campos da janela, confirmar e conferir o efeito; hoje nada é preenchido |
| 48506 IDM_TOOL_SHA256_GENERATEINTOCLIPBOARD | Tools > SHA-256 > Generate from selection into clipboard | (b) | hash, cópia ou ferramenta de texto. | entrada conhecida e comparar a saída com o valor do Notepad++ |
| 48510 IDM_TOOL_SHA512_GENERATE | Tools > SHA-512 > Generate... | (b) | abre uma janela (o fechador do teste a cancela, então só se sabe que abriu). | preencher os campos da janela, confirmar e conferir o efeito; hoje nada é preenchido |
| 48511 IDM_TOOL_SHA512_GENERATEFROMFILE | Tools > SHA-512 > Generate from files... | (b) | abre uma janela (o fechador do teste a cancela, então só se sabe que abriu). | preencher os campos da janela, confirmar e conferir o efeito; hoje nada é preenchido |
| 48512 IDM_TOOL_SHA512_GENERATEINTOCLIPBOARD | Tools > SHA-512 > Generate from selection into clipboard | (b) | hash, cópia ou ferramenta de texto. | entrada conhecida e comparar a saída com o valor do Notepad++ |
| 42018 IDM_MACRO_STARTRECORDINGMACRO | Macro > Start Recording | (b) | estado interno de gravação e execução de macro. Também não mudou nada observável no documento de teste (ver seção 2). | gravar uma sequência, tocar, comparar o texto; salvar e recarregar conferindo o shortcuts.xml |
| 42019 IDM_MACRO_STOPRECORDINGMACRO | Macro > Stop Recording | (b) | estado interno de gravação e execução de macro. Também não mudou nada observável no documento de teste (ver seção 2). | gravar uma sequência, tocar, comparar o texto; salvar e recarregar conferindo o shortcuts.xml |
| 42021 IDM_MACRO_PLAYBACKRECORDEDMACRO | Macro > Playback | (b) | estado interno de gravação e execução de macro. Também não mudou nada observável no documento de teste (ver seção 2). | gravar uma sequência, tocar, comparar o texto; salvar e recarregar conferindo o shortcuts.xml |
| 42025 IDM_MACRO_SAVECURRENTMACRO | Macro > Save Current Recorded Macro... | (b) | abre uma janela (o fechador do teste a cancela, então só se sabe que abriu). | preencher os campos da janela, confirmar e conferir o efeito; hoje nada é preenchido |
| 42032 IDM_MACRO_RUNMULTIMACRODLG | Macro > Run a Macro Multiple Times... | (b) | abre uma janela (o fechador do teste a cancela, então só se sabe que abriu). | preencher os campos da janela, confirmar e conferir o efeito; hoje nada é preenchido |
| 49000 IDM_EXECUTE | Run > Run... | (c) | executa um programa externo | programa falso que grava os argumentos; conferir a linha de comando e as variáveis expandidas |
| 49001 IDM_EXECUTE_VALIDATE_SHORTCUTSXML | Run > Validate shortcuts.xml | (b) | inicia programa externo ou abre diálogo de execução. | programa falso no PATH que grava os argumentos; conferir a linha de comando |
| 47010 IDM_CMDLINEARGUMENTS | ? > Command Line Arguments... | (c) | abre a janela de ajuda da linha de comando | abrir e comparar o texto com o do Notepad++ |
| 47001 IDM_HOMESWEETHOME | ? > Notepad++ Home | (c) | abre o navegador | xdg-open falso no PATH que grava o endereço; comparar com a URL do Notepad++ |
| 47002 IDM_PROJECTPAGE | ? > Notepad++ Project Page | (c) | abre o navegador | xdg-open falso no PATH; comparar com a URL do Notepad++ |
| 47003 IDM_ONLINEDOCUMENT | ? > Notepad++ Online User Manual | (c) | abre o navegador | xdg-open falso no PATH; comparar com a URL do Notepad++ |
| 47004 IDM_FORUM | ? > Notepad++ Community (Forum) | (c) | abre o navegador | xdg-open falso no PATH; comparar com a URL do Notepad++ |
| 47006 IDM_UPDATE_NPP | ? > Update Notepad++ | (c) | acessa a rede | servidor HTTP local e conferir a pergunta e o endereço consultado |
| 47009 IDM_CONFUPDATERPROXY | ? > Set Updater Proxy... | (b) | abre uma janela (o fechador do teste a cancela, então só se sabe que abriu). | preencher os campos da janela, confirmar e conferir o efeito; hoje nada é preenchido |
| 47012 IDM_DEBUGINFO | ? > Debug Info... | (b) | abre uma janela (o fechador do teste a cancela, então só se sabe que abriu). | preencher os campos da janela, confirmar e conferir o efeito; hoje nada é preenchido |
| 47000 IDM_ABOUT | ? > About Notepad++ | (b) | abre página, diálogo ou informação do programa. | xdg-open falso e conferir a URL; no diálogo Sobre, conferir o texto da versão |
| 11001 IDM_WINDOW_WINDOWS | (sem item próprio no menu) Window/Windows... | (c) | IDM sem ação ligada no Quill (não entra no varrimento) | ligar a ação e escrever o caso |
| 11002 IDM_WINDOW_SORT_FN_ASC | (sem item próprio no menu) Window/Sort By/Name A to Z | (c) | IDM sem ação ligada no Quill (não entra no varrimento) | ligar a ação e escrever o caso |
| 11003 IDM_WINDOW_SORT_FN_DSC | (sem item próprio no menu) Window/Sort By/Name Z to A | (c) | IDM sem ação ligada no Quill (não entra no varrimento) | ligar a ação e escrever o caso |
| 11004 IDM_WINDOW_SORT_FP_ASC | (sem item próprio no menu) Window/Sort By/Path A to Z | (c) | IDM sem ação ligada no Quill (não entra no varrimento) | ligar a ação e escrever o caso |
| 11005 IDM_WINDOW_SORT_FP_DSC | (sem item próprio no menu) Window/Sort By/Path Z to A | (c) | IDM sem ação ligada no Quill (não entra no varrimento) | ligar a ação e escrever o caso |
| 11006 IDM_WINDOW_SORT_FT_ASC | (sem item próprio no menu) Window/Sort By/Type A to Z | (c) | IDM sem ação ligada no Quill (não entra no varrimento) | ligar a ação e escrever o caso |
| 11007 IDM_WINDOW_SORT_FT_DSC | (sem item próprio no menu) Window/Sort By/Type Z to A | (c) | IDM sem ação ligada no Quill (não entra no varrimento) | ligar a ação e escrever o caso |
| 11008 IDM_WINDOW_SORT_FS_ASC | (sem item próprio no menu) Window/Sort By/Content Length Ascending | (c) | IDM sem ação ligada no Quill (não entra no varrimento) | ligar a ação e escrever o caso |
| 11009 IDM_WINDOW_SORT_FS_DSC | (sem item próprio no menu) Window/Sort By/Content Length Descending | (c) | IDM sem ação ligada no Quill (não entra no varrimento) | ligar a ação e escrever o caso |
| 11010 IDM_WINDOW_SORT_FD_ASC | (sem item próprio no menu) Window/Sort By/Modified Time Ascending | (c) | IDM sem ação ligada no Quill (não entra no varrimento) | ligar a ação e escrever o caso |
| 11011 IDM_WINDOW_SORT_FD_DSC | (sem item próprio no menu) Window/Sort By/Modified Time Descending | (c) | IDM sem ação ligada no Quill (não entra no varrimento) | ligar a ação e escrever o caso |
| 11060 IDM_WINDOW_COPY_NAME | (sem item próprio no menu) Window/Copy Current File Name | (c) | IDM sem ação ligada no Quill (não entra no varrimento) | ligar a ação e escrever o caso |
| 11061 IDM_WINDOW_COPY_PATH | (sem item próprio no menu) Window/Copy Current File Path | (c) | IDM sem ação ligada no Quill (não entra no varrimento) | ligar a ação e escrever o caso |
| 41021 IDM_FILE_RESTORELASTCLOSEDFILE | (sem item próprio no menu) File/Restore Last Closed File | (b) | não classificado pelo gerador. Também não mudou nada observável no documento de teste (ver seção 2). | a definir |
| 42011 IDM_EDIT_TRANSPOSE_LINE | (sem item próprio no menu) Edit/Transpose Line | (a) |  |  |
| 42040 IDM_OPEN_ALL_RECENT_FILE | (sem item próprio no menu) File/Recent Files/Open All Recent Files | (b) | não classificado pelo gerador. | a definir |
| 42041 IDM_CLEAN_RECENT_FILE_LIST | (sem item próprio no menu) File/Recent Files/Clear Recent Files | (c) | IDM sem ação ligada no Quill (não entra no varrimento) | ligar a ação e escrever o caso |
| 42082 IDM_EDIT_COPY_LINK | (sem item próprio no menu) Edit/Copy Link | (b) | não classificado pelo gerador. Também não mudou nada observável no documento de teste (ver seção 2). | a definir |
| 43061 IDM_SEARCH_MARKEDTOCLIP | (sem item próprio no menu) IDM_SEARCH_MARKEDTOCLIP | (b) | não classificado pelo gerador. Também não mudou nada observável no documento de teste (ver seção 2). | a definir |
| 43501 IDM_DOCLIST_FILESCLOSE | (sem item próprio no menu) IDM_DOCLIST_FILESCLOSE | (b) | não classificado pelo gerador. | a definir |
| 43502 IDM_DOCLIST_FILESCLOSEOTHERS | (sem item próprio no menu) Window/Document List: Close Others | (c) | IDM sem ação ligada no Quill (não entra no varrimento) | ligar a ação e escrever o caso |
| 43503 IDM_DOCLIST_COPYNAMES | (sem item próprio no menu) Window/Document List: Copy All Names | (c) | IDM sem ação ligada no Quill (não entra no varrimento) | ligar a ação e escrever o caso |
| 43504 IDM_DOCLIST_COPYPATHS | (sem item próprio no menu) Window/Document List: Copy All Paths | (c) | IDM sem ação ligada no Quill (não entra no varrimento) | ligar a ação e escrever o caso |
| 44048 IDM_PINTAB | (sem item próprio no menu) File/Pin Tab | (b) | não classificado pelo gerador. Também não mudou nada observável no documento de teste (ver seção 2). | a definir |
| 44050 IDM_VIEW_FOLD | (sem item próprio no menu) IDM_VIEW_FOLD | (b) | não classificado pelo gerador. Também não mudou nada observável no documento de teste (ver seção 2). | a definir |
| 44060 IDM_VIEW_UNFOLD | (sem item próprio no menu) IDM_VIEW_UNFOLD | (b) | não classificado pelo gerador. Também não mudou nada observável no documento de teste (ver seção 2). | a definir |
| 44104 IDM_VIEW_SWITCHTO_PROJECT_PANEL_1 | (sem item próprio no menu) View/Switch to Project Panel 1 | (b) | não classificado pelo gerador. Também não mudou nada observável no documento de teste (ver seção 2). | a definir |
| 44105 IDM_VIEW_SWITCHTO_PROJECT_PANEL_2 | (sem item próprio no menu) View/Switch to Project Panel 2 | (b) | não classificado pelo gerador. Também não mudou nada observável no documento de teste (ver seção 2). | a definir |
| 44106 IDM_VIEW_SWITCHTO_PROJECT_PANEL_3 | (sem item próprio no menu) View/Switch to Project Panel 3 | (b) | não classificado pelo gerador. Também não mudou nada observável no documento de teste (ver seção 2). | a definir |
| 44107 IDM_VIEW_SWITCHTO_FILEBROWSER | (sem item próprio no menu) View/Switch to File Browser | (b) | não classificado pelo gerador. | a definir |
| 44108 IDM_VIEW_SWITCHTO_FUNC_LIST | (sem item próprio no menu) View/Switch to Function List | (b) | não classificado pelo gerador. Também não mudou nada observável no documento de teste (ver seção 2). | a definir |
| 44109 IDM_VIEW_SWITCHTO_DOCLIST | (sem item próprio no menu) View/Switch to Document List | (b) | não classificado pelo gerador. | a definir |
| 46002 IDM_LANG_C | (sem item próprio no menu) Language/C/C | (a) |  |  |
| 46003 IDM_LANG_CPP | (sem item próprio no menu) Language/C/C++ | (a) |  |  |
| 46004 IDM_LANG_JAVA | (sem item próprio no menu) Language/J/Java | (a) |  |  |
| 46005 IDM_LANG_HTML | (sem item próprio no menu) Language/H/HTML | (a) |  |  |
| 46006 IDM_LANG_XML | (sem item próprio no menu) Language/X/XML | (a) |  |  |
| 46007 IDM_LANG_JS | (sem item próprio no menu) Language/J/JavaScript | (a) |  |  |
| 46008 IDM_LANG_PHP | (sem item próprio no menu) Language/P/PHP | (a) |  |  |
| 46009 IDM_LANG_ASP | (sem item próprio no menu) Language/A/ASP | (a) |  |  |
| 46010 IDM_LANG_CSS | (sem item próprio no menu) Language/C/CSS | (a) |  |  |
| 46011 IDM_LANG_PASCAL | (sem item próprio no menu) Language/P/Pascal | (a) |  |  |
| 46012 IDM_LANG_PYTHON | (sem item próprio no menu) Language/P/Python | (a) |  |  |
| 46013 IDM_LANG_PERL | (sem item próprio no menu) Language/P/Perl | (a) |  |  |
| 46014 IDM_LANG_OBJC | (sem item próprio no menu) IDM_LANG_OBJC | (a) |  |  |
| 46015 IDM_LANG_ASCII | (sem item próprio no menu) IDM_LANG_ASCII | (a) |  |  |
| 46016 IDM_LANG_TEXT | (sem item próprio no menu) IDM_LANG_TEXT | (a) |  |  |
| 46017 IDM_LANG_RC | (sem item próprio no menu) IDM_LANG_RC | (a) |  |  |
| 46018 IDM_LANG_MAKEFILE | (sem item próprio no menu) Language/M/Makefile | (a) |  |  |
| 46019 IDM_LANG_INI | (sem item próprio no menu) IDM_LANG_INI | (a) |  |  |
| 46020 IDM_LANG_SQL | (sem item próprio no menu) Language/S/SQL | (a) |  |  |
| 46021 IDM_LANG_VB | (sem item próprio no menu) Language/V/Visual Basic | (a) |  |  |
| 46022 IDM_LANG_BATCH | (sem item próprio no menu) Language/B/Batch | (a) |  |  |
| 46023 IDM_LANG_CS | (sem item próprio no menu) Language/C/C# | (a) |  |  |
| 46024 IDM_LANG_LUA | (sem item próprio no menu) Language/L/Lua | (a) |  |  |
| 46025 IDM_LANG_TEX | (sem item próprio no menu) Language/T/TeX | (a) |  |  |
| 46026 IDM_LANG_FORTRAN | (sem item próprio no menu) IDM_LANG_FORTRAN | (a) |  |  |
| 46027 IDM_LANG_BASH | (sem item próprio no menu) IDM_LANG_BASH | (a) |  |  |
| 46028 IDM_LANG_FLASH | (sem item próprio no menu) Language/A/Actionscript | (a) |  |  |
| 46029 IDM_LANG_NSIS | (sem item próprio no menu) Language/N/NSIS | (a) |  |  |
| 46030 IDM_LANG_TCL | (sem item próprio no menu) Language/T/Tcl | (a) |  |  |
| 46031 IDM_LANG_LISP | (sem item próprio no menu) Language/L/Lisp | (a) |  |  |
| 46032 IDM_LANG_SCHEME | (sem item próprio no menu) Language/S/Scheme | (a) |  |  |
| 46033 IDM_LANG_ASM | (sem item próprio no menu) Language/A/Assembler | (a) |  |  |
| 46034 IDM_LANG_DIFF | (sem item próprio no menu) Language/D/Diff | (a) |  |  |
| 46035 IDM_LANG_PROPS | (sem item próprio no menu) Language/P/Properties | (a) |  |  |
| 46036 IDM_LANG_PS | (sem item próprio no menu) Language/P/PostScript | (a) |  |  |
| 46037 IDM_LANG_RUBY | (sem item próprio no menu) Language/R/Ruby | (a) |  |  |
| 46038 IDM_LANG_SMALLTALK | (sem item próprio no menu) Language/S/Smalltalk | (a) |  |  |
| 46039 IDM_LANG_VHDL | (sem item próprio no menu) Language/V/Vhdl | (a) |  |  |
| 46040 IDM_LANG_CAML | (sem item próprio no menu) Language/C/Caml | (a) |  |  |
| 46041 IDM_LANG_KIX | (sem item próprio no menu) Language/K/KiXtart | (a) |  |  |
| 46042 IDM_LANG_ADA | (sem item próprio no menu) Language/A/Ada | (a) |  |  |
| 46043 IDM_LANG_VERILOG | (sem item próprio no menu) Language/V/Verilog | (a) |  |  |
| 46044 IDM_LANG_AU3 | (sem item próprio no menu) Language/A/AutoIt | (a) |  |  |
| 46045 IDM_LANG_MATLAB | (sem item próprio no menu) Language/M/MATLAB | (a) |  |  |
| 46046 IDM_LANG_HASKELL | (sem item próprio no menu) Language/H/Haskell | (a) |  |  |
| 46047 IDM_LANG_INNO | (sem item próprio no menu) Language/I/Inno Setup | (a) |  |  |
| 46048 IDM_LANG_CMAKE | (sem item próprio no menu) Language/C/CMake | (a) |  |  |
| 46049 IDM_LANG_YAML | (sem item próprio no menu) Language/Y/YAML | (a) |  |  |
| 46050 IDM_LANG_COBOL | (sem item próprio no menu) Language/C/COBOL | (a) |  |  |
| 46051 IDM_LANG_D | (sem item próprio no menu) Language/D/D | (a) |  |  |
| 46052 IDM_LANG_GUI4CLI | (sem item próprio no menu) Language/G/Gui4cli | (a) |  |  |
| 46053 IDM_LANG_POWERSHELL | (sem item próprio no menu) Language/P/Powershell | (a) |  |  |
| 46054 IDM_LANG_R | (sem item próprio no menu) Language/R/R | (a) |  |  |
| 46055 IDM_LANG_JSP | (sem item próprio no menu) Language/J/JSP | (a) |  |  |
| 46056 IDM_LANG_COFFEESCRIPT | (sem item próprio no menu) Language/C/CoffeeScript | (a) |  |  |
| 46057 IDM_LANG_JSON | (sem item próprio no menu) Language/J/JSON | (a) |  |  |
| 46058 IDM_LANG_FORTRAN_77 | (sem item próprio no menu) IDM_LANG_FORTRAN_77 | (a) |  |  |
| 46059 IDM_LANG_BAANC | (sem item próprio no menu) Language/B/BaanC | (a) |  |  |
| 46060 IDM_LANG_SREC | (sem item próprio no menu) IDM_LANG_SREC | (a) |  |  |
| 46061 IDM_LANG_IHEX | (sem item próprio no menu) IDM_LANG_IHEX | (a) |  |  |
| 46062 IDM_LANG_TEHEX | (sem item próprio no menu) IDM_LANG_TEHEX | (a) |  |  |
| 46063 IDM_LANG_SWIFT | (sem item próprio no menu) Language/User Defined Language/Swift | (a) |  |  |
| 46064 IDM_LANG_ASN1 | (sem item próprio no menu) Language/A/ASN.1 | (a) |  |  |
| 46065 IDM_LANG_AVS | (sem item próprio no menu) IDM_LANG_AVS | (a) |  |  |
| 46066 IDM_LANG_BLITZBASIC | (sem item próprio no menu) Language/B/Blitzbasic | (a) |  |  |
| 46067 IDM_LANG_PUREBASIC | (sem item próprio no menu) Language/P/Purebasic | (a) |  |  |
| 46068 IDM_LANG_FREEBASIC | (sem item próprio no menu) Language/F/Freebasic | (a) |  |  |
| 46069 IDM_LANG_CSOUND | (sem item próprio no menu) Language/C/Csound | (a) |  |  |
| 46070 IDM_LANG_ERLANG | (sem item próprio no menu) Language/E/Erlang | (a) |  |  |
| 46071 IDM_LANG_ESCRIPT | (sem item próprio no menu) Language/E/Escript | (a) |  |  |
| 46072 IDM_LANG_FORTH | (sem item próprio no menu) Language/F/Forth | (a) |  |  |
| 46073 IDM_LANG_LATEX | (sem item próprio no menu) Language/L/LaTeX | (a) |  |  |
| 46074 IDM_LANG_MMIXAL | (sem item próprio no menu) Language/M/Mmixal | (a) |  |  |
| 46075 IDM_LANG_NIM | (sem item próprio no menu) Language/N/Nim | (a) |  |  |
| 46076 IDM_LANG_NNCRONTAB | (sem item próprio no menu) Language/N/Nncrontab | (a) |  |  |
| 46077 IDM_LANG_OSCRIPT | (sem item próprio no menu) Language/O/Oscript | (a) |  |  |
| 46078 IDM_LANG_REBOL | (sem item próprio no menu) Language/R/Rebol | (a) |  |  |
| 46079 IDM_LANG_REGISTRY | (sem item próprio no menu) Language/R/Registry | (a) |  |  |
| 46080 IDM_LANG_RUST | (sem item próprio no menu) Language/R/Rust | (a) |  |  |
| 46081 IDM_LANG_SPICE | (sem item próprio no menu) Language/S/Spice | (a) |  |  |
| 46082 IDM_LANG_TXT2TAGS | (sem item próprio no menu) Language/T/Txt2tags | (a) |  |  |
| 46083 IDM_LANG_VISUALPROLOG | (sem item próprio no menu) Language/V/Visualprolog | (a) |  |  |
| 46084 IDM_LANG_TYPESCRIPT | (sem item próprio no menu) Language/T/TypeScript | (a) |  |  |
| 46085 IDM_LANG_JSON5 | (sem item próprio no menu) Language/J/JSON5 | (a) |  |  |
| 46086 IDM_LANG_MSSQL | (sem item próprio no menu) IDM_LANG_MSSQL | (a) |  |  |
| 46087 IDM_LANG_GDSCRIPT | (sem item próprio no menu) Language/G/Gdscript | (a) |  |  |
| 46088 IDM_LANG_HOLLYWOOD | (sem item próprio no menu) Language/H/Hollywood | (a) |  |  |
| 46089 IDM_LANG_GOLANG | (sem item próprio no menu) Language/User Defined Language/Go | (a) |  |  |
| 46090 IDM_LANG_RAKU | (sem item próprio no menu) Language/R/Raku | (a) |  |  |
| 46091 IDM_LANG_TOML | (sem item próprio no menu) Language/T/Toml | (a) |  |  |
| 46092 IDM_LANG_SAS | (sem item próprio no menu) Language/S/Sas | (a) |  |  |
| 46093 IDM_LANG_ERRORLIST | (sem item próprio no menu) Language/E/Errorlist | (a) |  |  |
| 46094 IDM_LANG_ESCSEQ | (sem item próprio no menu) IDM_LANG_ESCSEQ | (a) |  |  |
| 46095 IDM_LANG_STTXT | (sem item próprio no menu) Language/S/Structured Text | (a) |  |  |
| 46250 IDM_LANG_USER_DLG | (sem item próprio no menu) Language/Define your language... | (c) | IDM sem ação ligada no Quill (não entra no varrimento) | ligar a ação e escrever o caso |
| 46300 IDM_LANG_OPENUDLDIR | (sem item próprio no menu) Language/Open user defined languages folder | (c) | IDM sem ação ligada no Quill (não entra no varrimento) | ligar a ação e escrever o caso |
| 46301 IDM_LANG_UDLCOLLECTION_PROJECT_SITE | (sem item próprio no menu) Language/User Defined Language Collection Site | (c) | IDM sem ação ligada no Quill (não entra no varrimento) | ligar a ação e escrever o caso |
| 48008 IDM_SETTING_TRAYICON | (sem item próprio no menu) Settings/System Tray Icon | (b) | não classificado pelo gerador. Também não mudou nada observável no documento de teste (ver seção 2). | a definir |
| 48010 IDM_SETTING_REMEMBER_LAST_SESSION | (sem item próprio no menu) Settings/Remember Last Session | (b) | não classificado pelo gerador. Também não mudou nada observável no documento de teste (ver seção 2). | a definir |
| 48014 IDM_SETTING_OPENPLUGINSDIR | (sem item próprio no menu) Settings/Open Plugins Folder | (b) | não classificado pelo gerador. Também não mudou nada observável no documento de teste (ver seção 2). | a definir |
| 48015 IDM_SETTING_PLUGINADM | (sem item próprio no menu) Settings/Plugins... | (b) | não classificado pelo gerador. | a definir |
| 48016 IDM_SETTING_SHORTCUT_MAPPER_MACRO | (sem item próprio no menu) Settings/Shortcut Mapper (Macros)... | (b) | não classificado pelo gerador. | a definir |
| 48017 IDM_SETTING_SHORTCUT_MAPPER_RUN | (sem item próprio no menu) Settings/Shortcut Mapper (Run Commands)... | (b) | não classificado pelo gerador. | a definir |

## 2. Comandos disparados que não mudaram nada observável (157)

Classes (escritas à mão, uma por comando): **legítimo** = falta uma precondição no documento de teste (dita); **lacuna da medição** = o efeito é um estado que a impressão digital não lê, então precisa de teste de resultado; **artefato corrigido** = a medição não via o efeito e foi consertada, o comando deve SAIR desta lista; **diferença** = comportamento diferente do Notepad++, com o trecho dele.

| Classe | Quantidade |
|---|---|
| legítimo (falta precondição) | 116 |
| lacuna da medição (estado não lido) | 25 |
| artefato da medição, corrigido | 14 |
| diferença contra o Notepad++, corrigida | 0 |
| diferença contra o Notepad++, ABERTA | 0 |
| NÃO CLASSIFICADO | 2 |

| IDM | Comando | Classe | Explicação / precondição | Código do Notepad++ |
|---|---|---|---|---|
| 10001 IDM_VIEW_GOTO_ANOTHER_VIEW | View > Move/Clone Current Document > Move to Other View | legítimo (falta precondição) | precisa de duas vistas com conteúdo; a vista secundária não está aberta |  |
| 10003 IDM_VIEW_GOTO_NEW_INSTANCE | View > Move/Clone Current Document > Move to New Instance | legítimo (falta precondição) | abre outra instância do programa; em modo de teste (QUILL_HEADLESS) nenhum processo é iniciado |  |
| 10004 IDM_VIEW_LOAD_IN_NEW_INSTANCE | View > Move/Clone Current Document > Open in New Instance | legítimo (falta precondição) | abre outra instância do programa; em modo de teste (QUILL_HEADLESS) nenhum processo é iniciado |  |
| 10006 IDM_VIEW_GOTO_END | View > Tab > Move to End | legítimo (falta precondição) | precisa de mais de uma aba aberta; o varrimento tem uma só |  |
| 41014 IDM_FILE_RELOAD | File > Reload from Disk | legítimo (falta precondição) | precisa de um arquivo no disco; o documento de teste não tem caminho |  |
| 41016 IDM_FILE_DELETE | File > Move to Recycle Bin | legítimo (falta precondição) | precisa de um arquivo no disco; o documento de teste não tem caminho |  |
| 41017 IDM_FILE_RENAME | File > Rename... | legítimo (falta precondição) | precisa de um arquivo no disco; o documento de teste não tem caminho |  |
| 41018 IDM_FILE_CLOSEALL_TORIGHT | File > Close Multiple Documents > Close All to the Right | legítimo (falta precondição) | precisa de mais de uma aba aberta; o varrimento tem uma só |  |
| 41019 IDM_FILE_OPEN_FOLDER | File > Open Containing Folder > Explorer | legítimo (falta precondição) | precisa de um arquivo no disco; o documento de teste não tem caminho |  |
| 41021 IDM_FILE_RESTORELASTCLOSEDFILE | (sem item próprio no menu) File/Restore Last Closed File | legítimo (falta precondição) | nenhum arquivo foi fechado antes (lista de reabrir vazia) |  |
| 41024 IDM_FILE_CLOSEALL_UNCHANGED | File > Close Multiple Documents > Close All Unchanged | legítimo (falta precondição) | o único documento está alterado, então não há "sem alteração" para fechar |  |
| 41025 IDM_FILE_CONTAININGFOLDERASWORKSPACE | File > Open Containing Folder > Folder as Workspace | legítimo (falta precondição) | abre a janela de escolher pasta; o fechador do teste a cancela |  |
| 42004 IDM_EDIT_REDO | Edit > Redo | legítimo (falta precondição) | nada para refazer: o histórico de desfazer está vazio |  |
| 42012 IDM_EDIT_SPLIT_LINES | Edit > Line Operations > Split Lines | legítimo (falta precondição) | nenhuma linha passa da largura da margem |  |
| 42014 IDM_EDIT_LINE_UP | Edit > Line Operations > Move Up Current Line | legítimo (falta precondição) | a seleção começa na primeira linha, que não tem para onde subir |  |
| 42018 IDM_MACRO_STARTRECORDINGMACRO | Macro > Start Recording | lacuna da medição (estado não lido) | o efeito é o estado interno de gravação/âncora de macro, que a impressão digital não lê |  |
| 42019 IDM_MACRO_STOPRECORDINGMACRO | Macro > Stop Recording | lacuna da medição (estado não lido) | o efeito é o estado interno de gravação/âncora de macro, que a impressão digital não lê |  |
| 42020 IDM_EDIT_BEGINENDSELECT | Edit > Begin/End Select | lacuna da medição (estado não lido) | o efeito é o estado interno de gravação/âncora de macro, que a impressão digital não lê |  |
| 42021 IDM_MACRO_PLAYBACKRECORDEDMACRO | Macro > Playback | lacuna da medição (estado não lido) | o efeito é o estado interno de gravação/âncora de macro, que a impressão digital não lê |  |
| 42022 IDM_EDIT_BLOCK_COMMENT | Edit > Comment/Uncomment > Toggle Single Line Comment | legítimo (falta precondição) | texto sem linguagem não tem símbolo de comentário (o Notepad++ também não faz nada em "Normal text"; com linguagem C o resultado é conferido) |  |
| 42023 IDM_EDIT_STREAM_COMMENT | Edit > Comment/Uncomment > Block Comment | legítimo (falta precondição) | texto sem linguagem não tem símbolo de comentário (o Notepad++ também não faz nada em "Normal text"; com linguagem C o resultado é conferido) |  |
| 42026 IDM_EDIT_RTL | View > Text Direction RTL | lacuna da medição (estado não lido) | o efeito é a direção do layout da vista, que a impressão digital não lê (o resultado é conferido no bloco de estados) |  |
| 42027 IDM_EDIT_LTR | View > Text Direction LTR | lacuna da medição (estado não lido) | o efeito é a direção do layout da vista, que a impressão digital não lê (o resultado é conferido no bloco de estados) |  |
| 42031 IDM_EDIT_CURRENTDIRTOCLIP | Edit > Copy to Clipboard > Copy Current Dir. Path | legítimo (falta precondição) | documento sem arquivo: a pasta de "new 1" é vazia (pathRemoveFileSpec), então nada é copiado | NppCommands.cpp: case IDM_EDIT_CURRENTDIRTOCLIP |
| 42033 IDM_EDIT_TOGGLESYSTEMREADONLY | Edit > Read-Only Attribute in Windows | legítimo (falta precondição) | precisa de um arquivo no disco; o documento de teste não tem caminho |  |
| 42035 IDM_EDIT_BLOCK_COMMENT_SET | Edit > Comment/Uncomment > Single Line Comment | legítimo (falta precondição) | texto sem linguagem não tem símbolo de comentário (o Notepad++ também não faz nada em "Normal text"; com linguagem C o resultado é conferido) |  |
| 42036 IDM_EDIT_BLOCK_UNCOMMENT | Edit > Comment/Uncomment > Single Line Uncomment | legítimo (falta precondição) | texto sem linguagem não tem símbolo de comentário (o Notepad++ também não faz nada em "Normal text"; com linguagem C o resultado é conferido) |  |
| 42038 IDM_EDIT_PASTE_AS_HTML | Edit > Paste Special > Paste HTML Content | legítimo (falta precondição) | a área de transferência tem só texto simples, sem tipo HTML nem RTF |  |
| 42039 IDM_EDIT_PASTE_AS_RTF | Edit > Paste Special > Paste RTF Content | legítimo (falta precondição) | a área de transferência tem só texto simples, sem tipo HTML nem RTF |  |
| 42047 IDM_EDIT_STREAM_UNCOMMENT | Edit > Comment/Uncomment > Block Uncomment | legítimo (falta precondição) | texto sem linguagem não tem símbolo de comentário (o Notepad++ também não faz nada em "Normal text"; com linguagem C o resultado é conferido) |  |
| 42048 IDM_EDIT_COPY_BINARY | Edit > Paste Special > Copy Binary Content | lacuna da medição (estado não lido) | copia a seleção como dado binário (tipo MIME próprio); a impressão digital lê só o texto da área de transferência |  |
| 42082 IDM_EDIT_COPY_LINK | (sem item próprio no menu) Edit/Copy Link | legítimo (falta precondição) | o cursor não está sobre um endereço |  |
| 42090 IDM_EDIT_MULTISELECTALL | Edit > Multi-select All > Ignore Case  Whole Word | legítimo (falta precondição) | seleciona ocorrências de UMA palavra; a seleção do teste é um bloco de várias linhas com uma só ocorrência |  |
| 42091 IDM_EDIT_MULTISELECTALLMATCHCASE | Edit > Multi-select All > Match Case Only | legítimo (falta precondição) | seleciona ocorrências de UMA palavra; a seleção do teste é um bloco de várias linhas com uma só ocorrência |  |
| 42092 IDM_EDIT_MULTISELECTALLWHOLEWORD | Edit > Multi-select All > Match Whole Word Only | legítimo (falta precondição) | seleciona ocorrências de UMA palavra; a seleção do teste é um bloco de várias linhas com uma só ocorrência |  |
| 42093 IDM_EDIT_MULTISELECTALLMATCHCASEWHOLEWORD | Edit > Multi-select All > Match Case  Whole Word | legítimo (falta precondição) | seleciona ocorrências de UMA palavra; a seleção do teste é um bloco de várias linhas com uma só ocorrência |  |
| 42094 IDM_EDIT_MULTISELECTNEXT | Edit > Multi-select Next > Ignore Case  Whole Word | legítimo (falta precondição) | seleciona ocorrências de UMA palavra; a seleção do teste é um bloco de várias linhas com uma só ocorrência |  |
| 42095 IDM_EDIT_MULTISELECTNEXTMATCHCASE | Edit > Multi-select Next > Match Case Only | legítimo (falta precondição) | seleciona ocorrências de UMA palavra; a seleção do teste é um bloco de várias linhas com uma só ocorrência |  |
| 42096 IDM_EDIT_MULTISELECTNEXTWHOLEWORD | Edit > Multi-select Next > Match Whole Word Only | legítimo (falta precondição) | seleciona ocorrências de UMA palavra; a seleção do teste é um bloco de várias linhas com uma só ocorrência |  |
| 42097 IDM_EDIT_MULTISELECTNEXTMATCHCASEWHOLEWORD | Edit > Multi-select Next > Match Case  Whole Word | legítimo (falta precondição) | seleciona ocorrências de UMA palavra; a seleção do teste é um bloco de várias linhas com uma só ocorrência |  |
| 42098 IDM_EDIT_MULTISELECTUNDO | Edit > Undo the Latest Added Multi-Select | legítimo (falta precondição) | não há multisseleção em andamento |  |
| 42099 IDM_EDIT_MULTISELECTSSKIP | Edit > Skip Current  Go to Next Multi-select | legítimo (falta precondição) | não há multisseleção em andamento |  |
| 42103 IDM_EDIT_CLEARREADONLYFORALLDOCS | Edit > Read-Only in Notepad++ > Clear Read-Only for All Documents | legítimo (falta precondição) | nenhum documento está marcado como só de leitura |  |
| 43002 IDM_SEARCH_FINDNEXT | Search > Find Next | legítimo (falta precondição) | sem termo de busca ou sem outra ocorrência do texto selecionado / sem resultados de busca |  |
| 43003 IDM_SEARCH_REPLACE | Search > Replace... | lacuna da medição (estado não lido) | abre uma janela não modal que um comando anterior do varrimento já tinha aberto; a impressão digital não vê janela que continua aberta |  |
| 43006 IDM_SEARCH_NEXT_BOOKMARK | Search > Bookmark > Next Bookmark | legítimo (falta precondição) | não há linha com favorito neste documento |  |
| 43007 IDM_SEARCH_PREV_BOOKMARK | Search > Bookmark > Previous Bookmark | legítimo (falta precondição) | não há linha com favorito neste documento |  |
| 43008 IDM_SEARCH_CLEAR_BOOKMARKS | Search > Bookmark > Clear All Bookmarks | legítimo (falta precondição) | não há linha com favorito neste documento |  |
| 43010 IDM_SEARCH_FINDPREV | Search > Find Previous | legítimo (falta precondição) | sem termo de busca ou sem outra ocorrência do texto selecionado / sem resultados de busca |  |
| 43011 IDM_SEARCH_FINDINCREMENT | Search > Incremental Search | lacuna da medição (estado não lido) | abre uma janela não modal que um comando anterior do varrimento já tinha aberto; a impressão digital não vê janela que continua aberta |  |
| 43013 IDM_SEARCH_FINDINFILES | Search > Find in Files... | lacuna da medição (estado não lido) | abre uma janela não modal que um comando anterior do varrimento já tinha aberto; a impressão digital não vê janela que continua aberta |  |
| 43014 IDM_SEARCH_VOLATILE_FINDNEXT | Search > Find (Volatile) Next | legítimo (falta precondição) | sem termo de busca ou sem outra ocorrência do texto selecionado / sem resultados de busca |  |
| 43015 IDM_SEARCH_VOLATILE_FINDPREV | Search > Find (Volatile) Previous | legítimo (falta precondição) | sem termo de busca ou sem outra ocorrência do texto selecionado / sem resultados de busca |  |
| 43018 IDM_SEARCH_CUTMARKEDLINES | Search > Bookmark > Cut Bookmarked Lines | legítimo (falta precondição) | não há linha com favorito neste documento |  |
| 43019 IDM_SEARCH_COPYMARKEDLINES | Search > Bookmark > Copy Bookmarked Lines | legítimo (falta precondição) | não há linha com favorito neste documento |  |
| 43020 IDM_SEARCH_PASTEMARKEDLINES | Search > Bookmark > Paste to (Replace) Bookmarked Lines | legítimo (falta precondição) | não há linha com favorito neste documento |  |
| 43021 IDM_SEARCH_DELETEMARKEDLINES | Search > Bookmark > Remove Bookmarked Lines | legítimo (falta precondição) | não há linha com favorito neste documento |  |
| 43022 IDM_SEARCH_MARKALLEXT1 | Search > Style All Occurrences of Token > Using 1st Style | artefato da medição, corrigido | marca ocorrências com um estilo (indicador); a medição não lia indicadores. Corrigido: deve sair da lista |  |
| 43023 IDM_SEARCH_UNMARKALLEXT1 | Search > Clear Style > Clear 1st Style | legítimo (falta precondição) | não há marca de estilo para limpar |  |
| 43024 IDM_SEARCH_MARKALLEXT2 | Search > Style All Occurrences of Token > Using 2nd Style | artefato da medição, corrigido | marca ocorrências com um estilo (indicador); a medição não lia indicadores. Corrigido: deve sair da lista |  |
| 43025 IDM_SEARCH_UNMARKALLEXT2 | Search > Clear Style > Clear 2nd Style | legítimo (falta precondição) | não há marca de estilo para limpar |  |
| 43026 IDM_SEARCH_MARKALLEXT3 | Search > Style All Occurrences of Token > Using 3rd Style | artefato da medição, corrigido | marca ocorrências com um estilo (indicador); a medição não lia indicadores. Corrigido: deve sair da lista |  |
| 43027 IDM_SEARCH_UNMARKALLEXT3 | Search > Clear Style > Clear 3rd Style | legítimo (falta precondição) | não há marca de estilo para limpar |  |
| 43028 IDM_SEARCH_MARKALLEXT4 | Search > Style All Occurrences of Token > Using 4th Style | artefato da medição, corrigido | marca ocorrências com um estilo (indicador); a medição não lia indicadores. Corrigido: deve sair da lista |  |
| 43029 IDM_SEARCH_UNMARKALLEXT4 | Search > Clear Style > Clear 4th Style | legítimo (falta precondição) | não há marca de estilo para limpar |  |
| 43030 IDM_SEARCH_MARKALLEXT5 | Search > Style All Occurrences of Token > Using 5th Style | artefato da medição, corrigido | marca ocorrências com um estilo (indicador); a medição não lia indicadores. Corrigido: deve sair da lista |  |
| 43031 IDM_SEARCH_UNMARKALLEXT5 | Search > Clear Style > Clear 5th Style | legítimo (falta precondição) | não há marca de estilo para limpar |  |
| 43032 IDM_SEARCH_CLEARALLMARKS | Search > Clear Style > Clear all Styles | legítimo (falta precondição) | não há marca de estilo para limpar |  |
| 43033 IDM_SEARCH_GOPREVMARKER1 | Search > Jump Up > 1st Style | legítimo (falta precondição) | não há marca de estilo para onde saltar |  |
| 43034 IDM_SEARCH_GOPREVMARKER2 | Search > Jump Up > 2nd Style | legítimo (falta precondição) | não há marca de estilo para onde saltar |  |
| 43035 IDM_SEARCH_GOPREVMARKER3 | Search > Jump Up > 3rd Style | legítimo (falta precondição) | não há marca de estilo para onde saltar |  |
| 43036 IDM_SEARCH_GOPREVMARKER4 | Search > Jump Up > 4th Style | legítimo (falta precondição) | não há marca de estilo para onde saltar |  |
| 43037 IDM_SEARCH_GOPREVMARKER5 | Search > Jump Up > 5th Style | legítimo (falta precondição) | não há marca de estilo para onde saltar |  |
| 43038 IDM_SEARCH_GOPREVMARKER_DEF | Search > Jump Up > Find Mark Style | legítimo (falta precondição) | não há marca de estilo para onde saltar |  |
| 43039 IDM_SEARCH_GONEXTMARKER1 | Search > Jump Down > 1st Style | legítimo (falta precondição) | não há marca de estilo para onde saltar |  |
| 43040 IDM_SEARCH_GONEXTMARKER2 | Search > Jump Down > 2nd Style | legítimo (falta precondição) | não há marca de estilo para onde saltar |  |
| 43041 IDM_SEARCH_GONEXTMARKER3 | Search > Jump Down > 3rd Style | legítimo (falta precondição) | não há marca de estilo para onde saltar |  |
| 43042 IDM_SEARCH_GONEXTMARKER4 | Search > Jump Down > 4th Style | legítimo (falta precondição) | não há marca de estilo para onde saltar |  |
| 43043 IDM_SEARCH_GONEXTMARKER5 | Search > Jump Down > 5th Style | legítimo (falta precondição) | não há marca de estilo para onde saltar |  |
| 43044 IDM_SEARCH_GONEXTMARKER_DEF | Search > Jump Down > Find Mark Style | legítimo (falta precondição) | não há marca de estilo para onde saltar |  |
| 43046 IDM_SEARCH_GOTONEXTFOUND | Search > Next Search Result | legítimo (falta precondição) | sem termo de busca ou sem outra ocorrência do texto selecionado / sem resultados de busca |  |
| 43047 IDM_SEARCH_GOTOPREVFOUND | Search > Previous Search Result | legítimo (falta precondição) | sem termo de busca ou sem outra ocorrência do texto selecionado / sem resultados de busca |  |
| 43048 IDM_SEARCH_SETANDFINDNEXT | Search > Select and Find Next | legítimo (falta precondição) | sem termo de busca ou sem outra ocorrência do texto selecionado / sem resultados de busca |  |
| 43049 IDM_SEARCH_SETANDFINDPREV | Search > Select and Find Previous | legítimo (falta precondição) | sem termo de busca ou sem outra ocorrência do texto selecionado / sem resultados de busca |  |
| 43054 IDM_SEARCH_MARK | Search > Mark... | lacuna da medição (estado não lido) | abre uma janela não modal que um comando anterior do varrimento já tinha aberto; a impressão digital não vê janela que continua aberta |  |
| 43055 IDM_SEARCH_STYLE1TOCLIP | Search > Copy Styled Text > 1st Style | legítimo (falta precondição) | não há texto marcado para copiar |  |
| 43056 IDM_SEARCH_STYLE2TOCLIP | Search > Copy Styled Text > 2nd Style | legítimo (falta precondição) | não há texto marcado para copiar |  |
| 43057 IDM_SEARCH_STYLE3TOCLIP | Search > Copy Styled Text > 3rd Style | legítimo (falta precondição) | não há texto marcado para copiar |  |
| 43058 IDM_SEARCH_STYLE4TOCLIP | Search > Copy Styled Text > 4th Style | legítimo (falta precondição) | não há texto marcado para copiar |  |
| 43059 IDM_SEARCH_STYLE5TOCLIP | Search > Copy Styled Text > 5th Style | legítimo (falta precondição) | não há texto marcado para copiar |  |
| 43060 IDM_SEARCH_ALLSTYLESTOCLIP | Search > Copy Styled Text > All Styles | legítimo (falta precondição) | não há texto marcado para copiar |  |
| 43061 IDM_SEARCH_MARKEDTOCLIP | (sem item próprio no menu) IDM_SEARCH_MARKEDTOCLIP | legítimo (falta precondição) | não há texto marcado para copiar |  |
| 43062 IDM_SEARCH_MARKONEEXT1 | Search > Style One Token > Using 1st Style | artefato da medição, corrigido | marca ocorrências com um estilo (indicador); a medição não lia indicadores. Corrigido: deve sair da lista |  |
| 43063 IDM_SEARCH_MARKONEEXT2 | Search > Style One Token > Using 2nd Style | artefato da medição, corrigido | marca ocorrências com um estilo (indicador); a medição não lia indicadores. Corrigido: deve sair da lista |  |
| 43064 IDM_SEARCH_MARKONEEXT3 | Search > Style One Token > Using 3rd Style | artefato da medição, corrigido | marca ocorrências com um estilo (indicador); a medição não lia indicadores. Corrigido: deve sair da lista |  |
| 43065 IDM_SEARCH_MARKONEEXT4 | Search > Style One Token > Using 4th Style | artefato da medição, corrigido | marca ocorrências com um estilo (indicador); a medição não lia indicadores. Corrigido: deve sair da lista |  |
| 43066 IDM_SEARCH_MARKONEEXT5 | Search > Style One Token > Using 5th Style | artefato da medição, corrigido | marca ocorrências com um estilo (indicador); a medição não lia indicadores. Corrigido: deve sair da lista |  |
| 43069 IDM_SEARCH_CLEAR_CHANGE_HISTORY | Search > Change History > Clear Change History | NÃO CLASSIFICADO | sem classificação: conferir contra o código do Notepad++ |  |
| 44010 IDM_VIEW_FOLDALL | View > Fold All | legítimo (falta precondição) | texto sem linguagem não tem pontos de dobra |  |
| 44011 IDM_VIEW_DISTRACTIONFREE | View > Distraction Free Mode | lacuna da medição (estado não lido) | muda o estado da janela principal, que o teste nunca exibe |  |
| 44027 IDM_VIEW_ZOOM_SYNC | View > Zoom > Synchronize Across Views | legítimo (falta precondição) | precisa de duas vistas |  |
| 44029 IDM_VIEW_UNFOLDALL | View > Unfold All | legítimo (falta precondição) | texto sem linguagem não tem pontos de dobra |  |
| 44030 IDM_VIEW_FOLD_CURRENT | View > Fold Current Level | legítimo (falta precondição) | texto sem linguagem não tem pontos de dobra |  |
| 44031 IDM_VIEW_UNFOLD_CURRENT | View > Unfold Current Level | legítimo (falta precondição) | texto sem linguagem não tem pontos de dobra |  |
| 44032 IDM_VIEW_FULLSCREENTOGGLE | View > Toggle Full Screen Mode | lacuna da medição (estado não lido) | muda o estado da janela principal, que o teste nunca exibe |  |
| 44033 IDM_VIEW_ZOOMRESTORE | View > Zoom > Restore Default Zoom | legítimo (falta precondição) | o zoom já está no padrão |  |
| 44034 IDM_VIEW_ALWAYSONTOP | View > Always on Top | lacuna da medição (estado não lido) | muda o estado da janela principal, que o teste nunca exibe |  |
| 44035 IDM_VIEW_SYNSCROLLV | View > Synchronize Vertical Scrolling | legítimo (falta precondição) | precisa de duas vistas |  |
| 44036 IDM_VIEW_SYNSCROLLH | View > Synchronize Horizontal Scrolling | legítimo (falta precondição) | precisa de duas vistas |  |
| 44041 IDM_VIEW_WRAP_SYMBOL | View > Show Symbol > Show Wrap Symbol | lacuna da medição (estado não lido) | o efeito é um estado (símbolo de quebra, aba fixada, caracteres de controle, bandeja, sessão) que a impressão digital não lê |  |
| 44048 IDM_PINTAB | (sem item próprio no menu) File/Pin Tab | lacuna da medição (estado não lido) | o efeito é um estado (símbolo de quebra, aba fixada, caracteres de controle, bandeja, sessão) que a impressão digital não lê |  |
| 44050 IDM_VIEW_FOLD | (sem item próprio no menu) IDM_VIEW_FOLD | legítimo (falta precondição) | texto sem linguagem não tem pontos de dobra |  |
| 44051 IDM_VIEW_FOLD_1 | View > Fold Level > 1 | legítimo (falta precondição) | texto sem linguagem não tem pontos de dobra |  |
| 44052 IDM_VIEW_FOLD_2 | View > Fold Level > 2 | legítimo (falta precondição) | texto sem linguagem não tem pontos de dobra |  |
| 44053 IDM_VIEW_FOLD_3 | View > Fold Level > 3 | legítimo (falta precondição) | texto sem linguagem não tem pontos de dobra |  |
| 44054 IDM_VIEW_FOLD_4 | View > Fold Level > 4 | legítimo (falta precondição) | texto sem linguagem não tem pontos de dobra |  |
| 44055 IDM_VIEW_FOLD_5 | View > Fold Level > 5 | legítimo (falta precondição) | texto sem linguagem não tem pontos de dobra |  |
| 44056 IDM_VIEW_FOLD_6 | View > Fold Level > 6 | legítimo (falta precondição) | texto sem linguagem não tem pontos de dobra |  |
| 44057 IDM_VIEW_FOLD_7 | View > Fold Level > 7 | legítimo (falta precondição) | texto sem linguagem não tem pontos de dobra |  |
| 44058 IDM_VIEW_FOLD_8 | View > Fold Level > 8 | legítimo (falta precondição) | texto sem linguagem não tem pontos de dobra |  |
| 44060 IDM_VIEW_UNFOLD | (sem item próprio no menu) IDM_VIEW_UNFOLD | legítimo (falta precondição) | texto sem linguagem não tem pontos de dobra |  |
| 44061 IDM_VIEW_UNFOLD_1 | View > Unfold Level > 1 | legítimo (falta precondição) | texto sem linguagem não tem pontos de dobra |  |
| 44062 IDM_VIEW_UNFOLD_2 | View > Unfold Level > 2 | legítimo (falta precondição) | texto sem linguagem não tem pontos de dobra |  |
| 44063 IDM_VIEW_UNFOLD_3 | View > Unfold Level > 3 | legítimo (falta precondição) | texto sem linguagem não tem pontos de dobra |  |
| 44064 IDM_VIEW_UNFOLD_4 | View > Unfold Level > 4 | legítimo (falta precondição) | texto sem linguagem não tem pontos de dobra |  |
| 44065 IDM_VIEW_UNFOLD_5 | View > Unfold Level > 5 | legítimo (falta precondição) | texto sem linguagem não tem pontos de dobra |  |
| 44066 IDM_VIEW_UNFOLD_6 | View > Unfold Level > 6 | legítimo (falta precondição) | texto sem linguagem não tem pontos de dobra |  |
| 44067 IDM_VIEW_UNFOLD_7 | View > Unfold Level > 7 | legítimo (falta precondição) | texto sem linguagem não tem pontos de dobra |  |
| 44068 IDM_VIEW_UNFOLD_8 | View > Unfold Level > 8 | legítimo (falta precondição) | texto sem linguagem não tem pontos de dobra |  |
| 44072 IDM_VIEW_SWITCHTO_OTHER_VIEW | View > Focus on Another View | legítimo (falta precondição) | precisa de duas vistas |  |
| 44097 IDM_VIEW_MONITORING | View > Monitoring (tail -f) | legítimo (falta precondição) | precisa de um arquivo no disco; o documento de teste não tem caminho |  |
| 44098 IDM_VIEW_TAB_MOVEFORWARD | View > Tab > Move Tab Forward | legítimo (falta precondição) | precisa de mais de uma aba aberta; o varrimento tem uma só |  |
| 44099 IDM_VIEW_TAB_MOVEBACKWARD | View > Tab > Move Tab Backward | legítimo (falta precondição) | precisa de mais de uma aba aberta; o varrimento tem uma só |  |
| 44100 IDM_VIEW_IN_FIREFOX | View > View Current File in > Firefox | legítimo (falta precondição) | abre navegador externo; em modo de teste nenhum processo é iniciado |  |
| 44101 IDM_VIEW_IN_CHROME | View > View Current File in > Chrome | legítimo (falta precondição) | abre navegador externo; em modo de teste nenhum processo é iniciado |  |
| 44102 IDM_VIEW_IN_EDGE | View > View Current File in > Edge | legítimo (falta precondição) | abre navegador externo; em modo de teste nenhum processo é iniciado |  |
| 44103 IDM_VIEW_IN_IE | View > View Current File in > Default Browser | legítimo (falta precondição) | abre navegador externo; em modo de teste nenhum processo é iniciado |  |
| 44104 IDM_VIEW_SWITCHTO_PROJECT_PANEL_1 | (sem item próprio no menu) View/Switch to Project Panel 1 | artefato da medição, corrigido | abre ou foca um painel; a medição não via painéis (janela do teste nunca é mostrada). Corrigido: deve sair da lista |  |
| 44105 IDM_VIEW_SWITCHTO_PROJECT_PANEL_2 | (sem item próprio no menu) View/Switch to Project Panel 2 | artefato da medição, corrigido | abre ou foca um painel; a medição não via painéis (janela do teste nunca é mostrada). Corrigido: deve sair da lista |  |
| 44106 IDM_VIEW_SWITCHTO_PROJECT_PANEL_3 | (sem item próprio no menu) View/Switch to Project Panel 3 | artefato da medição, corrigido | abre ou foca um painel; a medição não via painéis (janela do teste nunca é mostrada). Corrigido: deve sair da lista |  |
| 44108 IDM_VIEW_SWITCHTO_FUNC_LIST | (sem item próprio no menu) View/Switch to Function List | artefato da medição, corrigido | abre ou foca um painel; a medição não via painéis (janela do teste nunca é mostrada). Corrigido: deve sair da lista |  |
| 44110 IDM_VIEW_TAB_COLOUR_NONE | View > Tab > Remove Color | lacuna da medição (estado não lido) | cor da aba é um estado que a impressão digital não lê |  |
| 44111 IDM_VIEW_TAB_COLOUR_1 | View > Tab > Apply Color 1 | lacuna da medição (estado não lido) | cor da aba é um estado que a impressão digital não lê |  |
| 44112 IDM_VIEW_TAB_COLOUR_2 | View > Tab > Apply Color 2 | lacuna da medição (estado não lido) | cor da aba é um estado que a impressão digital não lê |  |
| 44113 IDM_VIEW_TAB_COLOUR_3 | View > Tab > Apply Color 3 | lacuna da medição (estado não lido) | cor da aba é um estado que a impressão digital não lê |  |
| 44114 IDM_VIEW_TAB_COLOUR_4 | View > Tab > Apply Color 4 | lacuna da medição (estado não lido) | cor da aba é um estado que a impressão digital não lê |  |
| 44115 IDM_VIEW_TAB_COLOUR_5 | View > Tab > Apply Color 5 | lacuna da medição (estado não lido) | cor da aba é um estado que a impressão digital não lê |  |
| 44130 IDM_VIEW_NPC | View > Show Symbol > Show Non-Printing Characters | lacuna da medição (estado não lido) | o efeito é um estado (símbolo de quebra, aba fixada, caracteres de controle, bandeja, sessão) que a impressão digital não lê |  |
| 45002 IDM_FORMAT_TOUNIX | Edit > EOL Conversion > Unix (LF) | legítimo (falta precondição) | o documento já está em fim de linha Unix |  |
| 48008 IDM_SETTING_TRAYICON | (sem item próprio no menu) Settings/System Tray Icon | lacuna da medição (estado não lido) | o efeito é um estado (símbolo de quebra, aba fixada, caracteres de controle, bandeja, sessão) que a impressão digital não lê |  |
| 48010 IDM_SETTING_REMEMBER_LAST_SESSION | (sem item próprio no menu) Settings/Remember Last Session | lacuna da medição (estado não lido) | o efeito é um estado (símbolo de quebra, aba fixada, caracteres de controle, bandeja, sessão) que a impressão digital não lê |  |
| 48014 IDM_SETTING_OPENPLUGINSDIR | (sem item próprio no menu) Settings/Open Plugins Folder | legítimo (falta precondição) | abre o gerenciador de arquivos externo |  |
| 50001 IDM_EDIT_AUTOCOMPLETE_CURRENTFILE | Edit > Auto-Completion > Word Completion | NÃO CLASSIFICADO | sem classificação: conferir contra o código do Notepad++ |  |
| 50002 IDM_EDIT_FUNCCALLTIP | Edit > Auto-Completion > Function Parameters Hint | legítimo (falta precondição) | não há chamada de função com dica no cursor |  |
| 50006 IDM_EDIT_AUTOCOMPLETE_PATH | Edit > Auto-Completion > Path Completion | legítimo (falta precondição) | o texto sob o cursor não é um caminho |  |
| 50010 IDM_EDIT_FUNCCALLTIP_PREVIOUS | Edit > Auto-Completion > Function Parameters Previous Hint | legítimo (falta precondição) | não há chamada de função com dica no cursor |  |
| 50011 IDM_EDIT_FUNCCALLTIP_NEXT | Edit > Auto-Completion > Function Parameters Next Hint | legítimo (falta precondição) | não há chamada de função com dica no cursor |  |

Saíram da lista depois das correções (medido): 42029, 42030, 42051, 42052, 43005, 43045, 43050

Corrigidos mas AINDA sem efeito (a correção não bastou): 43022, 43024, 43026, 43028, 43030, 43062, 43063, 43064, 43065, 43066, 44104, 44105, 44106, 44108

## 3. O que ficou sem teste, com a causa

Causa **confirmada** = aparece na evidência gravada pelo CI (abaixo de cada item). Solução marcada como candidata não foi executada.

### Área de transferência dentro do Wayland sem teclado (15 testes)

Causa: CONFIRMADA pela medição: dentro do weston o Qt vê 0 teclado(s) e a área de transferência não faz ida e volta (`plataforma=wayland teclados=0 janela_ativa=0 area_ida_volta=0`). Sem teclado não há janela com foco, e no Wayland só a janela com foco usa a área de transferência.

Mudança que resolve: compositor de teste com um assento (wl_seat) com teclado virtual: wlroots em modo headless com o protocolo virtual-keyboard (por exemplo `cage`/`sway` com `WLR_BACKENDS=headless`) e `wtype` para dar foco. SOLUÇÃO CANDIDATA, AINDA NÃO EXECUTADA.

Testes afetados: copiar as linhas marcadas não altera o texto; recortar copia as linhas marcadas e as apaga; copiar o texto marcado com o estilo 1; colar nas linhas marcadas, na ordem; Copiar o nome do arquivo atual; Copiar o link sob o cursor; preferências: copiar sem seleção copia a linha; NppExport copia o HTML para a área de transferência; colar conteúdo HTML; colar conteúdo RTF; comando: copia para a área de transferência; comando: cola da área de transferência; comando: desfaz; comando: refaz; comando: copia o nome do documento sem título.


## 4. Diferenças contra o Notepad++ ainda abertas

- Diferenças classificadas como abertas na seção 2: **0**
- Itens de menu do Notepad++ sem equivalente no Quill (`NppMenuLayout.inc.unmatched.txt`, medido pelo gerador de menus): **4**
  - search/copy styled text | Find Mark Style [IDM_SEARCH_MARKEDTOCLIP]
  - | ＋ [IDM_FILE_NEW]
  - ▼ | Recent Window [IDM_DROPLIST_LIST]
  - | ✕ [IDM_FILE_CLOSE]
- Lacunas conhecidas listadas em `docs/PARITY.md` ("Lacunas conhecidas"): **18**
  - Leitor de tela: o Orca 46 de verdade, com o AT-SPI, em tela virtual (`tools/test_screen_reader.sh`). Ele fala a janela, o editor, a linha atual, os itens de menu, o movimento do cursor e a seleção. O NVDA só existe no 
  - SFTP, FTPS implícito (`ftps://`) e FTPS explícito (`ftpes://`): servidores de verdade (sshd e pyftpdlib com TLS), abrir e salvar; o plugin pergunta se confia na chave ou no certificado na primeira conexão.
  - Impressão: impressora CUPS de verdade (saída em arquivo PostScript), além do PDF.
  - Temas: os 23 renderizados no programa e conferidos contra o arquivo do tema (fundo, margem de números, dobras).
  - Idiomas: os 96 arquivos do Notepad++ carregados; cada um com os nomes dos menus principais do arquivo e os mesmos 674 itens de menu do inglês (`tools/check_languages.py`, no CI).
  - Instalação: o `.deb` construído e instalado num Ubuntu 22.04 limpo (Qt 6.2.4), com o programa abrindo a janela; atualizar 0.1.1 → 0.1.2, remover, reinstalar e purgar sem deixar arquivo para trás.
  - AppImage: gerado no Ubuntu 22.04 e executado num Ubuntu 22.04 **sem nenhum pacote do Qt instalado** (só as bibliotecas gráficas que todo desktop tem: libEGL, libGL, libOpenGL, libxkbcommon). Abre o arquivo e desenha a 
  - Gerenciador de arquivos: `quill.desktop` validado (`desktop-file-validate`, conferido no CI), associação de tipos (`xdg-mime`) e abertura do arquivo pela linha `Exec` do `.desktop`, como o gerenciador faz.
  - Sessão gráfica: X11 e **Wayland nativo** (compositor weston de verdade, com o plugin `qt6-wayland`, que agora entra como recomendado do `.deb`). Sem ele, o Qt cai no X11/XWayland, que também funciona.
  - Modo escuro do sistema: com "acompanhar o sistema" ligado, o Quill troca de claro para escuro na hora, sem reiniciar, e avisa os plugins (`NPPN_DARKMODECHANGED`).
  - Tela de alta resolução: a janela e os ícones em escala 2x (`QT_SCALE_FACTOR=2`), sem corte nem borrão.
  - Queda do programa: `kill -9` com texto não salvo; o texto volta ao abrir, em uma só aba (`tools/test_crash_recovery.sh`). O backup é a cada 7 segundos, como o instantâneo do Notepad++.
  - Cenários difíceis (`tools/test_scenarios.sh` e autoteste): arquivo de uma linha só com 10 MB, fins de linha misturados no mesmo
  - SDK: o pacote publicado na release é extraído, o plugin de exemplo é compilado com cmake e o Quill o carrega (no CI, a cada commit).
  - Arquivos difíceis: 111 MB (abre em 9 s), binário de 5 MB (abre como ANSI), nome com acento, somente leitura, latin1 e UTF-16.
  - Impressora de papel: o dono testa na máquina dele. Aqui a impressão foi testada com o CUPS (saída em arquivo PostScript) e em PDF.
  - NVDA: existe só no Windows; este programa é para Linux. O leitor de tela do Linux (Orca) é testado a cada mudança.
  - Máquina ARM: o dono não tem. Só é gerado pacote x86_64.
- Comandos em (b) e (c) cujo resultado NUNCA foi comparado com o código do Notepad++: **323** (seção 1). Cada um pode esconder uma diferença; quantas, só os testes dirão.

## 5. Volume pendente: código e teste

### 5a. Volume de CÓDIGO que falta (medido contra o código do Notepad++)

| Item | Quantidade | Natureza |
|---|---|---|
| Itens de menu do Notepad++ sem equivalente no Quill | 4 | MEDIDO (`NppMenuLayout.inc.unmatched.txt`) |
| Mensagens `NPPM_` da API de plugins sem tratamento (de 118) | 0 | MEDIDO (nome ausente em PluginHost.cpp) |
| Notificações `NPPN_` nunca enviadas (de 32) | 0 | MEDIDO (nome ausente no código) |
| Opções de configuração que o Notepad++ lê (`Parameters.cpp`) e que o Quill não referencia (de 357) | 209 | MEDIDO COMO APROXIMAÇÃO: o Quill pode usar outro nome; cada uma precisa ser classificada em implementada / exclusiva do Windows / falta |
| Comandos sem efeito que podem ser defeito de código (corrigidos na medição mas ainda sem efeito, mais os não classificados) | 16 | MEDIDO; só um teste de resultado diz quais são defeito |
| Lacunas conhecidas em `docs/PARITY.md` | 18 | MEDIDO (contagem de itens) |
| Diferenças abertas contra o Notepad++ (seção 2) | 0 | MEDIDO |
| Itens herdados do AUDITORIA.md (seções 2 e 3), NÃO conferidos contra o código (seção 7) | 24 | MEDIDO (contagem); se estão abertos, só a conferência diz; as Preferências deles se sobrepõem às opções acima |
| **Itens de código a escrever ou avaliar** | **278** | soma; as 209 opções são o maior bloco e dependem de classificação |
| Tamanho atual do código (linhas em app/src e plugins) | 25614 | MEDIDO, só referência |
| Tamanho do código do Notepad++ (linhas em PowerEditor/src) | 159878 | MEDIDO, só referência (inclui o que é só de Windows) |

Opções de configuração sem referência no Quill (lista completa):

`FiF_ignoreunsavedChangesInOpenedFiles`, `HighLightNonHtmlZone`, `ScintID`, `TagAttrHighLight`, `addNewDocumentOnStartup`, `allowAutoCompletion`, `allowBraceMatch`, `allowClickableLink`, `allowSmartHilite`, `autoCBrief`, `autoUpdateMode`, `backSlashIsEscapeCharacterForSql`, `borderWidth`, `bottomHeight`, `brackets`, `buttonsOninactiveTabs`, `ccShow`, `charsAdded`, `columnSel2MultiEdit`, `confirmReplaceInAllOpenDocs`, `curlyBrackets`, `currentLineFrameWidth`, `currentLineIndicator`, `customColorActive`, `customColorDarkText`, `customColorDisabledEdge`, `customColorDisabledText`, `customColorEdge`, `customColorError`, `customColorHotEdge`, `customColorLinkText`, `customColorMain`, `customColorMenuHotTrack`, `customColorText`, `customColorTop`, `customLength`, `customizedFormat`, `darkModeTheme`, `darkTabIconSet`, `darkTabUseTheme`, `darkTbFluentColor`, `darkTbFluentCustomColor`, `darkTbFluentMono`, `darkThemeName`, `darkToolBarIconSet`, `deactivateWordWrap`, `defaultDirPath`, `delimiterSelectionOnEntireDocument`, `directionDown`, `disableAdvancedScrolling`, `disableSelectedTextDragDrop`, `distractionFreeDivPart`, `docPeekOnMap`, `docPeekOnTab`, `doubleQuotes`, `edgeMultiColumnPos`, `enableFoldCmdToggable`, `enableWindowsMode`, `eolShow`, `excluded`, `fifFilterFollowsDoc`, `fifInHiddenFolder`, `fifProjectPanel1`, `fifProjectPanel2`, `fifProjectPanel3`, `fifRecuisive`, `fileSizeMB`, `fileSwitcherExtWidth`, `fileSwitcherNoGroups`, `fileSwitcherPathWidth`, `fileSwitcherWithoutPathColumn`, `fillDirFieldFromActiveDoc`, `fillFindWhatThreshold`, `findDlgAlwaysVisible`, `findDlgHighlightMatches`, `fluentColor`, `fluentCustomColor`, `fluentMono`, `footerFontName`, `footerFontSize`, `footerFontStyle`, `formFeedPageBreak`, `formatChoice`, `fuctionList`, `funcParams`, `gr0`, `gr1`, `gr10`, `gr11`, `gr12`, `gr2`, `gr3`, `gr4`, `gr5`, `gr6`, `gr7`, `gr8`, `gr9`, `headerFontName`, `headerFontSize`, `headerFontStyle`, `hideMenuRightShortcuts`, `htmlXmlTag`, `inSelectionAutocheckThreshold`, `inSubMenu`, `incrementalCount`, `incrementalHighlightAll`, `incrementalMatchCase`, `incrementalSearchBarAtTop`, `indentGuideLine`, `insertSelectedItemUseENTER`, `insertSelectedItemUseTAB`, `internalID`, `intervalDays`, `isChangeHistoryEnabled`, `isEdgeBgMode`, `isFawSymlinkAllowed`, `isFolderDroppedOpenFiles`, `isLessModeOn`, `isMaximized`, `isSearch2ButtonsMode`, `isSnapshotMode`, `langMenuCompact`, `lastUsedDirPath`, `latestSelectedItem`, `leadingChoice`, `leftWidth`, `leftmostDelimiter`, `lightTabIconSet`, `lightTabUseTheme`, `lightTbFluentColor`, `lightTbFluentCustomColor`, `lightTbFluentMono`, `lightThemeName`, `lightToolBarIconSet`, `lineCopyCutWithoutSelection`, `lineNumberDynamicWidth`, `mapFirstVisibleDisplayLine`, `mapFirstVisibleDocLine`, `mapHeight`, `mapHigherPos`, `mapIsWrap`, `mapKByteInDoc`, `mapLastVisibleDocLine`, `mapNbLine`, `mapWidth`, `mapWrapIndentMode`, `margeBottom`, `margeLeft`, `margeRight`, `margeTop`, `matchWord`, `modelDate`, `modelFileLastModifiedDate`, `monospacedFontFindDlg`, `muteSounds`, `nbMaxFindHistoryFilter`, `nbMaxFindHistoryFind`, `nbMaxFindHistoryPath`, `nbMaxFindHistoryReplace`, `networkPathWarningMethod`, `nextUpdateDate`, `npcCustomColor`, `npcIncludeCcUniEOL`, `npcMode`, `npcNoInputC0`, `npcShow`, `onAnotherView`, `openAnsiAsUTF8`, `originalFileLastModifTimestamp`, `originalFileLastModifTimestampHigh`, `parentheses`, `pinButton`, `pluginPanels`, `printOption`, `purgeBeforeEverySearch`, `regexBackward4PowerUser`, `replaceBySpace`, `replaceStopsWithoutFindingNext`, `reverseDefaultOrder`, `rightClickKeepsSelection`, `rightWidth`, `rightmostDelimiter`, `saveDlgExtFilterToAllTypes`, `searchEngineChoice`, `selectedTextForegroundSingleColor`, `showOnlyOneEntryPerFoundLine`, `showOnlyPinnedButton`, `sortFunctionList`, `suppress2GBWarning`, `tabColourId`, `tabCompactLabelLen`, `tabPinned`, `topHeight`, `transparencyMode`, `triggerFromNbChar`, `untitleTabRenamed`, `useContentAsTabName`, `useCustumDir`, `userReadOnly`, `whiteSpaceShow`, `wholeWordOnly`, `workSpaceFile`, `wrapCount`, `wrapSymbolShow`, `wrappedLines`, `writeTechnologyEngine`, `zoom2`, `zoomSync`

### 5b. Volume de TESTE que falta

| Item | Quantidade | Natureza |
|---|---|---|
| Casos de teste de resultado a escrever (um por comando em (b) ou (c)) | 323 | MEDIDO (contagem) |
| ... dos quais só dependem de programa externo falso (xdg-open, programa de Executar) | 13 | MEDIDO |
| Itens de menu sem IDM sem caso de teste | 0 | MEDIDO |
| Itens de cenário sem teste a resolver | 1 | MEDIDO (seção 3) |
| Casos de teste para as 209 opções de configuração (um por opção implementada) | até 209 | MEDIDO como teto; o número real depende da classificação |
| Defeitos que esses casos achariam | ? | PALPITE, não medível antes de escrever. Referência desta sessão (não medida pelo CI): os casos de resultado já escritos acharam 4 defeitos reais em cerca de 170 comandos |

## 6. "100% pronto": definição objetiva e distância

Definição (cada linha é verificável por este arquivo; o que o dono excluiu fica de fora: impressora de papel, NVDA, ARM, uso real):

1. Todo comando com IDM em (a), exceto os que dependem de programa externo, que entram com programa falso: faltam **323** casos de teste.
2. Zero diferença aberta e zero lacuna conhecida contra o Notepad++: faltam **22** (diferenças 0, lacunas do PARITY 18, itens de menu sem equivalente 4).
3. Toda opção de configuração do Notepad++ classificada (implementada, exclusiva do Windows ou a fazer): faltam **209** a classificar (aproximação, ver 5a).
4. Todos os comandos que aparecem sem efeito resolvidos (defeito corrigido ou teste que prove o efeito): **16** suspeitos.
5. Zero item de cenário sem teste: faltam **1** (seção 3).
6b. Itens herdados do AUDITORIA.md conferidos contra o código: faltam **24** conferências (seção 7).
6. API de plugins completa: faltam **0** mensagens e **0** notificações.
7. CI verde com os cenários cobrados: atendido (este arquivo só é gerado depois de todas as etapas de teste passarem).

**Definição do dono (oficial):** o Quill está COMPLETO quando este arquivo, gerado pelo CI, mostrar **0 itens**, contando como itens os defeitos que os testes novos acharem (eles entram aqui como itens novos e precisam ser corrigidos). Ficam de fora, por decisão do dono: uso real, aparência, hardware (impressora de papel), outras distribuições, NVDA e ARM (seção 8).

**Regra de integridade do zero:** o número só vale se ninguém tirou itens da contagem. Por isso: (1) toda mudança em `tools/gen_cobertura.py` que REDUZA o que ele conta precisa de aprovação do dono; (2) toda classificação "só do Windows", "fora de escopo" ou "legítimo" cita o trecho do código do Notepad++ que a justifica; (3) o arquivo só vale se gerado pelo CI, nunca editado à mão.

**Itens de código a escrever ou avaliar: 278. Itens de teste a escrever: 331. Total: 609.** (as linhas se sobrepõem: o mesmo comando pode ser defeito de código e caso de teste, então o número real de trabalhos é igual ou menor.)

## 7. Pendências herdadas de outros documentos

Esta é a lista única: o que estava solto em outros documentos vem para cá. As lacunas do `PARITY.md` estão na seção 4. Os itens abaixo são as seções 2 e 3 do `AUDITORIA.md` (27/11), **não conferidos contra o código**: cada um precisa ser marcado como resolvido, aberto ou só do Windows.

Defeitos achados pelo dono no uso real (`docs/DEFEITOS-DO-DONO.md`): cada um conta como 1 item de código e 1 de teste.

- [ ] (defeito do dono) Arrastar um arquivo da pasta para o Quill não abre o arquivo (provável: o editor consome o evento antes da janela; `MainWindowTools.cpp` dropEvent). Falta teste que simule o soltar.
- [ ] (defeito do dono) Compare: depois de comparar, os dois documentos não ficam lado a lado, um em cada painel (o destaque das linhas e a contagem funcionam). Conferir o comportamento do Compare original.
- [ ] (defeito do dono) Menu Language: "Normal text" aparece duas vezes e o clique não faz nada. Falta teste de que cada item do menu aparece uma vez e de que clicar muda a linguagem.
- [ ] (defeito do dono) Teste de plugins pelo resultado: cada comando de cada plugin (Compare, FTP/SFTP e os demais de `plugins/`) muda algo observável; cada comando aparece uma vez no menu Plugins.
- [ ] (defeito do dono) Idioma Português do Brasil com palavras em inglês: submenu "More" (`NppMenu.cpp`), "More options" e outros textos das Preferências sem tradução. Falta teste que abra menus, diálogos e Preferências em pt-BR e liste o que ficou em inglês.
- [ ] (defeito do dono) Ao abrir um arquivo, a linguagem dele não fica marcada (tique) no menu Language.
- [ ] (defeito do dono) Ao abrir um arquivo `.js`, ele aparece como texto simples sem cores; só ganha as cores ao escolher JavaScript no menu. Todo tipo de arquivo tem que abrir com a linguagem e as cores do seu formato (conferir a detecção por extensão no Notepad++).
- [ ] (não conferido) Barra de abas (17 opções: ocultar, vertical, cores, fechar com botão do meio...)
- [ ] (não conferido) Editor (24 + 14 opções: espessura do cursor, linha atual, quebra, margens...)
- [ ] (não conferido) Modo escuro com cores personalizáveis (25)
- [ ] (não conferido) Margens, borda e régua (22), Novo documento (15), Barra de ferramentas (20)
- [ ] (não conferido) Impressão (35: cabeçalho, rodapé, margens, cores)
- [ ] (não conferido) Backup (13), Autocompletar (20), Pesquisa (10), Diversos (34), Desempenho (10)
- [ ] (não conferido) Associação de arquivos, tamanho de tabulação por linguagem
- [ ] (não conferido) Restaurar documentos não salvos ao reabrir (hot exit). Hoje só há a cópia de segurança e um comando manual.
- [ ] (não conferido) Fechar automaticamente parênteses, colchetes, chaves e aspas.
- [ ] (não conferido) Destacar a tag correspondente em HTML/XML.
- [ ] (não conferido) Lista de funções: o original usa 48 arquivos de regras (`functionList`); o Quill usa regras próprias, mais pobres.
- [ ] (não conferido) Duas vistas reais (dividir a janela, mover e clonar documentos entre vistas). O Quill tem um painel
- [ ] (não conferido) Janela "Windows..." (lista e ordena as abas), Ctrl+Tab por ordem de uso, painel de caracteres ASCII.
- [ ] (não conferido) Salvar e restaurar o tamanho e a posição da janela.
- [ ] (não conferido) Diálogo de linguagem definida pelo usuário completo (pastas, 8 delimitadores, 8 grupos de palavras).
- [ ] (não conferido) Menu Linguagem em submenus por letra; menu Codificação por conjuntos de caracteres.
- [ ] (não conferido) Selecionar e localizar o próximo, comentar/descomentar linha única (alternar), selecionar entre chaves,
- [ ] (não conferido) Cores das abas pelo menu, impressão com cabeçalho e rodapé, dicas de mouse sobre trechos, comparar
- [ ] (não conferido) Verificação visual do conjunto: só vi a janela principal, Preferências e Localizar em captura de tela.
- [ ] (não conferido) Plugins: são equivalentes feitos para o Quill, não os plugins originais (que são DLLs do Windows).
- [ ] (não conferido) Regex: o mesmo motor do Notepad++ (Boost, sintaxe ECMAScript) no editor E na busca em arquivos (corrigido; antes a busca em arquivos usava o QRegularExpression
- [ ] (não conferido) Dobras, indentação automática e palavras-chave foram feitas no fim; falta ajuste fino por linguagem.
- [ ] (não conferido) Muitas mensagens para plugins (`NPPM_`) respondem só ao básico.
- [ ] (não conferido) Idiomas da interface: só inglês e português, por decisão do dono.

## 8. O que este arquivo NÃO mede

Cada linha diz por que não é medido, como passaria a ser e se conta para o "completo" da definição do dono.

| O que não é medido | Por quê | Como passaria a ser medido | Conta para o "completo"? |
|---|---|---|---|
| Defeitos que os 341 casos de teste ainda vão achar | só aparecem quando o teste de resultado existe | escrever os casos (seção 5b); cada defeito achado vira item novo aqui | SIM: entram como itens e precisam ser corrigidos |
| As 209 opções de configuração do Notepad++ | medidas por aproximação: o Quill pode usar outro nome para a mesma opção | classificar uma a uma em implementada, só do Windows (citando o código) ou falta | SIM |
| Itens do AUDITORIA.md (seção 7) | nunca foram conferidos contra o código | conferir um a um e marcar aberto, resolvido ou só do Windows | SIM |
| Uso real do programa pelo dono | não é automatizável | manual de aceitação para o dono (a escrever) | NÃO: excluído pelo dono |
| Aparência e alinhamento visual | o autoteste confere estado, não pixels | capturas de tela comparadas com referência (QUILL_SCREENSHOT existe) | NÃO: excluído pelo dono |
| Hardware: impressora de papel, telas de alta resolução, teclado real no Wayland | o CI não tem o equipamento | teste manual pelo dono, com roteiro | NÃO: excluído pelo dono (papel); Wayland com teclado virtual é a solução candidata da seção 3 |
| Outras distribuições e versões além do Ubuntu 22.04 | o CI só roda o Ubuntu 22.04 | acrescentar contêineres (24.04, Fedora, Debian) ao CI | NÃO: excluído pelo dono |
| Desempenho em máquina fraca e arquivos muito grandes | o runner do CI é rápido e o teste de 10 MB só mede que abre | limite de tempo por operação no CI | NÃO: excluído pelo dono |
| NVDA e ARM | NVDA só existe no Windows; só se gera x86_64 | — | NÃO: excluído pelo dono |

## 9. Fase 2 (segunda temporada): caçar defeitos sem teste de resultado

**Não conta para o zero da Fase 1.** Só começa quando a seção 6 mostrar 0 itens. O que os sanitizadores e os testes de estresse acharem entra numa lista própria desta seção, para a definição de pronto da Fase 1 não mudar no meio do caminho.

| Técnica | O que acharia | Como entraria no CI | Custo |
|---|---|---|---|
| AddressSanitizer e UBSan rodando o autoteste | uso de memória liberada, estouro de buffer, comportamento indefinido (como o editor já fechado do autoteste) | passo novo no CI: compilar com `-fsanitize=address,undefined` e rodar o autoteste | CI mais lento; NÃO medido quantos defeitos acharia |
| Teste de estresse | vazamento e lentidão ao abrir e fechar 5000 vezes, 100 MB num arquivo, mil abas | casos no autoteste com limite de memória e de tempo | médio |
| Arquivos aleatórios (fuzzing simples) | queda ao abrir bytes inválidos, codificações quebradas, linhas gigantes | gerar arquivos aleatórios e abrir cada um, exigindo que o programa continue de pé | baixo |
| Queda e recuperação em laço | perda de sessão depois de `kill -9` em momentos diferentes | repetir o teste de queda com atrasos aleatórios | baixo |
| Wayland com teclado virtual | os 15 testes de área de transferência que hoje não rodam lá (seção 3) | compositor com assento e teclado virtual | médio |

# Auditoria: Quill para Linux contra o Notepad++ original

> **Esta NÃO é a lista medida de pendências** (essa é [`docs/COBERTURA.md`](COBERTURA.md), gerada pelo CI). Os itens da seção 2 deste documento **NÃO foram conferidos contra o código**: podem estar abertos e, fora as Preferências (cerca de 350 controles no Notepad++ contra cerca de 34 no Quill, medidas lá como opções de configuração sem referência), **não estão contados** no COBERTURA. Os itens das seções 2 e 3 já foram copiados para a seção 7 do COBERTURA como "não conferido"; a lista viva é lá, não aqui.

> Este documento registra duas conferências. A primeira (seções 1 em diante) foi feita no começo do desenvolvimento e **todas as lacunas que ela lista foram corrigidas**; as contagens da seção 1 são daquele momento. A segunda, a mais recente, está no fim do arquivo.

Feita lendo o código e os arquivos de idioma do Notepad++ (`PowerEditor/`) e comparando com o Quill (menus
gerados do próprio programa, preferências, código-fonte). Não é um teste de uso: onde não tenho certeza, digo.

## 1. Tamanho

- Notepad++ (`PowerEditor/src`): cerca de 160 mil linhas de C++.
- Quill (hoje): cerca de 20782 linhas no aplicativo e 3496 nos 12 plugins (na primeira conferência eram 18 mil no aplicativo).
- Dos 1075 itens contados como feitos, 617 são `[~]` (parciais). Várias notas dessas linhas estão velhas
  (dizem "cores pendentes" para linguagens que agora têm tema e palavras-chave), então o 88,6% está inflado.
  Uma conta honesta: só `[x]` dá cerca de 458 itens (38%).

## 2. O que falta fazer (lacunas confirmadas)

Preferências (a maior lacuna): o original tem 24 páginas com cerca de 350 controles; o Quill tem 22 páginas
com cerca de 34 controles. Faltam, por exemplo:
- Barra de abas (17 opções: ocultar, vertical, cores, fechar com botão do meio...)
- Editor (24 + 14 opções: espessura do cursor, linha atual, quebra, margens...)
- Modo escuro com cores personalizáveis (25)
- Margens, borda e régua (22), Novo documento (15), Barra de ferramentas (20)
- Impressão (35: cabeçalho, rodapé, margens, cores)
- Backup (13), Autocompletar (20), Pesquisa (10), Diversos (34), Desempenho (10)
- Associação de arquivos, tamanho de tabulação por linguagem

Comportamentos:
- Verificação visual do conjunto: só vi a janela principal, Preferências e Localizar em captura de tela.

## 3. O que está feito mas incompleto ou diferente

- Dobras, indentação automática e palavras-chave foram feitas no fim; falta ajuste fino por linguagem.

## 3b. Itens conferidos contra o código em 2026-12-05

Os itens abaixo saíram das seções 2 e 3 depois de conferidos (código lido e teste citado). Os que continuam nas seções 2 e 3 seguem sem conferência.

- Restaurar documentos não salvos ao reabrir (hot exit). Hoje só há a cópia de segurança e um comando manual. — RESOLVIDO. `MainWindow::closeEvent` (sessão lembrada + `hotExit`) guarda os textos não salvos na cópia da sessão e `restoreSession` os devolve; testado: caso do autoteste "Sair avisa os plugins, grava a sessão com o arquivo aberto e fecha a janela" e `tools/test_crash_recovery.sh` (kill -9 com texto não salvo: o texto volta).
- Fechar automaticamente parênteses, colchetes, chaves e aspas. — RESOLVIDO. `FindOps::autoCloseChar` (opções em Preferências > Autocompletar); testado no autoteste ("fechar sozinho: '(' ganha ')'" e "digitar ')' pula o fecho").
- Destacar a tag correspondente em HTML/XML. — RESOLVIDO. `FindOps::highlightMatchingTags`; testado: "tag correspondente: <b> e </b> destacadas, <a> não".
- Duas vistas reais (dividir a janela, mover e clonar documentos entre vistas). O Quill tem um painel acoplado com o mesmo documento. — RESOLVIDO. Vista principal e secundária com abas próprias, mover e clonar entre vistas, rolagem sincronizada e zoom sincronizado; testados nos blocos 17 e 22 a 27 de `docs/PARITY.md` (clonar/mover sem duplicar aba, `IDM_VIEW_SWITCHTO_OTHER_VIEW`, `IDM_VIEW_ZOOM_SYNC`).
- Janela "Windows..." (lista e ordena as abas), Ctrl+Tab por ordem de uso, painel de caracteres ASCII. — RESOLVIDO. A janela Janelas lista as abas, ativa, fecha e ordena (autoteste "Janelas lista as abas e Ativar leva à aba selecionada" e "Janelas fecha a aba selecionada, refaz a lista e ordena as abas por nome"); Ctrl+Tab por ordem de uso e painel de caracteres têm casos próprios ("Ctrl+Tab por uso: vai ao documento usado antes").
- Menu Linguagem em submenus por letra; menu Codificação por conjuntos de caracteres. — RESOLVIDO. O menu Linguagem tem submenus por letra (Language/A/Actionscript...) e o Codificação tem os conjuntos (Format/Encode in/ISO 8859/...), gerados do `Notepad_plus.rc` do Notepad++ de hoje; o CI compara a tabela a cada commit (`tools/gen_menu_layout.py`, passo "de-para") e `tools/check_languages.py` confere os 674 itens em 96 idiomas.
- Plugins: são equivalentes feitos para o Quill, não os plugins originais (que são DLLs do Windows). FTP só foi testado com `file://`. — SÓ DO WINDOWS (a parte dos plugins originais). O Notepad++ carrega os plugins como DLLs do Windows (`PowerEditor/src/MISC/PluginsManager/PluginsManager.h`, classe `PluginsManager`, `LoadLibrary`), que não rodam no Linux; o Quill traz equivalentes e o mesmo contrato de API. FTP/SFTP/FTPS: testados com servidores de verdade (não só `file://`) e agora com enviar arquivo, enviar ao salvar e navegar na pasta; todos os comandos dos 12 plugins têm caso de resultado (bloco 28 do PARITY).
- Regex: o mesmo motor do Notepad++ (Boost, sintaxe ECMAScript) no editor E na busca em arquivos (corrigido; antes a busca em arquivos usava… — RESOLVIDO. O editor e a busca em arquivos usam o mesmo motor do Notepad++ (Boost, sintaxe ECMAScript) (`FindInFiles::buildPattern`, autoteste "O mesmo motor do editor e do Notepad++ (Boost)").
- Muitas mensagens para plugins (`NPPM_`) respondem só ao básico. — RESOLVIDO. As 118 mensagens `NPPM_` e as 32 notificações `NPPN_` têm tratamento (COBERTURA, seção 5a: 0 sem tratamento) e os casos do autoteste conferem o resultado.
- Idiomas da interface: só inglês e português, por decisão do dono. — RESOLVIDO (a decisão mudou). Os 96 idiomas do Notepad++ carregam, cada um com os mesmos 674 itens de menu (`tools/check_languages.py`, no CI).
- Salvar e restaurar o tamanho e a posição da janela. — RESOLVIDO. `MainWindow::closeEvent` guarda geometria e estado dos painéis e o construtor os restaura; testado: "janela: o tamanho da janela é guardado ao sair e restaurado" (777x555), em X11 e Wayland.
- Diálogo de linguagem definida pelo usuário completo (pastas, 8 delimitadores, 8 grupos de palavras). — RESOLVIDO. `UdlDialog.cpp` tem as 8 listas de palavras, os 8 delimitadores (abre, escape, fecha), as 3 dobras e os comentários, e grava/lê o formato do Notepad++; testado: gravar e recarregar a pasta, exportar no formato do Notepad++ e as UDLs que acompanham o Quill (Markdown, Go).
- Selecionar e localizar o próximo, comentar/descomentar linha única (alternar), selecionar entre chaves, desfazer a última multisseleção, mover/clonar para outra vista ou instância, executar macro várias vezes, vários macros nomeados e salvos (hoje só um macro), atalhos de macros e de comandos "Executar". — RESOLVIDO. Cada comando tem caso de resultado: selecionar e localizar o próximo (bloco 18 do PARITY), alternar comentário de linha, selecionar entre chaves, "Multi-Select Undo" (desfaz a última multisseleção), mover/clonar para a outra vista ou instância (blocos 17 e 32), rodar a macro várias vezes, macros nomeadas e salvas (bloco 25) e atalhos de macros e de comandos do Executar (mapeador de atalhos nas abas Macros e Executar; Executar > Salvar põe o item no menu).
- Cores das abas pelo menu, impressão com cabeçalho e rodapé, dicas de mouse sobre trechos, comparar nomes de menu com o original (a maioria existe com texto um pouco diferente). — RESOLVIDO. Cores das abas pelo menu (IDM_VIEW_TAB_COLOUR_* com caso de resultado), impressão com cabeçalho e rodapé (autoteste "Impressão em PDF: realce, cabeçalho, rodapé e várias páginas"), dicas do mouse (autoteste "dicas do mouse: sobre um endereço... sobre o favorito da margem") e os nomes de menu contra o original (o CI compara os 503 itens do `Notepad_plus.rc` a cada commit, passo "de-para").
- Lista de funções: o original usa 48 arquivos de regras (`functionList`); o Quill usa regras próprias, mais pobres. — RESOLVIDO (item velho). O Quill leva os 48 arquivos de regras do `functionList` do Notepad++ (`app/functionList/*.xml`, mesmo formato) e o analisador `FunctionList::parse`; testado: Python (função solta, métodos, comentário ignorado), JavaScript, a regra "regexGlobalTest", e "as regras das linguagens principais estão instaladas" (20 ou mais).

## 4. O que é impossível ou não faz sentido no Linux

- DLLs de plugins do Windows (formato e API Win32): o Quill usa `.so` próprios.
- Mensagens de plugin com tipos do Windows: `HBITMAP`/`HMENU`/`HWND` de docking, `NPPM_ADDTOOLBARICON*`,
  `NPPM_DARKMODESUBCLASSANDTHEME`, `NPPM_MODELESSDIALOG`, `NPPM_GETWINDOWSVERSION`.
- Lexers externos em DLL, Internet Explorer (`View in IE`), atributo somente leitura do Windows,
  registro do Windows, extensão do menu do Explorer, substituir o Bloco de Notas, instalador MSI/NSIS.
- Atualizador do Notepad++ e gerenciador de plugins do Windows (`-unzipTo`, `-clean`, `-moveFolder`).
- Página de código CP720 (o iconv do Linux não tem).
- Barra de abas em várias linhas (o `QTabBar` do Qt não faz).
- Os outros 93 idiomas: possíveis, mas fora do escopo por decisão sua.
- Pacote AppImage: possível; falta rodar o script autorizado.

## 5. Próximos passos sugeridos (por valor para quem usa)

1. Preferências completas. 2. Restaurar não salvos ao abrir. 3. Fechar parênteses e aspas automaticamente.
4. Lista de funções com as 48 regras do original. 5. Duas vistas reais. 6. Salvar a janela.
7. Tag correspondente, painel de caracteres, janela Windows. 8. UDL completo. 9. Macros nomeados.

## Segunda conferência com o Notepad++ (27/11/2026)

Feita por script contra o código-fonte do Notepad++ (somente leitura):

- **Comandos de menu**: dos 503 `IDM_` tratados em `NppCommands.cpp` e `NppBigSwitch.cpp`, só `IDM_LANG_USER` (base de numeração das linguagens do usuário) não é alcançável por `NPPM_MENUCOMMAND`; todos os outros rodam (menus, janela, linguagens, painéis, barras e bandeja).
- **Atalhos padrão**: os 116 atalhos de `winKeyDefs` (`Parameters.cpp`) estavam diferentes em 85 comandos; agora valem os do Notepad++ (em recortar, copiar, colar, fechar, trocar de aba e completar o atalho antigo continua valendo ao lado). Gerados por `tools/gen_default_shortcuts.py`.
- **Estrutura dos menus**: `tools/gen_menu_layout.py` lê o `Notepad_plus.rc`; 368 itens ligados.
- **Preferências**: rótulos do `english.xml` comparados com os do Quill; os que faltavam entraram na tabela de `Preferences.cpp` (com efeito) e as duplicatas saíram.
- **Linha de comando**: todas as opções do Notepad++ existem (`-nosession`, `-ro`, `-multiInst`, `-settingsDir`, `-quickPrint`, `-udl=`, `-pluginMessage=` e as demais).
- **Linguagens**: as 95 do `langs.model.xml` têm rótulo no menu (menos `nfo` e `searchResult`, que são internas).
- **API de plugins**: as 150 mensagens `NPPM_`/`NPPN_` são tratadas (lista gerada do código em `sdk/support/supported.txt`), com o manual em `sdk/docs/MANUAL.md`.

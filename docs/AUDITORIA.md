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
- Restaurar documentos não salvos ao reabrir (hot exit). Hoje só há a cópia de segurança e um comando manual.
- Fechar automaticamente parênteses, colchetes, chaves e aspas.
- Destacar a tag correspondente em HTML/XML.
- Lista de funções: o original usa 48 arquivos de regras (`functionList`); o Quill usa regras próprias, mais pobres.
- Duas vistas reais (dividir a janela, mover e clonar documentos entre vistas). O Quill tem um painel
  acoplado com o mesmo documento.
- Janela "Windows..." (lista e ordena as abas), Ctrl+Tab por ordem de uso, painel de caracteres ASCII.
- Salvar e restaurar o tamanho e a posição da janela.
- Diálogo de linguagem definida pelo usuário completo (pastas, 8 delimitadores, 8 grupos de palavras).
- Menu Linguagem em submenus por letra; menu Codificação por conjuntos de caracteres.
- Selecionar e localizar o próximo, comentar/descomentar linha única (alternar), selecionar entre chaves,
  desfazer a última multisseleção, mover/clonar para outra vista ou instância, executar macro várias vezes,
  vários macros nomeados e salvos (hoje só um macro), atalhos de macros e de comandos "Executar".
- Cores das abas pelo menu, impressão com cabeçalho e rodapé, dicas de mouse sobre trechos, comparar
  nomes de menu com o original (a maioria existe com texto um pouco diferente).
- Verificação visual do conjunto: só vi a janela principal, Preferências e Localizar em captura de tela.

## 3. O que está feito mas incompleto ou diferente

- Plugins: são equivalentes feitos para o Quill, não os plugins originais (que são DLLs do Windows).
  FTP só foi testado com `file://`.
- Regex: o mesmo motor do Notepad++ (Boost, sintaxe ECMAScript) no editor E na busca em arquivos (corrigido; antes a busca em arquivos usava o QRegularExpression
  (sintaxe quase igual, não idêntica).
- Dobras, indentação automática e palavras-chave foram feitas no fim; falta ajuste fino por linguagem.
- Muitas mensagens para plugins (`NPPM_`) respondem só ao básico.
- Idiomas da interface: só inglês e português, por decisão do dono.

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

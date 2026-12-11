# Sobra do bloco (rodada QUILL-5H, parada às 03:36 BRT de 2026-12-11)

Bloco: opções de configuração do `Parameters.cpp` (grupo "opções sem referência no Quill" do `docs/COBERTURA.md`).

## Feito neste bloco (commits 036b1c5 a 8a52b4a)

directionDown, fifProjectPanel1..3, fifFilterFollowsDoc, MarkAll, SmartHighLight onAnotherView e HighLightNonHtmlZone,
hideMenuRightShortcuts, insertSelectedItemUseENTER/TAB, sortFunctionList, incrementalCount, isEdgeBgMode, openAnsiAsUTF8,
FiF_ignoreunsavedChangesInOpenedFiles, muteSounds, suppress2GBWarning, userReadOnly, tabColourId, untitleTabRenamed.

## Falta no bloco (próximos, na ordem sugerida)

- saveDlgExtFilterToAllTypes: o Salvar como do Quill não tem filtros por linguagem nem a caixa "Append extension" (NppIO.cpp, fileSaveAs); precisa dos filtros de `setFileOpenSaveDlgFilters` e da resposta do gancho do autoteste com o filtro escolhido.
- findDlgHighlightMatches: caixa "Highlight all matches while the dialog is open" e o realce do FindReplaceDlg::updateMatchHighlighting (só linhas visíveis + uma tela).
- zoom, zoom2 e zoomSync: o Quill não guarda o zoom das vistas nem a sincronização (Notepad_plus::saveScintillasZoom e init, linhas 411-412).
- fileSwitcherWithoutExtColumn, fileSwitcherExtWidth, fileSwitcherWithoutPathColumn, fileSwitcherPathWidth, fileSwitcherNoGroups: a Lista de documentos do Quill é uma coluna só (QListWidget); precisa virar tabela com Nome, Ext. e Caminho.
- isLessModeOn, isSearch2ButtonsMode: modos da janela Localizar.
- showOnlyPinnedButton: o Quill não desenha o botão de fixar na aba.
- docPeekOnTab, docPeekOnMap; mapas do documento (mapWidth, mapHeight, mapWrapIndentMode etc. são da sessão/painel).
- Demais nomes da lista do COBERTURA.md (cores do modo escuro customColor*, ícones darkTb*/lightTb*, gr0..gr12 etc.): classificar um a um citando o Parameters.cpp.
- Pendentes de aprovação do dono (não mexer): rightClickKeepsSelection e os itens listados no pedido da rodada.

## Onde parou

Último item concluído: untitleTabRenamed (sessão), a conferência de menus enxergando ＋ e ✕ e a tabela com IDM_WINDOW_MRU_FIRST (commit d83d536). O CI do d83d536 terminou depois do fim da rodada: conferir no começo da próxima sessão.

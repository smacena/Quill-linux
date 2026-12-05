# Sobra da rodada de 6 horas (2026-12-05)

Bloco em andamento quando a rodada acabou: mapeador de atalhos (atribuir e remover uma tecla pela janela).
- Feito: abrir o mapeador na aba certa (menus, macros, executar); importar e exportar shortcuts.xml.
- Falta: caso que atribui uma tecla livre a um comando e a remove pela janela. A tentativa (selecionar a linha, `QKeySequenceEdit::setKeySequence`, clicar em Atribuir) não gravou o atalho; é preciso ver como a janela lê o campo de tecla.
- Onde parou: commit "tira o caso do mapeador"; o código do mapeador (`MainWindowTools.cpp`, `showShortcutMapper`) não foi alterado.

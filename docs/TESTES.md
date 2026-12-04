# O que está testado

> Resumo gerado pelo CI. A lista de pendências é `docs/COBERTURA.md`; este arquivo só mostra o que a execução mediu.

Arquivo gerado pela máquina em cada execução do CI (`tools/gen_testes_md.py`). Não editar à mão: o que vale é o que a execução mediu.

- Data da execução: 2026-12-04
- Notepad++ conferido no commit: b32f629
- Verificações do autoteste: **746 passaram**, 0 falharam
- Comandos de menu com **resultado** verificado: **206** (destes, 94 são comandos de linguagem)
- Comandos de menu disparados sem quebrar o programa: **376**

## Cenários de sistema (tools/test_scenarios.sh)

- SFTP: o arquivo remoto abre com o conteúdo do servidor
- SFTP: salvar envia o arquivo de volta ao servidor
- FTPS: o arquivo remoto abre com o conteúdo do servidor
- FTPS: salvar envia o arquivo de volta ao servidor
- impressão em impressora real (CUPS): enviou o tThis plugin does not support propagateSizeHints()
- impressão em impressora real (CUPS): o trabalho chegou à impressora
- arquivo em sistema só de leitura abre
- gravar em sistema só de leitura falha com aviso
- gravar com o disco cheio falha com aviso
- o programa continua de pé depois do disco cheio
- a memória não dobra depois de abrir e fechar 300 arquivos
- comando: marca o documento como só de leitura
- comando: desmarca só de leitura
- abre numa tela com dois monitores
- abre numa sessão Wayland
- autoteste completo numa sessão Wayland (730 verificações; 15 da área de transferência não se aplicam ao weston sem teclado)

## Não testado nesta execução

- sistema de arquivos só de leitura: sem QUILL_TEST_RO_FILE
- área de transferência no Wayland: o weston sem tela não tem teclado nem foco (testada no X11)

## Fora de alcance aqui (decidido pelo dono)

- Impressora de papel: o dono testa na dele; aqui só há impressora virtual (PDF/arquivo).
- NVDA: só existe no Windows; no Linux o leitor testado é o Orca.
- Máquina ARM: não há; só se gera e testa x86_64.

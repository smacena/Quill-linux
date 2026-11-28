# O que está testado

Arquivo gerado pela máquina em cada execução do CI (`tools/gen_testes_md.py`). Não editar à mão: o que vale é o que a execução mediu.

- Data da execução: 2026-11-28
- Notepad++ conferido no commit: 29009bf
- Verificações do autoteste: **706 passaram**, 0 falharam
- Comandos de menu com **resultado** verificado: **169** (destes, 94 são comandos de linguagem)
- Comandos de menu disparados sem quebrar o programa: **380**

## Cenários de sistema (tools/test_scenarios.sh)

- SFTP: o arquivo remoto abre com o conteúdo do servidor
- SFTP: salvar envia o arquivo de volta ao servidor
- arquivo em sistema só de leitura abre
- gravar em sistema só de leitura falha com aviso
- gravar com o disco cheio falha com aviso
- o programa continua de pé depois do disco cheio
- a memória não dobra depois de abrir e fechar 300 arquivos
- comando: marca o documento como só de leitura
- comando: desmarca só de leitura

## Não testado nesta execução

- FTPS: sem servidor de teste (QUILL_TEST_FTPS_URL)
- impressão em impressora real: sem QUILL_TEST_PRINTER
- sistema de arquivos só de leitura: sem QUILL_TEST_RO_FILE
- FTPS com servidor real: servidor de teste instável neste contêiner (QUILL_TEST_WANT_FTPS=1 para tentar); o mesmo caminho do plugin é verificado pelo SFTP
- impressora: a fila do CUPS aqui aceita o trabalho mas não grava o arquivo (contêiner sem backend de arquivo funcionando); a impressão em PDF é testada no autoteste

## Fora de alcance aqui (decidido pelo dono)

- Impressora de papel: o dono testa na dele; aqui só há impressora virtual (PDF/arquivo).
- NVDA: só existe no Windows; no Linux o leitor testado é o Orca.
- Máquina ARM: não há; só se gera e testa x86_64.

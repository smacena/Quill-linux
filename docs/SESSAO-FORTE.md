# Instrução para a sessão com modelo forte

> Isto é INSTRUÇÃO, não lista de pendências. A única lista é [`COBERTURA.md`](COBERTURA.md), gerada pelo CI.

Leia o `CLAUDE.md` e depois o `docs/COBERTURA.md`. Os números mudam a cada commit: leia-os no arquivo, não aqui.
`docs/PARITY.md` e `docs/AUDITORIA.md` são histórico; os itens do AUDITORIA estão na seção 7 do COBERTURA como "não conferido".

## Definição de pronto (do dono)
O Quill está completo quando o `COBERTURA.md` mostrar **0 itens**, contando os defeitos que os testes novos acharem
(entram como itens novos). Fora de escopo, por decisão do dono: uso real, aparência, hardware, outras distribuições, NVDA, ARM
(seção 8 do arquivo). O zero só vale se ninguém tirou itens da contagem: mudança em `tools/gen_cobertura.py` que reduza
o que ele conta exige aprovação do dono.

## O que é só desta sessão (exige julgamento)
1. Os 14 comandos que continuam sem efeito mesmo com a medição corrigida (estilos 43022, 43024, 43026, 43028, 43030,
   43062-43066; painéis 44104-44106, 44108), o 43069 não classificado e o **10005 (Move to Start)**: o Haiku testou os
   19 comandos de aba e visualização; 18 passaram e o Move to Start FALHOU no CI (esperado: a aba "marca" vira a primeira),
   enquanto o Move to End passou, o que sugere defeito do Quill. O Haiku tirou o teste sem mudar o esperado; refaça-o aqui.
   Ver no código (`NppCommands.cpp`) se são defeito;
   corrigir, pôr caso em `app/src/SelfTestCommands.inc` e classificar em `tools/gen_cobertura.py` (dict `CLASSES`).
2. Casos de teste de resultado dos comandos em (b) e (c) que NÃO estão na lista do Haiku (`docs/SESSAO-HAIKU.md`): busca,
   edição, os que abrem janela, arquivo, hash, macro. O resultado esperado vem do código do Notepad++, citando o trecho.
3. As opções de configuração sem referência (aproximação): classificar uma a uma em implementada, só do Windows (citando o
   código) ou falta; implementar as que faltam. É onde está o grosso das Preferências.
4. As lacunas do PARITY, os itens de menu sem equivalente e a seção 7 (AUDITORIA não conferido).
5. Qualquer CI vermelho que o Haiku não consiga resolver (ele para e avisa).
6. Para codificação (Codificar em X / Converter para X): gerar os casos por script a partir da tabela do Notepad++,
   em vez de escrever à mão.
7. Defeitos achados pelo dono no uso real: `docs/DEFEITOS-DO-DONO.md` (7 itens: arrastar e soltar, Compare lado a lado,
   Normal text duplicado, teste de plugins, português com inglês, linguagem sem tique, .js sem cores). Cada um vira bloco
   com teste permanente; o gerador os conta na seção 7 do COBERTURA.

## Fase 2 (só depois do zero)
Quando o `COBERTURA.md` mostrar 0 itens, começa a segunda temporada (seção 9 do arquivo): AddressSanitizer e UBSan no CI, testes de
estresse, arquivos aleatórios e queda em laço. NÃO conta para o zero da Fase 1 e não deve ser começada antes dele.

## Sem teste, com causa
- Wayland, 15 testes de área de transferência: causa CONFIRMADA por medição (weston sem teclado: `teclados=0`). Solução candidata,
  não executada: compositor com assento e teclado virtual (wlroots headless com virtual-keyboard). Passam no X11.

## O que o CI faz a cada commit
De-para contra o Notepad++ do dia, 96 idiomas, autoteste, cenários (X11, Wayland, dois monitores, só-leitura, disco cheio, SFTP, FTPS,
CUPS), `.deb` e AppImage em Ubuntu 22.04 limpo, atualizar de versão e desinstalar. Etapas têm limite de tempo; no fim de um CI vermelho
há a lista exata dos testes que falharam (`QUILL_FALHAS_FILE`). O CI regrava `COBERTURA.md` e `TESTES.md` na main.

## Regras e lições
- Não compilar nem testar no ambiente do Claude: use o CI (o alvo é Qt 6.2, o ambiente tem 6.4).
- Nunca ponha a expressão de pular CI no TEXTO de uma mensagem de commit: o GitHub pula o CI.
- Antes de empurrar: `git pull --rebase` (o CI grava commits de docs na main).
- `| tee` esconde falha: o passo de cenários usa `set -o pipefail`.
- Um commit com várias mudanças esconde qual quebrou; log de execução em andamento não abre pela API: por isso as etapas têm `timeout-minutes`.
- Leia só o fim do log do CI; aumente o trecho só se faltar o motivo.
- A branch `ccr-5194c43f-thx43e` (smacena/Quill) é decisão do dono: falar dela só no fim do projeto.
- A branch `claude/vibrant-feynman-65sclr` é de outro chat: não mexer.

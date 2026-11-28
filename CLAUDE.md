# Quill para Linux

## Status: em desenvolvimento

O dono autorizou o desenvolvimento do projeto inteiro, até o produto final (100% de paridade com o Notepad++). Não há limite de porcentagem nem data de início.

## Autorização do dono

- Não pedir confirmação entre blocos.
- Ao fim de cada bloco: commit, push, atualizar `docs/PARITY.md` e relatar ao dono o que foi feito e o que falta. Depois seguir para o próximo bloco.
- Parar e perguntar só quando uma decisão fechada precisar mudar, ou quando houver um bloqueio que impeça de continuar.
- Limite por sessão: cada sessão faz no máximo 2 blocos. Ao concluir o segundo, escreve o relatório e para, sem começar o próximo. O próximo bloco começa numa nova sessão, a partir do `docs/PARITY.md`.
- Ações destrutivas (apagar branches ou repositórios, forçar push, reescrever histórico) continuam exigindo autorização explícita do dono.
- O dono testa somente o produto final, no Ubuntu 22.04. Não há teste por bloco pedido ao dono.
- **Bloco de trabalho** = um grupo fechado de itens do `docs/COBERTURA.md` da mesma categoria (por exemplo, os 14 comandos suspeitos de defeito, ou até 30 casos de teste de resultado do mesmo grupo), feito, validado pelo CI, commitado e relatado. (Tamanho de 30 casos aprovado pelo dono.)
- **A lista única de pendências é o `docs/COBERTURA.md`** (gerado pelo CI). O Quill está completo quando ele mostrar 0 itens, contando os defeitos que os testes novos acharem. Mudança em `tools/gen_cobertura.py` que REDUZA o que ele conta precisa de aprovação do dono; toda classificação "só do Windows" ou "fora de escopo" cita o trecho do código do Notepad++.
- Juntar várias correções num commit só e ler só a linha final do CI, não o log. Se faltar o motivo, aumente um pouco o trecho do log, sem ler tudo.

## Regra de conclusão

- Só marcar um item como pronto depois de comparar com o código do Notepad++ e testar.
- No relatório final, listar separado o que foi testado, o que não foi testado e por quê.
- Não dizer "terminei" enquanto houver item sem teste.

## Ordens permanentes (o dono não deve precisar repetir)

Estas valem em toda sessão, sem o dono pedir de novo.

1. **Ambiente de teste**: não instalar nada por precaução. Montar só o que o CI não cobre e só quando for preciso para diagnosticar uma falha (servidores SFTP/FTPS, Xvfb, Orca, CUPS). Se um teste tiver que rodar fora do CI, dizer antes que é fora do CI e por quê. Só fica sem teste o que for fisicamente impossível aqui (papel, hardware, Windows), e isso é dito no relatório.
2. **Antes de dizer que algo está pronto**, o CI do commit tem que estar verde. Ele roda o de-para, os idiomas, o autoteste, a comparação com o Notepad++, o SDK e o pacote instalado num Ubuntu 22.04 limpo. Se houver diferença, corrigir antes de relatar.
2b. **Não compilar nem testar no ambiente do Claude.** Não criar chroot com debootstrap, não instalar gancho de pre-push que compila, não rodar build nem autoteste localmente. O dono não quer gastar tokens nos servidores da Anthropic, e o CI já cobre isso. O envio é só `git push`; o acompanhamento é pelo CI.
2c. **Ler o resultado do CI sem encher o contexto.** Aguardar com `gh run watch <id> --exit-status > /dev/null` (uma vez só). Em caso de falha, usar `gh run view <id> --log-failed | grep -iE "error|fail" | head -n 40`. Nunca colar o log completo.
3. **Testar o que o dono vai usar**: o `.deb` e o AppImage instalados num Ubuntu 22.04 limpo, não só o build do desenvolvimento.
4. **Testar fora do padrão**: todos os idiomas, temas, modos (claro e escuro), primeira execução sem configuração, e não só inglês e tema padrão. Foi onde apareceram os piores defeitos.
5. **Testar como usuário de verdade**: o foco do teclado ao abrir, abrir arquivo pela linha de comando e pelo gerenciador de arquivos, atualizar de uma versão para outra, desinstalar sem deixar lixo, recuperar a sessão depois de uma queda (kill -9), arquivos grandes, binários, codificações diferentes, nomes com acento, pasta sem permissão.
6. **Todo defeito corrigido ganha um teste permanente** (autoteste ou CI), para não voltar.
7. **Achou um defeito, procurar o mesmo padrão no resto do código** antes de seguir.
8. **Não perguntar o óbvio.** Decidir, fazer e registrar. Perguntar só o que a regra de parada acima manda.
9. **Release**: só com CI verde e com o pacote instalado e aberto num Ubuntu 22.04 limpo. Lembrar que o repositório privado impede o download anônimo.
10. **Relatório curto**, só no fim de cada bloco: feito, testado, não testado e por quê. Nada de relatar compilação ou autoteste passando.
11. **Dizer no começo, não no fim**, o que não dá para testar neste ambiente e como isso será coberto
    (normalmente pelo CI). Nada de descobrir no último relatório que algo ficou sem teste.
12. **Todo pacote tem que declarar e trazer o que precisa.** Instale-o num sistema limpo, sem nada do
    desenvolvimento, e abra o programa. O CI faz isso em contêiner a cada commit.
13. **Testar nas duas sessões gráficas**: X11 e Wayland (o Ubuntu 22.04 abre em Wayland por padrão).
14. **Acompanhar o sistema**: trocar o tema do sistema para escuro e claro com o programa aberto.
15. **Fora do escopo, decidido pelo dono (não citar como pendência nos relatórios)**: impressora de papel
    (ele testa), NVDA (só existe no Windows) e máquina ARM (ele não tem; só se gera x86_64).
16. **Lembrete final ao dono, uma vez**: apagar a branch `ccr-5194c43f-thx43e` em `smacena/Quill` pelo GitHub.
17. **A resposta a "tu testou tudo?" é um arquivo, não a memória**: `docs/TESTES.md` é gerado pela
    máquina (`tools/gen_testes_md.py`) a cada execução do CI, com o número de verificações, o de
    comandos com resultado verificado e a lista do que ficou sem teste e por quê. Quando o dono
    perguntar, ler o arquivo e responder com os números.
18. **Comando só conta como pronto com o resultado conferido**, não só "não quebrou":
    `app/src/SelfTestCommands.inc` guarda entrada -> saída esperada, comparada com o comportamento do
    Notepad++ no código-fonte. Ao mexer num comando, acrescentar ou ajustar o caso lá.
19. **O original muda**: o CI busca o Notepad++ do dia e refaz as tabelas geradas; se o upstream mudar
    menu, atalho ou menuCmdID.h, o CI fica vermelho sozinho. Não esperar o dono pedir conferência.

## Economia de contexto
- Não ler `docs/PARITY.md` inteiro (são cerca de 1500 linhas). Localizar o trecho com `grep` e ler só ele.
- Não reler um arquivo já lido na sessão, a menos que ele tenha mudado.
- Filtrar toda saída de comando longa (`tail`, `grep`, `head`).
- Não repetir um teste que já passou, a menos que o código relacionado tenha mudado.

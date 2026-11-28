# Quill para Linux

## Status: em desenvolvimento

O dono autorizou o desenvolvimento do projeto inteiro, até o produto final (100% de paridade com o Notepad++). Não há limite de porcentagem nem data de início.

## Autorização do dono

- Não pedir confirmação entre blocos.
- Ao fim de cada bloco: commit, push, atualizar `docs/PARITY.md` e relatar ao dono o que foi feito e o que falta. Depois seguir para o próximo bloco.
- Parar e perguntar só quando uma decisão fechada precisar mudar, ou quando houver um bloqueio que impeça de continuar.
- Ações destrutivas (apagar branches ou repositórios, forçar push, reescrever histórico) continuam exigindo autorização explícita do dono.
- O dono testa somente o produto final, no Ubuntu 22.04. Não há teste por bloco pedido ao dono.

## Regra de conclusão

- Só marcar um item como pronto depois de comparar com o código do Notepad++ e testar.
- No relatório final, listar separado o que foi testado, o que não foi testado e por quê.
- Não dizer "terminei" enquanto houver item sem teste.

## Ordens permanentes (o dono não deve precisar repetir)

Estas valem em toda sessão, sem o dono pedir de novo.

1. **Montar sozinho todo ambiente de teste**: servidores (SFTP, FTPS), Ubuntu 22.04 limpo (debootstrap), tela virtual (Xvfb), leitor de tela (Orca), impressora virtual (CUPS), rede e o que mais for preciso. "Não tenho o ambiente" nunca é motivo. Só fica sem teste o que for fisicamente impossível aqui (papel, hardware, Windows), e isso é dito no relatório.
2. **Antes de dizer que algo está pronto**, rodar tudo: `tools/depara.py`, `tools/check_languages.py`, o autoteste, o CI verde e a busca por textos desatualizados. Se achar diferença, corrigir antes de relatar.
2b. **O envio é barrado pela máquina, não pela memória**: `.git/hooks/pre-push` compila e roda o autoteste
    no Ubuntu 22.04 (chroot em `/tmp/jammy`) antes de cada `git push`, e cancela o envio se reprovar.
    Se o chroot não existir (contêiner novo), recrie com `debootstrap --variant=minbase jammy /tmp/jammy`,
    instale as dependências do CI e copie o repositório para `/tmp/jammy/src`. O gancho fica fora do Git,
    então reinstale-o a cada sessão nova a partir desta descrição.
2c. **Compilar e rodar o autoteste no próprio Ubuntu 22.04** (chroot com debootstrap) antes de enviar.
    O ambiente aqui é 24.04 com Qt 6.4; o alvo é 22.04 com Qt 6.2, que recusa código que o 6.4 aceita
    e se comporta diferente em conversão de codificação. Já aconteceu duas vezes.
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

#!/usr/bin/env python3
"""Gera docs/TESTES.md a partir da saída do autoteste e dos cenários: o que está testado, com número.

Uso: gen_testes_md.py <saída do autoteste> <saída de test_scenarios.sh> <commit do Notepad++> <saída>

O arquivo resultante é o que responde "tu testou tudo?" sem depender da memória de ninguém: cada linha
vem de uma execução real, e o número de comandos com resultado verificado é impresso pelo autoteste.
"""
import datetime
import re
import sys

autoteste, cenarios, npp_commit, saida = sys.argv[1:5]
texto = open(autoteste, encoding='utf-8', errors='replace').read()
texto_cen = open(cenarios, encoding='utf-8', errors='replace').read() if cenarios != '-' else ''

ok = len(re.findall(r'^\[OK\]', texto, re.M))
falhou = len(re.findall(r'^\[FALHOU\]', texto, re.M))
pulado_bruto = re.findall(r'^\[PULADO\] (.+)$', texto + '\n' + texto_cen, re.M)
ok_cenarios = re.findall(r'^\[OK\] (.+)$', texto_cen, re.M)


def ja_coberto(linha):
    # "SFTP: sem servidor de teste" não é pendência se a execução dos cenários testou SFTP de verdade.
    assunto = linha.split(':')[0].strip().lower()
    return any(assunto and assunto in o.lower() for o in ok_cenarios)


pulado = []
for linha in pulado_bruto:
    if linha not in pulado and not ja_coberto(linha):
        pulado.append(linha)


def numero(padrao, onde=texto, padrao_zero=0):
    m = re.search(padrao, onde)
    return int(m.group(1)) if m else padrao_zero


verificados = numero(r'comandos com resultado verificado: (\d+)')
linguagens = numero(r'comandos de linguagem verificados: (\d+)')
disparados = numero(r'comandos disparados: (\d+)')
cenarios_ok = re.findall(r'^\[OK\] (.+)$', texto_cen, re.M)

with open(saida, 'w', encoding='utf-8') as f:
    f.write('# O que está testado\n\n')
    f.write('> Resumo gerado pelo CI. A lista de pendências é `docs/COBERTURA.md`; este arquivo só mostra o que a execução mediu.\n\n')
    f.write('Arquivo gerado pela máquina em cada execução do CI (`tools/gen_testes_md.py`). '
            'Não editar à mão: o que vale é o que a execução mediu.\n\n')
    f.write(f'- Data da execução: {datetime.date.today().isoformat()}\n')
    f.write(f'- Notepad++ conferido no commit: {npp_commit}\n')
    f.write(f'- Verificações do autoteste: **{ok} passaram**, {falhou} falharam\n')
    f.write(f'- Comandos de menu com **resultado** verificado: **{verificados}** '
            f'(destes, {linguagens} são comandos de linguagem)\n')
    f.write(f'- Comandos de menu disparados sem quebrar o programa: **{disparados}**\n\n')

    f.write('## Cenários de sistema (tools/test_scenarios.sh)\n\n')
    for linha in cenarios_ok:
        f.write(f'- {linha}\n')
    if not cenarios_ok:
        f.write('- (nenhum registrado nesta execução)\n')

    f.write('\n## Não testado nesta execução\n\n')
    for linha in pulado:
        f.write(f'- {linha}\n')
    if not pulado:
        f.write('- nada foi pulado\n')

    f.write('\n## Fora de alcance aqui (decidido pelo dono)\n\n')
    f.write('- Impressora de papel: o dono testa na dele; aqui só há impressora virtual (PDF/arquivo).\n')
    f.write('- NVDA: só existe no Windows; no Linux o leitor testado é o Orca.\n')
    f.write('- Máquina ARM: não há; só se gera e testa x86_64.\n')
print(f'docs/TESTES.md: {ok} verificações, {verificados} comandos com resultado verificado')

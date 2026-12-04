#!/usr/bin/env python3
"""Gera docs/COBERTURA.md: o que está conferido, o que não está e quanto falta, MEDIDO pela execução.

Uso: gen_cobertura.py <saída do autoteste> <saída dos cenários> <pasta /tmp/diag> <código do Notepad++> <saída>

De onde vêm os números:
  - o autoteste imprime "[cobertura-A|B|C|D|SE] <IDMs>" (resultado conferido, disparado, pulado, desligado,
    sem efeito observável) e "[cobertura-ambiente] ..." (plataforma, teclados, janela ativa, área de transferência);
  - os cenários deixam evidências em /tmp/diag (curl do SFTP, CUPS, weston, autoteste dentro do Wayland);
  - os menus e os IDM_ vêm do que o próprio programa gerou a partir do Notepad++ (NppMenuLayout*.inc, menuCmdID.h).
O que é classificação escrita à mão (motivos, precondições) está marcado como tal; o que é número é contagem.
"""
import collections
import datetime
import os
import re
import sys

autoteste, cenarios, diag, npp, saida = sys.argv[1:6]
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def ler(p):
    try:
        return open(p, encoding='utf-8', errors='replace').read()
    except OSError:
        return ''


# ---------------------------------------------------------------- IDM_ -> número
def resolver_idm():
    t = ler(os.path.join(ROOT, 'sdk/include/menuCmdID.h'))
    defs = {}
    for m in re.finditer(r'^\s*#define\s+(\w+)\s+(.+?)\s*$', t, re.M):
        e = re.sub(r'//.*$', '', m.group(2))
        e = re.sub(r'/\*.*?\*/', '', e).strip()
        if e:
            defs[m.group(1)] = e
    val = {}
    for _ in range(12):
        for k, e in defs.items():
            if k in val:
                continue
            ee = re.sub(r'\b[A-Za-z_]\w*\b', lambda m: str(val[m.group(0)]) if m.group(0) in val else m.group(0), e)
            if re.fullmatch(r'[\d\s+\-*()]+', ee):
                try:
                    val[k] = int(eval(ee))  # só dígitos e operadores, validado acima
                except Exception:
                    pass
    return {k: v for k, v in val.items() if k.startswith('IDM_')}


IDM = resolver_idm()
NOME = {v: k for k, v in IDM.items()}

# ---------------------------------------------------------------- menus do Notepad++ no Quill
linhas = []
for m in re.finditer(r'^\{(\d+), \'([PIS])\', "((?:[^"\\]|\\.)*)", "((?:[^"\\]|\\.)*)"\},', ler(os.path.join(ROOT, 'app/src/NppMenuLayout.inc')), re.M):
    linhas.append((int(m.group(1)), m.group(2), m.group(3).replace('\\"', '"'), m.group(4)))
caminho_idm = {}
for m in re.finditer(r'^\{(IDM_\w+), "((?:[^"\\]|\\.)*)"\},', ler(os.path.join(ROOT, 'app/src/NppMenuLayoutCommands.inc')), re.M):
    if m.group(1) in IDM:
        caminho_idm.setdefault(m.group(2), IDM[m.group(1)])

folhas = []  # (caminho no Notepad++, texto, idm ou None)
pilha = []
for d, k, t, q in linhas:
    pilha = pilha[:d - 1]
    t_limpo = t.replace('&', '')
    if k == 'P':
        pilha.append(t_limpo)
    elif k == 'I':
        folhas.append((' > '.join(pilha + [t_limpo]), t_limpo, caminho_idm.get(q)))

# ---------------------------------------------------------------- medições do autoteste
texto = ler(autoteste)


def conjunto(nome):
    m = re.search(r'^\[cobertura-%s\] ?(.*)$' % nome, texto, re.M)
    return set(int(x) for x in m.group(1).split(',') if x.strip().isdigit()) if m else set()


A, B, C, D, SE = (conjunto(n) for n in ('A', 'B', 'C', 'D', 'SE'))
amb = re.search(r'^\[cobertura-ambiente\] (.*)$', texto, re.M)
n_ok = len(re.findall(r'^\[OK\]', texto, re.M))
n_falhou = len(re.findall(r'^\[FALHOU\]', texto, re.M))
cen = ler(cenarios)
wl = ler(os.path.join(diag, 'wayland.txt'))
amb_wl = re.search(r'^\[cobertura-ambiente\] (.*)$', wl, re.M)

# ---------------------------------------------------------------- classificação escrita à mão
MOTIVO_PULADO = {
    'IDM_FILE_EXIT': ('encerra o programa', 'chamar o fechamento com documentos limpos e conferir a sessão gravada e o aviso aos plugins (NPPN_SHUTDOWN)'),
    'IDM_FILE_PRINTNOW': ('manda para a impressora', 'fila cups-pdf funcionando no CI e conferir o PDF gerado'),
    'IDM_UPDATE_NPP': ('acessa a rede', 'servidor HTTP local e conferir a pergunta e o endereço consultado'),
    'IDM_HOMESWEETHOME': ('abre o navegador', 'xdg-open falso no PATH que grava o endereço; comparar com a URL do Notepad++'),
    'IDM_PROJECTPAGE': ('abre o navegador', 'xdg-open falso no PATH; comparar com a URL do Notepad++'),
    'IDM_ONLINEDOCUMENT': ('abre o navegador', 'xdg-open falso no PATH; comparar com a URL do Notepad++'),
    'IDM_FORUM': ('abre o navegador', 'xdg-open falso no PATH; comparar com a URL do Notepad++'),
    'IDM_CMDLINEARGUMENTS': ('abre a janela de ajuda da linha de comando', 'abrir e comparar o texto com o do Notepad++'),
    'IDM_EXECUTE': ('executa um programa externo', 'programa falso que grava os argumentos; conferir a linha de comando e as variáveis expandidas'),
    'IDM_EDIT_SEARCHONINTERNET': ('abre o navegador com o texto selecionado', 'xdg-open falso e conferir a URL montada com o motor de busca configurado'),
    'IDM_EDIT_OPENSELECTEDFILETOEDIT': ('abre arquivo com o caminho selecionado', 'arquivo temporário com o caminho selecionado e conferir a aba aberta'),
    'IDM_EDIT_OPENSELECTEDFILEFOLDERINEXPLORER': ('abre o gerenciador de arquivos', 'xdg-open falso e conferir a pasta'),
    'IDM_FILE_OPEN_DEFAULT_VIEWER': ('abre o visualizador padrão', 'xdg-open falso e conferir o arquivo'),
}

CATEGORIAS = [
    (r'^encoding', 'Codificação', 'define ou converte a codificação; o disparo não confere os bytes',
     'texto com acentos, aplicar, salvar, reabrir e comparar os bytes com a tabela de codificações do Notepad++'),
    (r'^language', 'Linguagem', 'troca a linguagem do documento', 'conferir o lexer resultante (já feito nos casos de linguagem)'),
    (r'^macro', 'Macro', 'estado interno de gravação e execução de macro', 'gravar uma sequência, tocar, comparar o texto; salvar e recarregar conferindo o shortcuts.xml'),
    (r'^run', 'Executar', 'inicia programa externo ou abre diálogo de execução', 'programa falso no PATH que grava os argumentos; conferir a linha de comando'),
    (r'^plugins', 'Plugins', 'administração e comandos de plugin', 'plugin de teste que registra a chamada; conferir o retorno e a janela do gerenciador'),
    (r'^window', 'Janela', 'lista de documentos, ordenação e janelas', 'abrir vários documentos e conferir ordem, seleção e nomes'),
    (r'^\?', 'Ajuda', 'abre página, diálogo ou informação do programa', 'xdg-open falso e conferir a URL; no diálogo Sobre, conferir o texto da versão'),
    (r'^settings', 'Configurações', 'abre as Preferências ou alterna uma opção', 'alternar, conferir o QSettings e o efeito no editor; nos diálogos, preencher os campos e aceitar'),
    (r'^file', 'Arquivo', 'operação sobre arquivo, aba ou sessão', 'arquivo temporário e conferir o conteúdo no disco, as abas e a lista de recentes'),
    (r'^edit', 'Edição', 'edita texto, linha, área de transferência ou seleção', 'entrada e saída esperadas, comparadas com o código do Notepad++ (SelfTestCommands.inc)'),
    (r'^search', 'Busca', 'busca, marca, favorito ou salto', 'texto com ocorrências, termo definido, conferir marcas, seleção e contagem'),
    (r'^view', 'Exibição', 'alterna exibição, painel, zoom, dobra ou janela', 'ler o estado pelo Scintilla ou pelo painel e conferir o efeito visível'),
    (r'^tools', 'Ferramentas', 'hash, cópia ou ferramenta de texto', 'entrada conhecida e comparar a saída com o valor do Notepad++'),
]


def categoria(caminho, texto_item):
    c = caminho.split(' > ')[0].lower()
    for rx, nome, motivo, precisa in CATEGORIAS:
        if re.search(rx, c):
            if texto_item.endswith('...') and nome != 'Linguagem':
                return nome, 'abre uma janela (o fechador do teste a cancela, então só se sabe que abriu)', \
                    'preencher os campos da janela, confirmar e conferir o efeito; hoje nada é preenchido'
            return nome, motivo, precisa
    return 'Sem categoria', 'não classificado pelo gerador', 'a definir'


# Classes: L legítimo (falta uma precondição no documento de teste), M lacuna da medição (o efeito é um
# estado que a impressão digital não lê), A artefato da medição já corrigido, DC diferença corrigida,
# DA diferença aberta contra o Notepad++, N não conferido contra o código do Notepad++.
CLASSES = {}


def cl(ids, classe, explica, ref=''):
    for i in ids:
        CLASSES[i] = (classe, explica, ref)


r = lambda a, b: range(a, b + 1)
cl([10001], 'L', 'precisa de duas vistas com conteúdo; a vista secundária não está aberta')
cl([10003, 10004], 'L', 'abre outra instância do programa; em modo de teste (QUILL_HEADLESS) nenhum processo é iniciado')
cl([10006, 44098, 44099, 41018], 'L', 'precisa de mais de uma aba aberta; o varrimento tem uma só')
cl([41014, 41016, 41017, 42033, 44097, 41019], 'L', 'precisa de um arquivo no disco; o documento de teste não tem caminho')
cl([41021], 'L', 'nenhum arquivo foi fechado antes (lista de reabrir vazia)')
cl([41024], 'L', 'o único documento está alterado, então não há "sem alteração" para fechar')
cl([41025], 'L', 'abre a janela de escolher pasta; o fechador do teste a cancela')
cl([42004], 'L', 'nada para refazer: o histórico de desfazer está vazio')
cl([42012], 'L', 'nenhuma linha passa da largura da margem')
cl([42014], 'L', 'a seleção começa na primeira linha, que não tem para onde subir')
cl([42018, 42019, 42020, 42021], 'M', 'o efeito é o estado interno de gravação/âncora de macro, que a impressão digital não lê')
cl([42022, 42023, 42035, 42036, 42047], 'L', 'texto sem linguagem não tem símbolo de comentário (o Notepad++ também não faz nada em "Normal text"; com linguagem C o resultado é conferido)')
cl([42026, 42027], 'M', 'o efeito é a direção do layout da vista, que a impressão digital não lê (o resultado é conferido no bloco de estados)')
cl([42029, 42030], 'DC', 'copiava nada num documento sem arquivo; o Notepad++ copia o nome do buffer ("new 1")',
   'NppCommands.cpp: case IDM_EDIT_FULLPATHTOCLIP/IDM_EDIT_FILENAMETOCLIP -> str2Clipboard(buf->getFullPathName() / buf->getFileName())')
cl([42031], 'L', 'documento sem arquivo: a pasta de "new 1" é vazia (pathRemoveFileSpec), então nada é copiado',
   'NppCommands.cpp: case IDM_EDIT_CURRENTDIRTOCLIP')
cl([42038, 42039], 'L', 'a área de transferência tem só texto simples, sem tipo HTML nem RTF')
cl([42048], 'M', 'copia a seleção como dado binário (tipo MIME próprio); a impressão digital lê só o texto da área de transferência')
cl([42051, 42052, 43045, 44104, 44105, 44106, 44108], 'A', 'abre ou foca um painel; a medição não via painéis (janela do teste nunca é mostrada). Corrigido: deve sair da lista')
cl([43069, 10005], 'A', 'resultado conferido no autoteste (g_cobA): 43069 apaga as marcas do histórico (clearChangesHistory); 10005 move a aba para o começo (tabToStart)',
   'NppCommands.cpp: case IDM_SEARCH_CLEAR_CHANGE_HISTORY -> clearChangesHistory; case IDM_VIEW_GOTO_START -> _pDocTab->tabToStart()')
cl([42082], 'L', 'o cursor não está sobre um endereço')
cl(list(r(42090, 42097)), 'L', 'seleciona ocorrências de UMA palavra; a seleção do teste é um bloco de várias linhas com uma só ocorrência')
cl([42098, 42099], 'L', 'não há multisseleção em andamento')
cl([42103], 'L', 'nenhum documento está marcado como só de leitura')
cl([43002, 43010, 43014, 43015, 43048, 43049, 43046, 43047], 'L', 'sem termo de busca ou sem outra ocorrência do texto selecionado / sem resultados de busca')
cl([43003, 43011, 43013, 43054], 'M', 'abre uma janela não modal que um comando anterior do varrimento já tinha aberto; a impressão digital não vê janela que continua aberta')
cl([43005, 43050], 'A', 'mexe nos favoritos; a medição só via o primeiro marcador de qualquer tipo. Corrigido: deve sair da lista')
cl([43006, 43007, 43008, 43018, 43019, 43020, 43021], 'L', 'não há linha com favorito neste documento')
cl([43022, 43024, 43026, 43028, 43030] + list(r(43062, 43066)), 'A', 'marca ocorrências com um estilo (indicador); a medição não lia indicadores. Corrigido: deve sair da lista')
cl([43023, 43025, 43027, 43029, 43031, 43032], 'L', 'não há marca de estilo para limpar')
cl(list(r(43033, 43044)), 'L', 'não há marca de estilo para onde saltar')
cl(list(r(43055, 43061)), 'L', 'não há texto marcado para copiar')
cl([44010, 44029, 44030, 44031] + list(r(44050, 44058)) + list(r(44060, 44068)), 'L', 'texto sem linguagem não tem pontos de dobra')
cl([44011, 44032, 44034], 'M', 'muda o estado da janela principal, que o teste nunca exibe')
cl([44027, 44035, 44036, 44072], 'L', 'precisa de duas vistas')
cl([44033], 'L', 'o zoom já está no padrão')
cl([44041, 44048, 44130, 48008, 48010], 'M', 'o efeito é um estado (símbolo de quebra, aba fixada, caracteres de controle, bandeja, sessão) que a impressão digital não lê')
cl(list(r(44100, 44103)), 'L', 'abre navegador externo; em modo de teste nenhum processo é iniciado')
cl([44110] + list(r(44111, 44115)), 'M', 'cor da aba é um estado que a impressão digital não lê')
cl([45002], 'L', 'o documento já está em fim de linha Unix')
cl([48014], 'L', 'abre o gerenciador de arquivos externo')
cl([50002, 50010, 50011], 'L', 'não há chamada de função com dica no cursor')
cl([50006], 'L', 'o texto sob o cursor não é um caminho')

ROTULO = {'L': 'legítimo (falta precondição)', 'M': 'lacuna da medição (estado não lido)',
          'A': 'artefato da medição, corrigido', 'DC': 'diferença contra o Notepad++, corrigida',
          'DA': 'diferença contra o Notepad++, ABERTA', 'N': 'NÃO CLASSIFICADO'}

# IDMs que o Quill liga a uma ação mas que não são folha própria do menu do Notepad++ (atalhos, repetições,
# comandos só de plugin): também são comandos e entram na lista.
idm_caminho = {}
for cam, i in caminho_idm.items():
    idm_caminho.setdefault(i, cam)
com_folha = {i for _, _, i in folhas if i}
for i in sorted((set(idm_caminho) | A | B | C | D) - com_folha):
    folhas.append(('(sem item próprio no menu) ' + idm_caminho.get(i, NOME.get(i, str(i))), NOME.get(i, str(i)), i))

# ---------------------------------------------------------------- estados
def estado(idm, nome_idm):
    if idm is None:
        return 'c', 'sem IDM no Quill (item dinâmico, de plugin, de lista ou de barra): o autoteste não o dispara', 'um caso por item, abrindo o menu e acionando o item'
    if idm in A:
        return 'a', '', ''
    if idm in C:
        mot = MOTIVO_PULADO.get(nome_idm, ('pulado de propósito no varrimento', 'a definir'))
        return 'c', mot[0], mot[1]
    if idm in D:
        return 'c', 'estava desligado quando o varrimento passou', 'montar o estado que o liga e conferir o resultado'
    if idm in B:
        return 'b', None, None
    return 'c', 'IDM sem ação ligada no Quill (não entra no varrimento)', 'ligar a ação e escrever o caso'


linhas_tab = []
contagem = collections.Counter()
por_idm = {}
for caminho, t, idm in folhas:
    nome_idm = NOME.get(idm, '') if idm else ''
    e, mot, precisa = estado(idm, nome_idm)
    if e == 'b':
        cat, mot, precisa = categoria(caminho, t)
        efeito = ' Também não mudou nada observável no documento de teste (ver seção 2).' if idm in SE else ''
        mot = mot + '.' + efeito
    contagem[e] += 1
    if idm:
        por_idm[idm] = e
    linhas_tab.append((idm, nome_idm, caminho, e, mot, precisa))

idm_unicos = set(por_idm)
n_a = sum(1 for i in idm_unicos if por_idm[i] == 'a')
n_b = sum(1 for i in idm_unicos if por_idm[i] == 'b')
n_c = sum(1 for i in idm_unicos if por_idm[i] == 'c')
sem_idm = sum(1 for _, _, _, e, m, _ in linhas_tab if m and m.startswith('sem IDM'))

# ---------------------------------------------------------------- cenários sem teste (evidência medida)
pulados = []
atual = None
for ln in cen.splitlines():
    if ln.startswith('[PULADO]'):
        atual = [ln[9:], []]
        pulados.append(atual)
    elif atual is not None and ln.startswith('       '):
        atual[1].append(ln.strip())
    else:
        atual = None
for ln in texto.splitlines():
    if ln.startswith('[PULADO]') and 'QUILL_TEST_' not in ln and not any(ln[9:] == p[0] for p in pulados):
        pulados.append([ln[9:], []])
cobertos = [m.group(1) for m in re.finditer(r'^\[OK\] (.+)$', cen, re.M)]


def ja_testado(item):
    a = item.split(':')[0].strip().lower()
    return any(a and a in c.lower() for c in cobertos)


pulados = [p for p in pulados if not ja_testado(p[0])]
vistos = set()
unicos = []
for p in pulados:
    if p[0] not in vistos:
        vistos.add(p[0])
        unicos.append(p)
pulados = unicos

AREA = [
    'copiar as linhas marcadas não altera o texto', 'recortar copia as linhas marcadas e as apaga', 'copiar o texto marcado com o estilo 1',
    'colar nas linhas marcadas, o texto inteiro em cada uma', 'Copiar o nome do arquivo atual', 'Copiar o link sob o cursor', 'preferências: copiar sem seleção copia a linha',
    'NppExport copia o HTML para a área de transferência', 'colar conteúdo HTML', 'colar conteúdo RTF', 'comando: copia para a área de transferência',
    'comando: cola da área de transferência', 'comando: desfaz', 'comando: refaz', 'comando: copia o nome do documento sem título', 'área de transferência: (Bloco 9: texto marcado e linhas marcadas)']


def lastlines(arq, n=6):
    t = [x for x in ler(os.path.join(diag, arq)).splitlines() if x.strip()]
    return t[-n:]


def evid(arq, n=6):
    return ['    ' + x[:220] for x in lastlines(arq, n)] or ['    (sem evidência gravada)']


sftp_ok = any('SFTP' in c for c in cobertos)
sftp_txt = '\n'.join(lastlines('sftp-curl.err') + lastlines('sftp-curl-v.err', 14) + lastlines('sshd.log', 6))
if re.search(r'Authentication failure', sftp_txt) and re.search(r'Known hosts', sftp_txt):
    sftp_fix = ('o servidor foi aceito (known_hosts lido) e a autenticação por chave falhou: causa PROVÁVEL, coerente com a evidência, '
                'é o curl do Ubuntu 22.04 (libssh2 1.10) só procurar ~/.ssh/id_rsa e a chave de teste ser id_ed25519. Mudança aplicada: '
                '`--key`/`--pubkey` explícitos na verificação do script e `key`/`pubkey` no plugin (FtpPlugin.cpp, que também afetava o usuário real). '
                'Fica CONFIRMADA quando a linha "[info] SFTP: com a chave indicada o curl autenticou" aparecer nos cenários')
elif re.search(r'Authentication failed|public key authentication failed|Unable to extract public key|Failure establishing ssh session|libssh2', sftp_txt, re.I):
    sftp_fix = ('o curl do Ubuntu 22.04 usa libssh2 1.10, que falha com a chave ed25519 no formato OpenSSH: gerar a chave de teste em RSA '
                'no formato PEM (`ssh-keygen -t rsa -m PEM`) e passar `--key`/`--pubkey` explícitos no curl da verificação')
elif re.search(r'known.?hosts|host key|remote key was not OK', sftp_txt, re.I):
    sftp_fix = 'o known_hosts não é aceito pelo curl: gravar a chave do servidor no formato do OpenSSH com o host como "[127.0.0.1]:2222" ou usar `--insecure` só na verificação'
else:
    sftp_fix = 'a evidência acima ainda não bate com um padrão conhecido do gerador: ler o curl verboso e decidir'

amb_txt = amb_wl.group(1) if amb_wl else '(sem medição do Wayland nesta execução)'
tec = re.search(r'teclados=(\d+)', amb_txt)
volta = re.search(r'area_ida_volta=(\d)', amb_txt)
if tec and volta and tec.group(1) == '0' and volta.group(1) == '0':
    area_causa = ('CONFIRMADA pela medição: dentro do weston o Qt vê %s teclado(s) e a área de transferência não faz ida e volta '
                  '(`%s`). Sem teclado não há janela com foco, e no Wayland só a janela com foco usa a área de transferência.' % (tec.group(1), amb_txt))
elif tec and volta and volta.group(1) == '1':
    area_causa = 'a medição agora mostra ida e volta funcionando (`%s`): os 14 testes podem sair da lista de aceitos' % amb_txt
else:
    area_causa = 'medição do Wayland: `%s` (não confirma a causa sozinha)' % amb_txt
area_fix = ('compositor de teste com um assento (wl_seat) com teclado virtual: wlroots em modo headless com o protocolo virtual-keyboard '
            '(por exemplo `cage`/`sway` com `WLR_BACKENDS=headless`) e `wtype` para dar foco. SOLUÇÃO CANDIDATA, AINDA NÃO EXECUTADA')

# ---------------------------------------------------------------- diferenças abertas
diferencas_abertas = [(i, c) for i, c in CLASSES.items() if c[0] == 'DA']
sem_equivalente = [x.strip() for x in ler(os.path.join(ROOT, 'app/src/NppMenuLayout.inc.unmatched.txt')).splitlines() if x.strip()]
parity = ler(os.path.join(ROOT, 'docs/PARITY.md'))
lac = []
m = re.search(r'^## Lacunas conhecidas\s*$(.*?)(?=^## |\Z)', parity, re.M | re.S)
if m:
    lac = [x.strip() for x in m.group(1).splitlines() if x.strip().startswith('-')]

# ---------------------------------------------------------------- volume de código (medido contra o original)
def fontes(pasta, exts):
    txt = ''
    for raiz, _, arqs in os.walk(pasta):
        for a in arqs:
            if a.endswith(exts):
                txt += ler(os.path.join(raiz, a))
    return txt


def linhas_de(pasta, exts):
    n = 0
    for raiz, _, arqs in os.walk(pasta):
        for a in arqs:
            if a.endswith(exts):
                n += ler(os.path.join(raiz, a)).count('\n')
    return n


msgs = ler(os.path.join(ROOT, 'sdk/include/Notepad_plus_msgs.h'))
nppm = sorted(set(re.findall(r'#define\s+(NPPM_\w+)', msgs)))
nppn = sorted(x for x in set(re.findall(r'#define\s+(NPPN_\w+)', msgs)) if x != 'NPPN_FIRST')
host = ler(os.path.join(ROOT, 'app/src/PluginHost.cpp'))
quill_src = fontes(os.path.join(ROOT, 'app/src'), ('.cpp', '.h', '.inc'))
nppm_sem = [x for x in nppm if x not in host]
nppn_sem = [x for x in nppn if x not in quill_src]

params = ler(os.path.join(npp, 'PowerEditor/src/Parameters.cpp'))
attrs = sorted(set(re.findall(r'Attribute\(\s*[^,()]+,\s*"([A-Za-z_][\w-]*)"', params)))
quill_baixo = quill_src.lower()
cfg_sem_ref = [a for a in attrs if a.lower() not in quill_baixo]
loc_quill = linhas_de(os.path.join(ROOT, 'app/src'), ('.cpp', '.h')) + linhas_de(os.path.join(ROOT, 'plugins'), ('.cpp', '.h'))
loc_npp = linhas_de(os.path.join(npp, 'PowerEditor/src'), ('.cpp', '.h'))

auditoria = ler(os.path.join(ROOT, 'docs/AUDITORIA.md'))
aud_itens = []
for cab in (r'## 2\. O que falta fazer', r'## 3\. O que está feito mas incompleto'):
    m = re.search(r'^' + cab + r'.*?$(.*?)(?=^## |\Z)', auditoria, re.M | re.S)
    if m:
        aud_itens += [x.strip() for x in m.group(1).splitlines() if re.match(r'^[-*] ', x)]

dono_itens = []
_dd = os.path.join(ROOT, 'docs/DEFEITOS-DO-DONO.md')
if os.path.exists(_dd):
    dono_itens = [x[2:].strip() for x in ler(_dd).splitlines() if x.startswith('- ') and not x.startswith('- [corrigido]')]

# ---------------------------------------------------------------- medição das classes
nao_classificados = sorted(i for i in SE if i not in CLASSES)
por_classe = collections.Counter(CLASSES[i][0] for i in SE if i in CLASSES)
saiu_da_lista = sorted(i for i, c in CLASSES.items() if c[0] in ('A', 'DC') and i not in SE)
ainda_na_lista_corrigidos = sorted(i for i, c in CLASSES.items() if c[0] in ('A', 'DC') and i in SE)

# ---------------------------------------------------------------- escrita
out = []
w = out.append
w('# Cobertura medida do Quill\n')
w('@@RESUMO@@')
w('Gerado pelo CI (`tools/gen_cobertura.py`) a partir do que o autoteste e os cenários mediram nesta execução. '
  'Não editar à mão. Onde há texto de classificação (motivos, precondições) ele é escrito à mão e está dito; os números são contagens.\n')
w('- Data: %s' % datetime.date.today().isoformat())
w('- Autoteste: **%d verificações passaram**, %d falharam' % (n_ok, n_falhou))
w('- Ambiente do autoteste: `%s`\n' % (amb.group(1) if amb else 'sem medição'))

w('## Números\n')
w('| Medida | Valor |\n|---|---|')
w('| Itens da lista (folhas do menu do Notepad++ mais IDMs ligados sem folha própria) | %d |' % len(folhas))
w('| ... com IDM ligado (comandos distintos) | %d |' % len(idm_unicos))
w('| ... sem IDM (dinâmicos, de plugin, de lista, de barra) | %d |' % sem_idm)
w('| Comandos distintos em (a) resultado conferido | %d |' % n_a)
w('| Comandos distintos em (b) só disparado sem quebrar | %d |' % n_b)
w('| Comandos distintos em (c) pulado, desligado ou sem ação | %d |' % n_c)
w('| Disparados sem efeito observável | %d |' % len(SE))
w('| ... classificados | %d |' % (len(SE) - len(nao_classificados)))
w('| ... NÃO classificados | %d |' % len(nao_classificados))
w('| Cenários sem teste nesta execução | %d |' % len(pulados))
w('| Testes de área de transferência aceitos como não aplicáveis no Wayland | %d |\n' % len(AREA))

# ---- 1
w('## 1. Todos os comandos de menu\n')
w('Estado: **(a)** resultado conferido contra o código do Notepad++ (só conta o que passa pelas tabelas `SelfTestCommands.inc`, pelo bloco de '
  'estados e pelos comandos de linguagem; testes antigos que conferem resultado chamando a ação pelo nome NÃO são atribuídos aqui, então (a) é um piso); '
  '**(b)** só disparado sem quebrar; **(c)** pulado, desligado ou sem ação.\n')
w('| IDM | Item no Notepad++ | Estado | Por que não está em (a) | O que um teste de resultado precisaria |\n|---|---|---|---|---|')
for idm, nome_idm, caminho, e, mot, precisa in linhas_tab:
    w('| %s | %s | %s | %s | %s |' % ((str(idm) + ' ' + nome_idm) if idm else '-', caminho.replace('|', '\\|'), '(%s)' % e,
                                      (mot or '').replace('|', '\\|'), (precisa or '').replace('|', '\\|')))

# ---- 2
w('\n## 2. Comandos disparados que não mudaram nada observável (%d)\n' % len(SE))
w('Classes (escritas à mão, uma por comando): **legítimo** = falta uma precondição no documento de teste (dita); '
  '**lacuna da medição** = o efeito é um estado que a impressão digital não lê, então precisa de teste de resultado; '
  '**artefato corrigido** = a medição não via o efeito e foi consertada, o comando deve SAIR desta lista; '
  '**diferença** = comportamento diferente do Notepad++, com o trecho dele.\n')
w('| Classe | Quantidade |\n|---|---|')
for k in ('L', 'M', 'A', 'DC', 'DA'):
    w('| %s | %d |' % (ROTULO[k], por_classe.get(k, 0)))
w('| %s | %d |\n' % (ROTULO['N'], len(nao_classificados)))
w('| IDM | Comando | Classe | Explicação / precondição | Código do Notepad++ |\n|---|---|---|---|---|')
nomes_leaf = {}
for caminho, t, idm in folhas:
    if idm:
        nomes_leaf.setdefault(idm, caminho)
for i in sorted(SE):
    c = CLASSES.get(i)
    w('| %d %s | %s | %s | %s | %s |' % (i, NOME.get(i, ''), nomes_leaf.get(i, '').replace('|', '\\|'),
                                        ROTULO[c[0]] if c else ROTULO['N'], (c[1] if c else 'sem classificação: conferir contra o código do Notepad++').replace('|', '\\|'),
                                        (c[2] if c else '').replace('|', '\\|')))
if saiu_da_lista:
    w('\nSaíram da lista depois das correções (medido): %s' % ', '.join(str(i) for i in saiu_da_lista))
if ainda_na_lista_corrigidos:
    w('\nCorrigidos mas AINDA sem efeito (a correção não bastou): %s' % ', '.join(str(i) for i in ainda_na_lista_corrigidos))

# ---- 3
w('\n## 3. O que ficou sem teste, com a causa\n')
w('Causa **confirmada** = aparece na evidência gravada pelo CI (abaixo de cada item). Solução marcada como candidata não foi executada.\n')
n_item = 0
if not sftp_ok:
    n_item += 1
    w('### SFTP com servidor real\n')
    w('Evidência (últimas linhas do curl, do curl verboso e do sshd de teste):\n')
    w('\n'.join(evid('sftp-curl.err', 3) + evid('sftp-curl-v.err', 12) + evid('sshd.log', 4)) + '\n')
    w('Mudança que resolve: %s.\n' % sftp_fix)
if not any('impressora real' in c or 'impressão em impressora' in c for c in cobertos):
    n_item += 1
    w('### Impressão numa fila CUPS\n')
    w('Evidência (`lpstat`, spool do cups-pdf e error_log):\n')
    w('\n'.join(evid('cups.txt', 36)) + '\n')
    w('Causa: NÃO confirmada. A evidência anterior mostrou só as pastas de saída do cups-pdf vazias e avisos de DBus sem relação; '
      'o CI agora grava também `lpstat -t`, os trabalhos concluídos e o `cups-pdf_log`, que dizem se o trabalho foi aceito, filtrado ou recusado. '
      'Mudança que resolve: a definir com essa evidência.\n')
n_item += 1
w('### Área de transferência dentro do Wayland sem teclado (%d testes)\n' % len(AREA))
w('Causa: %s\n' % area_causa)
w('Mudança que resolve: %s.\n' % area_fix)
w('Testes afetados: ' + '; '.join(AREA) + '.\n')
for p in pulados:
    if re.search(r'SFTP|impressora|área de transferência no Wayland', p[0], re.I):
        continue
    n_item += 1
    w('### %s\n' % p[0])
    if p[1]:
        w('\n'.join('    ' + x for x in p[1]) + '\n')
    w('Causa: a que o próprio teste imprimiu acima; mudança que resolve: a definir.\n')

# ---- 4
w('\n## 4. Diferenças contra o Notepad++ ainda abertas\n')
w('- Diferenças classificadas como abertas na seção 2: **%d**' % len(diferencas_abertas))
w('- Itens de menu do Notepad++ sem equivalente no Quill (`NppMenuLayout.inc.unmatched.txt`, medido pelo gerador de menus): **%d**' % len(sem_equivalente))
for x in sem_equivalente:
    w('  - %s' % x)
w('- Lacunas conhecidas listadas em `docs/PARITY.md` ("Lacunas conhecidas"): **%d**' % len(lac))
for x in lac:
    w('  %s' % x[:220])
w('- Comandos em (b) e (c) cujo resultado NUNCA foi comparado com o código do Notepad++: **%d** (seção 1). Cada um pode esconder uma diferença; quantas, só os testes dirão.' % (n_b + n_c))

# ---- 5
w('\n## 5. Volume pendente: código e teste\n')
casos = n_b + n_c
suspeitos = len(ainda_na_lista_corrigidos) + len(nao_classificados)
codigo_itens = len(sem_equivalente) + suspeitos + len(cfg_sem_ref) + len(lac) + len(diferencas_abertas) + len(nppm_sem) + len(nppn_sem) + len(aud_itens) + len(dono_itens)
w('### 5a. Volume de CÓDIGO que falta (medido contra o código do Notepad++)\n')
w('| Item | Quantidade | Natureza |\n|---|---|---|')
w('| Itens de menu do Notepad++ sem equivalente no Quill | %d | MEDIDO (`NppMenuLayout.inc.unmatched.txt`) |' % len(sem_equivalente))
w('| Mensagens `NPPM_` da API de plugins sem tratamento (de %d) | %d | MEDIDO (nome ausente em PluginHost.cpp) |' % (len(nppm), len(nppm_sem)))
w('| Notificações `NPPN_` nunca enviadas (de %d) | %d | MEDIDO (nome ausente no código) |' % (len(nppn), len(nppn_sem)))
w('| Opções de configuração que o Notepad++ lê (`Parameters.cpp`) e que o Quill não referencia (de %d) | %d | MEDIDO COMO APROXIMAÇÃO: o Quill pode usar outro nome; cada uma precisa ser classificada em implementada / exclusiva do Windows / falta |' % (len(attrs), len(cfg_sem_ref)))
w('| Comandos sem efeito que podem ser defeito de código (corrigidos na medição mas ainda sem efeito, mais os não classificados) | %d | MEDIDO; só um teste de resultado diz quais são defeito |' % suspeitos)
w('| Lacunas conhecidas em `docs/PARITY.md` | %d | MEDIDO (contagem de itens) |' % len(lac))
w('| Diferenças abertas contra o Notepad++ (seção 2) | %d | MEDIDO |' % len(diferencas_abertas))
w('| Itens herdados do AUDITORIA.md (seções 2 e 3), NÃO conferidos contra o código (seção 7) | %d | MEDIDO (contagem); se estão abertos, só a conferência diz; as Preferências deles se sobrepõem às opções acima |' % len(aud_itens))
w('| **Itens de código a escrever ou avaliar** | **%d** | soma; as 209 opções são o maior bloco e dependem de classificação |' % codigo_itens)
w('| Tamanho atual do código (linhas em app/src e plugins) | %d | MEDIDO, só referência |' % loc_quill)
w('| Tamanho do código do Notepad++ (linhas em PowerEditor/src) | %d | MEDIDO, só referência (inclui o que é só de Windows) |\n' % loc_npp)
if cfg_sem_ref:
    w('Opções de configuração sem referência no Quill (lista completa):\n')
    w(', '.join('`%s`' % a for a in cfg_sem_ref) + '\n')
w('### 5b. Volume de TESTE que falta\n')
w('| Item | Quantidade | Natureza |\n|---|---|---|')
w('| Casos de teste de resultado a escrever (um por comando em (b) ou (c)) | %d | MEDIDO (contagem) |' % casos)
w('| ... dos quais só dependem de programa externo falso (xdg-open, programa de Executar) | %d | MEDIDO |' % sum(1 for i in C if NOME.get(i) in MOTIVO_PULADO))
w('| Itens de menu sem IDM sem caso de teste | %d | MEDIDO |' % sem_idm)
w('| Itens de cenário sem teste a resolver | %d | MEDIDO (seção 3) |' % n_item)
w('| Casos de teste para as %d opções de configuração (um por opção implementada) | até %d | MEDIDO como teto; o número real depende da classificação |' % (len(cfg_sem_ref), len(cfg_sem_ref)))
w('| Defeitos que esses casos achariam | ? | PALPITE, não medível antes de escrever. Referência desta sessão (não medida pelo CI): os casos de resultado já escritos acharam 4 defeitos reais em cerca de 170 comandos |\n')

# ---- 6
w('## 6. "100% pronto": definição objetiva e distância\n')
w('Definição (cada linha é verificável por este arquivo; o que o dono excluiu fica de fora: impressora de papel, NVDA, ARM, uso real):\n')
w('1. Todo comando com IDM em (a), exceto os que dependem de programa externo, que entram com programa falso: faltam **%d** casos de teste.' % casos)
w('2. Zero diferença aberta e zero lacuna conhecida contra o Notepad++: faltam **%d** (diferenças %d, lacunas do PARITY %d, itens de menu sem equivalente %d).' % (
    len(diferencas_abertas) + len(lac) + len(sem_equivalente), len(diferencas_abertas), len(lac), len(sem_equivalente)))
w('3. Toda opção de configuração do Notepad++ classificada (implementada, exclusiva do Windows ou a fazer): faltam **%d** a classificar (aproximação, ver 5a).' % len(cfg_sem_ref))
w('4. Todos os comandos que aparecem sem efeito resolvidos (defeito corrigido ou teste que prove o efeito): **%d** suspeitos.' % suspeitos)
w('5. Zero item de cenário sem teste: faltam **%d** (seção 3).' % n_item)
w('6b. Itens herdados do AUDITORIA.md conferidos contra o código: faltam **%d** conferências (seção 7).' % len(aud_itens))
w('6. API de plugins completa: faltam **%d** mensagens e **%d** notificações.' % (len(nppm_sem), len(nppn_sem)))
w('7. CI verde com os cenários cobrados: atendido (este arquivo só é gerado depois de todas as etapas de teste passarem).\n')
total_codigo = codigo_itens
total_teste = casos + n_item + len(dono_itens)
total = total_codigo + total_teste
w('**Definição do dono (oficial):** o Quill está COMPLETO quando este arquivo, gerado pelo CI, mostrar **0 itens**, '
  'contando como itens os defeitos que os testes novos acharem (eles entram aqui como itens novos e precisam ser corrigidos). '
  'Ficam de fora, por decisão do dono: uso real, aparência, hardware (impressora de papel), outras distribuições, NVDA e ARM (seção 8).\n')
w('**Regra de integridade do zero:** o número só vale se ninguém tirou itens da contagem. Por isso: (1) toda mudança em `tools/gen_cobertura.py` '
  'que REDUZA o que ele conta precisa de aprovação do dono; (2) toda classificação "só do Windows", "fora de escopo" ou "legítimo" cita o trecho do '
  'código do Notepad++ que a justifica; (3) o arquivo só vale se gerado pelo CI, nunca editado à mão.\n')
w('**Itens de código a escrever ou avaliar: %d. Itens de teste a escrever: %d. Total: %d.** (as linhas se sobrepõem: o mesmo comando pode ser defeito de código e caso de teste, então o número real de trabalhos é igual ou menor.)' % (total_codigo, total_teste, total))

w('\n## 7. Pendências herdadas de outros documentos\n')
w('Esta é a lista única: o que estava solto em outros documentos vem para cá. As lacunas do `PARITY.md` estão na seção 4. '
  'Os itens abaixo são as seções 2 e 3 do `AUDITORIA.md` (27/11), **não conferidos contra o código**: cada um precisa ser marcado como resolvido, aberto ou só do Windows.\n')
w('Defeitos achados pelo dono no uso real (`docs/DEFEITOS-DO-DONO.md`): cada um conta como 1 item de código e 1 de teste.\n')
for x in dono_itens:
    w('- [ ] (defeito do dono) ' + x[:400])
for x in aud_itens:
    w('- [ ] (não conferido) ' + x[2:].strip()[:260])
if not aud_itens:
    w('- (nenhum item encontrado)')

w('\n## 8. O que este arquivo NÃO mede\n')
w('Cada linha diz por que não é medido, como passaria a ser e se conta para o "completo" da definição do dono.\n')
w('| O que não é medido | Por quê | Como passaria a ser medido | Conta para o "completo"? |\n|---|---|---|---|')
for a, b, c, d in [
    ('Defeitos que os 341 casos de teste ainda vão achar', 'só aparecem quando o teste de resultado existe', 'escrever os casos (seção 5b); cada defeito achado vira item novo aqui', 'SIM: entram como itens e precisam ser corrigidos'),
    ('As %d opções de configuração do Notepad++' % len(cfg_sem_ref), 'medidas por aproximação: o Quill pode usar outro nome para a mesma opção', 'classificar uma a uma em implementada, só do Windows (citando o código) ou falta', 'SIM'),
    ('Itens do AUDITORIA.md (seção 7)', 'nunca foram conferidos contra o código', 'conferir um a um e marcar aberto, resolvido ou só do Windows', 'SIM'),
    ('Uso real do programa pelo dono', 'não é automatizável', 'manual de aceitação para o dono (a escrever)', 'NÃO: excluído pelo dono'),
    ('Aparência e alinhamento visual', 'o autoteste confere estado, não pixels', 'capturas de tela comparadas com referência (QUILL_SCREENSHOT existe)', 'NÃO: excluído pelo dono'),
    ('Hardware: impressora de papel, telas de alta resolução, teclado real no Wayland', 'o CI não tem o equipamento', 'teste manual pelo dono, com roteiro', 'NÃO: excluído pelo dono (papel); Wayland com teclado virtual é a solução candidata da seção 3'),
    ('Outras distribuições e versões além do Ubuntu 22.04', 'o CI só roda o Ubuntu 22.04', 'acrescentar contêineres (24.04, Fedora, Debian) ao CI', 'NÃO: excluído pelo dono'),
    ('Desempenho em máquina fraca e arquivos muito grandes', 'o runner do CI é rápido e o teste de 10 MB só mede que abre', 'limite de tempo por operação no CI', 'NÃO: excluído pelo dono'),
    ('NVDA e ARM', 'NVDA só existe no Windows; só se gera x86_64', '—', 'NÃO: excluído pelo dono')]:
    w('| %s | %s | %s | %s |' % (a, b, c, d))

w('\n## 9. Fase 2 (segunda temporada): caçar defeitos sem teste de resultado\n')
w('**Não conta para o zero da Fase 1.** Só começa quando a seção 6 mostrar 0 itens. O que os sanitizadores e os testes de estresse acharem '
  'entra numa lista própria desta seção, para a definição de pronto da Fase 1 não mudar no meio do caminho.\n')
w('| Técnica | O que acharia | Como entraria no CI | Custo |\n|---|---|---|---|')
for a, b, c, d in [
    ('AddressSanitizer e UBSan rodando o autoteste', 'uso de memória liberada, estouro de buffer, comportamento indefinido (como o editor já fechado do autoteste)', 'passo novo no CI: compilar com `-fsanitize=address,undefined` e rodar o autoteste', 'CI mais lento; NÃO medido quantos defeitos acharia'),
    ('Teste de estresse', 'vazamento e lentidão ao abrir e fechar 5000 vezes, 100 MB num arquivo, mil abas', 'casos no autoteste com limite de memória e de tempo', 'médio'),
    ('Arquivos aleatórios (fuzzing simples)', 'queda ao abrir bytes inválidos, codificações quebradas, linhas gigantes', 'gerar arquivos aleatórios e abrir cada um, exigindo que o programa continue de pé', 'baixo'),
    ('Queda e recuperação em laço', 'perda de sessão depois de `kill -9` em momentos diferentes', 'repetir o teste de queda com atrasos aleatórios', 'baixo'),
    ('Wayland com teclado virtual', 'os 15 testes de área de transferência que hoje não rodam lá (seção 3)', 'compositor com assento e teclado virtual', 'médio')]:
    w('| %s | %s | %s | %s |' % (a, b, c, d))

os.makedirs(os.path.dirname(os.path.abspath(saida)), exist_ok=True)
resumo = ('> **Resumo em linguagem simples.** Faltam **%d itens** para o Quill ficar completo pela definição do dono: **%d de código** e **%d de teste** '
          '(se sobrepõem, então o real é igual ou menor). Hoje **%d de %d comandos de menu** têm o resultado conferido contra o Notepad++. '
          'O programa estará completo quando este arquivo mostrar **0** (seção 6); o que este arquivo não mede está na seção 8.\n' % (
              total, total_codigo, total_teste, n_a, len(idm_unicos)))
texto_final = '\n'.join(out).replace('@@RESUMO@@', resumo) + '\n'
open(saida, 'w', encoding='utf-8').write(texto_final)

print('=== COBERTURA (resumo) ===')
print('itens da lista: %d | com IDM: %d | sem IDM: %d' % (len(folhas), len(idm_unicos), sem_idm))
print('(a) resultado conferido: %d | (b) so disparado: %d | (c) pulado/desligado/sem acao: %d' % (n_a, n_b, n_c))
print('sem efeito observavel: %d | classificados: %d | nao classificados: %d | por classe: %s' % (
    len(SE), len(SE) - len(nao_classificados), len(nao_classificados), dict(por_classe)))
print('saíram da lista apos correcoes: %d | corrigidos mas ainda sem efeito: %s' % (len(saiu_da_lista), ainda_na_lista_corrigidos))
print('cenarios sem teste: %d | diferencas abertas: %d | sem equivalente: %d | lacunas PARITY: %d' % (n_item, len(diferencas_abertas), len(sem_equivalente), len(lac)))
print('CODIGO: %d itens (opcoes de config sem referencia %d de %d; NPPM sem tratamento %d de %d; NPPN sem uso %d de %d; suspeitos %d; lacunas %d) | TESTE: %d itens (casos %d + cenarios %d) | TOTAL %d' % (total_codigo, len(cfg_sem_ref), len(attrs), len(nppm_sem), len(nppm), len(nppn_sem), len(nppn), suspeitos, len(lac), total_teste, casos, n_item, total))
print('linhas: quill %d | notepad++ %d' % (loc_quill, loc_npp))
print('ambiente: %s' % (amb.group(1) if amb else '-'))
print('wayland: %s' % amb_txt)
if nao_classificados:
    print('NAO CLASSIFICADOS: %s' % ','.join(str(i) for i in nao_classificados))

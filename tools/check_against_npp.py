#!/usr/bin/env python3
"""Confere o programa rodando contra as tabelas geradas do Notepad++:

1. Estrutura dos menus: todo item de `app/src/NppMenuLayout.inc` tem que aparecer no menu do programa,
   no mesmo caminho (o `.inc` é gerado de `Notepad_plus.rc`, o arquivo de recursos do Notepad++).
2. Atalhos: todo atalho de `app/src/NppDefaultShortcuts.inc` (gerado de `Parameters.cpp`) tem que estar
   no comando certo. Em alguns comandos o Quill mantém também o atalho antigo, como segundo atalho.

Uso: python3 tools/check_against_npp.py [build/app/quill]
Sai com 1 se achar diferença. Roda no CI.
"""
import os, re, subprocess, sys, tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
exe = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "build/app/quill")
cfg = tempfile.mkdtemp()

env = dict(os.environ, QUILL_DUMP_MENUS="1", QT_QPA_PLATFORM="offscreen",
           XDG_CONFIG_HOME=cfg, QUILL_CONFIG_DIR=cfg + "/q", HOME=cfg)
dump = subprocess.run([exe, "-multiInst", "-nosession"], env=env, capture_output=True, timeout=120, text=True).stdout

vivos = {}           # caminho do menu -> lista de atalhos
for linha in dump.splitlines():
    if "/" not in linha and "\t" not in linha:   # item da própria barra de menus (＋, ✕) vem sem "/", com tabulação
        continue
    partes = linha.split("\t")
    vivos[partes[0].replace("&", "")] = [p for p in partes[1:] if p]

problemas = []

# 1. Estrutura: o caminho de cada item, com os nomes do Notepad++, existe no programa.
layout = open(os.path.join(ROOT, "app/src/NppMenuLayout.inc"), encoding="utf-8").read()
linhas = re.findall(r'\{(\d+),\s*\'([PIS])\',\s*"([^"]*)",\s*"([^"]*)"\}', layout)
pilha = {}
esperados = {}                                   # caminho com os nomes do Notepad++ -> comando do Quill
for prof, tipo, texto, quill in linhas:
    prof = int(prof)
    nome = texto.replace("&", "")
    if tipo == "S":
        continue
    pai = "/".join(pilha[d] for d in sorted(pilha) if d < prof)
    caminho = (pai + "/" + nome) if pai else nome
    if tipo == "P":
        pilha = {d: v for d, v in pilha.items() if d < prof}
        pilha[prof] = nome
    else:
        esperados[caminho] = quill
faltando = [c for c in sorted(esperados) if c not in vivos]
if faltando:
    problemas.append(f"itens do menu do Notepad++ que não existem no programa ({len(faltando)}): {faltando[:8]}")

# 2. Atalhos: o atalho do Notepad++ está no comando certo.
QT_KEYS = {"CTRL": "Ctrl", "ALT": "Alt", "SHIFT": "Shift", "META": "Meta"}


def texto_do_atalho(expr):
    """'Qt::CTRL | Qt::ALT | Qt::Key_S' -> 'Ctrl+Alt+S' (como o Qt escreve)."""
    mods = [QT_KEYS[m] for m in ("CTRL", "ALT", "SHIFT", "META") if f"Qt::{m}" in expr]
    chave = re.search(r"Qt::Key_(\w+)", expr)
    if not chave:
        return None
    nome = chave.group(1)
    especiais = {"Delete": "Del", "Insert": "Ins", "Escape": "Esc", "Return": "Return", "Enter": "Enter",
                 "PageDown": "PgDown", "PageUp": "PgUp"}   # como o Qt escreve
    nome = especiais.get(nome, nome)
    if "Qt::KeypadModifier" in expr:
        nome = "Num+" + nome          # o Qt escreve as teclas do teclado numérico como "Ctrl+Num+1"
    return "+".join(mods + [nome])


idm_para_caminho = dict(re.findall(r'\{(IDM_\w+),\s*"([^"]+)"\}', open(os.path.join(ROOT, "app/src/NppMenuLayoutCommands.inc"), encoding="utf-8").read()))
sem_atalho = []
for idm, expr in re.findall(r"\{(IDM_\w+),\s*static_cast<int>\(([^)]*\))?\)?\}", open(os.path.join(ROOT, "app/src/NppDefaultShortcuts.inc"), encoding="utf-8").read()):
    caminho = idm_para_caminho.get(idm)
    if not caminho:
        continue                                  # comando sem item de menu próprio
    esperado = texto_do_atalho(expr or "")
    if not esperado:
        continue
    alvo = next((c for c, q in esperados.items() if q == caminho), None)
    atalhos = vivos.get(alvo) if alvo else None
    if atalhos is None:
        continue                                  # a falta do item já é reportada acima
    if esperado not in atalhos:
        sem_atalho.append(f"{caminho}: esperado {esperado}, encontrado {atalhos or 'nenhum'}")
if sem_atalho:
    problemas.append(f"atalhos diferentes do Notepad++ ({len(sem_atalho)}): " + "; ".join(sem_atalho[:6]))

for p in problemas:
    print("DIFERENÇA:", p)
print(f"menus do programa: {len(vivos)} itens; diferenças: {len(problemas)}")
sys.exit(1 if problemas else 0)

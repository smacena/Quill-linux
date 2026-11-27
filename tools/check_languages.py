#!/usr/bin/env python3
"""Confere os 96 idiomas do Notepad++ no Quill: cada um precisa ter os menus principais com o nome do arquivo de idioma
e a mesma quantidade de itens de menu do inglês (a estrutura de menus do Notepad++ não pode se perder ao traduzir).

Uso: python3 tools/check_languages.py [caminho do build/app/quill]
"""
import glob, os, re, subprocess, sys, tempfile
import xml.etree.ElementTree as ET

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
exe = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "build/app/quill")
work = tempfile.mkdtemp()


def dump(lang):
    cfg = os.path.join(work, lang or "en")
    os.makedirs(cfg + "/Quill", exist_ok=True)
    open(cfg + "/Quill/Quill.conf", "w").write("[General]\n" + (f"uiLanguage=npp:{lang}\n" if lang else ""))
    env = dict(os.environ, QUILL_DUMP_MENUS="1", QT_QPA_PLATFORM="offscreen", XDG_CONFIG_HOME=cfg, QUILL_CONFIG_DIR=cfg + "/q", HOME=cfg)
    out = subprocess.run([exe, "-multiInst", "-nosession"], env=env, capture_output=True, timeout=60, text=True).stdout
    return [l.split("\t")[0] for l in out.splitlines() if "/" in l]


expected = len(dump(None))
problems = []
files = sorted(glob.glob(ROOT + "/app/nativeLang/*.xml"))
for f in files:
    lang = os.path.basename(f)[:-4]
    items = ET.parse(f).getroot().findall("./Native-Langue/Menu/Main/Entries/Item")
    want = {re.sub(r"\(.\)\s*$", "", i.get("name", "").replace("&", "")).strip()
            for i in items if i.get("menuId") in ("file", "edit", "search", "view", "encoding", "language", "settings", "macro", "run")}
    lines = dump(lang)
    firsts = {re.sub(r"\(.\)\s*$", "", l.split("/")[0]).strip() for l in lines}
    if len(lines) != expected:
        problems.append(f"{lang}: {len(lines)} itens de menu (inglês: {expected})")
    missing = sorted(w for w in want if w not in firsts)
    if missing:
        problems.append(f"{lang}: menus sem o nome do idioma: {missing}")
for p in problems:
    print("DIFERENÇA:", p)
print(f"idiomas: {len(files)}; diferenças: {len(problems)}")
sys.exit(1 if problems else 0)

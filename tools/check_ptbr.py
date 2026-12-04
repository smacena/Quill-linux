#!/usr/bin/env python3
"""Todo texto tr("...") do código tem tradução em português do Brasil em app/src/Translations.cpp (kPortuguese),
salvo os de tools/ptbr_ignore.txt (nomes próprios e símbolos iguais nos dois idiomas). Sai com 1 se faltar algum."""
import glob, re, sys

root = sys.argv[1] if len(sys.argv) > 1 else '.'
t = open(f'{root}/app/src/Translations.cpp', encoding='utf-8').read()
i = t.index('kPortuguese[]')
keys = set(re.findall(r'\{"((?:[^"\\]|\\.)*)",\s*"', t[i:]))
try:
    ignore = {l.rstrip('\n') for l in open(f'{root}/tools/ptbr_ignore.txt', encoding='utf-8') if l.strip() and not l.startswith('#')}
except FileNotFoundError:
    ignore = set()
miss = {}
for f in glob.glob(f'{root}/app/src/*.cpp'):
    if f.endswith(('Translations.cpp', 'SelfTest.cpp')):
        continue
    for m in re.finditer(r'\btr\("((?:[^"\\]|\\.)*)"\)', open(f, encoding='utf-8').read()):
        k = m.group(1)
        if k not in keys and k not in ignore:
            miss.setdefault(k, set()).add(f.split('/')[-1])
for k in sorted(miss):
    print(f'sem tradução pt-BR: {k!r} ({", ".join(sorted(miss[k]))})')
print(f'{len(miss)} texto(s) sem tradução')
sys.exit(1 if miss else 0)

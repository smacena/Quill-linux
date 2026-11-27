#!/usr/bin/env python3
"""Converte os ícones da barra de ferramentas do Notepad++ (.ico com PNG dentro, e .bmp com magenta transparente)
para PNG em app/icons/<conjunto>/<nome>.png. Uso: make_toolbar_icons.py <PowerEditor/src/icons> <saida>"""
import sys, os
from PIL import Image
src, out = sys.argv[1:3]
sets = {'fluent-light': 'light/toolbar/regular', 'fluent-dark': 'dark/toolbar/regular',
        'filled-light': 'light/toolbar/filled', 'filled-dark': 'dark/toolbar/filled'}
for name, rel in sets.items():
    d = os.path.join(src, rel)
    o = os.path.join(out, name); os.makedirs(o, exist_ok=True)
    for f in sorted(os.listdir(d)):
        if not f.endswith('.ico'): continue
        im = Image.open(os.path.join(d, f))
        sizes = im.info.get('sizes') or {im.size}
        best = max(sizes, key=lambda s: s[0])
        im.size = best
        im = im.convert('RGBA')
        base = f[:-4].replace('_off', '').replace('_dis', '-disabled')
        im.save(os.path.join(o, base + '.png'))
# conjunto padrão (bmp com cor-chave magenta)
d = os.path.join(src, 'standard/toolbar'); o = os.path.join(out, 'standard'); os.makedirs(o, exist_ok=True)
for f in sorted(os.listdir(d)):
    if not f.endswith('.bmp'): continue
    im = Image.open(os.path.join(d, f)).convert('RGBA')
    px = im.load()
    for y in range(im.height):
        for x in range(im.width):
            r, g, b, a = px[x, y]
            if (r, g, b) == (255, 0, 255): px[x, y] = (0, 0, 0, 0)
    im.save(os.path.join(o, f[:-4] + '.png'))

#!/usr/bin/env python3
"""Gera app/src/NppDefaultShortcuts.inc: os atalhos padrão do Notepad++ (winKeyDefs em Parameters.cpp), por IDM_.
Uso: gen_default_shortcuts.py <Parameters.cpp> <menuCmdID.h do SDK> <saida>"""
import re, sys
src, header, out = sys.argv[1:4]
t = open(src, encoding='utf-8', errors='ignore').read()
a = t.index('winKeyDefs[]'); b = t.index('};', a)
defined = set(re.findall(r'^\s*#define\s+(IDM_\w+)', open(header).read(), re.M))
special = {'OEM_COMMA': 'Comma', 'OEM_PERIOD': 'Period', 'OEM_PLUS': 'Plus', 'OEM_MINUS': 'Minus', 'OEM_2': 'Slash', 'OEM_5': 'Backslash',
           'OEM_4': 'BracketLeft', 'OEM_6': 'BracketRight', 'OEM_1': 'Semicolon', 'OEM_7': 'Apostrophe', 'OEM_3': 'QuoteLeft',
           'RETURN': 'Return', 'SPACE': 'Space', 'TAB': 'Tab', 'DELETE': 'Delete', 'INSERT': 'Insert', 'NEXT': 'PageDown', 'PRIOR': 'PageUp',
           'BACK': 'Backspace', 'HOME': 'Home', 'END': 'End', 'UP': 'Up', 'DOWN': 'Down', 'LEFT': 'Left', 'RIGHT': 'Right', 'ESCAPE': 'Escape',
           'ADD': 'Plus', 'SUBTRACT': 'Minus', 'MULTIPLY': 'Asterisk', 'DIVIDE': 'Slash'}
rows = []
for vk, idm, c, al, s in re.findall(r'\{\s*(VK_\w+),\s*(IDM_\w+),\s*(true|false),\s*(true|false),\s*(true|false)', t[a:b]):
    if vk == 'VK_NULL' or idm not in defined: continue
    k = vk[3:]
    keypad = False
    if re.fullmatch(r'NUMPAD\d', k): key = 'Key_' + k[-1]; keypad = True
    elif k in ('ADD', 'SUBTRACT', 'MULTIPLY', 'DIVIDE'): key = 'Key_' + special[k]; keypad = True
    elif len(k) == 1: key = 'Key_' + k
    elif re.fullmatch(r'F\d+', k): key = 'Key_' + k
    elif k in special: key = 'Key_' + special[k]
    else: continue
    mods = [m for m, f in (('Qt::CTRL', c), ('Qt::ALT', al), ('Qt::SHIFT', s)) if f == 'true']
    if keypad: mods.append('Qt::KeypadModifier')
    rows.append('{%s, static_cast<int>(%s)},' % (idm, ' | '.join(mods + ['Qt::' + key])))
open(out, 'w').write('// Gerado por tools/gen_default_shortcuts.py: atalhos padrão do Notepad++ por IDM_.\n' + '\n'.join(rows) + '\n')
sys.stderr.write('%d atalhos\n' % len(rows))

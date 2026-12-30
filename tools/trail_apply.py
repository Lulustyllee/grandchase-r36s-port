#!/usr/bin/env python3
"""Poe as janelas reais do rastro da arma (tools/slash_windows.py) em converted/moves e build/game/moves. Mao direita = trail, mao esquerda = trailL.
Uso: python tools/slash_windows.py && python tools/trail_apply.py   (rodar depois de moves_export.py)"""
import collections, glob, os, re
sec = collections.defaultdict(dict); cur = None
for l in open('build/ag_vis/slash_trail.txt', encoding='utf-8'):
    if l.startswith('# '): cur = l[2:].split()[0]
    elif l.startswith('trail') and 'side=Right' in l: sec[cur].setdefault(l.split()[1], l.rstrip())
    elif l.startswith('trail') and 'side=Left' in l: sec[cur].setdefault('L' + l.split()[1], 'trailL' + l.rstrip()[5:])
n = 0
for f in glob.glob('converted/moves/*.txt') + glob.glob('build/game/moves/*.txt'):
    k = os.path.basename(f)[:-4]
    if '_wake' in k or not k[0].isdigit(): continue
    L = [l for l in open(f, encoding='utf-8').read().split('\n') if not l.startswith(('trail ', 'trailL '))]
    while L and not L[-1]: L.pop()
    add = list(sec.get(k, {}).values()); n += len(add); open(f, 'w', encoding='utf-8').write('\n'.join(L + add) + '\n')
print('secoes', len(sec), 'linhas gravadas', n)

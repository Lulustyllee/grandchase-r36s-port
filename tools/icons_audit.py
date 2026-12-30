#!/usr/bin/env python3
"""Auditoria de icones: por fonte de itens de build/game, conta itens sem icone / celula vazia / duplicada.
Uso: python -I tools/icons_audit.py [--root build/game]"""
import os, re, struct, sys, collections
import numpy as np
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
def tex(p):
    b = open(p, 'rb').read(); w, h, _ = struct.unpack('<HHI', b[4:12])
    a = np.frombuffer(b[12:12 + w * h * 2], '<u2').reshape(h, w)
    return np.stack([((a >> s) & 15) * 17 for s in (12, 8, 4, 0)], -1).astype('uint8')
_C = {}
def cell(base, t, u, v, w=40, h=40):
    p = os.path.join(base, t)
    if p not in _C: _C[p] = tex(p) if os.path.exists(p) else None
    im = _C[p]
    if im is None or v + h > im.shape[0] or u + w > im.shape[1]: return None
    return im[v:v + h, u:u + w]
def parse(path, key):
    out = []
    for l in open(path, encoding='utf-8', errors='replace'):
        if not l.startswith(key + ' '): continue
        d = dict(re.findall(r'(\w+)=(\S+)', l)); p = l.split(None, 2)
        out.append((int(p[1]), p[2].split()[0], d))
    return out
def audit(root, sources):
    res = {}
    for name, path, key in sources:
        base = os.path.dirname(path); rows = parse(path, key); bad = collections.defaultdict(list)
        sig = collections.defaultdict(list)
        for i, nm, d in rows:
            t = d.get('icon', '-')
            if t in ('-', None): bad['sem_icone'].append((i, nm)); continue
            c = cell(base, t, int(d.get('u', 0)), int(d.get('v', 0)), int(d.get('w', 40)), int(d.get('h', 40)))
            if c is None: bad['fora_tex'].append((i, nm)); continue
            if (c[..., 3] > 40).mean() < 0.03: bad['vazio'].append((i, nm)); continue
            sig[c.tobytes()].append((i, nm))
        res[name] = (len(rows), bad, sig)
    return res
if __name__ == '__main__':
    g = os.path.join(ROOT, 'build', 'game')
    S = [('items', g + '/items/items.txt', 'item'), ('sysitems', g + '/sysitems/items.txt', 'item'), ('cash', g + '/coordi/cash_items.txt', 'cash')]
    for n, (tot, bad, sig) in audit(g, S).items():
        print(n, 'total', tot, {k: len(v) for k, v in bad.items()}, 'celulas_unicas', len(sig))

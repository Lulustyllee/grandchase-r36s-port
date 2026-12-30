"""Auxiliar dos exportadores de sistemas secundarios: tabela Lua -> texto (uma linha por entrada, deterministico)."""
import os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import _lua as L, _br
_N = {}
class _Names(dict):
    """id -> nome. Tabelas do cliente usam ora o id real (56500) ora o id sem o zero final (SetItem/Attendance): get() tenta id e id*10."""
    def get(self, k, d=None):
        if dict.__contains__(self, k): return dict.__getitem__(self, k)
        if dict.__contains__(self, k * 10): return dict.__getitem__(self, k * 10)
        return d
    def __contains__(self, k): return self.get(k) is not None
    def __getitem__(self, k): return self.get(k)
def names(lang='br'):
    """br = texto exibido; us = para filtros por palavra em ingles"""
    if lang not in _N:
        n = _Names()
        for k, v in getattr(_br, lang)('.str_ItemName').items():
            if k.isdigit() and v.strip(): dict.__setitem__(n, int(k), re.sub(r'\s+', '_', v.strip()))
        _N[lang] = n
    return _N[lang]
ITEMKEYS = ('ItemID', 'GoodsID', 'RewardItemID', 'ITEM_GOODSID', 'TitleID', 'ID')

def rows(fname, table, tag=None, itemkeys=ITEMKEYS, enc='cp949'):
    t = L.load(fname, enc); env = L.consts(t)
    T = L.table(t, table, env)
    out = []
    if T is None: return out
    N = names(); tag = tag or table
    items = list(enumerate(T.arr)) + [(k, v) for k, v in sorted(T.items(), key=lambda x: str(x[0]))]
    for k, e in items:
        nm = ''
        if isinstance(e, L.LT):
            for key in itemkeys:
                v = e.get(key)
                if isinstance(v, int) and v in N and key != 'ID': nm = ' name=' + N[v]; break
        out.append('%s %s %s%s' % (tag, k, L.dump(e), nm))
    return out

def emit(outdir, fname, header, specs):
    base = os.path.join(L.ROOT, 'converted', outdir)
    os.makedirs(base, exist_ok=True)
    with open(os.path.join(base, fname), 'w', encoding='utf-8', newline='\n') as f:
        f.write(header.rstrip('\n') + '\n')
        n = 0
        for s in specs:
            for r in rows(*s[:2], **(s[2] if len(s) > 2 else {})):
                f.write(r + '\n'); n += 1
    print(outdir + '/' + fname, n, 'linhas')

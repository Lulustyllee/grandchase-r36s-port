"""Mapeia indices numericos de textura (def_tex_idx = 411) para nomes UI_TEXTURE_* por votacao:
nos de mesmo nome e mesmo retangulo UV em .stg que usam NOME x .stg que usam NUMERO. Saida: converted/ui/texmap.txt (idx nome votos)."""
import os, sys, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from stg_ui import load, walk
import _uilib as U
SD = os.path.join(U.ROOT, 'extracted', 'ui_stg')
PRE = ('def', 'hov', 'act', 'sel', 'loc', 'dis')
def entries(n):
    for p in PRE:
        t = n.get(p + '_tex_idx')
        if t is None: continue
        uv = tuple(n.get(p + '_' + k) for k in ('tu1', 'tv1', 'tu2', 'tv2'))
        yield p, t, uv
def main():
    named = collections.defaultdict(set)   # (nome, pre, uv) -> {nomes}
    nums = []
    for f in sorted(os.listdir(SD)):
        if not f.endswith('.stg'): continue
        try: r = load(os.path.join(SD, f))
        except Exception: continue
        for n, d in walk(r):
            for p, t, uv in entries(n):
                key = (str(n.get('name')), p, uv)
                if isinstance(t, str): named[key].add(t[len('UI_TEXTURE_'):] if t.startswith('UI_TEXTURE_') else t)
                else: nums.append((key, t))
    votes = collections.defaultdict(collections.Counter)
    for key, t in nums:
        for nm in named.get(key, ()): votes[t][nm] += 1
    with open(os.path.join(U.ROOT, 'converted', 'ui', 'texmap.txt'), 'w') as o:
        for t in sorted(votes):
            c = votes[t].most_common(3)
            o.write('%d %s %s\n' % (t, c[0][0], ' '.join('%s=%d' % x for x in c)))
    print(len(votes), 'indices mapeados')
main()

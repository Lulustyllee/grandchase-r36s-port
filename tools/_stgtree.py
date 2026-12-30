"""Debug: imprime a arvore de um .stg (id, tipo, x,y,w,h, vis, tex). Uso: python tools/_stgtree.py ui_x.stg [maxdepth]"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from stg_ui import load
import _uilib as U
r = load(os.path.join(U.ROOT, 'extracted', 'ui_stg', sys.argv[1]))
md = int(sys.argv[2]) if len(sys.argv) > 2 else 9
def rec(n, d, p):
    if d > md: return
    nm = str(n.get('name', n.get('type', '?')))
    x = n.get('window_x', n.get('create_x')); y = n.get('window_y', n.get('create_y'))
    t = n.get('def_tex_idx') or n.get('loc_tex_idx') or ''
    uvs = ''
    if isinstance(t, str) and t.startswith('UI_'):
        uvs = '%s %s,%s,%s,%s' % (t[11:], n.get('def_tu1'), n.get('def_tv1'), n.get('def_tu2'), n.get('def_tv2'))
    print('%s%s [%s] %sx%s @%s,%s v=%s %s%s' % ('  ' * d, nm, n.get('type'), n.get('width'), n.get('height'), x, y, n.get('visible', 1), uvs,
          ' HOV' if 'hov_tu1' in n else ''))
    for c in n['children']: rec(c, d + 1, p)
rec(r, 0, [])

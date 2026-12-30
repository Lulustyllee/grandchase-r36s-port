"""Biblioteca das telas 'Classic' (cash_shop_scene etc.): indices numericos de textura -> atlas, flatten com posicao absoluta, preview."""
import os, sys, re, struct
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import _uilib as U
from stg_ui import load
from PIL import Image, ImageDraw, ImageFont
ROOT = U.ROOT
STG = os.path.join(ROOT, 'extracted', 'ui_stg')
OUT = os.path.join(ROOT, 'converted', 'ui')
FONTF = os.path.join(ROOT, 'game_data', 'Fonts', 'NotoSans@us.ttf')
# indices que a votacao (ui_texmap.py) nao cobre: achados por inspecao visual (docs/ui.md)
MANUAL = {255: 'gc_bg1', 256: 'gc_bg2'}
def texmap():
    m = {}
    for l in open(os.path.join(OUT, 'texmap.txt'), encoding='utf-8'):
        t = l.split()
        m[int(t[0])] = t[1]
    m.update(MANUAL)
    return m
TM = texmap()
def texkey(t):
    """def_tex_idx (nome UI_TEXTURE_X ou numero) -> chave do atlas (minusculo) ou None"""
    if isinstance(t, str) and t.startswith('UI_TEXTURE_'): return t[11:].lower()
    if isinstance(t, (int, float)) and int(t) in TM: return TM[int(t)].lower()
    return None
def pos(n):
    return float(n.get('window_x', n.get('create_x', 0)) or 0), float(n.get('window_y', n.get('create_y', 0)) or 0)
def stg(fn):
    return load(os.path.join(STG, fn))
def find(n, path):
    """acha no por caminho de nomes 'a.b.c' a partir de n (filho direto por nome)"""
    for p in path.split('.'):
        for c in n['children']:
            if str(c.get('name')) == p: n = c; break
        else: return None
    return n
def flat(n, ox=0, oy=0, show=(), hide=(), pre='def', path='', vis=True, out=None, force_vis=False):
    """lista de elementos desenhaveis sob n. origem (ox,oy) = posicao absoluta do PAI de n.
    show/hide: caminhos relativos a raiz de n (prefixo) para forcar visivel/oculto."""
    if out is None: out = []
    nm = str(n.get('name', n.get('type', '?'))).replace(' ', '_')
    p = (path + '.' + nm) if path else nm
    x, y = pos(n); ax, ay = ox + x, oy + y
    v = vis and (n.get('visible', 1) != 0 or any(p == s for s in show))
    if any(p == h or p.startswith(h + '.') for h in hide): v = False
    t = n.get(pre + '_tex_idx')
    if t is not None and n.get('width') and n.get('height'):
        k = texkey(t)
        a = [n.get(pre + '_' + q) for q in ('tu1', 'tv1', 'tu2', 'tv2')]
        if None not in a and a[2] > a[0] and a[3] > a[1]:
            out.append(dict(path=p, key=k, raw=t, u=a[0], v=a[1], w=a[2] - a[0], h=a[3] - a[1], x=ax, y=ay, sw=float(n['width']), sh=float(n['height']), vis=v, color=n.get('color'), node=n))
    n0 = len(out)
    for c in n['children']:
        flat(c, ax, ay, show, hide, pre, p, v, out)
    if n.get('type') == 'gc_sizingbox' and n.get('width') and n.get('height'):
        relayout(out[n0:], p, ax, ay, float(n['width']), float(n['height']))
    return out
_img = {}
def atlas(k):
    if k not in _img:
        fn = U.resolve(k)
        _img[k] = U.load_dds(fn) if fn else None
    return _img[k]
def tint(im, color):
    if color is None: return im
    c = int(color); a, r, g, b = (c >> 24) & 255, (c >> 16) & 255, (c >> 8) & 255, c & 255
    if (a, r, g, b) == (255, 255, 255, 255): return im
    ch = im.split()
    return Image.merge('RGBA', (ch[0].point(lambda q: q * r // 255), ch[1].point(lambda q: q * g // 255), ch[2].point(lambda q: q * b // 255), ch[3].point(lambda q: q * a // 255)))
def draw_el(canvas, e):
    im = atlas(e['key']) if e['key'] else None
    if im is None: return False
    c = im.crop((int(e['u']), int(e['v']), int(e['u'] + e['w']), int(e['v'] + e['h'])))
    sw, sh = int(round(e['sw'])), int(round(e['sh']))
    if sw <= 0 or sh <= 0: return False
    if (sw, sh) != c.size: c = c.resize((sw, sh), Image.NEAREST if min(c.size) <= 2 else Image.BILINEAR)
    c = tint(c, e.get('color'))
    canvas.alpha_composite(c, (int(round(e['x'])), int(round(e['y'])))) if 0 <= e['x'] < canvas.width - 1 and 0 <= e['y'] < canvas.height - 1 and e['x'] + sw <= canvas.width and e['y'] + sh <= canvas.height else canvas.paste(c, (int(round(e['x'])), int(round(e['y']))), c)
    return True
def font(sz):
    return ImageFont.truetype(FONTF, int(sz))
def render(els, bg=(40, 44, 56, 255), size=(1024, 768)):
    cv = Image.new('RGBA', size, bg)
    miss = {}
    for e in els:
        if not e['vis']: continue
        if not draw_el(cv, e): miss[e['raw']] = miss.get(e['raw'], 0) + 1
    return cv, miss
def write_tex(k):
    """garante converted/ui/<k>.tex"""
    fn = os.path.join(OUT, k + '.tex')
    if not os.path.exists(fn):
        im = atlas(k)
        if im is None: return False
        open(fn, 'wb').write(b'GCT1' + struct.pack('<HHI', im.width, im.height, 0) + im.tobytes())
    return True

def relayout(els, p, ax, ay, W, H):
    """gc_sizingbox: o engine recalcula as 9 fatias pelo tamanho da caixa (as posicoes do .stg tem folgas de edicao)."""
    d = {}
    for e in els:
        if e['path'].startswith(p + '.') and e['path'].count('.') == p.count('.') + 1: d[e['path'].rsplit('.', 1)[1]] = e
    g = lambda k, a: d[k][a] if k in d else None
    cl = g('left_top', 'sw') or g('left', 'sw') or g('left_bottom', 'sw') or 0
    cr = g('right_top', 'sw') or g('right', 'sw') or g('right_bottom', 'sw') or 0
    ct = g('left_top', 'sh') or g('top', 'sh') or g('right_top', 'sh') or 0
    cb = g('left_bottom', 'sh') or g('bottom', 'sh') or g('right_bottom', 'sh') or 0
    def put(k, x, y, w, h):
        if k in d: d[k].update(x=x, y=y, sw=w, sh=h)
    put('left_top', ax, ay, cl, ct); put('top', ax + cl, ay, W - cl - cr, ct); put('right_top', ax + W - cr, ay, cr, ct)
    put('left', ax, ay + ct, cl, H - ct - cb); put('center', ax + cl, ay + ct, W - cl - cr, H - ct - cb); put('right', ax + W - cr, ay + ct, cr, H - ct - cb)
    put('left_bottom', ax, ay + H - cb, cl, cb); put('bottom', ax + cl, ay + H - cb, W - cl - cr, cb); put('right_bottom', ax + W - cr, ay + H - cb, cr, cb)

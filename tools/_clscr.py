"""Construtor de telas screens_rt.txt (gramatica em docs/ui.md) + preview identico ao que o engine desenha."""
import os, sys, struct
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import _cl
from _cl import OUT, ROOT
from PIL import Image, ImageDraw, ImageFont
FONTS = os.path.join(ROOT, 'game_data', 'Fonts')
_fc = {}
def font(sz, bold=True):
    k = (int(sz), bold)
    if k not in _fc:
        fn = 'Roboto-Bold.ttf' if bold else 'NotoSans@us.ttf'
        try: _fc[k] = ImageFont.truetype(os.path.join(FONTS, fn), int(sz))
        except Exception: _fc[k] = ImageFont.truetype(os.path.join(FONTS, 'NotoSans@us.ttf'), int(sz))
    return _fc[k]

class Scr:
    def __init__(s, name, bg=(30, 34, 46, 255)):
        s.name = name; s.ops = []; s.misc = []; s.bg = bg; s.baked = []   # baked: imagens derivadas (rotulos, cores) -> atlas cl_<name>.tex
        s.plist = []; s.fields = []; s.sample = {}; s.focus = []; s.on = []; s.grids = []; s.eqs = []; s.ivs = []
    # ---- desenho
    def I(s, key, u, v, w, h, x, y, sw=None, sh=None, var=None, val=None):
        s.ops.append(dict(k='I', key=key, u=u, v=v, w=w, h=h, x=x, y=y, sw=sw or w, sh=sh or h, var=var, val=val))
    def els(s, els, keep=None, dx=0, dy=0, var=None, val=None):
        n = 0
        for e in els:
            if not e['vis'] or not e['key']: continue
            if keep and not keep(e): continue
            c = e.get('color')
            if c is not None and int(c) & 0xffffffff != 0xffffffff:
                s.baked_el(e, dx, dy, var, val)
            else:
                s.I(e['key'], e['u'], e['v'], e['w'], e['h'], e['x'] + dx, e['y'] + dy, e['sw'], e['sh'], var, val)
            n += 1
        return n
    def baked_el(s, e, dx=0, dy=0, var=None, val=None):
        im = _cl.atlas(e['key']); 
        if im is None: return
        c = im.crop((int(e['u']), int(e['v']), int(e['u'] + e['w']), int(e['v'] + e['h'])))
        c = _cl.tint(c, e['color'])
        if c.size[0] * c.size[1] <= 16:   # cor chapada: 4x4 basta
            c = c.resize((4, 4), Image.NEAREST)
        s.ops.append(dict(k='B', img=c, x=e['x'] + dx, y=e['y'] + dy, sw=e['sw'], sh=e['sh'], var=var, val=val))
    def solid(s, rgba, x, y, w, h):
        s.ops.append(dict(k='B', img=Image.new('RGBA', (4, 4), rgba), x=x, y=y, sw=w, sh=h, var=None, val=None))
    def T(s, text, x, y, w, h, size=14, color=(255, 255, 255, 255), align='c', bold=True, outline=None, valign='m'):
        im = Image.new('RGBA', (int(w), int(h)), (0, 0, 0, 0)); d = ImageDraw.Draw(im); f = font(size, bold)
        bb = d.textbbox((0, 0), text, font=f); tw = bb[2] - bb[0]
        while tw > w and size > 8:
            size -= 1; f = font(size, bold); bb = d.textbbox((0, 0), text, font=f); tw = bb[2] - bb[0]
        tx = (w - tw) / 2 - bb[0] if align == 'c' else (2 - bb[0] if align == 'l' else w - tw - 2 - bb[0])
        ty = (h - (bb[3] - bb[1])) / 2 - bb[1] if valign == 'm' else 0 - bb[1] + 1
        if outline:
            for ox in (-1, 0, 1):
                for oy in (-1, 0, 1):
                    if ox or oy: d.text((tx + ox, ty + oy), text, font=f, fill=outline)
        d.text((tx, ty), text, font=f, fill=color)
        s.ops.append(dict(k='B', img=im, x=x, y=y, sw=w, sh=h, var=None, val=None, txt=True))
    def P(s, btn, x, y, w, h, st=(None, None, None)):
        """st[i] = (key,u,v,w,h) ou None; i: 0 normal 1 hover/foco 2 pressionado. Texto/ornamentos extras entram como ops antes."""
        s.plist.append(dict(btn=btn, x=x, y=y, w=w, h=h, st=st))
    def D(s, name, x, y, w, h, sample=None, color=(235, 235, 245, 255), size=None, align='l'):
        s.fields.append((name, x, y, w, h))
        if sample is not None: s.sample[name] = (sample, color, size, align)
    def IV(s, var, val, *a, **k):
        n0 = len(s.ops); s.I(*a, var=var, val=val, **k)
    def F(s, *names): s.focus += list(names)
    def O(s, btn, act): s.on.append((btn, act))
    # ---- saida
    def pack(s):
        """atlas derivado: todas as imagens 'B' -> cl_<name>.tex ; devolve (img, {id(op): (u,v)})"""
        ims = [op for op in s.ops if op['k'] == 'B']
        W = 1024; x = y = rowh = 0; pos = {}
        for op in ims:
            w, h = op['img'].size
            if x + w > W: x = 0; y += rowh + 1; rowh = 0
            pos[id(op)] = (x, y); x += w + 1; rowh = max(rowh, h)
        H = 1
        while H < y + rowh + 1: H *= 2
        at = Image.new('RGBA', (W, max(H, 16)), (0, 0, 0, 0))
        for op in ims: at.paste(op['img'], pos[id(op)])
        return at, pos
    def lines(s, atlas_name):
        at, pos = s.pack(); out = ['S ' + s.name]
        used = set()
        for op in s.ops:
            if op['k'] == 'I':
                used.add(op['key'])
                pre = ('IV %s %s' % (op['var'], op['val'])) if op['var'] else 'I'
                out.append('%s %s.tex %g %g %g %g %g %g %g %g' % (pre, op['key'], op['u'], op['v'], op['w'], op['h'], op['x'], op['y'], op['sw'], op['sh']))
            elif op['k'] == 'B' and not op.get('txt'):
                u, v = pos[id(op)]; w, h = op['img'].size
                pre = ('IV %s %s' % (op['var'], op['val'])) if op['var'] else 'I'
                out.append('%s %s.tex %d %d %d %d %g %g %g %g' % (pre, atlas_name, u, v, w, h, op['x'], op['y'], op['sw'], op['sh']))
        for p in s.plist:
            t = []
            for st in p['st']:
                if st: used.add(st[0]); t.append('%s.tex %g %g %g %g' % st)
                else: t.append('-')
            out.append('P %s %g %g %g %g %s' % (p['btn'], p['x'], p['y'], p['w'], p['h'], ' '.join(t)))
        for op in s.ops:
            if op['k'] == 'B' and op.get('txt'):
                u, v = pos[id(op)]; w, h = op['img'].size
                out.append('T %s.tex %d %d %d %d %g %g %g %g' % (atlas_name, u, v, w, h, op['x'], op['y'], op['sw'], op['sh']))
        for l in s.misc: out.append(l)
        for g in s.grids: out.append('GRID %s %g %g %d %d %g %g' % g)
        for q in s.eqs: out.append('EQ %s %s %g %g %g %g' % q)
        if s.focus: out.append('F ' + ' '.join(s.focus))
        for b, a in s.on: out.append('O %s %s' % (b, a))
        for f in s.fields: out.append('D %s %g %g %g %g' % f)
        return out, at, used
    def write(s, atlas_name=None):
        atlas_name = atlas_name or 'cl_' + s.name
        out, at, used = s.lines(atlas_name)
        for k in used: _cl.write_tex(k)
        open(os.path.join(OUT, atlas_name + '.tex'), 'wb').write(b'GCT1' + struct.pack('<HHI', at.width, at.height, 0) + at.tobytes())
        return out
    # ---- preview (replica o desenho do engine)
    def preview(s, path, focus=None, extra=None):
        cv = Image.new('RGBA', (1024, 768), s.bg)
        at, pos = s.pack()
        def put(c, x, y, sw, sh):
            sw, sh = int(round(sw)), int(round(sh))
            if sw <= 0 or sh <= 0: return
            if c.size != (sw, sh): c = c.resize((sw, sh), Image.NEAREST if min(c.size) <= 4 else Image.BILINEAR)
            cv.alpha_composite(c.crop((max(0, -int(round(x))), max(0, -int(round(y))), min(sw, 1024 - int(round(x))), min(sh, 768 - int(round(y))))), (max(0, int(round(x))), max(0, int(round(y))))) if (x < 1024 and y < 768 and x + sw > 0 and y + sh > 0) else None
        def crop(key, u, v, w, h):
            im = _cl.atlas(key)
            if im is None:
                fn = os.path.join(OUT, key + '.tex')
                if os.path.exists(fn):
                    b = open(fn, 'rb').read(); iw, ih = struct.unpack_from('<HH', b, 4); im = Image.frombytes('RGBA', (iw, ih), b[12:12 + iw * ih * 4]); _cl._img[key] = im
            return im.crop((int(u), int(v), int(u + w), int(v + h))) if im else None
        ex = extra or {}
        for op in s.ops:
            if op['k'] == 'I':
                if op['var'] and ex.get(op['var'], 0) != op['val']: continue
                c = crop(op['key'], op['u'], op['v'], op['w'], op['h'])
                if c: put(c, op['x'], op['y'], op['sw'], op['sh'])
            elif op['k'] == 'B' and not op.get('txt'):
                if op['var'] and ex.get(op['var'], 0) != op['val']: continue
                put(op['img'], op['x'], op['y'], op['sw'], op['sh'])
        for p in s.plist:
            st = p['st'][1 if p['btn'] == focus and p['st'][1] else 0]
            if st:
                c = crop(*st)
                if c: put(c, p['x'], p['y'], p['w'], p['h'])
        for op in s.ops:
            if op['k'] == 'B' and op.get('txt'): put(op['img'], op['x'], op['y'], op['sw'], op['sh'])
        d = ImageDraw.Draw(cv)
        for name, x, y, w, h in s.fields:
            if name in s.sample:
                t, col, size, al = s.sample[name]; f = font(size or min(h * 0.72, 22), True)
                tw = d.textlength(t, font=f)
                d.text((x + 2 if al == 'l' else (x + (w - tw) / 2 if al == 'c' else x + w - tw - 2), y + (h - (size or min(h * .72, 22))) / 2 - 2), t, font=f, fill=col)
        for a in s.eqs: pass
        if focus:
            r = s.rect(focus)
            if r: d.rectangle([r[0] - 1, r[1] - 1, r[0] + r[2] + 1, r[1] + r[3] + 1], outline=(255, 217, 64, 255), width=2)
        cv.convert('RGB').save(path)
    def rect(s, b):
        r = [(p['x'], p['y'], p['x'] + p['w'], p['y'] + p['h']) for p in s.plist if p['btn'] == b]
        if r: return (min(a[0] for a in r), min(a[1] for a in r), max(a[2] for a in r) - min(a[0] for a in r), max(a[3] for a in r) - min(a[1] for a in r))
        for q in s.eqs:
            if q[0] == b: return q[2:6]
        return None

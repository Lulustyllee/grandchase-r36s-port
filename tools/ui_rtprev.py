"""Preview de um bloco S de converted/ui/screens_rt.txt (replica simplificada do desenho do engine: I/IV(var=0)/P/T; D como retangulo)
uso: python tools/ui_rtprev.py <tela> [saida.png]"""
import os, sys, struct
from PIL import Image, ImageDraw
ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')); UI = os.path.join(ROOT, 'converted', 'ui')
_c = {}
def tex(n):
    if n not in _c:
        f = os.path.join(UI, n)
        if not os.path.exists(f): _c[n] = None
        else:
            b = open(f, 'rb').read(); w, h, fm = struct.unpack('<HHI', b[4:12])
            _c[n] = Image.frombytes('RGBA', (w, h), b[12:12 + w * h * 4])
    return _c[n]
def blit(cv, a):
    t = tex(a[0]); u, v, w, h, x, y, sw, sh = [float(q) for q in a[1:9]]
    if t is None: return
    c = t.crop((int(u), int(v), int(u + w), int(v + h)))
    if (int(sw), int(sh)) != c.size and sw > 0 and sh > 0: c = c.resize((int(round(sw)), int(round(sh))))
    if x >= 1024 or y >= 768 or x + c.size[0] <= 0 or y + c.size[1] <= 0: return
    cv.alpha_composite(c.crop((max(0, -int(x)), max(0, -int(y)), min(c.size[0], 1024 - int(x)), min(c.size[1], 768 - int(y)))), (max(0, int(x)), max(0, int(y))))
def main(name, out):
    cv = Image.new('RGBA', (1024, 768), (20, 22, 30, 255)); L = []; on = False
    for l in open(os.path.join(UI, 'screens_rt.txt'), encoding='utf-8').read().split('\n'):
        if l.startswith('S '): on = l[2:].strip() == name; continue
        if on: L.append(l.split(' '))
    for t in [t for t in L if t[0] == 'I']: blit(cv, t[1:10])
    for t in [t for t in L if t[0] == 'IV' and t[2] == '0']: blit(cv, t[3:12])
    for t in [t for t in L if t[0] == 'P']:
        if t[6] != '-': blit(cv, [t[6], t[7], t[8], t[9], t[10], t[2], t[3], t[4], t[5]])
    for t in [t for t in L if t[0] == 'T']: blit(cv, t[1:10])
    d = ImageDraw.Draw(cv)
    for t in [t for t in L if t[0] == 'D']: d.rectangle([float(t[2]), float(t[3]), float(t[2]) + abs(float(t[4])), float(t[3]) + abs(float(t[5]))], outline=(255, 0, 255, 255))
    cv.convert('RGB').save(out); print(out)
if __name__ == '__main__':
    n = sys.argv[1]; main(n, sys.argv[2] if len(sys.argv) > 2 else os.path.join(ROOT, 'build', 'ui_prev', 'rt_%s.png' % n))

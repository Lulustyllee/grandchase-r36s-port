# Artes de carregamento por dungeon (tex_dungeon_loading.kom, extraido em extracted/_loading) -> converted/ui2/load_<id>.tex (GCT1 RGBA4444, 512x384)
# Par dungeon->imagem [INF]: segue a ordem dos ids (DungeonInfo) e foi conferido pelos titulos em coreano e pelos chefes desenhados.
import glob, os, struct, numpy as np
from PIL import Image
src = {os.path.basename(f).lower(): f for f in glob.glob('extracted/_loading/**/*.dds', recursive=True)}
def num(i):
    if i <= 27: return i - 7
    if i == 30: return 21
    if i == 36: return 22
    if 39 <= i <= 50 or 55 <= i <= 76: return i - 16
    if 78 <= i <= 95: return i - 19
def save(im, p):
    a = np.asarray(im.convert('RGB').resize((512, 384), Image.LANCZOS), dtype=np.uint16) * 15 + 127
    a = a // 255; v = (a[..., 0] << 12) | (a[..., 1] << 8) | (a[..., 2] << 4) | 15
    open(p, 'wb').write(b'GCT1' + struct.pack('<HHI', 512, 384, 1) + v.astype('<u2').tobytes())
n = 0
for l in open('build/game/stages/dungeons.txt', encoding='utf-8'):
    p = l.split()
    if not p or p[0] != 'dungeon': continue
    k = num(int(p[1])); f = src.get('loadingimage%02d.dds' % k) if k is not None else None
    if not f: print('sem arte:', p[1], p[2]); continue
    for d in ('converted/ui2', 'build/game/ui2'): save(Image.open(f), '%s/load_%s.tex' % (d, p[1]))
    n += 1
print(n, 'artes')

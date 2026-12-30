#!/usr/bin/env python3
"""Arte da 7a leva de telas (engine/modern_ui*.h) -> converted/ui2/ (e build/game/ui2).
Depot: room_<id> (arte do chefe na sala, tex_dungeon_infoimage.kom), atlas soltos (a_*), icone cinza das dungeons bloqueadas (dgray.txt), fonte Roboto-Bold.
Video do usuario (nao existe na build de 2022): icones da barra inferior, circulos do topo, brasao dos continentes, Passe Chaser, fundo da arvore de talentos."""
import os, re, sys, io, shutil, struct, unicodedata, subprocess
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import depot, numpy as np
from PIL import Image, ImageFilter, ImageDraw
def gb(a, r):
    a = a.astype(np.float64)
    for ax in (0, 1): p = np.concatenate([np.repeat(a.take([0], ax), r + 1, ax), a, np.repeat(a.take([-1], ax), r, ax)], ax).cumsum(ax); n = a.shape[ax]; a = (p.take(range(2 * r + 1, n + 2 * r + 1), ax) - p.take(range(0, n), ax)) / (2 * r + 1)
    return a.astype(np.float32)
def solid(k):   # componente do centro, com os furos preenchidos
    h, w = k.shape; I = Image.fromarray((k * 255).astype(np.uint8)); ImageDraw.floodfill(I, (w // 2, h // 2), 128); c = Image.fromarray(((np.asarray(I) == 128) * 255).astype(np.uint8)); J = Image.new('L', (w + 2, h + 2)); J.paste(c, (1, 1)); ImageDraw.floodfill(J, (0, 0), 77); return (np.asarray(J)[1:-1, 1:-1] != 77).astype(np.float32)
def inpaint(C, M, n=900):   # difusao a partir das bordas
    m = M.astype(bool); C = C.copy(); C[m] = gb(np.where(m[..., None], C[~m].mean(0), C).astype(np.float32), 40)[m]
    for _ in range(n): a = (np.roll(C, 1, 0) + np.roll(C, -1, 0) + np.roll(C, 1, 1) + np.roll(C, -1, 1)) / 4; C[m] = a[m]
    return C
OUT = 'converted/ui2'; V = 'Gravando 2026-12-22 084051.mp4'; T = 'build/ref/ui_agent'; os.makedirs(T, exist_ok=True)
def tex(n, im):
    im = im.convert('RGBA'); open(f'{OUT}/{n}.tex', 'wb').write(b'GCT1' + struct.pack('<HHI', im.width, im.height, 0) + im.tobytes())
def dds(n):
    for s in ('@br', '@us', '', '@kr'):
        if depot.exists(n + s + '.dds') and (d := depot.get(n + s + '.dds')): return Image.open(io.BytesIO(d)).convert('RGBA')
def fr(t):
    p = f'{T}/v_{t}.png'
    if not os.path.exists(p): subprocess.run(['ffmpeg', '-v', 'error', '-y', '-ss', str(t), '-i', V, '-frames:v', '1', p])
    return np.asarray(Image.open(p).convert('RGB')).astype(np.float32)
def med(ts): return np.median(np.stack([fr(t) for t in ts]), 0)
def im(a): return Image.fromarray(np.clip(a, 0, 255).astype(np.uint8))
# ---- sala: 2 x 4 quadros de 256x128 por atlas; o titulo impresso identifica a dungeon (lido da folha)
N = """Floresta do Desafio|Torre Sombria|Arredores do Muro de Serdin|Praia Carry|Templo Oak|Calabouço dos Gorgos|Floresta Élfica|Vale do Juramento
Pântano Esquecido|Cemitério dos Mortos|Cidade Abandonada|Castelo de Gaicoz|Mar de Patusei|Castelo de Kamiki|Templo do Fogo|Ponte Infernal
Castelo de Cazeaje|Kastulle 1|Kastulle 2|Fim de Vermécia|Chegada em Xênia|Vale da Penumbra|Templo da Luz|Floresta Antiga
Ruínas de Prata|Lago do Crepúsculo|Desfiladeiro Incandescente|Pântano do Leviatã|Território do Verme Dragão|Fortaleza do Victor|Altar da Harmonia|Ilha Selvagem
Altar de Destruição|Floresta da Vida|Templo da Sintonia|Campo dos Goblins|Passagem Subterrânea|Vila Kungji|Deserto das Miragens|O Túnel dos Anões
Base dos Anões|Mjölnir|Altar da Ruína|Fornalha Infernal|Ruinas de um Reino Antigo|Torre das Ilusões|Expresso de Hades 301|-
Fronteira de Karuel|Karuel|Vilarejo Assombrado|Covil de Berkas|-|Circo dos Pesadelos|Vila dos Bandidos do Deserto|Desfiladeiro de Rá
O Eclipse|Pirâmide de Seth|Império de Astaroth|Império Maluco de Astaroth|-|Jardim Amaldiçoado|Porão Imundo|Corredor Fantasma
Ateliê do Traidor|Biblioteca Obscura|Teia de Arachne|Habitat dos Golens|Túmulo do Golem Antigo|Floresta Sombria|Território de Caça dos Lagartos|Terra do Desespero
Fronteira de um Novo Mundo|-|Torre da Extinção|Terra do Julgamento|Calabouço do Rei Gosma|-|-|-""".split('\n')
key = lambda s: re.sub('[^a-z0-9]', '', unicodedata.normalize('NFKD', s).encode('ascii', 'ignore').decode().lower())
at = {key(n): (i, k) for i, l in enumerate(N) for k, n in enumerate(l.split('|')) if n != '-'}; miss = []; nr = 0
for l in open('converted/stages/dungnames.txt', encoding='utf-8'):
    q = l.split()
    if len(q) < 5: continue
    p = at.get(key(q[4]))
    if not p: miss.append(q[4]); continue
    a = dds('room_dungeon_boss_image_%d' % p[0]); x, y = 256 * (p[1] // 4), 128 * (p[1] % 4); tex('room_' + q[0], a.crop((x, y, x + 256, y + 128))); nr += 1
print('salas', nr, 'sem arte:', miss)
for n in ('ninventory_slot', 'skilltree_renew'): tex('a_' + n, dds(n))
for d in ('converted/ui', 'build/game/ui'): shutil.copy('game_data/Fonts/Roboto-Bold.ttf', d + '/font2.ttf'); shutil.copy('game_data/Fonts/NotoSans@br.ttf', d + '/font.ttf')
# ---- icone cinza (base_img) de cada icone de dungeon (active_img)
s = open('extracted/ui_stg/ui_worldmap_container.stg', 'rb').read().decode('cp949', 'replace'); G = set()
def rect(b):
    m = re.search(r'def_tex_idx = UI_TEXTURE_(\w+),\s*def_tu1 = ([\d.]+),\s*def_tv1 = ([\d.]+),\s*def_tu2 = ([\d.]+),\s*def_tv2 = ([\d.]+)', b)
    if m: u, v, u2, v2 = [float(x) for x in m.groups()[1:]]; return m.group(1).lower(), u, v, u2 - u, v2 - v
for b in re.split(r'name = "map_icon\d+"', s)[1:]:
    p = {k: rect(b[b.index('"%s"' % k):][:900]) for k in ('base_img', 'active_img') if '"%s"' % k in b}
    if p.get('base_img') and p.get('active_img'): G.add('%s %g %g %s %g %g %g %g' % (p['active_img'][:3] + p['base_img']))
open(OUT + '/dgray.txt', 'w', newline='\n').write('\n'.join(sorted(G)) + '\n'); print('cinzas', len(G))
# ---- grau dos itens (cor do quadro): 2a coluna do ItemTable.lua
ids = set(int(m) for p in ('items/items.txt', 'items/potions.txt', 'coordi/cash_items.txt', 'coordi/coordi.txt', 'sysitems/items.txt', 'pets/pets.txt') if os.path.exists('converted/' + p) for m in re.findall(r'^\w+ (\d+) ', open('converted/' + p, encoding='utf-8', errors='replace').read(), re.M))
GR = [(int(a), int(b)) for a, b in re.findall(r'^\s*\{\s*(\d+),\s*(-?\d+),', open('extracted/script/ItemTable.lua', encoding='latin-1').read(), re.M)]
GT = {int(n): max((float(p), g) for g, p in re.findall(r'(NORMAL|RARE|EPIC|LEGEND),\s*([\d.]+)', b))[1] for n, b in re.findall(r'GradeNum\s*=\s*(\d+).*?GradeInfo\s*=\s*\{(.*?)\n\t\t\}', open('extracted/script/ItemGradeTable.lua', encoding='latin-1').read(), re.S)}
GC = {'RARE': 1, 'EPIC': 2, 'LEGEND': 3}   # grau mais provavel de cada tabela; 0 comum (cinza) fica de fora
open(OUT + '/grades.txt', 'w', newline='\n').write(''.join('%d %d\n' % (a, GC[GT[b]]) for a, b in GR if a in ids and GT.get(b) in GC)); print('graus', len(ids), len(GT))
# ---- barra inferior: 13 icones brancos (alfa = brilho; mediana tira neve e cursor; ponto vermelho removido)
VID = os.path.exists(V) or os.path.isdir(T) and any(f.startswith('v_') for f in os.listdir(T))
if not VID: print('sem o video do autor: icones da barra, circulos do topo, brasao e fundo dos talentos ficam de fora')
if VID:
    b = med([160, 170, 180, 200, 216, 224, 232]); X = [914, 970, 1024, 1079, 1134, 1190, 1245, 1299, 1354, 1410, 1463, 1520, 1574]; st = Image.new('RGBA', (13 * 48, 48))
    for i, x in enumerate(X):
        c = b[850:898, x - 24:x + 24]; mn = c.min(2); a = np.clip((mn - 95) / 120, 0, 1); a[(c[..., 0] - c[..., 1]) > 45] = 0
        o = np.dstack([np.full((48, 48, 3), 255.0), a * 255]).astype(np.uint8); st.paste(Image.fromarray(o, 'RGBA'), (48 * i, 0))
    tex('barra', st.resize((13 * 22, 22), Image.LANCZOS))
    # ---- circulos do topo (presenca, relogio, bau), brasao, Passe Chaser
    def disc(n, a, cx, cy, r):
        c = im(a[cy - r:cy + r, cx - r:cx + r]).convert('RGBA'); yy, xx = np.mgrid[0:2 * r, 0:2 * r] + 0.5; d = r - np.hypot(xx - r, yy - r); c.putalpha(Image.fromarray((np.clip(d, 0, 1) * 255).astype(np.uint8))); tex(n, c)
    m = med([27, 27.5, 28, 28.5, 456, 466, 468]);
    for n, x in (('top_lanterna', 484), ('top_presenca', 936), ('top_relogio', 848), ('top_bau', 1120)): disc(n, m, x, 43, 28)
    w = med([467.6, 467.8, 468, 468.2, 468.4]); P = [(367, 541), (542, 655), (814, 696), (1007, 536), (606, 274), (1172, 413), (1106, 235), (782, 481)]
    def near(x, y):   # alinha cada copia ao primeiro brasao
        R0 = w[P[0][1] - 24:P[0][1] + 24, P[0][0] - 24:P[0][0] + 24]; bx = min(((np.abs(w[y + j - 24:y + j + 24, x + i - 24:x + i + 24] - R0).mean(), i, j) for i in range(-9, 10) for j in range(-9, 10))); return w[y + bx[2] - 38:y + bx[2] + 38, x + bx[1] - 38:x + bx[1] + 38]
    S = np.stack([near(x, y) for x, y in P]); md = np.median(S, 0); dv = np.median(np.abs(S - md).max(3), 0)
    o = gb(dv, 1) >= 24; out = np.zeros_like(o); out[0], out[-1], out[:, 0], out[:, -1] = True, True, True, True   # fora = alcancavel da borda pelo mapa (que varia de copia para copia)
    for _ in range(80): n2 = out.copy(); n2[1:] |= out[:-1]; n2[:-1] |= out[1:]; n2[:, 1:] |= out[:, :-1]; n2[:, :-1] |= out[:, 1:]; out = out | (n2 & o)
    tex('brasao', Image.fromarray(np.dstack([md, np.clip(gb((~out).astype(float), 1) * 1.6 - 0.3, 0, 1) * 255]).astype(np.uint8), 'RGBA'))
    g = np.median(np.stack([m[660:750, 1490:1580], med([468, 468.2])[660:750, 1490:1580]]), 0); q = m[660:750, 1490:1580]; w2 = w[660:750, 1490:1580]; df = np.abs(q - w2).max(2); a = np.clip((60 - df) / 30, 0, 1); yy, xx = np.mgrid[0:90, 0:90]; core = np.abs(xx - 45) + np.abs(yy - 50) < 26; a[core] = 1; q = q.copy(); q[core] = (24, 18, 34)
    tex('passe', Image.fromarray(np.dstack([q, a * 255]).astype(np.uint8), 'RGBA'))
    # ---- fundo da arvore de talentos: frame ATIVA com os nos trocados pelo frame NUCLEO, resto por inpaint; moldura de 6 espacos e aneis vazios
    A = med([29.7, 29.8, 29.9, 30.0, 30.1]); B = med([30.6, 30.8, 31, 31.2, 31.5]); M = np.zeros(A.shape[:2], np.uint8)
    AX = [158, 214, 270, 326, 383, 439, 565, 621, 677]; nodes = [(300, 1177 - 968), (621, 1177 - 968)] + [(x, y - 968) for x in AX for y in (1240, 1322)]
    for x, y in nodes: cx, cy = int(x * 1602 / 854), int(y * 898 / 480); M[cy - 46:cy + 66, cx - 48:cx + 48] = 1
    for x in AX: cx = int(x * 1602 / 854); M[500:680, cx - 14:cx + 14] = 1
    for x0, x1 in ((158, 439), (565, 677)): M[495:525, int(x0 * 1.876):int(x1 * 1.876)] = 1
    M[450:470, 480:1300] = 1; M[648:668, 330:1240] = 1; M[300:470, 0:5] = 1; M[335:352, 540:580] = 1
    C = A.copy(); blur = gb(B, 18); ok = (np.abs(B - blur).max(2) < 14) & (np.mgrid[0:898, 0:1602][1] < 1000); C[(M == 1) & ok] = B[(M == 1) & ok]; R = ((M == 1) & ~ok).astype(np.uint8)
    C = np.clip(inpaint(C, gb(R.astype(np.float32), 2) > 0.01), 0, 255).astype(np.uint8)
    Image.fromarray(C).save(T + '/tal_bg.png'); tex('tal_fundo', Image.fromarray(C[300:848]).resize((640, 330), Image.LANCZOS)); tex('tal_topo', Image.fromarray(C[80:300]).resize((640, 118), Image.LANCZOS))
    def ring(n, cx, cy, mx, r=45, ri=31, fill=(33, 40, 56)):   # anel vazio: quadrante superior esquerdo do no, espelhado; mx = angulo maximo sem enfeite
        yy, xx = np.mgrid[0:2 * r, 0:2 * r] + 0.5; dx, dy = np.abs(xx - r), np.abs(yy - r); d = np.hypot(dx, dy); an = np.minimum(np.degrees(np.arctan2(dy, dx)), mx)
        sx = np.clip(np.round(cx - d * np.cos(np.radians(an))).astype(int), 0, 1601); sy = np.clip(np.round(cy - d * np.sin(np.radians(an))).astype(int), 0, 897); c = A[sy, sx]; bg = A[cy - 60, cx - 60]
        k = np.clip(ri + 0.5 - d, 0, 1)[..., None]; c = c * (1 - k) + np.array(fill) * k; al = np.clip(r - 1 - d, 0, 1) * np.clip((np.abs(c - bg).max(2) - 8) / 30, 0, 1); al[d < 40] = 1; tex(n, Image.fromarray(np.dstack([c, al * 255]).astype(np.uint8), 'RGBA'))
    ring('no_roxo', 296, 506, 68); ring('no_azul', 561, 388, 90); ring('no_rosa', 1213, 173, 45); ring('no_passiva', 1026, 173, 90, fill=(70, 82, 128))
    tex('tal_slots', im(A[88:240, 26:602]).resize((288, 76), Image.LANCZOS))
if '--copiar' in sys.argv:
    for f in os.listdir(OUT):
        if f.endswith(('.tex', '.txt')): shutil.copy2(f'{OUT}/{f}', f'build/game/ui2/{f}')
if VID: im(b).save(T + '/barmed.png')
def show(ns, o):
    C2 = Image.new('RGB', (900, 420), (120, 60, 120)); x = y = 0
    for n in ns:
        d = open(f'{OUT}/{n}.tex', 'rb').read(); w_, h_ = struct.unpack('<HH', d[4:8]); t = Image.frombytes('RGBA', (w_, h_), d[12:])
        if x + w_ > 900: x = 0; y += 130
        C2.paste(t, (x, y), t); x += w_ + 6
    C2.save(T + '/' + o)
if VID: show(['barra', 'top_lanterna', 'top_presenca', 'top_relogio', 'top_bau', 'brasao', 'passe', 'no_roxo', 'no_azul', 'no_rosa', 'no_passiva', 'tal_slots', 'room_7', 'room_13'], 'art3.png')
# ---- estradas dos mapas de continente: todos os trechos map_pathNN visiveis (screens_rt.txt so tinha o primeiro) -> roads.txt
RT = open('converted/ui/screens_rt.txt', encoding='utf-8').read(); D0 = {}
for b in RT.split('\nS ')[1:]:
    m = re.search(r'^P d00 (\S+) (\S+) ', b, re.M)
    if m: D0[b.split('\n')[0]] = (float(m[1]), float(m[2]))
SC = dict(serdin='serdin', kanavan='kanavan', silverland='silverland', ellia='ellia', xenia='xenia', atum='alcubra', archimedia='archimedia', frosland='frost', trivia='trivia'); done = set(); R = []; grp = []
f1 = lambda k, b: float((re.search(r'\b%s = (-?[\d.]+)' % k, b) or [0, 0])[1])
for b in re.split(r'(?=name = "map_(?:path|icon)\d\d")', s)[1:]:
    q = re.match(r'name = "map_(path|icon)(\d\d)"', b); h, _, c = b.partition('name = "%s"' % ('spot' if q[1] == 'path' else 'base_img')); X, Y = f1('window_x', h), f1('window_y', h); x, y = X + f1('window_x', c), Y + f1('window_y', c)
    if q[1] == 'path': grp.append((re.search(r'UI_TEXTURE_(\w+)', c)[1].lower(), f1('def_tu1', c), f1('def_tv1', c), f1('def_tu2', c), f1('def_tv2', c), x, y, f1('width', c), f1('height', c), 'visible = 0' in h)); continue
    if q[2] == '00' and grp:
        n = next((SC[g[0][5:]] for g in grp if g[0][5:] in SC), None); d = D0.get('mapa_%s' % n)
        if d and n not in done:
            done.add(n)
            for g in grp:
                if abs(g[3] - g[1] - g[7]) < 2 and abs(g[4] - g[2] - g[8]) < 2: R.append('mapa_%s %s %g %g %g %g %g %g %d' % (n, g[0], g[1], g[2], g[7], g[8], g[5] + d[0] - x, g[6] + d[1] - y, not g[9]))
    grp = []
open(OUT + '/roads.txt', 'w', newline='\n').write('\n'.join(R) + '\n'); print('\n'.join(R))
if '--copiar' in sys.argv: shutil.copy2(OUT + '/roads.txt', 'build/game/ui2/roads.txt')

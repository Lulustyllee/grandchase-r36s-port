#!/usr/bin/env python3
"""Arte grande das telas novas (engine/modern_ui.h) -> converted/ui2/*.tex (GCT1 RGBA8888).
card<id>: carta inteira do depot; title<id>, pet<petid>, emo<itemid>: icones do depot; hero<c>_<j>: retratos de tools/hero_portraits.py (video);
tile_<nome>: botoes do Menu recortados do video do usuario (a build de 2022 nao tem essa arte)."""
import os, re, struct, sys, io
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import depot
import numpy as np
from PIL import Image
OUT = 'converted/ui2'; os.makedirs(OUT, exist_ok=True)
def tex(n, im):
    im = im.convert('RGBA')
    with open(f'{OUT}/{n}.tex', 'wb') as f: f.write(b'GCT1' + struct.pack('<HHI', im.width, im.height, 0) + im.tobytes())
def dds(i):
    for s in ('@br', '@us', '', '@kr'):
        n = 'sbta%03d%s.dds' % (i, s)
        if depot.exists(n):
            try: return Image.open(io.BytesIO(depot.get(n))).convert('RGBA')
            except Exception as e: print(n, e)
def ids(path, pre): return [int(l.split()[1]) for l in open(path, encoding='utf-8') if l.startswith(pre)]
n = [0] * 5
for i in ids('converted/cards/cards.txt', 'card '):
    im = dds(i // 10)
    if im is None: continue
    if im.width == 512: im = im.crop((84, 12, 428, 500))
    else: b = im.getbbox(); im = im.crop(b) if b else im
    tex('card%d' % i, im.resize((132, 187), Image.LANCZOS)); n[0] += 1
for i in ids('converted/titles/titles.txt', 'title '):
    im = dds(i // 10)
    if im is not None: tex('title%d' % i, im.resize((96, 96), Image.LANCZOS)); n[1] += 1
for l in open('converted/pets/pets.txt', encoding='utf-8'):
    m = re.match(r'pet (\d+) .*item=(\d+)', l)
    im = dds(int(m.group(2)) // 10) if m else None
    if im is not None: tex('pet%s' % m.group(1), im); n[2] += 1
emo = open('extracted/script/EmoticonList.stg', 'rb').read().decode('cp949', 'replace'); L = []
for m in re.finditer(r'Name = "([^"]+)",\s*Texture = "([^"]+)",\s*ItemID = (-?\d+)(.*?)FrameSequence\s*=\s*\{(.*?)\n\t\t\}', emo, re.S):
    if not depot.exists(m.group(2).lower()): continue
    try: im = Image.open(io.BytesIO(depot.get(m.group(2).lower()))).convert('RGBA')
    except Exception as e: print(m.group(2), e); continue
    k = os.path.splitext(m.group(2))[0]; tex('emo' + k, im if im.width <= 256 else im.resize((256, 256), Image.LANCZOS))
    fr = re.findall(r'\{\s*(\d+)\s*,\s*(\d+)', m.group(5)); L.append('emote %s %s item=%s frames=%s' % (k, m.group(1), m.group(3), ','.join(a + ':' + b for a, b in fr))); n[3] += 1
open(OUT + '/emotes.txt', 'w', encoding='utf-8', newline='\n').write('\n'.join(L) + '\n')
if os.path.exists(OUT + '/heroraw.png'):   # retratos por classe: hero_portraits.py, do video do autor
    raw = np.asarray(Image.open(OUT + '/heroraw.png').convert('RGB')).astype(np.float32); rows = [0, 1, 2, 4, 5, 6, 7, 8, 9, 10]
    for c in range(20):
        for j in range(4):
            y = (12 if c == 19 else rows[c // 2]) * 157; x = (0 if c == 19 else c % 2) * 318 + round(j * 79.6) + 1; p = raw[y + 1:y + 156, x:x + 76]
            if p.std() < 26 and np.abs(np.diff(p, axis=1)).mean() < 1.5: continue       # classe inexistente: so o fundo
            q = np.percentile(p.max(2), 97)
            if q < 175: p = np.clip(p * (238 / q), 0, 255)                                # classe bloqueada na conta: desfaz o escurecimento
            tex('hero%d_%d' % (c, j), Image.fromarray(p.astype(np.uint8))); n[4] += 1
T = ['armazem', 'missao', 'correio', 'evento', 'comprados', 'recompensa', 'mensagem', 'herois', 'guilda', 'plaza', 'atendimento', 'cupons', 'personagem', 'servidor', 'twitch', 'discord', 'expressao', 'predefinicao', 'planejador', 'atalhos', 'opcao', 'fechar']
if os.path.exists('build/ref/m_569.png'):   # icones do menu, do video do autor
    m = Image.open('build/ref/m_569.png').convert('RGB').crop((420, 170, 1170, 730))
    for k, t in enumerate(T):
        x, y = 43 + 113.7 * (k % 6), 80 + 113.7 * (k // 6); tex('tile_' + t, m.crop((round(x), round(y), round(x) + 108, round(y) + 108)))
print('cartas %d titulos %d pets %d emotes %d retratos %d' % tuple(n))
# icones redondos de Missao Especial / Missao de Evento (video)
from PIL import ImageDraw
def rnd(n, src, cx, cy, r=56):
    im = src.crop((cx - r, cy - r, cx + r, cy + r)).convert('RGBA'); a = Image.new('L', (r * 8, r * 8), 0); ImageDraw.Draw(a).ellipse((4, 4, r * 8 - 4, r * 8 - 4), fill=255)
    im.putalpha(a.resize(im.size, Image.LANCZOS)); tex('dun_' + n, im)
if os.path.isdir('build/ref/menu_v2'):   # icones das missoes, do video do autor
    E = Image.open('build/ref/menu_v2/v_433.png').convert('RGB').crop((500, 70, 1110, 850)); X = [93, 231, 371, 510]
    for k, n in enumerate(['hero_hellsfurnace_00', 'hero_00', 'rh_supermonster_00', 'berkaslair_00', 'towerofextinction_00', 'landofjudgment_00']): rnd(n, E, X[k % 4], 188 + 117 * (k // 4))
    E = Image.open('build/ref/menu_v2/v_428.5.png').convert('RGB').crop((480, 180, 1120, 680)); X = [113, 252, 391, 530]
    for i, ns in {0: ['event_carnival_1_00', 'event_hero_00'], 1: ['event_ghosttrain_1_h_00'], 3: ['event_nightermarket_00'], 4: ['angryboss_00'], 6: ['landofgoldenslimeking_00'], 9: ['event_slippedlandofcownat_00']}.items():
        for n in ns: rnd(n, E, X[i % 4], [170, 298, 425][i // 4])
    E = Image.open('build/ref/menu_v2/v_265.png').convert('RGB'); s = 1602 / 1000
    rnd('especial', E, round(908 * s), round(78 * s), 36); rnd('loja', E, round(963 * s), round(78 * s), 36)

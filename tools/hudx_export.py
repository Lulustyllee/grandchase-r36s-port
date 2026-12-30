#!/usr/bin/env python3
"""Numeros de dano (damage_num_particle.KTP), seta do portal (PotalArrow) -> converted/hudx/*.tex. Sombra e triangulo sao gerados.
Pre-req: extracted/dmgnum e extracted/hudx (kom_extract)."""
import io, os, struct, math, sys
from PIL import Image, ImageDraw
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); O = R + '/converted/hudx'; os.makedirs(O, exist_ok=True)
def save(im, n):
    b = im.convert('RGBA').tobytes(); open(O + '/' + n + '.tex', 'wb').write(b'GCT1' + struct.pack('<HHI', im.width, im.height, 0) + b)
D = Image.new('RGBA', (640, 320))
for r, n in enumerate(['Normal_0%d', 'Critical_%d', 'Back_%d', 'Aerial_%d', 'R_0%d']):
    for i in range(10): D.paste(Image.open(R + '/extracted/dmgnum/D_Text_' + n % i + '.dds').convert('RGBA').resize((64, 64), Image.BILINEAR), (64 * i, 64 * r))
save(D, 'dmgnum')
G = Image.new('RGBA', (192, 64))
for i in range(3): G.paste(Image.open(R + '/extracted/hudx/PotalArrow%d.dds' % i).convert('RGBA').resize((64, 64)), (64 * i, 0))
save(G, 'gate')
S = Image.new('RGBA', (64, 32)); px = S.load()
for y in range(32):
    for x in range(64):
        d = math.hypot((x - 31.5) / 32, (y - 15.5) / 16); px[x, y] = (0, 0, 0, int(140 * max(0, min(1, (1 - d) * 2.5))))
save(S, 'shadow')
M = Image.new('RGBA', (128, 128)); ImageDraw.Draw(M).polygon([(8, 20), (120, 20), (64, 116)], fill=(235, 20, 20, 255), outline=(90, 0, 0, 255)); save(M.resize((32, 32), Image.LANCZOS), 'mark')
sys.path.insert(0, R + '/tools'); import depot
save(Image.open(io.BytesIO(depot.get('ui_game_over.dds'))).convert('RGBA').crop((0, 106, 256, 152)), 'gameover')

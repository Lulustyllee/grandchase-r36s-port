"""hud_fix.py: acerta converted/ui/hud.txt pelo video de referencia (idempotente; rode depois de ui_export.py) e copia para build/game/ui.
- teclas dos atalhos alinhadas as caixas (o .stg soma o y do pai duas vezes); sem a caixa de chat solta, sem 'type' e sem 'proibido curar' (estados que o video nao mostra)
- [EST] barra SA sempre cheia, como no video (a engine nao gasta SA) e barra de EXP ciano sobre azul-escuro: cores medidas no video"""
import os, re, struct, shutil
from PIL import Image, ImageDraw
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'); U = os.path.join(R, 'converted', 'ui'); G = os.path.join(R, 'build', 'game', 'ui')
def tex(n, im): open(os.path.join(U, n), 'wb').write(b'GCT1' + struct.pack('<HHII', im.width, im.height, 0, im.width * im.height * 4) + im.convert('RGBA').tobytes())
SA = [(48, 150, 150), (88, 236, 232), (68, 237, 233), (56, 232, 226), (44, 231, 223), (41, 228, 220), (26, 232, 226), (26, 232, 226), (29, 229, 228), (29, 229, 228), (48, 173, 170)]
im = Image.new('RGBA', (256, 64)); 
for y, c in enumerate(SA):
    for x in range(int(188 - y * 0.72)): im.putpixel((x, y), c + (255,))
EXP = [(26, 150, 170), (102, 209, 235), (70, 225, 248), (76, 220, 255), (78, 225, 253), (91, 215, 235), (26, 150, 170)]
PAN = [(19, 30, 59), (40, 51, 80), (47, 52, 78), (41, 52, 81), (42, 53, 80), (47, 53, 85), (32, 38, 70)]
for y in range(7):
    for x in range(40): im.putpixel((x, 20 + y), PAN[y] + (255,)); im.putpixel((x, 30 + y), EXP[y] + (255,))
tex('hud_fix.tex', im)
P = os.path.join(U, 'hud.txt'); L = open(P, encoding='utf-8').read().split('\n'); o = []; scr = ''; M = 'game_overlay_ui.headup_display.'
for l in L:
    if l.startswith('screen '): scr = l.split()[1]
    if 'headup_display_sa_gauge' in l: continue
    f = l.split(' ')
    if scr == 'dungeon_hud_base_elesis' and f[0] == 'elem':
        i = f[1]
        if i.endswith('itemSlotContainer.key'): f[8] = '125'
        elif i.endswith('emoticonSlotContainer.key'): f[8] = '304'
        elif '.headup_display_chat_bar.' in i or i.endswith('.skill_type0') or i.endswith('.headup_display_hp_stop'): f[12] = '0'
        elif '.exp_panel.exp_panel_' in i: f[2] = 'hud_fix.tex'; f[3] = '4'; f[4] = '20'
        elif '.exp_gauge.exp_gauge_' in i:
            f[2] = 'hud_fix.tex'; f[3] = '4'; f[4] = '30'; f[7] = {'left': '110', 'body': '120', 'right': '1038'}[i.rsplit('_', 1)[1]]; f[8] = '755'
            if i.endswith('body'): f[9] = '894'
        l = ' '.join(f)
    o.append(l)
    if scr == 'dungeon_hud_base_elesis' and 'headup_mp_full' in l: o.append('elem ' + M + 'my_head.headup_display_sa_gauge hud_fix.tex 0 0 188 11 183 87 186 11 lt 1')
open(P, 'w', encoding='utf-8', newline='\n').write('\n'.join(o))
for n in ('hud.txt', 'hud_fix.tex'): shutil.copy(os.path.join(U, n), os.path.join(G, n))
print('ok')

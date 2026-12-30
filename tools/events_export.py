#!/usr/bin/env python3
"""Eventos oficiais (Natal da Misty, Tabuleiro GC, Esfinge, Quebra-Cabeca, Meias, Floresta GC, Cartao Premiado, Tornado, album) -> converted/events/.
Tudo sai da copia do usuario: layouts extracted/ui_stg, texturas, sons, textos str@br, DramaPhotoInfo.lua.
Uso: python -B tools/events_export.py
events.txt: N <tela> <caminho> <atlas|-> x y w h vis [d|h|a|s u v w h]... | T <id> <texto> | S <nome> <wav> | I <id> u v w h <nome> (atlas icones)
            H <evento> u v w h (atlas icones: cartaz) | Q <certa>|<erradas;>|<pergunta> | A <n> <nome> (foto<n>.tex) | K <nome> <valor>"""
import io, json, os, re, shutil, struct, sys
R = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')); sys.path.insert(0, os.path.join(R, 'tools'))
import numpy as np
from PIL import Image
import _uilib as U, _br, depot, kom_extract, subprocess, tempfile
O = os.path.join(R, 'converted', 'events'); os.makedirs(O, exist_ok=True); out = []; miss = []
STR = {k: (v.get('transResult') if isinstance(v, dict) else v) for k, v in json.load(open(os.path.join(R, 'extracted/strjson/.str@br.json'), encoding='utf-8-sig')).items()}
clean = lambda s: re.sub(r'#c[0-9a-fA-F]{6}|#cx', '', s).replace('\r', '').replace('\n', '\\n').strip()
def dds(b):
    if struct.unpack_from('<I', b, 80)[0] & 4: return Image.open(io.BytesIO(b)).convert('RGBA')
    h, w = struct.unpack_from('<II', b, 12); return Image.frombuffer('RGBA', (w, h), b[128:128 + w * h * 4], 'raw', 'BGRA') if struct.unpack_from('<I', b, 88)[0] == 32 else Image.open(io.BytesIO(b)).convert('RGBA')
def save(im, n, half=False):
    a = np.asarray(im.convert('RGBA'))
    if half: q = (a.astype('<u2') + 8) * 15 // 255; q = np.minimum(q, 15); d = (q[..., 0] << 12 | q[..., 1] << 8 | q[..., 2] << 4 | q[..., 3]).astype('<u2').tobytes()
    else: d = a.tobytes()
    open(os.path.join(O, n + '.tex'), 'wb').write(b'GCT1' + struct.pack('<HHI', im.width, im.height, int(half)) + d)
def pack(ims, name):   # {chave: imagem} -> {chave: (atlas, x, y)}; borda repetida de 1 px para o filtro
    pos = {}; pages = []; cur = [0, 0, 0]
    pages.append(Image.new('RGBA', (1024, 1024)))
    for k, im in sorted(ims.items(), key=lambda q: -q[1].height):
        w, h = im.width + 2, im.height + 2
        if cur[0] + w > 1024: cur = [0, cur[1] + cur[2], 0]
        if cur[1] + h > 1024: pages.append(Image.new('RGBA', (1024, 1024))); cur = [0, 0, 0]
        e = Image.fromarray(np.pad(np.asarray(im), ((1, 1), (1, 1), (0, 0)), 'edge')); pages[-1].paste(e, (cur[0], cur[1])); pos[k] = (f'{name}{len(pages) - 1}', cur[0] + 1, cur[1] + 1); cur[0] += w; cur[2] = max(cur[2], h)
    for i, p in enumerate(pages): save(p.crop((0, 0, 1024, min(1024, (p.getbbox() or (0, 0, 0, 1))[3] + 1))), f'{name}{i}')
    return pos
TX = {}
def tex(k):
    if k not in TX:
        f = 'ui_game36@us.dds' if k.endswith('@us') else U.resolve(k); TX[k] = U.load_dds(f) if f else None
        if not f: miss.append(k)
    return TX[k]
def tree(t):
    t = re.sub(r'--[^\n]*', '', re.sub(r'--\[\[.*?\]\]', '', t, flags=re.S)); st = [{'k': []}]
    for m in re.finditer(r'\{|\}|(\w+)\s*=\s*(?:"([^"]*)"|(-?[\w.]+))', t):
        if m[0] == '{': st.append({'k': []})
        elif m[0] == '}':
            if len(st) > 1: n = st.pop(); st[-1]['k'].append(n)
        elif m[1]: st[-1].setdefault(m[1], m[2] if m[2] is not None else m[3])
    return st[0]
num = lambda n, k, d=0.0: float(n[k]) if k in n and re.match(r'-?[\d.]+$', n[k]) else d
def fix_socks(n, path):   # o recorte do layout nao bate com a arte @br (nem @us): acha a figura certa no mesmo atlas; as meias penduradas usavam ui_event05, que hoje guarda bandeiras de outro evento
    def uv(k, a, b, w, h):
        for q in ('hov', 'act', 'sel'): n.pop(q + '_tu1', None)
        n.update(def_tex_idx=k, def_tu1=str(a), def_tv1=str(b), def_tu2=str(a + w), def_tv2=str(b + h))
    for c, x, g in (('red', 100, 6), ('blue', 174, 39), ('yellow', 250, 72)):
        if path.endswith('static_img_socks_' + c) or path.endswith('toggle_hangup_socks_' + c): uv('ui_game36', x, 414, 62, 80); n['width'], n['height'] = '62', '80'
        if path.endswith('toggle_hangup_socks_blue'): n['window_x'] = str(num(n, 'window_x') + 48)   # a meia e mais estreita que a bandeira: encosta na arvore
        if 'guage_socks_' + c in path and 'def_tu1' in n: n['def_tex_idx'] = 'ui_game36@us'   # so a arte @us tem as tres cores
    if path.endswith('Dlg/title'): uv('ui_game36', 22, 1, 246, 126); n['window_x'] = str(num(n, 'window_x') - 32); n['window_y'] = str(num(n, 'window_y') - 12); n['width'], n['height'] = '246', '126'
def screen(scr, stg, skip):
    L = []; ims = {}
    def walk(n, path, x, y):
        if 'name' in n:
            x += num(n, 'window_x', num(n, 'create_x')); y += num(n, 'window_y', num(n, 'create_y')); path = (path + '/' if path else '') + n['name'].strip().replace(' ', '_')
            if skip and re.search(skip, path): return
            uv = []; base = None
            if scr == 'socks': fix_socks(n, path)
            for c, pre in (('d', 'def'), ('h', 'hov'), ('a', 'act'), ('s', 'sel')):
                if pre + '_tu1' not in n: continue
                k = n.get(pre + '_tex_idx', n.get('def_tex_idx', '')).replace('UI_TEXTURE_', '').lower(); a, b, e, f = (int(num(n, f'{pre}_{q}')) for q in ('tu1', 'tv1', 'tu2', 'tv2'))
                if c == 'd': base = k
                if not k or k != base or e <= a or f <= b or not tex(k): continue
                if scr == 'sphinx' and path.endswith('dlg/title'): a -= 12; x -= 12; n['width'] = str(num(n, 'width') + 12)   # o recorte do layout corta o D do titulo em portugues
                q = (k, a, b, e, f); ims.setdefault(q, tex(k).crop((a, b, e, f))); uv.append((c, q))
            L.append((path, x, y, num(n, 'width'), num(n, 'height'), n.get('visible', '1'), uv))
        for c in n['k']: walk(c, path, x, y)
    walk(tree(open(os.path.join(R, 'extracted/ui_stg', stg), 'rb').read().decode('cp949', 'replace')), '', 0, 0)
    P = pack(ims, scr)
    for p, x, y, w, h, v, uv in L:
        at = P[uv[0][1]][0] if uv else '-'; s = ''.join(f' {c} {P[q][1]} {P[q][2]} {q[3] - q[1]} {q[4] - q[2]} {P[q][0]}' for c, q in uv)
        out.append(f'N {scr} {p} {at} {x:g} {y:g} {w:g} {h:g} {v}{s}')
for a in (('ritas', 'ui_RitasChristmas.stg', r'rank_list|scroll|main_back|progressbar_rect/'), ('dice', 'ui_halloween_board.stg', r'/(player[12]|number1$)'), ('sphinx', 'ui_event_sphinx_dlg.stg', r'/scroll|item_box'),
          ('puzzle', 'ui_puzzle.stg', ''), ('socks', 'ui_socks_tree_dlg.stg', r'back_frame0[1-6]|back_static_info|multipl|back_static_percent'), ('tree', 'ui_event_plant_tree.stg', r'reward_list_view'),
          ('lottery', 'ui_lottery.stg', r'char_select|title_question|/yes|title_rej'), ('tornado', 'ui_event_rickoon_tornado.stg', r'character_|btn_char|char_right')): screen(*a)
# ---- textos oficiais
for r in ('4970', '4987', '8213-8215', '8251', '8453-8477', '8616', '8655-8658', '8702-8713', '8788-8795', '5739-5740', '5970-5973', '10772-10775', '11211-11222', '11230-11232', '20'):
    p = r.split('-')
    for i in range(int(p[0]), int(p[-1]) + 1):
        if STR.get(str(i)): out.append(f'T {i} {clean(STR[str(i)])}')
# ---- icones das moedas/pecas e cartazes do menu
I = _br.items(); ic = {}; nm = {}
for i in [596860, 329430, *range(301750, 301840, 10), 451070, 451080, 451090, 451100, 451110, 451120, 541910, 541920, 541930, 582430]:
    nm[i] = I.get(i, '?')
    for s in ('@br', '', '@us'):
        n = f'sbta{i // 10:03d}{s}.dds'
        if depot.exists(n): ic[i] = dds(depot.get(n)).resize((64, 64), Image.LANCZOS); break
    else: ic[i] = Image.new('RGBA', (2, 2)); miss.append(f'icone {i}')
ban = dict(dice='halloween', sphinx='event_sphinx', puzzle='puzzle', socks='socks_tree', tree='plant_tree')
for e, b in ban.items():
    ic[e] = dds(depot.get(f'tex_gc_mbox_{b}_dlg.dds'))
for e, k, c in (('ritas', 'ui_event00', (261, 78, 357, 208)), ('lottery', 'ui_game48', (374, 182, 512, 333)), ('tornado', 'event_rickoon_tornado', (272, 405, 382, 506)), ('album', 'ui_game4', (0, 257, 175, 511))): ic[e] = tex(k).crop(c)
ic['scratch'] = dds(depot.get('scratch.dds')); P = pack(ic, 'icons')
for k, im in ic.items(): t, x, y = P[k]; out.append(f'I {k} {x} {y} {im.width} {im.height} {nm[k]}' if isinstance(k, int) else f'H {k} {x} {y} {im.width} {im.height}')
# ---- sons e musica
t = tempfile.mkdtemp()
subprocess.run([sys.executable, '-I', os.path.join(R, 'tools/kom_extract.py'), os.path.join(R, 'game_data/Sound/sound6.kom'), '--out', t, '--only', r'(?i)^(ritas_|dice\.|rolldice|rickoon_tornado|asnd_tree)'], check=True, stdout=subprocess.DEVNULL)
for f in sorted(os.listdir(t)):
    if f.lower().endswith('.wav'): shutil.copy(os.path.join(t, f), os.path.join(O, f.lower())); out.append(f'S {f[:-4].lower()} {f.lower()}')
shutil.rmtree(t)
m = os.path.join(R, 'game_data/Music/Logo_xmas.mp3')
if os.path.exists(m): shutil.copy(m, os.path.join(O, 'logo_xmas.mp3')); out.append('S bgm_natal logo_xmas.mp3')
# ---- album e perguntas de foto (nome = DRAMA_SPEAKER)
s = re.sub(r'--[^\n]*', '', re.sub(r'--\[\[.*?\]\]', '', open(os.path.join(R, 'extracted/script/DramaPhotoInfo.lua'), 'rb').read().decode('cp949', 'replace'), flags=re.S)); seen = {}
for m in re.finditer(r'\{([^{}]*DRAMA_SPEAKER[^{}]*)\}', s):
    d = dict(re.findall(r'(\w+)\s*=\s*"?([\w.@]+)"?', m[1])); n = STR.get(d['DRAMA_SPEAKER'])
    if 'TEX_NAME' not in d or not n: continue
    k = (d['TEX_NAME'].lower()[:-4], *(int(float(d['TEX_' + q])) for q in ('TU1', 'TV1', 'TU2', 'TV2')))
    if k in seen or not tex(k[0]): continue
    seen[k] = len(seen); save(tex(k[0]).crop(k[1:]), f'foto{seen[k]}', True); out.append(f'A {seen[k]} {clean(n)}')
# ---- perguntas oficiais do Quiz Bingo (str 5040-5239). As respostas nao vinham no cliente: gabarito [INF], so com nomes oficiais; errada = outro nome do mesmo grupo
G = dict(c='Elesis Lire Arme Lass Ryan Ronan Amy Jin Sieghart Mari'.split(), k=['Espadachim', 'Arqueira', 'Maga', 'Ninja', 'Druída', 'Arcano', 'Dançarina', 'Lutador', 'Gladiador', 'Alquimista', 'Caçadora', 'Musa', 'Diva', 'Superstar', 'Justiceira', 'Nova', 'Arquimaga', 'Iluminado', 'Guardiã', 'Draconiano', 'Cavaleira'],
         b=['Elizabeth', 'Rainha Harpia', 'Paradom', 'Lich', 'Basilisco', 'Gadosen', 'Wendy', 'Kamiki', 'Cazeaje', 'Gaicoz', 'Patusei', 'Antoinette', 'Gorgos Vermelho', 'Gigante Drillmon'])
for i, g, r in ((5057, 'c', 'Elesis'), (5061, 'k', 'Dançarina'), (5088, 'b', 'Cazeaje'), (5090, 'k', 'Cavaleira'), (5093, 'b', 'Rainha Harpia'), (5096, 'c', 'Amy'), (5097, 'c', 'Jin'), (5099, 'b', 'Cazeaje'), (5100, 'c', 'Lass'), (5112, 'k', 'Nova'), (5123, 'b', 'Kamiki'),
                (5125, 'k', 'Alquimista'), (5127, 'k', 'Iluminado'), (5128, 'k', 'Arquimaga'), (5132, 'c', 'Sieghart'), (5137, 'k', 'Justiceira'), (5138, 'k', 'Guardiã'), (5139, 'b', 'Elizabeth'), (5156, 'b', 'Paradom'), (5162, 'k', 'Draconiano'), (5170, 'b', 'Gadosen'), (5171, 'b', 'Wendy'), (5188, 'b', 'Antoinette'), (5203, 'k', 'Musa'), (5204, 'k', 'Diva'), (5237, 'c', 'Sieghart')):
    out.append(f"Q {r}|{';'.join(x for x in G[g] if x != r)}|{clean(STR[str(i)])}")
# ---- [EST]: tabelas que vinham do servidor
for k, v in dict(coinMin=30, coinCap=5, coinGp=1000, ritasTime=60, ritasGoal=12, ritasFever=10, ritasCap=10, ritasStep=5, diceMin=30, quizTime=10, quizMax=10, sockMin=30, waterCap=20, fertGold=35, fertKill=20, pieceChance=35, fertChance=20, newYearPct=10).items(): out.append(f'K {k} {v}')
# premio: Z <faixa> <peso> <item, 0 = GP> <quantidade>
for z in ('0 30 0 300', '0 20 0 600', '0 20 58730 3', '0 15 58760 2', '0 15 12490 2', '1 30 0 1200', '1 25 58710 2', '1 15 58740 2', '1 15 58790 3', '1 15 58820 3', '2 40 0 3000', '2 30 1231090 3', '2 20 1637760 1', '2 10 8880 1', '3 50 1637760 2', '3 30 8880 1', '3 20 0 6000'): out.append('Z ' + z)
open(os.path.join(O, 'events.txt'), 'w', encoding='utf-8', newline='\n').write('# gerado por tools/events_export.py\n' + '\n'.join(out) + '\n')
D = os.path.join(R, 'build/game/events'); os.makedirs(D, exist_ok=True)
for f in os.listdir(O): shutil.copy(os.path.join(O, f), os.path.join(D, f))
print(len(out), 'linhas;', len(seen), 'fotos;', sum(os.path.getsize(os.path.join(O, f)) for f in os.listdir(O)) >> 20, 'MB; faltando:', miss)

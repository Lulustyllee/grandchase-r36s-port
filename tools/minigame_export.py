#!/usr/bin/env python3
"""Exporta os dados dos minijogos da copia do usuario -> converted/minigame/.
Uso: python tools/minigame_export.py
Saida: minigame.txt (regras, padroes, layout, sons e musicas), *.tex (GCT1 RGBA) e *.wav.
Linhas: K <jogo> <chave> <valor> | P <jogo> <padrao> <tempo_s> <posicao> <tipo> <veloc> | L <jogo> text|level|music|pat <...>
        G <alvo> <tipo> <veloc> <pontos> <periodo> <volta> | N <tela> <caminho> <tex> x y w h vis d u v w h [h|a|s ...] | S <evento> <wav> | M <id> <mp3>"""
import os, re, shutil, struct, subprocess, sys
R = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')); sys.path.insert(0, os.path.join(R, 'tools'))
import _uilib as U
from PIL import Image
O = os.path.join(R, 'converted', 'minigame'); T = os.path.join(R, 'extracted', 'minigame_tex'); os.makedirs(O, exist_ok=True)
rd = lambda p: open(os.path.join(R, 'extracted', p), 'rb').read().decode('cp949', 'replace')
def clean(t): return re.sub(r'--[^\n]*', '', re.sub(r'--\[\[.*?\]\]', '', t, flags=re.S))
def kom(k, out, *a): subprocess.run([sys.executable, '-I', os.path.join(R, 'tools', 'kom_extract.py'), os.path.join(R, 'game_data', k), '--out', out, *a], check=True, stdout=subprocess.DEVNULL)
def tex(im, n): im = im.convert('RGBA'); open(os.path.join(O, n + '.tex'), 'wb').write(b'GCT1' + struct.pack('<HHI', im.width, im.height, 0) + im.tobytes())
out = []; miss = []
if not os.path.isdir(T):
    for k in ('Texture/minigameobj.kom', 'Texture/minigamemap.kom', 'Sound/sound_minigame.kom', 'ResSet/rockpaperscissors.kom'): kom(k, T)
if not any(f.lower() == 'sky10.dds' for f in os.listdir(T)):   # fundo do minijogo dos baloes
    m = re.search(r'game_data[\\/](\S+\.kom) \| sky10\.dds\s*$', open(os.path.join(R, 'build', 'kom_index.txt'), encoding='utf-8', errors='replace').read(), re.M | re.I)
    if m: kom(m[1].replace('\\', '/'), T, '--only', '(?i)^sky10\\.dds$')
U.TEXDIR = T; have = {f.lower(): f for f in os.listdir(T)}
for f in have.values():
    if f.lower().endswith('.dds') and re.match(r'balloon_|hit|star_tree|minigame_map|sky', f.lower()): tex(U.load_dds(f), f[:-4].lower())
U.TEXDIR = os.path.join(R, 'extracted', 'ui_tex')
# ---- queda de baloes / troncos: tempos, forcas e padroes saem dos scripts
for g, f in (('balloon', 'Balloon'), ('tree', 'TreeDrop')):
    v, p = clean(rd(f'minigame/{f}_Variable.lua')), clean(rd(f'minigame/{f}_Pattern.stg')); val = {}
    for m in re.finditer(r'^\s*(\w+)\s*=\s*(-?[\d.]+)\s*;?\s*$', v + '\n' + p, re.M): val[m[1]] = float(m[2])
    for k, x in val.items(): out.append(f'K {g} {k} {x:g}')
    for m in re.finditer(r'^\s*([Pp]attern_\w+)\s*=\s*\{(.*?)^\}', p, re.M | re.S):
        for e in re.finditer(r'\{([^{}]*)\}', m[2]):
            c = [x.strip() for x in e[1].split(',') if x.strip()]
            if len(c) >= 3: out.append(f"P {g} {m[1]} {float(c[0]):g} {int(float(c[1]))} {int(val.get(c[2], -1))} {val.get(c[3], val.get('SLOWEST', 0)) if len(c) > 3 else 0:g}")   # nome errado no script: tipo -1 = o jogo ignora; velocidade = SLOWEST [EST]
    for m in re.finditer(r'\{([^{}]*)\}', p[p.index('TimeLine'):].split('{', 1)[1]):
        s = m[1].strip(); q = re.match(r'(Text|Level|Music)\s*=\s*"?([^"]*)"?$', s)
        out.append(f'L {g} {q[1].lower()} {q[2].strip()}' if q else f"L {g} pat {' '.join(x.strip() for x in s.split(',') if x.strip())}")
    for m in re.finditer(r'(\w+)\s*=\s*"(\d+)"', v): out.append(f'K {g} snd_{m[1]} {m[2]}')
    fh = clean(rd({'balloon': 'fan_map/MiniGame_Map_balloon.lua', 'tree': 'fan_map/MiniGame_Map_Tree.lua'}[g])); fh = fh[fh.index('FOOTHOLD_DATA'):]
    for m in re.finditer(r'\{\s*(\d+)\s*,\s*(\d+)\s*,\s*([\w +]+),', fh): out.append(f"F {g} {m[1]} {m[2]} {int('NO_JUMP_DOWN' in m[3])}")
# ---- bomba d'agua
s = clean(rd('script/InitSongkranOlympic.lua'))
for m in re.finditer(r'^\s*(\w+)\s*=\s*([\d.]+)\s*,', s, re.M): out.append(f'K water {m[1]} {m[2]}')
for i, m in enumerate(re.finditer(r'\{\s*CharType([^{}]*)\}', s)): out.append(f'G {i} ' + ' '.join(re.findall(r'=\s*([\d.]+)', m[0])))
# ---- [EST]: nao existem no cliente (vinham do servidor) ou nao foram achados; ajustar aqui
for k, v in dict(hpMax=1, heroRun=0.010, heroJump=0.0325, heroGravity=0.0015, atkTicks=22, atkFrom=5, atkTo=14, atkReach=0.3, atkHigh=0.36, hurtTicks=60, waterBombs=10, rpsBosses=5, rpsTurns=3, rpsRedo=3, rpsDiv=6,
                 gpBalloon=20, gpTree=20, gpWater=10, gpBoss=150, gpSet=1000).items(): out.append(f'K est {k} {v:g}')
out.append(f"K est rpsElement {int('@br' in (U.resolve('rock_paper_scissors03') or ''))}")   # arte @br = agua/fogo/madeira
# ---- telas
def tree(t):
    st = [{'k': []}]
    for m in re.finditer(r'\{|\}|(\w+)\s*=\s*(?:"([^"]*)"|(-?[\w.]+))', t):
        if m[0] == '{': st.append({'k': []})
        elif m[0] == '}':
            if len(st) > 1: n = st.pop(); st[-1]['k'].append(n)
        elif m[1]: st[-1].setdefault(m[1], m[2] if m[2] is not None else m[3])
    return st[0]
used = set(); num = lambda n, k, d=0.0: float(n[k]) if k in n and re.match(r'-?[\d.]+$', n[k]) else d
def walk(n, scr, path, x, y):
    if 'name' in n:
        x += num(n, 'window_x', num(n, 'create_x')); y += num(n, 'window_y', num(n, 'create_y')); path = (path + '/' if path else '') + n['name'].strip().replace(' ', '_')
        st = ''; tx = '-'
        for c, pre in (('d', 'def'), ('h', 'hov'), ('a', 'act'), ('s', 'sel')):
            if pre + '_tu1' not in n: continue
            q = [num(n, f'{pre}_{e}') for e in ('tu1', 'tv1', 'tu2', 'tv2')]; k = n.get(pre + '_tex_idx', n.get('def_tex_idx', '-')).replace('UI_TEXTURE_', '').lower()
            if tx == '-': tx = k
            used.add(k); st += f' {c} {q[0]:g} {q[1]:g} {q[2] - q[0]:g} {q[3] - q[1]:g}'
        out.append(f"N {scr} {path} {tx} {x:g} {y:g} {num(n, 'width'):g} {num(n, 'height'):g} {n.get('visible', '1')}{st}")
    for c in n['k']: walk(c, scr, path, x, y)
for scr, f in (('rps', 'ui_gawibawibo_game_box'), ('water', 'ui_songkran_dlg_olympic')): walk(tree(clean(rd(f'ui_stg/{f}.stg'))), scr, '', 0, 0)
for k in sorted(used - {'-'}):
    f = U.resolve(k)
    if f: tex(U.load_dds(f), k)
    else: miss.append(k)
# ---- sons e musicas
sl = ''.join(rd(p) for p in ('script/SoundList.stg', 'script/soundlist.stg', 'script/Sound.stg') if os.path.exists(os.path.join(R, 'extracted', p))) or ''.join(rd('script/' + f) for f in os.listdir(os.path.join(R, 'extracted', 'script')) if 'sound' in f.lower())
ids = dict(re.findall(r'ID\s*=\s*"([^"]+)"\s*,\s*FILENAME\s*=\s*"([^"]+)"', sl)); idx = open(os.path.join(R, 'build', 'kom_index.txt'), encoding='utf-8', errors='replace').read()
for i in ['819', '820', '821', '822', 'GwibawiboMinigame_RPC_Win'] + [f'songkran_{k}' for k in range(1, 7)]:
    w = ids.get(i); src = os.path.join(T, have.get((w or '').lower(), '?'))
    if w and not os.path.exists(src):
        m = re.search(r'game_data[\\/](\S+\.kom) \| ' + re.escape(w) + r'\s*$', idx, re.M | re.I)
        if m: kom(m[1].replace('\\', '/'), T, '--only', '^' + re.escape(w) + '$'); src = os.path.join(T, w)
    if w and os.path.exists(src): shutil.copy(src, os.path.join(O, w.lower())); out.append(f'S {i} {w.lower()}')
    else: miss.append('som ' + i)
for g, a in (('GC_BGM_BALLOON', 'Balloon'), ('GC_BGM_TREEDROP', 'TreeBomb')):
    for s in ('Slow', 'Normal', 'Fast'):
        f = f'Minigame_{a}_{s}.mp3'
        if os.path.exists(os.path.join(R, 'game_data', 'Music', f)): shutil.copy(os.path.join(R, 'game_data', 'Music', f), os.path.join(O, f.lower())); out.append(f'M {g}_{s.upper()} {f.lower()}')
        else: miss.append(f)
if os.path.exists(os.path.join(R, 'game_data', 'Music', 'Minigame_Gameover_Normal.mp3')): shutil.copy(os.path.join(R, 'game_data', 'Music', 'Minigame_Gameover_Normal.mp3'), O + '/minigame_gameover_normal.mp3'); out.append('M GC_BGM_MINIGAME_RESULT minigame_gameover_normal.mp3')
open(os.path.join(O, 'minigame.txt'), 'w', encoding='utf-8', newline='\n').write('# gerado por tools/minigame_export.py\n' + '\n'.join(out) + '\n')
print(len(out), 'linhas;', len([f for f in os.listdir(O) if f.endswith('.tex')]), 'texturas; faltando:', miss)

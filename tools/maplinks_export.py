"""Gera converted/stages/maplinks.txt (`tela botao dungeon_dir gcid`) a partir de DungeonInfo.lua (WORLDMAP_INFO = {mapa, icone, passo})
+ Enum.stg (GC_GM_* -> id) + converted/stages/dungeons.txt (id -> diretorio). Botao dNN = icone NN da tela do continente.
Uso: python tools/maplinks_export.py"""
import os, re
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
S = os.path.join(ROOT, 'extracted', 'script')
rd = lambda f: open(os.path.join(S, f), encoding='cp949', errors='replace').read()
enum = {m.group(1): int(m.group(2)) for m in re.finditer(r'^\s*(GC_GM_\w+)\s*=\s*(\d+)', rd('Enum.stg'), re.M)}
wm = {m.group(1): int(m.group(2)) for m in re.finditer(r'^\s*(WORLDMAP_\w+)\s*=\s*(\d+)', rd('etc.stg'), re.M)}
SCREEN = {0: 'mapa_serdin', 9: 'mapa_kanavan', 4: 'mapa_silverland', 1: 'mapa_ellia', 2: 'mapa_xenia', 5: 'mapa_alcubra', 6: 'mapa_archimedia', 7: 'mapa_frost', 8: 'mapa_trivia'}
# dungeon dir por gcid
dirs = {}
for l in open(os.path.join(ROOT, 'converted', 'stages', 'dungeons.txt'), encoding='utf-8'):
    t = l.split()
    if t and t[0] == 'dungeon':
        dirs[int(t[1])] = t[4]
txt = re.sub(r'--[^\n]*', '', rd('DungeonInfo.lua'))
out, miss = [], []
for m in re.finditer(r'DUNGEON_ID\s*=\s*(\w+)(.*?)WORLDMAP_INFO\s*=\s*\{(.*?)\n\s*\},', txt, re.S):
    name = m.group(1)
    gid = enum.get(name, int(name) if name.isdigit() else None)
    for w in re.finditer(r'\{\s*(\w+)\s*,\s*(\d+)(?:\s*,\s*(-?\d+))?\s*,?\s*\}', m.group(3)):
        mp = wm.get(w.group(1))
        if mp not in SCREEN:
            miss.append((name, w.group(1), 'sem tela'))
            continue
        d = dirs.get(gid)
        if not d:
            miss.append((name, w.group(1), 'sem dungeon convertida (gravado com -)'))
            d = '-'
        out.append((SCREEN[mp], 'd%02d' % int(w.group(2)), d, gid))
out = sorted(set(out))
with open(os.path.join(ROOT, 'converted', 'stages', 'maplinks.txt'), 'w', encoding='utf-8') as f:
    f.write('# tela botao dungeon_dir gcid  (fonte: DungeonInfo.lua WORLDMAP_INFO)\n')
    for r in out: f.write('%s %s %s %d\n' % r)
print(len(out), 'ligacoes'); [print('sem:', x) for x in miss]

#!/usr/bin/env python3
"""Itens da oficina (fortificacao, encaixe, armazem, runas, pets) que faltavam em converted/{items,sysitems} e
fantasias de mascote -> converted/craft/. Fontes: str_ItemName@br, Texture/sbta*.dds, petextra.txt (PetCostume.stg), extracted/pets.
Saida: items.txt + icons0.tex (formato de converted/items), pets.txt (`costume <item> <pet> model= tex=`), pet/<item>/.
Uso: python -B tools/craft_export.py"""
import io, os, re, sys, shutil
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import sys_icons_export as S, _br, items_export as X
import convert as C, pets_export as P
from PIL import Image
OUT = os.path.join(S.ROOT, 'converted', 'craft'); os.makedirs(OUT, exist_ok=True)
IDS = '''627280 627290 627300 627320 627330 627340 627350 627360 627370 627380 627390 650310 650320 650330 650340 725140 799410 799350 762790
71780 58700 71770 177190 177200 334240 334250 801520 801530 1636370 457060 1290200 1636600 1636610 42370 42380 42390 43480 43490 38850 38860'''.split()
have = set()
for f in ('items/items.txt', 'sysitems/items.txt', 'coordi/cash_items.txt', 'coordi/cash_extra.txt'):
    for l in S.lines(f):
        t = l.split()
        if len(t) > 1 and t[1].isdigit() and 'icon=- ' not in l: have.add(int(t[1]))
cost = {}
for l in S.lines('petextra/petextra.txt'):
    m = re.match(r'costume \d+ \{(\d+),([^,]+),([^,]+),', l)
    if m: cost.setdefault(int(m[1]) * 10, (m[2], m[3]))
BR, N = _br.items(), X.names(); res = S.icon_resolver(); cells, L = [], []
for i in sorted({int(x) for x in IDS} | set(cost)):
    if i in have: continue
    r = res(i); ic = 'icon=- u=0 v=0 w=0 h=0'
    if r:
        n = len(cells); cells.append(Image.open(io.BytesIO(r[1])).convert('RGBA').resize((40, 40), Image.LANCZOS))
        ic = 'icon=icons0.tex u=%d v=%d w=40 h=40' % (n % 25 * 40, n // 25 * 40)
    else: print('sem icone', i, BR.get(i))
    L.append('item %d %s slot=sistema char=- lv=1 atk=0 def=0 hp=0 crit=0 price=100 %s' % (i, _br.token(BR.get(i) or N.get(i, 'Item')), ic))
im = Image.new('RGBA', (1000, (len(cells) + 24) // 25 * 40), (0, 0, 0, 0))
for n, c in enumerate(cells): im.paste(c, (n % 25 * 40, n // 25 * 40))
S.tex(os.path.join(OUT, 'icons0.tex'), im)
open(os.path.join(OUT, 'items.txt'), 'w', encoding='utf-8', newline='\n').write('# gerado por tools/craft_export.py; price=100 = [EST]\n' + '\n'.join(L) + '\n')
import glob
Q = ['# costume <item> <pet> model= tex= (tools/craft_export.py); anims = as do proprio mascote']
for i, (p, t) in sorted(cost.items()):
    m = re.match(r'pet(\d+)_', p, re.I); pet = int(m[1]) if m else None
    if pet is None:                      # Mini Elesis: modelo sem numero -> acha o template que usa a mesma familia
        for g in glob.glob(os.path.join(S.ROOT, 'extracted/pets/pettemplate/*.stg')):
            b = P.rd(g)
            if re.search(r'(little|lettle)_?elesis', b, re.I):
                k = re.search(r'iPetID\s*=\s*(\d+)', b); pet = int(k[1]) if k else None; break
    fp, ft = P.find(p), P.find(t)
    fr = pet is not None and next((P.find(x % pet) for x in ('pet%03d_0_00.frm', 'pet%03d_00.frm') if P.find(x % pet)), None)
    if not (fp and ft and fr): print('FALTA', i, BR.get(i), p, t, pet, bool(fp), bool(ft), bool(fr)); continue
    od = os.path.join(OUT, 'pet', str(i)); os.makedirs(od, exist_ok=True); C.OUT = od
    try: C.build([(fp, 0.0, 1.0)], [(fr, '_a.bin')], 'pet'); C.write_tex(Image.open(ft), os.path.join(od, 'pet.tex'), 256)
    except Exception as e: print('ERRO', i, e); shutil.rmtree(od); continue
    a, b = open(os.path.join(od, '_a.bin'), 'rb').read(16), open(os.path.join(S.ROOT, 'converted/pets/%d/anim_idle.bin' % pet), 'rb').read(16)
    if a[:8] != b[:8]: print('aviso anim', i, a, b)
    os.remove(os.path.join(od, '_a.bin')); Q.append('costume %d %d model=pet/%d/pet.bin tex=pet/%d/pet.tex' % (i, pet, i, i))
open(os.path.join(OUT, 'pets.txt'), 'w', encoding='utf-8', newline='\n').write('\n'.join(Q) + '\n')
print(len(L), 'itens', len(cells), 'icones', len(Q) - 1, 'fantasias')
G = os.path.join(S.ROOT, 'build/game/craft'); shutil.rmtree(G, ignore_errors=True); shutil.copytree(OUT, G)

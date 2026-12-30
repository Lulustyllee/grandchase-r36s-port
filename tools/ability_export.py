#!/usr/bin/env python3
"""item_ability_calc.lua -> converted/items/ability.txt (parte do atributo total que cada peca de roupa da, por personagem)
   e MonsterStat.lua (Def/SDef) -> converted/stages/_mon/def.txt (fracao de dano que o monstro ignora: normal / especial)."""
import os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import stages_export as S
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SLOT = {'EISP_HELMET': 'elmo', 'EISP_JACKET': 'armadura', 'EISP_PANTS': 'calca', 'EISP_GLOVES': 'luva', 'EISP_SHOES': 'bota', 'EISP_MANTLE': 'manto', 'EISP_WEAPON': 'arma', 'EISP_SET_ITEM': 'conjunto'}
CH = 'ELESIS LIRE ARME LAS RYAN RONAN AMY JIN SIEG MARI DIO ZERO LEY LUPUS RIN ASIN LIME'.split()
s = re.sub(r'--.*', '', open(os.path.join(R, 'extracted/script/item_ability_calc.lua'), 'rb').read().decode('cp949', 'replace'))
num = lambda k, t, d: float(m[1]) if (m := re.search(r'(?<![A-Z_])' + k + r'\s*=\s*([\d.]+)', t)) else d
out = ['# gerado por tools/ability_export.py: rate <peca> <personagem|-1> <parte do total> <ataque> <defesa> <vitalidade>']
for b in re.split(r'SLOT_POSITION\s*=\s*', s)[1:]:
    sl = SLOT.get(re.match(r'\w+', b)[0])
    if not sl: continue
    h = b.split('CALCRATE_BY_CHARTYPE')[0]
    d = [num('DEFAULT_TOTAL_ABILITY_PER_RATE', h, 0)] + [num('DEFAULT_%s_PERCENT' % k, h, 0) for k in ('ATTACK', 'DEFENCE', 'VITAL')]
    out.append('rate %s -1 %g %g %g %g' % (sl, *d))
    for m in re.finditer(r'CHAR_TYPE\s*=\s*GC_CHAR_(\w+)\s*,(.*?)\}', b, re.S):
        t = m[2]; v = [num('TOTAL_ABILITY_PER_RATE', t, d[0])] + [num(k + '_PERCENT', t, d[i + 1]) for i, k in enumerate(('ATTACK', 'DEFENCE', 'VITAL'))]
        if m[1] in CH and v != d: out.append('rate %s %d %g %g %g %g' % (sl, CH.index(m[1]), *v))
open(os.path.join(R, 'converted/items/ability.txt'), 'w').write('\n'.join(out) + '\n')
st, w = S.stat_tables(); L = ['# gerado por tools/ability_export.py (MonsterStat.lua): lv <nivel> <Atk>; def <monstro> <defesa normal> <defesa especial> <peso do Atk>']
L += ['lv %d %g' % (k, st[k][0]) for k in sorted(st)]
for mid in sorted(S.templates()):
    v = w.get(mid)
    if v: L.append('def %s %g %g %g' % (S.mon_slug(mid), v[5], v[6], v[3]))
open(os.path.join(R, 'converted/stages/_mon/def.txt'), 'w').write('\n'.join(L) + '\n')
print(len(out) - 1, 'partes,', len(L) - 1, 'monstros')

#!/usr/bin/env python3
"""Sets de equipamento (bonus por pecas equipadas), coordi sets e colecao de coordi por temporada.
Fontes: script/SetItem.stg (SET_ITEM: NAME, PARTS, ATTRIBUTE_LIST[EQUIP_COUNT -> ATTRIBUTE{ATTRIBUTE_TYPE, ABILITY}], extras),
CoordiSetItem.stg, CoordiSeasonSetItem.stg. Saida: converted/sets/{sets,coordi_sets,coordi_season}.txt. Ver docs/sistemas.md."""
import os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import _lua as L, _sysexp as S
N = S.names(); NU = S.names('us')
t = L.load('SetItem.stg'); env = L.consts(t)
rev = {v: k for k, v in env.items() if k.startswith('ATTRTYPE_')}
SI = L.table(t, 'SET_ITEM', env)
def nome(i):   # a engine (systems.h buildHeroItems) acha os itens da Hero Shop por "Hero's_...(Level_n)": name= fica em ingles e name_br= traz o texto exibido
    en = NU.get(i, '?')
    return en + ' name_br=' + N.get(i, en) if "Hero's_" in en and '(Level_' in en else N.get(i, '?')
rows = []
for i, e in enumerate(SI.arr):
    parts = ','.join(str(x) for x in e['PARTS'].arr)
    bon = []
    if 'ATTRIBUTE_LIST' in e:
        for b in e['ATTRIBUTE_LIST'].arr:
            bon.append('%s:%s' % (b['EQUIP_COUNT'], '+'.join('%s=%g' % (rev.get(a['ATTRIBUTE_TYPE'], a['ATTRIBUTE_TYPE']).replace('ATTRTYPE_', ''), a['ABILITY']) for a in b['ATTRIBUTE'].arr)))
    extra = ' '.join('%s=%s' % (k, L.dump(e[k])) for k in e if k not in ('NAME', 'PARTS', 'ATTRIBUTE_LIST'))
    rows.append('set %d name_id=%s name=%s parts=%s bonus=%s%s' % (i, e['NAME'], nome(e['NAME']), parts, ';'.join(bon) or '-', (' ' + extra) if extra else ''))
L.write_rows(os.path.join(L.ROOT, 'converted', 'sets', 'sets.txt'),
             '# set <i> name_id= name= parts=<ids> bonus=<N pecas>:<ATTR=valor+...>;... [GACHASETITEM/ACCESSORYS/WEAPON/BUFF/SQUAREMOTION/EFF_ENUM...]\n# ATTR = nome do ATTRTYPE_* de SetItem.stg (ATK_POINT, DEF_POINT, HP_POINT ... valor absoluto, percentuais como no depot)\n# gerado por tools/sets_export.py', rows)
print('sets', len(rows), 'com bonus', sum(1 for r in rows if 'bonus=-' not in r))
# coordi
t = L.load('CoordiSetItem.stg'); env = L.consts(t)
C = L.table(t, 'COORDI_SET_ITEM', env)
cr = ['coordi_set %d name_id=%s name=%s parts=%s %s' % (i, e['NAME'], N.get(e['NAME'], '?'), ','.join(str(x) for x in e['PARTS'].arr),
      ' '.join('%s=%s' % (k, L.dump(e[k])) for k in e if k not in ('NAME', 'PARTS'))) for i, e in enumerate(C.arr)]
L.write_rows(os.path.join(L.ROOT, 'converted', 'sets', 'coordi_sets.txt'), '# gerado por tools/sets_export.py', cr)
t = L.load('CoordiSeasonSetItem.stg'); env = L.consts(t)
C = L.table(t, 'COORDI_SEASON_ITEM', env)
cr = ['season %s grade=%s text_id=%s parts=%s items=%s' % (e['SEASON_NUM'], e['SEASON_ITEM_GRADE'], e['SEASON_TEXT_NUM'], ','.join(str(x) for x in e['PARTS_LIST'].arr), ','.join(str(x) for x in e['ITEM_LIST'].arr)) for e in C.arr]
L.write_rows(os.path.join(L.ROOT, 'converted', 'sets', 'coordi_season.txt'), '# colecao de coordi por temporada (PARTS_LIST = enum PARTS_* do arquivo)\n# gerado por tools/sets_export.py', cr)

#!/usr/bin/env python3
"""Colecao de Titulos (bonus de HP/confusao/arena por titulo, cadeia PrevTitleID) e Pets (collection): script/collection_missionlist.lua -> converted/titles/."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import _lua as L, _sysexp as S
t = L.load('collection_missionlist.lua'); env = L.consts(t)
C = L.table(t, 'COLLECTION_MISSIONLIST', env)
N = S.names()
rows = []
for e in C['TITLE'].arr:
    rows.append('title %s prev=%s mission=%s extra=%s hp_recovery=%s confuse_dec=%s arena_time=%s name=%s' % (
        e['TitleID'], e['PrevTitleID'], e['MissionID'], e['ExtraMissionID'], e['HpRecoveryIncrease'], e['StateConfuseDecrease'], e['ArenaTimeIncrease'], N.get(e['TitleID'], '?')))
for i, g in enumerate(C['PET'].arr):
    rows.append('pet_group %d %s' % (i, ','.join('%s:%s' % (x['ID'], x['Promotion']) for x in g.arr if x['ID'] != -1)))
L.write_rows(os.path.join(L.ROOT, 'converted', 'titles', 'titles.txt'), '# title <id> prev= mission= extra= hp_recovery= confuse_dec= arena_time= name=\n# pet_group <i> <petid:promocao,...> (colecao de pets)\n# gerado por tools/titles_export.py', rows)
print(len(rows))

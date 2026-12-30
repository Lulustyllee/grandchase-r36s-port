#!/usr/bin/env python3
"""Dungeons especiais: Hero Dungeon (tipos DUNGEON_TYPE_*), Infinity Dungeon (ranks/score), Dungeon_ExpGp, tabelas de DungeonInfo.lua.
Saida: converted/herodungeon/*.txt. Ver docs/sistemas.md."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import _sysexp as S
H = '# gerado por tools/herodungeon_export.py\n'
S.emit('herodungeon', 'dungeon_info.txt', H, [('DungeonInfo.lua', n, {'tag': n}) for n in ('DungeonInfo', 'PrivateDungeonInfo', 'EventDungeonTable', 'SkillListGuideOpenDungeon')])
S.emit('herodungeon', 'infinity.txt', H, [('InfinityDungeonInfo.lua', 'InfinityDungeonInfo', {'tag': 'inf'})])
S.emit('herodungeon', 'exp_gp.txt', H, [('Dungeon_ExpGp.lua', 'Dungeon_Exp_Gp', {'tag': 'expgp'})])

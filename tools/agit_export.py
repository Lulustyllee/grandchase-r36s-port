#!/usr/bin/env python3
"""Agit (casa/jardim do jogador): objetos colocaveis, NPCs, Brownie, Fairy Tree, mapas, objetos especiais.
Fontes: script/Agit*.stg -> converted/agit/*.txt. Ver docs/sistemas.md."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import _sysexp as S
H = '# gerado por tools/agit_export.py\n'
S.emit('agit', 'objects.txt', H, [('AgitObjectInfo.stg', 'ObjectList', {'tag': 'obj'}), ('AgitObjectInfo.stg', 'EXCEPT_OBJECT_LIST', {'tag': 'except'})])
S.emit('agit', 'npc.txt', H, [('AgitNpcInfo.stg', 'AGIT_NPC_ACTION_LIST', {'tag': 'npc'})])
S.emit('agit', 'brownie.txt', H, [('AgitBrownieInfo.stg', 'AgitBrownieInfo', {'tag': 'brownie'})])
S.emit('agit', 'fairytree.txt', H, [('AgitFairyTreeInfo.stg', 'FairyTreeList', {'tag': 'tree'})])
S.emit('agit', 'maps.txt', H, [('AgitMapInfo.stg', 'AgitMapList', {'tag': 'map'})] + [('AgitSpecialObjectInfo.stg', n, {'tag': n}) for n in ('SpecialObjectList', 'JumpObjectList', 'DiceObjectList', 'FlagObjectList')])

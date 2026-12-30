#!/usr/bin/env python3
"""Runas (equipamento Rune T1-T5, set de runas, enchant, exp): script/RuneSetOptionInfo.stg -> converted/runes/runes.txt."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import _lua as L, _sysexp as S
t = L.load('RuneSetOptionInfo.stg')
specs = [('RuneSetOptionInfo.stg', n, {'tag': n.lower()}) for n in L.toplevel(t)]
S.emit('runes', 'runes.txt', '# uma linha por entrada de cada tabela; enums RUNE_SET_*/ABILITY_* numericos (ver ChaseSystem/RuneSetOptionInfo)\n# gerado por tools/rune_export.py', specs)

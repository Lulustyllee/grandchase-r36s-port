#!/usr/bin/env python3
"""Sistema Chase (nivel de conta + skills de Chase): script/ChaseSystem.lua -> converted/chase/. Ver docs/sistemas.md."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import _sysexp as S
S.emit('chase', 'chase.txt', '# ChaseSkillList: skillID skillNameID groupID statType(ABILITY_* numerico) statValue maxLevel; ChaseExp: {nivel,exp_para_o_nivel}\n# gerado por tools/chase_export.py',
       [('ChaseSystem.lua', 'ChaseSkillList', {'tag': 'skill'}), ('ChaseSystem.lua', 'ChaseExp', {'tag': 'exp'})])

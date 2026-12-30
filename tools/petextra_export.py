#!/usr/bin/env python3
"""Extras de pets alem do basico: skills de pet (PetSkill), hyper skill por equipamento, costumes -> converted/petextra/."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import _sysexp as S
H = '# gerado por tools/petextra_export.py\n'
S.emit('petextra', 'petextra.txt', H, [('PetSkill.lua', 'PetSkill', {'tag': 'petskill'}), ('PetEquipSkill.stg', 'PetHyperSkillInfo', {'tag': 'hyper'}), ('PetCostume.stg', 'PetCostumeList', {'tag': 'costume'})])

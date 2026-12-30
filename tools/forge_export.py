#!/usr/bin/env python3
"""Forja/fabricacao (Manufacture): script/InitManufacture.lua -> converted/forge/forge.txt. Ver docs/sistemas.md."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import _sysexp as S
S.emit('forge', 'forge.txt', '# recipe <i> {ItemID,Count,Period,Grade,Price(GP),Material={id,qtd,...},IsLook,IsEvent} name=<resultado>\n# gerado por tools/forge_export.py',
       [('InitManufacture.lua', 'Manufacture', {'tag': 'recipe'})])

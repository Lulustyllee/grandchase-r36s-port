#!/usr/bin/env python3
"""Atributos de item (stats fixos de cartas/runas/acessorios e atributos aleatorios por tabela): script/ItemAttributeTable.lua
-> converted/attributes/attributes.txt  (linha: attr <AttributeNum> grade=<g|-1> type=FIXED|RANDOM|SELECTIVE list=NOME:v:p,...).
Fixed: v = valor, p = chance %. Random/Selective: sorteio de AttributeNum entradas (AttributeNum tambem e o id citado por ItemTable col3)."""
import os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import _lua as L
t = L.load('ItemAttributeTable.lua')
rows = []
for m in re.finditer(r'AttributeNum\s*=\s*(\d+)\s*,\s*Grade\s*=\s*(-?\d+)\s*,\s*Type\s*=\s*(\w+)\s*,\s*AttributeInfo\s*=\s*\{(.*?)\}\s*,\s*RandomAttributeIndex\s*=\s*\{(.*?)\}', t, re.S):
    lst = ','.join('%s:%s:%s' % (a.group(1), a.group(2), a.group(3) or '-') for a in re.finditer(r'\{\s*(\w+)\s*,\s*(-?[\d.]+)\s*(?:,\s*(-?[\d.]+))?', re.sub(r'--[^\n]*', '', m.group(4))))
    rows.append('attr %s grade=%s type=%s list=%s%s' % (m.group(1), m.group(2), m.group(3).replace('_TABLE', ''), lst, (' idx=' + ','.join(re.findall(r'\d+', m.group(5)))) if re.search(r'\d', m.group(5)) else ''))
L.write_rows(os.path.join(L.ROOT, 'converted', 'attributes', 'attributes.txt'), '# gerado por tools/attributes_export.py (nomes = enum ATTACK..ATTRTYPE_AREA_RESISTANCE no topo de ItemAttributeTable.lua)', rows)
print(len(rows))

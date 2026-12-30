#!/usr/bin/env python3
"""Exporta o sistema de cartas (Monster Card / Hero Card), fusao de cartas e sockets para converted/cards/.
Fontes (arquivos do usuario): script/monster_card_list.lua (cartas listadas no livro), InitMonsterCardMix.lua
(fusao), ItemTable.lua (grade e tabela de atributo por carta), ItemAttributeTable.lua (efeito), ItemSocketTable.lua,
str_ItemName@br (nome, queda para @us). Formato: ver docs/sistemas.md. Uso: python -I tools/cards_export.py"""
import os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import _lua as L
OUT = os.path.join(L.ROOT, 'converted', 'cards'); os.makedirs(OUT, exist_ok=True)

def item_table():
    T = {}
    for l in L.load('ItemTable.lua').splitlines():
        m = re.match(r'\s*\{\s*(\d+),\s*(-?\d+),\s*(-?\d+),\s*(-?\d+).*?\},\s*--(.*)', l)
        if m: T[int(m.group(1))] = (int(m.group(2)), int(m.group(3)), int(m.group(4)))
    return T

def attrs():
    t = L.load('ItemAttributeTable.lua'); env = L.consts(t)
    rev = {v: k for k, v in env.items() if k.isupper() or k[0].isupper()}
    A = {}
    for m in re.finditer(r'AttributeNum\s*=\s*(\d+),\s*Grade\s*=\s*(-?\d+),\s*Type\s*=\s*(\w+),\s*AttributeInfo\s*=\s*\{(.*?)\},\s*RandomAttributeIndex', t, re.S):
        eff = [(a.group(1), a.group(2)) for a in re.finditer(r'\{\s*(\w+)\s*,\s*(-?[\d.]+)', re.sub(r'--[^\n]*', '', m.group(4)))]
        A[int(m.group(1))] = (m.group(3), eff)
    return A

def main():
    import _sysexp; N = _sysexp.names(); NU = _sysexp.names('us'); IT = item_table(); A = attrs()
    t = L.load('monster_card_list.lua'); M = L.table(t, 'MONSTER_CARD_LIST', L.consts(t))
    comments = {}
    for l in t.splitlines():
        m = re.search(r'GOODSID\s*=\s*(\d+).*?--\s*(.*)', l)
        if m: comments[int(m.group(1))] = m.group(2).strip()
    mt = L.load('InitMonsterCardMix.lua'); env = L.consts(mt)
    R = L.table(mt, 'RewardGroup', env); P = L.table(mt, 'PointRewardRatio', env); PT = L.table(mt, 'Point', env)
    ids = {int(e['GOODSID']): int(e.get('SHOW', 1)) for e in M.arr}
    for g in R.arr:
        for r in g['RewardRatio'].arr: ids.setdefault(int(r.arr[0]), 1)
    with open(os.path.join(OUT, 'cards.txt'), 'w', encoding='utf-8', newline='\n') as f:
        f.write('# gerado por tools/cards_export.py\n# card <id> gradetbl=<GradeTableID ItemTable col2> tier=<0 normal(1,2),1 rare(3),2 epic(4),3 legend(5)> pair=<1 se for carta de dupla de herois> attr=<AttributeNum> show=<0/1> '
                'effects=<ATTR:valor,...> name=<nome br>  (icone: sbta<id/10:03d>.dds)\n')
        for i in sorted(ids):
            g, at, sk = IT.get(i, (-1, -1, -1))
            ty, eff = A.get(at, ('?', []))
            tier = {1: 0, 2: 0, 3: 1, 4: 2, 5: 3}.get(g, -1)
            f.write('card %d gradetbl=%d tier=%d pair=%d attr=%d show=%d effects=%s name=%s\n' % (i, g, tier, int('&' in (NU.get(i) or '')), at, ids[i], ','.join('%s:%s' % e for e in eff) or '-', N.get(i, comments.get(i, '?'))))
    with open(os.path.join(OUT, 'card_mix.txt'), 'w', encoding='utf-8', newline='\n') as f:
        f.write('# fusao de cartas: material %d-%d cartas; pontos por grade; faixa de pontos -> sorteio de grupo; grupo -> carta (peso %%)\n'
                % (env.get('MinMaterialCount', 2), env.get('MaxMaterialCount', 7)))
        f.write('mix_enable %d\nmix_min %d\nmix_max %d\n' % (env.get('MonsterCardMixEnable', 1), env.get('MinMaterialCount', 2), env.get('MaxMaterialCount', 7)))
        for p in PT.arr: f.write('point grade=%d pts=%s\n' % (p.arr[0], p.arr[1]))
        for p in P.arr:
            f.write('range %d %d groups=%s\n' % (p['PointRange'].arr[0], p['PointRange'].arr[1], ','.join('%d:%d' % (x.arr[0], x.arr[1]) for x in p['RewardGroup'].arr)))
        for g in R.arr:
            f.write('group %d %s\n' % (g['GroupNum'], ' '.join('%d:%s' % (r.arr[0], r.arr[1]) for r in g['RewardRatio'].arr)))
    st = L.load('ItemSocketTable.lua'); e2 = L.consts(st)
    D = L.table(st, 'DefaultSocketTable', e2); S = L.table(st, 'ItemSocketTable', e2)
    with open(os.path.join(OUT, 'sockets.txt'), 'w', encoding='utf-8', newline='\n') as f:
        f.write('# socket <tabela> <grade|item> : linhas "tipo(0 aberto,1 fechado,2 aleatorio) quantidade chance%"\n')
        for k, v in sorted(D.items()):
            f.write('default_grade %s %s\n' % (k, ' '.join('%d,%d,%s' % tuple(r.arr[:3]) for r in v.arr)))
        for k, v in sorted(S.items()):
            f.write('item_table %s %s\n' % (k, ' '.join('%d,%d,%s' % tuple(r.arr[:3]) for r in v.arr)))
    print('cartas', len(ids), 'grupos', len(R.arr))
main()

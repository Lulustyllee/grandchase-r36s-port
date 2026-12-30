#!/usr/bin/env python3
"""Pocoes de HP/MP (script/ShortCutItem.stg: cura, MP, recarga e som REAIS) -> converted/items/potions.txt + potions.tex.
ItemID do script = GoodsID; id do item = GoodsID*10; icone = sbta<GoodsID>.dds. Preco [EST] (vinha do servidor)."""
import os, re, sys, struct
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import items_export as I, _br, depot, chars_export as CE
from PIL import Image
PRICE = {5873: 100, 5872: 200, 5871: 400, 123109: 900, 5876: 150, 5875: 300, 5874: 500, 10213: 600, 11417: 350, 11415: 900}
def main():
    t = open(os.path.join(I.ROOT, 'extracted/script/ShortCutItem.stg'), 'rb').read().decode('cp949', 'replace')
    t = re.sub(r'--\[\[.*?\]\]', '', t, flags=re.S); t = re.sub(r'--[^\n]*', '', t); N = _br.items(); rows = []; seen = set()
    snd = dict(re.findall(r'ID\s*=\s*"(\w+)"\s*,\s*FILENAME\s*=\s*"([^"]+)"', CE.rd(os.path.join(CE.EX, 'script', 'sound.stg'))))
    for b in re.findall(r'\{([^{}]*ItemID[^{}]*)\}', t):
        k = dict(re.findall(r'(\w+)\s*=\s*([\w.+-]+)', b)); g = int(k['ItemID'])
        if g not in PRICE or g in seen: continue
        seen.add(g); p = depot.path('sbta%d.dds' % g); nm = N.get(g * 10)
        if not p or not nm: print('sem icone/nome', g, p, nm); continue
        rows.append((g, nm, float(k.get('HP_RecoveryRate', 0)), float(k.get('MP_RecoveryRate', 0)), float(k.get('CoolTime', 5)), k.get('PercentageRecovery') == 'TRUE', p, snd.get(k.get('Sound', ''), '-')))
    rows.sort(key=lambda r: (r[2] == 0, r[3] > 0 and r[2] > 0, PRICE[r[0]]))
    im = Image.new('RGBA', (40 * len(rows), 40))
    for i, r in enumerate(rows): im.paste(Image.open(r[6]).convert('RGBA').resize((40, 40), Image.LANCZOS), (40 * i, 0))
    px = im.tobytes(); out = bytearray()
    for j in range(0, len(px), 4): r, g, b, a = px[j:j + 4]; out += struct.pack('<H', ((r >> 4) << 12) | ((g >> 4) << 8) | ((b >> 4) << 4) | (a >> 4))
    open(os.path.join(I.OUT, 'potions.tex'), 'wb').write(b'GCT1' + struct.pack('<HHI', im.width, im.height, 1) + bytes(out))
    with open(os.path.join(I.OUT, 'potions.txt'), 'w', encoding='utf-8') as f:
        f.write('# gerado por tools/potions_export.py; hp/mp/cool reais (ShortCutItem.stg); price [EST]\n')
        for i, r in enumerate(rows): f.write('potion %d %s hp=%g mp=%g cool=%g pct=%d price=%d u=%d\n' % (r[0] * 10, _br.token(r[1]), r[2], r[3], r[4], r[5], PRICE[r[0]], i * 40))
    print(len(rows), [(r[0], r[1], r[7]) for r in rows])
if __name__ == '__main__': main()

#!/usr/bin/env python3
"""Exporta itens do depot do usuario para converted/items/ (items.txt, drops.txt, icones .tex GCT1).
Fontes (todas dos arquivos do usuario): Stage/dungeon_drop_info.kom (ddil_*.stg = itens por dungeon/dificuldade),
Stage/string.kom (str_ItemName@br = nome exibido; @us = deducao de slot), script/ItemTable.lua (comentarios coreanos: personagem; tabela de atributos),
ItemAttributeTable.lua (ATTACK/DEFENCE/VITALITY), Texture/sbta*.kom (icone = sbta<id/10:03d>.dds, 128x128).
Uso: python tools/items_export.py   (pre-req: extracted/dropinfo e extracted/str; ver docs/itens.md)
Formato: ver docs/itens.md.
APOS RODAR: python tools/icons_fix.py (icones oficiais via sameimageindex.lua, pets, retirada dos itens sem arte; ver tools/icon_resolve.py)."""
import os, re, sys, struct, glob
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import depot, _br
from PIL import Image

ROOT = depot.ROOT
OUT = os.path.join(ROOT, 'converted', 'items')
os.makedirs(OUT, exist_ok=True)
ICON, COLS, ATLAS = 40, 25, 1000

CHARS = {'엘리시스': 0, '리르': 1, '아르메': 2, '라스': 3, '라이언': 4, '로난': 5, '에이미': 6, '진': 7,
         '지크하트': 8, '마리': 9, '디오': 10, '제로': 11, '레이': 12, '루퍼스': 13, '린': 14, '라임': 16}
CHARS['아신'] = 15
SLOTS = [  # (regex em ingles minusculo, slot) - ordem importa
    ('head|helm|hat|hood|cap\\b|crown|tiara|mask|ears|hair', 'elmo'),
    ('upper|body|armor|jacket|top\\b|robe|coat|suit|dress|clothes', 'armadura'),
    ('lower|pants|skirt|leg', 'calca'),
    ('glove|gauntlet|arm\\b|hand', 'luva'),
    ('shoe|boot|sandal', 'bota'),
    ('mantle|cape|cloak|wing', 'manto'),
    ('ring|necklace|earring|bracelet|pendant|amulet|badge|emblem|charm', 'acessorio'),
    ('weapon|sword|bow|staff|spear|dagger|rod\\b|gun|blade|axe|fist|claw|wand|scythe|hammer', 'arma'),
]
CONS = re.compile(r'crystal|ruby|sapphire|topaz|manual|pearl|bullion|potion|box|cube|scroll|stone|gem|ticket|coupon|fragment|piece|key|elixir|ore|material|card|egg|pet', re.I)

def lua_comment_table():
    T = {}
    for l in open(os.path.join(ROOT, 'extracted/script/ItemTable.lua'), 'rb').read().decode('cp949', 'replace').splitlines():
        m = re.match(r'\s*\{\s*(\d+),\s*(-?\d+),\s*(-?\d+),.*?\},\s*--(.*)', l)
        if m: T[int(m.group(1))] = (int(m.group(3)), m.group(4))
    return T

def attr_table():
    t = open(os.path.join(ROOT, 'extracted/script/ItemAttributeTable.lua'), 'rb').read().decode('cp949', 'replace')
    A = {}
    for m in re.finditer(r'AttributeNum\s*=\s*(\d+),.*?AttributeInfo\s*=\s*\{(.*?)\n\t\t\t?\},', t, re.S):
        d = {}
        for a in re.finditer(r'\{\s*(ATTACK|DEFENCE|VITALITY|CRITICAL_ATTACK),\s*([\d.]+)', m.group(2)):
            d.setdefault(a.group(1), float(a.group(2)))
        A[int(m.group(1))] = d
    return A

def names():   # ingles: so para slot_of/filtros; o nome exibido vem de _br.items()
    t = open(os.path.join(ROOT, 'extracted/str/str_ItemName@us.stg'), 'rb').read().decode('utf-16', 'replace')
    N = {}
    for l in t.splitlines():
        p = l.split('\t', 1)
        if len(p) == 2 and p[0].strip().isdigit(): N[int(p[0])] = p[1].strip()
    return N

def drop_lists():
    per = {}
    for f in glob.glob(os.path.join(ROOT, 'extracted/dropinfo/ddil_*.stg')):
        t = open(f, 'rb').read().decode('cp949', 'replace')
        for m in re.finditer(r'DUNGEON_ID\s*=\s*(\d+)\s*,\s*DIFFICULT\s*=\s*(\d+)\s*,\s*ITEM_ID\s*=\s*\{(.*?)\}', t, re.S):
            body = re.sub(r'--[^\n]*', '', m.group(3))
            per[(int(m.group(1)), int(m.group(2)))] = [int(x) for x in re.findall(r'\d+', body)]
    return per

def dungeons():
    D = {}
    for l in open(os.path.join(ROOT, 'converted/stages/dungeons.txt'), encoding='utf-8'):
        t = l.split()
        if t and t[0] == 'dungeon':
            kv = dict(x.split('=') for x in t[5:] if '=' in x)
            D[int(kv['gcid'])] = (t[4], int(kv.get('lv', 1)))
    return D

KSLOTS = [  # tipo pelo nome coreano da ItemTable (mais confiavel que o ingles)
    (r'(세트|복장)$', 'armadura'), (r'(써클릿|서클릿|어깨장식|반지|목걸이|귀걸이|팔찌|발찌|피어싱|날개|스톤|마스크|가면)$', 'acessorio'),
    (r'(투구|헬름|모자|머리|머리끈|헤어)$', 'elmo'), (r'(상의|갑옷|몸\(상\))$', 'armadura'), (r'(하의|바지|치마|몸\(하\))$', 'calca'),
    (r'(장갑|글러브)$', 'luva'), (r'(신발|부츠|구두)$', 'bota'), (r'(망토|클로크)$', 'manto')]
KCONS = re.compile(r'큐브|매뉴얼|상자|제작서|주문서|쿠폰|조각|카드|보주|원석|크리스탈|코어|주화|금화|박스|포션|티켓|등급|병장|하사|상등병|펫|알$')
def slot_ko(ko, ch):
    base = re.sub(r'\(시즌\d\)', '', ko); base = re.sub(r'\((?!상|하).*', '', base).strip()
    if not base: return None
    for rx, sl in KSLOTS:
        if re.search(rx, base): return sl
    if ch is not None and not KCONS.search(base): return 'arma'   # item de um personagem que nao e roupa/acessorio/material
    return None

def slot_of(en, ko):
    s = en.lower()
    if CONS.search(s) and not re.search(r'set\b', s): return 'consumivel'
    for rx, sl in SLOTS:
        if re.search(rx, s): return sl
    if 'set' in s or re.search(r'복장|세트', ko): return 'armadura'   # peca de conjunto sem nome de slot: [EST]
    return 'consumivel'

_IDX = None; _BY = None; _TY = None
def same_icon(i, ko, T):
    global _IDX, _BY, _TY
    nk = lambda k: re.sub(r'\s+', '', re.sub(r'\(시즌\d\)|\[.*?\]', '', k))
    ty = lambda k: (re.sub(r'\(시즌\d\)', '', k).split('(')[0].split() or [''])[-1] + '|' + ''.join(re.findall(r'\(([^()]*)\)\s*$', k))
    if _IDX is None:
        _IDX = {int(x) for x in re.findall(r'sbta(\d+)\.dds', open(os.path.join(ROOT, 'build/kom_index.txt'), encoding='utf-8', errors='replace').read())}
        _BY, _TY = {}, {}
        for j, (_, k) in T.items():
            if j // 10 in _IDX: _BY.setdefault(nk(k), []).append(j); _TY.setdefault(ty(k), []).append(j)
    out = [j // 10 for j in sorted(_BY.get(nk(ko), []), key=lambda j: abs(j - i))[:3]]
    out += [i // 10 + d for d in (1, 2, 3, 4) if i // 10 + d in _IDX]
    out += [j // 10 for j in sorted(_TY.get(ty(ko), []), key=lambda j: abs(j - i))[:2]]
    return out

def main():
    BR = _br.items(); N, T, A, per, DG = names(), lua_comment_table(), attr_table(), drop_lists(), dungeons()
    ids = sorted({i for l in per.values() for i in l})
    lvmin = {}
    for (d, df), l in per.items():
        lv = DG.get(d, ('', 1))[1]
        for i in l: lvmin[i] = min(lvmin.get(i, 99), lv)
    rows, icons = [], {}
    for i in ids:
        en = N.get(i);
        if not en: continue
        attr, ko = T.get(i, (-1, ''))
        ch = next((v for k, v in CHARS.items() if k in ko), None)
        sl = slot_ko(ko, ch) or slot_of(en, ko)
        if 'muramasa' in en.lower() and i // 10000 in (150, 155): sl, ch = 'arma', 19   # arma do Uno (equip.txt: dono 19)
        st = A.get(attr, {}) if attr > 0 else {}
        lv = lvmin.get(i, 1)
        if sl == 'consumivel': atk = df = hp = 0; cr = 0
        else:
            # sem valor no depot (stats vem do servidor): [EST] por nivel da dungeon
            atk = int(st.get('ATTACK', lv * 6 if sl == 'arma' else 0))
            df = int(st.get('DEFENCE', 0 if sl == 'arma' else lv * 3))
            hp = int(st.get('VITALITY', 0 if sl == 'arma' else lv * 5))
            cr = st.get('CRITICAL_ATTACK', 0)
        price = max(100, lv * lv * 40 + (atk + df) * 8)
        key = i // 10
        if key not in icons:
            p = depot.path('sbta%03d.dds' % key)
            if not p:   # sem icone proprio: mesmo item em outra temporada -> peca do conjunto -> arma/peca do mesmo tipo mais proxima
                for k2 in same_icon(i, ko, T): 
                    p = depot.path('sbta%03d.dds' % k2)
                    if p: break
            icons[key] = p
        rows.append([i, en, sl, ch, lv, atk, df, hp, cr, price, key])
    # atlas de icones
    keys = sorted(k for k, p in icons.items() if p)
    pos = {}
    per_sheet = COLS * COLS
    sheets = []
    for s in range(0, len(keys), per_sheet):
        im = Image.new('RGBA', (ATLAS, ATLAS), (0, 0, 0, 0))
        for n, k in enumerate(keys[s:s + per_sheet]):
            ic = Image.open(icons[k]).convert('RGBA')
            ic = ic.resize((ICON, ICON), Image.LANCZOS)
            x, y = (n % COLS) * ICON, (n // COLS) * ICON
            im.paste(ic, (x, y)); pos[k] = (len(sheets), x, y)
        sheets.append(im)
    for n, im in enumerate(sheets):
        px = im.tobytes(); out = bytearray()
        for j in range(0, len(px), 4):
            r, g, b, a = px[j:j + 4]
            out += struct.pack('<H', ((r >> 4) << 12) | ((g >> 4) << 8) | ((b >> 4) << 4) | (a >> 4))
        open(os.path.join(OUT, 'icons%d.tex' % n), 'wb').write(b'GCT1' + struct.pack('<HHI', im.width, im.height, 1) + bytes(out))
        im.save(os.path.join(OUT, 'icons%d_preview.png' % n))
    with open(os.path.join(OUT, 'items.txt'), 'w', encoding='utf-8') as f:
        f.write('# gerado por tools/items_export.py. item <id> <nome> slot= char= lv= atk= def= hp= crit= price= icon=<tex> u= v= w= h=\n')
        f.write('# lv/price e stats sem valor no depot = [EST] (stats reais vem do servidor). tag=set,pet: palavra no nome em ingles (abas da loja)\n')
        for i, en, sl, ch, lv, atk, df, hp, cr, price, key in rows:
            name = _br.token(BR.get(i) or en)
            ic = pos.get(key)
            icon = 'icon=icons%d.tex u=%d v=%d w=%d h=%d' % (ic[0], ic[1], ic[2], ICON, ICON) if ic else 'icon=- u=0 v=0 w=0 h=0'
            f.write('item %d %s slot=%s char=%s lv=%d atk=%d def=%d hp=%d crit=%g price=%d %s%s\n' %
                    (i, name, sl, '-' if ch is None else ch, lv, atk, df, hp, cr, price, icon, _br.shop_tag(en)))
    have = {r[0] for r in rows}
    with open(os.path.join(OUT, 'drops.txt'), 'w', encoding='utf-8') as f:
        f.write('# drops <dungeon_id_local> <dificuldade 0|1|2|255> <gcid> : lista de itens do depot (ddil_*.stg)\n')
        f.write('# gp <dungeon> <dif> <min> <max> [EST]: GP por monstro derivado do nivel; regra: item <id> chance=<%> [EST]\n')
        for (d, df), l in sorted(per.items()):
            nm, lv = DG.get(d, ('gc%d' % d, 1))
            l = [x for x in l if x in have]
            if not l: continue
            f.write('drops %s %d gcid=%d lv=%d gp=%d-%d [EST] chance=%d%% items=%s\n' %
                    (nm, df, d, lv, lv * 3, lv * 8, 8 + min(df, 2) * 4, ','.join(map(str, l))))
    print(len(rows), 'itens;', len(keys), 'icones;', len(sheets), 'atlas;', len(per), 'listas de drop')

if __name__ == '__main__':
    main()

#!/usr/bin/env python3
"""Icones e nomes dos itens/cartas das telas de sistemas -> converted/sysitems/ (mesmo formato de converted/items).
Saida: items.txt (linhas `item <id> <nome> slot= char= ... icon= u= v= w= h=`, lidas por loadItems), icons<N>.tex (GCT1 RGBA4444),
strings.txt (`str <id> <texto>`: nomes de hero dungeon e missoes diarias). So entram ids citados por converted/{cards,forge,progress,titles,runes,sets}.
Icone: Texture/sbta<id/10>.dds; se faltar, sbta<id/10>@US.dds (cartas sao localizadas); se faltar, o item equivalente de script/sameimageindex.lua.
slot: equipamentos usam o slot de tools/items_export.py; cartas = carta; titulos = titulo; resto = sistema (nao "consumivel": o inventario
apaga consumiveis ao apertar A). Stats so quando existem em ItemAttributeTable.lua; lv=1 e price=100 sao [EST].
Itens que ja estao em converted/items/items.txt so sao repetidos aqui (copia da linha) quando la estao sem icone.
Uso: python -B tools/sys_icons_export.py [--out DIR]
APOS RODAR: python tools/icons_fix.py (icones oficiais via sameimageindex.lua, pets, retirada dos itens sem arte; ver tools/icon_resolve.py)."""
import argparse, io, os, re, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import depot, _br
import items_export as X
from PIL import Image

ROOT = depot.ROOT
CV = os.path.join(ROOT, 'converted')
CARD_PX, ITEM_PX = 64, 40
EQUIP = {'elmo', 'armadura', 'calca', 'luva', 'bota', 'manto', 'acessorio', 'arma'}


def lines(rel):
    with open(os.path.join(CV, rel), encoding='utf-8') as f:
        return [l.rstrip('\n') for l in f if l.strip() and not l.startswith('#')]


def ints(rx, text): return [int(x) for x in re.findall(rx, text)]


def collect():
    """conjuntos de ids reais usados nas telas (arquivos com id/10 sao convertidos x10)."""
    U = {}
    U['carta'] = {int(l.split()[1]) for l in lines('cards/cards.txt') if l.startswith('card ')}
    f = '\n'.join(lines('forge/forge.txt'))
    U['receita'] = set(ints(r'\{ItemID=(\d+)', f))
    U['material'] = {int(x) for m in re.findall(r'Material=\{([^}]*)\}', f) for x in m.split(',')[0::2] if x}
    U['pontos'] = {i * 10 for i in ints(r'ITEM_GOODSID=(\d+)', '\n'.join(lines('progress/point_shop.txt')))}
    t = '\n'.join(lines('titles/titles.txt'))
    U['titulo'] = set(ints(r'(?m)^title (\d+)', t))
    U['pet'] = {int(p) * 10 for l in t.split('\n') if l.startswith('pet_group') for p in re.findall(r'(\d+):', l)}
    rw = '\n'.join(lines('progress/attendance.txt') + lines('progress/growth_mission.txt'))
    U['progresso'] = {i * 10 for i in ints(r'RewardItemID=(\d+)', rw)}
    U['progresso'] |= {int(x) * 10 for x in re.findall(r'\{\d+,(\d+),\d+\}', '\n'.join(lines('progress/vip.txt')))}
    d = '\n'.join(l for l in lines('progress/daily_quest.txt') if l.startswith('sub'))
    U['progresso'] |= {int(x) for x in re.findall(r'\{(\d+),\d+,-1,-1,\d+\}', d)}
    g = '\n'.join(l for l in lines('progress/gacha.txt') if l.startswith('gacha_buy'))
    U['gacha'] = {int(x) * 10 for m in re.findall(r'ItemList=\{([^}]*)\}', g) for x in m.split(',')} | {i * 10 for i in ints(r'\{ID=(\d+)', g)}
    U['gacha'] |= {102030}                                   # Seal Breaker Scroll avulso (recompensa do growth)
    U['runa'] = set(ints(r'(?<!_)ItemID=(\d+)', '\n'.join(lines('runes/runes.txt')))) | {1631480}   # + Chase Point
    U['set'] = set()
    for l in lines('sets/sets.txt'):
        hero = re.search(r"name=\S*Hero's_\S*\(Level_\d", l)
        if 'GACHASETITEM' not in l and not hero: continue
        for rx in (r' parts=(\S+)', r'ACCESSORYS=\{([^}]*)\}', r'WEAPON=\{([^}]*)\}'):
            m = re.search(rx, l)
            if m: U['set'] |= {int(x) * 10 for x in m.group(1).split(',') if x.isdigit()}
    return U


def icon_resolver():
    with open(os.path.join(ROOT, 'extracted/script/sameimageindex.lua'), 'rb') as f:
        same = {int(a): int(b) for a, b in re.findall(r'\{\s*(\d+)\s*,\s*(\d+)\s*\}', f.read().decode('cp949', 'replace'))}

    def one(i):
        for suf in ('', '@br', '@us', '@kr'):
            n = 'sbta%03d%s.dds' % (i // 10, suf)
            if depot.exists(n):
                b = depot.get(n)                             # bytes em memoria: nao grava cache no projeto
                if b: return n, b
        return None

    def resolve(i):
        seen = set()
        while i and i not in seen:
            r = one(i)
            if r: return r
            seen.add(i); i = same.get(i)
        return None
    return resolve


def tex(path, im):
    px = im.tobytes(); out = bytearray()
    for j in range(0, len(px), 4):
        r, g, b, a = px[j:j + 4]
        out += struct.pack('<H', ((r >> 4) << 12) | ((g >> 4) << 8) | ((b >> 4) << 4) | (a >> 4))
    with open(path, 'wb') as f: f.write(b'GCT1' + struct.pack('<HHI', im.width, im.height, 1) + bytes(out))


def strings(path):
    S = _br.br('.str')
    ids = set(ints(r'StringID=(\d+)', '\n'.join(lines('progress/daily_quest.txt'))))
    ids |= set(ints(r'DENGEON_NAME=(\d+)', '\n'.join(lines('herodungeon/dungeon_info.txt'))))
    n = 0
    with open(path, 'w', encoding='utf-8', newline='\n') as f:
        f.write('# gerado por tools/sys_icons_export.py: str <id> <texto br sem codigos de cor>\n')
        for i in sorted(ids):
            e = S.get(str(i))
            if not e: continue
            f.write('str %d %s\n' % (i, re.sub(r'#c[0-9A-Fa-f]{6}|#cx', '', e).replace('\n', ' ').strip())); n += 1
    return n


def main():
    ap = argparse.ArgumentParser(); ap.add_argument('--out', default=os.path.join(CV, 'sysitems'))
    out = ap.parse_args().out; os.makedirs(out, exist_ok=True)
    BR = _br.items(); N, T, A, U = X.names(), X.lua_comment_table(), X.attr_table(), collect()
    old = {int(l.split()[1]): l for l in lines('items/items.txt') if l.startswith('item ')}
    ids = sorted(set().union(*U.values()))
    ids = [i for i in ids if i in N and (i not in old or 'icon=- ' in old[i])]
    resolve, place, sheets = icon_resolver(), {}, []

    def pack(which, px):
        cols = 1000 // px; per = cols * cols; seen = {}; cells = []
        for i in which:
            r = resolve(i)
            if not r: continue
            if r[0] not in seen:
                try: ic = Image.open(io.BytesIO(r[1])).convert('RGBA').resize((px, px), Image.LANCZOS)
                except Exception as e: print('icone ilegivel', r[0], e); seen[r[0]] = None; continue
                seen[r[0]] = len(cells); cells.append(ic)
            if seen[r[0]] is not None: place[i] = (len(sheets) + seen[r[0]] // per, seen[r[0]] % per % cols * px, seen[r[0]] % per // cols * px, px)
        for s in range(0, len(cells), per):
            part = cells[s:s + per]; im = Image.new('RGBA', (1000, (len(part) + cols - 1) // cols * px), (0, 0, 0, 0))
            for n, ic in enumerate(part): im.paste(ic, (n % cols * px, n // cols * px))
            sheets.append(im)
    pack([i for i in ids if i in U['carta']], CARD_PX)
    pack([i for i in ids if i not in U['carta']], ITEM_PX)
    for n, im in enumerate(sheets): tex(os.path.join(out, 'icons%d.tex' % n), im)

    with open(os.path.join(out, 'items.txt'), 'w', encoding='utf-8', newline='\n') as f:
        f.write('# gerado por tools/sys_icons_export.py; mesmo formato de converted/items/items.txt. lv=1/price=100 = [EST]\n')
        for i in ids:
            p = place.get(i); ic = 'icon=icons%d.tex u=%d v=%d w=%d h=%d' % (p + (p[3],)) if p else 'icon=- u=0 v=0 w=0 h=0'
            if i in old:
                l = re.sub(r'icon=.*$', ic, old[i])
                f.write((re.sub(r'slot=\S+', 'slot=carta', l) if i in U['carta'] else l) + '\n'); continue
            attr, ko = T.get(i, (-1, '')); ch = next((v for k, v in X.CHARS.items() if k in ko), None)
            sl = 'carta' if i in U['carta'] else 'titulo' if i in U['titulo'] else X.slot_of(N[i], ko)
            if sl not in EQUIP | {'carta', 'titulo'}: sl = 'sistema'
            st = A.get(attr, {}) if sl in EQUIP and attr > 0 else {}
            f.write('item %d %s slot=%s char=%s lv=1 atk=%d def=%d hp=%d crit=%g price=100 %s\n' % (
                i, _br.token(BR.get(i) or N[i]), sl, '-' if ch is None else ch, st.get('ATTACK', 0), st.get('DEFENCE', 0),
                st.get('VITALITY', 0), st.get('CRITICAL_ATTACK', 0), ic))
    ns = strings(os.path.join(out, 'strings.txt'))
    size = sum(os.path.getsize(os.path.join(out, x)) for x in os.listdir(out))
    print(len(ids), 'itens;', len(place), 'com icone;', len(ids) - len(place), 'sem icone;', len(sheets), 'atlas;', ns, 'textos; %.1f MB' % (size / 1e6))
    for k, v in sorted(U.items()): print('  %-10s %4d ids, %4d com nome, %4d com icone novo' % (k, len(v), len(v & N.keys()), len(v & place.keys())))


if __name__ == '__main__':
    main()

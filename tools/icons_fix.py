#!/usr/bin/env python3
"""Preenche icones faltantes (icon=-) nas listas de itens ja exportadas, SEM regerar o resto (preserva ajustes de build/game).
Fonte da arte: Texture/sbta*.kom do usuario via tools/icon_resolve.py (sbta<id/10>, variantes @BR/@US/..., sameimageindex.lua).
 - items/items.txt e sysitems/items.txt: novas celulas vao para <dir>/icons_fix.tex (40x40, 25 colunas); a linha ganha icon=icons_fix.tex u= v=.
 - coordi/cash_items.txt: celulas anexadas ao fim de coordi/cash_icons.tex (a engine le uma folha unica; altura <= 2048).
 - itens sem arte no depot: listados em <dir>/icons_missing.txt (a engine deve nao vende-los: ver tools/shop_prune.py).
Uso: python tools/icons_fix.py [raiz ...]   (padrao: converted e build/game; idempotente)"""
import os, re, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import icon_resolve as R
from PIL import Image
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PX = 40
def write_tex(im, path):
    px = im.convert('RGBA').tobytes(); out = bytearray()
    for j in range(0, len(px), 4):
        r, g, b, a = px[j:j + 4]; out += struct.pack('<H', ((r >> 4) << 12) | ((g >> 4) << 8) | ((b >> 4) << 4) | (a >> 4))
    open(path, 'wb').write(b'GCT1' + struct.pack('<HHI', im.width, im.height, 1) + bytes(out))
def read_tex(path):
    b = open(path, 'rb').read(); w, h, _ = struct.unpack('<HHI', b[4:12]); im = Image.new('RGBA', (w, h))
    px = bytearray()
    for (v,) in struct.iter_unpack('<H', b[12:12 + w * h * 2]): px += bytes(((v >> 12) * 17, ((v >> 8) & 15) * 17, ((v >> 4) & 15) * 17, (v & 15) * 17))
    im.frombytes(bytes(px)); return im
def cell(path):
    try: return Image.open(path).convert('RGBA').resize((PX, PX), Image.LANCZOS)
    except Exception: return None
def _sheet(d, rel, append_to, lines):
    """folha onde anexar: cash_icons.tex (cash) ou <dir>/icons_fix.tex (criada se nao existir).
    So conta o que a lista ainda usa: se a lista foi refeita ou o passo parou no meio, as celulas antigas saem em vez de acumular."""
    fn = append_to or 'icons_fix.tex'; path = os.path.join(d, os.path.dirname(rel), fn)
    base = read_tex(path) if os.path.exists(path) else Image.new('RGBA', (1000, 0), (0, 0, 0, 0))
    used = max([int(m.group(1)) + PX for l in lines for m in [re.search(r' icon=%s u=\d+ v=(\d+) ' % re.escape(fn), l)] if m] + [0])
    return fn, path, base.crop((0, 0, base.width, used)) if used < base.height else base
def _commit(path, base, cells):
    rows = (len(cells) + 24) // 25; first = (base.height // PX) * 25
    out = Image.new('RGBA', (1000, base.height + rows * PX), (0, 0, 0, 0)); out.paste(base, (0, 0))
    for k, c in enumerate(cells): idx = first + k; out.paste(c, (idx % 25 * PX, idx // 25 * PX))
    assert out.height <= 2048; write_tex(out, path)
def fix_list(d, rel, key, append_to=None, prune=False, repoint=False):
    fn = os.path.join(d, rel)
    if not os.path.exists(fn): return 0, []
    L = open(fn, encoding='utf-8').read().split('\n'); cells = []; miss = []; done = {}; dead = set()
    tname, tpath, base = _sheet(d, rel, append_to, L); first = (base.height // PX) * 25
    for n, l in enumerate(L):
        if not l.startswith(key + ' '): continue
        i = int(l.split()[1]); r = R.find(i)
        # icon=-: faltava; icone antigo por palpite (nome/vizinho/tipo) quando o depot tem o mapeamento oficial sameimageindex: refaz (so items/)
        if ' icon=- ' not in l and not (repoint and r and r[1].startswith('same') and 'icon=icons_fix.tex' not in l): continue
        c = cell(r[0]) if r else None
        if c is None: miss.append((i, l.split()[2], l)); dead.add(n); continue
        if r[0] not in done: done[r[0]] = len(cells); cells.append(c)
        idx = first + done[r[0]]
        L[n] = re.sub(r'icon=\S+ u=\d+ v=\d+ w=\d+ h=\d+', 'icon=%s u=%d v=%d w=%d h=%d' % (tname, idx % 25 * PX, idx // 25 * PX, PX, PX), l)
    if cells: _commit(tpath, base, cells)
    if prune and dead: L = [l for n, l in enumerate(L) if n not in dead]   # sem arte: sai da venda (nao do save)
    if cells or (prune and dead): open(fn, 'w', encoding='utf-8', newline='\n').write('\n'.join(L))
    if miss:
        with open(os.path.join(d, os.path.dirname(rel), 'icons_missing.txt'), 'w', encoding='utf-8') as f:
            f.write('# itens sem arte no depot (tools/icons_fix.py). %s\n' % ('removidos da venda; linha original abaixo' if prune else 'mantidos') + ''.join('%d %s\t%s\n' % (i, n, l) for i, n, l in miss))
    return len(cells), miss
ALIAS = {131730: 109980, 156990: 565740}   # [EST] sem arte no depot: contas "gastas" Escarlate/Preta usam a da cor mais proxima (Vermelha gasta / Preta selada)
def alias_icons(d):
    fn = os.path.join(d, 'sysitems', 'items.txt')
    if not os.path.exists(fn): return 0
    L = open(fn, encoding='utf-8').read().split('\n'); donor = {}; n = 0
    for l in L:
        m = re.match(r'item (\d+) .*?(icon=\S+ u=\d+ v=\d+ w=\d+ h=\d+)', l)
        if m and int(m.group(1)) in ALIAS.values(): donor[int(m.group(1))] = m.group(2)
    for k, l in enumerate(L):
        m = re.match(r'item (\d+) ', l)
        if m and int(m.group(1)) in ALIAS and ' icon=- ' in l and ALIAS[int(m.group(1))] in donor:
            L[k] = l.replace('icon=- u=0 v=0 w=0 h=0', donor[ALIAS[int(m.group(1))]]); n += 1
    if n: open(fn, 'w', encoding='utf-8', newline='\n').write('\n'.join(L))
    return n
def retire_unresolved(d):
    """Pacotes de conjunto de roupa (tag=set, ex.: "Pacote Romano") que nao tem arte alguma no depot (nem sbta nem sameimageindex): o exportador
    antigo atribuia icone por vizinhanca/tipo (calca, estandarte...) = icone errado. Saem da loja (nao do save/drops): as linhas vao de
    items/items.txt para sysitems/items.txt (a engine nao vende itens de sysitems) com icon=-, e a lista fica em items/icons_retired.txt."""
    fi = os.path.join(d, 'items', 'items.txt'); fs = os.path.join(d, 'sysitems', 'items.txt')
    if not (os.path.exists(fi) and os.path.exists(fs)): return 0
    keep, moved = [], []
    for l in open(fi, encoding='utf-8').read().split('\n'):
        m = re.match(r'item (\d+) ', l)
        if m and ' tag=set' in l and 'slot=pet' not in l and not R.find(int(m.group(1))): moved.append(re.sub(r'icon=\S+ u=\d+ v=\d+ w=\d+ h=\d+', 'icon=- u=0 v=0 w=0 h=0', l))
        else: keep.append(l)
    if not moved: return 0
    open(fi, 'w', encoding='utf-8', newline='\n').write('\n'.join(keep))
    t = open(fs, encoding='utf-8').read(); open(fs, 'w', encoding='utf-8', newline='\n').write(t.rstrip('\n') + '\n' + '\n'.join(moved) + '\n')
    with open(os.path.join(d, 'items', 'icons_retired.txt'), 'w', encoding='utf-8') as f:
        f.write('# sem arte no depot: fora da loja (movidos para sysitems/items.txt). tools/icons_fix.py\n' + '\n'.join(x.split(' slot=')[0][5:] for x in moved) + '\n')
    return len(moved)
def fix_coordi(d):
    """conjuntos coordi com icon=-1: tenta sbta do id do conjunto e de cada peca (com sameimageindex); anexa a coordi/icons.tex."""
    fn = os.path.join(d, 'coordi', 'coordi.txt'); tp = os.path.join(d, 'coordi', 'icons.tex')
    if not (os.path.exists(fn) and os.path.exists(tp)): return 0
    L = open(fn, encoding='utf-8').read().split('\n'); used = max([int(m.group(1)) for l in L for m in [re.search(r' icon=(\d+)\s*$', l)] if m] + [-1]) + 1
    base = read_tex(tp); cells = []; dead = []
    for k, l in enumerate(L):
        m = re.match(r'set (\d+) .* parts=(\S+) icon=-1\s*$', l)
        if not m: continue
        cand = [int(m.group(1))] + [int(x.split(':')[1]) * 10 for x in m.group(2).split(',')]
        r = next((R.find(i) for i in cand if R.find(i)), None); c = cell(r[0]) if r else None
        if c is None:   # sem arte no depot: miniatura [EST] renderizada das pecas 3D do conjunto
            try:
                import model_thumb as MT; ch = L[k].split()[2]
                c = MT.prt_thumb([os.path.join(d, 'coordi', ch, x.split(':')[1] + '.prt') for x in m.group(2).split(',')], PX)
            except Exception: dead.append(k); continue
        L[k] = re.sub(r'icon=-1\s*$', 'icon=%d' % (used + len(cells)), l); cells.append(c)
    if dead:   # sem arte: sai da loja Visual (nao do save)
        with open(os.path.join(d, 'coordi', 'icons_missing.txt'), 'w', encoding='utf-8') as f: f.write('# conjuntos coordi sem arte no depot, removidos da venda (tools/icons_fix.py)\n' + '\n'.join(L[k] for k in dead) + '\n')
        L = [l for k, l in enumerate(L) if k not in dead]
    if cells or dead:
        need = ((used + len(cells) + 24) // 25) * PX; first = used
        out = Image.new('RGBA', (1000, max(base.height, need)), (0, 0, 0, 0)); out.paste(base, (0, 0))
        for k, c in enumerate(cells): out.paste(c, ((first + k) % 25 * PX, (first + k) // 25 * PX))
        assert out.height <= 2048
        if cells: write_tex(out, tp)
        open(fn, 'w', encoding='utf-8', newline='\n').write('\n'.join(L))
    return len(cells), len(dead)
def add_pets(d):
    """pets (loja de pets): a engine so cria o item slot=pet sem icone; itens de pets ja presentes em items/sysitems/cash nao sao recriados.
    Aqui entram os que faltam, com icone sbta (cartao do pet) ou miniatura renderizada do modelo [EST] quando o depot nao tem sbta."""
    pf = os.path.join(d, 'pets', 'pets.txt'); fn = os.path.join(d, 'items', 'items.txt')
    if not (os.path.exists(pf) and os.path.exists(fn)): return 0
    have = set(); txt = open(fn, encoding='utf-8').read()
    for rel in ('items/items.txt', 'sysitems/items.txt', 'coordi/cash_items.txt'):
        q = os.path.join(d, rel)
        if os.path.exists(q): have |= {int(m) for m in re.findall(r'(?m)^(?:item|cash) (\d+) ', open(q, encoding='utf-8').read())}
    tname, tpath, base = _sheet(d, 'items/items.txt', None, txt.split('\n')); first = (base.height // PX) * 25; cells = []; add = []
    import model_thumb as MT
    for l in open(pf, encoding='utf-8'):
        m = re.match(r'pet (\d+) name=(\S+) item=(\d+)', l)
        if not m or int(m.group(3)) in have: continue
        i = int(m.group(3)); r = R.find(i)
        c = cell(r[0]) if r else MT.pet_thumb(os.path.join(d, 'pets', m.group(1)), PX)
        idx = first + len(cells); cells.append(c); have.add(i)
        add.append('item %d %s slot=pet char=- lv=1 atk=0 def=0 hp=0 crit=0 price=1500 icon=%s u=%d v=%d w=%d h=%d' % (i, m.group(2), tname, idx % 25 * PX, idx // 25 * PX, PX, PX))
    if add:
        _commit(tpath, base, cells); open(fn, 'a', encoding='utf-8', newline='\n').write('\n'.join(add) + '\n')
    return len(add)
if __name__ == '__main__':
    roots = sys.argv[1:] or [os.path.join(ROOT, 'converted'), os.path.join(ROOT, 'build', 'game')]
    for r in roots:
        for rel, key, ap in (('items/items.txt', 'item', None), ('sysitems/items.txt', 'item', None), ('coordi/cash_items.txt', 'cash', 'cash_icons.tex')):
            n, m = fix_list(r, rel, key, ap, prune=(key == 'cash'), repoint=(rel == 'items/items.txt')); print(r, rel, 'celulas', n, 'sem arte', len(m))
        print(r, 'pets adicionados', add_pets(r), 'aliases', alias_icons(r), 'retirados', retire_unresolved(r), 'coordi', fix_coordi(r))

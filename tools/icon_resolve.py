#!/usr/bin/env python3
"""Resolve id de item -> arquivo de icone (sbta) a partir dos KOM do usuario.
Ordem: sbta<id/10>.dds; variantes localizadas (@BR,@US,@KR,@CN...); script/sameimageindex.lua ({id, id_com_mesma_imagem}, ate 3 saltos,
nos dois sentidos). Fallbacks por nome ficam em items_export.same_icon. Uso: import icon_resolve; icon_resolve.find(item_id) -> (caminho, como) | None"""
import os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import depot, glob, struct, zlib
import kom_extract as K
_SB = None
def _sbta_index():
    """indice so dos Texture/sbta*.kom (rapido; depot._scan varre todos os KOM)."""
    global _SB
    if _SB is None:
        _SB = {}
        for p in sorted(glob.glob(os.path.join(depot.GAME, 'Texture', 'sbta*.kom'))):
            with open(p, 'rb') as fh:
                head = fh.read(0x48); hs = struct.unpack_from('<I', head, 0x44)[0]; d = head + fh.read(hs)
            _v, ents, off, _fl = K.read_index(d); pos = off
            for e in ents:
                if e['alg'] == 0: _SB.setdefault(os.path.basename(e['name'].replace('\\', '/')).lower(), []).append((p, pos, e['csize'], e['size']))
                pos += e['csize']
    return _SB
def sbta_path(name):
    dst = os.path.join(depot.GEN, name)
    if os.path.exists(dst) and os.path.getsize(dst) > 0: return dst
    for p, pos, cs, sz in _sbta_index().get(name, []):
        with open(p, 'rb') as fh: fh.seek(pos); raw = fh.read(cs)
        try: data = zlib.decompress(raw)
        except zlib.error: continue
        if len(data) != sz or not any(data[:64]): continue
        os.makedirs(depot.GEN, exist_ok=True)
        with open(dst, 'wb') as fh: fh.write(data)
        return dst
    return None
LOC = ('', '@br', '@us', '@kr', '@cn', '@id', '@th', '@ph')
_SAME = None
def same():
    global _SAME
    if _SAME is None:
        _SAME = {}
        t = open(os.path.join(depot.ROOT, 'extracted/script/sameimageindex.lua'), 'rb').read().decode('cp949', 'replace')
        for a, b in re.findall(r'\{\s*(\d+)\s*,\s*(\d+)\s*\}', t):
            a, b = int(a), int(b); _SAME.setdefault(a, []).append(b); _SAME.setdefault(b, []).append(a)
    return _SAME
def direct(i):
    k = i // 10
    for s in LOC:
        p = sbta_path('sbta%d%s.dds' % (k, s))
        if p: return p
    return None
def find(i):
    p = direct(i)
    if p: return p, 'sbta'
    seen = {i}; fr = [i]
    for _ in range(3):
        nx = []
        for x in fr:
            for y in same().get(x, []):
                if y in seen: continue
                seen.add(y); nx.append(y); p = direct(y)
                if p: return p, 'same:%d' % y
        fr = nx
    return None

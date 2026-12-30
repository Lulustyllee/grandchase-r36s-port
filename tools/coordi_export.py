#!/usr/bin/env python3
"""Roupas Coordi (loja de Cash): conjuntos de CoordiSeasonSetItem.stg ("복장세트" + pecas por personagem) -> converted/coordi/.
coordi.txt: set <id_real> <char> <temporada> name=<nome> parts=<slot:arquivo,...> icon=<n>   |  <char>/<id10>.prt = peca (GCP1)
GCP1: 'GCP1' u32 nv, ni, slot; nv*22 B (<5fBB: xyz uv osso(no) 0); ni*u16; u16 w,h; w*h RGBA4444. icons.tex: grade 40x40, 25 colunas.
Uso: python tools/coordi_export.py [--max
APOS RODAR: python tools/icons_fix.py (icones oficiais via sameimageindex.lua, pets, retirada dos itens sem arte; ver tools/icon_resolve.py). N conjuntos por personagem (padrao 40, os mais recentes de cada temporada alternados)]"""
import os, re, sys, io, struct, argparse
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import chars_export as E, convert as C
from PIL import Image
import numpy as np
SLOT = ["helmet", "jacket", "pants", "gloves", "shoes", "mantle", "weapon", "face", "weapon_hidden"]
KO = {'엘리시스': 0, '리르': 1, '아르메': 2, '라스': 3, '라이언': 4, '로난': 5, '에이미': 6, '진': 7, '지크하트': 8, '마리': 9, '디오': 10, '제로': 11,
      '레이': 12, '루퍼스': 13, '린': 14, '아신': 15, '라임': 16, '에델': 17, '베이가스': 18, '우노': 19}
def slot_of(B):
    if {0, 1, 4} <= B: return 2
    if B <= {2, 3, 5, 6}: return 4
    if B <= {10, 11, 13, 14}: return 3
    if B & {9, 12} or 7 in B: return 1
    if 8 in B: return 0
    return 5
def write_prt(path, m, im, slot):
    im = im.convert("RGBA")
    if im.width > 128 or im.height > 128: im = im.resize((128, 128), Image.LANCZOS)
    a = np.array(im).astype(np.uint16) >> 4; px = ((a[..., 0] << 12) | (a[..., 1] << 8) | (a[..., 2] << 4) | a[..., 3]).astype('<u2')
    with open(path, "wb") as f:
        f.write(b"GCP1" + struct.pack("<III", len(m["V"]), len(m["idx"]), slot))
        for x, y, z, u, v, b in m["V"]: f.write(struct.pack("<5fBB", x, y, z, u, v, b, 0))
        f.write(struct.pack("<%dH" % len(m["idx"]), *m["idx"])); f.write(struct.pack("<HH", im.width, im.height)); f.write(px.tobytes())
def main():
    import _br
    ap = argparse.ArgumentParser(); ap.add_argument("--max", type=int, default=40); a = ap.parse_args()
    names = _br.items()
    E.idx_init(); os.makedirs(E.SCR, exist_ok=True)
    t = open(os.path.join(E.EX, "script", "CoordiSeasonSetItem.stg"), "rb").read().decode("cp949", "replace")
    icons = E.KomIdx("sbta", ["Texture/sbta*.kom"]); groups = {}; season = 0; cur = None
    for l in t.splitlines():
        m = re.search(r"SEASON_NUM\s*=\s*(\d+)", l)
        if m: season = int(m.group(1)); cur = None; continue
        m = re.match(r"\s*(\d+)\s*,?\s*--\s*(.*)", l)
        if not m: continue
        i, n = int(m.group(1)), m.group(2); c = next((v for k, v in KO.items() if re.search(r"[(/]\s*" + k + r"\s*\)?\s*$", n)), None)
        if "세트" in n and c is not None: cur = dict(id=i, char=c, season=season, ko=n, parts=[]); groups.setdefault(c, []).append(cur)
        elif cur and c == cur["char"]: cur["parts"].append(i)
        elif c != (cur or {}).get("char"): cur = None
    print({c: len(g) for c, g in sorted(groups.items())})
    out = os.path.join(E.ROOT, "converted", "coordi"); os.makedirs(out, exist_ok=True); L = ["# tools/coordi_export.py"]; cells = []; tot = 0; bad = {}
    for c in sorted(groups):
        done = 0; seen = set(); g = groups[c]; seas = sorted({x["season"] for x in g})
        by = {s: [x for x in g if x["season"] == s] for s in seas}; order = []
        while any(by.values()):
            for s in seas:
                if by[s]: order.append(by[s].pop())
        for x in order:
            if done >= a.max: break
            if x["id"] in seen: continue
            seen.add(x["id"]); ps = []
            for i in x["parts"]:
                nm = "abta%d" % i; pb, tb = E.MODEL.get(nm + ".p3m"), E.TEXI.get(nm + ".dds")
                if not pb or not tb: continue
                fp = os.path.join(E.SCR, nm + ".p3m"); open(fp, "wb").write(pb)
                try:
                    m = C.parse_p3m(fp); im = Image.open(io.BytesIO(tb)); im.load()
                    if m["nrec"] != m["nn"] - 1 or max(v[5] for v in m["V"]) >= 32 or min(v[5] for v in m["V"]) < 0: raise ValueError("esqueleto")
                except Exception as ex: bad[repr(ex)[:40]] = bad.get(repr(ex)[:40], 0) + 1; continue
                ps.append((i, slot_of({v[5] for v in m["V"]}), m, im))
            if len({p[1] for p in ps} & {0, 1, 2, 3, 4}) < 4: bad["conjunto incompleto"] = bad.get("conjunto incompleto", 0) + 1; continue
            os.makedirs(os.path.join(out, str(c)), exist_ok=True)
            for i, s, m, im in ps: write_prt(os.path.join(out, str(c), "%d.prt" % i), m, im, s)
            ic = -1; b = icons.get("sbta%d.dds" % x["id"]) or icons.get("sbta%d.dds" % ps[0][0])
            if b: ic = len(cells); cells.append(Image.open(io.BytesIO(b)).convert("RGBA").resize((40, 40), Image.LANCZOS))
            nm = names.get(x["id"] * 10) or names.get(ps[0][0] * 10) or "Coordi %d" % x["id"]
            L.append("set %d %d %d name=%s parts=%s icon=%d" % (x["id"] * 10, c, x["season"], _br.token(nm), ",".join("%d:%d" % (s, i) for i, s, _, _ in ps), ic)); done += 1; tot += 1
        print("char", c, "conjuntos", done)
    rows = (len(cells) + 24) // 25; at = Image.new("RGBA", (1000, max(1, rows) * 40))
    for k, im in enumerate(cells): at.paste(im, (k % 25 * 40, k // 25 * 40))
    C.write_tex(at, os.path.join(out, "icons.tex"), 1000)
    open(os.path.join(out, "coordi.txt"), "w", encoding="utf-8").write("\n".join(L) + "\n"); print("total", tot, "descartes", bad)
if __name__ == "__main__": main()

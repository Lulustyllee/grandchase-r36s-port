#!/usr/bin/env python3
"""Layout da Coordi Shop (ui_coordi_shop_scene.stg) -> build/coordi_shop_ref.png + lista de elementos (stdout) para docs/loja_cash.md.
Uso: python tools/coordi_shop_layout.py [stg] [saida.png]   (le extracted/ui_stg e extracted/ui_tex; nao altera ui_flow.py)"""
import os, sys, re
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import _uilib as U, ui_export as X
from stg_ui import load
from PIL import Image, ImageDraw
stg = sys.argv[1] if len(sys.argv) > 1 else "ui_coordi_shop_scene.stg"; png = sys.argv[2] if len(sys.argv) > 2 else os.path.join(U.ROOT, "build", "coordi_shop_ref.png")
r = load(os.path.join(U.ROOT, "extracted", "ui_stg", stg))
els, texts, groups = X.flatten(r)
cv = Image.new("RGBA", (1024, 768), (40, 40, 60, 255)); cache = {}; miss = set(); dr = ImageDraw.Draw(cv)
for e in els:
    if not e["vis"]: continue
    k = e["tex"][11:].lower()
    if k not in cache:
        fn = U.resolve(k); cache[k] = U.load_dds(fn) if fn else None
        if not fn: miss.add(k)
    im = cache[k]
    if im is None: continue
    c = im.crop((int(e["u"]), int(e["v"]), int(e["u"] + e["w"]), int(e["v"] + e["h"])))
    if (e["sw"], e["sh"]) != c.size and e["sw"] > 0 and e["sh"] > 0: c = c.resize((int(e["sw"]), int(e["sh"])))
    cv.alpha_composite(c, (int(e["x"]), int(e["y"]))) if 0 <= e["x"] < 1024 and 0 <= e["y"] < 768 else None
for t in texts:
    if t["vis"]: dr.rectangle((t["x"], t["y"], t["x"] + t["w"], t["y"] + t["h"]), outline=(255, 255, 0, 255)); dr.text((t["x"] + 1, t["y"] + 1), t["id"].split(".")[-1][:14], fill=(255, 255, 0, 255))
os.makedirs(os.path.dirname(png), exist_ok=True); cv.convert("RGB").save(png)
print("# elementos visiveis:", sum(1 for e in els if e["vis"]), "ocultos:", sum(1 for e in els if not e["vis"]), "textos:", len(texts), "tex ausentes:", sorted(miss))
for g in groups: print("group", g["name"], int(g["x"]), int(g["y"]), g["w"], g["h"], g["anc"])
for e in els: print("elem", e["vis"], e["id"].replace("coordi_shop_scene.", ""), e["tex"][11:].lower(), int(e["u"]), int(e["v"]), int(e["w"]), int(e["h"]), "@", int(e["x"]), int(e["y"]), int(e["sw"]), int(e["sh"]))
for t in texts: print("text", t["vis"], t["id"].replace("coordi_shop_scene.", ""), int(t["x"]), int(t["y"]), t["w"], t["h"], t["size"])

#!/usr/bin/env python3
"""Junta converted/fx_hard (objetos dos golpes programados no cliente, tools/hardobj_seed.py) a converted/fx e build/game/fx. Rodar depois de dmgobj_export.py; pode repetir."""
import os, shutil
M = "# --- golpes programados (hardobj_apply.py)\n"; H = "converted/fx_hard"
for r in ("converted/fx", "build/game/fx"):
    for src, dst in (("hardobj.txt", "dmgobj.txt"), ("hardfx.txt", "dmgfx.txt")):
        p = os.path.join(r, dst); t = open(p, encoding="utf-8").read().split(M)[0].rstrip("\n") + "\n"
        have = {l.split()[1] for l in t.split("\n") if len(l.split()) > 1 and l.split()[0] in ("obj", "fx")}
        add = [l for l in open(os.path.join(H, src), encoding="utf-8").read().split("\n") if len(l.split()) > 1 and l.split()[1] not in have]
        open(p, "w", encoding="utf-8").write(t + M + "\n".join(add) + "\n"); print(p, "+", len(add))
    os.makedirs(r + "/mesh", exist_ok=True); n = 0
    for f in os.listdir(H):
        if f.endswith(".tex") and not os.path.exists(os.path.join(r, f)): shutil.copy(os.path.join(H, f), r); n += 1
    for f in os.listdir(H + "/mesh"):
        if not os.path.exists(os.path.join(r, "mesh", f)): shutil.copy(os.path.join(H, "mesh", f), r + "/mesh"); n += 1
    print(r, "arquivos novos", n)

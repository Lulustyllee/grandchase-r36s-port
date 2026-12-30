#!/usr/bin/env python3
"""Gera converted/stages/_mon/shading.txt: tipo CARTOON_* de cada monstro + rampas (CartoonList.lua, VS_CartoonTexture).
  <slug> <CARTOON_principal> scale=<fScale> [also=<outros tipos das demais malhas>]
  ramp <CARTOON_*> r g b r g b      (sombra = media do 1o quarto da linha da textura VS, luz = media do ultimo quarto; 0..1)
Uso: python tools/mon_shading.py"""
import os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from PIL import Image
import stages_export as SE, depot
EX = SE.EX
raw = open(os.path.join(EX, "script", "MonsterTemplate.stg"), "rb").read().decode("cp949", "replace").replace("\r", "")
cl = open(os.path.join(EX, "script", "CartoonList.lua"), "rb").read().decode("cp949", "replace")
vs = cl[cl.find("VS_CartoonTexture"):cl.find("FP_CartoonTexture")]
ramps = {m.group(2).upper(): m.group(1) for m in re.finditer(r'"([^"]+\.dds)"\s*,\s*--\s*(CART\w+)', vs, re.I)}
ramps["CARTOON_MONSTER_SUPER"] = ramps.get("CARTTON_MONSTER_SUPER", "")
def ramp(tex):
    p = depot.path(tex) if tex else None
    if not p: return None
    a = np.array(Image.open(p).convert("RGB")).astype(float)[0] / 255; q = max(1, len(a) // 4)
    return list(a[:q].mean(0)) + list(a[-q:].mean(0))
T = SE.templates(); used = {}; lines = []
for m in re.finditer(r"\n\t\{\s*\n\t\tID\s*=\s*(\d+),(.*?)\n\t\},", raw, re.S):
    mid = int(m.group(1)); b = m.group(2)
    if mid not in T or not T[mid]["meshes"] or T[mid]["npc"]: continue
    slug = SE.mon_slug(mid)
    if not os.path.exists(os.path.join(SE.MONDIR, slug + ".json")): continue
    mm = re.search(r"\bMesh\s*=\s*\{", b); seg = b[mm.start():] if mm else ""
    ty = []
    for e in re.finditer(r'\{\s*"([^"]+\.p3m)"\s*,\s*"([^"]+)"\s*,\s*(\w+)([^}]*)\}', seg, re.I):
        if re.search(r"MOTION|BONEID", e.group(4)): continue
        ty.append(e.group(3).upper())
    if not ty: ty = ["CARTOON_NORMAL"]
    for t in ty: used[t] = 1
    also = sorted(set(ty[1:]) - {ty[0]})
    lines.append("%s %s scale=%g%s" % (slug, ty[0], T[mid]["scale"], (" also=" + ",".join(also)) if also else ""))
out = ["# <monstro> <CARTOON_*> scale=<fScale> [also=...]   |   ramp <CARTOON_*> sombra(r g b) luz(r g b)  (0..1; tipos sem rampa = NORMAL)"]
out += sorted(lines)
for t in sorted(used):
    r = ramp(ramps.get(t))
    if r is None: r = ramp(ramps["CARTOON_NORMAL"]); note = "  # indefinido/sem textura VS no depot: usa NORMAL"
    else: note = ""
    out.append("ramp %s %s%s" % (t, " ".join("%.3f" % x for x in r), note))
open(os.path.join(SE.MONDIR, "shading.txt"), "w").write("\n".join(out) + "\n")
print(len(lines), "monstros;", len(used), "tipos")

#!/usr/bin/env python3
"""Efeito visual dos BUFFS ativos (auras, escudos, armaduras...), lido de BuffInfo.stg (campo Particle).
Rodar depois de skillfx_export.py, dmgobj_export.py e status_export.py; antes de fx_names.py. Pode repetir.
  fx/buffp.txt    buffp <id skill> <lv> <EGC> <particula> <ponto do corpo> <x px> <y px>
  fx/bufffx.txt   sequencias que ainda nao estavam nos outros arquivos de particulas"""
import os, re, sys, glob, shutil
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0, os.path.join(ROOT, "tools"))
import particles_export as PE
rd = lambda *p: re.sub(r"--\[\[.*?\]\]|--[^\n]*", "", open(os.path.join(ROOT, *p), "rb").read().decode("cp949", "replace"), flags=re.S)
B = rd("extracted", "script", "BuffInfo.stg"); PART = {}
def blk(s, i):
    d = 1; j = i
    while d and j < len(s): d += (s[j] == "{") - (s[j] == "}"); j += 1
    return s[i:j - 1]
for m in re.finditer(r"BuffInfo\s*\[\s*(EGC_\w+)\s*\]\s*=\s*\{", B):
    b = blk(B, m.end()); q = re.search(r"(?<!\w)Particle\s*=\s*\{", b)
    if q: PART[m[1]] = [(x[1].strip().rstrip("/"), x[3], float(x[4]), float(x[5])) for x in re.finditer(r'\{\s*"([^"]+)"\s*,\s*(-?[\d.]+)\s*,\s*(\w+)\s*,\s*(-?[\d.]+)\s*,\s*(-?[\d.]+)', blk(b, q.end()))]
# a linha do skillfx cita o EGC da regra; nestas o visual do original esta em outro EGC aplicado junto (Lime2Script.stg / LimeScript.stg)
VIS = {1519: "EGC_EFFECT_LIME2_SELF_AURA_OFFENSE", 1523: "EGC_EFFECT_LIME2_SELF_AURA_MOVE", 1527: "EGC_EFFECT_LIME2_SELF_AURA_DEFFENCE",
       1002: "EGC_EFFECT_LIME_OFFENSE_AURA_MP_DOWN", 993: "EGC_EFFECT_LIME_DEFENSE_AURA_MP_DOWN", 998: "EGC_EFFECT_LIME_ASSITANT_AURA_EFFECT"}
GRP = {}
SEQ = {}
for p in PE.ktp_files():
    for e in PE.parse_ktp(PE.rd(p)): SEQ.setdefault(e["name"], []).append(e)
LOW = {k.lower(): k for k in SEQ}
out = ["# gerado por tools/bufffx_export.py a partir de BuffInfo.stg"]; need = []; sem = set(); ok = set(); falta = set()
def put(tag, e):
    for n, t, x, y in PART[e]:
        k = n if n in SEQ else LOW.get(n.lower())
        if not k: falta.add(n); continue
        out.append("buffp %s %s %s %s %.5g %.5g" % (tag, e, k.replace(" ", "_"), t.replace("EPT_", ""), x * 320, y * 320)); need.append(k)
seen = set()
for l in open(os.path.join(ROOT, "converted", "skillfx", "skillfx.txt"), encoding="utf-8"):
    w = l.split()
    if len(w) < 3 or w[0] != "fx" or "trig=passive" in w: continue
    kv = dict(x.split("=", 1) for x in w[2:] if "=" in x); i = int(w[1])
    if float(kv.get("dur", 0) or 0) <= 0 or "tgt" in kv and kv.get("trig") == "castof" and False: continue
    e = VIS.get(i) or GRP.get(kv.get("grp")) or kv.get("ref", ""); t = "%d %s" % (i, kv.get("lv", "1"))
    if (t, e) in seen: continue
    seen.add((t, e))
    if PART.get(e): put(t, e); ok.add(i)
    else: sem.add("%d:%s" % (i, e))
have = set()
for f in glob.glob(os.path.join(ROOT, "converted", "fx", "*fx*.txt")):
    if os.path.basename(f) in ("bufffx.txt",): continue
    for l in open(f, encoding="latin-1"):
        if l.startswith("fx "): have.add(l.split(" tex=")[0][3:].strip())
fx = [t for s in dict.fromkeys(need) if s not in have and s.replace(" ", "_") not in have for t in (PE.fx_line(e) for e in SEQ[s]) if t]
for o in ("converted", os.path.join("build", "game")):
    D = os.path.join(ROOT, o, "fx"); open(D + "/buffp.txt", "w", encoding="utf-8", newline="\n").write("\n".join(out) + "\n"); open(D + "/bufffx.txt", "w", encoding="utf-8", newline="\n").write("\n".join(fx) + "\n")
tx = {m[1] for l in fx for m in [re.search(r"tex=(\S+)", l)] if m}
for t in tx:
    a, b = (os.path.join(ROOT, o, "fx", t) for o in ("converted", "build/game"))
    if os.path.exists(a) and not os.path.exists(b): shutil.copyfile(a, b)
print("skills com visual", len(ok), "| linhas", len(out) - 1, "| fx novas", len(fx), "| texturas ausentes", [t for t in tx if not os.path.exists(os.path.join(ROOT, "build/game/fx", t))], "| particulas sem definicao", sorted(falta))
print("sem particula no original:", len(sem), sorted(sem)[:60])

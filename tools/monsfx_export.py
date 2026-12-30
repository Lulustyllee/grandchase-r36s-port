#!/usr/bin/env python3
"""Sons dos scripts de monstro (PlaySound(id) em extracted/ai) -> sound/monsfx.txt ("<id> <arquivo>") + sound/cs/*.wav (converted/ e build/game/)."""
import os, re, sys, glob, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import chars_export as CE
ROOT = CE.ROOT
s = CE.rd(os.path.join(CE.EX, "script", "sound.stg")); D = dict(re.findall(r'ID\s*=\s*"(\w+)"\s*,\s*FILENAME\s*=\s*"([^"]+)"', s)); K = {}
for l in open(os.path.join(ROOT, "build", "kom_index.txt"), encoding="utf-8", errors="replace"):
    p = l.rstrip("\n").split(" | ")
    if len(p) == 2 and p[1].lower().endswith((".wav", ".ogg")): K.setdefault(p[1].lower(), p[0].replace("\\", "/"))
ids = set()
for f in glob.glob(os.path.join(ROOT, "extracted", "ai", "*.lua")):
    ids |= set(re.findall(rb"PlaySound\w*\s*\(\s*(\d+)", open(f, "rb").read()))
L = []; by = collections.defaultdict(set); miss = 0
for i in sorted(int(x) for x in ids):
    f = D.get(str(i)); r = None
    if f:
        b, _, e = f.lower().rpartition("."); r = next((x for x in (b + "@br." + e, f.lower(), b + "@kr." + e, b + "@us." + e) if x in K), None)
    if not r: miss += 1; continue
    L.append("%d %s" % (i, r.replace(" ", "_"))); by[K[r]].add(r)
tot = n = 0
for kom, fs in by.items():
    rel = kom.split("game_data/", 1)[-1]; I = CE.KomIdx("snd_" + re.sub(r"\W", "_", rel), [rel])
    for f in fs:
        b = I.get(f)
        if not b: continue
        n += 1; tot += len(b)
        for o in ("converted", "build/game"): open(os.path.join(ROOT, o, "sound", "cs", f.replace(" ", "_")), "wb").write(b)
for o in ("converted", "build/game"): open(os.path.join(ROOT, o, "sound", "monsfx.txt"), "w", newline="\n").write("\n".join(L) + "\n")
print("ids", len(ids), "sem som", miss, "arquivos", n, tot >> 20, "MB")

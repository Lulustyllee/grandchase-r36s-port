#!/usr/bin/env python3
"""Sons da pose de vitoria: acrescenta "snd <tag> win <frame> <arquivo>" a sound/charsfx.txt (converted/ e build/game/) e copia os .wav. Pode rodar de novo."""
import os, re, sys, glob, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import chars_export as CE, particles_export as PE, charsfx_export as X
R = CE.ROOT; s = CE.rd(os.path.join(CE.EX, "script", "sound.stg")); D = dict(re.findall(r'ID\s*=\s*"(\w+)"\s*,\s*FILENAME\s*=\s*"([^"]+)"', s)); K = {}
for l in open(os.path.join(R, "build", "kom_index.txt"), encoding="utf-8", errors="replace"):
    p = l.rstrip("\n").split(" | ")
    if len(p) == 2 and p[1].lower().endswith((".wav", ".ogg")): K.setdefault(p[1].lower(), p[0].replace("\\", "/"))
def res(i):
    f = D.get(i)
    if not f: return None
    b, _, e = f.lower().rpartition("."); return next((x for x in (b + "@br." + e, f.lower(), b + "@kr." + e, b + "@us." + e) if x in K), None)
PE.CALL = X.SND; L = []; use = set()
for p in sorted(glob.glob(os.path.join(R, "converted", "moves", "*_win.txt"))):
    tag = os.path.basename(p)[:-8]; mid = re.search(r"MID_\w+", open(p, encoding="utf-8").read())[0]; F = CE.script_funcs(int(tag.split("_")[0]))[0]
    if mid not in F: continue
    for fr, sid, fn, args, who in PE.frames_calls(F[mid][1]):
        f = res(sid)
        if f and "snd %s win %d %s" % (tag, fr, f.replace(" ", "_")) not in L: L.append("snd %s win %d %s" % (tag, fr, f.replace(" ", "_"))); use.add(f)
by = collections.defaultdict(list); n = 0
for f in use: by[K[f]].append(f)
for base in ("converted", os.path.join("build", "game")): os.makedirs(os.path.join(R, base, "sound", "cs"), exist_ok=True)
for kom, fs in by.items():
    rel = kom.split("game_data/", 1)[-1]; I = CE.KomIdx("snd_" + re.sub(r"\W", "_", rel), [rel])
    for f in fs:
        b = I.get(f)
        if not b: continue
        n += 1
        for base in ("converted", os.path.join("build", "game")): open(os.path.join(R, base, "sound", "cs", f.replace(" ", "_")), "wb").write(b)
for base in ("converted", os.path.join("build", "game")):
    p = os.path.join(R, base, "sound", "charsfx.txt"); old = [l for l in open(p, encoding="utf-8").read().split("\n") if l and not re.match(r"snd \S+ win ", l)]
    open(p, "w", encoding="utf-8", newline="\n").write("\n".join(old + L) + "\n")
print(len(L), "linhas,", n, "arquivos")

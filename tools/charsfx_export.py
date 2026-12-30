#!/usr/bin/env python3
"""Sons e vozes dos golpes por frame, dos Player:PlaySound(id) dos scripts + script/sound.stg (id -> arquivo).
Saida: converted/sound/charsfx.txt ("snd <char>[_<job>] <atk|player_skN.bin> <frame> <arquivo>") e converted/sound/cs/*.wav (voz @br preferida)."""
import os, re, sys, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import chars_export as CE, combat_export as CB, particles_export as PE
ROOT = CE.ROOT; OUT = os.path.join(ROOT, "converted", "sound")
SND = re.compile(r'(Player):(PlaySound(?:ForCharIndex)?)\s*\(\s*"?(\d+)"?\s*([^()]*)\)')

def main():
    s = CE.rd(os.path.join(CE.EX, "script", "sound.stg")) if hasattr(CE, "EX") else ""
    D = dict(re.findall(r'ID\s*=\s*"(\w+)"\s*,\s*FILENAME\s*=\s*"([^"]+)"', s)); K = {}
    for l in open(os.path.join(ROOT, "build", "kom_index.txt"), encoding="utf-8", errors="replace"):
        p = l.rstrip("\n").split(" | ")
        if len(p) == 2 and p[1].lower().endswith((".wav", ".ogg")): K.setdefault(p[1].lower(), p[0].replace("\\", "/"))
    def res(i):
        f = D.get(i)
        if not f: return None
        b, _, e = f.lower().rpartition(".")
        return next((x for x in (b + "@br." + e, f.lower(), b + "@kr." + e, b + "@us." + e) if x in K), None)
    n2i = CE.load_enum(); i2n = collections.defaultdict(list)
    for n, i in n2i.items(): i2n[i].append(n)
    PE.CALL = SND; lines = []; use = {}
    def emit(key, an, body):
        seen = set()
        for fr, sid, fn, args, who in PE.frames_calls(body):
            f = res(sid)
            if f and (fr, f) not in seen: seen.add((fr, f)); use[f] = 1; lines.append("snd %s %s %d %s" % (key, an, fr, f.replace(" ", "_")))
    for c in range(20):
        F = CE.script_funcs(c)[0]
        for j in range(4):
            key = str(c) if j == 0 else "%d_%d" % (c, j); cp = os.path.join(ROOT, "converted", "chars", key, "char.txt")
            if not os.path.exists(cp): continue
            T = CE.load_template(c, j)
            if not T: continue
            for an, mid in CB.motion_ids(T, n2i, c, j).items():
                b = next((F[n][1] for n in i2n.get(mid, []) if n in F), None)
                if b and an not in ("idle", "walk"): emit(key, an, b)
            t = CE.nocomment(CE.rd(os.path.join(CE.PT, "playertemplate%d_%d.lua" % (c, j)))); m = re.search(r"\bSound\s*=\s*\{([^}]*)\}", t)
            for k, v in (re.findall(r"(\w+)\s*=\s*(\d+)", m.group(1)) if m else []):      # gritos de dano/queda/morte e ao levantar
                r = {"AH": "hit", "AHH": "down", "AHHH": "die", "STAND": "stand"}.get(k); f = res(v) if r else None
                if f: use[f] = 1; lines.append("snd %s %s 0 %s" % (key, r, f.replace(" ", "_")))
            done = set()
            for l in open(cp, encoding="utf-8"):
                m = re.match(r"skillatk .*? anim=(\S+) .*? mid=(MID_\w+)", l)
                if m and m.group(1) not in done and m.group(2) in F: done.add(m.group(1)); emit(key, m.group(1), F[m.group(2)][1])
    d = os.path.join(OUT, "cs"); os.makedirs(d, exist_ok=True); by = collections.defaultdict(list)
    for f in use: by[K[f]].append(f)
    tot = 0; bad = 0
    for kom, fs in sorted(by.items()):
        rel = kom.split("game_data/", 1)[-1]; I = CE.KomIdx("snd_" + re.sub(r"\W", "_", rel), [rel])
        for f in fs:
            b = I.get(f)
            if not b: bad += 1; continue
            open(os.path.join(d, f.replace(" ", "_")), "wb").write(b); tot += len(b)
    open(os.path.join(OUT, "charsfx.txt"), "w", encoding="utf-8", newline="\n").write("\n".join(lines) + "\n")
    print("sons: %d linhas, %d arquivos (%d MB), %d sem dados" % (len(lines), len(use), tot >> 20, bad))
if __name__ == "__main__": main()

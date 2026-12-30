#!/usr/bin/env python3
"""Regras de som -> sound/sndrules.txt (converted/ e build/game/), arquivo NOVO ao lado de charsfx.txt; copia so os .wav que faltam em sound/cs.
  ev <evento> <arquivo>                         sons gerais que o jogo toca por id fixo (moeda, bau, critico, chefe caido, portal, tremor...)
  buf <arquivo> <n>                             copias simultaneas (BUFFER_COUNT do sound.stg; sem linha = 10)
  voz <char>[_job] <ah|ahh|ahhh|stand|atk> <arq...>   gritos do personagem (tabela Sound do template), com repeticao = peso do sorteio
  rnd <char>[_job] <anim> <frame> <arq:peso...> sorteio entre variantes ("-" = nenhum); o 1o arquivo e a chave da linha em charsfx.txt
  uma <char>[_job] <anim> <frame> <arquivo>     nao toca se ja estiver tocando (3o argumento true no script)"""
import os, re, sys, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import chars_export as CE, combat_export as CB, particles_export as PE
R = CE.ROOT; s = CE.rd(os.path.join(CE.EX, "script", "sound.stg")); K = {}; D = {}; BUF = {}
for m in re.finditer(r'ID\s*=\s*"(\w+)"\s*,\s*FILENAME\s*=\s*"([^"]+)"([^\n]*)', s):
    D[m[1]] = m[2]; b = re.search(r"BUFFER_COUNT\s*=\s*(\d+)", m[3])
    if b: BUF[m[1]] = int(b[1])
for l in open(os.path.join(R, "build", "kom_index.txt"), encoding="utf-8", errors="replace"):
    p = l.rstrip("\n").split(" | ")
    if len(p) == 2 and p[1].lower().endswith((".wav", ".ogg")): K.setdefault(p[1].lower(), p[0].replace("\\", "/"))
def res(i):
    f = D.get(str(i))
    if not f: return None
    b, _, e = f.lower().rpartition("."); r = next((x for x in (b + "@br." + e, f.lower(), b + "@kr." + e, b + "@us." + e) if x in K), None)
    if r: use[r] = 1
    return r
use = {}; L = []; us = lambda f: f.replace(" ", "_")
EV = [("coin_new", 991020), ("coin_long", 991021), ("coin_get", 991023), ("item_new", 991026), ("crit", "critical_attack"), ("boss_defeat", 88), ("quake", 47), ("portal_in", 609), ("jumppad", 608),
      ("thud", 49), ("result_win", 89), ("result_lose", 90), ("mission_done", 1392), ("result_pop", 991025), ("result_count", "Dungeon_Result_Score"), ("rank_up", 972014)]
for n, i in EV:
    f = res(i)
    if f: L.append("ev %s %s" % (n, us(f)))
    else: print("sem arquivo:", n, i)
bl = {}
for i, n in BUF.items():
    f = res(i)
    if f: bl[us(f)] = n; use.pop(f, None)
L += ["buf %s %d" % kv for kv in sorted(bl.items())]
CALL = re.compile(r'Player:PlaySound(?:ForCharIndex)?\s*\(\s*"?(\d+)"?\s*([^()]*)\)')
RNG = re.compile(r"rand\s*=\s*math\.random\(\s*(\d+)\s*(?:,\s*(\d+)\s*)?\)")
def calls(body):
    """(frame, id, args, faixa do rand, valores aceitos do rand ou None); mesmo percurso de particles_export.frames_calls."""
    st = []; out = []; rg = (0, 1)
    for line in body.splitlines():
        t = line.strip(); m = re.match(r"(?:else)?if\b(.*)\bthen\b", t); g = RNG.search(t)
        if g: a, b = int(g[1]), g[2]; rg = (a, int(b)) if b else (1, a)
        if t.startswith("elseif"):
            if st: st[-1] = m[1] if m else ""
        elif m: st.append(m[1])
        elif re.match(r"(for|while)\b.*\bdo\b", t) or re.match(r"function\b", t): st.append("")
        elif re.match(r"else\b", t) and st: st[-1] = "" if not st[-1].startswith("\0") else st[-1]
        fr = 0; ok = None
        for c in st:
            q = re.search(r"iFrame\s*(==|>=|>)\s*(\d+)", c)
            if q: fr = int(q[2]) + (q[1] == ">")
            if re.search(r"\brand\b", c):
                e = re.sub(r"[^\w\s=<>~()]", "", c).replace("~=", "!=")
                try: ok = {v for v in range(rg[0], rg[1] + 1) if eval(e, {"__builtins__": {}}, {"rand": v})}
                except Exception: ok = None
        for i, a in CALL.findall(t): out.append((fr, i, a, rg, ok))
        for _ in re.findall(r"\bend\b", re.sub(r'"[^"]*"', "", t)):
            if st: st.pop()
    return out
nr = nu = 0
def emit(key, an, body):
    global nr, nu
    grp = collections.OrderedDict()
    for fr, i, a, rg, ok in calls(body):
        f = res(i)
        if not f: continue
        if re.search(r",\s*\d+\s*,\s*true", a): L.append("uma %s %s %d %s" % (key, an, fr, us(f))); nu += 1
        n = rg[1] - rg[0] + 1
        if re.search(r"\+\s*rand", a):
            o = collections.OrderedDict()
            for v in range(rg[0], rg[1] + 1):
                x = res(int(i) + v); x = us(x) if x else "-"; o[x] = o.get(x, 0) + 1
            if us(f) not in o: o = collections.OrderedDict([(us(f), 0)] + list(o.items()))
            L.append("rnd %s %s %d %s" % (key, an, fr, " ".join("%s:%d" % kv for kv in sorted(o.items(), key=lambda kv: kv[0] != us(f))))); nr += 1
        elif ok is not None and len(ok) < n:
            g = grp.setdefault((fr, rg), []); g.append((us(f), len(ok)))
    for (fr, rg), g in grp.items():
        n = rg[1] - rg[0] + 1; t = sum(w for _, w in g); o = collections.OrderedDict()
        for f, w in g: o[f] = o.get(f, 0) + w
        if t < n: o["-"] = n - t
        L.append("rnd %s %s %d %s" % (key, an, fr, " ".join("%s:%d" % kv for kv in o.items()))); nr += 1
n2i = CE.load_enum(); i2n = collections.defaultdict(list); nv = 0
for n, i in n2i.items(): i2n[i].append(n)
for c in range(20):
    F = CE.script_funcs(c)[0]
    for j in range(4):
        key = str(c) if j == 0 else "%d_%d" % (c, j); cp = os.path.join(R, "converted", "chars", key, "char.txt")
        if not os.path.exists(cp): continue
        T = CE.load_template(c, j)
        if not T: continue
        t = CE.nocomment(CE.rd(os.path.join(CE.PT, "playertemplate%d_%d.lua" % (c, j)))); m = re.search(r"\bSound\s*=\s*\{([^}]*)\}", t)
        V = {k: v for k, v in re.findall(r"(\w+)\s*=\s*(-?\d+)", m[1])} if m else {}
        g = lambda *ks: [us(f) for f in (res(V[k]) for k in ks if V.get(k, "-1") != "-1") if f]
        for slot, ks in (("ah", ("AH", "AH2", "AH3", "AH4")), ("ahh", ("AHH",)), ("ahhh", ("AHHH",)), ("stand", ("STAND", "STAND_EX")), ("atk", ("ATK0", "ATK1", "ATK2", "ATK3", "ATK4"))):
            f = g(*ks)
            if f: L.append("voz %s %s %s" % (key, slot, " ".join(f))); nv += 1
        for an, mid in CB.motion_ids(T, n2i, c, j).items():
            b = next((F[n][1] for n in i2n.get(mid, []) if n in F), None)
            if b and an not in ("idle", "walk"): emit(key, an, b)
        done = set()
        for l in open(cp, encoding="utf-8"):
            m = re.match(r"skillatk .*? anim=(\S+) .*? mid=(MID_\w+)", l)
            if m and m[1] not in done and m[2] in F: done.add(m[1]); emit(key, m[1], F[m[2]][1])
by = collections.defaultdict(list); tot = n = 0
for base in ("converted", os.path.join("build", "game")): os.makedirs(os.path.join(R, base, "sound", "cs"), exist_ok=True)
for f in use:
    if any(not os.path.exists(os.path.join(R, b, "sound", "cs", us(f))) for b in ("converted", os.path.join("build", "game"))): by[K[f]].append(f)
for kom, fs in sorted(by.items()):
    rel = kom.split("game_data/", 1)[-1]; I = CE.KomIdx("snd_" + re.sub(r"\W", "_", rel), [rel])
    for f in fs:
        b = I.get(f)
        if not b: print("sem dados:", f); continue
        n += 1; tot += len(b)
        for base in ("converted", os.path.join("build", "game")):
            o = os.path.join(R, base, "sound", "cs", us(f))
            if not os.path.exists(o): open(o, "wb").write(b)
L = list(collections.OrderedDict.fromkeys(L))
for base in ("converted", os.path.join("build", "game")): open(os.path.join(R, base, "sound", "sndrules.txt"), "w", encoding="utf-8", newline="\n").write("\n".join(L) + "\n")
print("eventos %d, copias %d, vozes %d, sorteios %d, sem repetir %d; %d .wav novos (%d KB)" % (sum(l[:3] == "ev " for l in L), len(bl), nv, sum(l[:4] == "rnd " for l in L), sum(l[:4] == "uma " for l in L), n, tot >> 10))

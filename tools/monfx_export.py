#!/usr/bin/env python3
"""Efeitos chamados pelos scripts de monstro (extracted/ai) que nao estao em fx.txt -> fx/monfx.txt + texturas; e ossos usados por
AddTraceParticleToBone/DieToClear/ToChildMeshBone -> stages/_mon/bones.txt: "<slug> <no>:<osso exportado>:<x>:<y>:<z> ...".
Uso: python tools/monfx_export.py [fx|bones]  (depois rode fx_names.py). Pode repetir."""
import collections, glob, os, re, shutil, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import chars_export as CE, particles_export as PE
ROOT = CE.ROOT; what = sys.argv[1] if len(sys.argv) > 1 else "all"
CALLS = re.compile(r':\s*(\w*Particle\w*|SetShieldEffect)\s*\(([^()]*(?:\([^()]*\)[^()]*)*)\)')
def scripts():
    for f in sorted(glob.glob(os.path.join(ROOT, "extracted", "ai", "AI_*.lua"))): yield os.path.basename(f)[:-4], CE.nocomment(CE.rd(f))
def fx():
    seqs = {}
    for p in PE.ktp_files():
        for e in PE.parse_ktp(PE.rd(p)): seqs.setdefault(e["name"], []).append(e)
    low = {k.lower(): k for k in seqs}
    names = set(); lost = collections.Counter()
    for ai, t in scripts():
        for m in CALLS.finditer(t):
            q = re.findall(r'"([^"]+)"', m[2])
            for n in q[1:2] if "ChildMesh" in m[1] else q: names.add(n)
    # nomes montados em variavel / tabela: qualquer texto do script que seja nome de sequencia
        for n in re.findall(r'"([^"\n]{4,80})"', t):
            if n in seqs: names.add(n)
    have = {l.split()[1] for l in open(os.path.join(ROOT, "converted", "fx", "fx.txt"), encoding="utf-8", errors="replace") if l.startswith("fx ")}
    L = []; nt = 0; miss = 0; ok = 0
    for n in sorted(names):
        if n.replace(" ", "_") in have: continue
        k = n if n in seqs else low.get(n.lower())
        if not k: lost[n] += 1; continue
        done = False
        for e in seqs[k]:
            e = dict(e); e["name"] = n; ln = PE.fx_line(e)
            if ln: L.append(ln); done = True
            else: miss += 1
        ok += done
    for o in ("converted", "build/game"): open(os.path.join(ROOT, o, "fx", "monfx.txt"), "w", encoding="utf-8", newline="\n").write("\n".join(L) + "\n")
    for t in {re.search(r"tex=(\S+)", l)[1] for l in L}:
        a, b = (os.path.join(ROOT, o, "fx", t) for o in ("converted", "build/game"))
        if os.path.exists(a) and not os.path.exists(b): shutil.copyfile(a, b); nt += 1
    print("sequencias novas", ok, "emissores", len(L), "sem textura", miss, "texturas copiadas", nt, "nomes inexistentes no jogo", len(lost), sorted(lost)[:12])
def bones():
    import stages_export as SE, convert as C
    use = collections.defaultdict(set)
    for ai, t in scripts():
        for m in CALLS.finditer(t):
            if "Bone" not in m[1] and "DieToClear" not in m[1]: continue
            a = [x.strip() for x in m[2].split(",")]
            i = 2 if "ChildMesh" in m[1] else 2
            try: b = int(float(a[i]))
            except (ValueError, IndexError): use[ai.lower()] |= set(range(40)); continue
            if b >= 0: use[ai.lower()].add(b)
    L = []; T = SE.templates(); bad = 0; done = set(); D = os.path.join(ROOT, "build", "game", "stages", "_mon")
    for mid, tp in T.items():
        ai = os.path.splitext(tp["ai"] or "")[0].lower()
        if ai not in use or not tp["meshes"]: continue
        s = SE.mon_slug(mid)
        if s in done or not os.path.exists(os.path.join(D, s + ".bin")): continue
        done.add(s)
        try:
            mdl = SE.mon_model(tp, {}, [], s); sh = {}; tot = mdl["nn"]
            for a, _b, _h, _n in mdl["att"]: sh[a] = tot; tot += SE._parse_orig(a)["nn"]
            SE._CTX["att"] = [(a, h) for a, _b, h, _n in mdl["att"]]; SE._CTX["shift"] = sh
            par, off = C.skeleton(C.parse_p3m(mdl["good"][0][0])); V = set()
            for a in [g[0] for g in mdl["good"]] + [x[0] for x in mdl["att"]]: V |= {v[5] for v in C.parse_p3m(a)["V"]}
        except Exception as e: bad += 1; print(s, repr(e)[:90]); continue
        finally: SE._CTX["att"] = []; SE._CTX["shift"] = {}
        used = sorted(V); rm = {b: i for i, b in enumerate(used)}; nn = len(par); I = ((1, 0, 0), (0, 1, 0), (0, 0, 1))
        import struct
        h = open(os.path.join(D, s + ".bin"), "rb").read(16); nb = struct.unpack_from("<I", h, 12)[0]
        if nb != len(used): bad += 1; print(s, "ossos", nb, len(used)); continue
        W = C.pose_world(par, off, (0, 0.0, [I] * nn)); o = []
        for b in sorted(use[ai]):
            if b >= nn: continue
            p = b
            while p >= 0 and p not in rm: p = par[p]
            if p < 0: p = next((c for c in used if c > b), used[0])
            o.append("%d:%d:%.4f:%.4f:%.4f" % (b, rm[p], *W[b][1]))
        if o: L.append(s + " " + " ".join(o))
    for o in ("converted", "build/game"): open(os.path.join(ROOT, o, "stages", "_mon", "bones.txt"), "w", newline="\n").write("\n".join(L) + "\n")
    print("modelos com ossos", len(L), "falhas", bad)
if what in ("fx", "all"): fx()
if what in ("bones", "all"): bones()

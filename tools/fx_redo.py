#!/usr/bin/env python3
"""Refaz as linhas `fx` de todos os arquivos ja exportados com a fx_line atual (mesma textura e nome). Uso: fx_redo.py [build/game converted]"""
import collections, glob, os, re, struct, sys, zlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import particles_export as PE
S = {}
def size(name):      # so o cabecalho do dds; nao regrava textura
    k = name.lower()
    if k not in S:
        r = PE.tex_index().get(k); S[k] = None
        if r:
            with open(r[0], "rb") as fh: fh.seek(r[1]); h = zlib.decompressobj().decompress(fh.read(min(r[2], 4096)), 64)
            H, W = struct.unpack_from("<2I", h, 12); S[k] = ("@", W, H)
    return S[k]
PE.tex_file = size
seqs = collections.defaultdict(list)
for p in PE.ktp_files():
    for e in PE.parse_ktp(PE.rd(p)): seqs[e["name"].replace(" ", "_")].append(e)
low = {k.lower(): k for k in seqs}
for R in sys.argv[1:] or ["build/game", "converted"]:
    fs = [p for d in ("fx", "agit/fx", "clima/fx", "gobj", "mounts", "rank") for p in glob.glob(R + "/" + d + "/*.txt")]
    for p in fs:
        T = open(p, encoding="utf-8", errors="surrogateescape", newline="").read()
        if not re.search(r"(?m)^fx \S+ tex=", T): continue
        L = T.split("\n"); by = collections.OrderedDict(); ok = bad = 0; lost = set()
        for i, l in enumerate(L):
            m = re.match(r"fx (\S+) tex=(\S+)", l)
            if m and "[EST] sintetico" not in l: by.setdefault(m[1], []).append((i, m[2]))
        for n, v in by.items():
            E = [q for q in (PE.fx_line(e) for e in seqs.get(n) or seqs.get(low.get(n.lower()), [])) if q]
            if len(E) != len(v) and len(E) and len(v) % len(E) == 0: E = E * (len(v) // len(E))
            if len(E) != len(v): bad += len(v); lost.add(n); continue
            for (i, t), q in zip(v, E): L[i] = "fx " + n + " " + re.sub(r"^.*? tex=@", "tex=" + t.replace("\\", "/"), q) + ("\r" if L[i].endswith("\r") else ""); ok += 1
        open(p, "w", encoding="utf-8", errors="surrogateescape", newline="").write("\n".join(L)); print(p, "refeitas", ok, "sem par", bad, sorted(lost)[:5])

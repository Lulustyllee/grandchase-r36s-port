#!/usr/bin/env python3
"""Ultimo passo dos efeitos: nomes de particula com espaco viram '_' em todos os .txt (o motor le campos separados por espaco) e
texturas de particula sem alfa (feitas para somar luz) ganham alfa = brilho. Pode repetir. Uso: fx_names.py [converted build/game ...]"""
import glob, os, re, struct, sys
import numpy as np
for R in (sys.argv[1:] or ["converted", "build/game"]):
    names = set(); add = set()
    for f in glob.glob(R + "/fx/*fx*.txt"):
        for l in open(f, encoding="latin-1"):
            if l.startswith("fx "):
                n = re.sub(r" tex=.*", "", l[3:]).strip()
                if " " in n: names.add(n)
                m = re.search(r"tex=(\S+) blend=add", l)
                if m: add.add(m[1])
    names |= {l.strip() for l in open("tools/fx_names.lst", encoding="utf-8")} if os.path.exists("tools/fx_names.lst") else set()
    if names: open("tools/fx_names.lst", "w", encoding="utf-8").write("\n".join(sorted(names)) + "\n")
    rx = re.compile("|".join(re.escape(n) for n in sorted(names, key=len, reverse=True))) if names else None; nf = nt = 0
    if rx:
        for f in glob.glob(R + "/fx/*.txt") + glob.glob(R + "/chars/*/obj.txt") + glob.glob(R + "/chars/*/char.txt"):
            s = open(f, encoding="latin-1", newline="").read(); t = rx.sub(lambda m: m[0].replace(" ", "_"), s)
            if t != s: open(f, "w", encoding="latin-1", newline="").write(t); nf += 1
    for t in add:
        p = R + "/fx/" + t
        if not os.path.exists(p): continue
        d = open(p, "rb").read(); w, h, fm = struct.unpack_from("<HHI", d, 4)
        if fm != 1: continue
        a = np.frombuffer(d, "<u2", w * h, 12).astype(int); c = [(a >> 12), (a >> 8) & 15, (a >> 4) & 15]; al = np.maximum(np.maximum(*c[:2]), c[2])
        if (a & 15).max() == 0 and al.std() > 0.3:
            q = [np.minimum(15, x * 15 // np.maximum(al, 1)) for x in c]; open(p, "wb").write(d[:12] + (q[0] << 12 | q[1] << 8 | q[2] << 4 | al).astype("<u2").tobytes()); nt += 1; print("  alfa refeito", t)
    print(R, "nomes com espaco", len(names), "arquivos alterados", nf, "texturas", nt)

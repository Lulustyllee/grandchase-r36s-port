#!/usr/bin/env python3
"""Golpe ao levantar (campo WAKE do playertemplate) -> converted/moves/<tag>_wake.txt
Reaproveita a animacao ja exportada por moves_export (role WAKE) e le acertos/invencibilidade do script do personagem.
Linhas: anim <arquivo> | len <frames> | hit/invul/armor/move no mesmo formato do char.txt, com nome 'wake'."""
import os, re, glob, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import chars_export as X, combat_export as K
ROOT = X.ROOT if hasattr(X, "ROOT") else os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
n2i = X.load_enum(); X.idx_init(); dt = X.damages(); i2n = {}
for n, i in n2i.items(): i2n.setdefault(i, []).append(n)
ok = nohit = none = 0
for f in sorted(glob.glob(os.path.join(ROOT, "converted", "moves", "*.txt"))):
    tag = os.path.basename(f)[:-4]
    if tag.endswith("_wake") or not re.match(r"\d+(_\d+)?$", tag): continue
    m = re.search(r"^role WAKE (MID_\w+) id=(-?\d+) frames=(\S+) anim=(\S+)", open(f, encoding="utf-8").read(), re.M)
    if not m or m[4] == "-": none += 1; continue
    c, _, j = tag.partition("_"); c = int(c); j = int(j or 0); mid = n2i.get(m[1], int(m[2]))
    T = X.load_template(c, j); funcs, _g = X.script_funcs(c); body = None
    for nm in [m[1]] + i2n.get(mid, []):
        if nm in funcs: body = funcs[nm][1]; break
    L = ["# gerado por tools/wake_export.py %s" % m[1], "anim " + m[4], "len " + m[3]]
    if body:
        nf = int(m[3]) if m[3].isdigit() else 60; R = K.parse_body(body, dt, nf)
        L += [l for l in K.hit_lines("wake", R, mid, nf, 100.0, (T or {}).get("wlen") or 0.7)]
        L += [l for l in K.body_lines("wake", R, nf, 0) if l.split()[0] in ("invul", "armor", "move")]
    if any(l.startswith("hit ") for l in L): ok += 1
    else: nohit += 1; print("sem acerto no script:", tag, m[1])
    open(os.path.join(ROOT, "converted", "moves", tag + "_wake.txt"), "w", encoding="utf-8", newline="\n").write("\n".join(L) + "\n")
print("com golpe:", ok, "| so animacao:", nohit, "| classe sem o golpe:", none)

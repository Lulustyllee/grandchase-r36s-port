#!/usr/bin/env python3
"""Junta em fx/ e sound/ o que forms_fx_export.py deixa em converted/_new: efeitos, ligacoes e sons das transformacoes.
Vale para converted/ e build/game/. Pode repetir: tira as linhas antigas antes de por as novas. Ver docs/formas_fx.md."""
import glob, os, shutil
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); NEW = os.path.join(ROOT, "converted", "_new")
def lines(p):
    with open(p, encoding="utf-8") as f: return [l for l in f.read().split("\n") if l and not l.startswith("#")]
for base in ("converted", os.path.join("build", "game")):
    for new, dst in (("fx/fx_forms.txt", "fx/fx.txt"), ("fx/bindings_forms.txt", "fx/bindings.txt"), ("sound/charsfx_forms.txt", "sound/charsfx.txt")):
        p = os.path.join(ROOT, base, dst); add = lines(os.path.join(NEW, new)); gone = set(add)
        with open(p, encoding="utf-8") as f: old = f.read().rstrip("\n").split("\n")
        with open(p, "w", encoding="utf-8", newline="\n") as f: f.write("\n".join([l for l in old if l not in gone] + add) + "\n")
        print(base, dst, len(add), "linhas")
    for src, dst in (("fx/*.tex", "fx"), ("sound/cs/*.wav", "sound/cs")):
        for f in glob.glob(os.path.join(NEW, src)): shutil.copy2(f, os.path.join(ROOT, base, dst))

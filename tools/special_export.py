#!/usr/bin/env python3
"""Momento de ativacao dos especiais (StartSpecial / StartSpecialNoZoom dos scripts do usuario).
Le os Player_Action pelo combat_export e grava converted/fx/special.txt:
  special <pasta do personagem> <golpe> <frame> <r> <g> <b> <zoom>     zoom: 0 = nao mexe na camera; -1 / -2 = liga / desliga a imagem residual do corpo
O combat_export regrava char.txt; por isso roda sobre uma copia e o original e devolvido no fim."""
import os, re, shutil, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import combat_export as E

def num(s, d=0.0):
    try: return float(s)
    except ValueError: return d

def main():
    root = E.ROOT; base = os.path.join(root, "converted", "chars"); bak = os.path.join(root, "build", "tmp_special_chars")
    if os.path.exists(bak): sys.exit("ja existe %s: execucao anterior interrompida, confira antes" % bak)
    os.makedirs(bak)
    dirs = [d for d in sorted(os.listdir(base)) if os.path.exists(os.path.join(base, d, "char.txt"))]
    for d in dirs: shutil.copy2(os.path.join(base, d, "char.txt"), os.path.join(bak, d + ".txt"))
    old = E.parse_body
    def parse(body, dt, nf):
        body = re.sub(r"StartSpecialNoZoom\(", "StartSpecial(NZ,", body)
        body = re.sub(r"Player:StartAfterImage\(\s*\)", "Player:StartSpecial(AI1)", body); body = re.sub(r"Player:EndAfterImage\(\s*\)", "Player:StartSpecial(AI0)", body)
        return old(body, dt, nf)
    E.parse_body = parse; out = []
    try:
        n2i = E.X.load_enum(); i2n = {}
        for n, i in n2i.items(): i2n.setdefault(i, []).append(n)
        sk = E.load_skills(); E.X.idx_init(); common = E.common_reactions(n2i)
        for d in dirs:
            if E.process_dir(d, n2i, i2n, sk, common) is None: continue
            for l in open(os.path.join(base, d, "char.txt"), encoding="utf-8"):
                m = re.match(r"freeze (\S+) (\d+) args=(\S+)", l)
                if not m: continue
                if m.group(3) in ("AI1", "AI0"): out.append("special %s %s %s 0 0 0 %d" % (d, m.group(1), m.group(2), -1 if m.group(3) == "AI1" else -2)); continue
                a = m.group(3).split(","); nz = a[0] == "NZ"; a = a[1:] if nz else a
                c = [max(0, min(255, int(num(v, 0)))) for v in (a + ["0"] * 3)[:3]]
                z = 1.0 if nz else (num(a[4]) if len(a) > 4 else 0.0) or 2.0
                out.append("special %s %s %s %d %d %d %g" % (d, m.group(1), m.group(2), *c, max(z, 0)))
    finally:
        for d in dirs: shutil.copy2(os.path.join(bak, d + ".txt"), os.path.join(base, d, "char.txt"))
        shutil.rmtree(bak)
    p = os.path.join(root, "converted", "fx", "special.txt")
    open(p, "w", encoding="utf-8", newline="\n").write("\n".join(out) + "\n"); print(len(out), "ativacoes em", len({l.split()[1] for l in out}), "pastas")

if __name__ == "__main__": main()

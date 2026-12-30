#!/usr/bin/env python3
"""Porta de saida certa por sala: TGGateObjectGennerater tem Direction (1 dir, 2 baixo, 4 esq, 8 cima), igual ao D_Path do questtilemap.
Saida = porta cuja direcao leva ao proximo estagio da sequencia; entrada = porta que volta ao anterior.
Reescreve 'gate' e grava 'gatein' em converted/stages e build/game/stages. Rodar depois de stages_export.py."""
import re, os, sys, collections
sys.path.insert(0, os.path.dirname(__file__)); import stages_export as E
PX = E.PXS; OPP = {1: 4, 4: 1, 2: 8, 8: 2}; DIRN = {1: "direita", 2: "baixo", 4: "esquerda", 8: "cima"}
def tiles(t):
    o = {}
    i = t.find("questtilemap"); j = t.find("\tstage0 =", i); s = t[i:j if j > 0 else len(t)]
    for r in re.finditer(r"row(\d+) =(.*?)(?=\n\s*row\d+ =|\Z)", s, re.S):
        for c in re.finditer(r"col(\d+) =.*?StageNum\s*=\s*(-?\d+),\s*D_Path\s*=\s*(\d+),\s*Flag\s*=\s*(\d+)", r.group(2), re.S):
            if int(c[2]) >= 0: o[int(c[2])] = (int(c[1]), int(r[1]), int(c[3]))
    return o
def gates(t, n):
    i = t.find("\tstage%d =" % n); j = t.find("\tstage%d =" % (n + 1), i + 1); g = []
    for m in re.finditer(r'FuctionName\s*=\s*"TGGateObjectGennerater"(.*?)\n\s*\},', t[i:j if j > 0 else len(t)], re.S):
        f = dict(re.findall(r"\b(\w+)\s*=\s*(-?[\d.]+)\s*,", m[1])); v = lambda k: float(f.get(k, 0))
        if int(v("Generate")) and v("EntranceX") + v("EntranceY") > 0: g.append((int(v("Direction")), v("EntranceX") * PX, v("EntranceY") * PX, int(v("Type"))))
    return g
def main():
    C = collections.Counter(); prob = []; dist = []
    slugs = collections.defaultdict(list)
    for l in open("build/game/stages/dungeons.txt", encoding="utf-8"):
        p = l.split()
        if p and p[0] == "dungeon": slugs[p[4]].append(p)
    done = set()
    for root, ds, fs in os.walk("extracted/fan_map"):
        for fn in sorted(fs):
            if not fn.lower().endswith(".stg") or not fn.lower().startswith("dungeon_"): continue
            slug = E.slug_of(fn).lower()
            if slug in done or not os.path.exists("converted/stages/%s_%02d" % (slug, (E.stage_order(os.path.join(root, fn)) or [0])[0])): continue
            done.add(slug); t = E.rd(os.path.join(root, fn)); T = tiles(t); seq = E.stage_order(os.path.join(root, fn))
            for k, n in enumerate(seq):
                g = gates(t, n); nm = "%s_%02d" % (slug, n); a = T.get(n)
                def dr(b):
                    if not a or not b: return 0
                    dx, dy = b[0] - a[0], b[1] - a[1]
                    return {(1, 0): 1, (0, 1): 2, (-1, 0): 4, (0, -1): 8}.get((dx, dy), 0)
                nx = dr(T.get(seq[k + 1])) if k + 1 < len(seq) else 0; pv = dr(T.get(seq[k - 1])) if k else 0
                out = next((x for x in g if x[0] == nx), None) if nx else None; inn = next((x for x in g if x[0] == pv), None) if pv else None
                if k + 1 < len(seq) and not out:
                    rest = [x for x in g if x is not inn]
                    if len(rest) == 1: out = rest[0]; C["unica restante"] += 1
                    else: C["sem porta para o proximo"] += 1; prob.append((nm, "prox", DIRN.get(nx, "nao vizinho"), [(DIRN.get(x[0], x[0]), round(x[1]), round(x[2])) for x in g]))
                for base in ("converted/stages/", "build/game/stages/"):
                    p = base + nm + "/stage.txt"
                    if not os.path.exists(p): continue
                    L = open(p, encoding="utf-8").read().splitlines(); old = next((l for l in L if l.startswith("gate ")), None)
                    ps = next((list(map(float, l.split()[1:3])) for l in L if l.startswith("player_start")), None)
                    new = "gate %g %g" % out[1:3] if out else old
                    if base[0] == "b":
                        if out: C["trocada" if old != new else "ja certa"] += 1
                        if inn and ps: dist.append((round(((inn[1] - ps[0]) ** 2 + (inn[2] - ps[1]) ** 2) ** .5), nm))
                    L = [l for l in L if not l.startswith(("gate ", "gatein "))]
                    if new and k + 1 < len(seq): L.append(new)
                    elif old: L.append(old)
                    if inn: L.append("gatein %g %g" % inn[1:3])
                    open(p, "w", encoding="utf-8", newline="\n").write("\n".join(L) + "\n")
    print(len(done), "dungeons", dict(C)); dist.sort(); print("inicio x porta de entrada: mediana", dist[len(dist) // 2][0] if dist else "-", "maiores", dist[-8:])
    for x in prob: print(x)
main()

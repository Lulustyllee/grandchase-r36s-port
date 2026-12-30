#!/usr/bin/env python3
"""Janelas reais do rastro da arma, lidas dos scripts do usuario (Player.m_bDrawSlash*). Nao altera converted/.
Uso (na raiz do projeto): python build/ag_vis/slash_windows.py  -> build/ag_vis/slash_trail.txt
Regras: a chave liga/desliga no quadro em que o script a escreve, vale ate o fim do movimento e zera ao trocar de movimento.
Escritas que dependem de skill, item ou efeito (condicao sem quadro) sao ignoradas e contadas."""
import sys, os, re, collections
sys.path.insert(0, "tools")
import _luamoves as L
base = L.events_in
def ev(seg):
    out = [(m.start(), dict(k="slash", side=m[1], on=m[2] == "true")) for m in re.finditer(r"\bm_bDrawSlash(LegRight|LegLeft|Right|Left)\s*=\s*(true|false)", seg)]
    return sorted(base(seg) + out, key=lambda x: x[0])
L.events_in = ev
defs = L.load_all("extracted/Char_Script"); skipped = collections.Counter()
ATOM = re.compile(r"^\(*\s*(?:iFrame|\w*:?GetFrame\(\s*\)|Player:GetFrame\(\s*\)|Player\.uiMotionFrame)\s*(==|>=|<=|>|<|~=)\s*(\d+)\s*\)*$")
OPS = {"==": lambda a, b: a == b, ">=": lambda a, b: a >= b, "<=": lambda a, b: a <= b, ">": lambda a, b: a > b, "<": lambda a, b: a < b, "~=": lambda a, b: a != b}
def test(c, f):
    """True/False se a condicao so fala de quadro; None se depende de outra coisa."""
    c = re.sub(r"^elseif ", "", c)
    if c in ("else", "loop"): return None
    r = False
    for alt in re.split(r"\bor\b", c):
        ok = True
        for a in re.split(r"\band\b", alt):
            m = ATOM.match(a.strip())
            if not m: return None
            ok &= OPS[m[1]](f, int(m[2]))
        r |= ok
    return r
def windows(mid, n):
    evs = [e for k in ("PA", "SF") if (k, mid) in defs for e in defs[(k, mid)][1] if e["k"] == "slash"]
    use = []
    for e in evs:
        if any(test(c, 0) is None for c in e["cond"]): skipped[mid] += 1
        else: use.append(e)
    st = {}; res = collections.defaultdict(list)
    for f in range(n):
        for e in use:
            if all(test(c, f) for c in e["cond"]): st[e["side"]] = e["on"]
        for s, v in st.items():
            if v:
                w = res[s]
                if w and w[-1][1] == f - 1: w[-1][1] = f
                else: w.append([f, f])
    return res
out = []; stats = collections.Counter()
for fn in sorted(os.listdir("converted/moves")):
    if not re.fullmatch(r"\d+(_\d)?\.txt", fn): continue
    cid = fn[:-4]; ct = f"converted/chars/{cid}/char.txt"
    if not os.path.exists(ct): stats["sem char.txt"] += 1; continue
    slot = collections.defaultdict(list)
    for l in open(ct, encoding="utf-8", errors="replace"):
        w = l.split()
        if len(w) >= 3 and w[0] == "anim": slot[os.path.normpath(os.path.join("chars", cid, w[2]))].append(w[1])
    out.append(f"# {cid}"); seen = set()
    for l in open("converted/moves/" + fn, encoding="utf-8", errors="replace"):
        m = re.match(r"motion (\S+) .*?frames=(\d+) anim=(\S+)", l)
        if not m: continue
        for s in slot.get(os.path.normpath(m[3]), []):
            if s in seen or not re.match(r"atk|dashatk|airatk|flyatk|sp", s): continue
            seen.add(s); r = windows(m[1], int(m[2])); stats["com rastro" if r else "sem rastro"] += 1
            for side, ws in sorted(r.items()):
                for a, b in ws: out.append(f"trail {s} {a} {b} side={side} src=script   # {m[1]}")
open("build/ag_vis/slash_trail.txt", "w", encoding="utf-8").write("\n".join(out) + "\n")
print(dict(stats), "| linhas", sum(x.startswith("trail") for x in out), "| escritas condicionais ignoradas", sum(skipped.values()), "em", len(skipped), "movimentos")

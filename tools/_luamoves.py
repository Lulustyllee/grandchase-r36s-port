#!/usr/bin/env python3
"""Parser leve de blocos Lua (so o necessario) para os scripts de personagem do GrandChase decifrados.
Extrai, por StateFunc[MID_x] / Player_Action[MID_x] / funcao global, a lista de EVENTOS (troca de motion,
velocidade, invulnerabilidade, rastro...) com a pilha de condicoes (if/elseif/else) em que ocorrem.
Usado por tools/moves_export.py. Le so extracted/Char_Script (dados do usuario)."""
import os, re

def rd(p): return open(p, "rb").read().decode("cp949", "replace")

def clean(t, strings=False):
    """remove comentarios; strings=True tambem esvazia literais (para o parser de blocos)."""
    t = re.sub(r"--\[\[.*?\]\]", "", t, flags=re.S)
    t = re.sub(r"--[^\n]*", "", t)
    if strings:
        t = re.sub(r'"[^"\n]*"', '""', t)
        t = re.sub(r"'[^'\n]*'", "''", t)
    return t

KW = re.compile(r"\b(if|elseif|else|end|then|do|function|for|while|repeat|until)\b")
OWNER = re.compile(r"(StateFunc|Player_Action)\s*\[\s*(\w+)\s*\]\s*=\s*$")
OWNER_G = re.compile(r"^\s*(\w+)\s*=\s*$")
OWNER_F = re.compile(r"^\s*(\w+)\s*\(")
PL = r"(?:Player|\w*GetPlayer\([^)]*\))"

def norm_cond(c):
    c = re.sub(r"\s+", " ", c.strip())
    c = re.sub(r"^\(\s*(.*)\s*\)$", r"\1", c)
    return c

def events_in(seg):
    """eventos de um trecho de codigo sem blocos: lista de (pos, dict)."""
    out = []
    for m in re.finditer(r"\b(ChangeMotion|Change_Motion|SetMotion)\s*\(\s*([^()]*(?:\([^()]*\)[^()]*)*)\)", seg):
        arg = m.group(2).strip(); fr = None
        if m.group(1) == "SetMotion":
            f = re.match(r"\s*[\w:.]*?\s*\n?\s*(?:[\w.:]*SetFrame\s*\(\s*(-?\d+))", seg[m.end():m.end() + 80])
            f = re.search(r"SetFrame\s*\(\s*(-?\d+)", seg[m.end():m.end() + 80])
            fr = int(f.group(1)) if f else 0
        out.append((m.start(), dict(k="motion", fn=m.group(1), tgt=arg, frame=fr)))
    for m in re.finditer(r"\b(x_Speed|y_Speed|Fall_Speed|X_Speed)\s*=\s*([^\n;]+)", seg):
        out.append((m.start(), dict(k="speed", var=m.group(1).lower(), expr=norm_cond(m.group(2)))))
    for m in re.finditer(r"\bNext_Attack_Count\s*=\s*([^\n;]+)", seg):
        out.append((m.start(), dict(k="nextatk", expr=norm_cond(m.group(1)))))
    for m in re.finditer(r"\bNoCheckContact\s*=\s*([^\n;]+)", seg):
        out.append((m.start(), dict(k="nocontact", expr=norm_cond(m.group(1)))))
    for m in re.finditer(r"\bSetDirectMove\s*\(([^)]*)\)", seg):
        out.append((m.start(), dict(k="directmove", expr=norm_cond(m.group(1)))))
    for m in re.finditer(r"\b(SetSuper|SetHyperArmor|SetSuperArmor|SetShield)\s*\(([^)]*)\)", seg):
        out.append((m.start(), dict(k="armor", fn=m.group(1), expr=norm_cond(m.group(2)))))
    for m in re.finditer(r"\b(StartAfterImage|EndAfterImage|StartBlur|EndBlur)\s*\(([^)]*)\)", seg):
        out.append((m.start(), dict(k="afterimage", fn=m.group(1), expr=norm_cond(m.group(2)))))
    for m in re.finditer(r"\bSetRenderFaceLift\s*\(\s*(\w+)", seg):
        out.append((m.start(), dict(k="face", face=m.group(1))))
    for m in re.finditer(r"\b(Jump|SetIsRight|Scream|CheckDie|CheckDie2End|SetFrame|SetMotionMoveScale|SetWindSpeed|EffectDust|SetWaitMotion)\s*\(([^()]*)\)", seg):
        out.append((m.start(), dict(k="misc", fn=m.group(1), expr=norm_cond(m.group(2)))))
    for m in re.finditer(r"\bStateFunc\s*\[\s*(MID_\w+)\s*\]\s*\(", seg):
        out.append((m.start(), dict(k="call", tgt=m.group(1), kind="SF")))
    for m in re.finditer(r"\bg_kControls\.(\w+)\s*=\s*(true|false)", seg):
        out.append((m.start(), dict(k="keyset", key=m.group(1), val=m.group(2))))
    for m in re.finditer(r"(?<![\w.:\]])([A-Za-z_]\w*)\s*\(", seg):
        n = m.group(1)
        if n in ("if", "elseif", "while", "function", "return", "and", "or", "not"): continue
        out.append((m.start(), dict(k="gcall", tgt=n)))
    out.sort(key=lambda x: x[0])
    return out

def parse_file(text):
    """-> lista de (owner, events). owner = ('SF'|'PA'|'FN', nome). events: dict + 'cond' (lista de strings)."""
    t = clean(text, True); res = []
    stack = []          # itens: dict(kind, conds, ...) ; kind: if/loop/func/repeat
    cur_owner = None; owner_depth = None; evs = []
    pos = 0; toks = list(KW.finditer(t)); i = 0
    def conds():
        c = []
        for s in stack:
            if s["kind"] == "if": c.append(s["cond"])
            elif s["kind"] == "loop": c.append("loop")
        return c
    def emit(seg_start, seg_end):
        if cur_owner is None: return
        seg = t[seg_start:seg_end]
        for p, e in events_in(seg):
            e["cond"] = conds(); evs.append(e)
    n = len(toks)
    while i < n:
        m = toks[i]; kw = m.group(1); seg_start = pos
        emit(seg_start, m.start())
        pos = m.end()
        if kw == "function":
            pre = t[max(0, m.start() - 120):m.start()]
            own = None
            mo = OWNER.search(pre)
            if mo and not stack: own = ("SF" if mo.group(1) == "StateFunc" else "PA", mo.group(2))
            elif not stack:
                mg = re.search(r"(?:^|\n)\s*(\w+)\s*=\s*$", pre)
                if mg: own = ("FN", mg.group(1))
                else:
                    mf = re.match(r"\s*(\w+)\s*\(", t[m.end():m.end() + 80])
                    if mf: own = ("FN", mf.group(1))
            stack.append(dict(kind="func", own=own))
            if own and cur_owner is None: cur_owner = own; evs = []
        elif kw == "if" or kw == "elseif":
            j = i + 1
            while j < n and toks[j].group(1) != "then": j += 1
            cond = norm_cond(t[m.end():toks[j].start()]) if j < n else ""
            if kw == "if": stack.append(dict(kind="if", cond=cond, first=cond))
            elif stack and stack[-1]["kind"] == "if": stack[-1]["cond"] = "elseif " + cond
            pos = toks[j].end() if j < n else m.end(); i = j
        elif kw == "else":
            if stack and stack[-1]["kind"] == "if": stack[-1]["cond"] = "else"
        elif kw in ("for", "while"):
            j = i + 1
            while j < n and toks[j].group(1) != "do": j += 1
            stack.append(dict(kind="loop")); pos = toks[j].end() if j < n else m.end(); i = j
        elif kw == "do":
            stack.append(dict(kind="loop"))
        elif kw == "repeat":
            stack.append(dict(kind="loop"))
        elif kw == "until":
            if stack and stack[-1]["kind"] == "loop": stack.pop()
            j = i + 1   # condicao ate o fim da linha: ignora
        elif kw == "end":
            if stack:
                s = stack.pop()
                if s["kind"] == "func" and s.get("own") and cur_owner == s["own"] and not stack:
                    res.append((cur_owner, evs)); cur_owner = None; evs = []
        i += 1
    return res

ORDER_DEFAULT = []
def load_all(CS):
    """Carrega os scripts na ordem de ActionFiles.stg (definicao posterior substitui). -> dict (kind,nome) -> (arquivo, eventos)."""
    af = rd(os.path.join(CS, "ActionFiles.stg"))
    order = re.findall(r'"([^"]+)"', af)
    have = {f.lower(): f for f in os.listdir(CS)}
    files = [have[o.lower()] for o in order if o.lower() in have]
    rest = sorted(f for f in os.listdir(CS) if f.lower().endswith((".lua", ".stg")) and f not in files)
    defs = {}
    for f in files + rest:
        try: r = parse_file(rd(os.path.join(CS, f)))
        except Exception as ex:
            print("  parse falhou:", f, repr(ex)); continue
        for own, evs in r: defs[own] = (f, evs)
    return defs

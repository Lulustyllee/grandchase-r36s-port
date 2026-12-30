#!/usr/bin/env python3
"""Dados de COMBATE dos personagens jogaveis -> linhas novas em converted/chars/<id>[_job]/char.txt e form_*/char.txt.
Uso: python tools/combat_export.py [--all] [--dir 0 --dir 4_3 --dir form_wolf]   (usar `python`, nao `-I`; PIL no site do usuario)
Rodar DEPOIS de chars_export/forms_export/skillatk_export (le as linhas `atk`/`skillatk` ja gravadas). Idempotente: remove o proprio bloco antes de gravar.
Fontes (so dados do usuario): extracted/Char_Script/{<Nome>*Script.stg, *DamagesTemplate.lua, CommonAction.stg, MotionEnum.stg},
extracted/playertemplate/*.lua, extracted/script/GlobalConst.stg, converted/skills/skills.txt, .frm dos KOM (so tamanho/posicao dos nos).
Unidades de saida: px da engine = u_mundo*320; velocidade u/tick * 320 * 55 = px/s (17600); frames de anim a 55 fps.
Formato e cobertura: docs/combate.md."""
import os, re, sys, struct, argparse
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import chars_export as X
import forms_export as FX
import convert as C

ROOT = X.ROOT; CS = X.CS; PT = X.PT
PX = 320.0                 # 1 un de mundo GC = 320 px
VK = PX * 55.0             # u/tick -> px/s
AK = PX * 55.0 * 55.0      # u/tick^2 -> px/s^2
MODEL_K = 80.0            # [EST] 1 un de modelo (esqueleto) -> px (modelo 0.5x do mundo; arma 0.7 un = ~112 px ~ alcance 95..115 da Elesis)
MARK = "# --- combat (tools/combat_export.py): hit/combo/invul/armor/move/freeze/mpgain/mpcost/phys/react; [EST] = inferido ---"
PFX = ("hit ", "combo ", "invul ", "armor ", "move ", "freeze ", "mpgain", "mpcost ", "phys ", "react ", "# combat ")
ORDER = ["atk1", "atk2", "atk3", "atk4", "atk5", "dashatk", "airatk", "flyatk", "sp1", "sp2", "sp3", "sp4"]
TMP = os.path.join(X.SCR, "combat_tmp.frm")


def rd(p): return X.rd(p)
def f3(v): return ("%.3f" % v).rstrip("0").rstrip(".") if v != int(v) else "%d" % v


# ------------------------------------------------------------------ tabelas Damage[DT_x]
NUMK = ("START_SCALE_X", "SCALE_Y_PER_X", "START_LOCATE_X", "START_LOCATE_Y", "START_LIFE", "SPEED_X", "SPEED_Y", "DAMAGETO_MONSTER",
        "PUSH_X_TO_MONSTER", "PUSH_Y_TO_MONSTER", "DAMAGE_XSPEED", "DAMAGE_YSPEED", "HIT_PER_FRAME", "SLOW_COUNT", "PLUS_DELAY", "EARTH_QUAKE", "MP_DAMAGE")
STRK = ("ATTACK_TYPE_TO_MONSTER", "ATTACK_DIR_TO_MONSTER", "DAMAGE_MOTION", "PARENT", "IS_TOTAL_RANGE")
_GT = None
def tables():
    global _GT
    if _GT is None:
        raw = {}
        for f in sorted(os.listdir(CS)):
            if not f.lower().endswith((".stg", ".lua")): continue
            t = X.nocomment(rd(os.path.join(CS, f)))
            for m in re.finditer(r"Damage\[(DT_\w+)\]\s*=\s*\{(.*?)\n\}", t, re.S):
                d = {}
                for k in NUMK:
                    v = re.search(r"\b%s\s*=\s*(-?[\d.]+)" % k, m.group(2))
                    if v: d[k] = float(v.group(1))
                for k in STRK:
                    v = re.search(r"\b%s\s*=\s*(\w+)" % k, m.group(2))
                    if v: d[k] = v.group(1)
                raw.setdefault(m.group(1), d)
        def res(n, depth=0):
            d = dict(raw.get(n, {})); par = d.get("PARENT")
            if par and par in raw and depth < 6:
                for k, v in res(par, depth + 1).items(): d.setdefault(k, v)
            return d
        _GT = {n: res(n) for n in raw}
    return _GT


# ------------------------------------------------------------------ analise do corpo de Player_Action[MID_x]
COND = re.compile(r"(?:else)?if\s*\(([^\n]*?iFrame[^\n]*?|[^\n]*?IsEndOfFrame[^\n]*?)\)\s*then")
EV = re.compile(r"Player:(StartAttackPlayerDamageIndex|StartAttack|AddDamage\w*|SetAttackProperty|SetAttackInfo|EndAttack|SetSuper|SetHyperArmor|"
                r"SetSuperArmor|StartSpecial\w*|CheckDie)\(([^\n]*?)\)(?=\s*(?:--|\n|$|\w|\)))|Player\.(x|y)_Speed\s*=\s*(Player\.[xy]_Speed\s*[+-]\s*)?(-?[\d.]+)")
def parse_body(body, dt, nf):
    """-> dict(hits, ends, supers, armor, chain, moves, freeze, die). Frames = iFrame do script."""
    ms = list(COND.finditer(body)); segs = []
    for k, m in enumerate(ms):
        end = ms[k + 1].start() if k + 1 < len(ms) else len(body)
        cond = m.group(1); txt = body[m.end():end]
        eqs = [int(x) for x in re.findall(r"iFrame\s*==\s*(\d+)", cond)]
        ge = re.search(r"iFrame\s*>=\s*(\d+)", cond)
        if "IsEndOfFrame" in cond: eqs = [max(nf - 1, 0)]
        segs.append((eqs, int(ge.group(1)) if ge else None, txt))
    R = dict(hits=[], ends=[], supers=[], armor=[], chain=None, moves=[], freeze=[], die=[])
    for eqs, ge, txt in segs:
        frs = eqs if eqs else ([ge] if ge is not None else [])
        if not frs: continue
        f = frs[0]
        evs = []
        for m in EV.finditer(txt):
            if m.group(1): evs.append((m.start(), m.group(1), m.group(2)))
            else: evs.append((m.start(), "speed", (m.group(3), m.group(4) is not None, float(m.group(5)))))
        starts = []        # (pos, dtname|None, val, par)
        for pos, k, a in evs:
            if k == "StartAttackPlayerDamageIndex":
                mm = re.match(r"\s*(DT_\w+)\s*,\s*\w+\s*,\s*(PAR_\w+)", a)
                if mm: starts.append(dict(pos=pos, dt=mm.group(1), par=mm.group(2), val=dt.get(mm.group(1)), kind="melee"))
            elif k == "StartAttack":
                mm = re.match(r"\s*([\d.]+)\s*,\s*\w+\s*,\s*(PAR_\w+)", a)
                if mm: starts.append(dict(pos=pos, dt="lit", par=mm.group(2), val=float(mm.group(1)), kind="melee"))
            elif k.startswith("AddDamage"):
                mm = re.match(r"\s*(DT_\w+)", a)
                if mm:
                    g = tables().get(mm.group(1), {}); v = abs(g.get("DAMAGETO_MONSTER", 0.0)) or dt.get(mm.group(1), 0)
                    starts.append(dict(pos=pos, dt=mm.group(1), par=None, val=v, kind="dt", table=g))
        for s in starts:
            nxt = [p for p, k, a in evs if k in ("SetAttackProperty",) and p > s["pos"]]
            nstart = min([t["pos"] for t in starts if t["pos"] > s["pos"]] + [10 ** 9])
            for p, k, a in evs:
                if k == "SetAttackProperty" and s["pos"] < p < nstart and "prop" not in s:
                    mm = re.match(r"\s*ATTACKTYPE_(\w+)\s*,\s*ATTACKDIR_(\w+)\s*,\s*(-?[\d.]+)\s*,\s*(-?[\d.]+)(?:\s*,\s*\w+\s*,\s*(-?[\d.]+))?", a)
                    if mm: s["prop"] = (mm.group(1), mm.group(2), float(mm.group(3)), float(mm.group(4)), float(mm.group(5) or 0))
                if k == "SetAttackInfo" and s["pos"] < p < nstart and "info" not in s:
                    s["info"] = [float(x) for x in re.findall(r"-?[\d.]+", a)]
        ds = [s for s in starts if s["val"]]
        if ds and eqs:
            mon = [s for s in ds if s["dt"].endswith("_MON")]
            s = (mon or ds)[-1]
            for ff in eqs: R["hits"].append(dict(s, frame=ff))
        for pos, k, a in evs:
            if k == "EndAttack": R["ends"].append(f)
            elif k == "SetSuper":
                mm = re.match(r"\s*(-?\d+)", a)
                if mm: R["supers"].append((f, int(mm.group(1))))
            elif k in ("SetHyperArmor", "SetSuperArmor"):
                R["armor"].append((f, k == "SetHyperArmor" and "hyper" or "super", "true" in a.lower() or re.match(r"\s*[1-9]", a) is not None))
            elif k.startswith("StartSpecial"): R["freeze"].append((f, re.sub(r"\s+", "", a)))
            elif k == "CheckDie": R["die"].append(f)
            elif k == "speed":
                ax, add, v = a[0], a[1], a[2]
                if v != 0 or add: R["moves"].append((f, ax, v, add))
        if ge is not None and not eqs:
            m = re.search(r"ChangeMotion\(\s*(MID_\w+|\d+)\s*\)", txt)
            if m and R["chain"] is None:
                R["chain"] = (ge, m.group(1), "Next_Attack_Count" in txt)
    return R


# ------------------------------------------------------------------ ids de motion (igual a chars_export.export_char)
def motion_ids(T, n2i, c=-1, j=0):
    rid = lambda s: n2i.get(s, -1) if s and not re.match(r"-?\d+$", s) else (int(s) if s else -1)
    ids = {}; ids["idle"] = rid(T["WAIT"]); ids["walk"] = rid(T["WALK"]); ids["run"] = rid(T["DASH"]); ids["jump"] = rid(T["JUMP"])
    a1, ae = rid(T["ATK1"]), rid(T["ATKEND"]); combo = []
    if a1 >= 0:
        combo = [i for i in range(a1, max(a1, ae) + 1)]
        n1, n2 = T["ATK1"], T["ATKEND"]
        if n1 and n2 and n1 != n2 and n1.startswith("MID_") and n2.startswith("MID_"):
            t1, t2 = re.split(r"(\d+)", n1), re.split(r"(\d+)", n2)
            d = [q for q in range(len(t1)) if len(t1) == len(t2) and t1[q] != t2[q]]
            if len(d) == 1 and t1[d[0]].isdigit():
                nm = ["".join(t1[:d[0]] + [str(q)] + t1[d[0] + 1:]) for q in range(int(t1[d[0]]), int(t2[d[0]]) + 1)]
                if all(x in n2i for x in nm): combo = [n2i[x] for x in nm]
        if len(combo) > 5 or not combo: combo = combo[:5]
    for k, i in enumerate(combo[:5]): ids["atk%d" % (k + 1)] = i
    ids["dashatk"] = rid(T["DASH_ATK"]); ids["airatk"] = rid(T["JUMP_ATK"])
    for k, s in enumerate(X.specials(T, max(c, 0), j, n2i)): ids["sp%d" % (k + 1)] = rid(s) if s else -1
    if "MID_ELESIS_FLYATK" in n2i and c == 0: ids["flyatk"] = n2i["MID_ELESIS_FLYATK"]   # igual a chars_export (so Elesis)
    return ids


def frm_info(mid):
    b = X.motion_bytes(mid)
    if not b: return None
    if b.startswith(b"Frm Ver 1.1\0"): nf, nb = struct.unpack_from("<HH", b, 12)
    else: nf, nb = b[0], b[1]
    return nf, nb, b


_SK = None
def skeleton15():
    global _SK
    if _SK is None:
        X.idx_init(); pb = X.MODEL.get("abta025.p3m")
        os.makedirs(X.SCR, exist_ok=True); p = os.path.join(X.SCR, "abta025.p3m"); open(p, "wb").write(pb)
        _SK = C.skeleton(C.parse_p3m(p))
    return _SK

def sweep(mid, f0, f1):
    """maos (nos 11 e 14): extensao frontal (x) e faixa vertical (y) em unidades de modelo no intervalo de frames. None se nao der."""
    r = frm_info(mid)
    if not r or r[1] < 15: return None
    open(TMP, "wb").write(r[2]); nf, nb, fr = C.parse_frm(TMP)
    par, off = skeleton15(); xs = []; ys = []
    for f in range(max(0, f0), min(nf - 1, f1) + 1):
        fr15 = (fr[f][0], fr[f][1], fr[f][2][:15]); W = C.pose_world(par, off, fr15)
        for n in (11, 14): xs.append(W[n][1][0]); ys.append(W[n][1][1])
    return (max(xs), min(ys), max(ys)) if xs else None


# ------------------------------------------------------------------ reacao / tipo de golpe
DOWN_PAR = ("PAR_DOWN", "PAR_FRONTDOWN", "PAR_REVERSE_DOWN", "PAR_DOWN_IN_SKY", "PAR_MID_SPECIAL", "PAR_UPPER_SPECIAL")
def react_of(par, atype, adir, ky, dmot):
    if adir == "UP" or ky >= 0.015: return "launch"
    if dmot in ("MID_COMMON_DAMAGED_BY_FLYATK", "MID_COMMON_DOWN_IN_SKY"): return "launch"
    if atype == "DOWN" or (par and par.startswith(DOWN_PAR)) or (dmot and ("DOWN_AND_STANDUP" in dmot or "FRONTDOWN" in dmot)): return "down"
    if par and par.startswith("PAR_BIG_DAMAGE"): return "heavy"
    if dmot == "MID_COMMON_BIGDAMAGE": return "heavy"
    return "light"


def hit_lines(name, R, mid, nf, reach_est, wlen):
    L = []; hs = sorted(R["hits"], key=lambda s: s["frame"])
    ends = sorted(set(R["ends"]))
    for i, s in enumerate(hs):
        f0 = s["frame"]; g = s.get("table") or {}
        prop = s.get("prop")
        if s["kind"] == "dt":
            life = int(g.get("START_LIFE", 1)); f1 = min(f0 + max(life - 1, 0), nf - 1) if "PARENT" not in g else min(f0 + max(life - 1, 0), nf - 1)
        else:
            e = [x for x in ends if x >= f0]; nxt = hs[i + 1]["frame"] - 1 if i + 1 < len(hs) else nf - 1
            f1 = e[0] if e else nxt
            if e and i + 1 < len(hs) and e[0] >= hs[i + 1]["frame"]: f1 = nxt
        f1 = max(f1, f0)
        atype = adir = None; kx = ky = 0.0; est = []
        if prop: atype, adir, kx, ky = prop[0], prop[1], abs(prop[2]), prop[3]
        if g:
            atype = atype or (g.get("ATTACK_TYPE_TO_MONSTER") or "").replace("ATTACKTYPE_", "") or None
            adir = adir or (g.get("ATTACK_DIR_TO_MONSTER") or "").replace("ATTACKDIR_", "") or None
            if not prop:
                if "PUSH_X_TO_MONSTER" in g or "PUSH_Y_TO_MONSTER" in g: kx, ky = abs(g.get("PUSH_X_TO_MONSTER", 0.0)), g.get("PUSH_Y_TO_MONSTER", 0.0)
                else: kx, ky = abs(g.get("DAMAGE_XSPEED", 0.0)), g.get("DAMAGE_YSPEED", 0.0)
        dmot = g.get("DAMAGE_MOTION")
        rc = react_of(s.get("par"), atype, adir, ky, dmot)
        extra = []
        if g.get("START_SCALE_X"):                       # caixa real da tabela Damage (ancora canto = START_LOCATE, origem nos pes) [EST: ancora]
            w = g["START_SCALE_X"] * PX; h = g["START_SCALE_X"] * g.get("SCALE_Y_PER_X", 1.0) * PX
            x = g.get("START_LOCATE_X", 0.0) * PX; y = g.get("START_LOCATE_Y", 0.0) * PX; src = "dt"
            if g.get("IS_TOTAL_RANGE"): extra.append("range=total")
        else:
            sw = sweep(mid, f0, f1) if mid is not None else None
            if sw:
                reach = max(70.0, min(500.0, sw[0] * MODEL_K + 0.9 * wlen * MODEL_K)); y = max(0.0, sw[1] * MODEL_K - 0.25 * wlen * MODEL_K)
                h = sw[2] * MODEL_K + 0.25 * wlen * MODEL_K - y; src = "sweep"
            else: reach = reach_est; y = 0.0; h = 140.0; src = "est"
            x = 0.0; w = reach
        if s["kind"] == "dt":
            if g.get("SPEED_X"): extra.append("vx=%d" % round(g["SPEED_X"] * VK))
            if g.get("SPEED_Y"): extra.append("vy=%d" % round(g["SPEED_Y"] * VK))
            if g.get("HIT_PER_FRAME"): extra.append("rehit=%d" % int(g["HIT_PER_FRAME"]))
            if g.get("EARTH_QUAKE"): extra.append("shake=%d" % int(g["EARTH_QUAKE"]))
            if g.get("MP_DAMAGE"): extra.append("mpdmg=%s" % f3(g["MP_DAMAGE"]))
        hitstop = int(g.get("SLOW_COUNT", 0))
        if s.get("info"): extra.append("info=" + ",".join(f3(v) for v in s["info"]))
        L.append("hit %s %d %d %d %d %d %d %s %d %d %s %d n=%d box=%s type=%s dir=%s par=%s dt=%s %s  # raw knock=%s,%s u/tick; box %s; hitstop 0 = nao esta nos arquivos"
                 % (name, f0, f1, round(x), round(y), round(w), round(h), f3(round(s["val"], 4)), round(kx * VK), round(ky * VK), rc, hitstop, i + 1, src,
                    atype or "-", adir or "-", s.get("par") or "-", s["dt"], " ".join(extra), f3(kx), f3(ky),
                    "dt = START_LOCATE/SCALE da tabela Damage (canto, ancora [EST])" if src == "dt" else "= [EST] varredura das maos na anim + comprimento da arma" if src == "sweep" else "[EST] sem anim"))
    return L


def body_lines(name, R, nf, T_next_buf):
    L = []
    if R["chain"]:
        n, nm, cond = R["chain"]
        L.append("COMBO_PLACEHOLDER")      # preenchido pelo chamador (precisa do nome do proximo atk)
    # invulnerabilidade: SetSuper(>=100) abre; proximo SetSuper fecha (valor = ticks restantes)
    sp = sorted(R["supers"]); i = 0
    while i < len(sp):
        f, n = sp[i]
        if n >= 100:
            nx = sp[i + 1] if i + 1 < len(sp) else None
            L.append("invul %s %d %d%s" % (name, f, nx[0] if nx else nf - 1, (" after=%d" % nx[1]) if nx and nx[1] > 0 else "") +
                     ("" if nx else "   # sem SetSuper de fim: vale ate o fim da anim [EST]"))
        elif n > 0:
            L.append("invul %s %d %d   # SetSuper(%d) = %d ticks" % (name, f, f + n, n, n))
        i += 1
    ar = sorted(R["armor"])
    for k, (f, kind, on) in enumerate(ar):
        if on:
            nx = [a for a in ar[k + 1:] if not a[2]]
            L.append("armor %s %d %d kind=%s" % (name, f, nx[0][0] if nx else nf - 1, kind))
    for f, ax, v, add in sorted(R["moves"], key=lambda z: (z[0], z[1])):
        L.append("move %s %d %s %d%s" % (name, f, ax, round(v * VK), " add" if add else ""))
    for f, a in R["freeze"]: L.append("freeze %s %d args=%s   # StartSpecial: corte/zoom do especial [EST semantica]" % (name, f, a))
    return L


# ------------------------------------------------------------------ por diretorio
def load_skills():
    S = {}; p = os.path.join(ROOT, "converted", "skills", "skills.txt")
    if os.path.exists(p):
        for l in open(p, encoding="utf-8"):
            m = re.match(r"skill (\d+) .*? mana=(\S+) cool=(\S+)", l)
            if m: S[int(m.group(1))] = (m.group(2), m.group(3))
    return S

def tpl_extra(path):
    t = X.nocomment(rd(path)); d = {}
    for k in ("dwStopOnDamage", "iNextAttackCount", "fDamagefactor", "fManaRecoveryRatioByAttackMon", "fManaAutoRecoveryRatio", "fIncHP",
              "fJumpYSpeed", "fJumpXSpeed", "fDoubleJumpYSpeed", "fDoubleJumpXSpeed", "fRunJumpYSpeed", "fRunJumpXSpeed", "fDashJumpYSpeed", "fDashJumpXSpeed", "fWalkSpeed", "fRunSpeed"):
        m = re.search(r"\b%s\s*=\s*(-?[\d.]+)" % k, t); d[k] = float(m.group(1)) if m else 0.0
    return d

_GC = None
def globalconst():
    global _GC
    if _GC is None:
        t = X.nocomment(rd(os.path.join(EXS, "GlobalConst.stg")))
        m = re.search(r"fAttackMPRecovery\s*=\s*([\d.]+)", t); _GC = float(m.group(1)) if m else 0.011458
    return _GC
EXS = os.path.join(X.EX, "script")


def common_reactions(n2i):
    F = {}
    t = X.nocomment(rd(os.path.join(CS, "CommonAction.stg")))
    parts = re.split(r"Player_Action\[(MID_\w+)\]\s*=\s*function", t)
    for i in range(1, len(parts), 2): F[parts[i]] = parts[i + 1]
    out = []
    spec = [("damage_light", "MID_COMMON_SMALLDAMAGE"), ("damage_heavy", "MID_COMMON_BIGDAMAGE"), ("down", "MID_COMMON_DOWN_AND_STANDUP"),
            ("frontdown", "MID_COMMON_FRONTDOWN_AND_STANDUP"), ("frontfall", "MID_COMMON_FRONT_FALL_DOWN"), ("down_in_sky", "MID_COMMON_DOWN_IN_SKY"),
            ("launched", "MID_COMMON_DAMAGED_BY_FLYATK"), ("drop", "MID_COMMON_DROP"), ("standup_atk", None)]
    for nm, mn in spec:
        if mn is None: continue
        mid = n2i.get(mn); r = frm_info(mid) if mid is not None else None
        nf = r[0] if r else 0
        fr = "frames=%d" % nf if r else "frames=? (sem .frm no build)"
        line = "react %s motion=%s id=%s %s" % (nm, mn, mid, fr)
        if mn in F:
            R = parse_body(F[mn], {}, nf)
            sp = sorted(R["supers"]); parts_ = []
            i = 0
            while i < len(sp):
                f, n = sp[i]
                if n >= 100: nx = sp[i + 1] if i + 1 < len(sp) else None; parts_.append("invul=%d-%d%s" % (f, nx[0] if nx else nf - 1, ("+%dticks" % nx[1]) if nx and nx[1] > 0 else ""))
                i += 1
            if parts_: line += " " + " ".join(parts_)
            if R["die"]: line += " checkdie_frame=%d" % R["die"][0]
            if "IsContact" in F[mn] and "DOWN_AND_STANDUP" in F[mn]: line += " on_ground_next=MID_COMMON_DOWN_AND_STANDUP"
        else: line += "   # sem Player_Action (hitstun = duracao da anim; sem invul no script)"
        out.append(line)
    return out


def process_dir(d, n2i, i2n, skills, common):
    cp = os.path.join(ROOT, "converted", "chars", d, "char.txt")
    if not os.path.exists(cp): return None
    src = open(cp, encoding="utf-8").read().split("\n")
    old_n = len(src)
    src = [l for l in src if l != MARK and not l.startswith(PFX)]
    while src and src[-1] == "": src.pop()
    if d.startswith("form_"):
        F = FX.FORMS[d[5:]]; c = F["c"]; j = F["of_job"]; tp = os.path.join(PT, F["tpl"]); T = FX.load_form(tp)
    else:
        c, _, j = d.partition("_"); c = int(c); j = int(j or 0); tp = os.path.join(PT, "playertemplate%d_%d.lua" % (c, j)); T = X.load_template(c, j)
    if not T: return None
    ex = tpl_extra(tp); funcs, _ = X.script_funcs(c); ids = motion_ids(T, n2i, c, 0 if d.startswith("form_") else j); dt = X.damages()
    wlen = T.get("wlen") or 0.7
    atks = {}
    for l in src:
        m = re.match(r"atk (\w+) anim=\w+ hits=\S+ chain=(\d+) next=(\S+) .*? reach=(\S+) ", l)
        if m: atks[m.group(1)] = (int(m.group(2)), m.group(3), float(m.group(4)))
    out = [MARK]
    ratio = ex["fManaRecoveryRatioByAttackMon"] or 0.45
    out.append("mpgain %s   # barras de MP por golpe acertado = fAttackMPRecovery(%.6g, GlobalConst) * fManaRecoveryRatioByAttackMon(%s, template) [EST: composicao]; auto-regen = ratio %s (taxa base nao esta nos arquivos)"
               % ("%.6g" % (globalconst() * ratio), globalconst(), f3(ratio), f3(ex["fManaAutoRecoveryRatio"])))
    out.append("mpregen %s   # fManaAutoRecoveryRatio (real); a engine converte em barras/s [EST]" % f3(ex["fManaAutoRecoveryRatio"]))
    out.append("react stagger frames=%d buffer=%d damagefactor=%s regen_hp=%s   # dwStopOnDamage (rigidez ao apanhar [EST semantica]) / iNextAttackCount (folga de input do combo) / fDamagefactor / fIncHP do template"
               % (ex["dwStopOnDamage"], ex["iNextAttackCount"], f3(ex["fDamagefactor"]), f3(ex["fIncHP"])))
    pk = ("fWalkSpeed", "fRunSpeed", "fJumpYSpeed", "fJumpXSpeed", "fRunJumpYSpeed", "fRunJumpXSpeed", "fDashJumpYSpeed", "fDashJumpXSpeed", "fDoubleJumpYSpeed", "fDoubleJumpXSpeed")
    out.append("phys walk=%d run=%d jumpy=%d jumpx=%d runjumpy=%d runjumpx=%d dashjumpy=%d dashjumpx=%d dbljumpy=%d dbljumpx=%d gravity=%d   # px/s e px/s^2 (u*320*55); gravity = Fall_Speed 0.0015 de CommonAction.stg [EST: valor padrao inferido]"
               % (tuple(round(ex[k] * VK) for k in pk) + (round(0.0015 * AK),)))
    out.extend(common)
    nhit = 0; covered = []
    # --- golpes base
    items = []
    for k in ORDER:
        if k in atks and k in ids: items.append((k, ids[k], atks[k]))
    for k, mid, (chain, nxt, reach) in items:
        body = None
        for nm in i2n.get(mid, []):
            if nm in funcs: body = funcs[nm][1]; break
        if body is None: continue
        fi = frm_info(mid); nf = fi[0] if fi else 60
        R = parse_body(body, dt, nf)
        if R["chain"]:
            n, tgt, cond = R["chain"]
            out.append("combo %s next_from_frame %d next=%s buffer=%d input=%s" % (k, n, nxt, ex["iNextAttackCount"], "atk" if cond else "-") +
                       "   # avanca em frame >= N se Next_Attack_Count==255 (tecla de ataque apertada durante a anim); cancelamentos dash/pulo NAO existem nos scripts")
        if k.startswith("atk") and not R["chain"] and k != "atk5": pass
        out.extend(hit_lines(k, R, mid, nf, reach, wlen)); nhit += len(R["hits"])
        out.extend(body_lines(k, R, nf, ex["iNextAttackCount"]))
        covered.append(k)
    # --- custo de especiais (skills.txt) e golpes de skills
    spm = {}
    for l in src:
        m = re.match(r"skillatk (\d+) slot=(\w+) .*? hits=(\S+) .*? mid=(MID_\w+) seq=(\d+)", l)
        if not m: continue
        sid, slot, hits, mn, seq = int(m.group(1)), m.group(2), m.group(3), m.group(4), int(m.group(5))
        name = "sk%d_%s" % (sid, slot) + ("" if seq == 1 else ".%d" % seq)
        if mn in funcs and mn in n2i:
            fi = frm_info(n2i[mn]); nf = fi[0] if fi else 60
            R = parse_body(funcs[mn][1], dt, nf)
            if R["hits"] or R["supers"] or R["moves"]:
                rch = None
                if R["chain"]:
                    out.append("combo %s next_from_frame %d next=%s buffer=%d input=atk   # skill slot=%s motion=%s" % (name, R["chain"][0], R["chain"][1], ex["iNextAttackCount"], slot, mn))
                out.append("# combat skill %d slot=%s motion=%s" % (sid, slot, mn))
                out.extend(hit_lines(name, R, n2i[mn], nf, 100.0, wlen)); nhit += len(R["hits"])
                out.extend(body_lines(name, R, nf, 0))
        if sid in skills and skills[sid][0] != "-":
            out.append("mpcost %s %s cooldown=%s   # Mana (barras) e CoolTime (s) de SlotSkill em skills.txt" % (name, skills[sid][0], skills[sid][1]))
    sk = {}
    try:
        for l in open(os.path.join(ROOT, "converted", "skills", "skills.txt"), encoding="utf-8"):
            m = re.match(r"skill (\d+) char=(\d+) job=(\d+) .*? atk=(sp\d) .*? mana=(\S+) cool=(\S+)", l)
            if m and int(m.group(2)) == c and int(m.group(3)) == j and (d.startswith("form_") is False): sk.setdefault(m.group(4), (m.group(5), m.group(6)))
    except Exception: pass
    for k in ("sp1", "sp2", "sp3", "sp4"):
        if k in covered or k in atks:
            if k in sk and sk[k][0] != "-": out.append("mpcost %s %s cooldown=%s   # SlotSkill do skills.txt" % (k, sk[k][0], sk[k][1]))
            else:
                mp = re.search(r"atk %s .*? mp=(\d+)" % k, "\n".join(src))
                if mp: out.append("mpcost %s %s cooldown=-   # [EST] barras = N do especial; sem skill em skills.txt" % (k, mp.group(1)))
    # resolve placeholders
    out = [l for l in out if l != "COMBO_PLACEHOLDER"]
    open(cp, "w", encoding="utf-8", newline="\n").write("\n".join(src + out) + "\n")
    return nhit, len(out), covered


def main():
    ap = argparse.ArgumentParser(); ap.add_argument("--all", action="store_true"); ap.add_argument("--dir", action="append")
    a = ap.parse_args()
    n2i = X.load_enum(); i2n = {}
    for n, i in n2i.items(): i2n.setdefault(i, []).append(n)
    skills = load_skills(); X.idx_init()
    common = common_reactions(n2i)
    base = os.path.join(ROOT, "converted", "chars")
    dirs = a.dir or sorted(os.listdir(base), key=lambda s: (s.startswith("form_"), [int(x) if x.isdigit() else x for x in re.split(r"_", s)]))
    tot = 0
    for d in dirs:
        try: r = process_dir(d, n2i, i2n, skills, common)
        except Exception as ex:
            import traceback; traceback.print_exc(); print(d, "FALHOU", repr(ex)); continue
        if r: print("%-14s hits=%-3d linhas=%-3d atks=%s" % (d, r[0], r[1], ",".join(r[2]))); tot += r[0]
    print("total de hits:", tot)

if __name__ == "__main__": main()

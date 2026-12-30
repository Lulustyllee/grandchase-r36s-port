#!/usr/bin/env python3
"""Movimento/acabamento por personagem -> converted/moves/<id>[_<job>].txt (+ converted/moves/<id>[_<job>]/*.bin GCA2).
Formato e regras de uso em docs/movimentos.md.
Uso: python tools/moves_export.py --char 5 [--job 2] | --all [--jobs] [--noanim]
Le SO dados do usuario (game_data/*.kom, extracted/{Char_Script,playertemplate}); nada do exe/DLL.
Fontes: playertemplate<c>_<j>.lua (Motion/Speed/Weapon/Slash/FaceLiftMesh), Char_Script/*StateFunc* e *Script* (teclas e
transicoes: parser em _luamoves.py), SetFaceLift.stg (expressoes por motion/frame), MotionEnum.stg, .frm dos KOM.
So le tools/chars_export.py (import) e converted/chars (hash p/ nao duplicar anims); escreve so em converted/moves e extracted/_moves_tmp."""
import os, re, sys, glob, hashlib, shutil, argparse, pickle, io
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
TMP = os.path.join(ROOT, "extracted", "_moves_tmp")
os.environ["GC_SCRATCH"] = TMP
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import chars_export as CE
CE.SCR = TMP
import convert as C
import _luamoves as L
from PIL import Image

OUT = os.path.join(ROOT, "converted", "moves"); CHARS = os.path.join(ROOT, "converted", "chars")
PX = 17600.0            # u/tick -> px/s (320 px/un x 55 ticks/s), igual a combat_export
NAMES = CE.NAMES

def rd(p): return CE.rd(p)
def enum():
    """MotionEnum.stg: nome -> id, com aliases (MID_A = MID_B)."""
    t = L.clean(rd(os.path.join(CE.CS, "MotionEnum.stg")))
    n2i = {n: int(i) for n, i in re.findall(r"^(MID_\w+)\s*=\s*(-?\d+)", t, re.M)}
    for n, a in re.findall(r"^(MID_\w+)\s*=\s*(MID_\w+)", t, re.M):
        if a in n2i: n2i.setdefault(n, n2i[a])
    return n2i
def nocomment(s): return L.clean(s)

# ------------------------------------------------------------------ cache de scripts
_DEFS = None
def defs():
    global _DEFS
    if _DEFS is None:
        pk = os.path.join(TMP, "defs2.pkl"); newest = max(os.path.getmtime(os.path.join(CE.CS, f)) for f in os.listdir(CE.CS))
        if os.path.exists(pk) and os.path.getmtime(pk) > max(newest, os.path.getmtime(L.__file__)): _DEFS = pickle.load(open(pk, "rb"))
        else:
            _DEFS = L.load_all(CE.CS); pickle.dump(_DEFS, open(pk, "wb"))
    return _DEFS

# ------------------------------------------------------------------ template
def brace(t, i):
    """texto do bloco { } que comeca em t[i]=='{' (sem comentarios)."""
    d = 0
    for j in range(i, len(t)):
        if t[j] == "{": d += 1
        elif t[j] == "}":
            d -= 1
            if d == 0: return t[i + 1:j]
    return t[i + 1:]

def block(t, name):
    m = re.search(r"\b%s\s*=\s*\{" % name, t)
    return brace(t, m.end() - 1) if m else None

def parse_template(c, j):
    p = os.path.join(CE.PT, "playertemplate%d_%d.lua" % (c, j))
    if not os.path.exists(p): return None
    t = L.clean(rd(p)); T = dict(text=t)
    sp = block(t, "Speed") or ""
    T["speed"] = {k: float(v) for k, v in re.findall(r"\b(f\w+Speed)\s*=\s*(-?[\d.]+)", sp)}
    T["scal"] = {k: float(v) for k, v in re.findall(r"\b(fIncHP|dwStopOnDamage|iNextAttackCount|fDamagefactor|iFastInputNeedCount|iRefelectionRate|iJumpAtkNoCheckContact)\s*=\s*(-?[\d.]+)", t)}
    mo = block(t, "Motion") or ""
    roles = {}
    for k, v in re.findall(r"\b([A-Z][A-Z0-9_]*)\s*=\s*(MID_\w+|-?\d+)\s*,", mo):
        roles.setdefault(k, v)
    T["roles"] = roles
    sp_ = re.search(r"SPECIAL_ADD_MOTION\s*=\s*\{([^}]*)\}", mo)
    T["specials"] = [x.strip() for x in sp_.group(1).split(",") if x.strip()] if sp_ else []
    wb = block(t, "Weapon") or ""
    T["weapon"] = {k: tuple(float(x) for x in v) for k, *v in re.findall(r"\b(\w*(?:Base|End))\s*=\s*\{\s*x\s*=\s*(-?[\d.]+)\s*,\s*y\s*=\s*(-?[\d.]+)\s*,\s*z\s*=\s*(-?[\d.]+)", wb)}
    T["wbone"] = {k: int(v) for k, v in re.findall(r"\b(iWeaponBoneIndex|iLeftWeaponBoneIndex)\s*=\s*(\d+)", t)}
    sl = block(t, "Slash") or ""
    m1 = re.search(r'Texture\s*=\s*"([^"]+)"', sl); m2 = re.search(r"Index\s*=\s*(\d+)", sl)
    T["slash"] = (m1.group(1), int(m2.group(1))) if m1 and m2 else None
    T["faces"] = {}
    for mf in re.finditer(r"\bFaceLiftMesh\s*=\s*\{", t):     # alguns templates repetem o bloco (o 1o e a versao curta antiga)
        fl = brace(t, mf.end() - 1)
        for m in re.finditer(r'ID\s*=\s*(FACE_LIFT_\w+)\s*,\s*MESH\s*=\s*"([^"]+)"\s*,\s*TEXTURE\s*=\s*"([^"]+)"', fl):
            T["faces"][m.group(1)] = (m.group(2), m.group(3))
    T["mids"] = sorted(set(re.findall(r"\bMID_\w+", t)))
    return T

# ------------------------------------------------------------------ classificacao de motions
CAT_RULES = [
    ("land",     re.compile(r"LAND(?!ER)|LANDING")),
    ("jumpatk",  re.compile(r"JUMP\w*ATK|AIR\w*ATK|ATK\w*JUMP|JUMPATK")),
    ("dashatk",  re.compile(r"DASH\w*ATK|ATK\w*DASH|RUN\w*ATK")),
    ("teleport", re.compile(r"TELEPORT|BLINK|WARP")),
    ("fly",      re.compile(r"(?<![A-Z])FLY(?!ATK)|GLIDE|HOVER|AERIAL|STOMP|AIR_?WALK")),
    ("defense",  re.compile(r"DEF[EF]N[CS]E|GUARD|SHIELD")),
    ("evade",    re.compile(r"EVASION|BACK_?STEP|DODGE|SLID|ROLL|STEP\b|_STEP_")),
    ("climb",    re.compile(r"CLIMB|LADDER")),
    ("jump",     re.compile(r"JUMP")),
    ("dash",     re.compile(r"DASH|_RUN\b|_RUN_|^MID_\w*RUN$")),
    ("walk",     re.compile(r"WALK")),
    ("wait",     re.compile(r"WAIT")),
]
REACT_RE = re.compile(r"DAMAGE|HITTED|DOWN|STAND_?UP|FRONTFALL|FRONT_FALL|FATAL|WAKE|GET_?UP|FALL(?!_BACK_ATK)|DROP|STUN|HOLD|FREEZ|PIERCING|BIGDAMAGE|SMALLDAMAGE")
ATK_RE = re.compile(r"ATK|ATTACK|COMBO")
def category(n):
    if "SKILL_" in n or "SPECIAL" in n or "FURY" in n or "ARROWDEF" in n or "ARROW_" in n: return None
    for k, r in CAT_RULES:
        if r.search(n): return k
    return None

# ------------------------------------------------------------------ condicoes
KEYRE = re.compile(r"(not\s+)?g_kControls\.(\w+)(\s*==\s*(true|false))?")
def cinfo(conds):
    s = " && ".join(x.strip() for x in conds if x.strip() and x.strip() != "bKeyProc")
    keys = []; skill = []; fx = []; fr = []; contact = None; other = []
    for m in KEYRE.finditer(s):
        neg = bool(m.group(1)) or m.group(4) == "false"; k = ("!" if neg else "") + m.group(2)
        if k not in keys: keys.append(k)
    for m in re.finditer(r"(not\s+)?(?:Player[:.]\s*)?(?:CheckSkill|IsLearnedSkill|CheckEquipSkill)\s*\(\s*(\w+)", s):
        k = ("!" if m.group(1) else "") + m.group(2)
        if k not in skill: skill.append(k)
    for m in re.finditer(r"(not\s+)?(?:Player[:.]\s*)?IsMagicEffect\s*\(\s*(\w+)", s):
        k = ("!" if m.group(1) else "") + m.group(2)
        if k not in fx: fx.append(k)
    for m in re.finditer(r"(?:GetFrame\s*\(\s*\)|\biFrame)\s*(>=|<=|==|~=|<|>)\s*(-?\d+)", s):
        v = m.group(1) + m.group(2)
        if v not in fr: fr.append(v)
    m = re.search(r"(not\s+)?Player\.IsContact(\s*==\s*(true|false))?|(not\s+)?Player:IsContact\s*\(\s*\)", s)
    if m:
        neg = bool(m.group(1) or m.group(4)) or m.group(3) == "false"; contact = 0 if neg else 1
    els = any(x.strip().startswith(("else", "elseif")) for x in conds)
    out = []
    if keys: out.append("keys=" + ",".join(keys))
    if contact is not None: out.append("contact=%d" % contact)
    if fr: out.append("fr=" + "&".join(fr))
    if skill: out.append("skill=" + ",".join(skill))
    if fx: out.append("fx=" + ",".join(fx))
    if els: out.append("else=1")
    if re.search(r"Next_Attack_Count\s*==\s*255", s): out.append("nextatk=1")
    if " or " in s: out.append("or=1")
    return out, re.sub(r"\s+", " ", s)[:220]

class Ctx:
    def __init__(self, n2i):
        self.n2i = n2i; self.i2n = {}
        for n, i in n2i.items(): self.i2n.setdefault(i, n)
    def tgt(self, a):
        a = a.strip()
        if re.match(r"^MID_\w+$", a): return a, self.n2i.get(a, -1)
        if re.match(r"^\d+$", a): return self.i2n.get(int(a), "MID_%s" % a), int(a)
        return None, -1

KNOWN_EXE = re.compile(r"^(On[A-Z]\w*|DashJumpFunc|CheckPortal|IsHit\w+)$")

def expand(owner_key, depth, via, seen, ctxl):
    """eventos (com inline de StateFunc/funcoes globais definidas nos scripts) de uma definicao."""
    D = defs(); r = D.get(owner_key)
    if not r: return []
    out = []
    for e in r[1]:
        e = dict(e); e["cond"] = ctxl + e["cond"]; e["via"] = via
        if e["k"] == "call" and depth < 3 and ("SF", e["tgt"]) in D and ("SF", e["tgt"]) not in seen:
            out += expand(("SF", e["tgt"]), depth + 1, (via + ">" if via else "") + e["tgt"], seen | {("SF", e["tgt"])}, e["cond"])
        elif e["k"] == "gcall":
            if ("FN", e["tgt"]) in D and depth < 3 and ("FN", e["tgt"]) not in seen:
                out += expand(("FN", e["tgt"]), depth + 1, (via + ">" if via else "") + e["tgt"], seen | {("FN", e["tgt"])}, e["cond"])
            elif KNOWN_EXE.match(e["tgt"]):
                e["k"] = "exe"; out.append(e)
        else: out.append(e)
    return out

def motion_events(mid, ctx):
    """-> lista de linhas 'ev' para um motion (StateFunc + Player_Action)."""
    lines = []
    for kind, tag in (("SF", "sf"), ("PA", "pa")):
        for e in expand((kind, mid), 0, "", {(kind, mid)}, []):
            f, raw = cinfo(e["cond"]); extra = list(f)
            if e.get("via"): extra.append("via=" + e["via"])
            k = e["k"]
            if k == "motion":
                tn, ti = ctx.tgt(e["tgt"])
                if tn is None: a = "go ?expr id=-1"; raw = (raw + " | tgt=" + e["tgt"])[:220]
                else: a = "go %s id=%d" % (tn, ti)
                a += " how=%s" % ("change" if e["fn"] != "SetMotion" else "set")
                if e["frame"] is not None: a += " frame=%d" % e["frame"]
            elif k == "speed":
                a = "speed %s %s" % ({"x_speed": "x", "y_speed": "y", "fall_speed": "fall"}.get(e["var"], e["var"]), e["expr"].replace(" ", ""))
            elif k == "nocontact": a = "nocontact %s" % e["expr"].replace(" ", "")
            elif k == "directmove": a = "directmove %s" % e["expr"].replace(" ", "")
            elif k == "armor": a = "%s %s" % (e["fn"].lower(), e["expr"].replace(" ", ""))
            elif k == "afterimage": a = "%s" % e["fn"].lower()
            elif k == "face": a = "face %s" % e["face"]
            elif k == "nextatk": a = "nextatk %s" % e["expr"].replace(" ", "")
            elif k == "exe": a = "exe %s" % e["tgt"]
            elif k == "misc":
                if e["fn"] in ("SetFrame",): continue
                a = "%s %s" % (e["fn"].lower(), e["expr"].replace(" ", ""))
            else: continue
            ln = "ev %s %s %s | %s # %s" % (mid, tag, a, " ".join(extra) if extra else "-", raw)
            if ln not in lines: lines.append(ln)          # helpers chamados varias vezes geram o mesmo evento
    return lines

# ------------------------------------------------------------------ expressoes (SetFaceLift.stg)
_FACE = None
def facemaps():
    global _FACE
    if _FACE is None:
        t = L.clean(rd(os.path.join(CE.CS, "SetFaceLift.stg"))); _FACE = {}
        for m in re.finditer(r"^Face_(\d+)\s*=\s*\{", t, re.M):
            body = brace(t, m.end() - 1); ent = []
            for mm in re.finditer(r"MOTION_ID\s*=\s*(\w+)\s*,(.*?)(?=MOTION_ID|MOTION_FILE_NAME|\Z)", body, re.S):
                for r in re.finditer(r"MIN_FRAME\s*=\s*(\d+)\s*,\s*MAX_FRAME\s*=\s*(\d+)\s*,\s*FACE_TYPE\s*=\s*(\w+)", mm.group(2)):
                    ent.append((mm.group(1), int(r.group(1)), min(int(r.group(2)), 999999), r.group(3)))
            _FACE.setdefault(int(m.group(1)), ent)
    return _FACE

# ------------------------------------------------------------------ anims
_POOL = None
def pool():
    global _POOL
    if _POOL is None:
        _POOL = {}
        for p in sorted(glob.glob(os.path.join(CHARS, "*", "player_*.bin")) + glob.glob(os.path.join(CHARS, "*", "player_anim.bin"))):
            h = hashlib.sha1(open(p, "rb").read()).hexdigest(); _POOL.setdefault(h, os.path.relpath(p, os.path.join(ROOT, "converted")).replace("\\", "/"))
    return _POOL

def frm_info(mid):
    b = CE.motion_bytes(mid)
    if not b: return None
    fp = os.path.join(TMP, "probe.frm"); open(fp, "wb").write(b)
    nf, nb, fr = CE._PF(fp)
    ys = [f[1] for f in fr]; xs = [f[0] for f in fr]
    return dict(path=b, nf=nf, nb=nb, ymin=min(ys), ymax=max(ys), xsum=sum(xs), ys=ys)

# ------------------------------------------------------------------ slash
def slash_info(name, row):
    mp = CE.KomIdx("t00", ["Texture/texture00.kom"])      # indice ja existente (cache idx_t00.pkl)
    b = mp.get(name)
    if not b: return None
    im = Image.open(io.BytesIO(b)).convert("RGBA"); w, h = im.size; rh = max(1, h // 16)
    px = [im.getpixel((x, y)) for x in range(w) for y in range(min(h - 1, row * rh), min(h, row * rh + rh))]
    px = [p for p in px if p[3] > 16] or px
    n = max(1, len(px)); col = tuple(sum(p[i] for p in px) // n for i in range(3))
    return im, "#%02x%02x%02x" % col, rh, w, h

# ------------------------------------------------------------------ exportacao de 1 personagem/classe
def sel_motions(c, j, T, n2i):
    """-> (ordem de roles, dict mid -> info)"""
    roles = T["roles"]; sel = {}
    def add(mid, cat, role=None):
        if mid not in n2i: return
        e = sel.setdefault(mid, dict(cat=cat, roles=[]))
        if role and role not in e["roles"]: e["roles"].append(role)
        if e["cat"] in ("other", None) and cat: e["cat"] = cat
    for k, v in roles.items():
        if v.startswith("MID_"):
            if k in ("SELECT", "START", "WIN", "RESULT_WIN", "RESULT_LOSE", "JOKE") or k.startswith("SPECIAL") and k.endswith(("_W", "_B")): continue
            cat = {"WAIT": "wait", "FATAL_WAIT": "react", "WALK": "walk", "RUN": "dash", "DASH": "dash", "DASH_ATK": "attack", "JUMP_READY": "jump", "JUMP": "jump",
                   "JUMP_ATK": "attack", "JUMP_DASH": "dash", "JUMP_DASH_ATK": "attack", "DOUBLE_JUMP": "jump", "DOUBLE_JUMP_ATK": "attack", "DOUBLE_JUMP_LAND": "land",
                   "GROUND_DOWN_DASH": "evade", "CATCH": "react", "WAKE": "react", "CRITICAL_ATK": "attack", "DOUBLE_ATK": "attack", "ATK1": "attack", "ATKEND": "attack",
                   "ATK1_FASTINPUT": "attack", "DOWN_STAND_UP_EVASION": "evade", "ARROWDEF_GROUND1": "defense", "ARROWDEF_GROUND2": "defense", "ARROWDEF_SKY": "defense",
                   "ARROW_REFLECTION": "defense", "SAVING_EVASION": "evade", "SAVING_ATTACK": "attack", "BURNNING_CHARGE": "other", "BURNNING_ACTIVE": "other", "SAVING_STANCE": "other"}.get(k)
            if cat: add(v, cat, k)
    # faixa ATK1..ATKEND
    a1, ae = roles.get("ATK1"), roles.get("ATKEND")
    if a1 in n2i and ae in n2i:
        n1, n2 = a1, ae; combo = []
        t1, t2 = re.split(r"(\d+)", n1), re.split(r"(\d+)", n2)
        d = [q for q in range(len(t1)) if len(t1) == len(t2) and t1[q] != t2[q]]
        if len(d) == 1 and t1[d[0]].isdigit():
            nm = ["".join(t1[:d[0]] + [str(q)] + t1[d[0] + 1:]) for q in range(int(t1[d[0]]), int(t2[d[0]]) + 1)]
            combo = [x for x in nm if x in n2i]
        if not combo: combo = [m for m in (n1, n2) if m in n2i]
        for k_, m in enumerate(combo[:6]): add(m, "attack", "ATK%d" % (k_ + 1))
    for k_, m in enumerate(T["specials"][:3]): add(m, "attack", "SPECIAL%d" % (k_ + 1))
    for mid in T["mids"]:
        if mid in sel or mid not in n2i: continue
        cat = category(mid)
        if cat: add(mid, cat)
        elif "SKILL_" not in mid and "SPECIAL" not in mid and "FURY" not in mid and "COMMON" not in mid and REACT_RE.search(mid) and not ATK_RE.search(mid): add(mid, "react")
        elif "SKILL_" not in mid and "SPECIAL" not in mid and "FURY" not in mid and ATK_RE.search(mid) and ("DASH" in mid or "JUMP" in mid or "CRITICAL" in mid or "DOUBLE" in mid or "BACK" in mid or "FLY" in mid): add(mid, "attack")
    for mid in ("MID_COMMON_SMALLDAMAGE", "MID_COMMON_BIGDAMAGE", "MID_COMMON_DOWN_AND_STANDUP", "MID_COMMON_DOWN_IN_SKY", "MID_COMMON_DROP",
                "MID_COMMON_FRONTDOWN_AND_STANDUP", "MID_COMMON_DAMAGED_BY_FLYATK", "MID_COMMON_FRONT_FALL_DOWN", "MID_COMMON_SLIDING",
                "MID_COMMON_DAMAGED_BY_GUARD", "MID_COMMON_SMALLDAMAGE_NO_COUNTER", "MID_COMMON_BIGDAMAGE_NO_COUNTER", "MID_COMMON_DOWN_AND_STANDUP_NO_COUNTER",
                "MID_COMMON_STUN", "MID_COMMON_SLOW_BIGDAMAGE", "MID_COMMON_DOWN_IN_SKY_NO_CONTACT"):
        add(mid, "react", "COMMON")
    return sel

def export_one(c, j, anims=True):
    n2i = enum(); ctx = Ctx(n2i)
    T = parse_template(c, j)
    if not T: print("sem playertemplate%d_%d" % (c, j)); return False
    tag = str(c) if j == 0 else "%d_%d" % (c, j)
    CE.idx_init()
    sel = sel_motions(c, j, T, n2i)
    outdir = os.path.join(OUT, tag); shutil.rmtree(outdir, ignore_errors=True); os.makedirs(outdir)
    info = {mid: frm_info(n2i[mid]) for mid in sel}
    # ---- anims (mesmo avatar/esqueleto do chars_export)
    files = {}; why = {}
    if anims:
        got = CE.make_avatar(c, j, outdir, False)
        if got:
            tmp = os.path.join(TMP, "w%d_%d" % (c, j)); shutil.rmtree(tmp, ignore_errors=True); os.makedirs(tmp)
            mots = []
            for mid, inf in info.items():
                if not inf: why[mid] = "sem .frm no build"; continue
                fp = os.path.join(tmp, "%d.frm" % n2i[mid]); open(fp, "wb").write(inf["path"])
                try: nf, nb, _ = CE._trim(fp)
                except Exception: why[mid] = "frm ilegivel"; continue
                if nb != CE.TARGET_NN[0]: why[mid] = "%d ossos != esqueleto %d" % (nb, CE.TARGET_NN[0]); continue
                mots.append((fp, "%s.bin" % mid[4:].lower()))
            n = len(got); C.OUT = tmp
            C.parse_frm = CE._trim
            try:
                parts = [(p, i / n, 1.0 / n) for i, (p, _) in enumerate(got)]
                nb_ = [len({v[5] for v in C.parse_p3m(p)["V"]}) for p, _, _ in parts]
                b_ = max(range(len(parts)), key=lambda i: nb_[i]); parts = [parts[b_]] + parts[:b_] + parts[b_ + 1:]
                C.build(parts, mots, "player")
            finally: C.parse_frm = CE._PF
            P = pool()
            for fp, name in mots:
                dst = os.path.join(tmp, name); b = open(dst, "rb").read(); h = hashlib.sha1(b).hexdigest()
                if h in P: files[name] = P[h]; continue
                shutil.move(dst, os.path.join(outdir, name)); rel = "moves/%s/%s" % (tag, name); P[h] = rel; files[name] = rel
            shutil.rmtree(tmp, ignore_errors=True)
        else: print("  sem avatar compativel p/ %d/%d: sem anims" % (c, j))
    def afile(mid):
        n = "%s.bin" % mid[4:].lower()
        return files.get(n, "-")

    L_ = []; add = L_.append
    add("# gerado por tools/moves_export.py (char %d job %d %s). Formato: docs/movimentos.md. [EST] = nao esta nos dados" % (c, j, NAMES[c]))
    add("char %d %d name=%s" % (c, j, NAMES[c]))
    sp = T["speed"]
    def pxs(k): return round(sp.get(k, 0) * PX, 1)
    add("speed walk=%g run=%g jumpy=%g jumpx=%g runjumpy=%g runjumpx=%g dashjumpy=%g dashjumpx=%g dbljumpy=%g dbljumpx=%g   # px/s (u/tick*%d)"
        % (pxs("fWalkSpeed"), pxs("fRunSpeed"), pxs("fJumpYSpeed"), pxs("fJumpXSpeed"), pxs("fRunJumpYSpeed"), pxs("fRunJumpXSpeed"),
           pxs("fDashJumpYSpeed"), pxs("fDashJumpXSpeed"), pxs("fDoubleJumpYSpeed"), pxs("fDoubleJumpXSpeed"), PX))
    add("speed_raw " + " ".join("%s=%g" % (k, v) for k, v in sorted(sp.items())) + "   # u/tick")
    sc = T["scal"]
    add("tmpl " + " ".join("%s=%g" % (k, v) for k, v in sorted(sc.items())))
    # roles
    rl = ["# --- roles do template (Motion): -1 = nao existe nesta classe"]
    for k, v in T["roles"].items():
        if v.startswith("SID_") or k in ("ID", "CARTOON", "BONEID", "POS_Z"): continue
        if v.startswith("MID_"):
            mid = v; i = n2i.get(mid, -1); inf = info.get(mid)
            rl.append("role %s %s id=%d frames=%s anim=%s" % (k, mid, i, inf["nf"] if inf else "-", afile(mid) if inf else "-" if mid in sel else "-"))
        elif v.lstrip("-").isdigit():
            if int(v) == -1: rl.append("role %s -1 id=-1" % k)
            elif k.startswith(("iFast", "iJump", "iRef", "ENABLE")): pass
            else: rl.append("role %s MID_%s id=%d frames=- anim=-   # numero cru" % (k, v, int(v)))
    L_ += rl
    # saltos
    r = T["roles"]
    def fr(k):
        m = r.get(k); inf = info.get(m) if m else None
        return "%s/%d" % (m, inf["nf"]) if inf else "-"
    jm = r.get("JUMP"); ji = info.get(jm) if jm else None
    add("# --- pulo: pronto -> subida -> queda -> pouso (frames dos .frm; queda = frame para o qual os scripts pulam ao reentrar no ar)")
    falls = fall_frames(jm, ctx) if jm else []
    jline = "jump ready=%s air=%s dash=%s atk=%s dashatk=%s double=%s double_atk=%s double_land=%s" % (
        fr("JUMP_READY"), fr("JUMP"), fr("JUMP_DASH"), fr("JUMP_ATK"), fr("JUMP_DASH_ATK"), fr("DOUBLE_JUMP"), fr("DOUBLE_JUMP_ATK"), fr("DOUBLE_JUMP_LAND"))
    if falls: jline += " fall_frame=%d" % falls[0]
    elif ji: jline += " fall_frame=%d   # [EST] 2/3 da anim (nenhum script reentra nesse motion)" % (ji["nf"] * 2 // 3)
    add(jline)
    if ji:
        ys = ji["ys"]; add("jump_rooty ymin=%.3f ymax=%.3f   # altura da raiz do .frm (visual; a trajetoria vem de jumpy/gravity)" % (ji["ymin"], ji["ymax"]))
    # motions
    add("# --- motions de movimento/defesa/reacao/ataque: motion <MID> cat= id= frames= anim= [roles=] rooty= rootx= [sem anim: why]")
    order = ["wait", "walk", "dash", "jump", "land", "jumpatk", "dashatk", "attack", "defense", "evade", "teleport", "fly", "climb", "react", "other"]
    bycat = {}
    for mid, e in sel.items(): bycat.setdefault(e["cat"] if e["cat"] in order else "other", []).append(mid)
    for cat in order:
        for mid in sorted(bycat.get(cat, []), key=lambda m: n2i[m]):
            inf = info[mid]; e = sel[mid]
            if not inf:
                add("motion %s cat=%s id=%d frames=- anim=- roles=%s   # sem .frm no build" % (mid, cat, n2i[mid], ",".join(e["roles"]) or "-")); continue
            add("motion %s cat=%s id=%d frames=%d anim=%s roles=%s rooty=%.3f,%.3f rootx=%.3f%s" % (
                mid, cat, n2i[mid], inf["nf"], afile(mid), ",".join(e["roles"]) or "-", inf["ymin"], inf["ymax"], inf["xsum"],
                "" if afile(mid) != "-" else "   # sem anim: %s" % why.get(mid, "anims desligadas")))
    # transicoes
    add("# --- ev <MID> sf|pa <acao> | <condicoes> # texto: StateFunc (sf, teclas por tick) / Player_Action (pa, por frame). Ver docs/movimentos.md")
    for cat in order:
        for mid in sorted(bycat.get(cat, []), key=lambda m: n2i[m]):
            evl = motion_events(mid, ctx)
            if cat == "attack": evl = [x.replace("ev %s sf go" % mid, "cancel %s sf go" % mid, 1).replace("ev %s pa go" % mid, "cancel %s pa go" % mid, 1) if " go " in x else x for x in evl]
            L_ += evl
    # rastro de arma
    add("# --- arma / rastro")
    wb = T["weapon"]
    if wb:
        add("weapon " + " ".join("%s=%g,%g,%g" % (k.lower(), *v) for k, v in wb.items()) + "   # espaco do osso da arma (u de modelo); comprimento = |z base - z end|")
    else: add("# weapon: sem Base/End no template (arma desenhada pelo proprio golpe/skill)")
    bones = dict(T["wbone"])
    for pid in CE.tutorial_parts(c, j):
        for k in CE.MODEL.map:
            m = re.match(r"liveabta%d_(\d+)\.p3m$" % pid, k)
            if m: bones.setdefault("liveabta%d" % pid, int(m.group(1)))
    add("weapon_bone " + (" ".join("%s=%d" % kv for kv in sorted(bones.items())) if bones else "right=11 left=14   # [EST] maos do esqueleto de 15 nos") + ("   # iWeaponBoneIndex do template / sufixo liveabta<id>_<osso>.p3m" if bones else ""))
    if T["slash"]:
        nm, row = T["slash"]; si = slash_info(nm, row)
        if si:
            im, col, rh, w, h = si
            os.makedirs(os.path.join(OUT, "fx"), exist_ok=True); C.write_tex(im, os.path.join(OUT, "fx", nm.replace(".dds", ".tex")))
            add("slash tex=fx/%s row=%d rows=16 rowpx=%d color=%s   # Slash.Index = faixa horizontal de %dpx da textura %dx%d; color = media RGB da faixa" % (nm.replace(".dds", ".tex"), row, rh, col, rh, w, h))
        else: add("slash tex=%s row=%d   # textura ausente" % (nm, row))
    else: add("# slash: sem tabela Slash")
    # janelas de rastro: [EST] = janela ativa do golpe (hit f0..f1 de combat_export)
    cp = os.path.join(CHARS, tag, "char.txt")
    if os.path.exists(cp):
        wins = {}
        for ln in open(cp, encoding="utf-8", errors="replace"):
            m = re.match(r"hit (atk\d|dashatk|airatk|flyatk|sp\d) (\d+) (\d+) ", ln)
            if m: wins.setdefault(m.group(1), []).append((int(m.group(2)), int(m.group(3))))
        for k, w_ in wins.items():
            f0 = min(a for a, b in w_); f1 = max(b for a, b in w_)
            if k.startswith("sp"): continue
            add("trail %s %d %d src=hit   # [EST] janela = primeiro hit.f0 .. ultimo hit.f1 de converted/chars; o gatilho real e do executavel" % (k, f0, f1))
    else: add("# trail: converted/chars/%s/char.txt ausente; rode combat_export" % tag)
    # rostos
    add("# --- rostos: faceset <FACE_LIFT_ID> mesh=<p3m> tex=<GCT1 128x128 em converted/moves/faces/>; facemap <MID> <f0> <f1> <FACE_LIFT_ID> (SetFaceLift.stg, id do personagem)")
    os.makedirs(os.path.join(OUT, "faces"), exist_ok=True)
    FC = CE.KomIdx("face2", ["Model/model_face.kom", "Texture/*face*.kom", "ResSet/Char_*.kom"])
    for fid, (mesh, tex) in T["faces"].items():
        b = FC.get(tex)
        if not b:
            add("# faceset %s mesh=%s tex=%s: textura ausente no build" % (fid, mesh, tex)); continue
        dst = os.path.join(OUT, "faces", tex.rsplit(".", 1)[0].lower() + ".tex")
        if not os.path.exists(dst):
            try: img = Image.open(io.BytesIO(b)).convert("RGBA"); C.write_tex(img, dst, maxw=512)
            except Exception as ex: add("# faceset %s: DDS ilegivel (%r)" % (fid, ex)); continue
        else: img = None
        add("faceset %s mesh=%s tex=faces/%s" % (fid, mesh, os.path.basename(dst)))
    mids = set(T["mids"]) | set(sel)
    nfm = 0
    for (mid, f0, f1, ft) in facemaps().get(c, []):
        if mid in mids:
            add("facemap %s %d %d %s" % (mid, f0, f1, ft)); nfm += 1
    add("face_hit FACE_LIFT_HITTED   # [EST] ao apanhar (motions de dano); nos dados HITTED so aparece em motions FATAL (facemap)")
    if not os.listdir(outdir): os.rmdir(outdir)           # tudo deduplicado contra converted/chars ou outra classe
    open(os.path.join(OUT, tag + ".txt"), "w", encoding="utf-8").write("\n".join(L_) + "\n")
    na = len([1 for m in sel if afile(m) != "-"]) if anims else 0
    print("char %d/%d %s: motions=%d anims=%d (novos=%d) ev=%d cancel=%d faceset=%d facemap=%d" % (
        c, j, NAMES[c], len(sel), na, len(os.listdir(outdir)) if os.path.isdir(outdir) else 0, sum(1 for x in L_ if x.startswith("ev ")), sum(1 for x in L_ if x.startswith("cancel ")),
        sum(1 for x in L_ if x.startswith("faceset")), nfm))
    return True

def fall_frames(jm, ctx):
    """SetMotion(<JUMP>) seguido de SetFrame(n) nos scripts -> n (frames de queda)."""
    res = {}
    for (k, nm), (f, evs) in defs().items():
        for e in evs:
            if e["k"] == "motion" and e["fn"] == "SetMotion" and e["tgt"].strip() == jm and e["frame"] and e["frame"] > 0:
                res[e["frame"]] = res.get(e["frame"], 0) + 1
    return [k for k, v in sorted(res.items(), key=lambda kv: -kv[1])]

def main():
    ap = argparse.ArgumentParser(); ap.add_argument("--char", type=int); ap.add_argument("--job", type=int, default=0)
    ap.add_argument("--all", action="store_true"); ap.add_argument("--jobs", action="store_true"); ap.add_argument("--noanim", action="store_true")
    a = ap.parse_args(); os.makedirs(OUT, exist_ok=True)
    if a.all:
        for c in range(20):
            for j in (range(4) if a.jobs else [0]):
                if os.path.exists(os.path.join(CE.PT, "playertemplate%d_%d.lua" % (c, j))):
                    try: export_one(c, j, not a.noanim)
                    except Exception as ex:
                        import traceback; traceback.print_exc(); print("char %d/%d FALHOU: %r" % (c, j, ex))
    elif a.char is not None: export_one(a.char, a.job, not a.noanim)
    else: ap.print_help()

if __name__ == "__main__": main()

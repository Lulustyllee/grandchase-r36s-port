#!/usr/bin/env python3
"""Exporta personagens jogaveis (GCM1/GCT1/GCA2 + char.txt) -> converted/chars/<id>[_<job>]/. Formato em docs/chars.md.
Uso: python -I tools/chars_export.py --char 0 [--job 0] | --all [--jobs]
Le SO dados do usuario (game_data/*.kom e extracted/{Char_Script,playertemplate,script}); nada do exe/DLL.
Fontes: MotionEnum.stg (nome->id), playertemplate<c>_<j>.lua (motions-chave, velocidades, SPECIAL1..3),
<Char>*Script.stg + *DamagesTemplate.lua (hits, encadeamento, dano, knockback), TutorialEquip.lua (avatar inicial)."""
import os, re, struct, sys, glob, pickle, shutil, argparse, zlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import convert as C
import kom_extract as K, _br
from PIL import Image

ROOT = C.ROOT; EX = C.EX; GD = os.path.join(ROOT, "game_data")
CS = os.path.join(EX, "Char_Script"); PT = os.path.join(EX, "playertemplate")
SCR = os.environ.get("GC_SCRATCH", os.path.join(ROOT, "extracted", "_chars_tmp"))
NAMES = ["Elesis", "Lire", "Arme", "Las", "Ryan", "Ronan", "Amy", "Jin", "Sieg", "Mari", "Dio", "Zero", "Ley", "Lupus", "Rin",
         "Asin", "Lime", "Edel", "Beigas", "Uno"]
UNIT_PX = 22000.0      # u/tick -> px/s da engine (0.007 -> 154, 0.015 -> 330: confere com WALK_SPEED/RUN_SPEED da engine)
LAUNCH_K = 14444.0     # u/tick -> px/s vertical (FLYATK 0.036 -> 520, igual a engine)
# valores que a engine usa para a Elesis e que NAO estao nos scripts (alcance/avanco/lancamento por golpe): [EST]
LEGACY0 = {"atk1": (95, 30, 0), "atk2": (95, 30, 0), "atk3": (100, 40, 0), "atk4": (100, 40, 0), "atk5": (115, 60, 300),
           "dashatk": (110, 160, 280), "airatk": (90, 0, 0), "flyatk": (100, 20, 520),
           "sp1": (170, 0, 320), "sp2": (330, 0, 360), "sp3": (210, 0, 480)}


def rd(p): return open(p, "rb").read().decode("cp949", "replace")
def nocomment(s): return re.sub(r"--[^\n]*", "", s)


# ---------------------------------------------------------------- KOM
def _entries(d):
    v, ent, off, flag = K.read_index(d); pos = off; out = []
    for e in ent:
        ro = off + e["rel_off"] if "rel_off" in e else pos
        out.append((e, ro)); pos = ro + e["csize"]
    return out

def _read(path, e, ro):
    raw = open(path, "rb").read()[ro:ro + e["csize"]] if False else None
    return raw

class KomIdx:
    """indice nome -> (kom, offset, csize, size) com cache em disco."""
    def __init__(self, tag, patterns, prio=lambda p: 0):
        self.f = os.path.join(SCR, "idx_%s.pkl" % tag); self.map = {}
        if os.path.exists(self.f): self.map = pickle.load(open(self.f, "rb")); return
        files = sorted({p for pat in patterns for p in glob.glob(os.path.join(GD, pat))}, key=lambda p: (prio(p), p))
        for p in files:
            d = open(p, "rb").read()
            try: ent = _entries(d)
            except Exception: continue
            for e, ro in ent:
                if e["alg"] != 0: continue
                self.map.setdefault(e["name"].lower(), (p, ro, e["csize"], e["size"]))
        os.makedirs(SCR, exist_ok=True); pickle.dump(self.map, open(self.f, "wb"))
    def get(self, name):
        r = self.map.get(name.lower())
        if not r: return None
        p, ro, cs, sz = r
        with open(p, "rb") as fh: fh.seek(ro); raw = fh.read(cs)
        return zlib.decompress(raw)

def _mprio(p):
    b = os.path.basename(p)
    return 0 if b.startswith("Renew_") else 1 if b.startswith(("Char_", "Skill_")) else 2
def _pprio(p): return 0 if "abta" in os.path.basename(p) else 1
MOT = None; MODEL = None; TEXI = None
def idx_init():
    global MOT, MODEL, TEXI
    skip = ("Pet", "Dun", "Desert", "Chaos", "Xenia", "Silverland", "pet", "Hero", "Azit", "Loading", "Saving")
    if MOT is None:
        fs = [os.path.relpath(p, GD) for p in glob.glob(os.path.join(GD, "ResSet", "*.kom")) + glob.glob(os.path.join(GD, "Motion", "motion_char*.kom"))
              if not os.path.basename(p).startswith(skip)]
        MOT = KomIdx("mot", [f.replace("\\", "/") for f in fs], _mprio)
        MODEL = KomIdx("model2", ["Model/model_abta*.kom", "ResSet/Char_*.kom"], _pprio); TEXI = KomIdx("tex2", ["Texture/tex_abta*.kom", "ResSet/Char_*.kom"], _pprio)
    return MOT

CHAIN = {}                                # mid -> (proximo mid, frame da troca ou None=fim): especiais em varias etapas
def frm_split(b):
    if b.startswith(b"Frm Ver 1.1\0"): nf, nb = struct.unpack_from("<HH", b, 12); o = 16
    else: nf, nb = b[0], b[1]; o = 2
    z = 9 + 64 * nb; return nf, nb, [b[o + z * f:o + z * (f + 1)] for f in range(nf)]
def motion_bytes(mid):
    """.frm do motion; se o script encadeia outra etapa (ChangeMotion), as animacoes saem emendadas."""
    b = motion_raw(mid); seen = {mid}
    while b and mid in CHAIN:
        nx, at = CHAIN[mid]; b2 = motion_raw(nx)
        if nx in seen or not b2: break
        f1, n1, A = frm_split(b); f2, n2, B = frm_split(b2)
        if n1 != n2:                      # nos extras ficam no fim: trunca ou completa com identidade
            idm = struct.pack("<16f", *[1.0 if q % 5 == 0 else 0.0 for q in range(16)])
            B = [x[:9 + 64 * n1] if n2 > n1 else x + idm * (n1 - n2) for x in B]
        base = len(A) - frm_split(motion_raw(mid))[0]
        if at is not None: A = A[:base + min(at, len(A) - base)]
        dx = struct.unpack_from("<f", A[-1], 1)[0] if A else 0.0
        B = [x[:1] + struct.pack("<f", struct.unpack_from("<f", x, 1)[0] + dx) + x[5:] for x in B]
        A = A + B; b = b"Frm Ver 1.1\0" + struct.pack("<HH", len(A), n1) + b"".join(A) + b"\0" * (4 * len(A)); seen.add(nx); mid = nx
    return b
def motion_raw(mid):
    idx_init()
    for n in ("%03d.frm" % mid, "%d.frm" % mid, "%04d.frm" % mid):
        r = MOT.get(n)
        if r: return r
    return None


# ---------------------------------------------------------------- enum / template / scripts
def load_enum():
    t = rd(os.path.join(CS, "MotionEnum.stg"))
    n2i = {n: int(i) for n, i in re.findall(r"^(MID_\w+)\s*=\s*(-?\d+)", t, re.M)}
    return n2i

def load_template(c, j):
    p = os.path.join(PT, "playertemplate%d_%d.lua" % (c, j))
    if not os.path.exists(p): return None
    t = nocomment(rd(p)); T = {}
    for k in ("fWalkSpeed", "fRunSpeed", "fJumpYSpeed", "fJumpXSpeed", "fRunJumpYSpeed", "fRunJumpXSpeed", "fDoubleJumpYSpeed", "fDashJumpYSpeed", "fIncHP"):
        m = re.search(r"\b%s\s*=\s*(-?[\d.]+)" % k, t); T[k] = float(m.group(1)) if m else None
    mo = t[t.index("Motion"):]
    for k in ("RUN", "ATK1", "ATKEND", "WAIT", "WALK", "DASH", "DASH_ATK", "JUMP", "JUMP_ATK", "JUMP_READY", "DOUBLE_JUMP", "SELECT"):
        m = re.search(r"\b%s\s*=\s*(MID_\w+)" % k, mo) or re.search(r"\b%s\s*=\s*(-?\d+)\s*," % k, mo); T[k] = m.group(1) if m else None
    m = re.search(r"SPECIAL_ADD_MOTION\s*=\s*\{([^}]*)\}", mo)
    T["SPECIALS"] = [x.strip() for x in m.group(1).split(",") if x.strip()] if m else []
    m = re.search(r"Weapon\s*=\s*\{\s*Base\s*=\s*\{[^}]*z\s*=\s*(-?[\d.]+)[^}]*\}\s*,\s*End\s*=\s*\{[^}]*z\s*=\s*(-?[\d.]+)", t, re.S)
    T["wlen"] = abs(float(m.group(1)) - float(m.group(2))) if m else None
    return T

_DT = None
def damages():
    global _DT
    if _DT is None:
        _DT = {}
        for p in glob.glob(os.path.join(CS, "*DamagesTemplate.lua")):
            t = nocomment(rd(p))
            for blk in re.split(r"\{\s*\n\s*Enum\s*=", t)[1:]:
                m = re.match(r'\s*"(\w+)"', blk); v = re.search(r"PhysicAtkMonster\s*=\s*([\d.]+)", blk)
                w = re.search(r"DamageToMonster\s*=\s*(-?[\d.]+)", blk)      # alguns (ex. SWORD_FIRE) usam DamageToMonster negativo
                val = float(v.group(1)) if v and float(v.group(1)) > 0 else (-float(w.group(1)) if w and float(w.group(1)) < 0 else 0.0)
                if m: _DT[m.group(1)] = val
    return _DT

_GD = None
def damage_tables():
    """Damage[DT_x] = {...} de todo o Char_Script (nomes unicos) -> {nome: {campo: valor|str}} com heranca PARENT."""
    global _GD
    if _GD is None:
        raw = {}
        for f in os.listdir(CS):
            if not f.lower().endswith((".stg", ".lua")): continue
            t = nocomment(rd(os.path.join(CS, f)))
            for m in re.finditer(r"Damage\[(DT_\w+)\]\s*=\s*\{(.*?)\n\}", t, re.S):
                d = {}
                for k in ("DAMAGETO_MONSTER", "PUSH_X_TO_MONSTER", "PUSH_Y_TO_MONSTER", "START_SCALE_X", "START_LOCATE_X", "DAMAGE_XSPEED", "START_LIFE"):
                    v = re.search(r"\b%s\s*=\s*(-?[\d.]+)" % k, m.group(2))
                    if v: d[k] = float(v.group(1))
                for k in ("ATTACK_TYPE_TO_MONSTER", "PARENT"):
                    v = re.search(r"\b%s\s*=\s*(\w+)" % k, m.group(2))
                    if v: d[k] = v.group(1)
                raw.setdefault(m.group(1), d)
        def res(n, depth=0):
            d = dict(raw.get(n, {})); par = d.get("PARENT")
            if par and par in raw and depth < 6:
                pd = res(par, depth + 1)
                for k, v in pd.items():
                    d.setdefault(k, v)
            return d
        _GD = {n: res(n) for n in raw}
    return _GD

def script_funcs(c):
    """todas as Player_Action[MID_x] dos scripts do personagem (incl. SkillTree) -> {MID: (arquivo, corpo)}."""
    N = NAMES[c]; F = {}
    pat = re.compile(r"^%s\d?(_\d)?(SkillTree\w*)?(Script)?\.(stg|lua)$" % N, re.I)
    for f in sorted(f for f in os.listdir(CS) if pat.match(f)):
        t = nocomment(rd(os.path.join(CS, f)))
        parts = re.split(r"Player_Action\[(MID_\w+)\]\s*=\s*function", t)
        for i in range(1, len(parts), 2): F.setdefault(parts[i], (f, parts[i + 1]))
    _chain(F); return F, damage_tables()

_NC = re.compile(r"WAIT|FAIL|BLOOD|EVIL|DAMAGE|DOWN|STANCE|_STOP|CANCEL|FORCED|STRONG|BY_DOG|NEPHILIM|_BACK")
def _chain(F):
    """emenda o corpo das etapas seguintes (ChangeMotion) no da 1a, com os frames deslocados."""
    global _N2I
    if _N2I is None: _N2I = load_enum()
    nx = {}
    for n, (f, b) in F.items():
        if "SPECIAL" not in n: continue
        for m in re.finditer(r"ChangeMotion\(\s*(MID_\w+)\s*\)", b):
            t = m.group(1)
            if t == n or t not in F or t not in _N2I or n not in _N2I or "SPECIAL" not in t or _NC.search(t.replace(n, "")): continue
            pre = b[:m.start()]; q = pre.rfind("if"); g = re.search(r"iFrame\s*(?:==|>=)\s*(\d+)", pre[q:]) if q >= 0 else None
            nx[n] = (t, int(g.group(1)) if g else None); break
    raw = {n: v for n, v in F.items()}
    for n in nx:
        if not motion_raw(_N2I[n]): continue
        CHAIN.setdefault(_N2I[n], (_N2I[nx[n][0]], nx[n][1])); cur = n; body = raw[n][1]; off = 0; seen = {n}
        while cur in nx and nx[cur][0] not in seen:
            t, at = nx[cur]; b1, b2 = motion_raw(_N2I[cur]), motion_raw(_N2I[t])
            if not b1 or not b2: break
            nf = frm_split(b1)[0]; off += min(at, nf) if at is not None else nf; o = off
            body += "\n" + re.sub(r"(iFrame\s*(?:==|>=|<=|>|<)\s*)(\d+)", lambda m: m.group(1) + str(int(m.group(2)) + o), raw[t][1]); seen.add(t); cur = t
        F[n] = (raw[n][0], body)
_N2I = None

BR = re.compile(r"(?:else)?if\s*\(\s*iFrame\s*(==|>=)\s*(\d+)\s*(?:and\s+iFrame\s*<=?\s*\d+\s*)?\)\s*then")
def parse_attack(body, GT, n2i):
    """-> dict(hits, dmgs, knock, launch, down, chain, next, proj, reach). Dano: template Elesis-style (StartAttack*) ou Damage[DT] (DAMAGETO_MONSTER)."""
    dt = damages(); segs = []; ms = list(BR.finditer(body))
    for k, m in enumerate(ms):
        end = ms[k + 1].start() if k + 1 < len(ms) else len(body)
        segs.append((m.group(1), int(m.group(2)), body[m.end():end]))
    hits = {}; chain = None; nxt = None; down = False; knock = []; launch = []; reach = []; proj = False
    for op, n, txt in segs:
        if op == "==":
            ds = []                                    # (valor, nome, tabela|None)
            for m in re.finditer(r"StartAttackPlayerDamageIndex\(\s*(DT_\w+)", txt): ds.append((dt.get(m.group(1)), m.group(1), None))
            for m in re.finditer(r"Player:StartAttack\(\s*([\d.]+)", txt): ds.append((float(m.group(1)), "lit", None))
            for m in re.finditer(r"AddDamage\w*\(\s*(DT_\w+)", txt):
                nm = m.group(1); g = GT.get(nm, {}); v = abs(g.get("DAMAGETO_MONSTER", 0.0)) or dt.get(nm, 0)
                if v > 0: ds.append((v, nm, g))
            ds = [d for d in ds if d[0]]
            if ds:
                mon = [d for d in ds if d[1].endswith("_MON")]
                v, nm, g = (mon or ds)[-1]             # ultimo = ramo sem skill; _MON = dano contra monstros
                hits[n] = v
                if g:
                    if g.get("ATTACK_TYPE_TO_MONSTER") == "ATTACKTYPE_DOWN": down = True
                    knock.append(abs(g.get("PUSH_X_TO_MONSTER", 0.0))); launch.append(g.get("PUSH_Y_TO_MONSTER", 0.0))
                    reach.append((g.get("START_LOCATE_X", 0.0) + g.get("START_SCALE_X", 0.0)) * 400)
                    if abs(g.get("DAMAGE_XSPEED", 0.0)) > 0.02: proj = True
                a = re.search(r"SetAttackProperty\(\s*ATTACKTYPE_(\w+)\s*,\s*ATTACKDIR_\w+\s*,\s*(-?[\d.]+)\s*,\s*(-?[\d.]+)", txt)
                if a:
                    if a.group(1) == "DOWN": down = True
                    knock.append(abs(float(a.group(2)))); launch.append(float(a.group(3)))
        else:
            m = re.search(r"ChangeMotion\(\s*(MID_\w+|\d+)\s*\)", txt)
            if m and chain is None:
                chain = n; nxt = int(m.group(1)) if m.group(1).isdigit() else n2i.get(m.group(1), -1)
    fr = sorted(hits)
    return dict(hits=fr, dmgs=[hits[f] for f in fr], proj=proj, chain=chain, next=nxt, down=down,
                knock=max(knock) if knock else 0.0, launch=max(launch) if launch else 0.0, reach=max(reach) if reach else 0.0)


# ---------------------------------------------------------------- esqueleto generalizado
TARGET_NN = [15]; X_FORM = [False]

# ---------------------------------------------------------------- avatar
def tutorial_parts(c, j):
    t = nocomment(rd(os.path.join(EX, "script", "TutorialEquip.lua")))
    t = t[:t.index("TypeA_JobLevel0")] if "TypeA_JobLevel0" in t else t
    m = re.search(r"\bChar%d\s*=\s*\{" % c, t)
    if not m: return []
    nxt = re.search(r"\bChar%d\s*=\s*\{" % (c + 1), t)
    blk = t[m.end():nxt.start() if nxt else len(t)]
    m = re.search(r"JobLevel%d\s*=\s*\{([^}]*)\}" % j, blk)
    return [int(x) for x in re.findall(r"-?\d+", m.group(1)) if int(x) > 0] if m else []

C.ALL_BONES = True                        # osso exportado = no do esqueleto original (pecas de Coordi trocaveis)
PRE = {}                                  # pecas ja processadas (rosto/armas "vivas"): caminho -> dict de parse_p3m
_PP = C.parse_p3m
C.parse_p3m = lambda path: PRE.get(path) or _PP(path)
FACE = None; WEAPON_HIDDEN = [0]          # nº de pecas (no fim da lista) que so aparecem durante ataques
def extra_parts(c, j, ids, nn):
    """rosto (FaceLiftMesh do playertemplate) + armas liveabta<id>_<osso>.p3m. -> [(path, img, so_no_ataque)]"""
    global FACE
    if FACE is None: FACE = KomIdx("face2", ["Model/model_face.kom", "Texture/*face*.kom", "ResSet/Char_*.kom"])
    q = os.path.join(PT, "playertemplate%d_%d.lua" % (c, j)); t = nocomment(rd(q)); out = []
    m = re.search(r'FACE_LIFT_NORMAL\s*,\s*MESH\s*=\s*"([^"]+)"\s*,\s*TEXTURE\s*=\s*"([^"]+)"', t)
    if m:
        a, b = FACE.get(m.group(1)), FACE.get(m.group(2))
        if a and b:
            fp = os.path.join(SCR, m.group(1)); open(fp, "wb").write(a); ft = os.path.join(SCR, m.group(2)); open(ft, "wb").write(b)
            d = dict(_PP(fp)); d["nn"] = nn; PRE[fp] = d; out.append((fp, Image.open(ft).convert("RGBA"), False))
        else: print("  rosto ausente: %s %s" % m.groups())
    lm = re.search(r'LiveModelMotionName\s*=\s*"([^"]+)"', t); mb = None
    names = re.findall(r'LiveModelMotionName\s*=\s*"([^"]+)"', t); names.sort(key=lambda n: "show" in n.lower())
    for n in names:
        mb = MOT.get(n if n.lower().endswith(".frm") else n + ".frm")
        if mb: break
    show = {k: re.search(r"(?<![A-Za-z])" + k + r"\s*=\s*(TRUE|FALSE)", t) for k in ("WeaponRenderBasically", "LeftWeaponRenderBasically")}
    for i in ids:
        for (nm, bone) in sorted((k, int(k[:-4].split("_")[1])) for k in MODEL.map if re.match(r"liveabta%d_\d+\.p3m$" % i, k)):
            b, tx = MODEL.get(nm), TEXI.get(nm[:-4] + ".dds") or TEXI.get("abta%d.dds" % i)
            if not b or not tx or bone >= nn: print("  arma %s ignorada (osso %d/%d, textura %s)" % (nm, bone, nn, bool(tx))); continue
            fp = os.path.join(SCR, nm); open(fp, "wb").write(b); ft = fp[:-4] + ".dds"; open(ft, "wb").write(tx)
            try:
                d = dict(_PP(fp)); par, off = C.skeleton(d); k = len(par); I = ((1.0, 0.0, 0.0), (0.0, 1.0, 0.0), (0.0, 0.0, 1.0)); fr = (0, 0.0, [I] * k)
                if mb:
                    mp = os.path.join(SCR, "live_%d.frm" % c); open(mp, "wb").write(mb); nf, nb, F_ = _PF(mp)
                    fr = (0, 0.0, (list(F_[0][2]) + [I] * k)[:k])
                    if nb != k: print("  arma %s: anim de %d ossos, modelo %d" % (nm, nb, k))
                W = C.pose_world(par, off, fr); V = []
                for x, y, z, u, v, bn in d["V"]:
                    A, T = W[bn]
                    V.append(tuple(sum(A[r][q_] * (x, y, z)[q_] for q_ in range(3)) + T[r] for r in range(3)) + (u, v, bone))
                d["V"] = V; d["nn"] = nn; PRE[fp] = d
            except Exception as ex: print("  arma %s falhou: %r" % (nm, ex)); continue
            left = bone != 15; f = show["LeftWeaponRenderBasically" if left else "WeaponRenderBasically"]
            out.append((fp, Image.open(ft).convert("RGBA"), bool(f and f.group(1) == "FALSE")))
            print("  arma %s no osso %d%s" % (nm, bone, " (so ataque)" if out[-1][2] else ""))
    return out

def make_avatar(c, j, outdir, legacy):
    """-> (lista de partes p3m, atlas). Cada parte vira uma celula 128x128 do atlas (v' = v/n + i/n)."""
    idx_init(); os.makedirs(SCR, exist_ok=True)
    if legacy: ids = [("abta000", 0), ("abta025", 1)]
    else:
        tp = tutorial_parts(c, j)
        def pants(i):                       # a calca e a unica peca que usa quadril(0) e coxas(1,4)
            b = MODEL.get("abta%d.p3m" % i)
            if not b: return False
            q = os.path.join(SCR, "abta%d.p3m" % i); open(q, "wb").write(b)
            try: return {0, 1, 4} <= {v[5] for v in _PP(q)["V"]}
            except Exception: return False
        if j and not any(pants(i) for i in tp):   # a tabela da classe so traz a arma: herda cabeca/roupa/luva/bota da classe base
            tp = [i for i in tutorial_parts(c, 0) if MODEL.get("abta%d.p3m" % i)][:5] + tp
        ids = [("abta%d" % i, 0) for i in tp]
    got = []
    for nm, _ in ids:
        pb = MODEL.get(nm + ".p3m"); tb = TEXI.get(nm + ".dds")
        if not pb or not tb:
            if pb or tb: print("  parte %s sem %s" % (nm, "textura" if pb else "modelo (item sem malha ou arma ausente)"))
            continue
        pp = os.path.join(SCR, nm + ".p3m"); open(pp, "wb").write(pb)
        tp = os.path.join(SCR, nm + ".dds"); open(tp, "wb").write(tb)
        try:
            m = C.parse_p3m(pp)
            if m["nrec"] not in (m["nn"] - 1,): print("  parte %s: esqueleto nrec=%d nn=%d, ignorada" % (nm, m["nrec"], m["nn"])); continue
            im = Image.open(tp).convert("RGBA")
        except Exception as ex:
            print("  parte %s ignorada: %s" % (nm, ex)); continue
        got.append((pp, im, m["nn"], max(v[5] for v in m["V"])))
    if got:
        from collections import Counter
        cn = Counter(g[2] for g in got); nn = max(cn, key=lambda k: (cn[k], k)); TARGET_NN[0] = nn
        for g in got:
            if g[3] >= nn: print("  parte %s usa osso %d >= %d, ignorada" % (os.path.basename(g[0]), g[3], nn))
        got = [g for g in got if g[3] < nn]      # os primeiros nn ossos sao comuns a todas as pecas do personagem
        got.sort(key=lambda g: g[2] != nn)
    res = [(g[0], g[1]) for g in got]; WEAPON_HIDDEN[0] = 0
    if got and not legacy:
        ex = extra_parts(c, j, tutorial_parts(c, j), nn); WEAPON_HIDDEN[0] = sum(e[2] for e in ex)
        res += [(e[0], e[1]) for e in ex if not e[2]] + [(e[0], e[1]) for e in ex if e[2]]
    return res

def build_atlas(got):
    n = len(got); atlas = Image.new("RGBA", (128, 128 * n))
    for i, (_, im) in enumerate(got): atlas.paste(im.resize((128, 128), Image.LANCZOS), (0, 128 * i))
    return atlas


# ---------------------------------------------------------------- exportacao
ANIM_FILE = {"idle": "player_anim.bin", "walk": "player_walk_anim.bin"}
def afile(n): return ANIM_FILE.get(n, "player_%s.bin" % n)

def specials(T, c, j, n2i=None):
    """[sp1, sp2, sp3, sp4] (nomes MID_*, ou None) pelo NOME: SPECIAL_ADD_MOTION costuma vir como 4,1,2,3,variantes."""
    L = T["SPECIALS"]; out = [None] * 4; bad = re.compile(r"FORCED|FAIL|PLUS|_F$|_DOWN|_END|FINISH|LOOP|READY|WOLF|BLOOD|EVIL")
    for n in range(1, 5):
        best = None
        for i, m in enumerate(L):
            g = re.search(r"SPECIAL_?0?%d(?!\d)(.*)$" % n, m)
            if not g or (n2i is not None and m not in n2i): continue
            own = re.match(r"MID_[A-Z]+?_?%d_" % (j + 1), m) is not None
            k = (bool(bad.search(m)), not own, len(g.group(1)), i)
            if best is None or k < best[0]: best = (k, m)
        if best: out[n - 1] = best[1]
    rest = [m for m in L if m not in out and not bad.search(m) and not re.search(r"SPECIAL_?0?\d", m)]
    for i in range(3):
        if out[i] is None and rest: out[i] = rest.pop(0)
    return out


_PF = C.parse_frm
def _trim(path):
    nf, nb, fr = _PF(path)
    t = TARGET_NN[0]
    if nb > t: return (nf, t, [(a, b, R[:t]) for a, b, R in fr])
    if 15 <= nb < t:      # clip de 15 ossos (hit/die comuns) num esqueleto maior: nos extras ficam em pose de bind (rotacao identidade)
        I = ((1.0, 0.0, 0.0), (0.0, 1.0, 0.0), (0.0, 0.0, 1.0))
        return (nf, t, [(a, b, list(R) + [I] * (t - nb)) for a, b, R in fr])
    return (nf, nb, fr)

def export_char(c, j, legacy_avatar=None, quiet=False):
    n2i = load_enum(); i2n = {}
    for n, i in n2i.items(): i2n.setdefault(i, []).append(n)
    T = load_template(c, j)
    if not T: print("sem playertemplate%d_%d" % (c, j)); return False
    rid = lambda s: n2i.get(s, -1) if s and not re.match(r"-?\d+$", s) else (int(s) if s else -1)
    ids = {}
    ids["idle"] = rid(T["WAIT"]); ids["walk"] = rid(T["WALK"]); ids["run"] = rid(T["DASH"]); ids["jump"] = rid(T["JUMP"])
    ids["hit"] = 9; ids["die"] = 43
    a1, ae = rid(T["ATK1"]), rid(T["ATKEND"]); combo = []
    if a1 >= 0:
        combo = [i for i in range(a1, max(a1, ae) + 1)]
        n1, n2 = T["ATK1"], T["ATKEND"]
        if n1 and n2 and n1 != n2 and n1.startswith("MID_") and n2.startswith("MID_"):      # varia 1 numero no nome (ATK1_1..ATK1_5, COMBO_ATK1_A..ATK4_A)
            t1, t2 = re.split(r"(\d+)", n1), re.split(r"(\d+)", n2)
            d = [q for q in range(len(t1)) if len(t1) == len(t2) and t1[q] != t2[q]]
            if len(d) == 1 and t1[d[0]].isdigit():
                nm = ["".join(t1[:d[0]] + [str(q)] + t1[d[0] + 1:]) for q in range(int(t1[d[0]]), int(t2[d[0]]) + 1)]
                if all(x in n2i for x in nm): combo = [n2i[x] for x in nm]
        if len(combo) > 5 or not combo: combo = combo[:5]
    for k, i in enumerate(combo[:5]): ids["atk%d" % (k + 1)] = i
    ids["dashatk"] = rid(T["DASH_ATK"]); ids["airatk"] = rid(T["JUMP_ATK"])
    script_funcs(c); sp = [rid(s) if s else -1 for s in specials(T, c, j % 90 if j < 90 else 0, n2i)]
    for k, i in enumerate(sp): ids["sp%d" % (k + 1)] = i
    if c == 0: ids["flyatk"] = n2i.get("MID_ELESIS_FLYATK", -1)       # unico "ataque pra cima" nomeado em MotionEnum com script dedicado
    if c == 0 and j == 0 and "MID_ELESIS_DASH" in n2i: ids["run"] = n2i["MID_ELESIS_DASH"]
    ids = {k: v for k, v in ids.items() if v is not None and v >= 0}

    out = os.path.join(ROOT, "converted", "chars", str(c) if j == 0 else "%d_%d" % (c, j))
    os.makedirs(out, exist_ok=True); tmp = os.path.join(SCR, "w%d_%d" % (c, j)); shutil.rmtree(tmp, ignore_errors=True); os.makedirs(tmp)
    legacy = bool(legacy_avatar)
    got = make_avatar(c, j, out, legacy)
    if not got: print("char %d/%d: sem partes de avatar compativeis" % (c, j)); return False
    atlas = build_atlas(got); n = len(got)
    # frm -> arquivos validos
    mots = []; ok = {}; why = {}
    for k, i in ids.items():
        b = motion_bytes(i)
        if not b: why[k] = "id %d sem .frm no build" % i; continue
        fp = os.path.join(tmp, "%s.frm" % k); open(fp, "wb").write(b)
        try:
            nf, nb, _ = _trim(fp)
        except Exception: why[k] = "frm ilegivel"; continue
        if nb != TARGET_NN[0]: why[k] = "id %d: %d ossos != esqueleto %d" % (i, nb, TARGET_NN[0]); continue
        mots.append((fp, afile(k))); ok[k] = i
    C.OUT = tmp; os.makedirs(tmp, exist_ok=True)
    C.parse_frm = _trim
    try:
        parts = [(p, i / n, 1.0 / n) for i, (p, _) in enumerate(got)]
        # esqueleto (offsets) vem da 1a parte: usa a que cobre mais ossos (corpo), nao a cabeca
        nb_ = [len({v[5] for v in C.parse_p3m(p)["V"]}) for p, _, _ in parts]
        b_ = max(range(len(parts)), key=lambda i: nb_[i]); parts = [parts[b_]] + parts[:b_] + parts[b_ + 1:]
        res = C.build(parts, mots, "player")
        try:
            C.parse_frm = _trim; C.preview(res, atlas, os.path.join(tmp, "atk1.frm" if "atk1" in ok else "idle.frm"), os.path.join(out, "preview.png"), (0.0, 0.5))
        except Exception as ex: print("  preview falhou:", repr(ex))
    finally: C.parse_frm = _PF
    C.write_tex(atlas, os.path.join(out, "player.tex"))
    if not X_FORM[0]:                       # pecas separadas p/ a engine montar o avatar com roupas Coordi
        import coordi_export as CO
        for f in os.listdir(out):
            if f.startswith("part_"): os.remove(os.path.join(out, f))
        nh = WEAPON_HIDDEN[0]
        for i, (p, im) in enumerate(got):
            b = os.path.basename(p).lower(); m = C.parse_p3m(p)
            s = 7 if b.startswith("face") else (8 if i >= n - nh else 6) if b.startswith("live") else i if i < 5 else CO.slot_of({v[5] for v in m["V"]})
            if i >= 5 and s in (0, 1, 2, 3, 4): s = 6          # extras com osso de mao/cabeca = arma/acessorio, nunca trocados
            CO.write_prt(os.path.join(out, "part_%02d.prt" % i), m, im, s)
    for f in os.listdir(tmp):
        if f.endswith(".bin"): shutil.move(os.path.join(tmp, f), os.path.join(out, f))
    shutil.rmtree(tmp, ignore_errors=True)

    # ---- ataques
    F, GT = script_funcs(c); atk = {}; nohit = []
    order = ["atk1", "atk2", "atk3", "atk4", "atk5", "dashatk", "airatk", "flyatk", "sp1", "sp2", "sp3", "sp4"]
    for k in order:
        if k not in ok: continue
        mid = ok[k]; body = None
        for nm in i2n.get(mid, []):
            if nm in F: body = F[nm][1]; break
        if body is None: continue
        a = parse_attack(body, GT, n2i)
        if a["hits"]: atk[k] = a
        else: nohit.append(k)
    mid2atk = {ok[k]: k for k in ok if k.startswith("atk")}
    lines = []
    lines.append("# gerado por tools/chars_export.py (char %d job %d). [EST] = nao esta nos scripts" % (c, j))
    lines.append("name %s" % _br.CHARS[c] if c < len(_br.CHARS) else NAMES[c])   # so exibicao; NAMES continua sendo o prefixo dos arquivos
    ws = T["fWalkSpeed"]; rs = T["fRunSpeed"]; jy = T["fJumpYSpeed"]
    lines.append("stats hp=0 atk=0 def=0 speed=%g run=%g jump=%g jumpx=%g   # hp/atk/def [EST] (0 = padrao da engine); speed/run/jump de playertemplate (px/s = u/tick*%g)"
                 % (round((ws or 0) * UNIT_PX), round((rs or 0) * UNIT_PX), round((jy or 0) * UNIT_PX), round((T["fRunJumpXSpeed"] or 0) * UNIT_PX), UNIT_PX))
    for k in ["idle", "walk", "run", "jump", "hit", "die", "atk1", "atk2", "atk3", "atk4", "atk5", "dashatk", "airatk", "flyatk", "sp1", "sp2", "sp3", "sp4"]:
        if k in ok:
            if k in ("idle", "walk", "run"): lines.append("anim %s %s loop" % (k, afile(k)))
            else: lines.append("anim %s %s" % (k, afile(k)))
        else: lines.append("# anim %s: ausente (sem frm no build)" % k)
    wl = T["wlen"] or 0.7
    for k in order:
        if k not in atk: continue
        a = atk[k]; sp_ = k.startswith("sp")
        if c == 0 and j == 0 and k in LEGACY0: reach, lunge, lau = LEGACY0[k]; est = ""
        else:
            reach = {"dashatk": 110, "airatk": 90}.get(k, 95)
            reach = 400 if a["proj"] else (round(a["reach"]) if a["reach"] > 0 else (round(reach * wl / 0.7) if not sp_ else {"sp1": 170, "sp2": 330, "sp3": 210, "sp4": 330}[k]))
            reach = max(60, min(reach, 500)) if not a["proj"] else reach
            lunge = {"dashatk": 160}.get(k, 0 if k == "airatk" or sp_ else 30)
            lau = round(a["launch"] * LAUNCH_K) if a["launch"] > 0 else (300 if a["down"] else 0)
            est = ""
        nxt = mid2atk.get(a["next"], "-") if a["chain"] is not None else "-"
        ch = a["chain"] if a["chain"] is not None else 99
        dm = sum(a["dmgs"]) / len(a["dmgs"])
        lines.append("atk %s anim=%s hits=%s chain=%d next=%s dmg=%g knock=%g reach=%g lunge=%g launch=%g down=%d air=%d special=%d mp=%d   # dmgs=%s reach/lunge/launch [EST]%s"
                     % (k, k, ",".join(str(x) for x in a["hits"][:5]), ch, nxt, round(dm, 4), a["knock"], reach, lunge, lau, a["down"],
                        k == "airatk", sp_, int(k[2]) if sp_ else 0, "/".join("%g" % d for d in a["dmgs"]), " proj" if a["proj"] else ""))
    for k in nohit: lines.append("# atk %s: dano nao esta nos scripts (calculado no executavel/skill level) [EST]; so a animacao foi exportada" % k)
    inp = [("atk", "atk1"), ("dash", "dashatk"), ("air", "airatk"), ("up", "flyatk"), ("sp1", "sp1"), ("sp2", "sp2"), ("sp3", "sp3"), ("sp4", "sp4")]
    for i, a in inp:
        if a in atk: lines.append("input %s %s" % (i, a))
    hid = sum(len(C.parse_p3m(g[0])["idx"]) for g in got[len(got) - WEAPON_HIDDEN[0]:]) if WEAPON_HIDDEN[0] else 0
    if hid: lines.append("weapon_hidden_idx %d" % hid)      # ultimos indices da malha: desenhar so em ataque
    open(os.path.join(out, "char.txt"), "w").write("\n".join(lines) + "\n")
    if not quiet:
        print("char %d/%d %s -> %s: partes=%d anims=%d atks=%d" % (c, j, NAMES[c], out, n, len(ok), len(atk)))
        miss = [k for k in ids if k not in ok]
        if miss: print("   anims ausentes: %s" % {k: why.get(k) for k in miss})
        noatk = [k for k in order if k in ok and k not in atk]
        if noatk: print("   sem hits no script: %s" % noatk)
    return True


def main():
    ap = argparse.ArgumentParser(); ap.add_argument("--char", type=int); ap.add_argument("--job", type=int, default=0)
    ap.add_argument("--all", action="store_true"); ap.add_argument("--jobs", action="store_true", help="com --all: tambem as classes 1..3")
    ap.add_argument("--tutorial-avatar", action="store_true", help="Elesis tambem com o avatar inicial da TutorialEquip")
    a = ap.parse_args()
    if a.all:
        for c in range(20):
            for j in (range(4) if a.jobs else [0]):
                if os.path.exists(os.path.join(PT, "playertemplate%d_%d.lua" % (c, j))):
                    try: export_char(c, j)
                    except Exception as ex: print("char %d/%d FALHOU: %r" % (c, j, ex))
    elif a.char is not None:
        export_char(a.char, a.job, False if a.tutorial_avatar else None)
    else: ap.print_help()

if __name__ == "__main__": main()

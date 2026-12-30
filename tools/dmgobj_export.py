#!/usr/bin/env python3
"""Exporta os OBJETOS DE ATAQUE originais (Damage[DT_x] de Char_Script, doc em FireInfo.stg): projeteis, ondas, explosoes, armadilhas.
As funcoes Player_Action[MID](iPlayer,iFrame) dos scripts sao executadas quadro a quadro num Lua com Player simulado, e cada AddDamage* vira uma linha.
Saida em converted/ (com --game, tambem em build/game/), sem mexer nos outros arquivos:
  fx/dmgobj.txt        obj/objp/obja/objt (definicoes); fx/dmgfx.txt = sequencias de particula que faltavam; fx/special*.tex
  chars/<dir>/obj.txt  spawn <golpe> <frame> <DT> <ox> <oy>
"""
import os, re, sys, glob, struct, collections, json
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import chars_export as X, combat_export as CB, particles_export as PE
from PIL import Image
import numpy as np
from lupa.lua51 import LuaRuntime, lua_type
ROOT = X.ROOT; CS = os.path.join(ROOT, "extracted", "Char_Script"); PX = 320.0; VK = 17600.0; AK = 320.0 * 55 * 55
OUTS = [os.path.join(ROOT, "converted")] + ([os.path.join(ROOT, "build", "game")] if "--game" in sys.argv else [])
L = LuaRuntime(encoding="latin-1", register_eval=False, unpack_returned_tuples=True)
L.execute(r"""
os=nil io=nil debug=nil package=nil require=nil dofile=nil loadfile=nil python=nil
TRUE=true FALSE=false NULL=nil
Damage={} Player_Action={} StateFunc={} StateFuncCommon={} Trans_Funcs={}
REC={} CUR_F=0 CUR_NF=60 CUR_SID=nil CHG=nil
local pf={}
local methods={}
function methods.GetIsRight() return true end
function methods.GetFrame() return CUR_F end
function methods.GetFrameNum() return CUR_NF end
function methods.GetPos() return {x=0,y=0,z=0} end
function methods.GetTargetPos() return {x=0.6,y=0,z=0} end
function methods.GetHittingState() return false end
function methods.IsMonsterGameMode() return true end
function methods.IsLocalPlayer() return true end
function methods.CheckSkill(s,sid) return CUR_SID~=nil and sid==CUR_SID end
function methods.IsLearnedSkill(s,sid) return CUR_SID~=nil and sid==CUR_SID end
function methods.GetHP() return 100 end
function methods.GetPlayerMaxHP() return 100 end
function methods.ChangeMotion(s,m) CHG=m end
local function add(k,id,x,y) if type(id)=="number" then REC[#REC+1]={k,id,type(x)=="number" and x or 0,type(y)=="number" and y or 0,CUR_F} end end
function methods.AddDamage(s,id) add("D",id) end
function methods.AddDamageNoLatency(s,id) add("D",id) end
function methods.AddDamageWithLocate(s,id,x,y) add("L",id,x,y) end
function methods.AddDamageTarget(s,id,a,b,c) add("T",id) end
local bools={Is=true,Ch=true,Co=true}
local function padd(fn) return function(s,name,a,b,c,d,e) if type(name)~="string" then return end
  local n=function(v) return type(v)=="number" and v or 0 end; local x,y,nd,tr=0,0,0,0
  if fn:find("NoDirection") then nd=1 end if fn:find("Trace") then tr=1 end
  if fn:find("NoDirectionPos") then x,y=n(b),n(c) elseif fn:find("Pos") then if fn:find("WithTrace") then x,y=n(c),n(d) else x,y=n(b),n(c) end else x=n(b) end
  PREC[#PREC+1]={name,x,y,nd,tr,CUR_F} end end
PREC={}
Player=setmetatable({},{__index=function(t,k)
  if k:find("^AddParticle") or k:find("^AddTraceParticle") then return padd(k) end
  local v=pf[k]; if v~=nil then return v end
  if methods[k] then return methods[k] end
  if k:find("^Is%u") or k:find("^Check%u") or k:find("^Collect") or k:find("^Can%u") or k:find("^Confirm") then if k~="IsContact" then return function() return false end end end
  if k:find("^Add%u") or k:find("^Set%u") then return function() return 0 end end
  if k:find("^m_b") or k:find("^b") then return false end
  if k=="IsContact" then return true end
  if k:find("^[mxyFSBN]_") or k:find("_Speed$") or k:find("^Next") or k:find("_Count$") or k:find("^m_") or k:find("_Angle$") or (k:find("Motion$") and not k:find("^[SGC]%l")) then return 0 end
  if k:find("^Is") or k:find("^Check") or k:find("^Collect") or k:find("^Can") or k:find("^Confirm") then return function() return false end end
  return function() return 0 end end,
  __newindex=function(t,k,v) pf[k]=v end})
function RESETP() pf={} end
local mock; mock=setmetatable({},{__index=function(t,k) if k=="GetPlayer" then return function() return Player end end if k=="MyPlayer" then return Player end return mock end,__call=function() return 0 end,__newindex=function() end,__add=function() return 0 end,__sub=function() return 0 end,__mul=function() return 0 end,__div=function() return 0 end,__unm=function() return 0 end})
vPos={x=0,y=0,z=0} MonsterManager=mock
for _,n in ipairs{"g_MyD3D","g_kCamera","g_ParticleManager","g_kGlobalValue","g_pStateMachine","g_kMonsterManager","g_pStage"} do rawset(_G,n,mock) end
PlayerDamageInfo={} SSS=function() end SSNS=SSS SSMYS=SSS MakeError=SSS print=SSS
setmetatable(_G,{__index=function(t,k) if type(k)=="string" and k:find("^g_") then return mock end if type(k)=="string" and k:find("^[A-Z][A-Z0-9_]+$") then return k end return nil end})
""")
G = L.globals(); load_ = L.eval("function(s,n) local f,e=loadstring(s,n) if not f then return e end local ok,er=pcall(f) if not ok then return er end return nil end")
call = L.eval("function(m,f) CUR_F=f CHG=nil local fn=Player_Action[m] if not fn then return 'nofunc' end local ok,er=pcall(fn,0,f) if not ok then return er end return nil end")
ferr = {}
SKIPF = re.compile(r"^(ActionFiles|SquarePeople|SetFaceLift|SetGrowing|CharacterStats)", re.I)   # os de continente (Xenia, Desert, Hero, Silverland, ChaosLand) definem ataques de monstro
KEEP = {}
def loadf(fn):
    s = open(os.path.join(CS, fn), "rb").read().replace(b"\xef\xbb\xbf", b"")
    s = s.decode("latin-1")
    e = load_(s, fn)
    if e: ferr[fn] = str(e)[:140]
fs = [f for f in sorted(os.listdir(CS)) if f.lower().endswith((".stg", ".lua")) and not SKIPF.match(f)]
first = ["FireInfo.stg", "MotionEnum.stg", "DamageEnum.stg", "BuffEnum.stg", "UtilityFuncs.stg"]
for f in first + [f for f in fs if f not in first]: loadf(f)
# os DamageXxx.stg usam constantes de scripts de personagem e vice-versa: 2a passada nos que falharam
for f in list(ferr): del ferr[f]; loadf(f)
G["SSS"] = L.eval("function() end"); L.execute("SSNS=SSS SSMYS=SSS MakeError=SSS CheckJinSpecialStance=function() return false end IsEndOfFrame=function() return CUR_F>=CUR_NF-1 end")
def py(v, d=0):
    if lua_type(v) == "table":
        if d > 4: return None
        ks = list(v.keys())
        if ks and all(isinstance(k, int) for k in ks):
            return [py(v[i], d + 1) for i in range(1, max(ks) + 1)]
        return {k: py(v[k], d + 1) for k in ks if isinstance(k, str)}
    return v
id2n = {}
for n, i in re.findall(r"^\s*(DT_\w+)\s*=\s*(\d+)", X.rd(os.path.join(CS, "DamageEnum.stg")), re.M): id2n.setdefault(int(i), n)
RAW = {int(k): py(v) for k, v in G["Damage"].items() if isinstance(k, (int, float)) and lua_type(v) == "table"}
RC = {}
def res(i, dep=0):
    if i in RC: return RC[i]
    t = RAW.get(i)
    if not isinstance(t, dict): return {}
    p = t.get("PARENT"); r = {}
    if isinstance(p, (int, float)) and p >= 0 and int(p) != i and dep < 8: r = dict(res(int(p), dep + 1))
    r.update({k: v for k, v in t.items() if v is not None}); RC[i] = r; return r
num = lambda r, k, d=0.0: float(r[k]) if isinstance(r.get(k), (int, float)) and not isinstance(r.get(k), bool) else d
flag = lambda r, k: r.get(k) is True or (isinstance(r.get(k), (int, float)) and r.get(k) == 1)
fl = lambda v: ("%.5g" % v)
lst = lambda v: [x for x in v if isinstance(x, list)] if isinstance(v, list) else []
# ---- texturas
SPD = os.path.join(ROOT, "extracted", "_special"); special = {f.lower(): os.path.join(SPD, f) for f in os.listdir(SPD)} if os.path.isdir(SPD) else {}
TEXI = {}; BLANK = {75}; ROWS = {}
def texname(n):
    """numero -> (nome base, imagem)"""
    p = special.get("special%02d.dds" % n) or special.get("special%d.dds" % n)
    if p: return "special%d" % n, Image.open(p).convert("RGBA")
    m = DTEX.get(n)
    if m:
        for c in m:
            im = PE.load_dds(c)
            if im is not None: return "dtex_" + re.sub(r"\W", "_", c[:-4].lower()), im
    return None
DTEX = collections.defaultdict(list)
for nm, v in re.findall(r"^\s*DAMAGE_TEX_(\w+)\s*=\s*(\d+)", X.rd(os.path.join(CS, "DamageEnum.stg")), re.M):
    b = nm.lower(); DTEX[int(v)] += [b + ".dds", b.replace("_", "") + ".dds"]
def tex(n):
    if n in TEXI: return TEXI[n]
    TEXI[n] = None
    if n in BLANK: return None
    r = texname(n)
    if not r: missT[n] += 1; return None
    nm, im = r; a = np.asarray(im).astype(int)
    if a[..., :3].max() < 8: BLANK.add(n); return None
    lum = a[..., 3].max() < 8   # imagem sem alfa, feita para somar luz (ONE/ONE): o brilho vira o alfa; cor unica (75) = objeto invisivel de verdade
    if lum:
        if a[..., :3].std() < 4: BLANK.add(n); return None
        al = a[..., :3].max(axis=2); a = np.dstack([np.minimum(255, a[..., :3] * 255 // np.maximum(al, 1)[..., None]), al]); im = Image.fromarray(a.astype("uint8"), "RGBA")
    w, h = im.size; rows = round(h / w) if h / w >= 2.5 and abs(h / w - round(h / w)) < 0.01 and n in (33, 119, 25) else 1
    if n == 28: rows = 3
    if n in (33, 119): rows = 5
    if n == 25: rows = 4
    opaque = lum or (a[..., 3] > 250).mean() > 0.98
    if max(w, h) > 256:
        s = 256 / max(w, h); im = im.resize((max(1, round(w * s)), max(1, round(h * s))), Image.LANCZOS)
    a = np.asarray(im).astype(np.uint16) >> 4; out = (a[..., 0] << 12 | a[..., 1] << 8 | a[..., 2] << 4 | a[..., 3]).astype("<u2").tobytes()
    b = b"GCT1" + struct.pack("<HHI", im.width, im.height, 1) + out
    for o in OUTS: open(os.path.join(o, "fx", nm + ".tex"), "wb").write(b)
    TEXI[n] = (nm + ".tex", rows, opaque); return TEXI[n]
missT = collections.Counter()
# ---- sequencias de particula
SEQ = {}
for p in PE.ktp_files():
    for e in PE.parse_ktp(PE.rd(p)): SEQ.setdefault(e["name"], []).append(e)
LOW = {k.lower(): k for k in SEQ}
needfx = set(); missfx = collections.Counter()
def seqn(n):
    if not isinstance(n, str) or not n: return None
    n = n.strip().rstrip("/")   # Jin1SkillTree.lua escreve "Nome_01/"
    k = n if n in SEQ else LOW.get(n.lower())
    if not k: missfx[n] += 1; return None
    needfx.add(k); return k
# ---- malhas
import convert as C, tempfile, hashlib
_IX = None; TMPD = tempfile.mkdtemp(); MESHD = {}; meshfail = collections.Counter()
def raw(name):
    """bytes de um .p3m/.frm de qualquer KOM (nome sem caixa)"""
    global _IX
    if _IX is None:
        _IX = {}
        for p in glob.glob(os.path.join(ROOT, "game_data", "**", "*.kom"), recursive=True):
            try:
                h = open(p, "rb").read(0x48); hs = struct.unpack_from("<I", h, 0x44)[0]
                with open(p, "rb") as fh: d = fh.read(0x48 + hs + 16)
                v, ents, off, fg = PE.K.read_index(d)
            except Exception: continue
            pos = off
            for e in ents:
                ro = off + e["rel_off"] if "rel_off" in e else pos; pos = ro + e["csize"]; n = e["name"].lower()
                if e["alg"] == 0 and n.endswith((".p3m", ".frm")): _IX.setdefault(n, (p, ro, e["csize"]))
    r = _IX.get(name.lower())
    if not r: return None
    with open(r[0], "rb") as fh: fh.seek(r[1]); b = PE.zlib.decompress(fh.read(r[2]))
    q = os.path.join(TMPD, name.lower()); open(q, "wb").write(b); return q
def mesh(nm, M, life, dl):
    ml = [e for e in lst(M.get("MESHLIST")) if e and isinstance(e[0], str)]; mo = [q for q in (M.get("MOTIONLIST") or []) if isinstance(q, str)]
    an = [(int(e[0]), int(e[1])) for e in lst(M.get("ANIMATION")) if len(e) > 1 and all(isinstance(z, (int, float)) for z in e[:2])]
    if not ml or not mo: meshfail["sem lista"] += 1; return None
    own = [e for e in ml if e[0] in ("FULL_EQUIP", "WEAPON", "BASE_EQUIP")]; sc = M.get("SCALE"); sc = sc if isinstance(sc, (int, float)) else 0.35
    lp = M.get("LOCALPOS") or [0, 0]; key = hashlib.md5(repr((ml, mo)).encode()).hexdigest()[:10]
    if key not in MESHD:
        MESHD[key] = None; od = os.path.join(OUTS[0], "fx", "mesh"); os.makedirs(od, exist_ok=True); fr = [raw(q) for q in mo]
        if not any(fr): meshfail["sem frm " + mo[0]] += 1; return None
        try:
            C.OUT = od; C.MAXDIFF = 99; C.ALL_BONES = bool(own)
            mots = [(q, "%s_%d.bin" % (key, i)) for i, q in enumerate(fr) if q]
            if own:
                sk = raw("abta025.p3m"); C.build([(sk, 0, 1)], mots, "_own"); MESHD[key] = "@" + key
            else:
                got = [(raw(e[0]), PE.load_dds(e[1])) for e in ml]; got = [g for g in got if g[0] and g[1]]
                if not got: meshfail["sem p3m " + ml[0][0]] += 1; return None
                n = len(got); at = Image.new("RGBA", ((256 if n == 1 else 128), (256 if n == 1 else 128) * n))
                for i, (_, im) in enumerate(got): at.paste(im.resize((at.width, at.width), Image.LANCZOS), (0, at.width * i))
                r = C.build([(q, i / n, 1.0 / n) for i, (q, _) in enumerate(got)], mots, key)
                if r["nbones"] > 48: meshfail["ossos %d" % r["nbones"]] += 1; return None
                C.write_tex(at, os.path.join(od, key + ".tex"), 256 if n == 1 else 1024); MESHD[key] = key
        except Exception as e: meshfail["%s %s" % (ml[0][0], repr(e)[:50])] += 1; return None
    if not MESHD[key]: return None
    mesh_un[nm] += 1; z = [float(v) if isinstance(v, (int, float)) else 0 for v in lp] + [0, 0]
    return "mesh=%s mscale=%s mx=%s my=%s manim=%s" % (MESHD[key], fl(sc * PX), fl(z[0] * PX), fl(z[1] * PX), ",".join("%d:%d" % q for q in an) or "9999:0")
# [EST] elos que so existem no executavel (os scripts criam o objeto "mae" e o resto e codigo): tiro continuo, chuva de flechas, ondas do Fenix
HARD = {"DT_METAL_SHOT_LV%d" % k: [("DT_METAL_SHOT_LV%d_ARROW" % k, -50.56, L_, 2) for L_ in (250, 200, 150, 100, 50)] for k in (1, 2, 3)}
HARD["DT_PHOENIX_ARROW"] = [("DT_PHOENIX_ARROW_WAVE%d" % k, 0, -1, 4) for k in (1, 2, 3)]
# elos que so existem no executavel, observados tipo a tipo: pai -> [(filho, x, y, vida em que nasce, quando, pai acaba)], medidas em unidades do mundo
# quando: 2 tempo, 5 contato ou chao, 1 contato, 4 chao. A posicao dos 10 objetos do DT_FLASK e a mesma [EST]: o sorteio de cada um nao foi lido
EXE = {63: [(62, 0, 0, 75, 2, 0)] * 10, 64: [(60, 0, 0, -1, 5, 1), (139, 0, 0, -1, 5, 1)], 208: [(60, 0, 0, -1, 4, 1), (61, 0, 0, -1, 4, 1)], 422: [(423, -0.15, -0.2, v, 2, 0) for v in (12, 9, 6)],
       663: [(671, 0, 0, 55, 2, 0)], 920: [(896, 0, 0, -1, 5, 1)], 928: [(934, 0, 0, -1, 4, 1)], 954: [(943, 0, 0, 4, 2, 0)], 1038: [(1053, 0, 0, 1, 2, 0)], 1133: [(1140, 0, 0, 1, 2, 0)], 1216: [(1217, 0, 0, 10, 2, 0)],
       1227: [(1228, x, 0, -1, 1, 0) for x in (-0.17, -0.02, 0.13)], 1251: [(1252, 0, 0, 20, 2, 1)], 1282: [(1283, 0, 0, 20, 2, 1)], 1306: [(1307, 0, 0, v, 2, 0) for v in (10, 5)]}
HARD_RX = {"DT_PHOENIX_ARROW": "0:420", "DT_PHOENIX_ARROW_FIRE": "0:420", "DT_DOWN_ARROW": "-60:520"}
N2ID = {v: k for k, v in id2n.items()}
def meshy(M):
    """[INF] a posicao do objeto com malha inclui a altura da raiz da animacao (satelite da Mari: 2.45 x 0.6)"""
    if not isinstance(M, dict): return 0
    mo = [q for q in (M.get("MOTIONLIST") or []) if isinstance(q, str)]; q = raw(mo[0]) if mo else None
    if not q: return 0
    try: y = struct.unpack_from("<f", X.frm_split(open(q, "rb").read())[2][0], 5)[0]
    except Exception: return 0
    sc = M.get("SCALE"); return y * (sc if isinstance(sc, (int, float)) else 0.35) * PX if y > 1.2 else 0
DONE = {}; ORDERD = []; trig_un = collections.Counter(); anim_un = collections.Counter(); mesh_un = collections.Counter()
AF = dict(c=1, t=2, g=4, b=16, G=32)
def sound(v): return None
def props(r):
    a = []
    for k, n, m in (("SPEED_X", "vx", VK), ("SPEED_Y", "vy", VK), ("SPEED_ANGLE", "dang", 1), ("SPEED_SCALE", "ds", 1), ("GRAVITY", "g", AK), ("START_ANGLE", "ang", 1)):
        if k in r: a.append("%s=%s" % (n, fl(num(r, k) * m)))
    for k, n in (("ISANGLE_MOVE", "angmove"), ("ENABLE_DAMAGE", "hit"), ("IS_REALTIME_ANGLE_MOVE", "angmove")):
        if k in r and not (k.startswith("IS_REAL") and not flag(r, k)): a.append("%s=%d" % (n, flag(r, k)))
    if "START_LIFE" in r: a.append("setlife=%d" % num(r, "START_LIFE"))
    if num(r, "REVERSE_LIFE") > 0: a.append("relife=%d" % num(r, "REVERSE_LIFE"))
    return a
def rules(r, F):
    """regras de contato, perseguicao, limites e drenagem (nomes curtos lidos por engine/dmgobj.h)"""
    a = []; b = lambda t, k, d=0: float(t[k]) if isinstance(t.get(k), (int, float)) else d
    for k, n in (("IS_TOTAL_RANGE", "total"), ("CHECK_BOUNDARY", "cb"), ("OWNER_KILL_DAMAGE", "okill")):
        if flag(r, k): a.append(n + "=1")
    if not flag(r, "OWNER_KILL_DAMAGE") and any(e and e[0] in ("TRIGGER_OWNER_DIE", 6) for e in lst(r.get("TRIGGER"))): a.append("okill=1")
    sl = num(r, "SLOW_COUNT") or (8 if F & 0x100000 else 0)   # a flag SLOW_MOTION sozinha vale 8 ticks
    if sl > 0: a.append("slow=%d" % sl)
    h = r.get("RESTRICT_HIT_COUNT")
    if isinstance(h, dict) and b(h, "HIT_COUNT") > 0: a += ["hitp=%d" % b(h, "HIT_COUNT")] + ([] if b(h, "ONLY_PLAYER") else ["hitn=%d" % b(h, "HIT_COUNT")])
    if num(r, "MAX_INSTANCE_NUM") > 0: a.append("maxn=%d" % num(r, "MAX_INSTANCE_NUM"))
    for k, n, m in (("CRASH_SPEED_X", "cvx", VK), ("CRASH_SPEED_Y", "cvy", VK), ("ABSORB_HP_TO_MAXHP", "abmax", 1)):
        if num(r, k): a.append("%s=%s" % (n, fl(num(r, k) * m)))
    mp = num(r, "DUNGEON_DRAIN_MP") or num(r, "DRAIN_MP")
    if mp: a.append("drmp=%s" % fl(mp))
    g = r.get("GUIDEDMISSILE")
    if isinstance(g, dict) and b(g, "TARGET_CONDITION") >= 1:
        a.append("gm=" + ":".join(fl(b(g, k, d) * m) for k, d, m in (("TARGET_CONDITION", 0, 1), ("HOMING_ANGLE", 5, 1), ("OFFSET_X", 0, PX), ("OFFSET_Y", 0, PX), ("SHOPTTING_DIST_X", 0, PX), ("SHOPTTING_DIST_Y", 0, PX), ("NOT_GUIDED_TIME", 0, 1),
            ("NOT_GUIDED_TIME_X_SPEED", 0, VK), ("NOT_GUIDED_TIME_Y_SPEED", 0, VK), ("END_GUIDED_TIME", 0, 1), ("ACCELEATOR_X", 0, VK), ("ACCELEATOR_Y", 0, VK), ("DIE_OFFSET_X", 0, PX), ("DIE_OFFSET_Y", 0, PX), ("NOT_TARGET_DAMAGE_LIFE", -1, 1),
            ("RESET_TARGET", 0, 1), ("USE_TARGET_DIRECTION", 0, 1), ("GUIDED_STRAIGHT", 0, 1), ("DIE_AT_TARGET_POS", 0, 1))))
        q = g.get("GUIDEDRECT")
        if isinstance(q, dict): q = [q.get(k) for k in ("LEFT", "TOP", "RIGHT", "BOTTOM")]
        if isinstance(q, list) and len(q) == 4 and all(isinstance(v, (int, float)) for v in q): a.append("gr=" + ":".join(fl(v * PX) for v in q))
        elif q is not None: rect_un[repr(q)[:60]] += 1
    w = r.get("BOUNDARY_REFLECTION")
    if isinstance(w, dict): a.append("br=%s:%s:%s:%s:%s:%d:%d" % (fl(b(w, "LEFT_SIDE_OFFSET") * PX), fl(b(w, "RIGHT_SIDE_OFFSET") * PX), fl(b(w, "BOTTOM_OFFSET") * PX), fl(b(w, "TOP", 3) * PX), fl(b(w, "REFLECTION_DECREASE_RADIO", 1)), b(w, "END_DAMAGE"), b(w, "NO_CHECK_DIFFGROUND", 1)))
    return a
rect_un = collections.Counter(); auto_un = collections.Counter()
def dmgval(r, name):
    v = abs(num(r, "DAMAGETO_MONSTER"))
    return v or X.damages().get(name, 0) or 0
def emit(i, dep=0):
    if i in DONE: return DONE[i]
    r = res(i); nm = id2n.get(i, "DT_%d" % i)
    if not r: DONE[i] = None; return None
    DONE[i] = nm; out = []; F = int(num(r, "DAMAGE_FLAG")) & 0xffffffff
    life = num(r, "START_LIFE", 255); dl = num(r, "LIFE_CHANGE", -1) or -1
    # [INF] em ISANGLE_MOVE o x inicial e em multiplos da escala (ha 7.5 e 5.3, impossiveis em unidades do mundo)
    sx = num(r, "START_SCALE_X", 1.0) if "START_SCALE_X" in r else 0; ry = num(r, "SCALE_Y_PER_X", 1.0)
    a = ["obj", nm, "life=%g" % life, "dl=%g" % dl, "sx=%s" % fl(sx * PX), "sy=%s" % fl(sx * ry * PX), "x=%s" % fl(num(r, "START_LOCATE_X") * PX * ((sx or 1) if flag(r, "ISANGLE_MOVE") else 1)), "y=%s" % fl(num(r, "START_LOCATE_Y") * PX)]
    a += [p for p in props(r) if not p.startswith(("setlife", "relife"))]
    for k, n in (("START_LOCATE_RANDOM_X", "rx"), ("START_LOCATE_RANDOM_Y", "ry")):
        v = r.get(k)
        if isinstance(v, list) and len(v) == 2 and all(isinstance(q, (int, float)) for q in v): a.append("%s=%s:%s" % (n, fl(v[0] * PX), fl(v[1] * PX)))
    for k, n in (("DECREASE_SPEED_X", "decx"), ("DECREASE_SPEED_Y", "decy")):
        if k in r: a.append("%s=%s" % (n, fl(num(r, k, 1))))
    dm = dmgval(r, nm) if flag(r, "ENABLE_DAMAGE") or not "ENABLE_DAMAGE" in r else 0
    if any(p == "hit=0" for p in a): dm = dmgval(r, nm)
    if F & 1 or F & 0x10000000 or flag(r, "NO_CRASH_MONSTER"): dm = 0
    at = str(r.get("ATTACK_TYPE_TO_MONSTER") or "").replace("ATTACKTYPE_", ""); ad = str(r.get("ATTACK_DIR_TO_MONSTER") or "").replace("ATTACKDIR_", "")
    if "PUSH_X_TO_MONSTER" in r or "PUSH_Y_TO_MONSTER" in r: kx, ky = abs(num(r, "PUSH_X_TO_MONSTER")), num(r, "PUSH_Y_TO_MONSTER")
    else: kx, ky = abs(num(r, "DAMAGE_XSPEED")), num(r, "DAMAGE_YSPEED")
    mot = r.get("DAMAGE_MOTION"); mot = I2N.get(int(mot)) if isinstance(mot, (int, float)) else mot
    rc = dict(light=0, heavy=1, down=2, launch=3)[CB.react_of(None, at, ad, ky, mot)]
    a += ["dmg=%s" % fl(dm), "kx=%d" % round(kx * VK), "ky=%d" % round(ky * VK), "react=%d" % rc]
    if "CRASH_START" in r: a.append("cs=%g" % num(r, "CRASH_START"))
    if "CRASH_END" in r: a.append("ce=%g" % num(r, "CRASH_END"))
    if num(r, "HIT_PER_FRAME"): a.append("rehit=%d" % num(r, "HIT_PER_FRAME"))
    if num(r, "DAMAGE_HP"): a.append("ohp=%d" % num(r, "DAMAGE_HP"))
    pd = abs(num(r, "DAMAGETO_PLAYER")) if not flag(r, "NO_CRASH_PLAYER") else 0   # lado do jogador (golpe de monstro)
    if pd: a += ["pd=%s" % fl(pd), "px=%s" % fl(abs(num(r, "DAMAGE_XSPEED")) * VK), "py=%s" % fl(num(r, "DAMAGE_YSPEED") * VK), "pr=%d" % (2 if re.search("DOWN|FLYATK|UPPER", str(mot)) else 1 if "BIGDAMAGE" in str(mot) else 0)]
    if num(r, "EARTH_QUAKE"): a.append("shake=%d" % num(r, "EARTH_QUAKE"))
    if num(r, "EARTH_QUAKE_RUN_FRAME", -1) >= 0: a.append("shakeat=%d" % num(r, "EARTH_QUAKE_RUN_FRAME"))
    for b, n in ((8, "once"), (0x2000, "onehit"), (0x80000, "follow"), (0x40000000, "fhit"), (0x80, "fires"), (0x800, "pull"), (0x4000000, "pull"), (0x20000, "missile")):
        if F & b: a.append(n + "=1")
    for k, n in (("MOTION_TRACE", "mtrace"), ("PLAYER_X_TRACE", "ptx"), ("PLAYER_Y_TRACE", "pty"), ("STOP_AT_CONTACT", "gstop"), ("STOP_AT_LASTBOTTOM_CONTACT", "gstop"), ("END_AT_CONTACT", "gend"), ("END_AT_LASTBOTTOM_CONTACT", "gend"),
                 ("ONLY_ONE_UNIT", "one"), ("USER_MOTION_DEPENDENT", "udep"), ("NO_ALPHA_CHANGE", "noalpha"), ("IS_ACCGRAVITY", "acc"), ("IS_GROUND_BOTTOMBOX", "gbox"), ("TOGGLE_MESH", "hide"), ("IS_SPECIAL_ATTACK", "special")):
        if flag(r, k): a.append(n + "=1")
    if num(r, "NO_CHECK_CONTACT_DAMAGE") > 0: a.append("nogr=%d" % num(r, "NO_CHECK_CONTACT_DAMAGE"))   # vida a partir da qual passa a checar o chao
    if num(r, "STOP_MOTION_TRACE_LIFE", -1) >= 0: a.append("mtend=%d" % num(r, "STOP_MOTION_TRACE_LIFE"))
    if num(r, "TRACE_CREATE_OFFSET_X"): a.append("fx=%s" % fl(num(r, "TRACE_CREATE_OFFSET_X") * PX))
    if num(r, "TRACE_CREATE_OFFSET_Y"): a.append("fy=%s" % fl(num(r, "TRACE_CREATE_OFFSET_Y") * PX))
    a += rules(r, F)
    vis = 0
    if isinstance(r.get("TEXTURE"), (int, float)):
        t = tex(int(r["TEXTURE"]))
        if t:
            sb, db = str(r.get("SRC_BLENDMODE")), str(r.get("DEST_BLENDMODE"))
            add = t[2] or db.endswith("_ONE"); a.append("tex=%s rows=%d add=%d" % (t[0], t[1], add)); vis = 1
            if num(r, "TEXTURE_NO_RENDER_CNT"): a.append("texdelay=%d" % num(r, "TEXTURE_NO_RENDER_CNT"))
    if isinstance(r.get("ANIM_SEQNAME"), str) and r["ANIM_SEQNAME"]: anim_un[r["ANIM_SEQNAME"]] += 1
    if isinstance(r.get("MESHINFO"), dict):
        mm = mesh(nm, r["MESHINFO"], life, dl)
        if mm: a.append(mm)
    if nm in HARD_RX: a.append("rx=%s" % HARD_RX[nm])
    my = meshy(r.get("MESHINFO"))
    out.append(" ".join(a)); tr = 1 if flag(r, "PARTICLE_TRACE") else 0
    g = lambda e, k, d: e[k] if len(e) > k and e[k] is not None else d
    n1 = lambda v, d=0.0: float(v) if isinstance(v, (int, float)) and not isinstance(v, bool) else d
    if isinstance(r.get("PARTICLE_SEQNAME"), str):
        s = seqn(r["PARTICLE_SEQNAME"])
        if s: out.append("objp %s c %s at=-1 x=0 y=0 trace=1 die=0" % (nm, s))
    for e in lst(r.get("CHILD_PARTICLE")):
        s = seqn(g(e, 0, None))
        if s: out.append("objp %s c %s at=%g x=%s y=%s trace=%d die=%d tt=%g" % (nm, s, n1(g(e, 6, -1), -1), fl(n1(g(e, 4, 0)) * PX), fl(n1(g(e, 5, 0)) * PX + my), tr, bool(g(e, 3, False)), n1(g(e, 7, 0))))
    for e in lst(r.get("CRASH_PARTICLE")):
        s = seqn(g(e, 0, None))
        if s: out.append("objp %s h %s at=%g x=%s y=%s contact=%d" % (nm, s, n1(g(e, 4, -1), -1), fl(n1(g(e, 1, 0)) * PX), fl(n1(g(e, 2, 0)) * PX), not g(e, 3, False)))   # 1 = na posicao do objeto; 0 = no ponto do alvo
    kids = set()
    def kid(ci, x, y, at, contact, wh, extra=""):
        c = emit(int(ci), dep + 1) if dep < 9 else None
        if c: kids.add(int(ci)); out.append("obja %s %s x=%s y=%s at=%g contact=%d when=%d%s" % (nm, c, fl(x * PX), fl(y * PX + my), at, contact, wh, extra))
    for e in lst(r.get("AUTO_DAMAGE")):
        if not isinstance(g(e, 0, None), (int, float)): continue
        if any(not isinstance(g(e, k, None), (int, float)) for k in (1, 2, 3, 5)): auto_un[nm] += 1; continue   # o original descarta linha incompleta
        lim = n1(g(e, 6, -1), -1); ex = ("" if lim < 0 else " lim=%g" % lim) + (" die=1" if g(e, 7, False) else "") + (" keep=1" if g(e, 9, False) else "")
        kid(e[0], n1(e[1]), n1(e[2]), n1(e[3]), not g(e, 4, False), int(n1(e[5])), ex)   # coluna 5: 1 = na posicao do objeto; 0 = na do alvo atingido
    if isinstance(r.get("MESHINFO"), dict):   # filhos marcados num quadro da animacao da malha -> vida equivalente
        an = {int(z[1]): z[0] for z in lst(r["MESHINFO"].get("ANIMATION")) if len(z) > 1 and all(isinstance(v, (int, float)) for v in z[:2])}
        for e in lst(r["MESHINFO"].get("MESH_CREATEDAMAGE")):
            if len(e) > 4 and all(isinstance(v, (int, float)) for v in e[:5]): kid(e[0], e[1], e[2], max(1, min(life, an.get(int(e[4]), life)) + dl * e[3]), 0, 2, "" if g(e, 5, False) else " nodir=1")
    for ci, x, y, at, wh, die in EXE.get(i, []):
        if ci not in kids or EXE[i].count((ci, x, y, at, wh, die)) > 1 or len(EXE[i]) > 1: kid(ci, x, y, at, 1, wh, " die=1" if die else "")
    for cn, y, at, wh in HARD.get(nm, []):
        c = emit(N2ID[cn], dep + 1) if cn in N2ID else None
        if c: out.append("obja %s %s x=0 y=%s at=%g contact=0 when=%d" % (nm, c, fl(y), at, wh))
    for e in lst(r.get("TRIGGER")):
        ty = str(g(e, 0, "")); act = g(e, 3, "")
        k = {"TRIGGER_TIME": "t", "TRIGGER_CRASH": "c", "TRIGGER_GROUND_CRASH": "g"}.get(ty)
        ap = py(G[act]) if isinstance(act, str) and act else None
        if not k and ty.isdigit() is False: trig_un[ty] += 1; continue
        if not isinstance(ap, dict): trig_un[ty + ":" + str(act)] += 1; continue
        p = props(ap)
        if p: out.append("objt %s %s v1=%g v2=%g %s" % (nm, k, n1(g(e, 1, 0)), n1(g(e, 2, 0)), " ".join(p)))
    ORDERD.append((nm, out)); return nm
rerr = collections.Counter()
PO = []
def run(mid, sid=None, f1=None):
    PO.clear()
    rw = X.motion_raw(mid); nf = X.frm_split(rw)[0] if rw else (CB.frm_info(mid) or (60,))[0]; G["CUR_NF"] = nf; G["CUR_SID"] = sid; L.execute("RESETP()"); o = []
    for f in range(0, min(nf, f1 if f1 is not None else nf)):
        G["REC"] = L.table(); G["PREC"] = L.table(); e = call(mid, f)
        if e: rerr[(I2N.get(mid), str(e)[:90])] += 1
        for q in G["REC"].values(): o.append((f, int(q[2]), q[3], q[4]))
        for q in G["PREC"].values(): PO.append((f, q[1], q[2], q[3], q[4], q[5]))
        if e == "nofunc": break
    return o, nf
def spawns(name, mid, sid, chain):
    S = []; off = 0; cur = mid; seen = set()
    while cur is not None and cur not in seen:
        seen.add(cur); nx = X.CHAIN.get(cur) if chain else None
        o, nf = run(cur, sid, None if not nx or nx[1] is None else nx[1] + 1)
        for f, i, x, y in o:
            n = emit(i)
            if n == "DT_DOWN_ARROW": S += ["spawn %s %d %s 0 480" % (name, f + off + q // 2, n) for q in range(36)]; continue   # [EST] chuva
            if n: S.append("spawn %s %d %s %s %s" % (name, f + off, n, fl(x * PX), fl(y * PX)))
            else: nodef[id2n.get(i, i)] += 1
        for f, sq, x, y, nd, tr in PO:
            k = seqn(sq)
            if k: S.append("fx %s %d %s %s %s nd=%d tr=%d" % (name, f + off, k, fl(x * PX), fl(y * PX), nd, tr))
        if not nx: break
        off += min(nx[1], nf) if nx[1] is not None else nf; cur = nx[0]
    return S
nodef = collections.Counter()
n2i = X.load_enum(); I2N = {}
for n, i in n2i.items(): I2N.setdefault(i, n)
if __name__ == "__main__":
    X.idx_init(); base = os.path.join(ROOT, "converted", "chars"); tot = {}
    for d in sorted(os.listdir(base)):
        cp = os.path.join(ROOT, "build", "game", "chars", d, "char.txt")
        if not os.path.exists(cp): continue
        if d.startswith("form_"): F = CB.FX.FORMS[d[5:]]; c = F["c"]; j = 0; T = CB.FX.load_form(os.path.join(X.PT, F["tpl"]))
        else: c, _, j = d.partition("_"); c = int(c); j = int(j or 0); T = X.load_template(c, j)
        if not T: print("sem template", d); continue
        X.script_funcs(c); ids = CB.motion_ids(T, n2i, c, j); out = []
        for k in CB.ORDER:
            m = ids.get(k)
            if m is not None and m >= 0: out += spawns(k, m, None, k.startswith("sp"))
        if d == "9" and "DT_MARI1_SENTRY_GUN_SP4" in N2ID:   # [EST] no original o sp4 da 20 s para montar canhoes (SPECIAL4_BUILD); aqui o golpe ja monta um
            q = emit(N2ID["DT_MARI1_SENTRY_GUN_SP4"])
            if q: out.append("spawn sp4 72 %s 32 32" % q)
        for l in open(cp, encoding="utf-8"):
            m = re.match(r"skillatk (\d+) slot=(\w+) .*? sid=(\S+) mid=(MID_\w+) seq=(\d+)", l)
            if m and m[4] in n2i: out += spawns("sk%s_%s" % (m[1], m[2]) + ("" if m[5] == "1" else "." + m[5]), n2i[m[4]], m[3] if not isinstance(G[m[3]], (int, float)) else G[m[3]], False)
        tot[d] = len(out)
        for o in OUTS: open(os.path.join(o, "chars", d, "obj.txt"), "w", encoding="utf-8", newline="\n").write("\n".join(out) + "\n")
    ain = set(); aif = set()   # objetos e particulas usados pelos scripts de monstro
    for f in glob.glob(os.path.join(ROOT, "extracted", "ai", "*.lua")):
        b = re.sub(rb"--[^\n]*", b"", open(f, "rb").read()).decode("latin-1"); ain |= set(re.findall(r"\bDT_\w+", b)); aif |= set(re.findall(r'Particle\w*\s*\(\s*"([^"]+)"', b))
    c0 = len(DONE); print("monstros: DTs", len(ain), "ok", sum(1 for n in sorted(ain) if n in N2ID and emit(N2ID[n])), "novos objetos", len(DONE) - c0, "fx", len(aif), "ok", sum(1 for n in sorted(aif) if seqn(n)))
    lines = [q for n, o in ORDERD for q in o]; fxl = []
    for s in sorted(needfx):
        for e in SEQ[s]:
            t = PE.fx_line(e)
            if t: fxl.append(t)
    import shutil
    # [EST] parceiro da Amy4 sp3: usa a area do BUFF do mesmo especial (a caixa 64x64 nasce atras dela e nunca acerta)
    lines[:] = [l.replace("sx=64 sy=64", "sx=214.4 sy=107.2") if l.startswith("obj DT_AMY4_MELO_SPECIAL3_PARTNER ") else l for l in lines]
    q = []   # canhao do sp4 da Mari: a animacao de tiro (61 quadros) repete ate o fim da vida
    for l in lines:
        if l.startswith("obj DT_MARI1_SENTRY_GUN_SP4 "): l = l.replace("manim=660:0,649:1", "manim=660:0," + ",".join("%d:1" % (649 - 61 * k) for k in range(11)))
        if l.startswith("obja DT_MARI1_SENTRY_GUN_SP4 ") and " at=617 " in l: q += [l.replace(" at=617 ", " at=%d " % (617 - 61 * k)) for k in range(11)]; continue
        q.append(l)
    lines[:] = q
    for o in OUTS:
        open(os.path.join(o, "fx", "dmgobj.txt"), "w", encoding="utf-8", newline="\n").write("\n".join(lines) + "\n")
        open(os.path.join(o, "fx", "dmgfx.txt"), "w", encoding="utf-8", newline="\n").write("\n".join(fxl) + "\n")
    for k, v in PE.TEXINFO.items():
        if v:
            q = os.path.join(OUTS[-1], "fx", v[0])
            if not os.path.exists(q): shutil.copyfile(os.path.join(OUTS[0], "fx", v[0]), q)
    print("arquivos com erro:", ferr); print("tabelas", len(RAW), "objetos", len(ORDERD), "spawns", sum(tot.values()), "fx", len(needfx), "linhas fx", len(fxl))
    print("sem def:", sum(nodef.values()), nodef.most_common(12)); print("erros de execucao:", len(rerr), list(rerr.items())[:12])
    print("tex faltando:", dict(missT)); print("fx faltando:", len(missfx), list(missfx)[:12]); print("trigger nao tratado:", trig_un); print("anim:", anim_un.most_common(20)); print("mesh:", len(mesh_un), list(mesh_un)[:20])
    print("falha malha:", meshfail.most_common(25), "malhas", len([v for v in MESHD.values() if v]))
    print("retangulo nao lido:", dict(rect_un), "AUTO_DAMAGE incompleto:", len(auto_un), list(auto_un)[:12])
    if len(OUTS) > 1: shutil.copytree(os.path.join(OUTS[0], "fx", "mesh"), os.path.join(OUTS[1], "fx", "mesh"), dirs_exist_ok=True)
    print({k: v for k, v in tot.items() if v < 8})

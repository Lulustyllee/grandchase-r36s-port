#!/usr/bin/env python3
"""AI_*.lua (extracted/ai, decifrados) -> converted/stages/_mon/ai/<AI>.ai  (+ <slug>_ai.txt por monstro, + damage.txt, + coverage).

Compila o subconjunto de Lua usado pelos scripts de AI para um IR de texto (statements em linhas, expressoes
em prefixo S) que um interpretador C++ pequeno executa. Nada e inventado: ranges, frames e probabilidades saem
literalmente do .lua. Especificacao em docs/ai.md.

Uso: python -I tools/ai_export.py [--motions] [--only AI_Orc.lua ...]
  sem --motions: nao exporta animacoes novas (so mapeia as ja existentes); --motions exporta as que faltam.
"""
import os, re, sys, json, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
EX = os.path.join(ROOT, "extracted")
AIDIR = os.path.join(EX, "ai")
MONDIR = os.path.join(ROOT, "converted", "stages", "_mon")
OUTAI = os.path.join(MONDIR, "ai")
PXS = 0.8   # px GC -> px engine (docs/gameplay_dados.md)


def rd(p): return open(p, "rb").read().decode("cp949", "replace").replace("\r", "")


# ------------------------------------------------------------------ enums (resolvidos em numeros)
_ENUM = {}
KEEP_SYM = ("DT_", "MON_", "MID_")
def enums():
    if _ENUM: return _ENUM
    for f in ("script/Enum.stg", "Char_Script/DamageEnum.stg", "Char_Script/MotionEnum.stg", "Char_Script/BuffEnum.stg"):
        p = os.path.join(EX, f)
        if not os.path.exists(p): continue
        for m in re.finditer(r"^\s*([A-Za-z_]\w*)\s*=\s*(-?\d+)\s*,?\s*(?:--.*)?$", rd(p), re.M):
            _ENUM.setdefault(m.group(1), int(m.group(2)))
    _ENUM["TRUE"] = 1; _ENUM["FALSE"] = 0
    return _ENUM


# ------------------------------------------------------------------ lexer
KW = {"and", "break", "do", "else", "elseif", "end", "false", "for", "function", "if", "in", "local", "nil", "not", "or",
      "repeat", "return", "then", "true", "until", "while"}
TOK = re.compile(r"""\s+|--\[(=*)\[.*?\]\1\]|--[^\n]*|(?P<long>\[(=*)\[.*?\]\3\])|(?P<num>0[xX][0-9a-fA-F]+|\d+\.?\d*(?:[eE][-+]?\d+)?|\.\d+(?:[eE][-+]?\d+)?)
 |(?P<name>[A-Za-z_]\w*)|(?P<str>"(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])*')|(?P<op>\.\.\.|\.\.|==|~=|<=|>=|[-+*/%^#<>=(){}\[\];:,.])""", re.S | re.X)


def lex(src):
    out = []; i = 0
    while i < len(src):
        m = TOK.match(src, i)
        if not m: raise SyntaxError("lex em %d: %r" % (i, src[i:i + 20]))
        i = m.end()
        if m.lastgroup == "long": out.append(("str", _longstr(m.group("long"))))
        elif m.lastgroup == "num":
            s = m.group("num"); out.append(("num", int(s, 16) if s[:2].lower() == "0x" else (float(s) if re.search(r"[.eE]", s) else int(s))))
        elif m.lastgroup == "name": out.append(("kw" if m.group("name") in KW else "name", m.group("name")))
        elif m.lastgroup == "str":
            s = m.group("str"); out.append(("str", re.sub(r"\\(.)", lambda k: {"n": "\n", "t": "\t", "r": "\r"}.get(k.group(1), k.group(1)), s[1:-1])))
        elif m.lastgroup == "op": out.append(("op", m.group("op")))
    out.append(("eof", None))
    return out


def _longstr(s):
    m = re.match(r"\[(=*)\[(.*)\]\1\]$", s, re.S)
    return m.group(2)


# ------------------------------------------------------------------ parser -> AST
class P:
    def __init__(self, toks): self.t = toks; self.i = 0
    def pk(self): return self.t[self.i]
    def nx(self): x = self.t[self.i]; self.i += 1; return x
    def is_(self, v, k=None):
        t = self.t[self.i]; return t[1] == v and (k is None or t[0] == k) and t[0] in ("op", "kw")
    def acc(self, v):
        if self.is_(v): self.i += 1; return True
        return False
    def exp(self, v):
        if not self.acc(v): raise SyntaxError("esperado %r, veio %r (tok %d)" % (v, self.pk(), self.i))
    def name(self):
        t = self.nx()
        if t[0] != "name": raise SyntaxError("nome esperado, veio %r" % (t,))
        return t[1]

    def block(self):
        body = []
        while True:
            t = self.pk()
            if t[0] == "eof" or (t[0] == "kw" and t[1] in ("end", "else", "elseif", "until")): break
            if self.acc(";"): continue
            if self.is_("return"):
                self.nx(); ex = []
                if not (self.pk()[0] == "eof" or (self.pk()[0] == "kw" and self.pk()[1] in ("end", "else", "elseif", "until")) or self.is_(";")):
                    ex = self.exprlist()
                self.acc(";"); body.append(("return", ex)); break
            if self.is_("break"): self.nx(); self.acc(";"); body.append(("break",)); break
            body.append(self.stmt())
        return body

    def stmt(self):
        t = self.pk()
        if t[0] == "kw":
            k = t[1]
            if k == "if":
                self.nx(); arms = []; c = self.expr(); self.exp("then"); arms.append((c, self.block())); els = None
                while True:
                    if self.acc("elseif"): c = self.expr(); self.exp("then"); arms.append((c, self.block()))
                    elif self.acc("else"): els = self.block()
                    else: break
                self.exp("end"); return ("if", arms, els)
            if k == "while": self.nx(); c = self.expr(); self.exp("do"); b = self.block(); self.exp("end"); return ("while", c, b)
            if k == "do": self.nx(); b = self.block(); self.exp("end"); return ("do", b)
            if k == "repeat": self.nx(); b = self.block(); self.exp("until"); return ("repeat", b, self.expr())
            if k == "for":
                self.nx(); n1 = self.name()
                if self.acc("="):
                    a = self.expr(); self.exp(","); b = self.expr(); c = self.expr() if self.acc(",") else None
                    self.exp("do"); bd = self.block(); self.exp("end"); return ("for", n1, a, b, c, bd)
                names = [n1]
                while self.acc(","): names.append(self.name())
                self.exp("in"); ex = self.exprlist(); self.exp("do"); bd = self.block(); self.exp("end"); return ("forin", names, ex, bd)
            if k == "function":
                self.nx(); target = ("var", self.name()); method = False
                while self.is_(".") or self.is_(":"):
                    m = self.nx()[1]; target = ("index", target, ("str", self.name()))
                    if m == ":": method = True; break
                params = self.params(method); body = self.block(); self.exp("end")
                return ("set", [target], [("func", params, body)])
            if k == "local":
                self.nx()
                if self.acc("function"):
                    n = self.name(); params = self.params(False); body = self.block(); self.exp("end")
                    return ("local", [n], [("func", params, body)])
                names = [self.name()]
                while self.acc(","): names.append(self.name())
                ex = self.exprlist() if self.acc("=") else []
                return ("local", names, ex)
        e = self.suffixed()
        if self.is_("=") or self.is_(","):
            tg = [e]
            while self.acc(","): tg.append(self.suffixed())
            self.exp("="); return ("set", tg, self.exprlist())
        if e[0] not in ("call", "mcall"): raise SyntaxError("statement invalido %r" % (e,))
        return ("callstmt", e)

    def params(self, method):
        self.exp("("); ps = ["self"] if method else []
        while not self.is_(")"):
            ps.append(self.nx()[1])
            if not self.acc(","): break
        self.exp(")"); return ps

    def exprlist(self):
        l = [self.expr()]
        while self.acc(","): l.append(self.expr())
        return l

    def primary(self):
        t = self.nx()
        if t[0] == "name": return ("var", t[1])
        if t[0] == "op" and t[1] == "(": e = self.expr(); self.exp(")"); return ("paren", e)
        raise SyntaxError("expressao invalida %r" % (t,))

    def suffixed(self):
        e = self.primary()
        while True:
            t = self.pk()
            if t[0] == "op" and t[1] == ".": self.nx(); e = ("index", e, ("str", self.name()))
            elif t[0] == "op" and t[1] == "[": self.nx(); k = self.expr(); self.exp("]"); e = ("index", e, k)
            elif t[0] == "op" and t[1] == ":":
                self.nx(); n = self.name(); e = ("mcall", e, n, self.args())
            elif (t[0] == "op" and t[1] in ("(", "{")) or t[0] == "str": e = ("call", e, self.args())
            else: return e

    def args(self):
        t = self.pk()
        if t[0] == "str": self.nx(); return [("str", t[1])]
        if t[0] == "op" and t[1] == "{": return [self.table()]
        self.exp("(")
        if self.acc(")"): return []
        a = self.exprlist(); self.exp(")"); return a

    def table(self):
        self.exp("{"); items = []
        while not self.is_("}"):
            if self.pk()[0] == "name" and self.t[self.i + 1][:2] == ("op", "="):
                k = self.nx()[1]; self.nx(); items.append(("kv", ("str", k), self.expr()))
            elif self.is_("["):
                self.nx(); k = self.expr(); self.exp("]"); self.exp("="); items.append(("kv", k, self.expr()))
            else: items.append(("arr", self.expr()))
            if not (self.acc(",") or self.acc(";")): break
        self.exp("}"); return ("table", items)

    def simple(self):
        t = self.pk()
        if t[0] == "num": self.nx(); return ("num", t[1])
        if t[0] == "str": self.nx(); return ("str", t[1])
        if t[0] == "kw" and t[1] in ("nil", "true", "false"): self.nx(); return (t[1],)
        if t[0] == "op" and t[1] == "{": return self.table()
        if t[0] == "kw" and t[1] == "function":
            self.nx(); ps = self.params(False); b = self.block(); self.exp("end"); return ("func", ps, b)
        return self.suffixed()

    BIN = {"or": 1, "and": 2, "<": 3, ">": 3, "<=": 3, ">=": 3, "~=": 3, "==": 3, "..": 5, "+": 6, "-": 6, "*": 7, "/": 7, "%": 7, "^": 10}
    RIGHT = {"..", "^"}
    def expr(self, lim=0):
        t = self.pk()
        if (t[0] == "kw" and t[1] == "not") or (t[0] == "op" and t[1] in ("-", "#")):
            self.nx(); a = self.expr(8); e = ({"not": "not", "-": "neg", "#": "len"}[t[1]], a)
        else: e = self.simple()
        while True:
            t = self.pk(); op = t[1] if t[0] in ("op", "kw") else None
            if op not in self.BIN or self.BIN[op] <= lim: return e
            self.nx(); pr = self.BIN[op]
            r = self.expr(pr - 1 if op in self.RIGHT else pr); e = (op, e, r)


# ------------------------------------------------------------------ emissao do IR
def fnum(v):
    if isinstance(v, int): return str(v)
    s = repr(float(v)); return s[:-2] if s.endswith(".0") else s


class Em:
    def __init__(self, stats):
        self.st = stats; self.EN = enums(); self.lines = []; self.locals = [set()]

    def qs(self, s): return '"' + s.replace("\\", "\\\\").replace('"', '\\"').replace("\n", "\\n") + '"'

    def ex(self, e):
        k = e[0]
        if k == "num": return fnum(e[1])
        if k == "str": return self.qs(e[1])
        if k in ("nil", "true", "false"): return k
        if k == "var":
            n = e[1]
            if n in self.EN and not n.startswith(KEEP_SYM) and not self.is_local(n): return fnum(self.EN[n])
            if re.match(r"^[A-Z][A-Z0-9_]*$", n) and not self.is_local(n): return "(sym %s)" % n
            return n
        if k == "paren": return self.ex(e[1])
        if k == "index":
            if e[2][0] == "str" and re.match(r"^\w+$", e[2][1]): return "(. %s %s)" % (self.ex(e[1]), e[2][1])
            return "([] %s %s)" % (self.ex(e[1]), self.ex(e[2]))
        if k == "call":
            self.st["calls"][e[1][1] if e[1][0] == "var" else "?"] += 1
            return "(call %s%s)" % (self.ex(e[1]), "".join(" " + self.ex(a) for a in e[2]))
        if k == "mcall":
            r = e[1]; rn = r[1] if r[0] == "var" else "?"
            self.st["methods"][(rn if rn in ("pMonster", "MonsterManager") else "other:" + str(rn), e[2])] += 1
            return "(: %s %s%s)" % (self.ex(r), e[2], "".join(" " + self.ex(a) for a in e[3]))
        if k == "table": return "(tbl%s)" % "".join(" " + (("(kv %s %s)" % (self.ex(i[1]), self.ex(i[2]))) if i[0] == "kv" else self.ex(i[1])) for i in e[1])
        if k == "func":
            self.anon = getattr(self, "anon", 0) + 1; nm = "__anon%d" % self.anon
            self.func(nm, e, 0, "closure"); return nm
        if k == "neg" and e[1][0] == "num": return fnum(-e[1][1])
        if k in ("not", "neg", "len"): return "(%s %s)" % (k, self.ex(e[1]))
        return "(%s %s %s)" % (e[0], self.ex(e[1]), self.ex(e[2]))

    def is_local(self, n): return any(n in s for s in self.locals)

    def w(self, ind, s): self.lines.append("  " * ind + s)

    def blk(self, body, ind, new_scope=True):
        if new_scope: self.locals.append(set())
        for s in body: self.stmt(s, ind)
        if new_scope: self.locals.pop()

    def stmt(self, s, ind):
        k = s[0]; w = self.w
        if k == "local":
            if s[2] and len(s[2]) == 1 and s[2][0][0] == "func":
                self.locals[-1].update(s[1]); self.func(s[1][0], s[2][0], ind, "localfn"); return
            ex = " ".join(self.ex(e) for e in s[2]); self.locals[-1].update(s[1])
            w(ind, "local (%s) (%s)" % (" ".join(s[1]), ex))
        elif k == "set":
            if len(s[2]) == 1 and s[2][0][0] == "func" and len(s[1]) == 1:
                t = s[1][0]; nm = t[1] if t[0] == "var" else None
                if nm: self.func(nm, s[2][0], ind, "fn"); return
                self.func(self.ex(t).replace(" ", "_").strip("()"), s[2][0], ind, "fn"); return
            w(ind, "set (%s) (%s)" % (" ".join(self.ex(t) for t in s[1]), " ".join(self.ex(e) for e in s[2])))
        elif k == "callstmt": w(ind, "call " + self.ex(s[1]))
        elif k == "if":
            for n, (c, b) in enumerate(s[1]):
                w(ind, ("if " if n == 0 else "elseif ") + self.ex(c)); self.blk(b, ind + 1)
            if s[2] is not None: w(ind, "else"); self.blk(s[2], ind + 1)
            w(ind, "end")
        elif k == "while": w(ind, "while " + self.ex(s[1])); self.blk(s[2], ind + 1); w(ind, "end")
        elif k == "do": w(ind, "do"); self.blk(s[1], ind + 1); w(ind, "end")
        elif k == "repeat": w(ind, "repeat"); self.blk(s[1], ind + 1); w(ind, "until " + self.ex(s[2]))
        elif k == "for":
            self.locals.append({s[1]})
            w(ind, "for %s %s %s %s" % (s[1], self.ex(s[2]), self.ex(s[3]), self.ex(s[4]) if s[4] else "1")); self.blk(s[5], ind + 1, False)
            self.locals.pop(); w(ind, "end")
        elif k == "forin":
            self.locals.append(set(s[1]))
            w(ind, "forin (%s) (%s)" % (" ".join(s[1]), " ".join(self.ex(e) for e in s[2]))); self.blk(s[3], ind + 1, False)
            self.locals.pop(); w(ind, "end")
        elif k == "return": w(ind, "return" + "".join(" " + self.ex(e) for e in s[1]))
        elif k == "break": w(ind, "break")

    def func(self, name, f, ind, kw):
        self.locals.append(set(f[1])); self.w(ind, "%s %s (%s)" % (kw, name, " ".join(f[1]))); self.blk(f[2], ind + 1, False)
        self.locals.pop(); self.w(ind, "end")


# ------------------------------------------------------------------ constantes estaticas (ActionList/CallBack)
def const(e):
    k = e[0]
    if k in ("num", "str"): return e[1]
    if k == "true": return True
    if k == "false": return False
    if k == "nil": return None
    if k == "neg": return -const(e[1])
    if k == "var": return ("sym", e[1])
    if k == "table":
        d = {}; arr = []
        for it in e[1]:
            if it[0] == "kv": d[const(it[1])] = const(it[2])
            else: arr.append(const(it[1]))
        return {"_arr": arr, "_kv": d}
    raise ValueError("nao constante")


def sym(v):
    if isinstance(v, tuple): return v[1]
    return v


# ------------------------------------------------------------------ API classes (cobertura)
# core = o interpretador C++ precisa implementar; noop = efeito so visual/sonoro/rede (pode ser ignorado sem mudar a mecanica)
NOOP = {m: 1 for m in """AddParticleNoDirection AddParticle AddTraceParticleToBone AddTraceParticle AddTraceParticleOffset PlaySound
AddTraceParticleDieToClear ToggleRender StartText EarthQuake SetDrawSlash CameraVib SkillReadyEffectNoStop SkillReadyEffect AddParticleBorn
AddTraceParticleNoDirection AddParticleToChildMeshBone ClearTraceIcon SetShakeEffectFrame SetChildMeshMotion SetChildMeshMotion_Front
ClearChildMeshOneTimeMotion EarthQuakeWithRange ToggleMonsterInfo AddParticleModel StartAfterImage EndAfterImage SetTitleText
SetRealMiniMap_AddTexture SetRealMiniMap_BaseRender SetRealMiniMap_StaticScale SetTexture AddBlackHoleEffect ToggleExtraMesh ToggleExtraMeshAll
SetMeshRender SetShieldEffect SetZPos KamikiLightningReady KamikiLightning SetEarthQuake EndBlur RenderHitNumber AddParticleArg FlashScreen SendMonsterKill GetSelectTexture ToggleBaseMesh IsOldGraphicQuality RenderBox BroadInGameMessage SetMagicEffect ClearMagicEffect
IsMagicEffect SetMagicPlayerEffect ClearMagicPlayerEffect AddParticleNoDirectionPos GetMeshRender IsRenderOn Fear""".split()}
NETWORK = set("IsHost RequestChangeStateToHost IsAIConnectKey GetSummonPlayerUID GetSummonpMonsterUID GetLocalPlayer GetMaxPlayer GetGameMode GetPlayerByUID".split())
CORE = set("""SetState CheckState CheckPreState GetLastFrame SetSpeedX SetSpeedY GetSpeedX GetSpeedY SetSuperArmor IsSuperArmor ResetDelay CheckTargetInRange
RegistReaction TurnToTarget SetFrameLock GetFrameLock FloatRand FloatAbs SetPushCheck GetIsRight SetIsRight SetNoCheckContact GetHP SetHP GetMaxHP SetMaxHP
AddDamage AddDamageWithLocate AddDamageWithLocateAngle AddDamageWithSpeed AddDamageWithStatic AddDamageWithStatic2 AddDamageWithAngle AddDamageWithLocateDirect
AddDamageWithPacket AddDamageWithLocateAndIdentifie GetWalkSpeed GetRunSpeed GetIsContact IsTarget GetX GetY SetX SetY SetInvincible SetInvincibleFrame SetDownDelay
GetDownDelay GetTargetX GetTargetY GetTargetIsContact GetTargetIsRight SetIgnoreFHCheck SetMapTempValue GetMapTempValue EndMonster SetTarget ReleaseTarget AddCountValue
SetCountValue GetCountValue SetFly SetInitAI GetInitAI SummonMonster RegisterSummonMonsterType GetEnemyCntInRange GetAngleToTarget ComputeAngleToTarget SetDamageDiff
GetDamageDiff SetAttackPoint GetAttackPoint GetLevel GetDamageWhat SetDamageWhat InitTimer StartTimer GetTimer SetDelay SetNoChangeState SetNoCrashDamage
CheckSummonSlot GetSummonedMonsterCount SummonMonsterStaticSlot CheckSummonMotherDist TurnToMother SameTurnToMother GetMotherPos Turn SetAttackCheck StartAttack EndAttack
DeleteAllMyDamageToType IsMyDamageToType CheckNearFootHold CheckStandBlock IsPlatformer IsBackAttack GetStageX GetStageY SetShield GetShield SetDamageLife
GetLiveMonsterCnt CheckLiveMonster IsTempTarget SetTempTargetPos GetTempTargetPos ReleaseTempTargetPos TurnToTempTarget SetNotCheckStateWall SetSuperArmorFrame PullPlayer
SetTrace GetBonePos CheckPlayerInRange GetEnemyDistAllRange SetTargetToPlayer SetTargetNearPlayer SetStaticTarget SetTargetAllRange FreezeAttack SetLive GetSpecialType
IsSpecialAttack EffectiveTarget GetMonsterIndex IsTargetMonster IsTargetMonsterType SetMonsterStateStat AddDamageToAlivePlayer GetPlayerTarget Setv3TempValue
IsTargetSyncObject GetTargetSyncObjectPos TurnToSyncObjectTarget SetSyncObjectTargetAllRange CheckSyncObjectTarget GetSyncObjectInstanceCount IsSummonMonsterByTrigger IsLiveMonsterToType IsLiveBossMonster GetMonsterType IsLastBottom SetTraceIndex SetTraceGap SetTracePercent Getv3TempValue GetLiveMonsterNum IsLiveDamageIdentifie SetRight DirectMotionInput GetPlayerPos GetPlayerIsRight IsTargetPlayer GetDamageInstanceCount GetShadowPos IsBoxIn GetMonsterTarget SetMonsterTargetManual GetTarget GetFly SetPushBoundBox GetTraceParticleNum SavePosition RestorePosition GetTargetGroundX GetTargetGroundY IsLive GetBuffLevel GetIsContactByPos AddDamageWithTargetPos SetTargetingDelayTime SendDropInfo SetMovement GetState SetPlayerTargetManual ResetTraceIcon GetMagicEffectTime ClearMagicEffect_NotMeBroad SetMagicEffect_NotMeBroad IsExistDamageType ShowMissAttack GetLiveMonsterToType SetIsContact ClearALLMagicEffect GetFrame GetMonsterHighHPNum""".split())


def classify(recv, m):
    if m in NOOP: return "noop"
    if m in NETWORK: return "net"
    if recv == "pMonster" or recv == "MonsterManager":
        return "core" if m in CORE or m == "GetMonster" else "unknown"
    return "other"


# ------------------------------------------------------------------ compilacao de um arquivo
def strip(src): return src


def compile_file(path, common_fns=None):
    """-> dict(name, text, states[], triggers[], cb{}, stats, errors[])"""
    name = os.path.splitext(os.path.basename(path))[0]
    src = rd(path)
    stats = dict(calls=collections.Counter(), methods=collections.Counter())
    res = dict(name=name, stats=stats, err=[], states=[], cb={}, text="", other_lists=[])
    try:
        ast = P(lex(src)).block()
    except Exception as e:
        res["err"].append("parse: %s" % e); return res
    em = Em(stats)
    lines = []
    for s in ast:
        # tabelas estaticas especiais
        if s[0] == "set" and len(s[1]) == 1 and s[1][0] == ("var", "ActionList") and s[2][0][0] == "table":
            try:
                c = const(s[2][0]); res["states"] = c["_arr"]; continue
            except Exception as e: res["err"].append("ActionList dinamica: %s" % e)
        if s[0] == "set" and len(s[1]) == 1 and s[1][0] == ("var", "CallBack") and s[2][0][0] == "table":
            try: res["cb"] = {k: sym(v) for k, v in const(s[2][0])["_kv"].items()}; continue
            except Exception as e: res["err"].append("CallBack: %s" % e)
        try:
            em.lines = []; em.stmt(s, 0); lines += em.lines
        except Exception as e:
            res["err"].append("emit: %s" % e)
    res["text"] = "\n".join(lines)
    return res


def fmt_motion(v): return sym(v)


def state_lines(res):
    """ActionList estatica -> linhas `state` / `trig`."""
    out = []; ids = []
    for n, a in enumerate(res["states"]):
        if not isinstance(a, dict): continue
        kv = a["_kv"]; sid = sym(kv.get("ID")); ids.append(sid)
        parts = ["state", str(sid), "motion", str(sym(kv.get("Motion", "-")) or "-"), "func", str(sym(kv.get("Func", "-")))]
        if sym(kv.get("EnableMoveCheck")) not in (None, 0, False): parts.append("movecheck")
        if kv.get("MoveFailFunc"): parts += ["movefail", sym(kv["MoveFailFunc"])]
        if sym(kv.get("IsFallDownMotion")) not in (None, 0, False, "FALSE"): parts.append("falldown")
        for k, v in kv.items():
            if k not in ("ID", "Motion", "Func", "EnableMoveCheck", "MoveFailFunc", "IsFallDownMotion", "Trigger") and not isinstance(v, dict):
                parts.append("%s=%s" % (k, sym(v)))
        out.append(" ".join(parts))
        tr = kv.get("Trigger")
        if isinstance(tr, dict):
            for t in tr["_arr"]:
                if not isinstance(t, dict): continue
                tk = t["_kv"]; f = sym(tk.get("AIFunc"))
                extra = " ".join("%s=%s" % (k, sym(v)) for k, v in tk.items() if k not in ("AIFunc", "AICheckFrame", "DelayFrame") and not isinstance(v, dict))
                out.append("trig %s check=%s delay=%s func=%s%s" % (sid, sym(tk.get("AICheckFrame", 0)), sym(tk.get("DelayFrame", 0)), f, (" " + extra) if extra else ""))
    return out


# ------------------------------------------------------------------ Damage[DT_x] (hitbox/dano/knock) dos monstros
def damage_defs(used):
    d = os.path.join(EX, "Char_Script"); raw = {}
    for f in os.listdir(d):
        if not f.lower().endswith((".stg", ".lua")): continue
        t = re.sub(r"--[^\n]*", "", rd(os.path.join(d, f)))
        for m in re.finditer(r"Damage\[(DT_\w+)\]\s*=\s*\{(.*?)\n\}", t, re.S):
            kv = {}
            for k, v in re.findall(r"\b([A-Z][A-Z0-9_]*)\s*=\s*([^,\n]+?)\s*,?\s*(?:\n|$)", m.group(2)):
                kv.setdefault(k, v.strip())
            raw.setdefault(m.group(1), kv)
    def res(n, depth=0):
        kv = dict(raw.get(n, {})); par = kv.get("PARENT")
        if par and depth < 6:
            pn = next((k for k in raw if False), None)
        return kv
    lines = []
    for n in sorted(used):
        if n not in raw: lines.append("# dt %s: sem tabela Damage[]" % n); continue
        kv = raw[n]
        lines.append("dt %s %s" % (n, " ".join("%s=%s" % (k, v.replace(" ", "")) for k, v in kv.items())))
    return lines, [n for n in used if n not in raw]


# ------------------------------------------------------------------ mapa slug -> AI
def main():
    import argparse
    ap = argparse.ArgumentParser(); ap.add_argument("--motions", action="store_true"); ap.add_argument("--only", nargs="*")
    a = ap.parse_args()
    os.makedirs(OUTAI, exist_ok=True)
    files = sorted(f for f in os.listdir(AIDIR) if f.startswith("AI_") and f.lower().endswith(".lua"))
    if a.only: files = [f for f in files if f in a.only]
    allstats = dict(methods=collections.Counter(), calls=collections.Counter()); report = {}
    dts = set(); compiled = {}
    for f in files:
        r = compile_file(os.path.join(AIDIR, f)); compiled[f.lower()] = r
        for k, v in r["stats"]["methods"].items(): allstats["methods"][k] += v
        for k, v in r["stats"]["calls"].items(): allstats["calls"][k] += v
        txt = r["text"]; dts |= set(re.findall(r"\(sym (DT_\w+)\)", txt))
        for sid_ in r["states"]: pass
        head = ["# %s  (gerado por tools/ai_export.py; ver docs/ai.md)" % f]
        head += state_lines(r)
        for k, v in r["cb"].items(): head.append("cb %s %s" % (k, v))
        open(os.path.join(OUTAI, os.path.splitext(f)[0] + ".ai"), "w", encoding="utf-8", newline="\n").write("\n".join(head) + "\n" + txt + "\n")
        report[f.lower()] = r
    dl, missing = damage_defs(dts)
    open(os.path.join(OUTAI, "damage.txt"), "w", encoding="utf-8", newline="\n").write("\n".join(dl) + "\n")
    json.dump({"methods": {"%s:%s" % k: v for k, v in allstats["methods"].items()}, "calls": dict(allstats["calls"]),
               "errors": {f: r["err"] for f, r in report.items() if r["err"]}, "dt_missing": missing},
              open(os.path.join(OUTAI, "_stats.json"), "w"), indent=1)
    # mapeamento por monstro + cobertura
    import stages_export as S
    link(report, S, a)


def link(report, S, a):
    import convert as C, depot
    S.FORCE = False
    tpls = S.templates(); inv = collections.Counter(); tot = 0; ok = 0; bad = collections.Counter(); badmon = []
    prob_by_mon = {}
    for mid, tp in sorted(tpls.items()):
        slug = S.mon_slug(mid)
        if not os.path.exists(os.path.join(MONDIR, slug + ".json")): continue
        if not tp["ai"]: continue
        key = tp["ai"].lower(); r = report.get(key) or report.get(os.path.basename(key))
        tot += 1
        if not r: badmon.append((slug, "AI ausente")); continue
        unsup = set()
        for (recv, m), n in r["stats"]["methods"].items():
            c = classify(recv, m)
            if c == "unknown": unsup.add(m); bad[m] += 1
        # corpo das funcoes/estados: motions
        out = ["# %s: AI %s init=%s fly=%s" % (slug, tp["ai"], tp["init"], json.load(open(os.path.join(MONDIR, slug + ".json"))).get("fly")),
               "ai %s" % os.path.splitext(tp["ai"])[0], "init %s" % (tp["init"] or "-"),
               "walkspeed %s" % fnum(tp["walk"]), "# scale %s width %s height %s" % (tp["scale"], tp["w"], tp["h"])]
        mj = json.load(open(os.path.join(MONDIR, slug + ".json")))
        known = {}
        for k, suf in (("idle", None), ("walk", None), ("atk", None), ("hit", None), ("die", None)):
            if mj.get(k): known[k] = mj[k]
        mm = motion_map(tp, r, slug, mj, S, C, depot, a.motions, out)
        for ln in out: pass
        open(os.path.join(MONDIR, slug + "_ai.txt"), "w", encoding="utf-8", newline="\n").write("\n".join(out) + "\n")
        if r["err"] or unsup or mm["missing"]:
            badmon.append((slug, "; ".join(filter(None, [("erro:" + ",".join(r["err"][:1])) if r["err"] else "", ("api:" + ",".join(sorted(unsup))) if unsup else "",
                                                        ("motion sem anim:%d" % len(mm["missing"])) if mm["missing"] else ""]))))
        else: ok += 1
    cov = ["monstros com AI: %d; completos: %d" % (tot, ok), "API nao suportada (n de monstros): %s" % bad.most_common(), "incompletos:"] + ["  %s: %s" % b for b in badmon]
    open(os.path.join(OUTAI, "_coverage.txt"), "w", encoding="utf-8").write("\n".join(cov) + "\n")
    print("monstros com AI: %d; completos: %d" % (tot, ok))
    print("API nao suportada (por n de monstros):", bad.most_common(30))
    print("incompletos:", len(badmon)); [print("  ", b) for b in badmon[:25]]


def motion_map(tp, r, slug, mj, S, C, depot, export, out):
    """Mapeia Motion=*.frm de cada state para um anim .bin do monstro. Reusa os existentes (idle/walk/atk/hit/die do stages_export)
    e, com --motions, exporta os demais (<slug>_m_<nome>_anim.bin)."""
    states = [a for a in r["states"] if isinstance(a, dict)]
    existing = {}
    for k in ("idle", "walk", "atk", "hit", "die"):
        if mj.get(k): existing[k] = mj[k]
    missing = []; mapped = {}
    need = []
    for a in states:
        mo = sym(a["_kv"].get("Motion"))
        if not mo or mo in mapped: continue
        need.append(mo)
    for mo in need:
        p = depot.path(mo)
        if not p: mapped[mo] = None; missing.append(mo); continue
        mapped[mo] = ("PEND", p)
    # reaproveita as anims que o stages_export ja gravou (mesmo .frm que escolheu): reconstroi com pick_motion
    act = {}
    for a in states: act[sym(a["_kv"].get("ID"))] = (sym(a["_kv"].get("Motion")), sym(a["_kv"].get("Func")))
    def pm(cands, key):
        p = S.pick_motion(act, cands, nnodes(tp, S, C), [], tol=mj.get("tol", 4)) if cands else None
        if p and key in existing:
            for mo, v in mapped.items():
                if v and v != None and v[1] == p and v[0] == "PEND": mapped[mo] = ("OK", existing[key])
    atk_c = ["ATTACK01", "ATTACK", "ATTACK02", "ATTACK03", "ATTACK04", "SPECIAL_ATTACK"] + [k for k in act if k.startswith("ATTACK")] + [k for k in act if re.search(r"ATTACK|SKILL|SPECIAL|SHOT|FIRE|THROW|SHOOT", k)]
    try:
        pm(["WAIT", "IDLE", "STAND"], "idle"); pm(["WALK", "RUN", "MOVE", "IDLE"], "walk"); pm(atk_c, "atk")
        pm(["DAMAGE_MIDDLE", "DAMAGE_UP", "DAMAGE", "DAMAGE_DOWN"], "hit"); pm(["DIE", "DIE01", "DIE02", "DIE_LANDING"], "die")
    except Exception: pass
    todo = [(mo, v[1]) for mo, v in mapped.items() if v and v[0] == "PEND"]
    if export and todo:
        todo2 = []
        for mo, p in todo:
            fn = "%s_m_%s_anim.bin" % (slug, re.sub(r"[^a-z0-9]", "", os.path.splitext(mo)[0].lower()))
            todo2.append((mo, p, fn))
        done = export_motions(tp, slug, todo2, S, C, depot)
        for mo, p, fn in todo2:
            if fn in done: mapped[mo] = ("OK", fn)
            else: mapped[mo] = None; missing.append(mo)
    for mo, v in list(mapped.items()):
        fn = "%s_m_%s_anim.bin" % (slug, re.sub(r"[^a-z0-9]", "", os.path.splitext(mo)[0].lower()))
        if v and v[0] == "PEND" and os.path.exists(os.path.join(MONDIR, fn)): mapped[mo] = ("OK", fn)
    for mo, v in mapped.items():
        if v and v[0] == "OK": out.append("motion %s %s" % (mo, v[1]))
        else: out.append("motion %s -" % mo);
    return dict(missing=[m for m in mapped if not mapped[m] or mapped[m][0] != "OK"])


_NN = {}
def nnodes(tp, S, C):
    k = id(tp)
    if k not in _NN:
        _NN[k] = S.mon_model(tp, {}, [], "x")["nn"]
    return _NN[k]


def tp_actions(tp, S):
    return S.ai_info(tp["ai"], tp["init"])["actions"]


def export_motions(tp, slug, todo, S, C, depot):
    """regrava <slug>.bin + anims extras via convert.build (determinístico: mesmo .bin de antes)."""
    try:
        mdl = S.mon_model(tp, {}, [], slug); nn = mdl["nn"]; tol = json.load(open(os.path.join(MONDIR, slug + ".json"))).get("tol", 4)
        motions = []
        for mo, p, fn in todo:
            try:
                if not S.clip_ok(C.parse_frm(p)[1], nn, max(tol, 12)): continue    # clips de esqueleto menor: nos extras ficam em pose de bind
            except Exception: continue
            motions.append((p, fn))
        if not motions: return set()
        wait = S.pick_motion(tp_actions(tp, S), ["WAIT", "IDLE", "STAND"], nn, [], tol=tol)
        # build tambem reescreve slug.bin: usamos um nome temporario p/ nao tocar no existente
        S.mon_build(mdl, slug + "__tmpai", motions, wait)
        try: os.remove(os.path.join(MONDIR, slug + "__tmpai.bin"))
        except OSError: pass
        return {fn for _, fn in motions}
    except Exception as e:
        print("  motions %s: %s" % (slug, e)); return set()


if __name__ == "__main__":
    main()

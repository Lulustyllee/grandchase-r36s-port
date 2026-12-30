#!/usr/bin/env python3
"""Dano real dos ESPECIAIS que chars_export/skillatk_export deixaram sem hits: segue os objetos criados pelo golpe.
Player:AddDamage(DT_x) -> Damage[DT_x].AUTO_DAMAGE / MESH_CREATEDAMAGE (minas, bobinas, torretas, meteoros...) -> DT com DAMAGETO_MONSTER.
Uso: python tools/special_dmg_export.py [--all] [--char N] [--merge DIR]
  padrao: Arme, Ley e Mari (2, 9, 12); --all = todos os personagens.
  Saida: converted/_new/chars/<id>/special.txt (so as linhas novas) e converted/_new/special_report.txt. Nao toca em converted/chars.
  --merge DIR: aplica os special.txt ja gerados nos DIR/<id>/char.txt (ex.: build/game/chars). Idempotente. Rodar por ultimo.
Le SO dados do usuario (extracted/Char_Script, playertemplate, converted/skills). Semantica dos campos: docs/formas_fx.md."""
import os, re, sys, argparse, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import chars_export as X, combat_export as CB

ROOT = X.ROOT; NEW = os.path.join(ROOT, "converted", "_new", "chars"); PX = CB.PX; VK = CB.VK
SPM = "# --- especiais (tools/special_dmg_export.py): dano dos objetos criados pelo golpe; real_f0/real_f1 = frames originais ---"
MAXHIT = 24
f3 = CB.f3

# ------------------------------------------------------------------ tabelas Damage com filhos
def strip(t):
    t = re.sub(r"--\[\[.*?\]\]", "", t, flags=re.S); return X.nocomment(t)
def block(t, i):
    """texto entre a chave aberta em t[i] e a correspondente."""
    d = 0
    for k in range(i, len(t)):
        if t[k] == "{": d += 1
        elif t[k] == "}":
            d -= 1
            if d == 0: return t[i + 1:k]
    return t[i + 1:]
def rows(b): return [[c.strip() for c in r.split(",") if c.strip()] for r in re.findall(r"\{([^{}]*)\}", b)]
def tnum(s, d=0.0):
    try: return float(s)
    except (TypeError, ValueError): return d

LISTS = ("AUTO_DAMAGE", "MESH_CREATEDAMAGE", "TRIGGER", "AUTO_DAMAGE_MAX_COUNT")
SCAL = ("GRAVITY", "LIFE_CHANGE", "NO_CHECK_CONTACT_DAMAGE", "CRASH_START", "SPEED_SCALE", "MAGIC_TIME", "HASTE", "DAMAGETO_PLAYER")
RAW = {}; TBL = {}; MAGIC = {}
def load():
    for f in sorted(os.listdir(X.CS)):
        if not f.lower().endswith((".stg", ".lua")): continue
        t = strip(X.rd(os.path.join(X.CS, f)))
        for m in re.finditer(r"^[ \t]*(?:Damage\[(DT_\w+)\]|(\w+))\s*=\s*\{", t, re.M):
            b = block(t, m.end() - 1); d = {}
            if m.group(2):
                if "SPEED_" in b and m.group(2) not in TBL: TBL[m.group(2)] = {k: float(v) for k, v in re.findall(r"\b(SPEED_[XY])\s*=\s*(-?[\d.]+)", b)}
                continue
            for k in LISTS:
                q = re.search(r"\b%s\s*=\s*\{" % k, b)
                if q: d[k] = rows(block(b, q.end() - 1))
            for k in SCAL:
                q = re.search(r"\b%s\s*=\s*(-?[\d.]+)" % k, b)
                if q: d[k] = float(q.group(1))
            for k in ("ENABLE_DAMAGE", "PARENT", "MAGIC_EFF", "MAGIC_EFF_TO_MONSTER"):
                q = re.search(r"\b%s\s*=\s*\{?\s*\{?\s*(\w+)" % k, b)
                if q: d[k] = q.group(1)
            q = re.search(r"\bDAMAGE_FLAG\s*=\s*([\w\s+]+)", b)
            if q: d["FLAG"] = q.group(1)
            if "GUIDEDMISSILE" in b: d["GUIDED"] = True
            RAW.setdefault(m.group(1), d)
def tab(n, depth=0):
    d = dict(RAW.get(n, {})); p = d.get("PARENT")
    for k, v in CB.tables().get(n, {}).items(): d.setdefault(k, v)      # ja com heranca: antes do pai, senao o pai venceria
    if p and p in RAW and depth < 6:
        for k, v in tab(p, depth + 1).items(): d.setdefault(k, v)
    return d
def own_dmg(n, g):
    if "DA_CURE" in g.get("FLAG", "") or g.get("ENABLE_DAMAGE") == "FALSE": return 0.0
    return abs(g.get("DAMAGETO_MONSTER", 0.0)) or X.damages().get(n, 0) or 0.0

# Elos feitos pelo executavel (o script so cria o objeto "pai", sem AUTO_DAMAGE). O DANO do filho e REAL (tabela Damage/*DamagesTemplate);
# [EST] = o elo (pelo nome/comentario do DamageEnum e nome da skill), o atraso, a quantidade e a posicao.  pai -> [(filho, atraso, qtd, intervalo, caixa(x,y,w,h)|None)]
LINK = {
 "DT_ARME_SKILL_ICETRAP_LV1_ICE": [("DT_ARME_SKILL_ICETRAP_LV1_BOOM", 35, 1, 0, None)],
 "DT_ARME_SKILL_ICECIRCULAR_LV2_FREEZING": [("DT_ARME_SKILL_ICECIRCULAR_LV2_BOOM", 50, 1, 0, None)],
 "DT_FLASK": [("DT_GAS", 20, 1, 0, (-0.5, 0.0, 1.0, 0.4))],                                   # skill 1131 = Gas Toxico; frasco cai de y=0.5 a 0.02/tick
 "DT_ARME4_SPECIAL2_BLACK_READY": [("DT_ARME4_SPECIAL2_BLACK", 24, 1, 0, (-1.0, 0.0, 2.0, 1.0))],   # tremor de tela no frame 40
 "DT_ARME4_SPECIAL3_METEO_READY": [("DT_ARME4_SPECIAL3_BLACK", 100, 1, 0, (-1.0, 0.0, 2.0, 0.6)), ("DT_ARME4_SPECIAL3_BLACK_BOOM1", 100, 1, 0, (-1.0, 0.0, 2.0, 0.6))],  # cai de y=5 a 0.05/tick
 "DT_METAL_SHOT_LV1": [("DT_METAL_SHOT_LV1_ARROW", 0, 5, 10, None)],
 "DT_METAL_SHOT_LV2": [("DT_METAL_SHOT_LV2_ARROW", 0, 5, 10, None)],
 "DT_METAL_SHOT_LV3": [("DT_METAL_SHOT_LV3_ARROW", 0, 5, 10, None)],
}
REHIT = {"DT_GAS": 1}   # [EST] sem flag de acerto unico e 0.467 por acerto: fere a cada tick (275 ticks)
ALIAS = {"DT_ARME_SKILL_W3_GORGOSFLAME_LV2": ("DT_PHYSIC_MID_SKILL_ARME1_W3_GORGOSFLAME_LV1_1", "sem valor do Nv2 em nenhum arquivo; usa o do Nv1")}
EXE_SUP = {"DT_ARME3_FIRE_SHIELD": ("buff", "EGC_EFFECT_FIRE_SHIELD dano_recebido_dungeon=0.3"), "DT_LAS3_SPECIAL1": ("buff", "invisibilidade(DamageEnum)")}

# ------------------------------------------------------------------ simulacao de um objeto de dano
def sim(n, t0, x0, y0, out, trail, sgn=1, depth=0, notes=None):
    """n nasce no frame t0 em (x0,y0) (unidades de mundo, relativas aos pes). Acrescenta eventos de dano em out."""
    g = tab(n)
    if not g or depth > 6 or len(out) >= 1000: 
        if not g and notes is not None: notes.add("sem tabela " + n)
        return
    for ch, dl, q, it, bx in LINK.get(n, []):
        px = x0 + sgn * g.get("START_LOCATE_X", 0.0)
        for i in range(q):
            n0 = len(out); sim(ch, t0 + dl + i * it, px, g.get("START_LOCATE_Y", 0.0) if "METAL" in n else 0.0, out, trail + [n], sgn, depth + 1, notes)
            for e in out[n0:]:
                e["est"] = "elo do executavel"
                if bx: e.update(x=bx[0], xe=bx[0], y=bx[1], ye=bx[1], w=bx[2], h=bx[3])
    x = x0 + sgn * g.get("START_LOCATE_X", 0.0); y = y0 + g.get("START_LOCATE_Y", 0.0)
    lc = abs(g.get("LIFE_CHANGE", -1.0)) or 1.0; life = g.get("START_LIFE", 1.0); T = max(1, int(life / lc))
    kids = [r for r in g.get("AUTO_DAMAGE", []) if r and r[0].startswith("DT_")]
    typ = lambda r: r[5] if len(r) > 5 else "TIME_AUTO_DAMAGE"
    ktime = [r for r in kids if re.search(r"(?<![A-Z_])TIME_AUTO", typ(r))]; kground = [r for r in kids if "GROUND_CRASH" in typ(r)]
    kcrash = [r for r in kids if re.search(r"(?<![A-Z_])(EFFECT_)?(CRASH|TARGET)_AUTO", typ(r))]
    trig = [r for r in g.get("TRIGGER", []) if len(r) >= 4 and r[0] == "TRIGGER_TIME"]
    # trajetoria: posicao por tick; chao = y 0
    vx, vy, gr = g.get("SPEED_X", 0.0), g.get("SPEED_Y", 0.0), g.get("GRAVITY", 0.0); ss = g.get("SPEED_SCALE", 1.0) or 1.0
    P = [(x, y)]; land = None; cx, cy = x, y; cs = g.get("CRASH_START", life)
    for k in range(1, T + 1):
        rem = life - k * lc
        for r in trig:
            if tnum(r[1]) >= rem > tnum(r[1]) - lc:
                q = TBL.get(r[3].strip('"'), {}); vx = q.get("SPEED_X", vx); vy = q.get("SPEED_Y", vy)
        cx += sgn * vx; cy += vy; vy -= gr; vx *= ss; vy *= ss
        if kground and cy <= 0 and rem <= cs: cy = 0.0; land = k; P.append((cx, cy)); break
        P.append((cx, cy))
    at = lambda k: P[max(0, min(k, len(P) - 1))]
    tr = trail + [n]; end = land if land is not None else T
    v = own_dmg(n, g); hpf = int(g.get("HIT_PER_FRAME", 0)) or REHIT.get(n, 0)
    ncc = g.get("NO_CHECK_CONTACT_DAMAGE"); c0 = max(0, int((life - ncc) / lc)) if ncc else 0
    if c0 >= end: c0 = 0
    # a explosao por contato mata o objeto: ele acerta uma vez
    killed = any(len(r) > 7 and r[7] == "TRUE" for r in kcrash); ticks = [c0] + ([k for k in range(c0 + hpf, end, hpf)] if hpf and not killed else [])
    w = g.get("START_SCALE_X", 0.0); h = w * g.get("SCALE_Y_PER_X", 1.0)
    if v > 0:
        for i, k in enumerate(ticks):
            k1 = (ticks[i + 1] - 1) if i + 1 < len(ticks) else end - 1 if not hpf else min(end - 1, k + hpf - 1)
            out.append(dict(t=t0 + k, t1=t0 + max(k, k1), dt=n, x=at(k)[0], y=at(k)[1], xe=at(k1)[0], ye=at(k1)[1], w=w, h=h, v=v, g=g, trail=tr, sgn=sgn))
    mx = g.get("AUTO_DAMAGE_MAX_COUNT"); mx = int(tnum(mx[0][0], 99)) if mx and mx[0] else 99
    def spawn(r, k, own):
        px, py = at(k); sim(r[0], t0 + k, px + sgn * tnum(r[1] if len(r) > 1 else 0), py + tnum(r[2] if len(r) > 2 else 0), out, tr, sgn, depth + 1, notes)
    done = set()
    for r in kground:
        k = land if land is not None else end
        if land is None and r in kcrash: continue
        spawn(r, k, False); done.add(id(r))
    for r in kcrash:                                  # nasce quando o objeto toca o monstro: assume contato assim que a checagem abre [EST]
        if id(r) in done: continue
        for k in (ticks if not (len(r) > 7 and r[7] == "TRUE") else ticks[:1])[:mx]: spawn(r, k, False)
        done.add(id(r))
    for r in ktime:                                   # 4o campo = vida restante em que nasce
        if id(r) in done: continue
        k = max(0, int((life - tnum(r[3] if len(r) > 3 else 0)) / lc))
        if k <= end: spawn(r, k, False)
    for r in g.get("MESH_CREATEDAMAGE", []):
        if r and r[0].startswith("DT_"): spawn(r, min(end, int(tnum(r[3] if len(r) > 3 else 0))), False)

# ------------------------------------------------------------------ corpo do golpe -> chamadas de dano
CALL = re.compile(r"(Player|Target):(AddDamage\w*|StartAttack\w*|OnReverseGravityPlayerDamageIndex|OnEarthQuakePlayerDamageIndex|FLIP|Heal_To_Player|SetShield|StartBuffEffect|SetMagicEffect|Summon\w*)"
                  r"\s*\(\s*([^,()]*?)\s*((?:,[^()]*)?)\)")
def tokens(call): return re.compile(r"\bif\b(?P<i>.*?)\bthen\b|\belseif\b(?P<ei>.*?)\bthen\b|(?P<el>\belse\b)|(?P<loop>\b(?:for|while)\b.*?\bdo\b|\bfunction\b)|(?P<en>\bend\b)|(?P<call>" + call.pattern + ")", re.S)
CTX = {"skills": set(), "nf": 60}
def cond(c):
    """-> (frames ou None, verdade das outras partes): jogador virado para a direita, modo monstro, so a skill em questao, sem buffs."""
    fr = [int(v) for v in re.findall(r"iFrame\s*(?:==|>=)\s*(\d+)", c)] or [int(v) + 1 for v in re.findall(r"iFrame\s*>\s*(\d+)", c)]
    if "IsEndOfFrame" in c: fr = fr or [max(0, CTX["nf"] - 1)]; c = re.sub(r"IsEndOfFrame\([^()]*\)", " True ", c)
    c = re.sub(r"iFrame\s*(==|>=|<=|~=|<|>)\s*\d+", " True ", c)
    c = re.sub(r"\w+:(?:CheckSkill|IsLearnedSkill\w*)\(\s*(\w+)[^()]*\)", lambda m: " %s " % (m.group(1) in CTX["skills"]), c)
    c = re.sub(r"\w+:(?:GetIsRight|IsLocalPlayer|IsMonsterGameMode|IsLiveCharacter|IsSameTeam)\([^()]*\)", " True ", c)
    for _ in range(3): c = re.sub(r"[\w.:]+\([^()]*\)", " False ", c) if re.search(r"[\w.:]+\([^()]*\)", re.sub(r"\b(and|or|not)\s*\(", "", c)) else c
    c = re.sub(r"\btrue\b|\bTRUE\b", "True", c); c = re.sub(r"\bfalse\b|\bFALSE\b|\bnil\b", "False", c).replace("~=", "!=")
    c = re.sub(r"\b(?!and\b|or\b|not\b|True\b|False\b)[A-Za-z_][\w.]*", " 0 ", c)
    try: return (fr or None), bool(eval(" ".join(c.split()), {"__builtins__": {}}))
    except Exception: return (fr or None), bool(fr)

def walk(b, call=CALL):
    """percorre if/elseif/else/end avaliando as condicoes. -> [(frame, arg, fn, resto, quem)]"""
    st = []; out = []                                 # pilha: [frames|None, ativo, algum_ramo_ja_tomado, cadeia_de_frames]
    for m in tokens(call).finditer(b):
        if m.group("i") is not None:
            f, t = cond(m.group("i")); st.append([f, t, t and not f, bool(f)])
        elif m.group("ei") is not None:
            if not st: continue
            f, t = cond(m.group("ei")); q = st[-1]; a = t and not q[2]; st[-1] = [f, a, q[2] or (a and not f), q[3] or bool(f)]
        elif m.group("el"):
            if st: q = st[-1]; st[-1] = [None, not q[2] and not q[3], True, q[3]]
        elif m.group("loop"): st.append([None, True, True, False])
        elif m.group("en"):
            if st: st.pop()
        elif all(q[1] for q in st):
            fs = [f for q in st if q[0] for f in q[0]] or [0]
            who, fn, a, args = call.match(m.group("call")).groups()
            inner = next((q[0] for q in reversed(st) if q[0]), [0])
            for f in inner: out.append((f, a, fn, args, who))
    return sorted(out, key=lambda q: q[0])
_ENUM = {}
def dt_of(a, loc):
    a = loc.get(a, a)
    if a.startswith("DT_"): return a.split()[0].split("+")[0]
    m = re.match(r"(\d+)(\s*\+\s*\w+)?$", a)
    if m:
        if not _ENUM:
            for k, v in re.findall(r"^\s*(DT_\w+)\s*=\s*(\d+)", strip(X.rd(os.path.join(X.CS, "DamageEnum.stg"))), re.M): _ENUM.setdefault(int(v), k)
        return _ENUM.get(int(m.group(1)))
    return None

def flatten(mn, F, depth=0):
    b = F[mn][1]
    b = re.sub(r"\n[ \t]*Damage\[(DT_\w+)\]\s*=\s*\{.*?\n\}", "\n", b, flags=re.S)
    b = re.sub(r"^\s*\(iPlayer,\s*iFrame\s*\)", "", b)
    for m in re.findall(r"Player_Action\[\s*(MID_\w+)\s*\]\s*\(", b):
        if m in F and m != mn and depth < 3: b += "\n" + flatten(m, F, depth + 1)
    return b

def analyse(mn, F, nf, sids=()):
    b = flatten(mn, F); loc = dict(re.findall(r"local\s+(\w+)\s*=\s*(DT_\w+)", b))
    b = re.sub(r"Player:SetIsRight\(\s*not\s+Player:GetIsRight\(\s*\)\s*\)", "Player:FLIP(x)", b); r = None
    for sk in ([set(sids[:1]), set(sids)] if len(sids) > 1 else [set(sids)]):      # 1o so a propria skill; se nada sair, com os pre-requisitos aprendidos
        CTX["skills"] = sk; CTX["nf"] = nf; r = _analyse(walk(b), loc)
        if r[0] or r[1]: break
    return r

def _analyse(calls, loc):
    ev = []; sup = []; notes = set(); sgn = 1; dts = []
    for fr, a, fn, args, who in calls:
        ar = [q.strip() for q in args.split(",")[1:]]
        if fn == "FLIP": sgn = -sgn; continue
        if fn == "Heal_To_Player": sup.append((fr, "heal", a + ("" if not ar else ":" + ar[0]))); continue
        if fn == "SetShield": sup.append((fr, "shield", ",".join([a] + ar))); continue
        if fn in ("StartBuffEffect", "SetMagicEffect"): sup.append((fr, "buff", ",".join([a] + ar))); continue
        if fn.startswith("Summon"): notes.add("chama %s(%s)" % (fn, a)); continue
        if fn.startswith("On"):                       # atinge todos ate <raio> dos dois lados e <altura> acima
            d = dt_of(ar[0], loc) if ar else None; v = X.damages().get(d, 0) if d else 0
            if v: r = tnum(a, 0.7); ev.append(dict(t=fr, t1=fr, dt=d, x=-r, y=0.0, xe=-r, ye=0.0, w=2 * r, h=tnum(ar[3] if len(ar) > 3 else 2, 2.0), v=v, g={}, trail=[d], sgn=1, area=True)); dts.append(d)
            continue
        d = dt_of(a, loc)
        if not d: notes.add("%s(%s) nao resolvido" % (fn, a)); continue
        dts.append(d)
        if fn.startswith("StartAttack"):
            v = X.damages().get(d, 0)
            if v: ev.append(dict(t=fr, t1=fr, dt=d, x=0, y=0, xe=0, ye=0, w=0.35, h=0.45, v=v, g={}, trail=[d], sgn=1, est="caixa"))
            continue
        if d in EXE_SUP: sup.append((fr,) + EXE_SUP[d]); continue
        if d in ALIAS: ev.append(dict(t=fr + 30, t1=fr + 60, dt=ALIAS[d][0], x=-0.7, y=0.0, xe=-0.7, ye=0.0, w=1.4, h=2.0, v=X.damages().get(ALIAS[d][0], 0), g={}, trail=[d], sgn=1, area=True, est=ALIAS[d][1])); continue
        n0 = len(ev); x0 = y0 = 0.0
        if fn == "AddDamageWithLocate": x0, y0 = tnum(ar[0] if ar else 0), tnum(ar[1] if len(ar) > 1 else 0)
        sim(d, fr, x0, y0, ev, [], sgn, 0, notes)
        g = tab(d)
        if len(ev) == n0:
            if g.get("MAGIC_EFF"): sup.append((fr, "buff", "%s,%s" % (g["MAGIC_EFF"], f3(g.get("MAGIC_TIME", 0)))))
            elif "DA_CURE" in g.get("FLAG", ""): sup.append((fr, "heal", "%s:%s" % (d, f3(abs(g.get("DAMAGETO_PLAYER", 0))))))
            if g.get("MAGIC_EFF_TO_MONSTER"): sup.append((fr, "debuff", g["MAGIC_EFF_TO_MONSTER"]))
    ev.sort(key=lambda e: e["t"])
    return ev, sup, notes, dts

def box(e):
    """caixa em px; objeto em movimento = area varrida durante a janela."""
    w, h = e["w"] * PX, e["h"] * PX; est = []
    if w < 1: w, h = 64.0, 64.0; est.append("tamanho")
    if e.get("est"): est.append(e["est"])
    xs = sorted((e["x"] * PX, e["xe"] * PX)); ys = sorted((e["y"] * PX, e["ye"] * PX)); x, y = xs[0], ys[0]
    if e["sgn"] < 0: x -= w
    w += xs[1] - xs[0]; h += ys[1] - ys[0]
    if e["g"].get("GUIDED"): x, w, y, h = -320.0, 960.0, 0.0, 400.0; est.append("teleguiado")
    if w > 2560: x += (w - 2560) / 2; w = 2560.0   # corta mantendo o centro
    if y + h < 8: y = 0.0
    return x, y, w, h, est

def lines_for(name, ev, nf):
    """linhas hit; se passar do fim da animacao, os frames sao comprimidos para caber nela (real_f0/real_f1 guardam os originais)."""
    ev = [e for e in ev if e["v"] > 0]
    tot = len(ev)
    if tot > MAXHIT:                                  # agrupa preservando o dano total
        s = tot / float(MAXHIT); g2 = []
        for i in range(MAXHIT):
            q = ev[int(i * s):int((i + 1) * s)]
            e = dict(q[0]); e["v"] = sum(z["v"] for z in q); e["n"] = len(q); g2.append(e)
        ev = g2
    if not ev: return [], [], 0
    f0 = ev[0]["t"]; last = max(e["t"] for e in ev); lim = max(2, nf - 3); squeeze = last > lim
    base = min(f0, max(1, int(lim * 0.5))); sp = max(1, last - f0)
    L = []; hits = []
    for i, e in enumerate(ev):
        a, b = e["t"], e["t1"]
        if squeeze: a2 = base + int((e["t"] - f0) * (lim - base) / sp); b2 = min(nf - 1, a2 + 2)
        else: a2, b2 = a, min(nf - 1, max(a, b))
        g = e["g"]; x, y, w, h, est = box(e)
        atype = (g.get("ATTACK_TYPE_TO_MONSTER") or "").replace("ATTACKTYPE_", ""); adir = (g.get("ATTACK_DIR_TO_MONSTER") or "").replace("ATTACKDIR_", "")
        if "PUSH_X_TO_MONSTER" in g or "PUSH_Y_TO_MONSTER" in g: kx, ky = g.get("PUSH_X_TO_MONSTER", 0.0), g.get("PUSH_Y_TO_MONSTER", 0.0)
        else: kx, ky = abs(g.get("DAMAGE_XSPEED", 0.0)), g.get("DAMAGE_YSPEED", 0.0)
        rc = CB.react_of(None, atype or None, adir or None, ky, g.get("DAMAGE_MOTION")); ex = []
        if e.get("area"): kx = ky = 0.0; rc = "launch"; ex.append("react=EST")
        if g.get("EARTH_QUAKE"): ex.append("shake=%d" % g["EARTH_QUAKE"])
        if g.get("IS_TOTAL_RANGE"): ex.append("range=total")
        if g.get("MAGIC_EFF_TO_MONSTER"): ex.append("effect=" + g["MAGIC_EFF_TO_MONSTER"])
        if e.get("n", 1) > 1: ex.append("grouped=%d" % e["n"])
        ex.append("real_f0=%d real_f1=%d" % (a, b))
        L.append("hit %s %d %d %d %d %d %d %s %d %d %s %d n=%d box=%s type=%s dir=%s par=- dt=%s %s   # via %s%s"
                 % (name, a2, b2, round(x), round(y), round(w), round(h), f3(round(e["v"], 4)), round(kx * VK), round(ky * VK), rc, int(g.get("SLOW_COUNT", 0)), i + 1,
                    "dt" if e["x"] == e["xe"] and e["y"] == e["ye"] else "dtsweep", atype or "-", adir or "-", e["dt"], " ".join(ex), ">".join(e["trail"][-4:]), " [EST: %s]" % "+".join(est) if est else ""))
        hits.append(a2)
    return L, hits, tot

def summary(ev):
    c = collections.OrderedDict()
    for e in ev: c.setdefault((e["dt"], round(e["v"], 4)), 0); c[(e["dt"], round(e["v"], 4))] += 1
    return c

def tag(ev): return "[EST: %s] dano da tabela" % "; ".join(sorted({e["est"] for e in ev if e.get("est")})) if any(e.get("est") for e in ev) else "REAL"

def params(ev):
    boxes = [box(e) for e in ev]; reach = max(60, min(500, round(max(x + w for x, y, w, h, _ in boxes))))
    ky = max((e["g"].get("PUSH_Y_TO_MONSTER", 0.0) for e in ev), default=0.0); kx = max((abs(e["g"].get("PUSH_X_TO_MONSTER", 0.0)) for e in ev), default=0.0)
    down = any(e["g"].get("ATTACK_TYPE_TO_MONSTER") == "ATTACKTYPE_DOWN" for e in ev)
    return reach, kx, round(ky * X.LAUNCH_K) if ky > 0 else (300 if down else 0), down

def run(chars):
    load(); n2i = X.load_enum(); i2n = collections.defaultdict(list); X.idx_init()
    for n, i in n2i.items(): i2n[i].append(n)
    ids_ = {}; pre = {}; PRE = {}
    for l in open(os.path.join(ROOT, "converted", "skills", "skills.txt"), encoding="utf-8"):
        m = re.match(r"skill (\d+) .*? pre=(\S+) .* sid=(\w+)", l)
        if m: ids_[m.group(1)] = m.group(3); pre[m.group(3)] = [x for x in m.group(2).split(",") if x != "-"]
    for k, v in pre.items(): PRE[k] = [ids_[x] for x in v if x in ids_]
    rep = []; tot = collections.Counter()
    for c in chars:
        F = X.script_funcs(c)[0]
        for j in range(4):
            key = str(c) if j == 0 else "%d_%d" % (c, j); cp = os.path.join(ROOT, "converted", "chars", key, "char.txt")
            if not os.path.exists(cp): continue
            src = open(cp, encoding="utf-8").read().split("\n"); T = X.load_template(c, j)
            if not T: continue
            ids = CB.motion_ids(T, n2i, c, j); have = {l.split()[1] for l in src if l.startswith("atk ")}; out = []; done = {}
            def info(mid):
                fi = CB.frm_info(mid); return fi[0] if fi else 60
            for s in ("sp1", "sp2", "sp3", "sp4"):
                if s in have or not any(l.startswith("anim %s " % s) for l in src): continue
                mn = next((n for n in i2n.get(ids.get(s, -1), []) if n in F), None)
                if not mn: rep.append("%s %s: [EST] sem Player_Action" % (key, s)); tot["est"] += 1; continue
                nf = info(ids[s]); ev, sup, notes, dts = analyse(mn, F, nf); L, hits, n = lines_for(s, ev, nf); mp = int(s[2])
                if L:
                    reach, kx, lau, down = params(ev); av = sum(e["v"] for e in ev) / len(ev); c_ = summary(ev)
                    out.append("atk %s anim=%s hits=%s chain=99 next=- dmg=%g knock=%g reach=%g lunge=0 launch=%g down=%d air=0 special=1 mp=%d   # %s; %s"
                               % (s, s, ",".join(map(str, hits[:5])), round(av, 4), kx, reach, lau, down, mp, mn, " ".join("%dx%g(%s)" % (k, v, d) for (d, v), k in list(c_.items())[:6])))
                    out += ["input %s %s" % (s, s)] + L; tot["real" if tag(ev) == "REAL" else "elo_est"] += 1
                    rep.append("%s %s %s: %s total=%g em %d acertos: %s%s" % (key, s, mn, tag(ev), round(sum(e["v"] for e in ev), 2), n, "; ".join("%d x %g %s" % (k, v, d) for (d, v), k in c_.items()), (" | " + ", ".join(sorted(notes))) if notes else ""))
                elif sup:
                    out.append("atk %s anim=%s hits=999 chain=99 next=- dmg=0 knock=0 reach=60 lunge=0 launch=0 down=0 air=0 special=1 mp=%d   # %s: suporte, sem ataque nos scripts (hits=999 = nunca acerta)" % (s, s, mp, mn))
                    out.append("input %s %s" % (s, s)); out += ["support %s %d %s %s" % (s, fr, k, a) for fr, k, a in sup]; tot["suporte"] += 1
                    rep.append("%s %s %s: REAL suporte (sem dano): %s" % (key, s, mn, "; ".join("f%d %s %s" % q for q in sup)))
                else:
                    rep.append("%s %s %s: [EST] dano nao encontrado; DTs=%s %s" % (key, s, mn, ",".join(dts) or "-", ", ".join(sorted(notes)))); tot["est"] += 1
                    out.append("# [EST] %s %s: dano nao existe nos scripts (DTs: %s); fica o valor padrao da engine" % (s, mn, ",".join(dts) or "-")); continue
                R = CB.parse_body(F[mn][1], X.damages(), nf)
                out += [l for l in CB.body_lines(s, R, nf, 0) if l != "COMBO_PLACEHOLDER"]
                out.append("mpcost %s %d cooldown=-   # [EST] barras = N do especial" % (s, mp))
            for l in src:
                m = re.match(r"skillatk (\d+) slot=(sp\d) anim=(\S+) hits=- dmg=0 ", l)
                if not m: continue
                mn = re.search(r" mid=(MID_\w+)", l).group(1); seq = int(re.search(r" seq=(\d+)", l).group(1)); nm = "sk%s_%s" % (m.group(1), m.group(2)) + ("" if seq == 1 else ".%d" % seq)
                if mn not in F: rep.append("%s %s %s: [EST] sem Player_Action" % (key, nm, mn)); tot["sk_est"] += 1; continue
                sid = re.search(r" sid=(\w+)", l).group(1); q = [sid]; k = 0
                while k < len(q):                     # pre-requisitos da arvore (mesmo ramo)
                    q += [x for x in PRE.get(q[k], []) if x not in q]; k += 1
                nf = info(n2i[mn]); ev, sup, notes, dts = analyse(mn, F, nf, q); L, hits, n = lines_for(nm, ev, nf); l2 = l.split("   # ")[0]
                if L:
                    reach, kx, lau, down = params(ev); av = sum(e["v"] for e in ev) / len(ev); c_ = summary(ev)
                    for k, v in (("hits", ",".join(map(str, hits[:5]))), ("dmg", "%g" % round(av, 4)), ("knock", "%g" % kx), ("reach", reach), ("launch", lau), ("down", int(down))): l2 = re.sub(r" %s=\S+" % k, " %s=%s" % (k, v), l2, count=1)
                    out.append(l2 + "   # dano dos objetos criados: " + " ".join("%dx%g(%s)" % (k, v, d) for (d, v), k in list(c_.items())[:6])); out += L; tot["sk_real" if tag(ev) == "REAL" else "sk_elo_est"] += 1
                    rep.append("%s %s %s: %s total=%g em %d acertos: %s" % (key, nm, mn, tag(ev), round(sum(e["v"] for e in ev), 2), n, "; ".join("%d x %g %s" % (k, v, d) for (d, v), k in c_.items())))
                else:
                    out.append(l2.replace(" hits=- ", " hits=999 ") + "   # %s (hits=999 = nunca acerta)" % ("suporte, sem ataque nos scripts" if sup else "[EST] nenhum dano encontrado nos scripts")); out += ["support %s %d %s %s" % (nm, fr, k, a) for fr, k, a in sup]
                    tot["sk_suporte" if sup else "sk_est"] += 1
                    rep.append("%s %s %s: %s" % (key, nm, mn, "REAL suporte: " + "; ".join("f%d %s %s" % q for q in sup) if sup else "[EST] dano nao encontrado; DTs=%s %s" % (",".join(dts) or "-", ", ".join(sorted(notes)))))
            if out:
                d = os.path.join(NEW, key); os.makedirs(d, exist_ok=True)
                open(os.path.join(d, "special.txt"), "w", encoding="utf-8", newline="\n").write("\n".join([SPM] + out) + "\n")
    open(os.path.join(os.path.dirname(NEW), "special_report.txt"), "w", encoding="utf-8", newline="\n").write("\n".join(rep) + "\n")
    print("\n".join(rep)); print(dict(tot))

def merge(dst):
    for k in sorted(os.listdir(NEW)):
        sp = os.path.join(NEW, k, "special.txt"); cp = os.path.join(dst, k, "char.txt")
        if not os.path.exists(sp) or not os.path.exists(cp): continue
        L = open(sp, encoding="utf-8").read().rstrip("\n").split("\n"); O = open(cp, encoding="utf-8").read().rstrip("\n").split("\n")
        if SPM in O: O = O[:O.index(SPM)]
        rep = {tuple(re.match(r"skillatk (\d+) slot=(\w+) .*? seq=(\d+)", l).groups()): l for l in L if l.startswith("skillatk ")}; names = {l.split()[1] for l in L if l.startswith(("hit ", "atk "))}
        sps = {l.split()[1] for l in L if l.startswith("atk ")}; R = []
        for l in O:
            m = re.match(r"skillatk (\d+) slot=(\w+) .*? seq=(\d+)", l)
            if m and m.groups() in rep: R.append(rep[m.groups()]); continue      # troca no lugar
            p = l.split()
            if len(p) > 1 and ((p[0] == "hit" and p[1] in names) or (p[0] in ("atk", "input", "invul", "armor", "move", "freeze", "mpcost") and p[1] in sps)): continue
            if any(l.startswith("# atk %s: dano nao esta" % s) for s in sps): continue
            R.append(l)
        open(cp, "w", encoding="utf-8", newline="\n").write("\n".join(R + [l for l in L if not l.startswith("skillatk ")]) + "\n"); print("mesclado", cp)

if __name__ == "__main__":
    ap = argparse.ArgumentParser(); ap.add_argument("--all", action="store_true"); ap.add_argument("--char", type=int, action="append"); ap.add_argument("--merge"); a = ap.parse_args()
    if a.merge: merge(a.merge)
    else: run(range(20) if a.all else a.char or [2, 9, 12])

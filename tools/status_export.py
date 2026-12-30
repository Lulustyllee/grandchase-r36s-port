#!/usr/bin/env python3
"""Estados especiais (veneno, queimadura, atordoar, congelar, cegar...) dos golpes, lidos dos arquivos do jogo.
Rodar depois do dmgobj_export.py / hardobj_apply.py.   python tools/status_export.py [--game]
  fx/status.txt   eff <EGC> chave=valor...        o que o efeito faz (BuffInfo.stg)
                  effp <EGC> <particula> <atraso s> <x px> <y px>
                  dt <DT> t=<s> [hero=<EGC>] [mon=<EGC>] [once=1] [type=<ATTACKTYPE>]   o que o golpe aplica (Char_Script)
  fx/statfx.txt   sequencias de particula que ainda nao estavam em fx.txt/dmgfx.txt
"""
import os, re, sys
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0, os.path.join(ROOT, "tools"))
P = os.path.join(ROOT, "tools", "dmgobj_export.py"); G = {"__name__": "seed", "__file__": P}
exec(compile(open(P, encoding="utf-8").read(), P, "exec"), G)
RAW, res, PE, SEQ, seqn, need = G["RAW"], G["res"], G["PE"], G["SEQ"], G["seqn"], G["needfx"]
id2dt = {v: k for k, v in G["N2ID"].items()}
OUTS = [os.path.join(ROOT, "converted")] + ([os.path.join(ROOT, "build", "game")] if "--game" in sys.argv else [])
need.clear()
nc = lambda s: re.sub(r"--\[\[.*?\]\]|--[^\n]*", "", s, flags=re.S)
rd = lambda *p: nc(open(os.path.join(ROOT, "extracted", *p), "rb").read().decode("cp949", "replace"))
EN = {}
for k, v in re.findall(r"\b(EGC_\w+)\s*=\s*(-?\d+)", rd("Char_Script", "BuffEnum.stg")): EN.setdefault(int(v), k)
B = rd("script", "BuffInfo.stg"); BUF = {}
for m in re.finditer(r"BuffInfo\s*\[\s*(\w+)\s*\]\s*=\s*\{", B):
    i = m.end(); n = 1
    while n and i < len(B): n += (B[i] == "{") - (B[i] == "}"); i += 1
    b = B[m.end():i - 1]; F = {}; p = 0; d = 0
    for q in re.finditer(r"[{}]|(\w+)\s*=\s*", b):
        if q[0] == "{": d += 1
        elif q[0] == "}": d -= 1
        elif d == 0:
            e = q.end()
            if b[e:].lstrip()[:1] == "{":
                e = b.index("{", e); t = e + 1; z = 1
                while z and t < len(b): z += (b[t] == "{") - (b[t] == "}"); t += 1
                F[q[1]] = b[e:t]
            else: F[q[1]] = re.split(r"[,\n}]", b[e:])[0].strip()
    BUF[m[1]] = F
f1 = lambda F, k: float(F[k]) if re.fullmatch(r"-?[\d.]+", F.get(k, "")) else None
yes = lambda F, k: F.get(k, "").upper() in ("TRUE", "1")
def row(F, k):   # primeira linha {a, b, ...} de uma tabela de niveis
    m = re.search(r"\{\s*([^{}]*)\}", F.get(k, "")[1:]) if k in F else None
    if not m: return []
    return [float(x) if re.fullmatch(r"-?[\d.]+", x.strip()) else 0.0 for x in m[1].split(",") if x.strip()]
g5 = lambda v: "%.5g" % v
out = ["# gerado por tools/status_export.py a partir de BuffInfo.stg e Char_Script"]; used = set(); dts = []
name = lambda v: EN.get(int(v)) if isinstance(v, (int, float)) and not isinstance(v, bool) and v >= 0 else None
MONKEYS = ("DamageToMonster", "AddDamageToMonster", "MonAttribute", "MONSTER_NO_TARGETING_CNT", "MONSTER_STOP_SPEED", "MONSTER_WALKSPEED", "MONSTER_RUNSPEED")
for i in sorted(RAW):
    dt = id2dt.get(i); r = res(i)
    if not dt: continue
    h, mo, ty = name(r.get("MAGIC_EFF")), name(r.get("MAGIC_EFF_TO_MONSTER")), r.get("ATTACK_TYPE_TO_MONSTER")
    if not mo and h and any(k in BUF.get(h, {}) for k in MONKEYS): mo = h   # [EST] o golpe so cita MAGIC_EFF, mas o efeito tem campos de monstro
    ty = {"STONECURSE": 2, "LIGHITNING": 3, "ICECURSE": 4, "HOLD": 5}.get(str(ty or "").replace("ATTACKTYPE_", ""), 0)
    if not (h or mo or ty): continue
    t = r.get("DUNGEON_MAGIC_TIME") or r.get("MAGIC_TIME") or 0
    dts.append("dt %s t=%s%s%s%s%s" % (dt, g5(float(t)), " hero=" + h if h else "", " mon=" + mo if mo else "", " once=1" if r.get("UNIQUE_MAGIC_EFF") else "", " type=%d" % ty if ty else ""))
    used |= {x for x in (h, mo) if x}
semdef = []
for e in sorted(used):
    F = BUF.get(e)
    if F is None: semdef.append(e); continue
    a = []
    def put(k, v):
        if v: a.append("%s=%s" % (k, g5(v)))
    put("lock", yes(F, "IS_KEY_LOCK")); put("mlock", yes(F, "IS_CHARMOTION_LOCK")); put("nosp", yes(F, "SpecialDIsable")); put("armor", yes(F, "SuperArmor") or yes(F, "HyperArmor"))
    put("blind", f1(F, "MONSTER_NO_TARGETING_CNT")); put("mstop", f1(F, "MONSTER_STOP_SPEED"))
    if any(k in F for k in ("DamageToPlayer", "AddDamageToPlayer", "DamageToMonster", "AddDamageToMonster", "DamageToPlayerMP")):
        n = int(f1(F, "DamagePerFrame") or 10); put("every", n if n in (3, 5, 10) else 10)
        for k, s in (("DamageToPlayer", "dp"), ("AddDamageToPlayer", "ap"), ("DamageToMonster", "dm"), ("AddDamageToMonster", "am"), ("DamageToPlayerMP", "dmp")): put(s, -(f1(F, k) or 0))
    v = row(F, "SpeedAttribute");
    if len(v) > 9: put("walk", v[8]); put("run", v[9])
    v = row(F, "DungeonStatAttribute") or row(F, "StatAttribute")
    if len(v) > 1: put("atk", v[0]); put("def", v[1])
    v = row(F, "MonAttribute")
    if len(v) > 1: put("matk", v[0] if v[0] != 1 else 0); put("mdef", v[1] if v[1] != 1 else 0)
    if yes(F, "IS_MP_RECOVERY_FIX"): a.append("mpfix=%s" % g5(f1(F, "MP_RECOVERY_FIX") or 0))
    if F.get("ClearOnDie", "").upper() == "FALSE": a.append("keepdie=1")
    if F.get("ClearOnNextStage", "").upper() == "FALSE": a.append("keepstage=1")
    put("delay", f1(F, "START_COOLTIME")); put("snd", f1(F, "SOUND_ID")); put("cut", f1(F, "DECREASE_BUFFTIME"))
    out.append(("eff %s " % e + " ".join(a)).rstrip())
    for m in re.finditer(r'\{\s*"([^"]+)"\s*,\s*(-?[\d.]+)\s*,\s*\w+\s*,\s*(-?[\d.]+)\s*,\s*(-?[\d.]+)', F.get("Particle", "")):
        k = seqn(m[1])
        if k: out.append("effp %s %s %s %s %s" % (e, k, g5(float(m[2])), g5(float(m[3]) * 320), g5(float(m[4]) * 320)))
for s in ("IceCurse_small", "IceCurse_medium", "IceCurse_big", "StoneCurse_small", "StoneCurse_medium"):   # visual das reacoes de gelo/pedra
    for q in ("", "_smog01", "_tick"): seqn(s + q)
# perigos de fase (gatilho "damage" dos triggers.txt): objetos que nenhum golpe cita
import glob, shutil
hz = {}
for f in glob.glob(os.path.join(ROOT, "converted", "stages", "*", "triggers.txt")):
    for l in open(f, encoding="utf-8"):
        w = l.split()
        if len(w) > 3 and w[1] == "damage" and int(float(w[3])) in id2dt: hz[int(float(w[3]))] = id2dt[int(float(w[3]))]
G["X"].idx_init(); DO = os.path.join(ROOT, "converted", "fx", "dmgobj.txt"); old = {l.split()[1] for l in open(DO, encoding="utf-8") if l.startswith("obj ")}
for n in sorted(hz.values()): G["emit"](G["N2ID"][n])
novo = [q for n, o in G["ORDERD"] if n not in old for q in o]
have = set()
for fn in ("fx.txt", "dmgfx.txt"):
    for l in open(os.path.join(ROOT, "converted", "fx", fn), encoding="utf-8", errors="replace"):
        if l.startswith("fx "): have.add(l.split()[1])
fx = [t for s in sorted(need) if s not in have for t in (PE.fx_line(e) for e in SEQ[s]) if t]
import struct
for o in OUTS:
    if novo: open(os.path.join(o, "fx", "dmgobj.txt"), "a", encoding="utf-8", newline="\n").write("\n".join(novo) + "\n")
    open(os.path.join(o, "stages", "dtid.txt"), "w", encoding="utf-8", newline="\n").write("".join("%d %s\n" % q for q in sorted(hz.items())))
    open(os.path.join(o, "fx", "status.txt"), "w", encoding="utf-8", newline="\n").write("\n".join(out + dts) + "\n")
    open(os.path.join(o, "fx", "statfx.txt"), "w", encoding="utf-8", newline="\n").write("\n".join(fx) + "\n")
tx = {m[1] for l in fx for m in [re.search(r"tex=(\S+)", l)] if m}; falta = sorted(t for t in tx if not os.path.exists(os.path.join(ROOT, "converted", "fx", t)))
for t in tx:
    for o in OUTS[1:]:
        q = os.path.join(o, "fx", t)
        if os.path.exists(os.path.join(ROOT, "converted", "fx", t)) and not os.path.exists(q): shutil.copyfile(os.path.join(ROOT, "converted", "fx", t), q)
print("perigos", len(hz), "objetos novos", sum(l.startswith("obj ") for l in novo)); print("efeitos", len(used), "sem definicao", len(semdef), semdef[:6], "| golpes", len(dts), "com reacao", sum(" type=" in d for d in dts), "| linhas fx novas", len(fx), "texturas faltando", len(falta), falta[:8])

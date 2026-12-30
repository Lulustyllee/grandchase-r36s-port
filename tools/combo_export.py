#!/usr/bin/env python3
"""[combo] Emendas do combo basico, golpes que faltavam e lado dos projeteis de arrancada, a partir dos scripts do usuario.
Uso: python combo_export.py <pasta do jogo>    (ex.: build/ag3_combo/game). Rode DEPOIS de chars/combat/dmgobj/blows_export. Idempotente.
Mexe so em: chars/<id>/char.txt (chain/next/combo dos atk1..5 e golpes novos), chars/<id>/obj.txt (golpes novos, flip=1, turn),
chars/<id>/player_atkN.bin (so os novos), blows/<id>.txt (sixth, papel atk6, flip/turn do corte), blows/<id>/*.bin,
sound/charsfx.txt e sound/cs (sons dos golpes novos), fx/combo_obj.txt nao existe: objetos novos entram em fx/blows_obj.txt e fx/blows_fx.txt.
O dano por golpe nao muda: linhas novas nao tem dmg= (a soma do combo em stats.h continua a mesma)."""
import os, re, sys, shutil
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = HERE
while not os.path.isdir(os.path.join(ROOT, "extracted")): ROOT = os.path.dirname(ROOT)
GAME = os.path.abspath(sys.argv[1]); sys.argv = sys.argv[:1]; sys.path.insert(0, os.path.join(ROOT, "tools"))
SCR = os.path.join(HERE, "_tmp"); os.makedirs(SCR, exist_ok=True)
old = os.path.join(ROOT, "extracted", "_moves_tmp")
if os.path.isdir(old):
    for f in os.listdir(old):
        if f.endswith(".pkl") and not os.path.exists(os.path.join(SCR, f)): shutil.copyfile(os.path.join(old, f), os.path.join(SCR, f))
import moves_export as M
import dmgobj_export as D
CE = M.CE; C = M.C; CB = D.CB; M.TMP = CE.SCR = SCR; CB.TMP = os.path.join(SCR, "combat_tmp.frm"); D.OUTS = [GAME]
D.PE.OUT = os.path.join(GAME, "fx")   # sem isto o particles_export grava as texturas em converted/fx
CE.idx_init(); N = CE.load_enum(); I2N = {}
for n, i in N.items(): I2N.setdefault(i, []).append(n)
DT = CE.damages()
def rep(ks, v): return {k: v for k in ks}
J4 = lambda c: ["%d" % c] + ["%d_%d" % (c, j) for j in range(1, 4)]
# quadro da emenda de cada golpe (ChangeMotion do Player_Action); (quadro, motion) = o golpe seguinte nao estava exportado
CH = {"0_2": [17, 30], "0_3": [20, 20, 20, 20], "1": [29, 27, 27, 27], "1_1": [24, 19, 19, 19], "1_2": [21, 16], "1_3": [23, 21, 21, 27],
      "2": [13, 21, 19], "2_1": [29, 29], "2_3": [(26, 616)], "3_1": [11, 14, 13], "3_2": [21, 21, (30, 394)], "3_3": [16, 18, 26],
      "4_1": [16, 19, 13, 23, (32, 466)], "5_2": [16, 14, 18, 24, (28, 1158)], "6": [12, 13], "6_1": [(19, 1191), (25, 1192), (20, 1193)],
      "7_2": [17, 35, 20, 18], "7_3": [20, 22, 22, 18], "8_1": [10, 17, 25], "8_2": [17, 17, 17, 16], "8_3": [17, 24, 21], "9_2": [15, (27, 2784)], "9_3": [10, 10, 26], "18": [28, 31]}
CH.update(rep(J4(10), [20, 25, 24, 20])); CH.update(rep(J4(11), [23, 21])); CH.update(rep(J4(12), [40, 36]))
CH.update(rep(["15", "15_1"], [20, 15, 30, 20])); CH.update(rep(["17", "17_1"], [(17, 4063), (19, 4064), (22, 4065), (22, 4066)]))
# regras do StateFunc (Lupus: LupusStateFunc.lua; Mari 2a classe: Mari2StateFunc.stg)
LUP = {"atk1": (18, "atk2", " far=atk5 dist=160 end=atk4"), "atk5": (18, "atk2", " far=atk4 dist=128 end=atk4"), "atk2": (20, "atk3", ""), "atk3": (99, "-", ""), "atk4": (99, "-", "")}
SP = rep(J4(13), LUP); SP["9_1"] = {"atk1": (5, "atk2", " auto=1"), "atk2": (23, "atk3", ""), "atk3": (23, "atk4", ""), "atk4": (99, "-", ""), "atk5": (99, "-", "")}
AUTO = {("7_2", "atk4")}   # Jin3Script: a emenda do 4o golpe nao pede botao (o teste esta comentado no script)
REMAP = {"9_1": {"atk1": 2601, "atk2": 2602, "atk3": 2605, "atk4": 2608}}   # preparar, tiro 1, tiro 2, tiro 3, todos para a frente
def rd(p): return open(p, encoding="utf-8").read().rstrip("\n").split("\n")
def wr(p, L): open(p, "w", encoding="utf-8", newline="\n").write("\n".join(L).rstrip("\n") + "\n")
def body(c, mid):
    F = CE.script_funcs(c)[0]
    return next((F[n][1] for n in I2N.get(mid, []) if n in F), None)
def links(c, mid):   # (quadro, destino) de cada ChangeMotion que pede Next_Attack_Count
    b = body(c, mid) or ""; o = []; fr = None; nx = False
    for l in re.sub(r"--[^\n]*", "", b).split("\n"):
        if re.search(r"if\b.*iFrame", l):
            q = [int(x) + (op == ">") for op, x in re.findall(r"iFrame\s*(>=|==|>)\s*(\d+)", l)] + [int(x) for x in re.findall(r"(\d+)\s*<=\s*iFrame", l)]; fr = q or None; nx = False
        if "Next_Attack_Count" in l: nx = True
        m = re.search(r"ChangeMotion\(\s*(MID_\w+|\d+)", l)
        if m and nx and fr: t = m[1]; o += [(f, int(t) if t.isdigit() else N.get(t)) for f in fr]
    return o
def sounds():   # como blows_export.sounds, gravando so em GAME
    s = CE.rd(os.path.join(CE.EX, "script", "sound.stg")); ids = dict(re.findall(r'ID\s*=\s*"(\w+)"\s*,\s*FILENAME\s*=\s*"([^"]+)"', s)); K = {}; ix = {}
    for l in open(os.path.join(ROOT, "build", "kom_index.txt"), encoding="utf-8", errors="replace"):
        p = l.rstrip("\n").split(" | ")
        if len(p) == 2 and p[1].lower().endswith((".wav", ".ogg")): K.setdefault(p[1].lower(), p[0].replace("\\", "/"))
    def get(i):
        f = ids.get(str(i))
        if not f: return None
        b, _, e = f.lower().rpartition("."); f = next((x for x in (b + "@br." + e, f.lower(), b + "@kr." + e, b + "@us." + e) if x in K), None)
        if not f: return None
        out = f.replace(" ", "_"); q = os.path.join(GAME, "sound", "cs", out)
        if not os.path.exists(q):
            r = K[f].split("game_data/", 1)[-1]
            if r not in ix: ix[r] = CE.KomIdx("snd_" + re.sub(r"\W", "_", r), [r])
            d = ix[r].get(f)
            if not d: return None
            open(q, "wb").write(d); print("  som novo", out)
        return out
    return get
SND = sounds()
def snds(b):
    o = []
    for seg in re.split(r"(?=\b(?:else)?if\s*\(\s*iFrame)", re.sub(r"--[^\n]*", "", b)):
        q = re.match(r"(?:else)?if\s*\(\s*iFrame\s*==\s*(\d+)", seg)
        for s in re.findall(r"PlaySound\s*\(\s*(\d+)", seg) if q else []:
            w = SND(s)
            if w and (int(q[1]), w) not in o: o.append((int(q[1]), w))
    return o
def bins(tag, mids, dst):   # mids = {motion: arquivo}; mesmo avatar do personagem
    c, _, j = tag.partition("_"); tmp = os.path.join(SCR, "w_" + tag); shutil.rmtree(tmp, ignore_errors=True); os.makedirs(tmp); av = os.path.join(SCR, "av_" + tag); os.makedirs(av, exist_ok=True)
    got = CE.make_avatar(int(c), int(j or 0), av, False); mots = []; res = {}
    for m, fn in mids.items():
        inf = M.frm_info(m)
        if not inf: print("  sem .frm", tag, m); continue
        fp = os.path.join(tmp, "%d.frm" % m); open(fp, "wb").write(inf["path"]); nf, nb, _ = CE._trim(fp)
        if nb != CE.TARGET_NN[0]: print("  esqueleto diferente", tag, m, nb); continue
        mots.append((fp, fn)); res[m] = nf
    o0 = C.OUT; C.OUT = tmp; C.parse_frm = CE._trim
    try:
        n = len(got); parts = [(p, i / n, 1.0 / n) for i, (p, _) in enumerate(got)]; nb_ = [len({v[5] for v in C.parse_p3m(p)["V"]}) for p, _, _ in parts]
        b = max(range(n), key=lambda i: nb_[i]); C.build([parts[b]] + parts[:b] + parts[b + 1:], mots, "player")
    finally: C.parse_frm = CE._PF; C.OUT = o0
    os.makedirs(dst, exist_ok=True)
    for _, fn in mots: shutil.move(os.path.join(tmp, fn), os.path.join(dst, fn))
    shutil.rmtree(tmp, ignore_errors=True); shutil.rmtree(av, ignore_errors=True); return res
def lines(c, slot, mid, nf, wlen):   # hit/move/invul/armor do char.txt e spawn/fx do obj.txt
    b = body(c, mid)
    if not b: return [], [], []
    P = CB.parse_body(b, DT, nf); a = CB.hit_lines(slot, P, mid, nf, 100.0, wlen) + [l for l in CB.body_lines(slot, P, nf, 0) if l.split()[0] in ("invul", "armor", "move")]
    return a, D.spawns(slot, mid, None, False), snds(b)
# ---- lado do projetil: roda o golpe com o lado registrado. No executavel (FUN_005ec7d0) as flechas da Lire saem para tras em 6 movimentos
EXEBACK = {41, 653, 654, 657, 673, 1715}
D.L.execute("""RIGHT=true
local ga=Player.AddDamage
function PSIDE(m,f) CUR_F=f; SREC={} local fn=Player_Action[m] if not fn then return end pcall(fn,0,f) end""")
D.L.execute(r"""
local mt=getmetatable(Player); local old=mt.__index
mt.__index=function(t,k)
  if SIDE then
    if k=="GetIsRight" then return function() return RIGHT end end
    if k=="SetIsRight" then return function(s,v) RIGHT=(v==true or v==1) end end
    if k:find("^AddDamage") then return function(s,id) SREC[#SREC+1]={id,RIGHT} end end
  end
  return old(t,k) end""")
def side(mid, nf):   # -> ({(quadro, DT)} virados, [quadros em que o lado muda de vez])
    G = D.G; G["SIDE"] = True; G["RIGHT"] = True; G["CUR_NF"] = nf; G["CUR_SID"] = None; D.L.execute("RESETP()"); fl = set(); tn = []
    for f in range(nf):
        r0 = G["RIGHT"]; G["PSIDE"](mid, f)
        for q in G["SREC"].values():
            n = D.id2n.get(int(q[1])) if isinstance(q[1], (int, float)) else None
            if (not q[2]) != (mid in EXEBACK): fl.add((f, n))
        if G["RIGHT"] != r0: tn.append(f)
    G["SIDE"] = False; return fl, tn
def flips(L, slot, mid, nf):   # marca flip=1 / turn nas linhas do golpe
    fl, tn = side(mid, nf); o = []; k = 0
    for l in L:
        if l.startswith("turn %s " % slot): continue
        m = re.match(r"(spawn %s (\d+) (\S+) \S+ \S+)" % re.escape(slot), l)
        if m: l = m[1] + (" flip=1" if any(f == int(m[2]) for f, _ in fl) else ""); k += "flip" in l
        o.append(l)
    o += ["turn %s %d   # [combo] SetIsRight" % (slot, f) for f in tn]
    if fl or tn: print("  lado", I2N[mid][0], "projeteis para tras em", sorted(fl, key=str), "vira em", tn)
    return o
def main():
    sfx = rd(os.path.join(GAME, "sound", "charsfx.txt")); tot = 0
    for d in sorted(os.listdir(os.path.join(GAME, "chars")), key=lambda s: [int(x) if x.isdigit() else 999 for x in s.split("_")]):
        if not re.match(r"\d+(_\d+)?$", d): continue
        c, _, j = d.partition("_"); c = int(c); T = CE.load_template(c, int(j or 0)); ids = CB.motion_ids(T, N, c, int(j or 0)); wlen = T.get("wlen") or 0.7
        cp = os.path.join(GAME, "chars", d, "char.txt"); op = cp[:-8] + "obj.txt"; A = rd(cp); O = rd(op); A0, O0 = list(A), list(O)
        CB.tag = d; bp = os.path.join(GAME, "blows", d + ".txt"); B = rd(bp) if os.path.exists(bp) else None; B0 = list(B) if B else None
        cur = {k: v for k, v in ids.items() if re.match(r"atk\d$", k) and v >= 0}; R = {}; new = {}; six = None
        if d in SP: R = dict(SP[d]); new = {k: v for k, v in REMAP.get(d, {}).items() if cur.get(k) != v}; cur.update(new)
        for k, q in enumerate(CH.get(d, [])):
            s, nx = "atk%d" % (k + 1), "atk%d" % (k + 2); f, mid = q if isinstance(q, tuple) else (q, cur.get(nx)); L = links(c, cur[s])
            if (f, mid) not in L: print("  CONFERIR", d, s, "->", mid, "quadro", f, "script:", L)
            if k == 4: six = (f, mid); continue
            R[s] = (f, nx, " auto=1" if (d, s) in AUTO else "")
            if isinstance(q, tuple): new[nx] = mid; cur[nx] = mid
        if d in CH: n = len(CH[d]) + 1; R.setdefault("atk%d" % min(n, 5), (99, "-", ""))
        while A and not A[-1]: A.pop()
        while A0 and not A0[-1]: A0.pop()
        # golpes novos
        if new:
            nf = bins(d, {m: "player_%s.bin" % s for s, m in new.items()}, os.path.dirname(cp))
            for s, m in new.items():
                a, o, sn = lines(c, s, m, nf[m], wlen); A = [l for l in A if not re.match(r"(#\s*)?(anim|atk|hit|move|invul|armor|combo) %s\b" % s, l)]; O = [l for l in O if not re.match(r"(spawn|fx) %s " % s, l)]
                i = next(i for i, l in enumerate(A) if l.startswith("atk ")); A.insert(i, "anim %s player_%s.bin   # [combo] %s" % (s, s, I2N[m][0]))
                hf = sorted({int(l.split()[2]) for l in a if l.startswith("hit ")} | {int(l.split()[2]) for l in o if l.startswith("spawn ")})
                i = max(i for i, l in enumerate(A) if re.match(r"atk atk\d", l)); A.insert(i + 1, "atk %s anim=%s hits=%s chain=99 next=- reach=60 lunge=30 launch=0 down=%d air=0 special=0 mp=0   # [combo] %s; sem o campo de dano: vale o de cada linha hit/objeto" % (s, s, ",".join(map(str, hf[:5])) or "999", any(" down " in l or " launch " in l for l in a), I2N[m][0]))
                A += a; O += o; sfx = [l for l in sfx if not l.startswith("snd %s %s " % (d, s))] + ["snd %s %s %d %s" % (d, s, f, w) for f, w in sn]
                print("  golpe novo", d, s, I2N[m][0], "quadros", nf[m], "caixas", len([1 for l in a if l.startswith("hit ")]), "objetos", [l.split()[3] for l in o if l.startswith("spawn ")]); tot += 1
        # golpes sem dano no script nao podem herdar o dano padrao da engine (menos Arme 3a, cujo ATAQUE no original e a postura de invocacao, sem golpe: fica como estava)
        for s, m in cur.items():
            if d != "2_2" and not any(l.startswith("atk %s " % s) for l in A) and any(l.startswith("anim %s " % s) for l in A):
                i = max(i for i, l in enumerate(A) if l.startswith("atk ")); A.insert(i + 1, "atk %s anim=%s hits=999 chain=99 next=- reach=60 lunge=0 launch=0 down=0 air=0 special=0 mp=0   # [combo] %s: o script nao da dano direto" % (s, s, I2N[m][0])); print("  sem dano", d, s, I2N[m][0])
        # emendas
        for s, (f, nx, ex) in R.items():
            for i, l in enumerate(A):
                if l.startswith("atk %s " % s): A[i] = re.sub(r" chain=\d+ next=\S+", " chain=%d next=%s" % (f, nx), l, count=1)
            A = [l for l in A if not l.startswith("combo %s " % s)]
            if nx != "-" or ex: A.append("combo %s next_from_frame %d next=%s input=%s%s   # [combo] %s" % (s, f, nx, "-" if "auto" in ex else "atk", ex, "StateFunc" if d in SP else "ChangeMotion do script"))
        # lado do projetil na arrancada e no corte do combo
        m = ids.get("dashatk", -1)
        if m >= 0:
            inf = CB.frm_info(m)
            if inf: O = flips(O, "dashatk", m, inf[0])
        if B:
            for r in ("crit", "dbl"):
                q = next((re.match(r"role %s \S+ (\d+)\s+# (MID_\w+)" % r, l) for l in B if l.startswith("role %s " % r)), None)
                if q and q[2] in N: B = flips(B, r, N[q[2]], int(q[1]))
        if six:
            f, m = six; fn = I2N[m][0][4:].lower() + ".bin"; nf = bins(d, {m: fn}, os.path.join(GAME, "blows", d))[m]; a, o, sn = lines(c, "atk6", m, nf, wlen)
            B = [l for l in B if not l.startswith("sixth ") and not re.match(r"\w+ atk6 ", l)] + ["sixth %d" % f, "role atk6 blows/%s/%s %d   # %s" % (d, fn, nf, I2N[m][0])] + a + o + ["snd atk6 %d %s" % q for q in sn]
            print("  6o golpe", d, I2N[m][0], "quadros", nf, "caixas", len([1 for l in a if l.startswith("hit ")]), "objetos", [l.split()[3] for l in o if l.startswith("spawn ")]); tot += 1
        while O and not O[-1]: O.pop()
        while O0 and not O0[-1]: O0.pop()
        if A != A0: wr(cp, A)
        if O != O0: wr(op, O)
        if B and B != B0: wr(bp, B)
        if A != A0 or O != O0 or B != B0: print(d, "alterado:", *[n for n, x in (("char.txt", A != A0), ("obj.txt", O != O0), ("blows", B != B0)) if x])
    for n, F in CB.FX.FORMS.items():   # formas (Ryan, Rin): mesma leitura das emendas; so entre golpes ja exportados
        p = os.path.join(GAME, "chars", "form_" + n, "char.txt")
        if not os.path.exists(p): continue
        c = F["c"]; T = CB.FX.load_form(os.path.join(CE.PT, F["tpl"])); ids = CB.motion_ids(T, N, c, 0); A = rd(p); A0 = list(A)
        while A and not A[-1]: A.pop()
        for k in range(1, 5):
            s, nx = "atk%d" % k, "atk%d" % (k + 1); q = [f for f, m in links(c, ids.get(s, -1)) if m == ids.get(nx)]
            if not q or not any(l.startswith("atk %s " % nx) for l in A): continue
            for i, l in enumerate(A):
                if l.startswith("atk %s " % s): A[i] = re.sub(r" chain=\d+ next=\S+", " chain=%d next=%s" % (min(q), nx), l, count=1)
            A = [l for l in A if not l.startswith("combo %s " % s)] + ["combo %s next_from_frame %d next=%s input=atk   # [combo] ChangeMotion do script" % (s, min(q), nx)]; print("  forma", n, s, "->", nx, "quadro", q)
        if A != A0: wr(p, A)
    wr(os.path.join(GAME, "sound", "charsfx.txt"), sfx)
    # objetos e particulas novos
    fx = os.path.join(GAME, "fx"); hv = {l.split()[1] for f in ("dmgobj.txt", "blows_obj.txt") for l in rd(os.path.join(fx, f)) if l.startswith("obj ")}
    hf = {l.split()[1] for f in os.listdir(fx) if f.endswith(".txt") and "fx" in f for l in rd(os.path.join(fx, f)) if len(l.split()) > 1}
    no = [q for n, o in D.ORDERD if n not in hv for q in o]; nx = []
    for s in sorted(D.needfx):
        for e in D.SEQ[s]:
            t = D.PE.fx_line(e)
            if t and t.split()[1] not in hf: nx.append(t)
    if no: wr(os.path.join(fx, "blows_obj.txt"), rd(os.path.join(fx, "blows_obj.txt")) + no)
    if nx: wr(os.path.join(fx, "blows_fx.txt"), rd(os.path.join(fx, "blows_fx.txt")) + nx)
    print("golpes novos", tot, "objetos novos", [l.split()[1] for l in no if l.startswith("obj ")], "particulas novas", len(nx))
if __name__ == "__main__": main()

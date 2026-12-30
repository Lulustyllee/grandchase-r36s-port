#!/usr/bin/env python3
"""Elos de golpe que so existem no executavel -> converted/fx/blows_obj.txt (e blows_fx.txt), com --game tambem em build/game.
Mesmo formato do dmgobj.txt; traz so o que falta nele (obj/objp/obja novos). Rode depois do dmgobj_export."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dmgobj_export as D
PX = D.PX; N = D.N2ID
def life(n):
    r = D.res(N[n]); return D.num(r, "START_LIFE", 255) if r else 0
# (pai, filho, x, y, [vidas em que nasce], quando, pai acaba): 1 contato, 2 tempo, 4 chao. x,y em unidades do mundo a partir do pai
LK = []
for k in (1, 3): LK.append(("DT_NOVA_SPECIAL2_BLOOD_CLOUD%d" % k, "DT_NOVA_SPECIAL2_DOWN_ARROW", 1.0, 0.4, [89, 66, 42, 18], 2, 0))   # [INF] deslocamento a partir da nuvem; o 1o sai no 1o tick
LK += [("DT_RYAN4_ONE_HAND_SPECIAL2_DUMMY", "DT_RYAN4_ONE_HAND_SPECIAL2_PUSH", 0, 0, [("e", v) for v in (10, 16, 20, 24)], 2, 0),
       ("DT_RYAN4_ONE_HAND_SPECIAL2_DUMMY", "DT_RYAN4_ONE_HAND_SPECIAL2_PULL", 0, 0, [("e", v) for v in (30, 35, 40, 45)], 2, 0),
       ("DT_RYAN4_MDAN_SPECIAL3_EFREET", "DT_RYAN4_MDAN_SPECIAL3_EFREET_BOMB", 0, 0, [("e", 92)], 2, 0),
       ("DT_SKILL_LAS_HONET_STING", "DT_SKILL_LAS_HONET_STING_DAMAGE", 0, 0, ["mod5"], 2, 0),
       ("DT_SKILL_LAS_BOMBDART_DART", "DT_SKILL_LAS_BOMBDART_BOMB", 0, 0, [-1], 5, 1),
       ("DT_SKILL_MAGIC_MISSILE", "DT_SKILL_MAGIC_MISSILE_BOMB", 0, 0, [-1], 5, 1),
       ("DT_ARME_SKILL_SAINTBREEDING_GHOST_R", "DT_ARME_SKILL_SAINTBREEDING_SPACE", 0, 0, [-1], 1, 0),
       ("DT_ARME_SKILL_SAINTBREEDING_SPACE", "DT_ARME_SKILL_SAINTBREEDING_BOOM", 0, 0.2, [1], 2, 0),
       ("DT_RYAN3_SEED", "DT_RYAN3_SEED_BLOOM", 0, 0, [-1], 4, 0),
       ("DT_TECHNICAL_GUARD_ATK3", "DT_TECHNICAL_GUARD_ATK3_BOMB", 0, 0, [-1], 4, 1),
       ("DT_MONSTER_MINE", "DT_MONSTER_BOMB_FIRE", 0, 0, [-1], 1, 1), ("DT_MONSTER_MINE", "DT_MONSTER_BOMB_WAVE", 0, 0, [-1], 1, 1)]
LK += [("DT_ARME_SKILL_SHOCKSTURN_LV2_ATK1", "DT_ARME_SKILL_SHOCKSTURN_LV2_LIGHTING", x, 0, [-1], 1, 0) for x in (-0.17, -0.02, 0.13)]
LK += [("DT_ARME3_FIRESPOT", "DT_ARME3_" + c, 0, 0.2, [-1], 5, 1) for c in ("FIRECRASH1", "FIRECRASH2", "BURSTFIRE3", "BURSTFIRE2", "BURSTFIRE1")]
# simbolos de Ronan, tempestade e circulo de energia (vidas em que o pai solta o golpe)
LK += [("DT_RONAN_METEOR_LV3_RUNE", "DT_RONAN_METEO_LV3", 0, 0, [83, 53, 23], 2, 0), ("DT_RONAN_ENERGY_CIRCLE_CURSOR", "DT_RONAN_ENERGY_CIRCLE", 0, 0, [1], 2, 0),
       ("DT_TEMPEST_SLAYER", "DT_RONAN2_MAGIC_SPECIAL3_ATK_0", 0, 0, [54], 2, 0), ("DT_TEMPEST_SLAYER", "DT_RONAN2_MAGIC_SPECIAL3_ATK2_0", 0, 0, [108], 2, 0)]   # [EST] variante 0 das quatro
SOLO = ["DT_DIO2_C4_BOOM_LV%d" % k for k in range(1, 6)] + ["DT_COUNTER"]   # criados pela engine (blows.h)

# ---- papeis: golpes que nenhum botao pede direto (guarda, contra-ataque, rolar ao levantar, emenda) -> converted/blows/<tag>.txt
DEF = {"ARROWDEF_GROUND1": "adg1", "ARROWDEF_GROUND2": "adg2", "ARROWDEF_SKY": "ads", "ARROW_REFLECTION": "refl"}
EXTRA = {"5_2": [("guard", "MID_RONAN3_BLOCKING")], "8": [("guard", "MID_SIEG1_SKILL_GUARD")], "8_1": [("guard", "MID_SIEG2_SKILL_GUARD")], "8_2": [("guard", "MID_SIEG3_SKILL_GUARD")],
         "8_3": [("guard", "MID_SIEG4_SKILL_GUARD")], "16": [("guard", "MID_LIME2_COUNTER_ATK")], "16_1": [("guard", "MID_LIME2_COUNTER_ATK")], "17_1": [("roll", "MID_EDEL2_STANDUP_EVASION")],
         "18": [("roll", "MID_BEIGAS1_STANDUP_AND_MOVE")], "5_3": [("sk1187", "MID_RONAN4_MAGIC_SWORD_SPECIAL1")],
         "15": [("stance", "MID_ASIN2_COMBO_STANCE_READY"), ("counter", "MID_ASIN2_STANCE_COUNTER_ATK"), ("tele", "MID_ASIN2_STANCE_TELEPORT")]}
EXTRA["15"] += [("stanceatk", "MID_ASIN2_COMBO_STANCE_ATK"), ("ready", "MID_ASIN1_SEND_READY"), ("send", "MID_ASIN1_SEND")]
EXTRA["15_1"] = EXTRA["15"]
for k in ("10", "10_1", "10_2", "10_3"): EXTRA[k] = [("c4", "MID_DIO2_EVILSHOCK_ACTIVATE")]
def sounds():
    import re, collections
    X = D.X; s = X.rd(os.path.join(X.EX, "script", "sound.stg")); ids = dict(re.findall(r'ID\s*=\s*"(\w+)"\s*,\s*FILENAME\s*=\s*"([^"]+)"', s)); K = {}
    for l in open(os.path.join(D.ROOT, "build", "kom_index.txt"), encoding="utf-8", errors="replace"):
        p = l.rstrip("\n").split(" | ")
        if len(p) == 2 and p[1].lower().endswith((".wav", ".ogg")): K.setdefault(p[1].lower(), p[0].replace("\\", "/"))
    cs = os.path.join(D.ROOT, "converted", "sound", "cs"); ix = {}
    def get(i):
        f = ids.get(str(i))
        if not f: return None
        b, _, e = f.lower().rpartition(".")
        f = next((x for x in (b + "@br." + e, f.lower(), b + "@kr." + e, b + "@us." + e) if x in K), None)
        if not f: return None
        out = f.replace(" ", "_"); have = os.path.join(cs, out)
        if not os.path.exists(have):
            rel = K[f].split("game_data/", 1)[-1]
            if rel not in ix: ix[rel] = X.KomIdx("snd_" + re.sub(r"\W", "_", rel), [rel])
            d = ix[rel].get(f)
            if not d: return None
            open(have, "wb").write(d)
        for o in D.OUTS[1:]:
            q = os.path.join(o, "sound", "cs", out)
            if not os.path.exists(q): open(q, "wb").write(open(have, "rb").read())
        return out
    return get
def anims(tag, mids):   # mesmo avatar do personagem (caminho do moves_export) -> converted/blows/<tag>/<motion>.bin
    import shutil, moves_export as M
    CE = M.CE; C = M.C; c, _, j = tag.partition("_"); n2i = CE.load_enum(); out = os.path.join(D.ROOT, "converted", "blows", tag); os.makedirs(out, exist_ok=True); res = {}
    got = CE.make_avatar(int(c), int(j or 0), out, False); tmp = os.path.join(M.TMP, "blow_" + tag); shutil.rmtree(tmp, ignore_errors=True); os.makedirs(tmp); mots = []
    for m in mids:
        inf = M.frm_info(n2i[m])
        if not inf: print("  sem .frm", m); continue
        fp = os.path.join(tmp, "%d.frm" % n2i[m]); open(fp, "wb").write(inf["path"]); nf, nb, _ = CE._trim(fp)
        if nb != CE.TARGET_NN[0]: print("  esqueleto diferente", m, nb, CE.TARGET_NN[0]); continue
        mots.append((fp, m[4:].lower() + ".bin")); res[m] = ("blows/%s/%s" % (tag, mots[-1][1]), nf)
    old = C.OUT; C.OUT = tmp; C.parse_frm = CE._trim
    try:
        n = len(got); parts = [(p, i / n, 1.0 / n) for i, (p, _) in enumerate(got)]; nb_ = [len({v[5] for v in C.parse_p3m(p)["V"]}) for p, _, _ in parts]
        b = max(range(len(parts)), key=lambda i: nb_[i]); C.build([parts[b]] + parts[:b] + parts[b + 1:], mots, "player")
    finally: C.parse_frm = CE._PF; C.OUT = old
    for _, nm in mots: shutil.move(os.path.join(tmp, nm), os.path.join(out, nm))
    shutil.rmtree(tmp, ignore_errors=True)
    for f in os.listdir(out):
        if f[:-4].upper() not in {m[4:] for m in mids}: os.remove(os.path.join(out, f))
    for o in D.OUTS[1:]: shutil.copytree(out, os.path.join(o, "blows", tag), dirs_exist_ok=True)
    return res
def roles():
    import re, glob
    X = D.X; K = D.CB; X.idx_init(); n2i = X.load_enum(); dt = X.damages(); snd = sounds(); tot = 0
    for f in sorted(glob.glob(os.path.join(D.ROOT, "converted", "moves", "*.txt"))):
        tag = os.path.basename(f)[:-4]
        if not re.match(r"\d+(_\d+)?$", tag): continue
        c, _, j = tag.partition("_"); c = int(c); j = int(j or 0); R = []; t = open(f, encoding="utf-8").read(); rate = 0
        m = re.search(r"iRefelectionRate=(\d+)", t); rate = int(m[1]) if m else 0
        for m in re.finditer(r"^role (ARROW\w+) (MID_\w+) id=(-?\d+) frames=(\d+) anim=(\S+)", t, re.M):
            if m[1] in DEF and m[5] != "-": R.append((DEF[m[1]], m[2], m[5], int(m[4])))
        rl = {m[1]: (m[2], m[5], int(m[4])) for m in re.finditer(r"^role (\w+) (MID_\w+) id=(-?\d+) frames=(\d+) anim=(\S+)", t, re.M)}; q = rl.get("CRITICAL_ATK")   # corte do combo
        if q and q[1] != "-" and q[0] != rl.get("DASH_ATK", ("",))[0]:
            R.append(("crit",) + q); q = rl.get("DOUBLE_ATK")
            if q and q[1] != "-": R.append(("dbl",) + q)
        ex = EXTRA.get(tag)
        if ex:
            A = anims(tag, [q[1] for q in ex])
            for r, mid in ex:
                if mid in A: R.append((r, mid) + A[mid])
        if not R: continue
        T = X.load_template(c, j); F = X.script_funcs(c)[0]; out = ["# gerado por tools/blows_export.py. role <papel> <anim> <frames>; o resto como no char.txt/obj.txt; snd <papel> <frame> <arquivo>", "refl %d" % rate, "nextcnt %d" % (int(m[1]) if (m := re.search(r"iNextAttackCount=(\d+)", t)) else 0)]
        for r, mid, an, nf in R:
            out.append("role %s %s %d   # %s" % (r, an, nf, mid)); tot += 1
            body = next((F[k][1] for k in [mid] + [n for n, i in n2i.items() if i == n2i[mid]] if k in F), None)
            if not body: continue
            P = K.parse_body(body, dt, nf); out += K.hit_lines(r, P, n2i[mid], nf, 100.0, (T or {}).get("wlen") or 0.7)
            out += [l for l in K.body_lines(r, P, nf, 0) if l.split()[0] in ("invul", "armor", "move")]
            out += [l for l in D.spawns(r, n2i[mid], None, False)]
            seen = set()
            for seg in re.split(r"(?=\b(?:else)?if\s*\(\s*iFrame)", body):
                q = re.match(r"(?:else)?if\s*\(\s*iFrame\s*==\s*(\d+)", seg)
                for s in (re.findall(r"PlaySound\s*\(\s*(\d+)", seg) if q else []):
                    w = snd(s)
                    if w and (q[1], w) not in seen: seen.add((q[1], w)); out.append("snd %s %s %s" % (r, q[1], w))
        for o in D.OUTS:
            os.makedirs(os.path.join(o, "blows"), exist_ok=True); open(os.path.join(o, "blows", tag + ".txt"), "w", encoding="utf-8", newline="\n").write("\n".join(out) + "\n")
    print("papeis:", tot)
if __name__ == "__main__":
    base = os.path.join(D.ROOT, "converted", "fx"); have = {l.split()[1] for l in open(os.path.join(base, "dmgobj.txt"), encoding="utf-8") if l.startswith("obj ")}
    fxh = {l.split()[1] for l in open(os.path.join(base, "dmgfx.txt"), encoding="utf-8") if len(l.split()) > 1}
    links = []; miss = []; roles()
    for n in SOLO:
        if n not in N or not D.emit(N[n]): miss.append(n)
    for p, c, x, y, at, wh, die in LK:
        if p not in N or c not in N or not D.emit(N[p]) or not D.emit(N[c]): miss.append((p, c)); continue
        L0 = life(p)
        if at == ["mod5"]: at = [v for v in range(int(L0), 0, -1) if v % 5 == 1]
        for a in at:
            v = L0 - a[1] if isinstance(a, tuple) else a
            links.append("obja %s %s x=%s y=%s at=%g contact=%d when=%d%s" % (p, c, D.fl(x * PX), D.fl(y * PX), v, wh != 2, wh, " die=1" if die else ""))
    out = [q for n, o in D.ORDERD if n not in have for q in o]; fx = []
    for s in sorted(D.needfx):
        for e in D.SEQ[s]:
            t = D.PE.fx_line(e)
            if t and t.split()[1] not in fxh: fx.append(t)
    import shutil
    for o in D.OUTS:
        open(os.path.join(o, "fx", "blows_obj.txt"), "w", encoding="utf-8", newline="\n").write("\n".join(out + links) + "\n")
        open(os.path.join(o, "fx", "blows_fx.txt"), "w", encoding="utf-8", newline="\n").write("\n".join(fx) + "\n")
    for k, v in D.PE.TEXINFO.items():
        if v:
            q = os.path.join(D.OUTS[-1], "fx", v[0])
            if not os.path.exists(q) and os.path.exists(os.path.join(D.OUTS[0], "fx", v[0])): shutil.copyfile(os.path.join(D.OUTS[0], "fx", v[0]), q)
    print("objetos novos", sum(l.startswith("obj ") for l in out), "elos", len(links), "fx", len(fx), "sem definicao:", miss, "malha", dict(D.meshfail))

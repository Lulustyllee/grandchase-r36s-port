#!/usr/bin/env python3
"""Golpes trazidos pelas skills da arvore -> converted/chars/<id>/player_sk<mid>.bin (GCA2) + linhas skillatk/skillpassive no char.txt.
Uso: python -I tools/skillatk_export.py [--char N] [--nofilter]     (rodar DEPOIS de chars_export.py e skills_export.py)
Le SO dados do usuario: extracted/script/SkillResource.lua (SID -> MotionID), Char_Script (Player_Action[MID_x], Damage tables),
converted/skills/skills.txt, game_data/*.kom (.frm). Detalhes em docs/chars.md. Sem --nofilter, fx= so lista nomes presentes em converted/fx/fx.txt."""
import os, re, sys, math, shutil, argparse
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import chars_export as CE
import convert as C

ROOT = CE.ROOT; SCR = CE.SCR
SP_REACH = {"sp1": 170, "sp2": 330, "sp3": 210, "sp4": 330}
MARK = "# --- skillatk (tools/skillatk_export.py): golpes de skills da arvore; fx= so nomes de converted/fx/fx.txt ---"

def load_skills():
    S = []
    for l in open(os.path.join(ROOT, "converted/skills/skills.txt"), encoding="utf-8"):
        if not l.startswith("skill "): continue
        t = l.split(); d = {"id": int(t[1])}
        for x in t[2:]:
            if "=" in x: k, v = x.split("=", 1); d[k] = v
        S.append(d)
    return S

def load_resource():
    t = CE.nocomment(CE.rd(os.path.join(CE.EX, "script", "SkillResource.lua"))); R = {}
    for p in re.split(r"\bID\s*=\s*(?=SID_)", t)[1:]:
        sid = re.match(r"\w+", p).group(0)
        am = re.search(r"AttackMotionType\s*=\s*(\w+)", p)
        i = re.search(r"MotionID\s*=\s*\{", p)
        if sid in R or not i: continue
        dep = 1; k = i.end()
        while k < len(p) and dep:
            dep += (p[k] == "{") - (p[k] == "}"); k += 1
        body = p[i.end():k - 1]
        groups = [re.findall(r"MID_\w+", g) for g in re.findall(r"\{([^{}]*)\}", body)] or [re.findall(r"MID_\w+", body)]
        R[sid] = (groups, am.group(1) if am else "-")
    return R

def load_changemotion(n2i):
    """SkillChangeMotion.lua: Skill_ChangeMotion[SID] troca Template.Motion.* -> {sid: [(MID, slot, pos)]}."""
    t = CE.nocomment(CE.rd(os.path.join(CE.EX, "script", "SkillChangeMotion.lua"))); R = {}
    for m in re.finditer(r"Skill_ChangeMotion\[(SID_\w+)\]\s*=\s*function[^\n]*\n(.*?)\nend", t, re.S):
        kv = dict(re.findall(r"Template\.Motion\.(\w+)\s*=\s*(MID_\w+)", m.group(2))); out = []
        if "ATK1" in kv and "ATKEND" in kv:
            n1, n2 = kv["ATK1"], kv["ATKEND"]; t1, t2 = re.split(r"(\d+)", n1), re.split(r"(\d+)", n2); names = [n1] if n1 == n2 else []
            d = [q for q in range(len(t1)) if len(t1) == len(t2) and t1[q] != t2[q]]
            if len(d) == 1 and t1[d[0]].isdigit():
                names = ["".join(t1[:d[0]] + [str(q)] + t1[d[0] + 1:]) for q in range(int(t1[d[0]]), int(t2[d[0]]) + 1)]
            elif n1 in n2i and n2 in n2i and 0 <= n2i[n2] - n2i[n1] < 6:
                i2 = {v: k for k, v in n2i.items()}; names = [i2.get(q, "") for q in range(n2i[n1], n2i[n2] + 1)]
            for pos, nm in enumerate(names[:5]):
                if nm in n2i: out.append((nm, "atk%d" % (pos + 1), pos))
        for key, sl in (("DASH_ATK", "dashatk"), ("JUMP_ATK", "airatk"), ("CRITICAL_ATK", "atk1"), ("DOUBLE_ATK", "atk1")):
            if key in kv and kv[key] in n2i: out.append((kv[key], sl, 0))
        if out: R[m.group(1)] = out
    return R

def base_ids(c, j, n2i):
    """mesma logica de chars_export.export_char: ids dos golpes base."""
    T = CE.load_template(c, j); rid = lambda s: n2i.get(s, -1) if s and not re.match(r"-?\d+$", s) else (int(s) if s else -1)
    ids = set(); a1, ae = rid(T["ATK1"]), rid(T["ATKEND"])
    if a1 >= 0: ids |= set(range(a1, max(a1, ae) + 1))
    n1, n2 = T["ATK1"], T["ATKEND"]
    if n1 and n2 and n1.startswith("MID_") and n2.startswith("MID_"):
        t1, t2 = re.split(r"(\d+)", n1), re.split(r"(\d+)", n2)
        d = [q for q in range(len(t1)) if len(t1) == len(t2) and t1[q] != t2[q]]
        if len(d) == 1 and t1[d[0]].isdigit():
            for q in range(int(t1[d[0]]), int(t2[d[0]]) + 1):
                x = "".join(t1[:d[0]] + [str(q)] + t1[d[0] + 1:])
                if x in n2i: ids.add(n2i[x])
    for k in ("DASH_ATK", "JUMP_ATK"): ids.add(rid(T[k]))
    for s in CE.specials(T, c, j, n2i):
        if s: ids.add(rid(s))
    if c == 0: ids.add(n2i.get("MID_ELESIS_FLYATK", -1))
    return ids

def fx_known():
    p = os.path.join(ROOT, "converted/fx/fx.txt"); s = set()
    if os.path.exists(p):
        for l in open(p, encoding="utf-8"):
            if l.startswith("fx "): s.add(l.split()[1])
    return s

def fx_of(body, known):
    out = []
    ms = list(CE.BR.finditer(body))
    for k, m in enumerate(ms):
        if m.group(1) != "==": continue
        end = ms[k + 1].start() if k + 1 < len(ms) else len(body)
        names = re.findall(r"\bAdd\w*Particle\w*\(\s*\"([^\"]+)\"", body[m.end():end])
        for n in names:
            if n.endswith("_R") and n[:-2] in names: continue          # variante espelhada (ramo !IsRight)
            if known is not None and n not in known: continue
            e = "%s@%s" % (n, m.group(2))
            if e not in out: out.append(e)
    return out

def passives(c, S):
    """CheckSkill(SID) seguido (4 linhas) de SetMagicEffect(EGC_x, segundos) -> {sid: [(efeito, valor)]}."""
    N = CE.NAMES[c]; res = {}
    for f in sorted(os.listdir(CE.CS)):
        if not re.match(r"^%s\d?(_\d)?(SkillTree\w*)?(Script)?\.(stg|lua)$" % N, f, re.I): continue
        L = CE.nocomment(CE.rd(os.path.join(CE.CS, f))).split("\n")
        for i, l in enumerate(L):
            for sid in re.findall(r"CheckSkill\(\s*(SID_\w+)", l):
                for l2 in L[i + 1:i + 5]:
                    m = re.search(r"SetMagicEffect\(\s*EGC_(\w+)\s*,\s*(-?[\d.]+)", l2)
                    if m:
                        e = (m.group(1).lower(), m.group(2)); res.setdefault(sid, [])
                        if e not in res[sid]: res[sid].append(e)
                        break
    return res

def slot_for(slot, am, pos, mid_name):
    if slot.startswith("sp"): return slot
    if am == "ATTACK_MOTION_TYPE_DASH_ATK": return "dashatk"
    if am in ("ATTACK_MOTION_TYPE_AIR_ATK", "ATTACK_MOTION_TYPE_AIR_SPECIAL_ATK"): return "airatk"
    if am in ("ATTACK_MOTION_TYPE_GROUND_ATK", "ATTACK_MOTION_TYPE_GROUND_SPECIAL_ATK", "ATTACK_MOTION_TYPE_DOUBLE_ATK", "ATTACK_MOTION_TYPE_CRITICAL_ATK"):
        return "atk%d" % max(1, min(pos + 1, 5))
    if "DASH" in mid_name: return "dashatk"
    if "JUMP" in mid_name or "AIR" in mid_name: return "airatk"
    return None

_EX = {}
def EXTRA(c):
    """Player_Action de qualquer arquivo <Nome><n>* (ex. Jin1StateFunc.lua) que script_funcs nao cobre."""
    if c not in _EX:
        D = {}; pat = re.compile(r"^%s\d" % CE.NAMES[c], re.I)
        for f in sorted(os.listdir(CE.CS)):
            if not pat.match(f) or not f.lower().endswith((".stg", ".lua")) or "Damages" in f: continue
            parts = re.split(r"Player_Action\[(MID_\w+)\]\s*=\s*function", CE.nocomment(CE.rd(os.path.join(CE.CS, f))))
            for i in range(1, len(parts), 2): D.setdefault(parts[i], parts[i + 1])
        _EX[c] = D
    return _EX[c]

def run_char(c, S, RES, CM, n2i, i2n, known, j=0):
    d = os.path.join(ROOT, "converted", "chars", str(c) if j == 0 else "%d_%d" % (c, j)); cp = os.path.join(d, "char.txt")
    if not os.path.exists(cp): return None
    F, GT = CE.script_funcs(c); base = base_ids(c, j, n2i)
    def body_of(mid):
        for nm in i2n.get(mid, []):
            if nm in F: return F[nm][1]
            if nm in EXTRA(c): return EXTRA(c)[nm]
        return None
    # --- candidatos
    cand = []; seen = set()
    for s in S:
        if int(s["char"]) != c or int(s["job"]) != j: continue
        r = RES.get(s["sid"]); slot = s["slot"]; seq = 0; done = set()
        def add(nm, sl):
            nonlocal seq
            mid = n2i.get(nm, -1)
            if mid < 0 or mid in base or (mid, sl) in done or not sl: return
            done.add((mid, sl)); seq += 1
            if seq <= 8: cand.append((s, nm, mid, sl, seq))
        for nm, sl, pos in CM.get(s["sid"], []): add(nm, sl)
        if r:
            groups, am = r
            for g in groups:
                for pos, nm in enumerate(g): add(nm, slot_for(slot, am, pos, nm))
    # --- animacoes
    CE.idx_init(); tmp = os.path.join(SCR, "sk%d" % c); shutil.rmtree(tmp, ignore_errors=True); os.makedirs(tmp)
    got = CE.make_avatar(c, j, d, False)
    ok = {}
    if got:
        mots = []
        for mid in sorted({x[2] for x in cand}):
            b = CE.motion_bytes(mid)
            if not b:
                if os.environ.get("SK_DEBUG"): print("   mid %d (%s): sem frm" % (mid, i2n.get(mid)))
                continue
            fp = os.path.join(tmp, "m%d.frm" % mid); open(fp, "wb").write(b)
            try: nf, nb, _ = CE._trim(fp)
            except Exception: continue
            if nb != CE.TARGET_NN[0]:
                if os.environ.get("SK_DEBUG"): print("   mid %d (%s): %d ossos != %d" % (mid, i2n.get(mid), nb, CE.TARGET_NN[0]))
                continue
            mots.append((fp, "player_sk%d.bin" % mid)); ok[mid] = "player_sk%d.bin" % mid
        if mots:
            C.OUT = tmp; C.parse_frm = CE._trim
            try:
                parts = [(p, i / len(got), 1.0 / len(got)) for i, (p, _) in enumerate(got)]
                nb_ = [len({v[5] for v in C.parse_p3m(p)["V"]}) for p, _, _ in parts]
                b_ = max(range(len(parts)), key=lambda i: nb_[i]); parts = [parts[b_]] + parts[:b_] + parts[b_ + 1:]
                C.build(parts, mots, "player")
            finally: C.parse_frm = CE._PF
            for f in os.listdir(tmp):
                if f.startswith("player_sk") and f.endswith(".bin"): shutil.move(os.path.join(tmp, f), os.path.join(d, f))
    shutil.rmtree(tmp, ignore_errors=True)
    # --- linhas
    lines = []; nsk = 0
    for s, nm, mid, sl, seq in cand:
        if mid not in ok: continue
        body = body_of(mid)
        a = CE.parse_attack(body, GT, n2i) if body else None
        if not (a and a["hits"]) and not sl.startswith("sp"): continue
        if not a or not a["hits"]:
            a = dict(hits=[], dmgs=[], proj=False, down=False, knock=0.0, launch=0.0, reach=0.0)
        reach = 400 if a["proj"] else round(a["reach"]) if a["reach"] > 0 else SP_REACH.get(sl, 100 if not sl.startswith("sp") else 170)
        if not a["proj"]: reach = max(60, min(reach, 500))
        lau = round(a["launch"] * CE.LAUNCH_K) if a["launch"] > 0 else (300 if a["down"] else 0)
        dm = sum(a["dmgs"]) / len(a["dmgs"]) if a["dmgs"] else 0
        try: mp = math.ceil(float(s["mana"])) if sl.startswith("sp") else 0
        except ValueError: mp = 0
        fx = fx_of(body, known) if body else []
        lines.append("skillatk %d slot=%s anim=%s hits=%s dmg=%g knock=%g reach=%g launch=%g down=%d mp=%d fx=%s sid=%s mid=%s seq=%d   # dmgs=%s reach/launch parcialmente [EST]"
                     % (s["id"], sl, ok[mid], ",".join(map(str, a["hits"][:5])) or "-", round(dm, 4), a["knock"], reach, lau, a["down"], mp,
                        ",".join(fx) or "-", s["sid"], nm, seq, "/".join("%g" % x for x in a["dmgs"])))
        nsk += 1
    P = passives(c, S); npas = 0
    for s in S:
        if int(s["char"]) != c or int(s["job"]) != j: continue
        for e, v in P.get(s["sid"], []):
            lines.append("skillpassive %d magic_%s=%s   # SetMagicEffect(EGC_%s, segundos) disparado com CheckSkill(%s); sem valor em %% nos scripts" % (s["id"], e, v, e.upper(), s["sid"])); npas += 1
    old = [l for l in open(cp, encoding="utf-8").read().split("\n") if l and not l.startswith(("skillatk ", "skillpassive ")) and l != MARK]
    open(cp, "w", encoding="utf-8", newline="\n").write("\n".join(old + ([MARK] + lines if lines else [])) + "\n")
    allfx = sorted({e.split("@")[0] for l in lines for x in l.split() if x.startswith("fx=") for e in x[3:].split(",") if e != "-"})
    return nsk, npas, len(ok), len(cand), allfx

def main():
    ap = argparse.ArgumentParser(); ap.add_argument("--char", type=int); ap.add_argument("--nofilter", action="store_true"); ap.add_argument("--job", type=int); ap.add_argument("--jobs", action="store_true", help="tambem classes 1..3"); a = ap.parse_args()
    S = load_skills(); RES = load_resource(); n2i = CE.load_enum(); CM = load_changemotion(n2i); i2n = {}
    for n, i in n2i.items(): i2n.setdefault(i, []).append(n)
    known = None if a.nofilter else fx_known()
    for c in ([a.char] if a.char is not None else range(20)):
      for j in ([a.job] if a.job is not None else range(4) if a.jobs else [0]):
        try:
            r = run_char(c, S, RES, CM, n2i, i2n, known, j)
            print("char %d/%d %s: %s" % (c, j, CE.NAMES[c], "sem char.txt" if r is None else "skillatk=%d skillpassive=%d anims=%d/%d cand, fx=%d" % (r[0], r[1], r[2], r[3], len(r[4]))))
        except Exception as ex:
            import traceback; traceback.print_exc(); print("char %d/%d FALHOU: %r" % (c, j, ex))

if __name__ == "__main__": main()

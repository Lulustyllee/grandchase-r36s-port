#!/usr/bin/env python3
"""Exporta as TRANSFORMACOES (formas) -> converted/chars/form_<nome>/ (mesmo formato do chars_export: GCM1/GCA2/GCT1 + char.txt).
Uso: python -I tools/forms_export.py [--only nephillim|wolf|mdan|rin_evil|rin_goddess]
Fontes (so dados do usuario): extracted/playertemplate/form*.lua (Motion/Speed/Metamorphosis), MotionEnum.stg (MID->numero do .frm),
skilltree/InitSkillTree*.lua (skill/mana/cooltime que ativa), Char_Script/*Script.stg (golpes). Reaproveita chars_export (monkeypatch)."""
import os, re, sys, shutil, argparse
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import chars_export as X
from PIL import Image
import convert as C

# nome, char, (modelo.p3m, textura.dds)+, job de origem, trigger, mana, cooldown, duracao(s)
FORMS = {
 "wolf":      dict(tpl="formwolf.lua", c=4, of_job=0, parts=[("wolfnormal.p3m", "wolfryan.dds")],
                   trig="skill SID_RYAN1_CHANGE_WOLF (motion MID_WOLF_FORM_START) mana=0.9 cooldown=28s", dur="20 [buff EGC_EFFECT_METAMORPHOSIS_WOLF, campo tempo do StartBuffEffect]"),
 "nephillim": dict(tpl="formnephilim.lua", c=4, of_job=3, parts=[("nephillim.p3m", "nephillim.dds")],
                   trig="skill SID_RYAN_NEPHILLIM_FORM (motion MID_NEPHILLIM_FORM_START) mana=1.9 cooldown=28s; requer SID_RYAN1_CHANGE_WOLF", dur="45 [buff EGC_EFFECT_METAMORPHOSIS_NEPHILLIM_FORM, campo tempo do StartBuffEffect]"),
 "mdan":      dict(tpl="formmdan.lua", c=4, of_job=3, parts=[("magnusdan.p3m", "mdanm_body.dds"), ("cloak.p3m", "mdanm_cloak.dds"), ("sword.p3m", "mdanm_sword.dds")],
                   trig="skill SID_RYAN_MEGNUS_DAN_FORM (motion MID_RYAN4_FORM_START) mana=2.9 cooldown=28s; requer SID_RYAN_NEPHILLIM_FORM", dur="EST (buff com tempo -1 = sem limite no script; fim por outra regra do executavel)"),
 "rin_evil":  dict(tpl="form_rin_evil.lua", c=14, of_job=3, parts=[("rin4_evil_transform.p3m", "rin4_evil_transform.dds"), ("rin4_evil_transform_wing.p3m", "rin_wing.dds")],
                   trig="skill SID_RIN4_CHANGE_FORM (MID_RIN4_FORM_GODDESS_START redireciona p/ MID_RIN4_FORM_EVIL_START se aprendeu SID_RIN2_SELECT_EVIL) mana=1.9 cooldown=30s; desfaz com SID_RIN4_FORM_OFF", dur="30 [buff EGC_EFFECT_RIN4_FORM_EVIL_BUFF]"),
 "rin_goddess": dict(tpl="form_rin_goddess.lua", c=14, of_job=3, parts=[("rin4_goddess_transform.p3m", "rin4_goddess_transform.dds"), ("rin4_goddess_transform_wing.p3m", "rin_wing.dds")],
                   trig="skill SID_RIN4_CHANGE_FORM (motion MID_RIN4_FORM_GODDESS_START) mana=1.9 cooldown=30s; desfaz com SID_RIN4_FORM_OFF", dur="30 [buff EGC_EFFECT_RIN4_FORM_GODDESS_BUFF]"),
}

_idx = None
def idx():
    global _idx
    if _idx is None:
        _idx = X.KomIdx("forms", ["Model/model_abta4.kom", "Model/model_abta7.kom", "Model/etc.kom", "Texture/tex_abta4.kom", "Texture/texture00.kom",
                                  "ResSet/Char_Rin1.kom", "ResSet/Char_Rin4.kom"])
    return _idx

def load_form(path):
    t = X.nocomment(X.rd(path)); T = {}
    for k in ("fWalkSpeed", "fRunSpeed", "fJumpYSpeed", "fJumpXSpeed", "fRunJumpYSpeed", "fRunJumpXSpeed", "fDoubleJumpYSpeed", "fDashJumpYSpeed", "fIncHP", "fDamagefactor"):
        m = re.search(r"\b%s\s*=\s*(-?[\d.]+)" % k, t); T[k] = float(m.group(1)) if m else None
    mo = t[t.index("Motion"):]
    for k in ("RUN", "ATK1", "ATKEND", "WAIT", "WALK", "DASH", "DASH_ATK", "JUMP", "JUMP_ATK", "JUMP_READY", "DOUBLE_JUMP", "SELECT"):
        m = re.search(r"\b%s\s*=\s*(MID_\w+)" % k, mo) or re.search(r"\b%s\s*=\s*(-?\d+)\s*," % k, mo); T[k] = m.group(1) if m else None
    m = re.search(r"SPECIAL_ADD_MOTION\s*=\s*\{([^}]*)\}", mo)
    T["SPECIALS"] = [x.strip() for x in m.group(1).split(",") if x.strip()] if m else []
    m = re.search(r"Weapon\s*=\s*\{\s*Base\s*=\s*\{[^}]*z\s*=\s*(-?[\d.]+)[^}]*\}\s*,\s*End\s*=\s*\{[^}]*z\s*=\s*(-?[\d.]+)", t, re.S)
    T["wlen"] = abs(float(m.group(1)) - float(m.group(2))) if m else None
    T["start_hp"] = (re.search(r"StartHPRatio\s*=\s*([\d.]+)", t) or [0, None])[1]
    T["dmg_ratio"] = (re.search(r"DamageRatio\s*=\s*([\d.]+)", t) or [0, None])[1]
    T["end_motion"] = (re.search(r"FormChangeCompleteMotion\s*=\s*(\w+)", t) or [0, None])[1]
    return T

def export_form(name):
    F = FORMS[name]; I = idx(); T = load_form(os.path.join(X.PT, F["tpl"]))
    got = []
    for pn, tn in F["parts"]:
        pb = I.get(pn); tb = I.get(tn)
        if not pb or not tb: print("  %s: faltou %s/%s" % (name, pn, tn)); continue
        os.makedirs(X.SCR, exist_ok=True)
        pp = os.path.join(X.SCR, pn); open(pp, "wb").write(pb); tp = os.path.join(X.SCR, tn); open(tp, "wb").write(tb)
        try:
            m = C.parse_p3m(pp); im = Image.open(tp).convert("RGBA")
        except Exception as ex: print("  parte %s ignorada: %s" % (pn, ex)); continue
        got.append((pp, im, m["nn"], m["nrec"]))
    if not got: print("%s: sem modelo" % name); return False
    from collections import Counter
    nn = max(Counter(g[2] for g in got), key=lambda k: k)
    nn = got[0][2]; X.TARGET_NN[0] = nn; X.WEAPON_HIDDEN[0] = 0; X.X_FORM[0] = True            # esqueleto do corpo (1a parte)
    got = [(g[0], g[1]) for g in got if g[2] == nn]
    X.load_template = lambda c, j: T
    X.make_avatar = lambda c, j, out, legacy: got
    tmpj = 90 + list(FORMS).index(name); c = F["c"]
    X.export_char(c, tmpj, legacy_avatar=False, quiet=True)
    src = os.path.join(X.ROOT, "converted", "chars", "%d_%d" % (c, tmpj)); dst = os.path.join(X.ROOT, "converted", "chars", "form_" + name)
    shutil.rmtree(dst, ignore_errors=True); shutil.move(src, dst)
    cp = os.path.join(dst, "char.txt"); L = open(cp).read().split("\n")
    L[0] = "# gerado por tools/forms_export.py (forma %s). [EST] = nao esta nos scripts" % name
    L = [("name %s" % name if l.startswith("name ") else l) for l in L]
    L = [l for l in L if not l.startswith("input ")] + [l for l in L if l.startswith("input ")]
    jobn = F["of_job"]
    extra = ["form_of %d %d" % (c, jobn), "form_trigger %s" % F["trig"], "form_duration %s" % F["dur"],
             "form_stats incHP=%s damagefactor=%s start_hp_ratio=%s dmg_on_start_ratio=%s end_motion=%s   # fDamagefactor: dano recebido (%%); fIncHP: regen"
             % (T["fIncHP"], T["fDamagefactor"], T["start_hp"], T["dmg_ratio"], T["end_motion"])]
    i = next(k for k, l in enumerate(L) if l.startswith("stats "))
    L[i + 1:i + 1] = extra
    open(cp, "w").write("\n".join(L))
    n = len([f for f in os.listdir(dst) if f.endswith(".bin")])
    print("%s -> %s: partes=%d anims=%d" % (name, dst, len(got), n))
    print("   " + "; ".join(l for l in L if l.startswith("# anim")))
    return True

if __name__ == "__main__":
    ap = argparse.ArgumentParser(); ap.add_argument("--only"); a = ap.parse_args()
    for n in FORMS:
        if a.only and a.only != n: continue
        try: export_form(n)
        except Exception as ex:
            import traceback; traceback.print_exc(); print(n, "FALHOU", repr(ex))

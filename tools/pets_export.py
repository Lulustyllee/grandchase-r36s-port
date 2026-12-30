#!/usr/bin/env python3
"""Exporta pets (modelo GCM1, textura GCT1, anims GCA2) -> converted/pets/<id>/ + converted/pets/pets.txt.
Uso: python -I tools/pets_export.py
Fontes (so dados do depot, extraidos com kom_extract.py --decrypt):
  Stage/pettemplate.kom -> extracted/pets/pettemplate/PET_*.stg  (SPetTemplate: iPetID, iPromotion, dwGoodsID, PushMeshInfo,
                            _skill[...][PetMotion.ATTACK].Motion/Action)
  Model/model_pet.kom, Motion/motion_pet{0,1,2}.kom, Texture/tex_pet.kom, ResSet/Pet*.kom -> extracted/pets/{model_pet,...,res/*}
  script/PetSkill.lua (regen de MP por frame), Char_Script/DamagePet.stg (DAMAGETO_MONSTER), str_ItemName@br (nome do cartao).
Id = iPetID (promocao 0) ou <iPetID>_<promocao>. Movimentos: 00 idle, 01 andar/seguir, 08 ataque/skill (PetMotion).
skill_dmg = soma de |DAMAGETO_MONSTER| dos Pet:AddDamage da acao ATTACK [EST: unidade original desconhecida];
skill_mp = barras necessarias (1 = barra cheia); mp_regen = incremento por frame (PetSkill / ManaRegen) [EST]."""
import glob, os, re, shutil, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import convert as C, _br
from PIL import Image

C.MAXDIFF = 12
EX = os.path.join(C.EX, "pets")
OUT = os.path.join(C.ROOT, "converted", "pets")
rd = lambda p: open(p, "rb").read().decode("cp949", "replace")

# indice de arquivos (nome minusculo -> caminho)
IDX = {}
for d in ["model_pet", "motion_pet0", "motion_pet1", "motion_pet2", "motion_pet_egg", "tex_pet"] + sorted(os.path.join("res", x) for x in os.listdir(os.path.join(EX, "res"))):
    for f in os.listdir(os.path.join(EX, d)):
        IDX.setdefault(f.lower(), os.path.join(EX, d, f))
        IDX[os.path.join(os.path.basename(d), f).lower()] = os.path.join(EX, d, f)


def find(name): return IDX.get(name.lower())


def damages():
    t = rd(os.path.join(C.EX, "Char_Script", "DamagePet.stg")); t = re.sub(r"--[^\n]*", "", t)
    D = {}
    for m in re.finditer(r"Damage\[(DT_\w+)\]\s*=\s*\{(.*?)\n\}", t, re.S):
        b = m.group(2)
        v = re.search(r"DAMAGETO_MONSTER\s*=\s*(-?[\d.]+)", b); p = re.search(r"PARENT\s*=\s*(DT_\w+)", b)
        D[m.group(1)] = (float(v.group(1)) if v else None, p.group(1) if p else None)
    def get(n, depth=0):
        v, p = D.get(n, (None, None))
        return v if v is not None else (get(p, depth + 1) if p and depth < 8 else 0.0)
    return get


def mp_rates():
    t = re.sub(r"--[^\n]*", "", rd(os.path.join(C.EX, "script", "PetSkill.lua")))
    return {int(a): float(b) for a, b in re.findall(r"PetSkill\[(\d+)\]\s*=\s*([\d.]+)", t)}


def main():
    shutil.rmtree(OUT, ignore_errors=True); os.makedirs(OUT)
    N = _br.items(); dmg = damages(); rates = mp_rates()
    lines = ["# gerado por tools/pets_export.py. pet <id> name= item= model= tex= anim_idle= anim_walk= anim_skill= skill_dmg= skill_mp= mp_regen= fx= scale=",
             "# [EST] skill_dmg (soma |DAMAGETO_MONSTER|), skill_mp (1 barra), mp_regen (por frame). item = dwGoodsID*10 (ids de items.txt)"]
    ok, fail, prev = 0, [], []
    for f in sorted(glob.glob(os.path.join(EX, "pettemplate", "PET_*.stg"))):
        txt = rd(f); parts = re.split(r"(?=template\s*=\s*SPetTemplate\(\);)", txt)
        for b in parts[1:]:
            g = lambda k: (re.search(r"template\.%s\s*=\s*(-?[\d.]+)" % k, b) or [0, "0"])[1]
            pid, promo, goods, scale = int(g("iPetID")), int(g("iPromotion")), int(g("dwGoodsID")), float(g("fScale"))
            key = str(pid) if promo == 0 else "%d_%d" % (pid, promo)
            mm = re.search(r'PushMeshInfo\(\s*"([^"]+)"\s*,\s*"([^"]+)"', b)
            if not mm: fail.append((key, "sem PushMeshInfo")); continue
            p3m, tex = find(mm.group(1)), find(mm.group(2))
            if not p3m or not tex: fail.append((key, "arquivo ausente " + mm.group(1))); continue
            # skill / ataque
            sk = re.search(r"SkillGP\s*=\s*(\d+)", b); skid = int(sk.group(1)) if sk else 0
            am = re.search(r"\[PetMotion\.ATTACK\]\s*=\s*\{(.*?)(?=\[PetMotion\.|\Z)", b, re.S)
            body = am.group(1) if am else ""
            mo = re.search(r'Motion\s*=\s*"([^"]+)"', body)
            atk = mo.group(1) if mo else None
            prefix = re.sub(r"_\d\d?\.frm$", "", atk, flags=re.I) if atk else os.path.splitext(os.path.basename(p3m))[0]
            fr = {k: find("%s_%s.frm" % (prefix, n)) for k, n in (("idle", "00"), ("walk", "01"), ("skill", "08"))}
            if atk and find(atk): fr["skill"] = find(atk)
            if not fr["idle"]: fail.append((key, "sem anim idle " + prefix)); continue
            fr["walk"] = fr["walk"] or fr["idle"]; fr["skill"] = fr["skill"] or fr["idle"]
            od = os.path.join(OUT, key); os.makedirs(od)
            try:
                C.OUT = od
                names = {"idle": "anim_idle.bin", "walk": "anim_walk.bin", "skill": "anim_skill.bin"}
                seen = {}; mot = []
                for k in ("idle", "walk", "skill"):
                    if fr[k] not in seen: seen[fr[k]] = names[k]; mot.append((fr[k], names[k]))
                r = C.build([(p3m, 0.0, 1.0)], mot, "pet")
                for k in ("idle", "walk", "skill"):     # frm repetidos compartilham o mesmo arquivo -> copia
                    if seen[fr[k]] != names[k]: shutil.copy(os.path.join(od, seen[fr[k]]), os.path.join(od, names[k]))
                os.replace(os.path.join(od, "pet.bin"), os.path.join(od, "pet.bin"))
                im = C.write_tex(Image.open(tex), os.path.join(od, "pet.tex"), 256)
            except Exception as e:
                shutil.rmtree(od, ignore_errors=True); fail.append((key, "%s: %s" % (type(e).__name__, str(e)[:60]))); continue
            # skill: dano / fx / mp
            dts = re.findall(r"Add(?:Damage|DamageWithAngle)\(\s*(DT_\w+)", body)
            sd = sum(abs(dmg(d)) for d in dts)
            fxm = re.search(r'Add\w*Particle\w*\(\s*"([^"]+)"', body)
            ms = re.search(r"ManaRegen\s*=\s*([\d.]+)", body)
            regen = float(ms.group(1)) if ms else rates.get(skid, 0.00071)
            nm = N.get(goods * 10)
            name = _br.pet(nm) if nm else re.sub(r"^PET_", "", os.path.basename(f)[:-4]).title()
            lines.append("pet %s name=%s item=%s model=%s/pet.bin tex=%s/pet.tex anim_idle=%s/anim_idle.bin anim_walk=%s/anim_walk.bin "
                         "anim_skill=%s/anim_skill.bin skill_dmg=%g skill_mp=1 mp_regen=%g fx=%s scale=%g"
                         % (key, name, goods * 10 if goods else "-", key, key, key, key, key, round(sd, 2), regen, fxm.group(1) if fxm else "-", scale))
            ok += 1
            if len(prev) < 60: prev.append((r, im, fr["idle"], key))
    open(os.path.join(OUT, "pets.txt"), "w", encoding="utf-8").write("\n".join(lines) + "\n")
    print("pets ok:", ok, "falhas:", len(fail))
    for k, why in fail: print("  FALHA", k, why)
    # preview: 6 pets bem distintos (primeiros bem sucedidos espacados)
    pick = prev[::max(1, len(prev) // 6)][:6]
    tmp = os.path.join(OUT, "_t.png"); cells = []
    for r, im, frm, key in pick:
        try:
            C.preview(r, im, frm, tmp, (0.0, 0.5)); cells.append(Image.open(tmp).convert("RGB").copy())
        except Exception as e: print("preview", key, e)
    if cells:
        sheet = Image.new("RGB", (720 * 2, 360 * 3))
        for i, c in enumerate(cells): sheet.paste(c, ((i % 2) * 720, (i // 2) * 360))
        sheet.save(os.path.join(OUT, "preview.png"))
    if os.path.exists(tmp): os.remove(tmp)


if __name__ == "__main__": main()

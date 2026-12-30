#!/usr/bin/env python3
"""Completa converted/pets com os outros movimentos do mascote (pulo, entrada, vitoria, teleporte...) e com dist_x, dist_y, hits e heal em pets.txt.
Uso: python tools/petmotion_export.py   (rodar depois de pets_export.py; pode repetir)
Numero do arquivo .frm = numero do movimento (0 espera, 1 andar, 2..4 pulo, 5 entrada, 6 vitoria, 7 derrota, 8 golpe, 10/11 teleporte, 14 aterrissar)."""
import glob, os, re, shutil, sys, tempfile, filecmp
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import convert as C, pets_export as P

MOT = [2, 3, 4, 5, 6, 7, 10, 11, 14]
FIELDS = (" dist_x=", " dist_y=", " hits=", " heal=", " mots=")


def frames(cond):
    r = []
    for e in re.findall(r"iFrame\s*==\s*([\d+\-* ]+)", cond):
        try: r.append(int(eval(e.strip(), {"__builtins__": {}})))
        except Exception: pass
    return r


def acts(body):
    """[(quadros, texto)] de cada if/elseif sobre iFrame dentro da acao do golpe"""
    body = re.sub(r"--[^\n]*", "", body)
    p = [m for m in re.finditer(r"\b(?:else)?if\b(.*?)\bthen\b", body, re.S)]
    out, cur = [], []
    for i, m in enumerate(p):
        fr = frames(m.group(1))
        if fr: cur = fr                       # ifs internos (vida, lado) herdam o quadro do if de fora
        out.append((cur, body[m.end():p[i + 1].start() if i + 1 < len(p) else len(body)]))
    return out


def main():
    path = os.path.join(P.OUT, "pets.txt"); L = open(path, encoding="utf-8").read().split("\n")
    info = {}
    for f in sorted(glob.glob(os.path.join(P.EX, "pettemplate", "PET_*.stg"))):
        for b in re.split(r"(?=template\s*=\s*SPetTemplate\(\);)", P.rd(f))[1:]:
            g = lambda k, d: float((re.search(r"template\.%s\s*=\s*(-?[\d.]+)" % k, b) or [0, d])[1])
            key = "%d" % g("iPetID", 0) + ("_%d" % g("iPromotion", 0) if g("iPromotion", 0) else "")
            mm = re.search(r'PushMeshInfo\(\s*"([^"]+)"', b); am = re.search(r"\[PetMotion\.ATTACK\]\s*=\s*\{(.*?)(?=\[PetMotion\.|\Z)", b, re.S)
            body = am.group(1) if am else ""; mo = re.search(r'Motion\s*=\s*"([^"]+)"', body)
            pre = re.sub(r"_\d\d?\.frm$", "", mo.group(1), flags=re.I) if mo else os.path.splitext(mm.group(1))[0] if mm else ""
            hits, heal = set(), ""
            for fr, txt in acts(body):
                if re.search(r"Add\w*Damage", txt): hits.update(fr)
                h = re.search(r"GetPlayerMaxHP\(\)\s*\*\s*([\d.]+)", txt)
                if h and fr and not heal: heal = "%g@%d" % (float(h.group(1)), fr[0])
            info[key] = (mm and P.find(mm.group(1)), pre, g("fDistX", 0.15), g("fDistY", 0), sorted(hits), heal)
    n = tot = dif = 0
    for i, l in enumerate(L):
        if not l.startswith("pet "): continue
        key = l.split()[1]; p3m, pre, dx, dy, hits, heal = info[key]
        for k in FIELDS: l = re.sub(k + r"\S*", "", l)
        fr = {m: P.find("%s_%02d.frm" % (pre, m)) for m in MOT}; idle = P.find(pre + "_00.frm"); got = []
        tmp = tempfile.mkdtemp(); C.OUT = tmp
        try:
            have = [m for m in MOT if fr[m]]
            C.build([(p3m, 0.0, 1.0)], [(idle, "anim_idle.bin")] + [(fr[m], "m%02d.bin" % m) for m in have], "pet")
            dif += not filecmp.cmp(os.path.join(tmp, "pet.bin"), os.path.join(P.OUT, key, "pet.bin"), False)
            for m in have: shutil.copy(os.path.join(tmp, "m%02d.bin" % m), os.path.join(P.OUT, key)); got.append(m)
        except Exception as e: print("FALHA", key, type(e).__name__, str(e)[:80])
        shutil.rmtree(tmp, ignore_errors=True)
        L[i] = l + " dist_x=%g dist_y=%g" % (dx, dy) + (" hits=" + ",".join(map(str, hits)) if hits else "") + (" heal=" + heal if heal else "") + (" mots=" + ",".join(map(str, got)) if got else "")
        n += 1; tot += len(got)
    open(path, "w", encoding="utf-8").write("\n".join(L))
    print("mascotes", n, "movimentos", tot, "malhas diferentes da anterior", dif)


if __name__ == "__main__": main()

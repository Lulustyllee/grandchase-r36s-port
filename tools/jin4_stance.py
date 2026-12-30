#!/usr/bin/env python3
"""Jin 4a classe, especial 4 (EGC_EFFECT_JIN4_SPECIAL4_BUFF, 20 s): soco aereo vira projetil. Gera DT_JIN4_SPECIAL4_JUMP_JANGPUNG
(Jin4Script.stg: PARENT = JANGPUNG, SPEED 0.03/-0.03, LOCATE 0.05/0.1, -1 de dano) e as linhas stance_airatk de 7_3/obj.txt.
Rodar depois de dmgobj_export.py e antes de hardobj_apply.py; pode repetir."""
B, J = "DT_JIN4_SPECIAL4_JANGPUNG", "DT_JIN4_SPECIAL4_JUMP_JANGPUNG"
src = [l for l in open("converted/fx/dmgobj.txt", encoding="utf-8").read().split("\n") if len(l.split()) > 1 and l.split()[1] == B]
out = []
for l in src:
    t = l.split(); t[1] = J
    if t[0] == "obj":
        kv = dict(x.split("=", 1) for x in t[2:]); kv.update(x="16", y="32", vx="528", vy="-528", dmg="1", react="1", pd="12"); t = t[:2] + [k + "=" + v for k, v in kv.items()]
    out.append(" ".join(t))
p = "converted/fx_hard/hardobj.txt"; L = [l for l in open(p, encoding="utf-8").read().split("\n") if l and not (len(l.split()) > 1 and l.split()[1] == J)]
open(p, "w", encoding="utf-8").write("\n".join(L + out) + "\n")
add = ["spawn stance_airatk 5 %s 0 0" % J, "fx stance_airatk 5 Jin_Hadoken_Start_01 0 0 nd=1 tr=1", "fx stance_airatk 5 4th_Jin4_Janpung_Start_02 0 0 nd=1 tr=1"]
for r in ("converted", "build/game"):
    q = r + "/chars/7_3/obj.txt"; L = [l for l in open(q, encoding="utf-8").read().rstrip("\n").split("\n") if " stance_airatk " not in l]
    open(q, "w", encoding="utf-8").write("\n".join(L + add) + "\n")
print(len(out), "linhas do objeto;", len(add), "do golpe aereo")
# particula do golpe aereo: nenhum outro objeto usa, entao o exportador geral nao a traz
import os, shutil, sys
sys.path.insert(0, "tools"); import dmgobj_export as D
D.X.idx_init(); n = "4th_Jin4_Janpung_Start_02"; D.seqn(n); fx = [t for t in (D.PE.fx_line(e) for e in D.SEQ.get(n, [])) if t]
p = "converted/fx_hard/hardfx.txt"; L = [l for l in open(p, encoding="utf-8").read().split("\n") if l and " " + n + " " not in l]
open(p, "w", encoding="utf-8").write("\n".join(L + fx) + "\n")
for v in D.PE.TEXINFO.values():
    if v and not os.path.exists("build/game/fx/" + v[0]) and os.path.exists("converted/fx/" + v[0]): shutil.copy("converted/fx/" + v[0], "build/game/fx/")
print(len(fx), "linhas de particula:", [l[:90] for l in fx])

#!/usr/bin/env python3
"""Exporta agua, clima, dialogos de gatilho, titulos e desafios relampago -> converted/clima/ e build/game/clima/, mais clima.txt por sala.
Le so arquivos do usuario: extracted/fan_map, extracted/script, extracted/strjson, extracted/particle_script, game_data (dds e SubjectAction.kom).
Formato e regras: docs/exe_clima.md. Rodar da raiz, depois de triggers_export e story_export. Uso: python tools/clima_export.py"""
import os, re, sys, glob, shutil, subprocess, tempfile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import _br, convert as C, particles_export as P, triggers_export as T
from PIL import Image
os.chdir(C.ROOT); OUT = "converted/clima"; os.makedirs(OUT + "/fx", exist_ok=True)
def w(p, L): open(p, "w", encoding="utf-8", newline="\n").write("\n".join(L) + "\n")
def dds(n):
    for s in ("", "@br", "@us"):
        im = P.load_dds(n + s + ".dds")
        if im: return im
        for d in ("ui_tex",):
            f = "extracted/%s/%s%s.dds" % (d, n, s)
            if os.path.exists(f): return Image.open(f).convert("RGBA")
def tex(n, mx, out=None):
    im = dds(n)
    if not im: print("sem textura", n); return
    C.write_tex(im, "%s/%s.tex" % (OUT, out or n), mx)
def crop(n, out, u0, v0, u1, v1):
    C.write_tex(dds(n).crop((u0, v0, u1, v1)), "%s/%s.tex" % (OUT, out))
for n in ("water", "wavesurface1", "wavesurface2"): tex(n, 256)
tex("o2_zone", 128); tex("spark43", 32)
for k in ("rain", "snow"):
    for s in ("large", "middle", "small"): tex("map_%s_%s" % (k, s), 400)
crop("ui_game2", "o2_frame", 489, 377, 512, 511); crop("ui_game2", "o2_seg", 470, 376, 489, 387)
crop("mission_04", "dlg_mask", 68, 475, 96, 506); crop("mission_04", "dlg_box", 34, 475, 66, 507)
crop("ui_dungeon00", "obj_box", 179, 75, 205, 97); crop("ui_dungeon_text", "obj_title", 171, 196, 358, 221)

# ---- particulas
WANT = {"WaterImpact", "O2Zone", "Train_Wind_01"}
P.OUT = OUT + "/fx"; P._TEX = None; fx = []; P.tex_index()
for k in list(P._TEX):   # nome pedido pelo KTP -> versao br
    if k.endswith("@br.dds"): P._TEX[k.replace("@br", "")] = P._TEX[k]
for f in P.ktp_files():
    for e in P.parse_ktp(P.rd(f)):
        if e["name"] in WANT or e["name"].startswith("Dun_Mission_") or e["name"].startswith("Dun_Berkas_Heal_Buff"):
            l = P.fx_line(e)
            if l and e["name"] in WANT: l = re.sub(r" burst=\S+", " burst=1", l)   # a engine repete a emissao (weather.h)
            if l and l not in fx: fx.append(l)
w(OUT + "/fx/fx.txt", fx)

# ---- textos
S = _br.br(".str"); SS = _br.br(".strSubject")
clean = lambda s: re.sub(r"#c(?:[0-9A-Fa-f]{6}|X)", "", s, flags=re.I).replace("\r", "").replace("\\n", "\n").strip()
one = lambda s: " ".join(clean(s).split())
def top(p):
    t = T.rd(p); return T.parse(t)[0]
names = set(); titles = set(); rooms = {}
for f in glob.glob("build/game/stages/*/triggers.txt"):
    t = open(f, encoding="utf-8").read(); rooms[os.path.basename(os.path.dirname(f))] = t
    names |= {m for m in re.findall(r"^[ea] dialogue \d+ (\S+) 1$", t, re.M)}
    titles |= {int(m) for m in re.findall(r"^[ea] title \d+ (\d+)", t, re.M)}
D = {}
def g(e, i, d): return e[i] if len(e) > i and isinstance(e[i], (int, float)) else d
qd = top("extracted/script/QuestDialogue.stg"); etc = top("extracted/script/etc.stg")
CONST = {"LEFT": 0, "RIGHT": 1}
CONST.update({k: v for k, v in list(qd.items()) + list(etc.items()) if isinstance(v, (int, float))})
for q in qd.get("dialogue", {"": []})[""]:
    if isinstance(q, dict) and "name" in q: D[str(q["name"])] = q[""]
for k, v in etc.items():
    if isinstance(v, dict) and v.get("") and k not in D: D[k] = v[""]
por = {os.path.basename(p)[:-4] for p in glob.glob("build/game/story/portraits/*.tex")}
out = ["# dlg <nome> / say L|R <retrato> <ms> <min ms> <quem (_ = espaco)> <texto>"]; miss = []; nl = 0; semret = set()
for n in sorted(names):
    if n not in D: miss.append(n); continue
    L = []
    for e in D[n]:
        e = e.get("", []) if isinstance(e, dict) else []
        e = [CONST.get(x, x) if isinstance(x, str) and i < 3 else x for i, x in enumerate(e)]
        if len(e) < 3: continue
        sp = int(g(e, 1, -1)); tid = g(e, 2, None); text = one(S.get(str(int(tid)), "")) if tid is not None else ""
        ms = int(g(e, 4, 0)); mn = int(g(e, 5, ms if ms > 0 else 1)); ms = ms if ms > 0 else 7000
        who = "player" if sp < 0 else (one(S.get(str(sp), "")).replace(" ", "_") or "-"); p = "p%d" % sp
        if sp >= 0 and p not in por: semret.add(sp)
        L.append("say %s %s %d %d %s %s" % ("R" if g(e, 0, 0) == 1 else "L", "-" if sp < 0 else p, ms, mn, who, text)); nl += 1
    if L: out += ["dlg " + n] + L
# retratos que o story_export nao tinha, e o de cada personagem (falas do jogador)
ph = {}
for q in top("extracted/script/DramaPhotoInfo.lua")["DramaPhoto"][""]:
    if isinstance(q, dict) and isinstance(q.get("DRAMA_SPEAKER"), float): ph[int(q["DRAMA_SPEAKER"])] = q
os.makedirs(OUT + "/portraits", exist_ok=True); chars = []
def retrato(sid):
    q = ph.get(sid)
    if sid in por: return True
    im = q and dds(str(q["TEX_NAME"])[:-4])
    if not im: return False
    sx, sy = im.width / 512, im.height / 512
    C.write_tex(im.crop((int(q["TEX_TU1"] * sx), int(q["TEX_TV1"] * sy), int(q["TEX_TU2"] * sx), int(q["TEX_TV2"] * sy))), OUT + "/portraits/p%d.tex" % sid); por.add(sid); return True
por = {int(p[1:]) for p in por}; falta = [s for s in sorted(semret) if not retrato(s)]
for c, nm in enumerate(_br.CHARS):
    for sid in sorted(ph):
        if one(S.get(str(sid), "")).lower() == nm.lower() and retrato(sid): chars.append("char %d p%d %s" % (c, sid, nm)); break
out = [re.sub(r"^(say .) (p\d+)", lambda m: m[1] + (" -" if int(m[2][1:]) in falta else " " + m[2]), l) for l in out]
w(OUT + "/dialogs.txt", out + chars)
w(OUT + "/titles.txt", ["%d %s" % (i, "|".join(x.strip() for x in clean(S.get(str(i), "")).split("\n"))) for i in sorted(titles)])

# ---- desafios relampago
E = {k: int(v) for k, v in re.findall(r"\b(SUBJECT_\w+)\s*=\s*(\d+)", T.rd("extracted/script/Enum.stg"))}
tmp = tempfile.mkdtemp(); subprocess.run([sys.executable, "tools/kom_extract.py", "game_data/Stage/SubjectAction.kom", "--decrypt", "--out", tmp], stdout=subprocess.DEVNULL)
KIND = [("m_iBackAttackCnt", "back"), ("m_iSpecialCnt", "special"), ("m_iDamageHittedCnt", "hit"), ("m_fDamageVolumeCnt", "damage"), ("m_iDieCnt", "die"), ("GetCombo", "combo")]
sj = ["# subj <id> <tipo> <alvo> <segundos, 0 = sem> <buff> <duracao> <item> <qtd> <texto>"]; known = set(); special = 0
for q in top("extracted/script/SubjectTemplate.stg")["SubjectList"][""]:
    i = E.get(q.get("ID")); s = os.path.join(tmp, str(q.get("ACTION_SCRIPT")))
    if i is None or not os.path.exists(s) or "Sample" in s: continue
    t = re.sub(r"--[^\n]*", "", open(s, "rb").read().decode("cp949", "replace")); cnt = re.search(r"_CNT\s*=\s*(\d+)", t); tm = re.search(r"_TIME\s*=\s*(\d+)(?:\s*\*\s*(\d+))?", t)
    kind = next((b for a, b in KIND if a in t), "clear" if tm else None)
    if re.search(r"Lv\d+\.lua$", s) or not kind or (kind != "clear" and not cnt): special += 1; continue
    sec = int(tm[1]) * int(tm[2] or 1) / 55 if tm else 0
    b = next(iter(q.get("Buff", {"": []})[""]), {"": ["-", 0]})[""]; d = next(iter(q.get("Drop", {"": []})[""]), {"": [0, 0, 0, 0]})[""]
    sj.append("subj %d %s %s %g %s %g %d %d %s" % (i, kind, cnt[1] if cnt else 0, sec, str(b[0]).split("SUBJECT_")[-1], b[1], d[0], max(1, d[3]) if d[0] else 0, one(SS.get(str(int(q.get("ID_SIMPLE_DESC", 0))), "")))); known.add(i)
shutil.rmtree(tmp, ignore_errors=True)
w(OUT + "/subjects.txt", sj + ["title " + one(SS.get("0", ""))])

# ---- por sala: clima.txt ao lado do stage.txt
nr = 0
for d, t in rooms.items():
    m = re.match(r"# tools/triggers_export.py: (\S+) stage (\d+)", t); L = []
    if not m or not re.search(r"^[eca] (subject|weather) ", t, re.M): continue
    st = T.stages(m[1].lower())[int(m[2])]; n = 0
    for c in T.num(st, "Category"):
        for k in T.num(st[c], "Trigger"):
            for sec in ("Event", "Condition", "Action"):
                Q = st[c][k].get(sec)
                for f in T.num(Q, "Function") if isinstance(Q, dict) else []:
                    F = Q[f]; ty = int(F.get("FuctionType", 0))
                    if ty == 33:
                        ls = lambda a: [int(x) for x in F.get(a, {"": []})[""] if isinstance(x, float)]
                        it = [(int(x[""][0]), int(x[""][1]) if len(x[""]) > 1 else 100) for x in F.get("Subject", {"": []})[""] if isinstance(x, dict) and x[""]]
                        L.append("subject %d chars=%s lv=%s job=%s ids=%s" % (n, *(",".join(map(str, ls(a))) or "-" for a in ("Con_CharType", "Con_Level", "Con_JobLevel")), ",".join("%d:%d" % x for x in it))); n += 1
                    for p in (F.get("WeatherParticle") or {"": []})[""] if "WeatherParticle" in F else []:
                        # posicao "desenhada" -> mundo: +1 u, +0,5 u
                        if p[""][0] in WANT: L.append("wfx %s %g %g" % (p[""][0], (p[""][1] + 1) * 320, (p[""][2] + .5) * 320))
    if L:
        nr += 1
        for r in ("converted/stages/", "build/game/stages/"):
            if os.path.isdir(r + d): w(r + d + "/clima.txt", ["# tools/clima_export.py"] + L)
shutil.copytree(OUT, "build/game/clima", dirs_exist_ok=True)
print("dialogos", len(names) - len(miss), "falas", nl, "sem fonte", miss, "sem retrato", falta, "retratos novos", len(semret) - len(falta), "chars", len(chars), "titulos", len(titles), "desafios", len(known), "por personagem (fora)", special, "salas", nr, "fx", len(fx))

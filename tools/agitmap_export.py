#!/usr/bin/env python3
"""Casa do jogador (Agit): mapas, objetos, arvore, sons, musica, particulas e animacoes -> converted/agit/ (so arquivos novos) e copia em build/game/agit/.
Uso: python -I tools/agitmap_export.py [data] [fx] [anim] [can]   (sem argumento: tudo). Le game_data (KOM) e converted/agit/*.txt (tools/agit_export.py)."""
import os, re, sys, site, json, shutil, hashlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); sys.path.append(site.getusersitepackages())
import convert as C, kom_extract as K, stage_export as S
from PIL import Image
ROOT = C.ROOT; EX = os.path.join(ROOT, "extracted"); SRC = os.path.join(ROOT, "converted", "agit"); DST = os.path.join(ROOT, "build", "game", "agit"); TMP = os.path.join(ROOT, "build", "tmp_agit")
U = 320
KOMS = {"azit": None, "AgitMap": None, "AgitObject": None, "AzitCommonData": None, "ui": None}
def src(n):   # KOMs ja extraidos ficam em build/ag2_agit/ex; em outra maquina, extrai para build/tmp_agit/ex
    p = os.path.join(ROOT, "build", "ag2_agit", "ex", n)
    if os.path.isdir(p): return p
    p = os.path.join(TMP, "ex", n)
    if not os.path.isdir(p):
        w = {"azit": ["Stage/azit/azit.kom", "Stage/azit.kom"], "AgitMap": ["Texture/AgitMap.kom"], "AgitObject": ["Texture/AgitObject.kom"], "AzitCommonData": ["ResSet/AzitCommonData.kom"], "ui": ["Texture/ui_agit.kom"]}[n]
        for k in w:
            k = os.path.join(ROOT, "game_data", k)
            if os.path.exists(k): K.extract(k, p, decrypt=(n == "azit"))
    return p
def out(*a):
    p = os.path.join(SRC, *a); os.makedirs(os.path.dirname(p), exist_ok=True); return p
def tex(p, o, maxw=512): C.write_tex(Image.open(p).convert("RGBA"), o, maxw)
def strs(n): return json.load(open(os.path.join(EX, n), encoding="utf-8-sig"))
def clean(s): return re.sub(r"\s+", " ", re.sub(r"#c[0-9a-fA-F]{6}|#cX|\\n", " ", s or "")).strip()
def txt(d, i):
    e = d.get(str(i)); return clean(e.get("transResult") or e.get("baseString")) if isinstance(e, dict) else clean(e)

def data():
    az = src("azit"); L = {}
    for ln in open(os.path.join(SRC, "maps.txt"), encoding="utf-8"):
        m = re.match(r"map (\d+) \{\d+,(\S+?),(\d+),(\d+),(\d+)\}", ln)
        if m: L[int(m[1])] = (m[2], int(m[3]), int(m[4]), int(m[5]))
    st = strs("strjson/.str@br.json"); mp = {f.lower(): f for f in os.listdir(src("AgitMap"))}
    idx = ["# gerado por tools/agitmap_export.py: map <n> <arvore tile x> <arvore tile y> <nome>"]
    for n, (lua, tx, ty, sid) in sorted(L.items()):
        t = S.rd(os.path.join(az, lua)); base, layers, parts, _ = S.parse_stage_lua(os.path.join(az, lua)); Wt, Ht = int(base["WORLD_WIDTH"]), int(base["WORLD_HEIGHT"])
        o = ["# gerado por tools/agitmap_export.py (%s). px da engine, y para cima; camada: tela = x - cam*(1-sx)" % lua, "size %d %d" % (Wt * 16, Ht * 16)]
        for lay, part, x, y, *_r in sorted(layers, key=lambda q: (-q[0], q[6])):
            p = parts[part]; f = mp[p["tex"].lower()]; tn = os.path.splitext(f)[0].lower() + ".tex"
            if not os.path.exists(out("tex", tn)): tex(os.path.join(src("AgitMap"), f), out("tex", tn))
            sky = lay == 19; sx = (2 * U - 640) / (Wt * 16 - 640) if sky else 0; sy = (1.5 * U - 480) / (Ht * 16 - 480) if sky else 0
            o.append("layer ../tex/%s %g %g %g %g %g %g" % (tn, x * U, y * U, p["w"] * U, p["h"] * U, 1 - sx if sky else 0, 1 - sy if sky else 0))
        i = t.find("FOOTHOLD_DATA"); V = {"JUST_FOOTHOLD": 0, "NO_JUMP_DOWN": 1, "NO_JUMP_UP": 2, "NO_COME_RIGHT": 4, "NO_COME_LEFT": 8, "DEAD_FOOTHOLD": 16, "NO_ACTION": 32}
        for a, b, c in re.findall(r'\{\s*(\d+),\s*(\d+),\s*([^,"]*?),\s*"', t[i:t.find("\n}", i)]):
            o.append("cell %s %s %d" % (a, b, sum({V[w[4:]] for w in re.findall(r"FHP_\w+", c)})))
        open(out("map%d" % n, "stage.txt"), "w", encoding="utf-8", newline="\n").write("\n".join(o) + "\n"); idx.append("map %d %d %d %s" % (n, tx, ty, txt(st, sid)))
    # objetos
    od = src("AgitObject"); of = {f.lower(): f for f in os.listdir(od)}
    for f in of.values(): tex(os.path.join(od, f), out("obj", os.path.splitext(f)[0].lower() + ".tex"))
    nm, ds = strs("string/.str_ItemName@br.json"), strs("string/.str_ItemDesc@br.json"); pt = {}
    p = os.path.join(ROOT, "build", "ag2_agit", "names.txt")
    if os.path.exists(p):
        for ln in open(p, encoding="utf-8"):
            q = [w.strip() for w in ln.split("|")]; m = re.match(r"(\d{6})\s*(.*)", q[0])
            if m and len(q) >= 2: pt[int(m[1])] = (clean(q[1]), clean(q[2]) if len(q) > 2 else "", "Cash" in m[2])
    B = lambda s: s.strip("{}").split("},{") if s.strip("{}") else []
    ob = ["# o id layer contact stack only sit lie cash w h ntex ; c x y flag ; p <quadro> fx x y ; f fx x y ; s tex x y w h ; n nome ; d descricao. Textura: 20 px por tile"]
    for ln in open(os.path.join(SRC, "objects.txt"), encoding="utf-8"):
        m = re.search(r"ObjectID=(\d+)", ln)
        if not m: continue
        i = int(m[1]); g = lambda k, d=0: int((re.search(r"\b%s=(-?\d+)" % k, ln) or [0, d])[1])
        def lst(k):
            m = re.search(r"\b%s=(\{.*?\})(?=,[A-Z]\w*=|\}$)" % k, ln.strip()); return [[v for v in w.split(",") if v] for w in B(m[1])] if m else []
        tx_ = [w for w in re.search(r"Texture=\{([^}]*)\}", ln)[1].split(",") if w]
        if not tx_ or tx_[0].lower() not in of: continue
        im = Image.open(os.path.join(od, of[tx_[0].lower()])); n = pt.get(i, (str(i), "", False))
        ob.append("o %d %d %d %d %d %d %d %d %d %d %d" % (i, g("LayerNum"), g("Contact"), g("CanStack"), g("OnlyTop"), g("EnableSitDown"), g("EnableLie"), n[2], im.width, im.height, len(tx_)))
        for q in range(len(tx_)): ob.append("t %s.tex" % os.path.splitext(tx_[q])[0].lower())
        ob += ["c %s %s %s" % (a, b, c) for a, b, c in lst("FootHoldData")]; ob += ["p " + " ".join(w) for w in lst("FlowerPotParticle")]; ob += ["f " + " ".join(w) for w in lst("ObjectParticle")]
        for w in lst("Sub2DObject"): q = Image.open(os.path.join(od, of[w[0].lower()])); ob.append("s %s.tex %s %s %d %d" % (os.path.splitext(w[0])[0].lower(), w[1], w[2], q.width, q.height))
        ob += ["n " + n[0], "d " + n[1]]
    open(out("obj.txt"), "w", encoding="utf-8", newline="\n").write("\n".join(ob) + "\n")
    # arvore, especiais, textos
    for ln in open(os.path.join(SRC, "fairytree.txt"), encoding="utf-8"):
        m = re.match(r"tree \d+ \{Level=(\d+),Texture=(\w+)\.dds", ln)
        if not m: continue
        im = Image.open(os.path.join(od, of[m[2].lower() + ".dds"])); idx.append("tree %s %s.tex %d %d" % (m[1], m[2].lower(), im.width, im.height))
        idx += ["fruit %s %s.tex %s %s" % (m[1], a.lower(), b, c) for a, b, c in re.findall(r"\{(\w+Fruit)\.dds,(-?[\d.]+),(-?[\d.]+)\}", ln)]
        idx += ["treefx %s %s %s %s" % (m[1], a, b, c) for a, b, c in re.findall(r"\{(House_\w+),(-?[\d.]+),(-?[\d.]+)\}", ln)]
        g = re.search(r"GaugePos=\{(-?[\d.]+),", ln); idx.append("gauge %s %s" % (m[1], g[1]))
    for ln in open(os.path.join(SRC, "maps.txt"), encoding="utf-8"):
        m = re.match(r"(Jump|Dice|Flag)ObjectList \d+ \{ObjectID=(\d+)(.*)ActionParticle=\{([^}]*)\}", ln)
        if m: jy = re.search(r"JumpY=([\d.]+)", m[3]); be = re.search(r"BasicEffectNum=(\d+)", m[3]); idx.append("special %s %s %s %s %s" % (m[1].lower(), m[2], jy[1] if jy else 0, be[1] if be else 0, " ".join(m[4].split(","))))
    for ln in open(os.path.join(SRC, "npc.txt"), encoding="utf-8"):
        m = re.match(r"npc (\d+) \{Index=\d+,StringID=(\d+),MotionMan=\{(.*?)\}\},MotionGirl=\{(.*)", ln)
        if m: f = lambda s: re.findall(r"([\w]+)\.frm", s); a, b = f(m[3]), f(m[4]); idx.append("npc %s %s %s %s" % (m[1], ",".join(a).lower(), ",".join(b).lower(), txt(st, m[2])))
    br = open(os.path.join(SRC, "brownie.txt"), encoding="utf-8").read()
    for g in re.findall(r"GreetingIndex=(\d+),FaceInfo=\{(.*?)\}\}", br):
        for a, b in re.findall(r"\{?(\d+),(\d+)", g[1]): idx.append("greet %s %s" % (g[0], txt(st, b)))
    for q, a in ((8862, 8865), (8863, 8866), (8864, 8867)): idx.append("ask %s|%s" % (txt(st, q), txt(st, a)))
    idx += ["intro " + txt(st, i) for i in (8924, 8926, 8928, 8929, 8930, 8932, 8934, 8935)]
    for i in (8947, 8948, 8949, 8950, 8951, 8952, 8954, 9139, 9140, 9196, 9285, 8859): idx.append("str %d %s" % (i, txt(st, i)))
    open(out("agit.txt"), "w", encoding="utf-8", newline="\n").write("\n".join(idx) + "\n")
    ui = src("ui"); tex(os.path.join(ui, "azit_01.dds"), out("ui", "azit_01.tex")); tex(os.path.join(ui, "azit_02.dds"), out("ui", "azit_02.tex")); tex(os.path.join(ui, "azit_text_01@br.dds"), out("ui", "azit_text.tex"))
    want = {("asnd_%s.wav" % n).lower() for n in "ObjectSelect ObjectSet ObjectSetFail MooPlant MooGuage MooGuagePerfect MooGuageGood TreeWater TreeFruit TrainingCenter".split()} | {"dice.wav", "jumpobject.wav"}
    for d in sorted(os.listdir(os.path.join(EX, "sound"))):
        for f in os.listdir(os.path.join(EX, "sound", d)):
            if f.lower() in want and not os.path.exists(out("snd", f.lower())): shutil.copy2(os.path.join(EX, "sound", d, f), out("snd", f.lower()))
    shutil.copy2(os.path.join(ROOT, "game_data", "Music", "TAzit_Swing.mp3"), out("snd", "tazit_swing.mp3"))
    print("mapas", len(L), "objetos", sum(l.startswith("o ") for l in ob), "sem nome", [l for l in ob if re.match(r"n \d{6}$", l)])

def fx():
    import particles_export as P
    P.OUT = out("fx", "x")[:-2]; o = []; bad = []
    for p in P.ktp_files():
        if "agit" not in os.path.basename(p).lower(): continue
        for e in P.parse_ktp(P.rd(p)):
            ln = P.fx_line(e)
            if ln: o.append(ln)
            else: bad.append(e["name"])
    open(os.path.join(P.OUT, "fx.txt"), "w", encoding="utf-8", newline="\n").write("\n".join(o) + "\n"); print("fx", len(o), "sem textura", bad)

MEN = {3, 4, 5, 7, 8, 10, 11, 13, 15, 18, 19}
def anim():
    import moves_export as M, chars_export as CE
    cd = src("AzitCommonData"); fs = {f[:-4].lower(): f for f in os.listdir(cd) if f.endswith(".frm")}
    both = ["3212", "npc_otl"]; man = ["3208", "3210", "3213", "3272", "3275", "3270"] + [f for f in fs if f.endswith("_man") or f.startswith("break_man") or "_man_" in f]; girl = ["3209", "3211", "3214", "3273", "3276", "3271"] + [f for f in fs if f.endswith("_girl") or f.startswith("break_girl")]
    names = sorted(fs); n2i0 = M.enum(); base = 900000; raw = CE.motion_bytes
    M.enum = lambda: {**n2i0, **{"MID_" + n.upper(): base + i for i, n in enumerate(names)}}
    CE.motion_bytes = lambda mid: open(os.path.join(cd, fs[names[mid - base]]), "rb").read() if mid >= base else raw(mid)
    skip = ("broom",)
    M.sel_motions = lambda c, j, T, n2i: {"MID_" + n.upper(): dict(cat="other", roles=[]) for n in dict.fromkeys(both + (man if c in MEN else girl)) if n in fs and not any(s in n for s in skip)}
    shutil.rmtree(os.path.join(TMP, "mv"), ignore_errors=True); os.makedirs(os.path.join(TMP, "mv")); M.OUT = os.path.join(TMP, "mv"); H = {}; ix = []; os.makedirs(out("anim", "x")[:-2], exist_ok=True)
    for tag in sorted((d for d in os.listdir(os.path.join(ROOT, "converted", "moves")) if re.match(r"\d+(_\d+)?$", d)), key=lambda t: [int(x) for x in t.split("_")]):
        c, _, j = tag.partition("_"); M._POOL = {}
        try: M.export_one(int(c), int(j or 0))
        except Exception as e: print(tag, repr(e))
        d = os.path.join(M.OUT, tag)
        for f in sorted(os.listdir(d)) if os.path.isdir(d) else []:
            if not f.endswith(".bin"): continue
            b = open(os.path.join(d, f), "rb").read(); h = hashlib.sha1(b).hexdigest()[:12]
            if h not in H: H[h] = 1; open(out("anim", h + ".bin"), "wb").write(b)
            ix.append("%s %s %s.bin" % (tag, f[:-4], h))
        shutil.rmtree(d, ignore_errors=True)
    open(out("anim", "index.txt"), "w", encoding="utf-8", newline="\n").write("\n".join(ix) + "\n"); print("anim: %d usos, %d arquivos" % (len(ix), len(H)))

def can():
    """regador (malha com animacao propria, mesmos quadros de 3210/3211/3212)"""
    cd = src("AzitCommonData"); C.OUT = out("can", "x")[:-2]; C.ALL_BONES = True; C.MAXDIFF = 99
    r = C.build([(os.path.join(cd, "watering_can.p3m"), 0, 1)], [(os.path.join(cd, "warerring_can_%s.frm" % k), "can_%s.bin" % k.lower()) for k in "ABC"], "can"); tex(os.path.join(cd, "watering_can.dds"), out("can", "can.tex"))
    q = [f for f in sorted(os.listdir(cd)) if f.startswith("NPC_broom") and f.endswith(".frm")]; C.build([(os.path.join(cd, "broom.p3m"), 0, 1)], [(os.path.join(cd, f), f[:-4].lower() + ".bin") for f in q], "broom"); tex(os.path.join(cd, "broom.dds"), out("can", "broom.tex")); print("regador", r["nverts"], r["nbones"], r["info"])

if __name__ == "__main__":
    a = sys.argv[1:] or ["data", "fx", "anim", "can"]
    for k in a: {"data": data, "fx": fx, "anim": anim, "can": can}[k]()
    shutil.rmtree(TMP, ignore_errors=True); shutil.copytree(SRC, DST, dirs_exist_ok=True)

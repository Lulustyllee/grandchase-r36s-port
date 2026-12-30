#!/usr/bin/env python3
"""Montarias (EmbarkTemplate) e objetos de fase -> converted/{mounts,gobj}/ + copia em build/game/{mounts,gobj}/. So le os arquivos do usuario.
Uso: python tools/mounts_export.py      (pode repetir; so escreve nessas pastas e, se ainda nao existirem, os .wav em sound/cs)
mounts/  heli|bunker|bunkgun|relic .bin/.tex + <nome>_<acao>.bin (GCM1/GCT1/GCA2, todos os ossos: osso = no do jogo)
         gun.bin/gun_anim.bin (arma do bunker na mao), m<id>.rot = movimento comum do personagem em rotacoes locais (ver ROT)
         bars.txt + bar_*.tex (barras), fx.txt (particulas), dmgobj.txt (objetos de ataque que faltavam), snd.txt (id arquivo)
gobj/    base<n>.tex (base de trampolim 0, teleporte 1, portal 2+), arrow<n>.tex, rail_*.tex, fx.txt, bases.txt (modo do jogo -> base)
ROT      'GCR1' u32 nf, u32 nb, f32 fps; por quadro: f32 altura da raiz, nb x 9 f32 (rotacao local ja transposta, linha a linha)"""
import subprocess, sys
import os, re, shutil, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.argv = sys.argv[:1]
import convert as C, dmgobj_export as D, chars_export as CE
from PIL import Image
PE = D.PE; ROOT = C.ROOT; TMP = os.path.join(ROOT, "extracted", "_mounts"); MO = os.path.join(ROOT, "converted", "mounts"); GO = os.path.join(ROOT, "converted", "gobj")
GAME = os.path.join(ROOT, "build", "game"); PX = 320.0
def grab(kom, pat, sub):
    d = os.path.join(TMP, sub)
    subprocess.run([sys.executable, os.path.join(ROOT, 'tools', 'kom_extract.py'), os.path.join(ROOT, 'game_data', kom), '--only', pat, '--out', d], stdout=subprocess.DEVNULL); return d
def tex(src, dst, mw=256): return C.write_tex(Image.open(src), dst, mw)
def models():
    C.ALL_BONES = True; C.OUT = MO; C.MAXDIFF = 99
    h = grab("ResSet/DunRaCanyon.kom", "^EM_Helicopter", "heli"); b = grab("ResSet/DunDesert.kom", "Bunker", "bunker"); r = grab("ResSet/DunPyramid.kom", "OsirisRelic", "relic")
    A = lambda d, pre, n, L: [(os.path.join(d, "%s_f_%s.frm" % (pre, a)), "%s_%s.bin" % (n, o)) for a, o in L]
    C.build([(h + "/EM_Helicopter_p_body.p3m", 0, 1)], A(h, "EM_Helicopter", "heli", [("Wait", "wait"), ("CharWait", "cwait"), ("CharLeftRight", "cmove"), ("CharUp", "cup"), ("CharDown", "cdown"), ("Down", "down"), ("Die", "die")]), "heli")
    bl = [("WaitOn", "wait"), ("WaitOff", "cwait"), ("Die", "die")]
    C.build([(b + "/Mon_Bunker_p_body.p3m", 0, 1)], A(b, "Mon_Bunker", "bunker", bl), "bunker"); C.build([(b + "/Mon_Bunker_p_weapon.p3m", 0, 1)], [], "bunkgun")
    C.build([(b + "/Char_Bunker_p_weapon.p3m", 0, 1)], [(b + "/Char_Bunker_f_weapon.frm", "gun_anim.bin")], "gun")
    C.build([(r + "/Mon_OsirisRelic_p_Body.p3m", 0, 1)], A(r, "Mon_OsirisRelic", "relic", [("GetOffWait", "wait"), ("GetOn", "on"), ("GetOnWait", "cwait"), ("Move", "move"), ("Jump_Up", "jup"), ("Jump_Down", "jdown"), ("Jump_Landing", "jland"),
        ("Attack01", "atk1"), ("Attack02", "atk2"), ("Attack02Ready", "ready"), ("Die", "die")]), "relic")
    tex(h + "/EM_Helicopter_p_body.dds", MO + "/heli.tex"); tex(b + "/Mon_Bunker_p_body.dds", MO + "/bunker.tex"); tex(b + "/Mon_Bunker_p_weapon.dds", MO + "/bunkgun.tex"); tex(r + "/Mon_OsirisRelic_p_Body.dds", MO + "/relic.tex")
    m = grab("ResSet/Char_Common.kom", "^39(0[456]|2[567]|5[5678])", "motion")
    for i in (3904, 3905, 3906, 3925, 3926, 3927, 3955, 3956, 3957, 3958):
        nf, nb, fr = C.parse_frm("%s/%d.frm" % (m, i))
        with open(MO + "/m%d.rot" % i, "wb") as o:
            o.write(b"GCR1" + struct.pack("<IIf", nf, nb, 55.0))
            for _a, h0, R in fr:
                o.write(struct.pack("<f", h0))
                for q in R: q = C._tr(q); o.write(struct.pack("<9f", *q[0], *q[1], *q[2]))
    return r
def bars():
    u = grab("Texture/ui4.kom", "^ui_dungeon(00|_text@br)[.]", "ui"); a = Image.open(u + "/ui_dungeon00.dds").convert("RGBA"); t = Image.open(u + "/ui_dungeon_text@br.dds").convert("RGBA")
    # recortes (UV dos proprios scripts): fundo da barra, fundo da recarga, azul, vermelho, trava, icone de subir
    for n, im, q in (("back", t, (168, 140, 364, 189)), ("upback", t, (168, 140, 364, 163)), ("blue", a, (136, 10, 294, 17)), ("red", a, (136, 3, 294, 9)), ("lock", a, (136, 19, 159, 42)), ("up", t, (67, 142, 116, 186))):
        c = im.crop(q); C.write_tex(c, MO + "/bar_%s.tex" % n)
def fxfile(names, dst):
    miss = []; L = ["# gerado por tools/mounts_export.py (mesmo formato de fx/fx.txt)"]
    PE.OUT = os.path.join(TMP, "_fxt"); os.makedirs(PE.OUT, exist_ok=True)
    for n in sorted(names):
        if n not in D.SEQ: miss.append(n); continue
        for e in D.SEQ[n]:
            l = PE.fx_line(e)
            if not l: miss.append(n + "(textura %s)" % e.get("texture")); continue
            t = re.search(r" tex=(\S+)", l)[1]
            if os.path.exists(os.path.join(GAME, "fx", t)): l = l.replace(" tex=" + t, " tex=../fx/" + t)
            else: shutil.copy(os.path.join(PE.OUT, t), os.path.join(dst, t))
            L.append(l)
    open(os.path.join(dst, "fx.txt"), "w", newline="\n").write("\n".join(L) + "\n"); print(os.path.basename(dst), "particulas", len(L) - 1, "ausentes", miss)
    return miss
def known():
    s = set()
    for f in ("fx.txt", "dmgfx.txt", "sysfx.txt", "statfx.txt"):
        p = os.path.join(GAME, "fx", f)
        if os.path.exists(p): s |= {l.split(" ", 2)[1] for l in open(p, encoding="utf-8", errors="replace") if l.startswith("fx ")}
    return s
DTS = ["DT_DESERT_CHAR_BUNKER_ARROW", "DT_DESERT_CHAR_BUNKER_FIREARROW", "DT_RACANYON_AIRPLANE_ATTACK01", "DT_RACANYON_AIRPLANE_ATTACK02_SHOT", "DT_PYRAMID_PO_ATTACK01", "DT_PYRAMID_PO_ATTACK02_BIG", "DT_PYRAMID_PO_ATTACK02_BIG_R", "DT_PYRAMID_PO_ATTACK02_SMALL", "DT_PYRAMID_PO_ATTACK02_SMALL_R"]
def dmgobjs():
    """objetos de ataque ausentes de fx/dmgobj.txt. Em ISANGLE_MOVE o original usa x = 0.1 * raio (raio = |START_LOCATE|) e y = START_LOCATE_Y - 0.02 [exe]"""
    td = os.path.join(TMP, "_dob"); os.makedirs(td + "/fx/mesh", exist_ok=True); D.OUTS[:] = [td]
    have = {l.split(" ", 2)[1] for l in open(os.path.join(GAME, "fx", "dmgobj.txt"), encoding="utf-8") if l.startswith("obj ")}
    D.X.idx_init()
    for n in DTS:
        if n in D.N2ID: D.emit(D.N2ID[n])
        else: print("sem DT", n)
    out = []
    for n, o in D.ORDERD:
        if n in have: continue
        r = D.res(D.N2ID[n])
        if D.flag(r, "ISANGLE_MOVE"):
            x, y = D.num(r, "START_LOCATE_X"), D.num(r, "START_LOCATE_Y"); R = (x * x + y * y) ** .5
            o[0] = re.sub(r" y=\S+", " y=%s" % D.fl((y - 0.02) * PX), re.sub(r" x=\S+", " x=%s" % D.fl(0.1 * R * PX), o[0], count=1), count=1)
        t = re.search(r" tex=(\S+)", o[0])
        if t and not os.path.exists(os.path.join(GAME, "fx", t[1])): shutil.copy(os.path.join(td, "fx", t[1]), MO); o[0] = o[0].replace(" tex=" + t[1], " tex=../mounts/" + t[1])
        if " mesh=" in o[0]: print("malha nova em", n)
        out += o
    open(MO + "/dmgobj.txt", "w", newline="\n").write("\n".join(out) + "\n"); print("objetos novos:", [l.split()[1] for l in out if l.startswith("obj ")])
    return {l.split()[3] for l in out if l.startswith("objp ")}
# modo do jogo -> quadro de "GameObjectBase" (criador de portoes do executavel); os demais usam 2
BASE = {}
for ms, b in (((7, 0x27, 0x2c, 0x31, 0x48), 2), ((8,), 4), ((9, 0x4a), 3), ((10,), 5), ((0xb, 0x3b), 6), ((0xc,), 7), ((0xd,), 8), ((0xe,), 9), ((0xf,), 10), ((0x10,), 11), ((0x11, 0x37), 12), ((0x12,), 13), ((0x13, 0x51, 0x52, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59), 14),
              ((0x14,), 15), ((0x15, 0x2a, 0x2d, 0x3f), 16), ((0x16,), 17), ((0x17,), 18), ((0x18,), 19), ((0x19,), 20), ((0x1a,), 21), ((0x1b,), 24), ((0x1e, 0x38), 26), ((0x24,), 6), ((0x28,), 22), ((0x29, 0x39), 27), ((0x2b,), 28), ((0x2e,), 31), ((0x2f,), 29),
              ((0x30,), 30), ((0x32, 0x3c), 32), ((0x3a,), 33), ((0x3d,), 35), ((0x3e,), 36), ((0x43, 0x45, 0x46), 38), ((0x47,), 39), ((0x49,), 40)):
    for m in ms: BASE[m] = b
THINGS = tuple("%s_Integer_%s_0%d" % (e, k, i) for e in ("Circulation", "Tuning", "Ruin", "Fire", "Life") for k, n in (("Effect", 2), ("Run", 6)) for i in range(1, n + 1)) + \
    tuple("%s_%s0%d" % (g, k, i) for g in ("Golem_Gem", "IGolem_Gem", "FGolem_Gem", "Demoncore", "Demoncore2nd") for k in ("", "Run_", "Boom_") for i in range(1, 9))
def gobj():
    d = grab("Texture/anim/mapanim3.kom", "^(base|mapRail)", "base"); grab("Texture/anim/mapanim0.kom", "^Potal", "base"); have = set()
    for f in sorted(os.listdir(d)):
        m = re.match(r"(base|PotalArrow|mapRail_Long|mapRail_Short)(\d+)\.dds$", f)
        if not m: continue
        n = {"base": "base", "PotalArrow": "arrow", "mapRail_Long": "rail_long", "mapRail_Short": "rail_short"}[m[1]] + m[2]
        im = Image.open(os.path.join(d, f)); im = C.write_tex(im, os.path.join(GO, n + ".tex"), 256); have.add(n)
    for k, o in (("ResSet/Hero1.kom", "monbuff_base"), ("ResSet/Hero1.kom", "demoncore_base"), ("ResSet/Hero2.kom", "demoncore_base_1"), ("Texture/particle/particle3.kom", "base_jungsu")):   # bases da gema, do nucleo e da essencia
        d = grab(k, "^%s\\.dds$" % o, "base2"); C.write_tex(Image.open(os.path.join(d, next(x for x in os.listdir(d) if x.lower() == o + ".dds"))), os.path.join(GO, o + ".tex"), 256)
    dn = os.path.join(GAME, "stages", "dungnames.txt"); L = ["# dungeon base (quadro de GameObjectBase escolhido pelo modo do jogo no executavel; 0 = trampolim, 1 = teleporte)"]; nob = []
    for l in open(dn, encoding="utf-8", errors="replace"):
        q = l.split()
        if len(q) < 2 or not q[0].isdigit(): continue
        b = BASE.get(int(q[0]), 2)
        if "base%d" % b not in have: nob.append((q[1], b)); continue
        L.append("%s %d" % (q[1], b))
    open(GO + "/bases.txt", "w", newline="\n").write("\n".join(L) + "\n"); print("bases", len(L) - 1, "quadro ausente nos arquivos:", nob)
def sounds(rel):
    L = []
    s = CE.rd(os.path.join(CE.EX, "script", "sound.stg")); T = dict(re.findall(r'ID\s*=\s*"(\w+)"\s*,\s*FILENAME\s*=\s*"([^"]+)"', s))
    for i in range(978024, 978035):
        f = T.get(str(i), ""); src = next((os.path.join(rel, x) for x in os.listdir(rel) if x.lower() == f.lower()), None)
        if not src: print("sem som", i, f); continue
        L.append("%d %s" % (i, f.lower()))
        for o in (os.path.join(ROOT, "converted"), GAME):
            p = os.path.join(o, "sound", "cs", f.lower())
            if not os.path.exists(p): shutil.copy(src, p)
    open(MO + "/snd.txt", "w", newline="\n").write("\n".join(L) + "\n"); print("sons", len(L))
if __name__ == "__main__":
    for d in (MO, GO): shutil.rmtree(d, ignore_errors=True); os.makedirs(d)
    rel = models(); bars(); kn = known(); need = dmgobjs()
    for f in os.listdir(os.path.join(CE.EX, "embark")) if os.path.isdir(os.path.join(CE.EX, "embark")) else []:
        if re.search(r"(AirPlane|DesertBunker|Osirisrelic)", f, re.I) and not re.search("Combat|Drama", f): need |= set(re.findall(r'"((?:Dun_|Cursor_|\w*Shot)\w+)"', CE.rd(os.path.join(CE.EX, "embark", f))))
    for f in os.listdir(CE.CS):
        if f.startswith("Em_"): need |= set(re.findall(r'Particle\w*\(\s*"([^"]+)"', CE.rd(os.path.join(CE.CS, f))))
    fxfile({n for n in need if n not in kn}, MO); sounds(rel); gobj()
    fxfile([n for n in ("Jump_Zone01", "Jump_Zone02", "Jump_Zone03", "Jump_Zone_effect01", "Jump_Zone_effect02", "cursor01", "cursor02", "cursor03", "Mari03_Portal_Effect_01", "Mari03_Portal_Effect_02", "Mari03_Portal_Effect_03", "Portal_Zone_Effect01", "Portal_Zone_Effect02", "Cursor_Z_01", "Cursor_Z_02") + THINGS if n not in kn], GO)
    for d in (MO, GO):
        t = os.path.join(GAME, os.path.basename(d)); shutil.rmtree(t, ignore_errors=True); shutil.copytree(d, t)
        print(t, sum(os.path.getsize(os.path.join(t, f)) for f in os.listdir(t)) >> 10, "KB")

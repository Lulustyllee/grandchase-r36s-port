#!/usr/bin/env python3
"""Pecas de sistema da fase -> converted/hudx e converted/fx/sysfx.txt (tudo lido dos arquivos do usuario).
rank/combo/DOUBLE/GET!!, balao '!', poeira do dash, portal (footstage + Portal_Zone*), moedas, caixas e cartas de drop.
Uso: python tools/sysfx_export.py"""
import subprocess, sys
import math, os, sys, struct
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import convert as C, particles_export as P, kom_extract as K
from PIL import Image
OUT = os.path.join(C.ROOT, "converted", "hudx"); TMP = os.path.join(C.ROOT, "extracted", "_sysfx")
def grab(kom, pat):
    d = os.path.join(TMP, os.path.basename(kom)[:-4])
    subprocess.run([sys.executable, os.path.join(C.ROOT, 'tools', 'kom_extract.py'), os.path.join(C.ROOT, 'game_data', kom), '--only', pat, '--out', d], stdout=subprocess.DEVNULL); return d
SEQ = ["Portal_Zone%02d" % i for i in range(1, 7)] + ["Portal_Zone_Effect01", "Portal_Zone_Effect02", "Goblin_Shock_01", "Goblin_Shock_02", "Ppazik", "Dice_Item_Get_01",
       "Get_GP_Effect_01", "Get_GP_Effect_02", "Dash_Dust_01", "arrow_right01", "arrow_left01", "arrow_up01", "arrow_down01", "cursor04", "P001", "P002", "smog"]
TILT = {"Portal_Zone01": 0.174, "Portal_Zone02": 0.766}       # rotate X do original: achata o quad (cos)
def main():
    os.makedirs(OUT, exist_ok=True); os.makedirs(TMP, exist_ok=True)
    seqs = {}
    for p in P.ktp_files():
        for e in P.parse_ktp(P.rd(p)): seqs.setdefault(e["name"], []).append(e)
    L = ["# gerado por tools/sysfx_export.py (mesmo formato de fx.txt)"]
    for n in SEQ:
        if n not in seqs: print("sem sequencia", n); continue
        for e in seqs[n][:1]:
            ln = P.fx_line(e)
            if not ln: print("sem textura", n); continue
            if n in TILT:
                k = TILT[n]; w = [t for t in ln.split() if t.startswith("skeys=")]; s0 = [t for t in ln.split() if t.startswith("scale0=")][0][7:]
                src = w[0][6:] if w else "0:%s,1:%s" % (s0, s0)
                hk = ",".join("%s:%.4g" % (a.split(":")[0], float(a.split(":")[1]) * k) for a in src.split(","))
                ln = " ".join([t for t in ln.split() if not t.startswith(("hkeys=", "rot"))] + ["rot=0", "rotr=0", "rot1=0", "hkeys=" + hk])
            L.append(ln)
    open(os.path.join(C.ROOT, "converted", "fx", "sysfx.txt"), "w").write("\n".join(L) + "\n")
    T = {}
    d = grab("Texture/ui4.kom", "^Rank_(Show|Back)"); T["rank"] = d + "/Rank_Show.dds"; T["rankback"] = d + "/Rank_Back.dds"
    d = grab("Texture/special0.kom", "^Special1[0-2]"); T["critical"] = d + "/Special10.dds"; T["counter"] = d + "/Special11.dds"; T["double"] = d + "/Special12.dds"
    d = grab("Texture/special2.kom", "^special18[23]"); T["aerial"] = d + "/special182.dds"; T["back"] = d + "/special183.dds"
    d = grab("Texture/ui_seasson2.kom", "^dungeon@br"); T["dungeon"] = d + "/dungeon@br.dds"
    d = grab("Texture/ui3.kom", "^mission_04"); T["mission04"] = d + "/mission_04.dds"
    d = grab("Texture/texture00.kom", "^(letter|energybar|energybarback)[.]"); T["letter"] = d + "/letter.dds"; T["enbar"] = d + "/energybar.dds"; T["enback"] = d + "/energybarback.dds"
    for k, p in T.items():
        q = next((os.path.join(os.path.dirname(p), f) for f in (os.listdir(os.path.dirname(p)) if os.path.isdir(os.path.dirname(p)) else []) if f.lower() == os.path.basename(p).lower()), None)
        if not q: print("sem", p); continue
        im = C.write_tex(Image.open(q), os.path.join(OUT, k + ".tex")); print(k, im.size)
    C.OUT = OUT; b = grab("ResSet/DropBox.kom", ".*"); e = grab("Model/etc.kom", "^footstage"); t = grab("Texture/texture00.kom", "^footstage")
    C.build([(b + "/Gp.p3m", 0, 1)], [(b + "/Gp.frm", "coin_anim.bin")], "coin")
    C.build([(b + "/drop_item_box.p3m", 0, 1)], [(b + "/drop_item_box.frm", "box_anim.bin")], "box")
    C.build([(b + "/Monster_Card.p3m", 0, 1)], [(b + "/Monster_Card.frm", "card_anim.bin")], "card")
    m = C.parse_p3m(e + "/footstage.p3m"); k, q = math.cos(math.radians(8)), math.sin(math.radians(8)); I = ((1, 0, 0), (0, k, q), (0, -q, k)); C.build([(e + "/footstage.p3m", 0, 1)], [], "stand")
    par, off = C.skeleton(m); W = C.pose_world(par, off, (0, 0.0, [I] * m["nn"])); used = sorted({v[5] for v in m["V"]})
    with open(os.path.join(OUT, "stand_anim.bin"), "wb") as fo:
        fo.write(b"GCA2" + struct.pack("<IIf", 1, len(used), 55.0))
        for q in used: r, tt = W[q]; fo.write(struct.pack("<12f", *r[0], tt[0], *r[1], tt[1], *r[2], tt[2]))
    for n, f in [("coin_gold", "Gp_Gold"), ("coin_silver", "Gp_Silver"), ("box_weapon", "Item_Weapon_N"), ("box_defence", "Item_Defence_N"), ("box_acc", "Item_Accessory_N"), ("box_etc", "Item_ETC_N"), ("card_n", "Monster_Card_N")]:
        C.write_tex(Image.open(b + "/" + f + ".dds"), os.path.join(OUT, n + ".tex"), 128)
    from PIL import ImageDraw
    ci = Image.open(b + "/Gp_Gold.dds").convert("RGBA").crop((21, 15, 118, 112)); ms = Image.new("L", ci.size, 0); ImageDraw.Draw(ms).ellipse((0, 0, 96, 96), fill=255); ci.putalpha(ms); C.write_tex(ci.resize((32, 32), Image.LANCZOS), os.path.join(OUT, "coinico.tex"))
    C.write_tex(Image.open(t + "/footstage.dds"), os.path.join(OUT, "stand.tex"), 256)
    for n in ("coin", "box", "card", "stand"):
        d = open(os.path.join(OUT, n + ".bin"), "rb").read(); nv = struct.unpack_from("<I", d, 4)[0]; a = open(os.path.join(OUT, n + "_anim.bin"), "rb").read(); nf, nb = struct.unpack_from("<II", a, 4)
        P0 = []
        for i in range(nv):
            x, y, z, u, v, bo, _ = struct.unpack_from("<5fBB", d, 16 + 22 * i); M = struct.unpack_from("<12f", a, 16 + 48 * bo); P0.append([M[r * 4] * x + M[r * 4 + 1] * y + M[r * 4 + 2] * z + M[r * 4 + 3] for r in range(3)])
        print(n, "verts", nv, "ossos", nb, "frames", nf, "bbox", [("%.2f" % min(q[k] for q in P0), "%.2f" % max(q[k] for q in P0)) for k in range(3)])
main()

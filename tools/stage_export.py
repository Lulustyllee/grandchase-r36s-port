#!/usr/bin/env python3
"""Exporta uma fase do Grand Chase (Floresta dos Elfos, stage 0 da dungeon_elvenforest_1) para converted/stage/.
Uso: python -I tools/stage_export.py [stage_num=0]
Pre-requisitos (extraidos com --decrypt): extracted/fan_map (Stage/Fan_Map/fan_map.kom), extracted/_tmp_tex
(Texture/Dun_Bermesiah_1-7.kom: elvenforest_00_0*.dds), extracted/fight3 (sky0.dds), extracted/DunRefectoring (orc),
extracted/script (MonsterTemplate.stg). Formato: docs/formatos.md (secao Fase)."""
import os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import convert as C
from PIL import Image, ImageDraw

ROOT = C.ROOT; EX = C.EX
OUT = os.path.join(ROOT, "converted", "stage")
TILE = 16.0            # px de editor por tile de foothold (960 = 60 tiles)
UNIT = 960.0 / 4.5     # px de editor por "unidade de mundo" do GC (1.5 un = 320 px = 512 px de textura)
STAGE_SCRIPT_DIR = os.path.join(EX, "fan_map")


def rd(p): return open(p, "rb").read().decode("cp949", "replace")


def parse_stage_lua(path):
    t = rd(path)
    base = dict(re.findall(r"(WORLD_WIDTH|WORLD_HEIGHT|LAYERTOTAL|GAMEPLAYLAYER)\s*=\s*(\d+)", t))
    layers = []
    i = t.find("LAYER_DATA"); j = t.find("LAYER_SIZE_DATA")
    for m in re.finditer(r"LAYER(\d+)\s*=\s*\{(.*?)\n\t\}", t[i:j], re.S):
        for p in re.finditer(r'PARTNAME\s*=\s*"([^"]+)",\s*LAYER_X\s*=\s*([-\d.]+),\s*LAYER_Y\s*=\s*([-\d.]+),\s*(?:SCROLL_X\s*=\s*([-\d.]+),\s*SCROLL_Y\s*=\s*([-\d.]+),\s*)?Z_ORDER\s*=\s*(\d+)', m.group(2)):
            layers.append((int(m.group(1)), p.group(1), float(p.group(2)), float(p.group(3)), float(p.group(4) or 0), float(p.group(5) or 0), int(p.group(6))))
    parts = {}
    srcs = t
    for cat in re.findall(r'"(Category_\w+)"', t[:t.find("LAYER_DATA")]):
        srcs += "\n" + rd(os.path.join(os.path.dirname(path), cat))
    for m in re.finditer(r"AddLayerParts\{(.*?)\}", srcs, re.S):
        b = m.group(1)
        g = lambda k: re.search(k + r'\s*=\s*"?([^",\n]+)"?', b).group(1).strip()
        parts[g("PARTNAME")] = dict(tex=g("TEX_NAME"), w=float(g("PARTS_WIDTH")), h=float(g("PARTS_HEIGHT")))
    i = t.find("FOOTHOLD_DATA"); j = t.find("\n}", i)
    fh = []
    for a, b, c in re.findall(r'\{\s*(\d+),\s*(\d+),\s*([^,]*?),\s*"', t[i:j]):
        f = 1 if "NO_JUMP_DOWN" in c else 0
        fh.append((int(a), int(b), f))
    return base, layers, parts, fh


def platforms(fh):
    """Funde tiles vizinhos (mesma linha, mesmo tipo) em segmentos horizontais. y = topo do tile."""
    rows = {}
    for x, y, f in fh: rows.setdefault((y, f), []).append(x)
    out = []
    for (y, f), xs in rows.items():
        xs.sort(); s = p = xs[0]
        for x in xs[1:] + [None]:
            if x is not None and x == p + 1: p = x; continue
            out.append((s * TILE, (y + 1) * TILE, (p + 1) * TILE, (y + 1) * TILE, "solido" if f else "atravessavel"))
            if x is not None: s = p = x
    return sorted(out, key=lambda a: (a[4], a[1], a[0]))


def parse_dungeon_stage(path, n):
    t = rd(path)
    i = t.find("\tstage%d =" % n); j = t.find("\tstage%d =" % (n + 1), i + 1)
    s = t[i:j if j > 0 else len(t)]
    m = re.search(r'StageMap\s*=\s*"([^"]+)"', s)
    spawns, ppos, gate = [], {}, None
    for tr in re.finditer(r'TriggerName\s*=\s*"([^"]*)"', s): pass
    for m2 in re.finditer(r'FuctionName\s*=\s*"(\w+)"(.*?)\n\t\t\t\t\t\},', s, re.S):
        nm, b = m2.group(1), m2.group(2)
        g = lambda k, d=None: (re.search(r'\b' + k + r'\s*=\s*(-?[\d.]+)', b) or [None, d])[1]
        if nm == "TGMonsterGenerater":
            spawns.append((int(g("Type")), float(g("EntranceX")), float(g("EntranceY")), int(g("Right", 0)), int(g("Level", 0))))
        elif nm == "TGPlayerPosition":
            ppos[int(g("PlayerIndex"))] = (float(g("EntranceX")), float(g("EntranceY")), int(g("Right", 1)))
        elif nm == "TGGateObjectGennerater":
            gate = (float(g("EntranceX")), float(g("EntranceY")))
    return m.group(1), spawns, ppos, gate


def main():
    n = int(sys.argv[1]) if len(sys.argv) > 1 else 0
    os.makedirs(OUT, exist_ok=True)
    stage_lua, spawns, ppos, gate = parse_dungeon_stage(os.path.join(STAGE_SCRIPT_DIR, "dungeon_elvenforest_1.stg"), n)
    base, layers, parts, fh = parse_stage_lua(os.path.join(STAGE_SCRIPT_DIR, stage_lua))
    # categoria (definicao das partes) esta no proprio stage.lua (AddLayerParts)
    W = int(base["WORLD_WIDTH"]) * TILE; H = int(base["WORLD_HEIGHT"]) * TILE
    texdirs = [os.path.join(EX, "_tmp_tex"), os.path.join(EX, "fight3")]
    def find_tex(name):
        for d in texdirs:
            for f in os.listdir(d):
                if f.lower() == name.lower(): return os.path.join(d, f)
        raise FileNotFoundError(name)
    lines = ["# fase: %s (dungeon_elvenforest_1 stage %d). Unidades = px de editor do GC (tile de foothold = 16; mundo 60x60 tiles)." % (stage_lua, n),
             "# y cresce PARA CIMA, origem no canto inferior esquerdo. 1 unidade de mundo do GC = %.2f px de editor." % UNIT,
             "size %d %d" % (W, H)]
    drawn = []
    for layer, pn, lx, ly, sx, sy, z in sorted(layers, key=lambda a: (-a[0], a[6])):   # camadas altas = mais ao fundo
        pi = parts[pn]; tex = os.path.splitext(pi["tex"])[0].lower() + ".tex"
        im = C.write_tex(Image.open(find_tex(pi["tex"])), os.path.join(OUT, tex))
        if layer == 19:   # ceu: esticado no mundo todo, sem scroll proprio
            x, y, w, h = 0, 0, W, H
        else:
            x, y, w, h = lx * UNIT, ly * UNIT, pi["w"] * UNIT, pi["h"] * UNIT
        lines.append("layer %s %g %g %g %g %g %g" % (tex, x, y, w, h, sx, sy))
        drawn.append((tex, x, y, w, h))
    pl = platforms(fh)
    for a in pl: lines.append("platform %g %g %g %g %s" % a)
    mons = {858: "orc"}
    for ty, x, y, right, lvl in spawns:
        if ty in mons: lines.append("spawn %s %g %g %s" % (mons[ty], x, y, "right" if right else "left"))
        else: lines.append("# spawn ignorado (aliado/NPC ou nao convertido): tipo %d em %g %g" % (ty, x, y))
    ps = ppos.get(0, (100, 60, 1))
    lines.append("player_start %g %g" % ps[:2])
    if gate: lines.append("gate %g %g" % gate)
    # modelo do orc (GCM1/GCA2, ver docs/formatos.md): corpo + partes, atlas 256x512 (corpo em cima)
    C.OUT = OUT
    d = os.path.join(EX, "DunRefectoring")
    atlas = Image.new("RGBA", (256, 512))
    atlas.paste(Image.open(os.path.join(d, "tex_orc_body.dds")).convert("RGBA"), (0, 0))
    atlas.paste(Image.open(os.path.join(d, "tex_orc_parts.dds")).convert("RGBA"), (0, 256))
    C.write_tex(atlas, os.path.join(OUT, "orc.tex"))
    r = C.build([(os.path.join(d, "model_orc.p3m"), 0.0, 0.5), (os.path.join(d, "model_orc_parts.p3m"), 0.5, 0.5)],
                [(os.path.join(d, "Orc_Wait.frm"), "orc_anim.bin"), (os.path.join(d, "Orc_Walk.frm"), "orc_walk_anim.bin")], "orc")
    C.preview(r, atlas, os.path.join(d, "Orc_Walk.frm"), os.path.join(OUT, "pose_orc.png"))
    lines.insert(3, "# monster <nome> modelo textura anim_idle anim_walk fScale larg alt (fScale/larg/alt de MonsterTemplate.stg, px de editor)\n"
                    "monster orc orc.bin orc.tex orc_anim.bin orc_walk_anim.bin 0.7 70 120")
    open(os.path.join(OUT, "stage.txt"), "w").write("\n".join(lines) + "\n")
    # preview: 1 px de editor = 1 px de imagem (960x960), y para cima
    img = Image.new("RGB", (int(W), int(H)), (30, 30, 40)); dr = ImageDraw.Draw(img)
    for tex, x, y, w, h in drawn:
        t = open(os.path.join(OUT, tex), "rb").read(); tw, th = int.from_bytes(t[4:6], "little"), int.from_bytes(t[6:8], "little")
        px = Image.new("RGBA", (tw, th))
        px.putdata([((v >> 12 & 15) * 17, (v >> 8 & 15) * 17, (v >> 4 & 15) * 17, (v & 15) * 17) for v in
                    (int.from_bytes(t[12 + 2 * i:14 + 2 * i], "little") for i in range(tw * th))])
        px = px.resize((max(1, int(w)), max(1, int(h))))
        img.paste(px, (int(x), int(H - y - h)), px)
    for x1, y1, x2, y2, tp in pl:
        dr.line([x1, H - y1, x2, H - y2], fill=(255, 0, 0) if tp == "solido" else (255, 150, 0), width=3)
    for ty, x, y, right, lvl in spawns:
        dr.ellipse([x - 6, H - y - 6, x + 6, H - y + 6], fill=(0, 255, 0) if ty in mons else (160, 160, 160))
    dr.ellipse([ps[0] - 7, H - ps[1] - 7, ps[0] + 7, H - ps[1] + 7], fill=(0, 160, 255))
    if gate: dr.rectangle([gate[0] - 8, H - gate[1] - 16, gate[0] + 8, H - gate[1] + 16], outline=(255, 255, 0), width=2)
    img.save(os.path.join(OUT, "preview.png"))
    print("ok", len(pl), "plataformas,", len(spawns), "spawns")


if __name__ == "__main__":
    main()

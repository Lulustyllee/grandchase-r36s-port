#!/usr/bin/env python3
"""Exporta animacoes de combate (GCA2) -> converted/anims/ + anims.txt. Uso: python -I tools/anims_export.py
Orc: Orc_Attack01 / Orc_Damage_middle / Orc_Die (DunRefectoring.kom, extraidos em extracted/DunRefectoring).
Player: motion_char0 (ver PLAYER) - so gera se extracted/motion_char0 existir."""
import os, shutil, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import convert as C
from PIL import Image, ImageDraw
OUT = os.path.join(C.ROOT, "converted", "anims"); TMP = os.path.join(OUT, "_tmp")
EX = C.EX
ORC = {"atk": "Orc_Attack01", "hit": "Orc_Damage_middle", "die": "Orc_Die"}
# IDs reais = MotionEnum (MID_ELESIS_*). Elesis-especificos em ResSet/Renew_Elesis.kom (extracted/Renew_Elesis);
# comuns (dano 9, 43 queda frontal) em motion_char0.kom (extracted/motion_char0). nome -> (pasta, arquivo, saida)
R, M = "Renew_Elesis", "motion_char0"
PLAYER = {"wait": (R, "000", "player_anim.bin"), "walk": (R, "001", "player_walk_anim.bin"),
          "atk1": (R, "004", "player_atk1.bin"), "atk2": (R, "005", "player_atk2.bin"), "atk3": (R, "006", "player_atk3.bin"),
          "atk4": (R, "007", "player_atk4.bin"), "atk5": (R, "008", "player_atk5.bin"), "run": (R, "012", "player_run.bin"),
          "dashatk": (R, "013", "player_dashatk.bin"), "airatk": (R, "014", "player_airatk.bin"),
          "jump": (R, "003", "player_jump.bin"), "flyatk": (R, "080", "player_flyatk.bin"),
          "hit": (M, "009", "player_hit.bin"), "die": (M, "043", "player_die.bin"),
          "sp1": (R, "015", "player_sp1.bin"), "sp2": (R, "016", "player_sp2.bin"), "sp3": (R, "017", "player_sp3.bin")}

_pf = C.parse_frm
def _trim(path):
    # Renew_Elesis tem 17 nos (2 extras, espada/escudo, ao fim): descarta-os, mantendo os 15 do avatar
    nf, nb, fr = _pf(path)
    return (nf, 15, [(a, b, R[:15]) for a, b, R in fr]) if nb == 17 else (nf, nb, fr)
C.parse_frm = _trim

def impact(path):
    d = open(path, "rb").read(); nf, nb, fps = struct.unpack_from("<IIf", d, 4)
    fr = [struct.unpack_from("<%df" % (12 * nb), d, 16 + 48 * nb * i) for i in range(nf)]
    pos = lambda f, b: (f[12 * b + 3], f[12 * b + 7], f[12 * b + 11])
    # osso mais distante da raiz (mao/arma) ao longo da animacao; pico de velocidade
    best = max(range(nb), key=lambda b: max(sum((pos(f, b)[k] - pos(f, 0)[k]) ** 2 for k in range(3)) for f in fr))
    sp = [sum((pos(fr[i], best)[k] - pos(fr[i - 1], best)[k]) ** 2 for k in range(3)) for i in range(1, nf)]
    return nf, fps, (sp.index(max(sp)) + 1 if sp else 0)

def player():
    E = lambda *a: os.path.join(EX, *a)
    ht = Image.open(E("tex_abta0", "abta000.dds")).convert("RGBA"); bt = Image.open(E("tex_abta0", "abta025.dds")).convert("RGBA")
    atlas = Image.new("RGBA", (128, 256)); atlas.paste(ht, (0, 0)); atlas.paste(bt, (0, 128))
    mot = [(E(a, b + ".frm"), o) for a, b, o in PLAYER.values()]
    r = C.build([(E("model_abta0", "abta025.p3m"), 0.5, 0.5), (E("model_abta0", "abta000.p3m"), 0.0, 0.5)], mot, "player")
    lines = []; rows = []
    for k, (a, b, o) in PLAYER.items():
        shutil.move(os.path.join(TMP, o), os.path.join(OUT, o))
        nf, fps, imp = impact(os.path.join(OUT, o))
        if k not in ("atk1", "atk2", "atk3", "atk4", "atk5", "dashatk", "airatk", "flyatk"): imp = int(nf * .4)
        lines.append("anim player %s %s %g %d" % (k, o, fps, imp))
        fr = E(a, b + ".frm"); x = os.path.join(TMP, "a.png"); y = os.path.join(TMP, "b.png")
        C.preview(r, atlas, fr, x, (0.0, 0.3)); C.preview(r, atlas, fr, y, (0.6, 0.95))
        A = Image.open(x); B = Image.open(y); row = Image.new("RGB", (A.width * 2, A.height)); row.paste(A, (0, 0)); row.paste(B, (A.width, 0)); rows.append(row.resize((row.width // 2, row.height // 2)))
    return lines, rows

def main():
    os.makedirs(TMP, exist_ok=True); C.OUT = TMP
    d = os.path.join(EX, "DunRefectoring")
    mot = [(os.path.join(d, v + ".frm"), "orc_%s.bin" % k) for k, v in ORC.items() if os.path.exists(os.path.join(d, v + ".frm"))]
    r = C.build([(os.path.join(d, "model_orc.p3m"), 0.0, 0.5), (os.path.join(d, "model_orc_parts.p3m"), 0.5, 0.5)], mot, "orc")
    pl, prow = player()
    lines = []
    for k, v in ORC.items():
        f = "orc_%s.bin" % k
        if os.path.exists(os.path.join(TMP, f)):
            shutil.move(os.path.join(TMP, f), os.path.join(OUT, f))
            nf, fps, imp = impact(os.path.join(OUT, f)); imp = imp if k == "atk" else int(nf * .4)
            lines.append("anim orc %s %s %g %d" % (k, f, fps, imp))
    lines = pl + lines
    open(os.path.join(OUT, "anims.txt"), "w").write("\n".join(lines) + "\n"); print("\n".join(lines))
    # preview: 3 poses por anim
    atlas = Image.new("RGBA", (256, 512))
    atlas.paste(Image.open(os.path.join(d, "tex_orc_body.dds")).convert("RGBA"), (0, 0))
    atlas.paste(Image.open(os.path.join(d, "tex_orc_parts.dds")).convert("RGBA"), (0, 256))
    rows = []
    for k, v in ORC.items():
        fr = os.path.join(d, v + ".frm"); a = os.path.join(TMP, "a.png"); b = os.path.join(TMP, "b.png")
        os.makedirs(TMP, exist_ok=True)
        C.preview(r, atlas, fr, a, (0.0, 0.3)); C.preview(r, atlas, fr, b, (0.6, 0.95))
        A = Image.open(a); B = Image.open(b); row = Image.new("RGB", (A.width * 2, A.height)); row.paste(A, (0, 0)); row.paste(B, (A.width, 0)); rows.append(row.resize((row.width // 2, row.height // 2)))
    rows = prow + rows
    sheet = Image.new("RGB", (rows[0].width, rows[0].height * len(rows)))
    for i, row in enumerate(rows): sheet.paste(row, (0, i * row.height))
    sheet.save(os.path.join(OUT, "preview_combat.png")); shutil.rmtree(TMP)
if __name__ == "__main__": main()

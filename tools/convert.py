#!/usr/bin/env python3
"""Conversor GrandChase (p3m/frm/dds) -> binarios simples para a engine GLES2 do R36S.
Uso: python -I tools/convert.py   (le extracted/, escreve converted/). Formatos em docs/formatos.md

Pre-requisito (extracao com tools/kom_extract.py, ver main() para os nomes):
  Model/model_abta0.kom (--only abta0(00|25)), Model/model_monster.kom (--only model_goblin.p3m),
  Motion/motion_char0.kom, Motion/motion_monster1.kom, Texture/tex_abta0.kom, Texture/tex_monster.kom,
  Texture/Dun_Silver_1-4.kom, Texture/Dun_Silver_BG.kom
"""
import math, os, struct, sys
from PIL import Image

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
EX = os.path.join(ROOT, "extracted")
OUT = os.path.join(ROOT, "converted")
MAXDIFF = 4   # tolerancia de ossos frm x modelo (pets/monstros podem aumentar)
FPS = 55.0   # GC roda a 55 ticks/s; o .frm nao guarda fps (cauda = 1 float/frame, ~0 ou ~1/33)


# ---------------------------------------------------------------- p3m
def _valid(d, o, relaxed=False):
    if o + 40 > len(d): return False
    f = struct.unpack_from("<3ff4B3f2f", d, o)
    if not all(abs(x) < 1e4 for x in f[:3]): return False
    if not relaxed: return abs(f[3] - 1) < 1e-3 and f[6] == 255 and f[7] == 255
    # variante (paradom/pumpkin): peso 0<w<=1, bytes de osso nao usados = 0 em vez de 255, normal unitaria
    n = f[8] * f[8] + f[9] * f[9] + f[10] * f[10]
    return 0 < f[3] <= 1.0001 and f[6] == f[7] and f[6] in (0, 255) and n < 25 and f[4] < 160 and abs(f[11]) <= 8 and abs(f[12]) <= 8


def parse_p3m(path):
    """-> dict(V=[(x,y,z,u,v,no)], idx, par, poff, nrec, nn, exact). Layout exato: 27 B magic, u8 npos, u8 nang;
    npos x 24 B: float3 posicao, u8[10] filhos (nos de rotacao), 2 pad; nang x 28 B: float3, float escala, u8[10] filhos (nos de posicao), 2 pad;
    u16 nverts, u16 nfaces, 260 B textura; indices u16; vertices 40 B (byte de osso = no + npos). Pai/offset saem direto das listas."""
    d = open(path, "rb").read()
    assert d.startswith(b"Perfact 3D Model (Ver 0.5)\0"), "magic"
    nrec, nn = d[0x1B], d[0x1C]; a0 = 0x1D; b0 = a0 + 24 * nrec; e = b0 + 28 * nn
    P = [(struct.unpack_from("<3f", d, a0 + 24 * i), [x for x in d[a0 + 24 * i + 12:a0 + 24 * i + 22] if x != 255]) for i in range(nrec)]
    A = [[x for x in d[b0 + 28 * k + 16:b0 + 28 * k + 26] if x != 255] for k in range(nn)]
    pp = {}                                        # no de posicao -> no de rotacao pai
    for k, ch in enumerate(A):
        for x in ch: pp.setdefault(x, k)
    par = [-1] * nn; poff = [(0.0, 0.0, 0.0)] * nn; seen = set()
    for i, (pos, ch) in enumerate(P):
        for c in ch:
            if c < nn and c not in seen: seen.add(c); par[c] = pp.get(i, -1); poff[c] = pos
    for c in range(nn):                            # protecao contra ciclos
        y = c; vis = set()
        while y >= 0 and y not in vis: vis.add(y); y = par[y]
        if y >= 0: par[c] = -1
    nv, nf = struct.unpack_from("<HH", d, e); s = e + 264; c = s + 6 * nf
    idx = list(struct.unpack_from("<%dH" % (3 * nf), d, s)); V = []
    for i in range(nv):
        f = struct.unpack_from("<3ff4B3f2f", d, c + 40 * i)
        V.append((f[0], f[1], f[2], f[11], f[12], min(max(f[4] - nrec, 0), nn - 1)))
    return dict(V=V, idx=idx, par=par, poff=poff, nrec=nrec, nn=nn)


def skeleton(m):
    """-> (parent[], offset[]) por no de rotacao, em espaco do pai (do proprio arquivo)."""
    return list(m["par"]), list(m["poff"])


# ---------------------------------------------------------------- frm
def parse_frm(path):
    """Duas variantes: 'Frm Ver 1.1\\0' + u16 nf,u16 nb ; ou sem magic: u8 nf, u8 nb. Depois, por frame:
    u8 flag, f32 a(~0), f32 b(altura da raiz) + nb x mat4 (row-major, so rotacao). Cauda: nf floats."""
    d = open(path, "rb").read()
    if d.startswith(b"Frm Ver 1.1\0"): nf, nb = struct.unpack_from("<HH", d, 12); base = 16
    else: nf, nb = d[0], d[1]; base = 2
    frames = []
    for f in range(nf):
        o = base + (9 + 64 * nb) * f
        _fl, a, b = struct.unpack_from("<Bff", d, o)
        R = []
        for k in range(nb):
            m = struct.unpack_from("<16f", d, o + 9 + 64 * k)
            R.append(((m[0], m[1], m[2]), (m[4], m[5], m[6]), (m[8], m[9], m[10])))
        frames.append((a, b, R))
    return nf, nb, frames


def _mm(A, B): return tuple(tuple(sum(A[i][k] * B[k][j] for k in range(3)) for j in range(3)) for i in range(3))
def _tr(A): return tuple(tuple(A[j][i] for j in range(3)) for i in range(3))
def _mv(A, v): return tuple(sum(A[i][k] * v[k] for k in range(3)) for i in range(3))


def pose_world(par, off, frame):
    """Matrizes mundo (R 3x3, t) por no. Convencao: rotacao do frm e D3D (vetor-linha) => usa-se a TRANSPOSTA;
    W[i] = W[pai] * T(off[i]) * R[i]^T ; raiz: t = (0, b, 0)."""
    _a, b, R = frame
    nn = len(par); W = [None] * nn
    def w(i):
        if W[i] is None:
            r = _tr(R[i])
            if par[i] < 0: W[i] = (r, (off[i][0], b + off[i][1], off[i][2]))
            else:
                pr, pt = w(par[i]); t = _mv(pr, off[i])
                W[i] = (_mm(pr, r), (pt[0] + t[0], pt[1] + t[1], pt[2] + t[2]))
        return W[i]
    for i in range(nn): w(i)
    return W


# ---------------------------------------------------------------- saidas
def write_tex(img, dst, maxw=512):
    im = img.convert("RGBA")
    if im.width > maxw:
        im = im.resize((maxw, max(1, round(im.height * maxw / im.width))), Image.LANCZOS)
    px = im.tobytes(); out = bytearray()
    for i in range(0, len(px), 4):
        r, g, b, a = px[i:i + 4]
        out += struct.pack("<H", ((r >> 4) << 12) | ((g >> 4) << 8) | ((b >> 4) << 4) | (a >> 4))
    open(dst, "wb").write(b"GCT1" + struct.pack("<HHI", im.width, im.height, 1) + bytes(out))
    return im


ALL_BONES = False
def build(parts, motions, name):
    """parts: lista de (p3m, uv_v_offset, uv_v_scale); motions: [(arquivo.frm, nome_saida)].
    Escreve <name>.bin e anim .bin. So os ossos usados por vertices sao exportados (<=32 p/ GPU)."""
    base = parse_p3m(parts[0][0])
    par, off = skeleton(base)
    nn = len(par)
    V = []; idx = []
    for path, vo, vs in parts:
        m = parse_p3m(path); assert m["nn"] == nn or max(v[5] for v in m["V"]) < nn
        n0 = len(V)
        V += [(x, y, z, u, v * vs + vo, bn) for x, y, z, u, v, bn in m["V"]]
        idx += [i + n0 for i in m["idx"]]
    used = list(range(nn)) if ALL_BONES else sorted({v[5] for v in V})   # ALL_BONES: osso = no do jogo (avatar modular)
    remap = {b: i for i, b in enumerate(used)}
    nb = len(used)
    # bind: posicao mundo do osso (rotacao identidade)
    Wb = pose_world(par, off, (0, 0.0, [((1, 0, 0), (0, 1, 0), (0, 0, 1))] * nn))
    def cpar(b):
        p = par[b]
        while p >= 0 and p not in remap: p = par[p]
        return remap[p] if p >= 0 else -1
    with open(os.path.join(OUT, name + ".bin"), "wb") as fo:
        fo.write(b"GCM1" + struct.pack("<III", len(V), len(idx), nb))
        for x, y, z, u, v, bn in V:
            fo.write(struct.pack("<5fBB", x, y, z, u, v, remap[bn], 0))
        fo.write(struct.pack("<%dH" % len(idx), *idx))
        for b in used: fo.write(struct.pack("<h3f", cpar(b), *Wb[b][1]))
    info = []
    for frmfile, outname in motions:
        nf, nbf, fr = parse_frm(frmfile)
        assert abs(nbf - nn) <= MAXDIFF, (frmfile, nbf, nn)
        if nbf != nn:   # nos extras ficam no FIM do .frm (anim feita p/ variante do esqueleto): trunca ou completa com identidade
            idm = ((1, 0, 0), (0, 1, 0), (0, 0, 1))
            fr = [(a, b, (R[:nn] + [idm] * (nn - len(R)))) for a, b, R in fr]
        with open(os.path.join(OUT, outname), "wb") as fo:
            fo.write(b"GCA2" + struct.pack("<IIf", nf, nb, FPS))
            for f in fr:
                W = pose_world(par, off, f)
                for b in used:
                    r, t = W[b]
                    fo.write(struct.pack("<12f", *r[0], t[0], *r[1], t[1], *r[2], t[2]))
            fo.write(b"RMX1" + struct.pack("<%df" % nf, *[f[0] for f in fr]))   # root motion x por frame (a do .frm), un. do modelo
        info.append((outname, nf))
    ys = [v[1] for v in V]
    return dict(nverts=len(V), ntris=len(idx) // 3, nbones=nb, nnodes=nn, info=info, V=V, idx=idx, used=used,
                par=par, off=off, remap=remap)


def preview(res, tex, motions, out, nposes=(0, 0.5)):
    """Renderizador de software (painter) para validar: 2 poses lado a lado (lado, de frente)."""
    from PIL import ImageDraw
    par, off, used = res["par"], res["off"], res["used"]
    nf, nbf, fr = parse_frm(motions)
    T = tex.convert("RGB"); tw, th = T.size
    cell = 360; img = Image.new("RGB", (cell * 2, cell), (40, 40, 50)); dr = ImageDraw.Draw(img)
    pts = []
    for k, fp in enumerate(nposes):
        W = pose_world(par, off, fr[min(nf - 1, int(nf * fp))])
        P = []
        for x, y, z, u, v, bn in res["V"]:
            r, t = W[bn]; p = _mv(r, (x, y, z)); P.append((p[0] + t[0], p[1] + t[1], p[2] + t[2]))
        ymin = min(p[1] for p in P); ymax = max(p[1] for p in P); sc = 300 / (ymax - ymin)
        tris = sorted(((sum(P[i][2] for i in res["idx"][t:t + 3]), res["idx"][t:t + 3]) for t in range(0, len(res["idx"]), 3)),
                      key=lambda a: a[0])
        for _z, ii in tris:
            poly = [(cell * k + cell / 2 + sc * P[i][0], 330 - sc * (P[i][1] - ymin)) for i in ii]
            u = sum(res["V"][i][3] for i in ii) / 3; v = sum(res["V"][i][4] for i in ii) / 3
            dr.polygon(poly, fill=T.getpixel((int(u % 1 * (tw - 1)), int(v % 1 * (th - 1)))))
    img.save(out)


def main():
    os.makedirs(OUT, exist_ok=True)
    E = lambda *a: os.path.join(EX, *a)
    # --- jogador: corpo abta025 (vestido, 15 ossos, pernas/botas/bracos) + cabelo/cabeca abta000 (osso 8);
    #     atlas de textura 128x256 (cabeca em cima, corpo embaixo). Animacoes: 009 = idle, 053 = andar (heuristica).
    ht = Image.open(E("tex_abta0", "abta000.dds")).convert("RGBA"); bt = Image.open(E("tex_abta0", "abta025.dds")).convert("RGBA")
    atlas = Image.new("RGBA", (128, 256)); atlas.paste(ht, (0, 0)); atlas.paste(bt, (0, 128))
    write_tex(atlas, os.path.join(OUT, "player.tex"))
    mo = E("motion_char0")
    pl = build([(E("model_abta0", "abta025.p3m"), 0.5, 0.5), (E("model_abta0", "abta000.p3m"), 0.0, 0.5)],
               [(os.path.join(mo, "009.frm"), "player_anim.bin"), (os.path.join(mo, "053.frm"), "player_walk_anim.bin")], "player")
    preview(pl, atlas, os.path.join(mo, "053.frm"), os.path.join(OUT, "pose_preview_player_walk.png"))
    # --- monstro: goblin (35 nos, 31 usados). idle = goblin_wait, andar = goblin_walk
    mm = E("motion_monster1")
    gt = Image.open(E("tex_monster", "tex_goblin.dds")).convert("RGBA")
    write_tex(gt, os.path.join(OUT, "mon.tex"))
    mn = build([(E("model_monster", "model_goblin.p3m"), 0.0, 1.0)],
               [(os.path.join(mm, "goblin_wait.frm"), "mon_anim.bin"), (os.path.join(mm, "goblin_walk.frm"), "mon_walk_anim.bin")], "mon")
    preview(mn, gt, os.path.join(mm, "goblin_walk.frm"), os.path.join(OUT, "pose_preview_mon_walk.png"))
    # preview combinado 2 poses (jogador: idle f0 / walk meio) fica em pose_preview.png
    preview(pl, atlas, os.path.join(mo, "053.frm"), os.path.join(OUT, "pose_preview.png"), (0.0, 0.5))
    # --- camadas (<=512 px de largura)
    L = []
    for name, src in (("layer_far", E("Dun_Silver_BG", "sky94.dds")),
                      ("layer_mid", E("Dun_Silver_1-4", "SilverKnights_02.dds")),
                      ("layer_ground", E("Dun_Silver_1-4", "SilverKnights_01.dds"))):
        im = write_tex(Image.open(src), os.path.join(OUT, name + ".tex")); L.append((name + ".tex", im.size))
    open(os.path.join(OUT, "scene.txt"), "w").write(
        "# camadas (tras->frente): layer arquivo fator_scroll_x\n"
        "layer layer_far.tex 0.1\nlayer layer_mid.tex 0.4\nlayer layer_ground.tex 1.0\n"
        "# entidades: player modelo textura anim_idle anim_walk escala\n"
        "player player.bin player.tex player_anim.bin player_walk_anim.bin 1.0\n"
        "monster mon.bin mon.tex mon_anim.bin mon_walk_anim.bin 2.0\n")
    for f in sorted(os.listdir(OUT)): print(f, os.path.getsize(os.path.join(OUT, f)))
    for n, r in (("player", pl), ("mon", mn)):
        print(n, "verts", r["nverts"], "tris", r["ntris"], "bones", r["nbones"], "(nos", r["nnodes"], ")", r["info"])


if __name__ == "__main__":
    main()

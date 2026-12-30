#!/usr/bin/env python3
"""Miniatura [EST] de um modelo convertido (GCM1 + GCA2 + GCT1) renderizada em CPU, para itens cuja arte de icone nao existe no depot
(ex.: pets sem sbta). Uso como modulo: model_thumb.pet_thumb(pasta_do_pet, tam=40) -> PIL RGBA (fundo transparente), vista 3/4 do quadro 0 da anim idle."""
import os, struct, sys
import numpy as np
from PIL import Image
def _load(mdl, anim, tex, f=0):
    d = open(mdl, 'rb').read(); nv, ni, nb = struct.unpack_from('<III', d, 4)
    V = [struct.unpack_from('<5fBB', d, 16 + 22 * i) for i in range(nv)]; I = np.frombuffer(d, '<u2', ni, 16 + 22 * nv).reshape(-1, 3)
    a = open(anim, 'rb').read(); nf, anb = struct.unpack_from('<II', a, 4); M = np.frombuffer(a, '<f4', anb * 12, 16 + (f % nf) * anb * 48).reshape(anb, 3, 4)
    t = open(tex, 'rb').read(); w, h, fm = struct.unpack_from('<HHI', t, 4)
    if fm == 1: p = np.frombuffer(t, '<u2', w * h, 12).reshape(h, w); T = np.stack([(p >> 12) & 15, (p >> 8) & 15, (p >> 4) & 15, p & 15], -1) * 17
    else: T = np.frombuffer(t, 'u1', w * h * 4, 12).reshape(h, w, 4)
    P = np.array([M[min(v[5], anb - 1)] @ np.array([v[0], v[1], v[2], 1]) for v in V]); UV = np.array([[v[3], v[4]] for v in V]); return P, UV, I, T
def render(mdl, anim, tex, S=160, ang=0.6, f=0):
    P, UV, I, T = _load(mdl, anim, tex, f); h, w = T.shape[:2]
    x = -P[:, 2] * np.cos(ang) + P[:, 0] * np.sin(ang); z = P[:, 2] * np.sin(ang) + P[:, 0] * np.cos(ang); y = P[:, 1]
    k = (S - 12) / max(np.ptp(x), np.ptp(y), 1e-6); X = (x - (x.min() + x.max()) / 2) * k + S / 2; Y = S / 2 - (y - (y.min() + y.max()) / 2) * k
    img = np.zeros((S, S, 4), 'u1'); zb = np.full((S, S), 1e9)
    for q in I:
        ax, ay = X[q], Y[q]; den = (ay[1] - ay[2]) * (ax[0] - ax[2]) + (ax[2] - ax[1]) * (ay[0] - ay[2])
        if abs(den) < 1e-6: continue
        x0, x1 = int(max(0, ax.min())), int(min(S - 1, ax.max() + 1)); y0, y1 = int(max(0, ay.min())), int(min(S - 1, ay.max() + 1))
        if x1 < x0 or y1 < y0: continue
        xx, yy = np.meshgrid(np.arange(x0, x1 + 1), np.arange(y0, y1 + 1))
        a0 = ((ay[1] - ay[2]) * (xx - ax[2]) + (ax[2] - ax[1]) * (yy - ay[2])) / den; b0 = ((ay[2] - ay[0]) * (xx - ax[2]) + (ax[0] - ax[2]) * (yy - ay[2])) / den; c0 = 1 - a0 - b0
        zz = a0 * z[q[0]] + b0 * z[q[1]] + c0 * z[q[2]]; u = a0 * UV[q[0], 0] + b0 * UV[q[1], 0] + c0 * UV[q[2], 0]; v = a0 * UV[q[0], 1] + b0 * UV[q[1], 1] + c0 * UV[q[2], 1]
        c = T[(np.floor(v * h).astype(int)) % h, (np.floor(u * w).astype(int)) % w]; ok = (np.minimum(np.minimum(a0, b0), c0) >= -.01) & (zz < zb[y0:y1 + 1, x0:x1 + 1]) & (c[..., 3] > 100)
        zb[y0:y1 + 1, x0:x1 + 1][ok] = zz[ok]; img[y0:y1 + 1, x0:x1 + 1][ok] = np.dstack([c[..., :3], np.full(c.shape[:2], 255, 'u1')])[ok]
    return Image.fromarray(img, 'RGBA')
def pet_thumb(d, size=40, S=160):
    return render(os.path.join(d, 'pet.bin'), os.path.join(d, 'anim_idle.bin'), os.path.join(d, 'pet.tex'), S).resize((size, size), Image.LANCZOS)
def prt_thumb(files, size=40, S=160, ang=0.0):
    """miniatura [EST] de um conjunto coordi (varios .prt GCP1, pose de bind) vista de frente."""
    parts = []
    for fn in files:
        d = open(fn, 'rb').read(); nv, ni, slot = struct.unpack_from('<III', d, 4)
        V = np.array([struct.unpack_from('<5f', d, 16 + 22 * i) for i in range(nv)]); I = np.frombuffer(d, '<u2', ni, 16 + 22 * nv).reshape(-1, 3)
        o = 16 + 22 * nv + 2 * ni; w, h = struct.unpack_from('<HH', d, o); p = np.frombuffer(d, '<u2', w * h, o + 4).reshape(h, w)
        T = np.stack([(p >> 12) & 15, (p >> 8) & 15, (p >> 4) & 15, p & 15], -1) * 17; parts.append((V, I, T))
    allp = np.concatenate([p[0][:, :3] for p in parts]); x0, x1 = allp[:, 0].min(), allp[:, 0].max(); y0, y1 = allp[:, 1].min(), allp[:, 1].max()
    k = (S - 12) / max(x1 - x0, y1 - y0, 1e-6); img = np.zeros((S, S, 4), 'u1'); zb = np.full((S, S), 1e9)
    for V, I, T in parts:
        h, w = T.shape[:2]; X = (V[:, 0] - (x0 + x1) / 2) * k + S / 2; Y = S / 2 - (V[:, 1] - (y0 + y1) / 2) * k; z = V[:, 2]
        for q in I:
            ax, ay = X[q], Y[q]; den = (ay[1] - ay[2]) * (ax[0] - ax[2]) + (ax[2] - ax[1]) * (ay[0] - ay[2])
            if abs(den) < 1e-6: continue
            xa, xb = int(max(0, ax.min())), int(min(S - 1, ax.max() + 1)); ya, yb = int(max(0, ay.min())), int(min(S - 1, ay.max() + 1))
            if xb < xa or yb < ya: continue
            xx, yy = np.meshgrid(np.arange(xa, xb + 1), np.arange(ya, yb + 1))
            a0 = ((ay[1] - ay[2]) * (xx - ax[2]) + (ax[2] - ax[1]) * (yy - ay[2])) / den; b0 = ((ay[2] - ay[0]) * (xx - ax[2]) + (ax[0] - ax[2]) * (yy - ay[2])) / den; c0 = 1 - a0 - b0
            zz = a0 * z[q[0]] + b0 * z[q[1]] + c0 * z[q[2]]; u = a0 * V[q[0], 3] + b0 * V[q[1], 3] + c0 * V[q[2], 3]; v = a0 * V[q[0], 4] + b0 * V[q[1], 4] + c0 * V[q[2], 4]
            c = T[(np.floor(v * h).astype(int)) % h, (np.floor(u * w).astype(int)) % w]; ok = (np.minimum(np.minimum(a0, b0), c0) >= -.01) & (zz < zb[ya:yb + 1, xa:xb + 1]) & (c[..., 3] > 100)
            zb[ya:yb + 1, xa:xb + 1][ok] = zz[ok]; img[ya:yb + 1, xa:xb + 1][ok] = np.dstack([c[..., :3], np.full(c.shape[:2], 255, 'u1')])[ok]
    return Image.fromarray(img, 'RGBA').resize((size, size), Image.LANCZOS)

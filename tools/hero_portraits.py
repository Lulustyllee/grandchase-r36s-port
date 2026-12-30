#!/usr/bin/env python3
"""Retratos por classe da Colecao de Herois, recortados do video do proprio usuario (a build de 2022 nao traz essa arte).
Entrada: build/ref/hero/h_*.png (recorte 660x710 da lista, 8 qps). Mediana de varios quadros remove cursor, destaque e dica.
Saida: converted/ui2/heroraw.png (linhas x 8 retratos) para conferencia e depois hero<c>_<j>.tex por ui2_export.py."""
import glob, numpy as np
from PIL import Image
F = sorted(glob.glob('build/ref/hero/h_*.png')); PITCH, PH, TOP, BOT = 193.5, 157, 27, 700
rows = []                                                    # lista de [descritor, [recortes]]
for f in F:
    a = np.asarray(Image.open(f).convert('RGB')).astype(np.float32)
    z = a[:, 8:640]; bar = ((z[:, :, 1] < 14) & (z[:, :, 0] > 14)).mean(1) * 1.0   # fracao magenta escura da faixa da legenda
    bar[bar < 0.35] = 0
    best = max(range(194), key=lambda p: sum(bar[int(p + k * PITCH):int(p + k * PITCH) + 30].sum() for k in range(-1, 4) if p + k * PITCH > TOP))
    n = sum(bar[int(best + k * PITCH):int(best + k * PITCH) + 30].sum() for k in range(0, 3))
    if n < 25: continue
    for k in range(5):
        y = int(round(best + k * PITCH - PH - 1))
        if y < TOP - 2 or y + PH > BOT: continue
        c = a[y:y + PH, 8:644]; d = c[::12, ::12]
        m = [np.median(np.abs(d - r[0])) for r in rows]
        if m and min(m) < 12: rows[int(np.argmin(m))][1].append(c)
        else: rows.append([d, [c]])
rows = [r for r in rows if len(r[1]) >= 1]
print([len(r[1]) for r in rows])
out = np.concatenate([np.max(np.stack(r[1][:60]), 0) if k == 10 else np.median(np.stack(r[1][:60]), 0) for k, r in enumerate(rows)]).astype(np.uint8)
import os; os.makedirs('converted/ui2', exist_ok=True); Image.fromarray(out).save('converted/ui2/heroraw.png'); print(out.shape)

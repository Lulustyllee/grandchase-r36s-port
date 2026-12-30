#!/usr/bin/env python3
"""Folha de contato de icones (id + nome) de uma lista de itens, para conferencia visual.
Uso: python tools/icons_sheet.py <items.txt|cash_items.txt> <saida.png> [--ids a,b,c] [--sample N] [--grep REGEX] [--cols 16] [--slot S]"""
import argparse, os, random, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import icons_audit as A
from PIL import Image, ImageDraw
ap = argparse.ArgumentParser(); ap.add_argument('src'); ap.add_argument('out'); ap.add_argument('--ids'); ap.add_argument('--sample', type=int)
ap.add_argument('--grep'); ap.add_argument('--cols', type=int, default=16); ap.add_argument('--slot'); ap.add_argument('--start', type=int, default=0); ap.add_argument('--n', type=int, default=0)
a = ap.parse_args(); base = os.path.dirname(a.src); rows = []
for l in open(a.src, encoding='utf-8', errors='replace'):
    if not re.match(r'(item|cash) ', l): continue
    d = dict(re.findall(r'(\w+)=(\S+)', l)); p = l.split(); rows.append((int(p[1]), p[2], d))
if a.ids: s = {int(x) for x in a.ids.split(',')}; rows = [r for r in rows if r[0] in s]
if a.slot: rows = [r for r in rows if r[2].get('slot') == a.slot]
if a.grep: rows = [r for r in rows if re.search(a.grep, r[1], re.I)]
if a.sample: random.seed(1); rows = random.sample(rows, min(a.sample, len(rows)))
rows = rows[a.start:]; rows = rows[:a.n] if a.n else rows
S, TH = 64, 22; cw = S + 28; W = a.cols * cw; H = ((len(rows) + a.cols - 1) // a.cols) * (S + TH)
im = Image.new('RGB', (W, max(H, 10)), (40, 40, 48)); dr = ImageDraw.Draw(im)
for k, (i, nm, d) in enumerate(rows):
    x, y = k % a.cols * cw, k // a.cols * (S + TH)
    t = d.get('icon', '-'); c = None if t == '-' else A.cell(base, t, int(d.get('u', 0)), int(d.get('v', 0)), int(d.get('w', 40)), int(d.get('h', 40)))
    if c is not None:
        ci = Image.fromarray(c, 'RGBA').resize((S, S), Image.NEAREST); bg = Image.new('RGBA', (S, S), (90, 90, 100, 255)); bg.alpha_composite(ci); im.paste(bg.convert('RGB'), (x + 14, y))
    else: dr.rectangle((x + 14, y, x + 14 + S, y + S), outline=(255, 0, 0))
    dr.text((x + 1, y + S + 1), str(i), fill=(255, 255, 0)); dr.text((x + 1, y + S + 10), nm[:14], fill=(220, 220, 220))
im.save(a.out); print(a.out, len(rows), 'itens', im.size)

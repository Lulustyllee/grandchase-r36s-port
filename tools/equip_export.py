#!/usr/bin/env python3
"""Pecas de equipamento (elmo/armadura/calca/luva/bota/manto/arma) dos itens de converted/items/items.txt -> converted/equip/.
<key=id/10>.prt (GCP1, ver coordi_export.write_prt; arma = slot 6; liveabta<id>_<osso>.p3m -> <key>_<osso>.prt, ja na pose de repouso)
equip.txt: equip <id_real> <char|-> <slot> <arquivo>   |   fixes.txt: correcoes de slot/char provadas pelos dados (nao edita items.txt)
slot provado pelos ossos usados pelos vertices (coordi_export.slot_of); char provado pelo comentario coreano do ItemTable.lua
(sufixo "(<personagem>)", inclui Edel/Beigas/Uno que items_export nao conhecia) ou pelo TutorialEquip.lua.
Uso: python tools/equip_export.py"""
import os, re, sys, io
os.environ["GC_SCRATCH"] = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "extracted", "_equip_tmp")
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import chars_export as E, convert as C, coordi_export as CO
from PIL import Image
SN = ["elmo", "armadura", "calca", "luva", "bota", "manto", "arma"]
def items():
    R = []
    for l in open(os.path.join(E.ROOT, "converted", "items", "items.txt"), encoding="utf-8"):
        t = l.split()
        if t and t[0] == "item":
            kv = dict(x.split("=", 1) for x in t[3:] if "=" in x); R.append((int(t[1]), t[2], kv["slot"], kv["char"]))
    return R
def ko_char():
    D = {}
    for l in E.rd(os.path.join(E.EX, "script", "ItemTable.lua")).splitlines():
        m = re.match(r"\s*\{\s*(\d+),.*?\},\s*--(.*)", l)
        if not m: continue
        c = next((v for k, v in CO.KO.items() if re.search(r"[(/]\s*" + k + r"\s*\)?\s*$", m.group(2))), None)
        if c is not None: D[int(m.group(1))] = c
    return D
def sg(ix, n):
    try: return ix.get(n)
    except Exception: return None
def main():
    E.idx_init(); os.makedirs(E.SCR, exist_ok=True)
    out = os.path.join(E.ROOT, "converted", "equip"); os.makedirs(out, exist_ok=True)
    KC = ko_char(); IT = items(); L = ["# tools/equip_export.py: equip <id_real> <char|-> <slot 0..6> <arquivo>"]; FX = ["# fix <id> slot=<nome> | char=<n>  # motivo (dados)"]
    miss = {}; ok = 0; nfiles = 0; weap = 0; done = {}
    for iid, name, slot, ch in IT:
        key = iid // 10; nm = "abta%d" % key
        live = sorted((k, int(k[:-4].split("_")[1])) for k in E.MODEL.map if re.match(r"liveabta%d_\d+\.p3m$" % key, k))
        isw = slot == "arma"
        c = ch
        if iid in KC and str(KC[iid]) != ch: FX.append("fix %d char=%d  # ItemTable.lua: comentario coreano indica personagem %d (items.txt: %s)" % (iid, KC[iid], KC[iid], ch)); c = str(KC[iid])
        if key in done:
            for f, s in done[key]: L.append("equip %d %s %d %s" % (iid, c, s, f)); 
            if done[key]: ok += 1
            continue
        parts = []; why = None
        pb, tb = sg(E.MODEL, nm + ".p3m"), sg(E.TEXI, nm + ".dds")
        if pb and tb:
            fp = os.path.join(E.SCR, nm + ".p3m"); open(fp, "wb").write(pb)
            try:
                m = C.parse_p3m(fp); im = Image.open(io.BytesIO(tb)); im.load()
                if m["nrec"] != m["nn"] - 1 or max(v[5] for v in m["V"]) >= 32 or min(v[5] for v in m["V"]) < 0: raise ValueError("esqueleto diferente do humano")
                parts.append(("%d.prt" % key, m, im, 6 if isw else CO.slot_of({v[5] for v in m["V"]}), CO.slot_of({v[5] for v in m["V"]})))
            except Exception as ex: why = "malha invalida: %s" % str(ex)[:40]
        elif live:
            for fn, bone in live:
                b, tx = sg(E.MODEL, fn), sg(E.TEXI, fn[:-4] + ".dds") or sg(E.TEXI, nm + ".dds")
                if not b or not tx: why = "liveabta sem textura"; continue
                fp = os.path.join(E.SCR, fn); open(fp, "wb").write(b)
                try:
                    d = dict(E._PP(fp)); par, off = C.skeleton(d); k = len(par); I = ((1.0, 0, 0), (0, 1.0, 0), (0, 0, 1.0))
                    W = C.pose_world(par, off, (0, 0.0, [I] * k)); V = []
                    for x, y, z, u, v, bn in d["V"]:
                        A, T = W[bn]; V.append(tuple(sum(A[r][q] * (x, y, z)[q] for q in range(3)) + T[r] for r in range(3)) + (u, v, bone))
                    d["V"] = V; im = Image.open(io.BytesIO(tx)); im.load()
                    parts.append(("%d_%d.prt" % (key, bone), d, im, 6, 6))
                except Exception as ex: why = "liveabta falhou: %s" % str(ex)[:40]
        else: why = "sem modelo" if not pb and not tb else ("sem textura" if pb else "so textura (sem malha)")
        if not parts: miss.setdefault(why or "?", []).append(iid); done[key] = []; continue
        done[key] = []
        for f, m, im, s, bs in parts:
            CO.write_prt(os.path.join(out, f), m, im, s); nfiles += 1; done[key].append((f, s)); L.append("equip %d %s %d %s" % (iid, c, s, f))
            if f.endswith(".prt") and "_" not in f:
                if isw: pass
                elif bs == 5 and slot in ("consumivel", "acessorio"):
                    if slot == "consumivel": FX.append("fix %d slot=acessorio  # malha abta%d com ossos %s (so extremidades/adornos, sem regra de corpo); items.txt: consumivel" % (iid, key, sorted({v[5] for v in m["V"]})))
                elif bs == 5: pass
                elif bs != 6 and SN[bs] != slot: FX.append("fix %d slot=%s  # ossos da malha abta%d (%s) => %s; items.txt deduziu %s pelo nome" % (iid, SN[bs], key, sorted({v[5] for v in m["V"]}), SN[bs], slot))
        ok += 1; weap += isw
    open(os.path.join(out, "equip.txt"), "w", encoding="utf-8").write("\n".join(L) + "\n")
    open(os.path.join(out, "fixes.txt"), "w", encoding="utf-8").write("\n".join(FX) + "\n")
    print("itens", len(IT), "com peca", ok, "(armas", weap, ") arquivos .prt", nfiles, "linhas equip", len(L) - 1, "fixes", len(FX) - 1)
    for w, l in sorted(miss.items()): print("  sem peca:", w, len(l), l[:5])
if __name__ == "__main__": main()

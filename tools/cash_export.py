#!/usr/bin/env python3
"""Itens de Cash -> converted/coordi/cash_items.txt, cash_icons[N].tex, cash/<key>.prt.
Fontes (arquivos do usuario): ItemTable.lua (comentarios cp949 com 캐시/캐쉬 = marcados como Cash pelo proprio jogo),
PointShopValidItemList.lua (POINTSHOP_VALID_ITEM_LIST), ItemAttributeTable.lua (stats), str_ItemName@br (nomes exibidos; @us deduz o slot), sbta<id/10>.dds (icone), abta<id/10>.p3m (peca).
cash <id_real> <nome> src=<table|pointshop|ambos> char=<n|-> slot=<nome> atk= def= hp= crit= price=[EST] icon=<tex> u= v= w=40 h=40 part=<slot>:<arquivo|->
Precos nao existem nos arquivos do cliente: price=[EST]. Icones 40x40, 25 colunas, folha <=2048 px de altura (1275 por folha).
Uso: python tools/cash_export.py
APOS RODAR: python tools/icons_fix.py (icones oficiais via sameimageindex.lua, pets, retirada dos itens sem arte; ver tools/icon_resolve.py)."""
import os, re, sys, io
os.environ["GC_SCRATCH"] = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "extracted", "_equip_tmp")
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import chars_export as E, convert as C, coordi_export as CO, items_export as IT, equip_export as EQ, _br
from PIL import Image
CASH = re.compile("캐시|캐쉬")
def main():
    E.idx_init(); N = IT.names(); BR = _br.items(); A = IT.attr_table(); T = {}; srcs = {}; ko = {}
    for l in E.rd(os.path.join(E.EX, "script", "ItemTable.lua")).splitlines():
        m = re.match(r"\s*\{\s*(\d+),\s*(-?\d+),\s*(-?\d+),.*?\},\s*--(.*)", l)
        if m:
            T[int(m.group(1))] = int(m.group(3))
            if CASH.search(m.group(4)): srcs[int(m.group(1))] = "table"; ko[int(m.group(1))] = m.group(4)
    n_tab = len(srcs); ps = E.rd(os.path.join(E.EX, "script", "PointShopValidItemList.lua")); n_ps = 0
    for l in ps.splitlines():
        m = re.match(r"\s*(\d+)\s*,\s*--(.*)", l)
        if m:
            i = int(m.group(1)); n_ps += 1; ko.setdefault(i, m.group(2)); srcs[i] = "ambos" if i in srcs else "pointshop"
    KC = EQ.ko_char(); out = os.path.join(E.ROOT, "converted", "coordi"); os.makedirs(os.path.join(out, "cash"), exist_ok=True)
    rows = []; cells = []; nprt = 0; nmesh = 0
    for i in sorted(srcs):
        key = i // 10; en = N.get(i) or "Cash_Item_%d" % i; ch = KC.get(i)
        if ch is None:
            ch = next((v for k, v in CO.KO.items() if k in ko.get(i, "") and re.search(r"[(/]\s*" + k, ko[i])), None)
        sl = IT.slot_of(en, ko.get(i, "")); sl = "acessorio" if sl == "consumivel" else sl
        st = A.get(T.get(i, -1), {}); part = "-"; nm = "abta%d" % key
        pb, tb = EQ.sg(E.MODEL, nm + ".p3m"), EQ.sg(E.TEXI, nm + ".dds")
        if pb and tb:
            fp = os.path.join(E.SCR, nm + ".p3m"); open(fp, "wb").write(pb)
            try:
                m = C.parse_p3m(fp); im = Image.open(io.BytesIO(tb)); im.load()
                if m["nrec"] != m["nn"] - 1 or max(v[5] for v in m["V"]) >= 32 or min(v[5] for v in m["V"]) < 0: raise ValueError
                bs = CO.slot_of({v[5] for v in m["V"]}); s = 6 if sl == "arma" else bs
                CO.write_prt(os.path.join(out, "cash", "%d.prt" % key), m, im, s); part = "%d:cash/%d.prt" % (s, key); nprt += 1
                if s != 6: sl = EQ.SN[s] if bs != 5 else ("manto" if sl in ("manto", "acessorio") and False else sl)
            except Exception: pass
        ic = EQ.sg(E.KomIdx("sbta", ["Texture/sbta*.kom"]), "sbta%d.dds" % key) or EQ.sg(E.KomIdx("sbta", ["Texture/sbta*.kom"]), "sbta%03d.dds" % key)
        if ic is None:
            import depot; p = depot.path("sbta%03d.dds" % key); ic = open(p, "rb").read() if p else None
        c = -1
        if ic:
            try: cells.append(Image.open(io.BytesIO(ic)).convert("RGBA").resize((40, 40), Image.LANCZOS)); c = len(cells) - 1
            except Exception: pass
        rows.append((i, en, srcs[i], ch, sl, st, part, c))
    PER = 25 * 51; sheets = []
    for s in range(0, max(1, len(cells)), PER):
        cs = cells[s:s + PER]; at = Image.new("RGBA", (1000, max(1, (len(cs) + 24) // 25) * 40))
        for k, im in enumerate(cs): at.paste(im, (k % 25 * 40, k // 25 * 40))
        nmf = "cash_icons.tex" if len(cells) <= PER else "cash_icons%d.tex" % len(sheets); C.write_tex(at, os.path.join(out, nmf), 1000); sheets.append(nmf)
    L = ["# tools/cash_export.py. Cash = comentario 캐시/캐쉬 do ItemTable.lua (%d) + POINTSHOP_VALID_ITEM_LIST (%d). price=[EST]: precos nao existem nos arquivos" % (n_tab, n_ps),
         "# cash <id> <nome> src= char= slot= atk= def= hp= crit= price=[EST] icon=<tex> u= v= w= h= part=<slot>:<arquivo|->  (stats 0 = sem entrada na ItemAttributeTable)"]
    for i, en, sr, ch, sl, st, part, c in rows:
        ic = "icon=%s u=%d v=%d w=40 h=40" % (sheets[c // PER] if c >= 0 else "-", c % PER % 25 * 40, c % PER // 25 * 40) if c >= 0 else "icon=- u=0 v=0 w=0 h=0"
        L.append("cash %d %s src=%s char=%s slot=%s atk=%d def=%d hp=%d crit=%g price=[EST] %s part=%s%s" % (i, _br.token(BR.get(i) or en), sr, "-" if ch is None else ch, sl,
                 st.get("ATTACK", 0), st.get("DEFENCE", 0), st.get("VITALITY", 0), st.get("CRITICAL_ATTACK", 0), ic, part, _br.shop_tag(en)))
    open(os.path.join(out, "cash_items.txt"), "w", encoding="utf-8").write("\n".join(L) + "\n")
    print("cash", len(rows), "tabela", n_tab, "pointshop", n_ps, "com nome", sum(1 for r in rows if r[1] in N.values()), "com .prt", nprt, "icones", len(cells), "folhas", sheets,
          "com stats", sum(1 for r in rows if r[5]))
if __name__ == "__main__": main()

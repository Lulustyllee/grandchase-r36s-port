#!/usr/bin/env python3
"""Exporta historia/dialogos das dungeons -> converted/story/<dungeon>.txt + portraits/*.tex. Formato: docs/story.md
Fontes (extracted/): script/QuestDialogue.stg + script/etc.stg (tabelas de falas), script/DramaPhotoInfo.lua (retratos),
strjson/.str@br.json (textos pt-BR, queda para @us), fan_map/Dungeon_*.stg (triggers TGDialogue por stage), ui_tex/*.dds (texturas).
Uso: python -I tools/story_export.py"""
import os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import convert as C, _br
from PIL import Image
EX = C.EX; OUT = os.path.join(C.ROOT, "converted", "story")

def rd(p): return open(p, "rb").read().decode("cp949", "replace")

# ---- mini parser de tabelas Lua
TOK = re.compile(r'\s+|--\[\[.*?\]\]|--[^\n]*|"((?:[^"\\]|\\.)*)"|(-?\d+\.?\d*(?:[eE][-+]?\d+)?)|([A-Za-z_]\w*)|(.)', re.S)
def tokenize(t):
    out = []
    for m in TOK.finditer(t):
        if m.group(1) is not None: out.append(("s", m.group(1)))
        elif m.group(2) is not None:
            v = m.group(2); out.append(("n", float(v) if "." in v else int(v)))
        elif m.group(3) is not None: out.append(("i", m.group(3)))
        elif m.group(4) is not None: out.append(("p", m.group(4)))
    return out

class P:
    def __init__(s, toks, consts): s.t = toks; s.i = 0; s.c = consts
    def peek(s, k=0): return s.t[s.i + k] if s.i + k < len(s.t) else ("e", None)
    def value(s):
        k, v = s.peek()
        if (k, v) == ("p", "{"): return s.table()
        s.i += 1
        if k == "i": return s.c.get(v, v)
        if k == "p" and v == "-": return -s.value()
        return v
    def table(s):
        s.i += 1; arr = []; d = {}
        while True:
            k, v = s.peek()
            if k == "e": break
            if (k, v) == ("p", "}"): s.i += 1; break
            if (k, v) in (("p", ","), ("p", ";")): s.i += 1; continue
            if k == "i" and s.peek(1) == ("p", "="):
                s.i += 2; d[v] = s.value()
            elif (k, v) == ("p", "[") :
                s.i += 1; key = s.value(); s.i += 2; d[key] = s.value()
            else: arr.append(s.value())
        return dict(d, _a=arr)
    def top(s):
        r = {}
        while s.i < len(s.t):
            k, v = s.peek()
            if k == "i" and s.peek(1) == ("p", "="):
                s.i += 2; val = s.value(); r[v] = val
                if isinstance(val, (int, float, str)): s.c[v] = val
            else: s.i += 1
        return r

def parse(path, consts=None):
    c = consts if consts is not None else {}
    return P(tokenize(rd(path)), c).top(), c

def main():
    os.makedirs(os.path.join(OUT, "portraits"), exist_ok=True)
    S = _br.br(".str")
    def txt(i):
        return S.get(str(i), "")
    qd, consts = parse(os.path.join(EX, "script", "QuestDialogue.stg"))
    lines_by = {}
    for d in qd.get("dialogue", {}).get("_a", []):
        if isinstance(d, dict) and "name" in d: lines_by[d["name"]] = d["_a"]
    etc, _ = parse(os.path.join(EX, "script", "etc.stg"), dict(consts))
    for k, v in etc.items():
        if isinstance(v, dict) and v.get("_a") and all(isinstance(x, dict) for x in v["_a"]) and k not in lines_by:
            lines_by[k] = [x["_a"] for x in v["_a"]] if False else v["_a"]
    # DramaPhotoInfo
    dp, _ = parse(os.path.join(EX, "script", "DramaPhotoInfo.lua"))
    photos = {}
    for p in dp["DramaPhoto"]["_a"]:
        if isinstance(p, dict) and "DRAMA_SPEAKER" in p: photos[p["DRAMA_SPEAKER"]] = p
    used = set(); stats = dict(files=0, scenes=0, lines=0, missing=set())
    def fmt_line(e):
        side = "L" if e[0] == 0 else "R"
        sp = e[1]; sid = sp if isinstance(sp, int) else -1
        if sid == -1: who, port = "player", "-"
        else:
            who = txt(sid).strip().replace(" ", "_") or str(sid)
            port = "p%d" % sid if sid in photos else "-"
            if sid in photos: used.add(sid)
        tid = e[2]; text = txt(tid) if isinstance(tid, int) else ""
        if not text.strip() or tid == 20219: text = ""
        text = text.replace("\r", "").replace("\n", "\\n").strip()
        if isinstance(tid, int) and not txt(tid): stats["missing"].add(tid)
        out = ["say %s:%s %s %s" % (who, port, side, text)]
        extra = [x for x in e[3:]]
        for x in extra:
            if isinstance(x, str): out.append("camera " + x)
            elif isinstance(x, (int, float)): out.append("wait %d" % x)
        return out
    # fan_map
    for fn in sorted(os.listdir(os.path.join(EX, "fan_map"))):
        if fn.lower().startswith("category") or not fn.endswith(".stg") or re.search(r"-\d{4,}\.stg$", fn): continue
        try: st, _ = parse(os.path.join(EX, "fan_map", fn))
        except Exception as ex: print("ERRO", fn, ex); continue
        st = st.get('quest', st); scenes = []
        for key in sorted((k for k in st if re.fullmatch(r"stage\d+", k)), key=lambda k: int(k[5:])):
            n = int(key[5:])
            bossidx = set()
            for cat in st[key].values():
                if not isinstance(cat, dict): continue
                for tr in cat.values():
                    if not isinstance(tr, dict): continue
                    for f in (tr.get("Action") or {}).values():
                        if isinstance(f, dict) and "MonsterGenerater" in str(f.get("FuctionName")) and f.get("Boss") == 1: bossidx.add(f.get("Index"))
            for cname, cat in st[key].items():
                if not isinstance(cat, dict): continue
                for tname, tr in cat.items():
                    if not isinstance(tr, dict) or "Action" not in tr: continue
                    fs = lambda b: [v for k2, v in (tr.get(b) or {}).items() if isinstance(v, dict) and k2 != "_a"]
                    cond = fs("Condition"); act = fs("Action")
                    for a in act:
                        nm = str(a.get("FuctionName"))
                        if "DIALOGUE" not in nm.upper() or "Dialogue" not in a: continue
                        cn = [str(c.get("FuctionName")) for c in cond]
                        if all(x in ("TGTimer", "TG_CONDITION_TIMER") for x in cn): kind = "stage_start"
                        elif any(c.get("FuctionName") in ("TGKillMaster",) and c.get("MonIndex") in bossidx for c in cond): kind = "boss"
                        elif any(str(x.get("FuctionName")) in ("TGWin", "NextStage", "TGClearOfStage") for x in act) : kind = "clear"
                        else: kind = "trigger"
                        cd = ",".join(cn) or "none"
                        scenes.append((n, kind, tr.get("TriggerName", ""), cd, a["Dialogue"], a.get("OnOff", 1), a.get("SHOW_CHAR", -1)))
        if not scenes: continue
        stats["files"] += 1
        o = ["# %s  (gerado por tools/story_export.py)" % fn[:-4]]
        for n, kind, tn, cd, dn, onoff, sc in scenes:
            ls = lines_by.get(dn)
            if ls is None: o.append("# sem texto: %s" % dn); continue
            o.append("scene %s %d  # dialogue=%s cond=%s%s" % (kind, n, dn, cd, " off" if onoff == 0 else ""))
            for e in ls:
                if isinstance(e, dict) and "_a" in e: e = e["_a"]
                if len(e) < 3: continue
                o += ["  " + x for x in fmt_line(e)]; stats["lines"] += 1
            o.append("end"); stats["scenes"] += 1
        open(os.path.join(OUT, fn[:-4] + ".txt"), "w", encoding="utf-8").write("\n".join(o) + "\n")
    # retratos
    texdir = os.path.join(EX, "ui_tex"); cache = {}; n = 0; miss = []
    for sid in sorted(used):
        p = photos[sid]; tn = p["TEX_NAME"]
        path = os.path.join(texdir, tn)
        for lang in ("@br.dds", "@us.dds"):
            if not os.path.exists(path): path = os.path.join(texdir, tn.replace(".dds", lang))
        if not os.path.exists(path): miss.append(tn); continue
        if tn not in cache: cache[tn] = Image.open(path).convert("RGBA")
        im = cache[tn]
        sx = im.width / 512.0; sy = im.height / 512.0   # coords em px de uma textura 512 (EST)
        box = (int(p["TEX_TU1"] * sx), int(p["TEX_TV1"] * sy), int(p["TEX_TU2"] * sx), int(p["TEX_TV2"] * sy))
        C.write_tex(im.crop(box), os.path.join(OUT, "portraits", "p%d.tex" % sid)); n += 1
    print("dungeons", stats["files"], "cenas", stats["scenes"], "falas", stats["lines"], "retratos", n, "de", len(used), "faltam tex", sorted(set(miss)), "sem texto", len(stats["missing"]))
main()
with open(os.path.join(OUT, "index.txt"), "w", encoding="utf-8", newline="\n") as f: f.write("".join(n + "\n" for n in sorted(os.listdir(OUT)) if n.endswith(".txt") and n != "index.txt"))

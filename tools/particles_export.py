#!/usr/bin/env python3
"""Exporta efeitos visuais -> converted/fx/{fx.txt,bindings.txt,*.tex}. Formato em docs/particles.md.
Uso: python -I tools/particles_export.py [--all-chars]
Le SO dados do usuario: game_data/Stage/particle_script.kom (KTP = definicoes de particula em texto),
game_data/Texture/**/*.kom + ResSet/*.kom (dds), extracted/{Char_Script,ai,playertemplate,script}. Nada do exe/DLL."""
import os, re, sys, glob, struct, zlib, math, argparse, io
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import kom_extract as K
import convert as C
import chars_export as CE
from PIL import Image

ROOT = C.ROOT; GD = os.path.join(ROOT, "game_data"); EX = os.path.join(ROOT, "extracted")
OUT = os.path.join(ROOT, "converted", "fx")
PX = 320.0            # px da engine por unidade de mundo
MAXTEX = 256          # lado maximo dos .tex (RGBA4444)


def rd(p): return open(p, "rb").read().decode("cp949", "replace")

# ---------------------------------------------------------------- KTP
def ktp_files():
    d = os.path.join(EX, "particle_script")
    if not os.path.exists(os.path.join(d, "particles.lua")):
        import subprocess, sys; subprocess.run([sys.executable, os.path.join(ROOT, 'tools', 'kom_extract.py'), os.path.join(GD, 'Stage', 'particle_script.kom'), '--out', d, '--decrypt'])
    fs = [f for f in sorted(os.listdir(d)) if f.lower().endswith((".ktp", ".stg"))]
    return [os.path.join(d, f) for f in fs]

NUM = r"-?\d+(?:\.\d+)?(?:e-?\d+)?"
def val(s):
    """expressao -> lista de (lo,hi) por componente. random(a,b) = faixa; numero = (v,v)."""
    s = s.strip()
    m = re.match(r"(?:XYZ|XY|rgba|rgb)\s*\((.*)\)\s*$", s, re.I | re.S)
    if m: s = m.group(1)
    parts = []; depth = 0; cur = ""
    for ch in s:
        if ch == "(": depth += 1
        if ch == ")": depth -= 1
        if ch == "," and depth == 0: parts.append(cur); cur = ""
        else: cur += ch
    parts.append(cur); out = []
    for p in parts:
        p = p.strip(); r = re.match(r"random\s*\(\s*(%s)\s*,\s*(%s)\s*\)" % (NUM, NUM), p, re.I)
        if r: a, b = float(r.group(1)), float(r.group(2)); out.append((min(a, b), max(a, b)))
        else:
            try: v = float(p)
            except ValueError: v = 0.0
            out.append((v, v))
    return out
mid = lambda t: (t[0] + t[1]) / 2.0
half = lambda t: (t[1] - t[0]) / 2.0

SEQ_RE = re.compile(r'eventsequence\s+"([^"]+)"\s*\{(.*?)\n\s*\}', re.S)
def parse_ktp(text):
    res = []
    for name, body in SEQ_RE.findall(text):
        e = {"name": name, "ev": []}
        for line in body.splitlines():
            line = line.strip()
            m = re.match(r"at\s+(%s)\s+(\w+)\s*=\s*(.*)" % NUM, line)
            if m: e["ev"].append(("at", float(m.group(1)), float(m.group(1)), m.group(2).lower(), val(m.group(3)))); continue
            m = re.match(r"fade\s+so\s+from\s+(%s)\s+to\s+(%s)\s+(\w+)\s*=\s*(.*)" % (NUM, NUM), line)
            if m: e["ev"].append(("fade", float(m.group(1)), float(m.group(2)), m.group(3).lower(), val(m.group(4)))); continue
            m = re.match(r"(\w+)\s*=\s*(.*)", line)
            if m: e[m.group(1).lower()] = m.group(2).strip()
        res.append(e)
    return res

def keys(e, prop, default):
    """-> lista [(t, valor_ranges)] por breakpoint (random fica como faixa)."""
    cur = default; pts = []
    for kind, t0, t1, p, v in sorted([x for x in e["ev"] if x[3] == prop], key=lambda x: (x[1], 0 if x[0] == "at" else 1)):
        if kind == "at":      # `at` = mudanca brusca: o valor anterior vale ate t0 (conferido nos raios do Paradom: o raio nasce na ponta do corpo)
            if t0 > 0 and (pts or prop in ("velocity", "rotate")): pts.append((t0, cur))
            pts.append((t0, v)); cur = v
        else:
            if not pts or pts[-1][0] != t0: pts.append((t0, cur))
            pts.append((t1, v)); cur = v
    if not pts: pts = [(0.0, default)]
    return pts

# ---------------------------------------------------------------- texturas dds
_TEX = None
def tex_index():
    global _TEX
    if _TEX is not None: return _TEX
    _TEX = {}
    files = sorted(glob.glob(os.path.join(GD, "Texture", "**", "*.kom"), recursive=True)) + sorted(glob.glob(os.path.join(GD, "ResSet", "*.kom")))
    for p in files:
        try:
            with open(p, "rb") as fh: head = fh.read(0x48)
            hs = struct.unpack_from("<I", head, 0x44)[0]
            with open(p, "rb") as fh: d = fh.read(0x48 + hs + 16)
            v, ents, off, flag = K.read_index(d)
        except Exception: continue
        pos = off
        for e in ents:
            ro = off + e["rel_off"] if "rel_off" in e else pos
            pos = ro + e["csize"]
            if e["alg"] == 0 and e["name"].lower().endswith(".dds"):
                _TEX.setdefault(e["name"].lower(), (p, ro, e["csize"]))
    return _TEX

def load_dds(name):
    r = tex_index().get(name.lower())
    if not r: return None
    p, ro, cs = r
    with open(p, "rb") as fh: fh.seek(ro); raw = zlib.decompress(fh.read(cs))
    return Image.open(io.BytesIO(raw)).convert("RGBA")

TEXINFO = {}      # nome -> (arquivo .tex, w, h originais) ou None
def tex_file(name):
    k = name.lower()
    if k in TEXINFO: return TEXINFO[k]
    im = load_dds(name)
    if im is None: TEXINFO[k] = None; return None
    w0, h0 = im.size
    fn = re.sub(r"[^a-z0-9_+.-]", "_", os.path.splitext(k)[0]) + ".tex"
    if max(im.size) > MAXTEX:
        s = MAXTEX / max(im.size); im = im.resize((max(1, round(im.width * s)), max(1, round(im.height * s))), Image.LANCZOS)
    px = im.tobytes(); out = bytearray()
    for i in range(0, len(px), 4):
        r, g, b, a = px[i:i + 4]; out += struct.pack("<H", ((r >> 4) << 12) | ((g >> 4) << 8) | ((b >> 4) << 4) | (a >> 4))
    os.makedirs(OUT, exist_ok=True)
    open(os.path.join(OUT, fn), "wb").write(b"GCT1" + struct.pack("<HHI", im.width, im.height, 1) + bytes(out))
    TEXINFO[k] = (fn, w0, h0); return TEXINFO[k]

# ---------------------------------------------------------------- emissor -> linha fx
def f(x, n=3): return ("%." + str(n) + "g") % x
def fx_line(e):
    ti = tex_file(e.get("texture", "").strip('"').strip())
    if not ti: return None
    fn, tw, th = ti
    db = e.get("destblendmode", ""); sb = e.get("sourceblendmode", "")
    blend = "alpha" if ("INVSRCALPHA" in db or "INVSRCCOLOR" in db) else "add"
    life = mid(val(e.get("lifetime", "1"))[0]) or 0.01
    nz = lambda k, d: mid(val(str(e.get(k, d)).split("  ")[0] or str(d))[0])
    g = val(e.get("gravity", "XYZ(0,0,0)")); er = val(e.get("emitradius", "XYZ(0,0,0)"))
    vk = keys(e, "velocity", [(0, 0), (0, 0), (0, 0)]); v0 = vk[0][1]; v1 = vk[-1][1]
    sk = keys(e, "size", [(0, 0), (0, 0)]); ck = keys(e, "color", [(1, 1)] * 4); rk = keys(e, "rotate", [(0, 0)] * 3)
    kt = lambda t: max(0.0, min(1.0, t / life))
    sw = lambda v: mid(v[0]) * tw * PX
    asp = (mid(sk[0][1][1]) * th) / (mid(sk[0][1][0]) * tw) if mid(sk[0][1][0]) > 0 and mid(sk[0][1][1]) > 0 else 1.0
    if mid(sk[0][1][0]) <= 0 and len(sk) > 1 and mid(sk[-1][1][0]) > 0: asp = (mid(sk[-1][1][1]) * th) / (mid(sk[-1][1][0]) * tw)
    L = ["fx", e["name"], "tex=" + fn, "blend=" + blend, "life=" + f(life), "count=" + f(nz("numparticles", 1)),
         "rate=" + f(nz("emitrate", 1)), "dur=" + f(nz("killtime", 0)), "burst=" + f(nz("killnum", 0)),
         "vx=" + f(mid(v0[0]) * PX, 4), "vy=" + f(mid(v0[1]) * PX, 4), "spread=" + f(half(v0[0]) * PX, 4), "spready=" + f(half(v0[1]) * PX, 4)]
    if (v1 is not v0) and (mid(v1[0]), mid(v1[1])) != (mid(v0[0]), mid(v0[1])):
        L += ["vx1=" + f(mid(v1[0]) * PX, 4), "vy1=" + f(mid(v1[1]) * PX, 4), "spread1=" + f(half(v1[0]) * PX, 4), "spready1=" + f(half(v1[1]) * PX, 4)]
    if len(vk) > 1: L.append("vkeys=" + ",".join("%s:%s:%s:%s:%s" % (f(kt(t), 3), f(mid(v[0]) * PX, 4), f(mid(v[1]) * PX, 4), f(half(v[0]) * PX, 4), f(half(v[1]) * PX, 4)) for t, v in vk))
    if any(abs(c) > 1e-6 for _t, v in rk for r in v for c in r): L.append("rkeys=" + ",".join("%s:%s" % (f(kt(t), 3), ":".join([f(mid(c), 4) for c in v] + [f(half(c), 4) for c in v])) for t, v in rk))   # x:y:z e meia-faixa; ordem Z, X, Y
    L += ["gx=" + f(mid(g[0]) * PX, 4), "gy=" + f(mid(g[1]) * PX, 4),
          "ex=" + f(mid(er[0]) * PX, 4), "ey=" + f(mid(er[1]) * PX, 4), "erx=" + f(half(er[0]) * PX, 4), "ery=" + f(half(er[1]) * PX, 4),
          "scale0=" + f(sw(sk[0][1]), 4), "scale1=" + f(sw(sk[-1][1]), 4)]
    if abs(asp - 1) > 0.02: L.append("asp=" + f(asp, 3))
    L += ["alpha0=" + f(mid(ck[0][1][3])), "alpha1=" + f(mid(ck[-1][1][3])),
          "rgb0=%02x%02x%02x" % tuple(int(max(0, min(1, mid(ck[0][1][i]))) * 255 + .5) for i in range(3)),
          "rgb1=%02x%02x%02x" % tuple(int(max(0, min(1, mid(ck[-1][1][i]))) * 255 + .5) for i in range(3))]
    rz = rk[0][1][2]; rz1 = rk[-1][1][2]
    L += ["rot=" + f(mid(rz), 4), "rotr=" + f(half(rz), 4), "rot1=" + f(mid(rz1), 4)]
    sh = lambda v: mid(v[1]) * th * PX   # altura tem chaves proprias: size = XY(larg, alt)
    if len(sk) > 1 or abs(asp - 1) > 0.02: L.append("hkeys=" + ",".join("%s:%s" % (f(kt(t), 3), f(sh(v), 4)) for t, v in sk))
    if len(sk) > 1: L.append("skeys=" + ",".join("%s:%s" % (f(kt(t), 3), f(sw(v), 4)) for t, v in sk))
    if len(ck) > 2:
        L.append("akeys=" + ",".join("%s:%s" % (f(kt(t), 3), f(mid(v[3]), 3)) for t, v in ck))
        L.append("ckeys=" + ",".join("%s:%02x%02x%02x" % (f(kt(t), 3), *[int(max(0, min(1, mid(v[i]))) * 255 + .5) for i in range(3)]) for t, v in ck))
    L += ["layer=" + f(nz("layer", 0)), "frames=1x1", "fps=0"]
    return " ".join(L)

# ---------------------------------------------------------------- scripts -> bindings
CALL = re.compile(r'(\w+):(AddParticle\w*|AddTraceParticle\w*)\s*\(\s*"([^"]+)"\s*((?:,[^()]*?)?)\)')
def nums(s):
    out = []
    for a in s.split(","):
        a = a.strip()
        if not a: continue
        try: out.append(float(a))
        except ValueError: out.append(0.0)
    return out

def call_off(who, fn, args):
    """-> (x, y, nodir) em unidades de mundo (y para cima). Assinaturas: docs/particles.md."""
    n = nums(args); g = lambda i: n[i] if i < len(n) else 0.0
    nodir = "NoDirection" in fn
    if who != "Player":                                  # monstro: (nome, x, y)
        return g(0), g(1), nodir
    if "NoDirectionPos" in fn: return g(1), g(2), True    # (nome, qtd, x, y[, trace])
    if "Pos" in fn:
        if "WithTrace" in fn: return g(2), g(3), nodir    # (nome, qtd, fXDir, x, y, trace)
        return g(1), g(2), nodir                          # (nome, qtd, x, y)
    return g(1), 0.0, nodir                               # (nome, qtd, x)

SKIP_COND = re.compile(r"CheckSetEquipItem|CheckEquipItem|IsMagicEffect|Skill|SKILL|bSkill|Mode|MODE|IsOldMotion|Elemental", re.I)
def frames_calls(body):
    """percorre o corpo da funcao; devolve [(frame, nome, fn, args, who)] ignorando blocos condicionados a skill/buff."""
    stack = []; out = []
    for line in body.splitlines():
        s = line.strip()
        m = re.match(r"(?:else)?if\b(.*)\bthen\b", s)
        if s.startswith("elseif"):
            if stack: stack[-1] = m.group(1) if m else ""
        elif m: stack.append(m.group(1))
        elif re.match(r"(for|while)\b.*\bdo\b", s) or re.match(r"function\b", s): stack.append("")
        elif re.match(r"else\b", s):
            if stack and not stack[-1].startswith("\0"): stack[-1] = "\0" + stack[-1]       # ramo else
        # chamadas na linha (antes de fechar blocos)
        def _skip(c):
            els = c.startswith("\0"); c = c.lstrip("\0")
            if "iFrame" in c: return False
            if "IsRight" in c:                                  # so o ramo "virado para a direita" (a engine espelha)
                neg = bool(re.search(r"\bnot\b|==\s*false|~=\s*true", c))
                return els != neg
            return bool(SKIP_COND.search(c))
        if not any(_skip(c) for c in stack):
            fr = 0
            for c in stack:
                mm = re.search(r"iFrame\s*(==|>=)\s*(\d+)", c)
                if mm: fr = int(mm.group(2))
                else:
                    mm = re.search(r"iFrame\s*>\s*(\d+)", c)
                    if mm: fr = int(mm.group(1)) + 1
            for who, fn, name, args in CALL.findall(s):
                out.append((fr, name, fn, args, who))
        # fecha blocos
        for _ in re.findall(r"\bend\b", re.sub(r'"[^"]*"', "", s)):
            if stack: stack.pop()
        if re.match(r"(?:else)?if\b", s) and re.search(r"\bend\b\s*$", s) is None and False: pass
    return out

def char_binds(c, n2i, seqs, j=0):
    N = CE.NAMES[c]; T = CE.load_template(c, j); key = str(c) if j == 0 else "%d_%d" % (c, j)
    if not T: return []
    rid = lambda s: n2i.get(s, -1) if s and not re.match(r"-?\d+$", s) else (int(s) if s else -1)
    ids = {}
    a1, ae = rid(T["ATK1"]), rid(T["ATKEND"]); combo = []
    if a1 >= 0:
        combo = list(range(a1, max(a1, ae) + 1))
        n1, n2 = T["ATK1"], T["ATKEND"]
        if n1 and n2 and n1 != n2 and n1.startswith("MID_") and n2.startswith("MID_"):
            t1, t2 = re.split(r"(\d+)", n1), re.split(r"(\d+)", n2)
            d = [q for q in range(len(t1)) if len(t1) == len(t2) and t1[q] != t2[q]]
            if len(d) == 1 and t1[d[0]].isdigit():
                nm = ["".join(t1[:d[0]] + [str(q)] + t1[d[0] + 1:]) for q in range(int(t1[d[0]]), int(t2[d[0]]) + 1)]
                if all(x in n2i for x in nm): combo = [n2i[x] for x in nm]
        combo = combo[:5]
    for k, i in enumerate(combo): ids["atk%d" % (k + 1)] = i
    ids["dashatk"] = rid(T["DASH_ATK"]); ids["airatk"] = rid(T["JUMP_ATK"])
    for k, s in enumerate(CE.specials(T, max(c, 0), j, n2i)): ids["sp%d" % (k + 1)] = rid(s) if s else -1
    if c == 0: ids["flyatk"] = n2i.get("MID_ELESIS_FLYATK", -1)
    i2n = {}
    for n, i in n2i.items(): i2n.setdefault(i, []).append(n)
    F = {n: v[1] for n, v in CE.script_funcs(c)[0].items()}
    res = []
    for an, mid_ in ids.items():
        if mid_ is None or mid_ < 0: continue
        body = next((F[n] for n in i2n.get(mid_, []) if n in F), None)
        if body is None: continue
        # corpo termina no proximo "Player_Action" (ja separado pelo split); corta funcoes seguintes nao-Player_Action
        for fr, name, fn, args, who in frames_calls(body):
            if who != "Player" or name not in seqs: continue
            x, y, nd = call_off(who, fn, args)
            res.append("bind char %s %s %d %s x=%s y=%s%s" % (key, an, fr, name, f(x * PX, 4), f(y * PX, 4), " nodir=1" if nd else ""))
    return res

def boss_map():
    """AI -> [(MON_NAME, id)] so dos monstros com barra de chefe (script/BossHPImageInfo.lua)."""
    bh = set(re.findall(r"MON_\w+", rd(os.path.join(EX, "script", "BossHPImageInfo.lua"))))
    t = rd(os.path.join(EX, "script", "MonsterTemplate.stg"))
    m = {}
    for mm in re.finditer(r"--\s*(MON_\w+)[^\n]*\n\s*\{\s*ID\s*=\s*(\d+)\s*,\s*strAIFileName\s*=\s*\"AI_(\w+)\.lua\"", t):
        if mm.group(1) in bh: m.setdefault(mm.group(3).lower(), []).append((mm.group(1), int(mm.group(2))))
    return m

def mon_binds(seqs):
    d = os.path.join(EX, "ai"); res = []; BM = boss_map()
    for fl in sorted(os.listdir(d)):
        m = re.match(r"AI_(\w+)\.lua$", fl, re.I)
        if not m: continue
        tipo = m.group(1)
        if tipo.lower() not in BM: continue
        t = CE.nocomment(rd(os.path.join(d, fl)))
        parts = re.split(r"^function\s+(\w+)\s*\(([^)]*)\)", t, flags=re.M)
        for i in range(1, len(parts), 3):
            fname, params, body = parts[i], parts[i + 1], parts[i + 2]
            if "iFrame" not in params: continue
            atk = re.sub(r"Func$", "", fname)
            if atk.lower().startswith(tipo.lower() + "_"): atk = atk[len(tipo) + 1:]
            for fr, name, fn, args, who in frames_calls(body):
                if who == "Player" or "Trace" in fn or name not in seqs: continue
                x, y, nd = call_off("Monster", fn, args)
                for mn, mi in BM[tipo.lower()]:
                    res.append("bind mon %s %s %s frame=%d x=%s y=%s%s id=%d ai=%s" % (mn, atk, name, fr, f(x * PX, 4), f(y * PX, 4), " nodir=1" if nd else "", mi, tipo))
    return res

def main():
    ap = argparse.ArgumentParser(); a = ap.parse_args()
    seqs = {}
    for p in ktp_files():
        for e in parse_ktp(rd(p)): seqs.setdefault(e["name"], []).append(e)
    print("sequencias: %d (%d emissores)" % (len(seqs), sum(len(v) for v in seqs.values())))
    n2i = CE.load_enum()
    binds = []
    for c in range(20):
        for j in range(4):
            if not os.path.exists(os.path.join(CE.PT, "playertemplate%d_%d.lua" % (c, j))): continue
            try: binds += char_binds(c, n2i, seqs, j)
            except Exception as ex: print("char %d/%d: %r" % (c, j, ex))
    binds += mon_binds(seqs)
    gen = []
    for n in range(1, 11):
        if "Lv_Up_%02d" % n in seqs: gen.append("bind levelup Lv_Up_%02d" % n)
    for n in range(1, 5):
        if "Bossgate_%02d" % n in seqs: gen.append("bind gate Bossgate_%02d" % n)
    # impacto generico: nao ha sequencia generica nos KTP (faiscas de golpe sao desenhadas pelo exe) -> emissor sintetico [EST] com spark0.kom
    synth = []
    ti = tex_file("spark00.dds")
    if ti:
        fn = ti[0]
        synth.append("fx hit_spark tex=%s blend=add life=0.25 count=8 rate=200 dur=0.05 burst=8 vx=0 vy=0 spread=260 spready=260 spread1=0 spready1=0 gx=0 gy=-300 "
                     "ex=0 ey=0 erx=6 ery=6 scale0=40 scale1=8 alpha0=1 alpha1=0 rgb0=ffffff rgb1=ffc040 rot=0 rotr=180 rot1=0 layer=9 frames=1x1 fps=0   # [EST] sintetico" % fn)
        gen.append("bind hit hit_spark")
    need = []
    for b in binds + gen:
        parts = b.split()
        nm = parts[5] if parts[1] == "char" else parts[4] if parts[1] == "mon" else parts[2]
        if nm in seqs and nm not in need: need.append(nm)
    for cp in sorted(glob.glob(os.path.join(ROOT, "converted", "chars", "*", "char.txt"))):      # fx= das linhas skillatk (tools/skillatk_export.py)
        for ln in open(cp, encoding="utf-8"):
            if ln.startswith("skillatk "):
                for tok in ln.split():
                    if tok.startswith("fx=") and tok != "fx=-":
                        for e in tok[3:].split(","):
                            nm = e.rsplit("@", 1)[0]
                            if nm in seqs and nm not in need: need.append(nm)
    os.makedirs(OUT, exist_ok=True)
    lines = ["# gerado por tools/particles_export.py (KTP de Stage/particle_script.kom). px = unidade*320; y para cima; ver docs/particles.md"]
    miss = 0; kept = set()
    for nm in sorted(need):
        for e in seqs[nm]:
            ln = fx_line(e)
            if ln: lines.append(ln); kept.add(nm)
            else: miss += 1
    lines += synth
    open(os.path.join(OUT, "fx.txt"), "w", encoding="utf-8").write("\n".join(lines) + "\n")
    ok = [b for b in binds + gen if (b.split()[5] if b.split()[1] == "char" else b.split()[4] if b.split()[1] == "mon" else b.split()[2]) in kept | {"hit_spark"}]
    hdr = ["# gerado por tools/particles_export.py. Ver docs/particles.md",
           "# bind char <id> <atk> <frame> <fx> x= y= [nodir=1] | bind hit <fx> | bind gate <fx> | bind levelup <fx> | bind mon <tipo> <atk_id> <fx> frame= x= y="]
    open(os.path.join(OUT, "bindings.txt"), "w", encoding="utf-8").write("\n".join(hdr + sorted(set(ok), key=ok.index)) + "\n")
    print("fx: %d sequencias, %d emissores sem textura, %d texturas, %d binds (char %d, mon %d)" % (
        len(kept), miss, len([v for v in TEXINFO.values() if v]), len(ok), sum(1 for b in ok if b.startswith("bind char")), sum(1 for b in ok if b.startswith("bind mon"))))
    print("texturas ausentes:", sorted(k for k, v in TEXINFO.items() if not v)[:20])

if __name__ == "__main__": main()

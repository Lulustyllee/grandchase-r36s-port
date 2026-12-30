#!/usr/bin/env python3
"""Efeitos visuais e sons das TRANSFORMACOES (converted/chars/form_*), no mesmo formato das classes normais.
Uso: python tools/forms_fx_export.py     (nao toca em converted/fx nem converted/sound; tudo sai em converted/_new/)
Saida: converted/_new/fx/bindings_forms.txt  "bind char form_<nome> <atk|start|end|off> <frame> <fx> x= y= [nodir=1]"
       converted/_new/fx/fx_forms.txt        linhas fx das sequencias que ainda nao estao em converted/fx/fx.txt  (+ *.tex novas)
       converted/_new/sound/charsfx_forms.txt "snd form_<nome> <atk|run|jump|hit|down|die|start|end|off> <frame> <arquivo>" e sound/cs/*.wav novos
Reaproveita particles_export (KTP, call_off, fx_line), o avaliador de condicoes de special_dmg_export e a logica de charsfx_export. Le so dados do usuario."""
import os, re, sys, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import chars_export as CE, combat_export as CB, forms_export as FE, particles_export as PE, special_dmg_export as SD

ROOT = CE.ROOT; CONV = os.path.join(ROOT, "converted"); NEW = os.path.join(CONV, "_new")
START = {"wolf": ["MID_WOLF_FORM_START"], "nephillim": ["MID_NEPHILLIM_FORM_START"], "mdan": ["MID_RYAN4_FORM_START"],
         "rin_evil": ["MID_RIN4_FORM_EVIL_START"], "rin_goddess": ["MID_RIN4_FORM_GODDESS_START"]}
OFF = {"rin_evil": "MID_RIN4_FORM_EVIL_OFF_START", "rin_goddess": "MID_RIN4_FORM_GODDESS_OFF_START"}      # desfazer a forma (so a Rin tem golpe proprio)
LEARN = {"rin_evil": {"SID_RIN2_SELECT_EVIL"}, "rin_goddess": {"SID_RIN2_SELECT_GODDESS"}}               # caminho escolhido na arvore
SND = re.compile(r'(Player):(PlaySound(?:ForCharIndex)?)\s*\(\s*"?(\d+)"?\s*((?:,[^()]*)?)\)')
PCALL = re.compile(r'(\w+):(AddParticle\w*|AddTraceParticle\w*)\s*\(\s*"([^"]+)"\s*((?:,[^()]*?)?)\)')

def sound_resolver():
    s = CE.rd(os.path.join(CE.EX, "script", "sound.stg")); D = dict(re.findall(r'ID\s*=\s*"(\w+)"\s*,\s*FILENAME\s*=\s*"([^"]+)"', s)); K = {}
    for l in open(os.path.join(ROOT, "build", "kom_index.txt"), encoding="utf-8", errors="replace"):
        p = l.rstrip("\n").split(" | ")
        if len(p) == 2 and p[1].lower().endswith((".wav", ".ogg")): K.setdefault(p[1].lower(), p[0].replace("\\", "/"))
    def res(i):
        f = D.get(i)
        if not f: return None
        b, _, e = f.lower().rpartition(".")
        return next((x for x in (b + "@br." + e, f.lower(), b + "@kr." + e, b + "@us." + e) if x in K), None)
    return res, K

def main():
    n2i = CE.load_enum(); i2n = collections.defaultdict(list); CE.idx_init()
    for n, i in n2i.items(): i2n[i].append(n)
    seqs = collections.defaultdict(list)
    for p in PE.ktp_files():
        for e in PE.parse_ktp(PE.rd(p)): seqs[e["name"]].append(e)
    SD.load(); res, K = sound_resolver(); binds = []; snds = []; use = {}; stat = {}; miss = collections.Counter()
    for form, D in FE.FORMS.items():
        c = D["c"]; T = FE.load_form(os.path.join(CE.PT, D["tpl"])); key = "form_" + form; F = CE.script_funcs(c)[0]
        cp = open(os.path.join(CONV, "chars", key, "char.txt"), encoding="utf-8").read().split("\n"); have = {l.split()[1] for l in cp if l.startswith("anim ")}
        ids = {a: m for a, m in CB.motion_ids(T, n2i, c, 0).items() if a in have and m is not None and m >= 0}
        for a, names in (("start", START[form]), ("end", [T["end_motion"]]), ("off", [OFF.get(form)])):
            for n in names:
                if n and n in n2i: ids[a] = n2i[n]
        st = stat[form] = collections.OrderedDict()
        for a, mid in ids.items():
            mn = next((n for n in i2n.get(mid, []) if n in F), None)
            if not mn: st[a] = "sem script"; continue
            body = SD.flatten(mn, F); fi = CB.frm_info(mid); nf = fi[0] if fi else 60; SD.CTX.update(skills=LEARN.get(form, set()), nf=nf); nb = ns = nd = 0; seen = set()
            for fr, name, fn, args, who in SD.walk(body, PCALL):
                if who != "Player": continue
                if name not in seqs: miss[name] += 1; continue
                x, y, nd_ = PE.call_off(who, fn, args); l = "bind char %s %s %d %s x=%s y=%s%s" % (key, a, fr, name, PE.f(x * PE.PX, 4), PE.f(y * PE.PX, 4), " nodir=1" if nd_ else "")
                if l not in seen: seen.add(l); binds.append(l); nb += 1
            # particulas presas aos objetos de dano do golpe (CHILD_PARTICLE da tabela Damage)
            if a not in ("idle", "walk", "run", "jump"):
                for fr, x, y, name in dt_particles(mn, F, nf, LEARN.get(form, set())):
                    if name not in seqs: miss[name] += 1; continue
                    l = "bind char %s %s %d %s x=%s y=%s" % (key, a, fr, name, PE.f(x * PE.PX, 4), PE.f(y * PE.PX, 4))
                    if l not in seen: seen.add(l); binds.append(l); nd += 1
            ds = set()
            if a not in ("idle", "walk"):
                for fr, sid, fn, args, who in SD.walk(body, SND):
                    f = res(sid)
                    if f and (fr, f) not in ds: ds.add((fr, f)); use[f] = 1; snds.append("snd %s %s %d %s" % (key, a, fr, f.replace(" ", "_"))); ns += 1
            st[a] = "%d+%d fx, %d sons" % (nb, nd, ns)
        t = CE.nocomment(CE.rd(os.path.join(CE.PT, D["tpl"]))); m = re.search(r"\bSound\s*=\s*\{([^}]*)\}", t)
        for k, v in (re.findall(r"(\w+)\s*=\s*(\d+)", m.group(1)) if m else []):
            r = {"AH": "hit", "AHH": "down", "AHHH": "die", "STAND": "stand"}.get(k); f = res(v) if r else None
            if f: use[f] = 1; snds.append("snd %s %s 0 %s" % (key, r, f.replace(" ", "_"))); st[r + "(voz)"] = f
    # --- fx novas
    PE.OUT = os.path.join(NEW, "fx"); os.makedirs(PE.OUT, exist_ok=True); old = set()
    for l in open(os.path.join(CONV, "fx", "fx.txt"), encoding="utf-8"):
        if l.startswith("fx "): old.add(l.split()[1])
    names = sorted({b.split()[5] for b in binds}); lines = []; dead = set(); reuse = 0
    for nm in names:
        if nm in old: reuse += 1; continue
        ls = [q for q in (PE.fx_line(e) for e in seqs[nm]) if q]
        if ls: lines += ls
        else: dead.add(nm)
    binds = [b for b in binds if b.split()[5] not in dead]; ntex = 0
    for f in sorted(os.listdir(PE.OUT)):              # textura que o jogo ja tem nao precisa ir junto
        if f.endswith(".tex"):
            if os.path.exists(os.path.join(CONV, "fx", f)): os.remove(os.path.join(PE.OUT, f))
            else: ntex += 1
    open(os.path.join(PE.OUT, "fx_forms.txt"), "w", encoding="utf-8", newline="\n").write("\n".join(["# tools/forms_fx_export.py: acrescentar ao fim de fx.txt"] + lines) + "\n")
    open(os.path.join(PE.OUT, "bindings_forms.txt"), "w", encoding="utf-8", newline="\n").write("\n".join(["# tools/forms_fx_export.py: acrescentar ao fim de bindings.txt"] + binds) + "\n")
    # --- sons
    od = os.path.join(NEW, "sound"); cs = os.path.join(od, "cs"); os.makedirs(cs, exist_ok=True); by = collections.defaultdict(list); nw = bad = 0; lost = set()
    for f in use:
        if not os.path.exists(os.path.join(CONV, "sound", "cs", f.replace(" ", "_"))): by[K[f]].append(f)
    for kom, fs in sorted(by.items()):
        rel = kom.split("game_data/", 1)[-1]; I = CE.KomIdx("snd_" + re.sub(r"\W", "_", rel), [rel])
        for f in fs:
            b = I.get(f)
            if not b: bad += 1; lost.add(f.replace(" ", "_")); continue
            open(os.path.join(cs, f.replace(" ", "_")), "wb").write(b); nw += 1
    snds = [l for l in snds if l.split()[4] not in lost]
    open(os.path.join(od, "charsfx_forms.txt"), "w", encoding="utf-8", newline="\n").write("\n".join(snds) + "\n")
    for k, st in stat.items(): print(k, "| binds=%d sons=%d |" % (sum(1 for b in binds if " form_%s " % k in b), sum(1 for l in snds if l.startswith("snd form_%s " % k))), "; ".join("%s: %s" % q for q in st.items()))
    print("fx: %d sequencias usadas, %d ja existiam, %d linhas novas, %d sem textura, %d texturas novas | sons: %d linhas, %d wav novos, %d sem dados" % (len(names), reuse, len(lines), len(dead), ntex, len(snds), nw, bad))
    print("sequencias citadas e ausentes dos KTP:", dict(miss))

_CP = {}
def child_particles(n, depth=0):
    """CHILD_PARTICLE da tabela Damage[n] (com heranca): [(nome, dx, dy, vida_restante|None)]"""
    if not _CP:
        for f in sorted(os.listdir(CE.CS)):
            if not f.lower().endswith((".stg", ".lua")): continue
            t = SD.strip(CE.rd(os.path.join(CE.CS, f)))
            for m in re.finditer(r"^[ \t]*Damage\[(DT_\w+)\]\s*=\s*\{", t, re.M):
                b = SD.block(t, m.end() - 1); q = re.search(r"\bCHILD_PARTICLE\s*=\s*\{", b); s = re.search(r'\bPARTICLE_SEQNAME\s*=\s*"([^"]+)"', b)
                if q or s: _CP.setdefault(m.group(1), (SD.rows(SD.block(b, q.end() - 1)) if q else []) + ([['"%s"' % s.group(1)]] if s else []))
    if n in _CP: return _CP[n]
    p = SD.RAW.get(n, {}).get("PARENT"); return child_particles(p, depth + 1) if p and depth < 6 else []

def dt_particles(mn, F, nf, learned=()):
    """segue os objetos do golpe; { "nome", emitmin, emitmax, traco, x, y, vida } -> (frame, x, y, nome) em unidades de mundo."""
    b = SD.flatten(mn, F); loc = dict(re.findall(r"local\s+(\w+)\s*=\s*(DT_\w+)", b)); SD.CTX.update(skills=set(learned), nf=nf); out = []
    def follow(n, t, x0, y0, d):
        g = SD.tab(n)
        if not g or d > 5: return
        life = g.get("START_LIFE", 1.0); lc = abs(g.get("LIFE_CHANGE", -1.0)) or 1.0; x = x0 + g.get("START_LOCATE_X", 0.0); y = y0 + g.get("START_LOCATE_Y", 0.0)
        for r in child_particles(n):
            v = SD.tnum(r[6], None) if len(r) > 6 else None; k = max(0, int((life - v) / lc)) if v else 0
            out.append((int(t + k), x + SD.tnum(r[4] if len(r) > 4 else 0), y + SD.tnum(r[5] if len(r) > 5 else 0), r[0].strip('"')))
        for r in g.get("AUTO_DAMAGE", []):
            if r and r[0].startswith("DT_"):
                time = len(r) > 5 and re.search(r"(?<![A-Z_])TIME_AUTO", r[5]); k = max(0, int((life - SD.tnum(r[3] if len(r) > 3 else 0)) / lc)) if time else 0
                if time: follow(r[0], t + k, x + SD.tnum(r[1]), y + SD.tnum(r[2]), d + 1)      # so os por tempo: os de contato dependem de acertar
    for fr, a, fn, args, who in SD.walk(b):
        if fn.startswith("AddDamage"):
            dt = SD.dt_of(a, loc)
            if dt: follow(dt, fr, 0.0, 0.0, 0)
    lim = nf - 1
    return [q for q in out if q[0] <= lim]            # a engine so dispara efeitos dentro da animacao

if __name__ == "__main__": main()

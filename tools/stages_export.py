#!/usr/bin/env python3
"""Exporta as dungeons do GrandChase Classic (todos os continentes) para converted/stages/<slug>_NN/.
Uso: python tools/stages_export.py --all [--only slug,slug] [--force] [--jobs N]     (sem -I: Pillow/numpy no site-packages do usuario)
Fontes (so arquivos de dados do usuario): extracted/{fan_map,script,ai,Char_Script} (kom_extract.py --decrypt) e game_data/*.kom
(Model, Motion, Texture, ResSet) lidos via tools/depot.py (cache em extracted/_gen/).
Saida:
  converted/stages/dungeons.txt            dungeon <id> <nome_en> <continente> <primeiro_dir>   (ordem do jogo)
  converted/stages/<slug>_NN/stage.txt     layers/plats/spawns/gate/next/stats (formato de docs/gameplay_dados.md)
  converted/stages/_mon/                   modelos+anims de monstros (compartilhados; stage.txt referencia ../_mon/x)
  converted/stages/_tex/                   texturas de camadas (recortes de atlas; compartilhadas, ../_tex/x)
Pre-fase: a ordem dos estagios vem do grafo questtilemap do dungeon_*.stg (D_Path: 1=dir 2=baixo 4=esq 8=cima; Flag 1=inicio 2=chefe).
Estagios sem .lua/.stg no depot (SoiledBasement, Specter_Hallways) sao pulados e registrados em converted/stages/export.log."""
import os, re, sys, json, shutil, traceback, struct
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from PIL import Image
import convert as C
import stage_export as S
import depot

ROOT, EX = C.ROOT, C.EX
OUTBASE = os.path.join(ROOT, "converted", "stages")
MONDIR = os.path.join(OUTBASE, "_mon")
TEXDIR = os.path.join(OUTBASE, "_tex")
PREVDIR = os.path.join(EX, "_gen", "previews")
FAN = os.path.join(EX, "fan_map")
GC_PX_PER_UNIT = 400.0
BOSS_IDS = set()
FPS = 55.0
# Escala do mundo (descoberta nos proprios dados, ver docs/gameplay_dados.md "Escala"):
#  - tile de foothold = 16 px de editor = 0.05 unidade de mundo  => 1 unidade = 320 px (x e y iguais)
#  - triggers/AI/monstros usam px do GC a 400 px/unidade (tela 800x600 = 2.0 x 1.5 un.); a tela do R36S (640x480)
#    mostra o MESMO campo (2.0 x 1.5 un.) a 320 px/un.  => todo valor em px do GC * PXS vira px da engine.
UNIT = 320.0
PXS = 0.8
VIEW_W, VIEW_H = 640.0, 480.0
LAYER_HSCALE = 1.0
PLAYER = dict(hp=5500, atk=639)
CONT = {"WORLDMAP_BERMESIA": "Bermesia", "WORLDMAP_BERMESIA_SERDIN": "Bermesia", "WORLDMAP_BERMESIA_CANAVAN": "Bermesia",
        "WORLDMAP_ELIA": "Elia", "WORLDMAP_XENEA": "Xenia", "WORLDMAP_SILVERLAND": "Silverland", "WORLDMAP_ATUM": "Atum",
        "WORLDMAP_ACHAEMEDIA": "Achaemedia", "WORLDMAP_FLOSLAND": "Flosland", "WORLDMAP_DEVILDOM": "Devildom"}


def rd(p): return open(p, "rb").read().decode("cp949", "replace").replace("\r", "")


_FAN = {}
def fan(name):
    if not _FAN:
        for f in os.listdir(FAN): _FAN[f.lower()] = os.path.join(FAN, f)
    return _FAN.get(name.lower())


# ---------------------------------------------------------------- lista de dungeons (ordem do jogo)
def dungeon_list():
    enum = {m.group(1): int(m.group(2)) for m in re.finditer(r"(GC_GM_\w+)\s*=\s*(\d+)", rd(os.path.join(EX, "script", "Enum.stg")))}
    t = rd(os.path.join(EX, "script", "DungeonInfo.lua"))
    i = t.find("WorldMapDungeonInfo = {"); j = t.find("WorldMapParticleInfo")
    order = [m.group(1) for m in re.finditer(r"\{\s*(GC_GM_QUEST\d+)\s*,\s*\w+\s*,\s*-?\d+\s*\}", t[i:j])]
    i = t.find("\nDungeonInfo = {"); j = t.find("DungeonTipList")
    info = {}
    for n, b in re.findall(r"\{\s*DUNGEON_ID\s*=\s*(\w+),(.*?)\n\t\},", t[i:j], re.S):
        ty = re.search(r"DUNGEON_TYPE\s*=\s*(\w+)", b); wi = re.search(r"WORLDMAP_INFO\s*=\s*\{\s*\{\s*(\w+)", b)
        if ty and wi: info[n] = (ty.group(1), wi.group(1))
    it = rd(os.path.join(EX, "script", "InitTriggerInfo.lua"))
    trig = {int(b): a for a, b in re.findall(r"--(\w[^\s=]*)\s*=?\s*\n\s*\{\s*\n\s*ID\s*=\s*(\d+)", it)}
    out = []
    for q in order:
        if q not in info or info[q][0] != "DUNGEON_TYPE_NORMAL" or info[q][1] not in CONT: continue
        did = enum[q]; nm = trig.get(did)
        out.append(dict(id=did, trig=nm, cont=CONT[info[q][1]], quest=q))
    # dungeons fora do mapa-mundi (heroi, revezamento, raid, infinito, evento): continente "Hero"/"Event"
    for n, b in re.findall(r"\{\s*DUNGEON_ID\s*=\s*(\w+),(.*?)\n\t\},", t[i:j], re.S):
        ty = re.search(r"DUNGEON_TYPE\s*=\s*DUNGEON_TYPE_(\w+)", b)
        if ty and ty.group(1) != "NORMAL" and enum.get(n) in trig:
            out.append(dict(id=enum[n], trig=trig[enum[n]], cont="Event" if ty.group(1) == "EVENT" else "Hero", quest=n))
    return out


def exp_gp():
    t = rd(os.path.join(EX, "script", "Dungeon_ExpGp.lua")); out = {}
    for m in re.finditer(r"DungeonID\s*=\s*(\d+),(.*?)(?=DungeonID\s*=|\Z)", t, re.S):
        for d in re.finditer(r"Difficult\s*=\s*(\d+),\s*Level\s*=\s*(\d+),\s*EXP\s*=\s*(\d+),\s*SPX\s*=\s*\d+,\s*GP\s*=\s*(\d+)", m.group(2)):
            out.setdefault(int(m.group(1)), {})[int(d.group(1))] = tuple(int(x) for x in d.groups()[1:])
    return out


def slug_of(stgname):
    s = re.sub(r"\.stg$", "", stgname, flags=re.I)
    s = re.sub(r"^dungeon_", "", s, flags=re.I)
    s = re.sub(r"_0?1$", "", s)
    return s.replace("'", "")


# ---------------------------------------------------------------- grafo de estagios
def stage_order(stgpath):
    t = rd(stgpath)
    q = t[:t.find("\n\tstage")] if "\n\tstage" in t else t
    cells = {}
    for m in re.finditer(r"row(\d+) =\s*\{(.*?)\n\t\t\}", q, re.S):
        r = int(m.group(1))
        for c in re.finditer(r"col(\d+) =.*?StageNum\s*=\s*(-?\d+),\s*D_Path\s*=\s*(\d+),\s*Flag\s*=\s*(\d+)", m.group(2), re.S):
            if int(c.group(2)) >= 0: cells[(r, int(c.group(1)))] = (int(c.group(2)), int(c.group(3)), int(c.group(4)))
    starts = [k for k, v in cells.items() if v[2] & 1]
    if not cells: return []
    hidden = [k for k in starts if cells[k][2] & 2]
    if len(starts) > 1 and hidden and len(hidden) < len(starts): return stage_order_trig(t, cells, starts, hidden)
    cur = starts[0] if starts else min(cells, key=lambda k: cells[k][0])
    seq = [cur]; seen = {cur}
    DIRS = [(1, (0, 1)), (2, (1, 0)), (4, (0, -1)), (8, (-1, 0))]
    while not (cells[cur][2] & 2):
        nxt = None
        for bit, (dr, dc) in DIRS:
            if cells[cur][1] & bit:
                k = (cur[0] + dr, cur[1] + dc)
                if k in cells and k not in seen: nxt = k; break
        if nxt is None: break
        seq.append(nxt); seen.add(nxt); cur = nxt
    ends = [k for k, v in cells.items() if v[2] & 2]
    if ends and not (cells[cur][2] & 2) and len(seq) > 1:   # a primeira seta levou a um ramo sem saida: caminho mais curto ate a sala final
        prev = {seq[0]: None}; q = [seq[0]]
        for k in q:
            for bit, (dr, dc) in DIRS:
                n = (k[0] + dr, k[1] + dc)
                if cells[k][1] & bit and n in cells and n not in prev: prev[n] = k; q.append(n)
        hit = [k for k in ends if k in prev]
        if hit:
            k = hit[0]; seq = []
            while k: seq.append(k); k = prev[k]
            seq.reverse()
        else: seq.append(ends[0])   # sala final sem seta: chega-se por gatilho da sala anterior
    if len(seq) == 1 and len(cells) > 1: return sorted(v[0] for v in cells.values())   # sem setas (Fornalha do Inferno): teleporte por script, ordem numerica
    return [cells[k][0] for k in seq]


def stage_order_trig(t, cells, starts, hidden):
    """Fases com salas que so abrem por gatilho (marcadas como inicio E fim ao mesmo tempo): Castelo de Cazeaje, Ruinas de um Reino Antigo,
    Karuel e Colapso de Kounat. Ordem: o caminho mais longo pelas setas e, depois, essas salas. As salas vazias que so repetem o cenario ficam fora."""
    empty = lambda k: not re.search(r"MonsterType|Trigger", (re.search(r"\n\tstage0*%d\s*=(.*?)(?=\n\tstage\d|\Z)" % cells[k][0], t, re.S) or [0, "Trigger"])[1])
    best = []
    def walk(k, path):
        nonlocal best
        if len(path) > len(best): best = path
        for bit, (dr, dc) in [(1, (0, 1)), (2, (1, 0)), (4, (0, -1)), (8, (-1, 0))]:
            n = (k[0] + dr, k[1] + dc)
            if cells[k][1] & bit and n in cells and n not in path and n not in hidden and not empty(n): walk(n, path + [n])
    first = next(k for k in starts if k not in hidden); walk(first, [first])
    return [cells[k][0] for k in best] + sorted(cells[k][0] for k in hidden if k not in best)


# ---------------------------------------------------------------- monstros: templates, stats, AI
_TPL = {}
def templates():
    if _TPL: return _TPL
    t = rd(os.path.join(EX, "script", "MonsterTemplate.stg"))
    for m in re.finditer(r"\n\t\{\s*\n\t\tID\s*=\s*(\d+),(.*?)\n\t\},", t, re.S):
        b = m.group(2)
        g = lambda k, d=None: (lambda r: float(r.group(1)) if r else d)(re.search(r"\b" + k + r"\s*=\s*(-?[\d.]+)", b))
        ai = re.search(r'strAIFileName\s*=\s*"([^"]+)"', b); ini = re.search(r'strInitFunc\s*=\s*"([^"]+)"', b)
        meshes = []; attach = []
        mm_ = re.search(r"\bMesh\s*=\s*\{", b); mi = mm_.start() if mm_ else -1
        if mi >= 0:
            mj = b.find("\n\t\t},", mi); seg = b[mi:mj if mj > 0 else len(b)]
            for e in re.finditer(r'\{\s*"([^"]+\.p3m)"\s*,\s*"([^"]+)"([^}]*)\}', seg, re.I):
                if re.search(r"MOTION|BONEID", e.group(3)):
                    bi = re.search(r"BONEID\s*=\s*(\d+)", re.sub(r"--[^\n]*", "", e.group(3)))   # peca presa a um osso (arma/escudo)
                    if bi and "light" not in e.group(1).lower(): attach.append((e.group(1), e.group(2), int(bi.group(1))))
                    continue
                meshes.append((e.group(1), e.group(2)))
        _TPL[int(m.group(1))] = dict(ai=ai.group(1) if ai else None, init=ini.group(1) if ini else None, scale=g("fScale", 1.0),
                                     walk=g("fWalkSpeed", 0.006), w=g("fWidth", 70), h=g("fHeight", 120), lvl=int(g("iBaseLevel", 0) or 0),
                                     meshes=meshes, attach=attach, npc=bool(re.search(r"\beNPC\s*=\s*(NPC_OUR|2)\b", b)))   # NPC_AGAINST(1) = inimigo; NPC_OUR(2) = aliado
    return _TPL


_STAT = {}
def stat_tables():
    if _STAT: return _STAT["s"], _STAT["w"]
    t = rd(os.path.join(EX, "script", "MonsterStat.lua"))
    s = {int(a): (float(d), float(e), float(x)) for a, x, d, e in re.findall(r"Lv(\d+)\s*=\s*\{\s*([\d.]+),\s*[\d.]+,\s*[\d.]+,\s*([\d.]+),\s*([\d.]+)\s*\}", t)}
    w = {int(a): [float(x) for x in b.split(",")[:7]] for a, b in re.findall(r"MonID_(\d+)\s*=\s*\{([^}]*)\}", t)}
    _STAT["s"], _STAT["w"] = s, w
    return s, w


_DMG = {}
def damages():
    if _DMG: return _DMG
    d = os.path.join(EX, "Char_Script")
    for f in os.listdir(d):
        if not f.lower().endswith(".stg") or "Template" in f: continue
        t = re.sub(r"--[^\n]*", "", rd(os.path.join(d, f)))
        for m in re.finditer(r"Damage\[(\w+)\]\s*=\s*\{(.*?)(?=\nDamage\[|\Z)", t, re.S):
            r = re.search(r"DAMAGETO_PLAYER\s*=\s*(-?[\d.]+)", m.group(2))
            if r: _DMG.setdefault(m.group(1), abs(float(r.group(1))))
    return _DMG


_AI = {}
PROJ_RE = re.compile(r"AddDamageWith(Speed|Angle|LocateAngle|LocateDirect|Packet)\w*\(")
DMG_CALL = re.compile(r"AddDamage\w*\(\s*(\w+)")
ATK_ID = re.compile(r"^(ATTACK|SPECIAL|JUMPATTACK|SKILL|RUSH|SHOT|SUMMON|BREATH|MAGIC|CAST|CHARGE|THROW|FIRE|SHOOT|BOMB|STOMP|ROAR)", re.I)


def dmg_pcts(body):
    dm = damages()
    return [dm[r] for r in DMG_CALL.findall(body) if r in dm]


def ai_info(fname, init):
    """-> dict(actions{ID:(motion,func)}, fly, reach, reach2, sight, cooldown, dmg, hits, attacks[])
    dmg = % medio por golpe (DAMAGETO_PLAYER) do ataque primario; hits = n de AddDamage do ataque primario.
    attacks = todos os estados de ataque: dict(id, motion, range, cooldown, pct, hits, proj, summon[])."""
    key = (fname, init)
    if key in _AI: return _AI[key]
    res = dict(actions={}, fly=False, reach=None, reach2=None, sight=None, cooldown=None, dmg=None, hits=1, attacks=[])
    p = fname and fan_ai(fname)
    if not p: _AI[key] = res; return res
    t = rd(p)
    tc = re.sub(r"--[^\n]*", "", t)                      # sem comentarios
    funcs = {}
    parts = re.split(r"\nfunction\s+(\w+)\s*\(", "\n" + tc)
    head = parts[0]
    for k in range(1, len(parts) - 1, 2): funcs[parts[k]] = parts[k + 1]
    for blk in re.split(r'\bID\s*=\s*"', head)[1:]:
        idn = blk.split('"', 1)[0]
        mo = re.search(r'Motion\s*=\s*"([^"]+)"', blk[:700]); fu = re.search(r'Func\s*=\s*"(\w+)"', blk[:700])
        if mo and idn not in res["actions"]: res["actions"][idn] = (mo.group(1), fu.group(1) if fu else None)
    if init and init in funcs and re.search(r"SetFly\(\s*true", funcs[init]): res["fly"] = True
    st = re.findall(r"SetTarget\(\s*(-?\d+)\s*,\s*(-?\d+)\s*,\s*(-?\d+)\s*,\s*(-?\d+)\s*,\s*(-?\d+)", tc)
    if st: res["sight"] = abs(int(st[0][3]))
    # checagens de ataque: AIFunc/DelayFrame cujo corpo muda o estado para um estado de ataque
    pairs = re.findall(r'AIFunc\s*=\s*"(\w+)"\s*,\s*DelayFrame\s*=\s*(\d+)', tc)
    chk = {}      # estado -> (alcance, delay)  (primeira checagem que o alcanca)
    atk = []
    for fn, dl in pairs:
        body = funcs.get(fn, "")
        m = re.search(r'SetState\(\s*"(\w+)"', body)
        rr = re.search(r"CheckTargetInRange\(\s*(-?\d+)\s*,\s*(-?\d+)\s*,\s*(-?\d+)\s*,\s*(-?\d+)\s*,\s*(-?\d+)", body)
        if m and rr:
            reach = int(rr.group(1)) + int(rr.group(4))
            chk.setdefault(m.group(1), (reach, int(dl)))
            if re.match(r"(ATTACK|SPECIAL|JUMPATTACK)", m.group(1)): atk.append((m.group(1), reach, int(dl)))
    seen = set(); atk2 = []
    for a in atk:
        if (a[0], a[1]) not in seen: seen.add((a[0], a[1])); atk2.append(a)
    prim = next((a for a in atk2 if a[0] == "ATTACK01"), None) or next((a for a in atk2 if a[0].startswith("ATTACK")), None) or (atk2[0] if atk2 else None)
    if prim:
        res["reach"] = prim[1]; res["cooldown"] = prim[2] / FPS
        others = [a[1] for a in atk2 if a is not prim]
        if others and max(others) > prim[1] * 1.5: res["reach2"] = max(others)
    # ataques (todos os estados com dano/invocacao no Func)
    for aid, (mo, fu) in res["actions"].items():
        body = funcs.get(fu, "")
        summ = re.findall(r"iMonType\s*=\s*(\w+)", body)
        pct = dmg_pcts(body)
        if not (DMG_CALL.search(body) or summ): continue
        if re.match(r"(DAMAGE|DIE|DOWN|STAND|WAIT|WALK|STONE|ICE|HOLD)", aid): continue
        c = chk.get(aid)
        res["attacks"].append(dict(id=aid, motion=mo, range=c[0] if c else None, cooldown=(c[1] / FPS) if c else None,
                                   pct=(sum(pct) / len(pct)) if pct else None, hits=max(1, len(DMG_CALL.findall(body))),
                                   proj=1 if PROJ_RE.search(body) else 0, summon=sorted(set(summ))))
    # dano do ataque primario: media dos golpes do Func da acao primaria
    order = [prim[0]] if prim else []
    order += ["ATTACK01", "ATTACK", "ATTACK02", "ATTACK03"] + [k for k in res["actions"] if k.startswith("ATTACK")]
    for aid in order:
        fn = res["actions"].get(aid, (None, None))[1]
        pc = dmg_pcts(funcs.get(fn, ""))
        if pc: res["dmg"] = sum(pc) / len(pc); res["hits"] = max(1, len(DMG_CALL.findall(funcs.get(fn, "")))); break
    if res["dmg"] is None:
        pc = dmg_pcts(tc)
        if pc: res["dmg"] = sum(pc) / len(pc)
    _AI[key] = res
    return res


def fan_ai(fname):
    d = os.path.join(EX, "ai")
    for f in os.listdir(d):
        if f.lower() == fname.lower(): return os.path.join(d, f)
    return None


def mon_level(mid, level):
    tp = templates()[mid]; stat, _ = stat_tables()
    lv = level or tp["lvl"] or 1
    lv = max(min(stat), min(max(stat), lv)) if stat else lv
    while lv not in stat and lv > 1: lv -= 1
    return lv


def atk_abs(mid, level, pct):
    """dano por golpe no player = Stat[Lv].Atk * MonID.Atk * DAMAGETO_PLAYER% (ver docs/gameplay_dados.md)."""
    stat, wts = stat_tables(); lv = mon_level(mid, level)
    atk_s = stat.get(lv, (100.0, 1000.0, 0.0))[0]; w = wts.get(mid, [1, 1, 1, 1, 1, 0, 0])
    return round(atk_s * w[3] * (pct if pct is not None else 15.0) / 100.0)


def stats_line(slug, mid, level, ai):
    tp = templates()[mid]; stat, wts = stat_tables()
    lv = mon_level(mid, level)
    atk_s, vit_s, exp_s = stat.get(lv, (100.0, 1000.0, 0.0))
    w = wts.get(mid, [1, 1, 1, 1, 1, 0, 0])
    hp = round(vit_s * w[4]); atk = atk_abs(mid, level, ai["dmg"])
    spd = tp["walk"] * GC_PX_PER_UNIT * FPS * PXS
    reach = (ai["reach"] or int(tp["w"] + 40)) * PXS
    s = "stats %s hp=%d atk=%d speed=%.0f range=%d sight=%d cooldown=%.2f fly=%d exp=%d lv=%d" % (
        slug, max(hp, 1), atk, spd, reach, (ai["sight"] or 400) * PXS, ai["cooldown"] or 3.0, 1 if ai["fly"] else 0, round(exp_s * w[0]), lv)
    if ai["hits"] > 1: s += " hits=%d" % min(ai["hits"], 8)
    if ai["reach2"]: s += " range2=%d" % (ai["reach2"] * PXS)
    return s


# ---------------------------------------------------------------- conversao de monstros (shared _mon/)
# convert.skeleton reparenta SEMPRE os filhos do no 0 no no 1 ("dummy" do goblin, R1 = R0^T). Isso so vale quando os
# proprios dados mostram o cancelamento (clip WAIT: R1 == R0^T em todos os frames e R0 != I). Em slime/beholder/kazeaze/
# plantmini... o no 1 e um osso real e a regra desmontava o modelo. Monkeypatch (convert.py nao e editado).
_CTX = {"frm": None, "att": [], "shift": {}}
_parse_orig = C.parse_p3m


def _skeleton_mon(m):
    par, off = list(m["par"]), list(m["poff"])     # hierarquia e offsets exatos do p3m
    for apath, host in _CTX["att"]:      # pecas presas (arma/escudo): nos extras no fim, raiz da peca filha do osso `host`
        wm = _parse_orig(apath); base = len(par)
        for q, o in zip(wm["par"], wm["poff"]):
            par.append(host if q < 0 else base + q); off.append(o)
    return par, off


def _parse_mon(path):
    m = _parse_orig(path); sh = _CTX["shift"].get(path)
    if sh: m = dict(m); m["V"] = [(x, y, z, u, v, b + sh) for x, y, z, u, v, b in m["V"]]
    return m


C.skeleton = _skeleton_mon
C.parse_p3m = _parse_mon


def mon_slug(mid):
    tp = templates()[mid]
    base = re.sub(r"^ai_", "", os.path.splitext(tp["ai"] or "")[0], flags=re.I).lower()
    if not base and tp["meshes"]: base = re.sub(r"^model_", "", os.path.splitext(tp["meshes"][0][0])[0].lower())
    base = re.sub(r"[^a-z0-9]", "", base) or "mon"
    return "%s%d" % (base[:28], mid)


def clip_ok(nb, nn, tol=4):
    """clip com nb nos serve ao modelo de nn nos? Esqueleto humano de 15 nos: clips maiores (ate 30) so acrescentam nos extras no fim."""
    return abs(nb - nn) <= tol or (nn == 15 and 15 < nb <= 30)


def pick_motion(actions, cands, nn, loglines, prefix=(), tol=4):
    for aid in cands:
        if aid not in actions: continue
        mo = actions[aid][0]; p = depot.path(mo)
        if not p: continue
        try:
            if not clip_ok(C.parse_frm(p)[1], nn, tol): continue
        except Exception: continue
        return p
    return None


def mon_model(tp, act, log, slug):
    """Escolhe esqueleto-base e pecas. Regra antiga (todas as malhas com o mesmo n de nos): 1a malha. Se os nos diferem, base = malha
    com mais vertices (corpo/costume); malhas com menos nos e ossos dentro do esqueleto-base entram; pecas BONEID (arma/escudo) ficam
    presas ao osso hospedeiro como nos extras (pose rigida; a anim propria da arma nao e usada)."""
    parts = []
    for p3, dds in tp["meshes"]:
        a, b = depot.path(p3), depot.path(dds)
        if a and b: parts.append((a, b, p3))
        else: log.append("%s: falta %s" % (slug, p3 if not a else dds))
    if not parts: raise RuntimeError("sem malha utilizavel")
    infos = []
    for a, b, nm in parts:
        try: infos.append(_parse_orig(a))
        except Exception as e: infos.append(None); log.append("%s: malha %s ilegivel (%s)" % (slug, nm, e))
    ok = [k for k, m in enumerate(infos) if m]
    if not ok: raise RuntimeError("malhas ilegiveis")
    if len(set(infos[k]["nn"] for k in ok)) == 1: bk = ok[0]
    else: bk = max(ok, key=lambda k: len(infos[k]["V"]))
    nn = infos[bk]["nn"]; good = [bk]
    for k in ok:
        if k == bk: continue
        m = infos[k]
        if m["nn"] == nn or (m["nn"] < nn and max(v[5] for v in m["V"]) < m["nn"]): good.append(k)
        else: log.append("%s: malha %s com esqueleto diferente" % (slug, parts[k][2]))
    good.sort()
    if bk in good: good.remove(bk)
    good = [bk] + good
    att = []; seen = set()
    for p3, dds, host in tp.get("attach", []):
        if (p3.lower(), host) in seen: continue
        seen.add((p3.lower(), host)); a, b = depot.path(p3), depot.path(dds)
        if a and b and host < nn:
            try:
                if _parse_orig(a)["nn"] < 40: att.append((a, b, host, p3))
            except Exception: pass
        else: log.append("%s: peca presa %s ausente" % (slug, p3))
    return dict(good=[(parts[k][0], parts[k][1]) for k in good], nn=nn, att=att, mixed=len(set(infos[k]["nn"] for k in ok)) > 1)


def mon_build(mdl, name, motions, wait):
    """C.build com o esqueleto de monstros (hierarquia por dados + pecas presas). -> (res, atlas)"""
    good, att = mdl["good"], mdl["att"]; allp = good + [(a, b) for a, b, _h, _n in att]
    n = len(allp); tile = 256 if n <= 4 else 128
    atlas = Image.new("RGBA", (tile, tile * n))
    for i, (_, t) in enumerate(allp): atlas.paste(Image.open(t).convert("RGBA").resize((tile, tile)), (0, tile * i))
    host_nn = mdl["nn"]; sh = {}; tot = host_nn
    for a, _b, _h, _n in att:
        sh[a] = tot; tot += _parse_orig(a)["nn"]
    _CTX["frm"] = wait; _CTX["att"] = [(a, h) for a, _b, h, _n in att]; _CTX["shift"] = sh
    old = C.MAXDIFF; C.MAXDIFF = 24; C.OUT = MONDIR
    try:
        r = C.build([(a, i / n, 1.0 / n) for i, (a, _) in enumerate(allp)], motions, name)
    finally:
        C.MAXDIFF = old; _CTX["frm"] = None; _CTX["att"] = []; _CTX["shift"] = {}
    return r, atlas


def convert_monster(mid):
    """-> (mid, resultado dict ou None, log). Escreve em MONDIR. Cache por <slug>.json."""
    slug = mon_slug(mid); jp = os.path.join(MONDIR, slug + ".json"); log = []
    if os.path.exists(jp) and not FORCE:
        return mid, json.load(open(jp)), log
    tp = templates()[mid]; ai = ai_info(tp["ai"], tp["init"]); act = ai["actions"]
    res = dict(slug=slug, fly=ai["fly"])
    try:
        mdl = mon_model(tp, act, log, slug); nn = mdl["nn"]
        tol = 4
        if mdl["mixed"] or not pick_motion(act, ["WAIT", "IDLE", "STAND"], nn, [], tol=4): tol = 10   # clips com ate 10 nos de diferenca (extras em bind)
        res["tol"] = tol
        wait = pick_motion(act, ["WAIT", "IDLE", "STAND"], nn, log, tol=tol)
        if not wait:
            wait = pick_motion(act, sorted(act, key=lambda k: (not re.search(r"WAIT|IDLE|STAND|WALK|DRAMA", k), k)), nn, log, tol=tol)
        if not wait: raise RuntimeError("sem animacao WAIT compativel")
        walk = pick_motion(act, ["WALK", "RUN", "MOVE", "IDLE"], nn, log, tol=tol) or wait
        atk = pick_motion(act, ["ATTACK01", "ATTACK", "ATTACK02", "ATTACK03", "ATTACK04", "SPECIAL_ATTACK"] + [k for k in act if k.startswith("ATTACK")]
                          + [k for k in act if re.search(r"ATTACK|SKILL|SPECIAL|SHOT|FIRE|THROW|SHOOT", k)], nn, log, tol=tol)
        hit = pick_motion(act, ["DAMAGE_MIDDLE", "DAMAGE_UP", "DAMAGE", "DAMAGE_DOWN"] + [k for k in act if re.search(r"DAMAGE|HIT|HURT", k)], nn, log, tol=tol)
        die = pick_motion(act, ["DIE", "DIE01", "DIE02", "DIE_LANDING"] + [k for k in act if k.startswith("DIE")] + [k for k in act if re.search(r"DIE|DEAD|DEATH", k)], nn, log, tol=tol)
        motions = []; outs = {}
        for key, p, suf in (("idle", wait, "_anim.bin"), ("walk", walk, "_walk_anim.bin"), ("atk", atk, "_atk_anim.bin"),
                            ("hit", hit, "_hit_anim.bin"), ("die", die, "_die_anim.bin")):
            if not p: log.append("%s: sem anim %s" % (slug, key)); continue
            if key != "walk" or walk is not wait:
                motions.append((p, slug + suf)); outs[key] = slug + suf
            else:
                motions.append((p, slug + suf)); outs[key] = slug + suf
        res["atks"] = []
        if mid in BOSS_IDS:   # chefes: exporta a animacao de cada ataque do AI (padroes de ataque na engine)
            done = {}
            for a in ai["attacks"]:
                mp = depot.path(a["motion"]) if a["motion"] else None
                if not mp: log.append("%s: ataque %s sem anim %s" % (slug, a["id"], a["motion"])); continue
                try:
                    if not clip_ok(C.parse_frm(mp)[1], nn, tol): log.append("%s: ataque %s com esqueleto diferente" % (slug, a["id"])); continue
                except Exception: continue
                fn = "%s_%s_anim.bin" % (slug, re.sub(r"[^a-z0-9]", "", a["id"].lower()))
                if mp not in done: motions.append((mp, fn)); done[mp] = fn
                res["atks"].append(dict(a, anim=done[mp]))
        r, atlas = mon_build(mdl, slug, motions, wait)
        write_tex(atlas, os.path.join(MONDIR, slug + ".tex"))
        outs["bin"] = slug + ".bin"; outs["tex"] = slug + ".tex"
        res.update(outs); res["nverts"] = r["nverts"]; res["ok"] = True
    except Exception as e:
        res = dict(slug=slug, ok=False, why="%s: %s" % (type(e).__name__, e))
        log.append("%s (id %d): FALHOU %s" % (slug, mid, res["why"]))
    json.dump(res, open(jp, "w"))
    return mid, res, log


# ---------------------------------------------------------------- texturas
def write_tex(img, dst, maxw=512):
    im = img.convert("RGBA")
    if im.width > maxw: im = im.resize((maxw, max(1, round(im.height * maxw / im.width))), Image.LANCZOS)
    a = np.asarray(im, dtype=np.uint16)
    v = ((a[..., 0] >> 4) << 12) | ((a[..., 1] >> 4) << 8) | ((a[..., 2] >> 4) << 4) | (a[..., 3] >> 4)
    import struct
    tmp = dst + ".%d.tmp" % os.getpid()
    with open(tmp, "wb") as fh: fh.write(b"GCT1" + struct.pack("<HHI", im.width, im.height, 1) + v.astype("<u2").tobytes())
    try: os.replace(tmp, dst)
    except OSError:   # outro worker gravou o mesmo recorte ao mesmo tempo (Windows)
        try: os.remove(tmp)
        except OSError: pass
        if not os.path.exists(dst): raise
    return im


def layer_tex(texname, region, log):
    """recorte da textura -> _tex/<nome>.tex; retorna nome do arquivo ou None."""
    base = os.path.splitext(texname)[0].lower().replace(" ", "_")   # a engine separa campos por espaco
    x, y, w, h = region
    name = "%s_%d_%d_%d_%d.tex" % (base, x, y, w, h) if w and h else base + ".tex"
    dst = os.path.join(TEXDIR, name)
    if os.path.exists(dst) and not FORCE: return name
    p = depot.path(texname)
    if not p: log.append("textura ausente: " + texname); return None
    try:
        im = Image.open(p); im.load(); im = im.convert("RGBA")
        if w and h:
            if w < 0: x, w = x + w, -w
            if h < 0: y, h = y + h, -h
            if x + w <= im.width and y + h <= im.height: im = im.crop((x, y, x + w, y + h))
            else: log.append("recorte %s %s fora de %dx%d: usando textura inteira" % (texname, region, im.width, im.height))
        write_tex(im, dst)
        return name
    except Exception as e:
        log.append("textura %s: %s" % (texname, e)); return None


def parse_parts(path, lua_text):
    parts = {}
    srcs = lua_text
    for cat in re.findall(r'"(category_[^"]+)"', lua_text[:lua_text.find("LAYER_DATA")], re.I):
        cp = fan(cat)
        if cp: srcs += "\n" + rd(cp)
    for m in re.finditer(r"AddLayerParts\{(.*?)\}", srcs, re.S):
        b = m.group(1)
        def g(k, d=None):
            r = re.search(r"\b" + k + r'\s*=\s*"?([^",\n]+)"?', b)
            return r.group(1).strip() if r else d
        try:
            parts[g("PARTNAME")] = dict(tex=g("TEX_NAME"), w=float(g("PARTS_WIDTH")), h=float(g("PARTS_HEIGHT")),
                                        reg=tuple(int(float(g(k, 0))) for k in ("TEX_X", "TEX_Y", "TEX_WIDTH", "TEX_HEIGHT")))
        except Exception: pass
    return parts


# ---------------------------------------------------------------- planejamento de um estagio
MON_GEN = ("TGMonsterGenerater", "TG_EACTION_MON_GENNER", "TGInfinityMonsterGen")


def parse_stage(stgpath, n):
    """-> (lua, spawns, ppos, gate, boss, info). spawns = [(tipo, x, y, right, lvl, boss, wave, prob)] em px do GC.
    Triggers: cada TriggerN tem Event/Condition/Action com FuctionName; geradores de monstro (TGMonsterGenerater,
    TG_EACTION_MON_GENNER) podem estar em qualquer secao. wave = profundidade na cadeia de TGTriggerOnOff a partir dos triggers Active=1."""
    t = rd(stgpath)
    i = t.find("\tstage%d =" % n); j = t.find("\tstage%d =" % (n + 1), i + 1)
    sect = t[i:j if j > 0 else len(t)]
    lua = re.search(r'StageMap\s*=\s*"([^"]+)"', sect).group(1)
    heads = [m for m in re.finditer(r'\bTrigger\d+\s*=\s*\{?\s*\n\s*\{?\s*TriggerName\s*=\s*"([^"]*)"', sect)]
    trigs = []
    for k, m in enumerate(heads):
        chunk = sect[m.start():heads[k + 1].start() if k + 1 < len(heads) else len(sect)]
        act = re.search(r"\bActive\s*=\s*(\d+)", chunk)
        funcs = []
        for f in re.finditer(r'FuctionName\s*=\s*"(\w+)"(.*?)\n\s*\},', chunk, re.S):
            flds = {a: b for a, b in re.findall(r"\b(\w+)\s*=\s*(-?[\d.]+)\s*,", f.group(2))}
            flds["_TriggerName"] = (re.search(r'TriggerName\s*=\s*"([^"]*)"', f.group(2)) or [0, None])[1]
            funcs.append((f.group(1), flds))
        trigs.append(dict(name=m.group(1), active=int(act.group(1)) if act else 0, funcs=funcs))
    byname = {tg["name"]: tg for tg in trigs}
    wave = {tg["name"]: 0 for tg in trigs if tg["active"]}
    q = list(wave)
    while q:
        a = q.pop(0)
        for nm, fl in byname[a]["funcs"]:
            tgt = fl.get("_TriggerName")
            if nm == "TGTriggerOnOff" and tgt in byname and float(fl.get("On", 1)) == 1 and tgt not in wave:
                wave[tgt] = wave[a] + 1; q.append(tgt)
    spawns, ppos, gate = [], {}, None
    kinds = set()
    for tg in trigs:
        w = wave.get(tg["name"], max(wave.values(), default=0) + 1)
        for nm, fl in tg["funcs"]:
            kinds.add(nm)
            g = lambda k, d=0: float(fl.get(k, d))
            if nm in ("TGMonsterGenerater", "TG_EACTION_MON_GENNER"):
                if "EntranceX" in fl and "Type" in fl:
                    spawns.append((int(g("Type")), g("EntranceX"), g("EntranceY"), int(g("Right", 0)), int(g("Level", 0)), int(g("Boss", 0)), w, int(g("PROBABILITY", 100))))
            elif nm == "TGPlayerPosition" and "EntranceX" in fl:
                ppos[int(g("PlayerIndex"))] = (g("EntranceX"), g("EntranceY"), int(g("Right", 1)))
            elif nm == "TGGateObjectGennerater" and "EntranceX" in fl:
                gate = (g("EntranceX"), g("EntranceY"))
    boss = set(sp[0] for sp in spawns if sp[5])
    info = dict(has_gen=bool(kinds & set(MON_GEN)), kinds=kinds, ntrig=len(trigs))
    return lua, spawns, ppos, gate, boss, info


def build_plan(dlist, only, log):
    plan = []   # por dungeon: dict(id,name,cont,slug,stages=[dict])
    for d in dlist:
        nm = d["trig"]
        if not nm: log.append("dungeon %d sem nome em InitTriggerInfo" % d["id"]); continue
        stg = fan(nm + ".stg")
        if not stg: log.append("dungeon %d %s: sem .stg no depot (pulada)" % (d["id"], nm)); continue
        slug = slug_of(os.path.basename(stg)).lower()
        if only and slug not in only: continue
        d = dict(d, slug=slug, stg=stg, name=re.sub(r"_0?1$", "", re.sub(r"^dungeon_", "", os.path.splitext(os.path.basename(stg))[0], flags=re.I)).replace("'", ""))
        seq = stage_order(stg)
        stages = []
        for n in seq:
            try:
                lua, spawns, ppos, gate, boss, info = parse_stage(stg, n)
                lp = fan(lua)
                if not lp: log.append("%s estagio %d: %s ausente" % (slug, n, lua)); continue
                stages.append(dict(n=n, lua=lua, luapath=lp, spawns=spawns, ppos=ppos, gate=gate, boss=boss, info=info))
            except Exception as e:
                log.append("%s estagio %d: erro de parse %r" % (slug, n, e))
        if not stages: log.append("%s: nenhum estagio exportavel" % slug); continue
        d["stages"] = stages; plan.append(d)
    return plan


# ---------------------------------------------------------------- camadas (layers)
def parse_layers(t):
    """-> (base, layers, sizes). layer = dict(layer, part, x, y, z, cmx, cmy, show, mv).
    Coordenadas em UNIDADES de mundo (1 un = 320 px da engine). sizes[layer] = (w, h) em unidades (LAYER_SIZE_DATA)."""
    base = {k: int(v) for k, v in re.findall(r"(WORLD_WIDTH|WORLD_HEIGHT|LAYERTOTAL|GAMEPLAYLAYER)\s*=\s*(\d+)", t)}
    i = t.find("LAYER_DATA"); j = t.find("LAYER_SIZE_DATA")
    layers = []
    for m in re.finditer(r"LAYER(\d+)\s*=\s*\{(.*?)\n\t\}", t[i:j], re.S):
        for pm in re.finditer(r"\{\s*PARTNAME[^}]*\}", m.group(2)):
            b = pm.group(0)
            g = lambda k, d=None: (lambda r: float(r.group(1)) if r else d)(re.search(r"\b" + k + r"\s*=\s*(-?[\d.]+)", b))
            pn = re.search(r'PARTNAME\s*=\s*"([^"]+)"', b).group(1)
            mv = None
            if g("MOVEABLE", 0): mv = (g("MOVESPEED_X", 0.0), g("MOVESPEED_Y", 0.0), g("POSITION_RESET_X", 0.0), g("POSITION_RESET_Y", 0.0))
            layers.append(dict(layer=int(m.group(1)), part=pn, x=g("LAYER_X", 0.0), y=g("LAYER_Y", 0.0), z=int(g("Z_ORDER", 0)),
                               cmx=g("CMRADIO_X"), cmy=g("CMRADIO_Y"), show=int(g("SHOW", 1)), mv=mv))
    k = t.find("FOOTHOLD_DATA")
    sizes = {int(a): (float(b), float(c)) for a, b, c in re.findall(r"\{\s*(\d+),\s*([\d.]+),\s*([\d.]+),?\s*\}", t[j:k if k > j else len(t)])}
    return base, layers, sizes


def layer_ratio(Lsz, cm, world, view):
    """fracao do movimento da camera que a camada acompanha (1 = presa ao mundo, 0 = presa a tela).
    CMRADIO_* (camera radio) tem prioridade: m = 1 - cmradio. Senao vem do LAYER_SIZE_DATA:
    m = (tamanho_da_camada - tela) / (mundo - tela)  (ceu com 2.0x1.5 un. = tela => parado)."""
    if world <= view + 1: return 1.0
    if cm is not None: m = 1.0 - cm
    else: m = (Lsz * UNIT - view) / (world - view)
    return max(0.0, min(1.0, m))


def clip_region(reg, x0, y0, w, h, bx, by):
    """recorta o retangulo (x0,y0,w,h) [px engine, y p/ cima] a [0,bx]x[0,by]; ajusta a regiao da textura. -> (x,y,w,h,reg) ou None"""
    tx, ty, tw, th = reg
    cx0, cx1 = max(x0, 0.0), min(x0 + w, bx); cy0, cy1 = max(y0, 0.0), min(y0 + h, by)
    if cx1 - cx0 < 1 or cy1 - cy0 < 1: return None
    if tw > 0 and th > 0 and (cx0 != x0 or cx1 != x0 + w or cy0 != y0 or cy1 != y0 + h):
        nx0 = tx + round((cx0 - x0) / w * tw); nx1 = tx + round((cx1 - x0) / w * tw)
        ny0 = ty + round((y0 + h - cy1) / h * th); ny1 = ty + round((y0 + h - cy0) / h * th)
        reg = (nx0, ny0, max(1, nx1 - nx0), max(1, ny1 - ny0))
    return cx0, cy0, cx1 - cx0, cy1 - cy0, reg


def frame_tex():
    n = "_frame.tex"; dst = os.path.join(TEXDIR, n)
    if not os.path.exists(dst): write_tex(Image.new("RGBA", (1, 1), (0, 0, 0, 0)), dst)
    return n


def tex_img(path):
    d = open(path, "rb").read(); w, h = struct.unpack_from("<HH", d, 4)
    v = np.frombuffer(d, "<u2", offset=12, count=w * h).reshape(h, w).astype(np.uint32)
    a = np.stack([(v >> 12) & 15, (v >> 8) & 15, (v >> 4) & 15, v & 15], -1).astype(np.uint8) * 17
    return Image.fromarray(a, "RGBA")


def make_preview(name, W, H, drawn, pl, spawns, ps, gate, dst):
    """overview do mundo (escala <=0.5) com a camera no player_start: layers (com parallax) + plataformas + spawns + janela 640x480."""
    from PIL import ImageDraw
    sc = min(0.5, 1500.0 / max(W, 1), 1200.0 / max(H, 1))
    cx = min(max(ps[0] - VIEW_W / 2, 0), max(W - VIEW_W, 0)); cy = min(max(ps[1] - VIEW_H * 0.35, 0), max(H - VIEW_H, 0))
    img = Image.new("RGB", (max(1, int(W * sc)), max(1, int(H * sc))), (25, 25, 35))
    for tex, x, y, w, h, sx, sy in drawn:
        try: im = tex_img(os.path.join(TEXDIR, tex))
        except Exception: continue
        px = x - cx * (1 - sx); py = y - cy * (1 - sy)
        im = im.resize((max(1, int(w * sc)), max(1, int(h * sc))))
        img.paste(im, (int(px * sc), int(img.height - (py + h) * sc)), im)
    d = ImageDraw.Draw(img)
    for x1, y1, x2, y2, tp_ in pl: d.line([x1 * sc, img.height - y1 * sc, x2 * sc, img.height - y2 * sc], fill=(255, 0, 0) if tp_ == "solido" else (255, 150, 0), width=2)
    for sp in spawns: d.ellipse([sp[0] * sc - 3, img.height - sp[1] * sc - 3, sp[0] * sc + 3, img.height - sp[1] * sc + 3], fill=(0, 255, 0))
    d.ellipse([ps[0] * sc - 4, img.height - ps[1] * sc - 4, ps[0] * sc + 4, img.height - ps[1] * sc + 4], fill=(0, 160, 255))
    if gate: d.rectangle([gate[0] * sc - 4, img.height - gate[1] * sc - 14, gate[0] * sc + 4, img.height - gate[1] * sc], outline=(255, 255, 0), width=2)
    d.rectangle([cx * sc, img.height - (cy + VIEW_H) * sc, (cx + VIEW_W) * sc, img.height - cy * sc], outline=(255, 255, 255), width=1)
    img.save(dst)


# ---------------------------------------------------------------- escrita de um estagio
def write_stage(job):
    d, k, monres = job["d"], job["k"], job["mon"]
    st = d["stages"][k]; log = []
    name = "%s_%02d" % (d["slug"], st["n"]); dst = os.path.join(OUTBASE, name)
    if os.path.isdir(dst): shutil.rmtree(dst)
    os.makedirs(dst, exist_ok=True)
    try:
        t = rd(st["luapath"])
        base, lay, sizes = parse_layers(t)
        _b, _l, _p, fh = S.parse_stage_lua(st["luapath"])
        parts = parse_parts(st["luapath"], t)
        W = base["WORLD_WIDTH"] * S.TILE; H = base["WORLD_HEIGHT"] * S.TILE
        gp = base.get("GAMEPLAYLAYER", 5)
        L = ["# fase: %s (%s stage %d). Unidades = px da engine (1 un. de mundo = %d px; tile de foothold = 16 px = 0.05 un.). y para CIMA, origem embaixo-esquerda." % (st["lua"], os.path.basename(d["stg"]), st["n"], UNIT),
             "size %d %d" % (W, H), "layer_hscale %g" % LAYER_HSCALE,
             "# layer tex x y w h sx sy: tela = x - cam*(1-sx) (sx=0 presa ao mundo, 1 presa a tela). Recortada ao tamanho da camada; 1a linha = moldura transparente do mundo.",
             "layer ../_tex/%s 0 0 %d %d 0 0" % (frame_tex(), W, H)]
        drawn = []; fg = []
        for e in sorted(lay, key=lambda a: (-a["layer"], a["z"])):
            if not e["show"]: continue
            pi = parts.get(e["part"])
            if not pi: log.append("%s: parte %s sem definicao" % (name, e["part"])); continue
            Lsz = sizes.get(e["layer"], (W / UNIT, H / UNIT))
            mx = layer_ratio(Lsz[0], e["cmx"], W, VIEW_W); my = layer_ratio(Lsz[1], e["cmy"], H, VIEW_H)
            x0, y0, w0, h0 = e["x"] * UNIT, e["y"] * UNIT, pi["w"] * UNIT, pi["h"] * UNIT
            if e["layer"] == base.get("LAYERTOTAL", 20) - 1 and abs(pi["w"] - 2.0) < 0.01 and abs(pi["h"] - 1.5) < 0.01:
                x0, y0, w0, h0 = 0.0, 0.0, Lsz[0] * UNIT, Lsz[1] * UNIT   # ceu (parte 2.0x1.5): esticado ao tamanho da camada
            bx = (mx * (W - VIEW_W) + VIEW_W) if W > VIEW_W + 1 else W; by = (my * (H - VIEW_H) + VIEW_H) if H > VIEW_H + 1 else H
            c = clip_region(pi["reg"], x0, y0, w0, h0, bx, by)
            if not c: continue
            x, y, w_, h_, reg = c
            sky = pi["reg"][2] == 0
            tex = layer_tex(pi["tex"], (0, 0, 0, 0) if reg[2] == 0 else reg, log)
            if not tex: continue
            line = "%s ../_tex/%s %g %g %g %g %.3f %.3f" % ("layer" if e["layer"] >= gp else "fglayer", tex, x, y, w_, h_, 1 - mx, 1 - my)
            if e["mv"]: line += " mov=%g,%g rst=%g,%g" % (e["mv"][0] * FPS * UNIT, e["mv"][1] * FPS * UNIT, e["mv"][2] * UNIT, e["mv"][3] * UNIT)
            (L if e["layer"] >= gp else fg).append(line)
            if e["layer"] >= gp: drawn.append((tex, x, y, w_, h_, 1 - mx, 1 - my))
        L += fg
        pl = S.platforms(fh)
        L += ["platform %g %g %g %g %s" % a for a in pl]
        # monstros (px do GC -> px da engine)
        tpl = templates(); types = []; lvls = {}
        for ty, x, y, right, lvl, bs, wv, pb in st["spawns"]:
            if ty in monres and monres[ty].get("ok") and ty not in types: types.append(ty)
            lvls.setdefault(ty, []).append(lvl)
        mdef, anims, stats, batk = [], [], [], []
        for ty in types:
            r = monres[ty]; tp = tpl[ty]; slug = r["slug"]; M = "../_mon/"
            mdef.append("monster %s %s%s %s%s %s%s %s%s %g %d %d" % (slug, M, r["bin"], M, r["tex"], M, r["idle"], M, r["walk"], tp["scale"], tp["w"] * PXS, tp["h"] * PXS))
            for kk in ("atk", "hit", "die"):
                if kk in r: anims.append("anim %s %s %s%s" % (slug, kk, M, r[kk]))
            lv = max(set(lvls[ty]), key=lvls[ty].count) if lvls[ty] and max(lvls[ty]) else 0
            ai = ai_info(tp["ai"], tp["init"])
            stats.append(stats_line(slug, ty, lv, ai))
            if ty in st["boss"]:
                for a in r.get("atks", []):
                    rng = (a["range"] if a["range"] else ai["reach"] or tp["w"] + 40) * PXS
                    batk.append("bossatk %s id=%s anim=%s%s range=%d dmg=%d cooldown=%.2f proj=%d summon=%s hits=%d" % (
                        slug, a["id"], M, a["anim"], rng, atk_abs(ty, lv, a["pct"] if a["pct"] is not None else ai["dmg"]) if (a["pct"] is not None or not a["summon"]) else 0,
                        a["cooldown"] or ai["cooldown"] or 3.0, a["proj"], ",".join(x.lower().replace("mon_", "") for x in a["summon"]) or "-", min(a["hits"], 8)))
        L += ["# monster <nome> modelo textura anim_idle anim_walk fScale larg alt", *mdef, "# anim <monstro> atk|hit|die arquivo GCA2", *anims]
        nsp = 0; sp_px = []
        for ty, x, y, right, lvl, bs, wv, pb in st["spawns"]:
            if ty in monres and monres[ty].get("ok"):
                L.append("spawn %s %g %g %s wave=%d lv=%d boss=%d prob=%d" % (monres[ty]["slug"], x * PXS, y * PXS, "right" if right else "left", wv, lvl, bs, pb)); nsp += 1
                sp_px.append((x * PXS, y * PXS))
            else: L.append("# spawn ignorado (aliado/NPC/sem modelo): tipo %d em %g %g" % (ty, x * PXS, y * PXS))
        ps = st["ppos"].get(0) or (next(iter(st["ppos"].values())) if st["ppos"] else (125, 75, 1))
        ps = (ps[0] * PXS, ps[1] * PXS)
        L.append("player_start %g %g" % ps)
        gate = (st["gate"][0] * PXS, st["gate"][1] * PXS) if st["gate"] else None
        if gate: L.append("gate %g %g" % gate)
        if not st["info"]["has_gen"] and not st["spawns"]: L.append("room passage")
        L += stats
        L.append("stats player hp=%d atk=%d speed=%d run=%d" % (PLAYER["hp"], PLAYER["atk"], 0.007 * 400 * 55 * PXS, 0.015 * 400 * 55 * PXS))
        for ty in sorted(st["boss"]):
            if ty in monres and monres[ty].get("ok"): L.append("boss %s" % monres[ty]["slug"])
        L += batk
        if k + 1 < len(d["stages"]): L.append("next ../%s_%02d" % (d["slug"], d["stages"][k + 1]["n"]))
        open(os.path.join(dst, "stage.txt"), "w").write("\n".join(L) + "\n")
        os.makedirs(PREVDIR, exist_ok=True)
        make_preview(name, W, H, drawn, pl, sp_px, ps, gate, os.path.join(PREVDIR, name + ".png"))
        return name, nsp, len(pl), len(drawn), log
    except Exception as e:
        log.append("%s FALHOU: %s" % (name, traceback.format_exc().splitlines()[-1]))
        return name, 0, 0, 0, log


# ---------------------------------------------------------------- main
FORCE = False
EXPGP = exp_gp()


def _init(force, bosses=()):
    global FORCE; FORCE = force; BOSS_IDS.update(bosses)


def main():
    import argparse
    from multiprocessing import Pool
    ap = argparse.ArgumentParser()
    ap.add_argument("--all", action="store_true"); ap.add_argument("--only", default="")
    ap.add_argument("--force", action="store_true"); ap.add_argument("--jobs", type=int, default=8)
    a = ap.parse_args()
    if not (a.all or a.only): ap.error("use --all ou --only slug")
    only = set(x.strip().lower() for x in a.only.split(",") if x.strip())
    global FORCE; FORCE = a.force
    for p in (OUTBASE, MONDIR, TEXDIR): os.makedirs(p, exist_ok=True)
    log = []
    plan = build_plan(dungeon_list(), only, log)
    print("dungeons:", len(plan), "estagios:", sum(len(d["stages"]) for d in plan), flush=True)
    tpl = templates()
    need = {}
    for d in plan:
        for st in d["stages"]:
            for ty, *_ in st["spawns"]: need[ty] = need.get(ty, 0) + 1
    ids = sorted(ty for ty in need if ty in tpl and tpl[ty]["meshes"] and not tpl[ty]["npc"])
    for ty in need:
        if ty not in ids: log.append("monstro %d ignorado (%s)" % (ty, "NPC" if ty in tpl and tpl[ty]["npc"] else "sem template/malha"))
    print("monstros distintos:", len(ids), flush=True)
    monres = {}
    bosses = set(b for d in plan for st in d["stages"] for b in st["boss"])
    BOSS_IDS.update(bosses)
    with Pool(a.jobs, initializer=_init, initargs=(a.force, bosses)) as pool:
        for k, (mid, r, lg) in enumerate(pool.imap_unordered(convert_monster, ids, chunksize=1)):
            monres[mid] = r; log += lg
            if k % 25 == 0: print("  monstros %d/%d" % (k, len(ids)), flush=True)
        ok = sum(1 for r in monres.values() if r.get("ok"))
        print("monstros ok: %d/%d" % (ok, len(ids)), flush=True)
        jobs = [dict(d=d, k=k, mon=monres) for d in plan for k in range(len(d["stages"]))]
        tot_sp = 0
        for i, (name, nsp, npl, nl, lg) in enumerate(pool.imap_unordered(write_stage, jobs, chunksize=2)):
            log += lg; tot_sp += nsp
            if i % 25 == 0: print("  estagios %d/%d" % (i, len(jobs)), flush=True)
    with open(os.path.join(OUTBASE, "dungeons.txt" if a.all else "dungeons_partial.txt"), "w") as fh:
        for d in plan:
            if d["id"] in (72, 83, 98, 99, 100, 101): continue   # 72 e 83: as ondas nao nascem; 98 a 101 abrem pelo Portal Dimensional (modos_export)
            e = EXPGP.get(d["id"], {}); x = "gcid=%d" % d["id"]
            if 0 in e: x += " exp=%d gp=%d lv=%d" % (e[0][1], e[0][2], e[0][0])
            if 255 in e: x += " exp_hard=%d" % e[255][1]
            fh.write("dungeon %d %s %s %s_%02d %s\n" % (d["id"], d["name"], d["cont"], d["slug"], d["stages"][0]["n"], x))
    open(os.path.join(OUTBASE, "export.log"), "w").write("\n".join(log) + "\n")
    print("spawns escritos:", tot_sp, "| log:", len(log), "linhas")


if __name__ == "__main__":
    main()

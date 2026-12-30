#!/usr/bin/env python3
"""Exporta os gatilhos de fase (Category/Trigger/Event/Condition/Action) dos arquivos do proprio usuario.
Uso: python tools/triggers_export.py [--stats] [--only slug]
Fonte: extracted/fan_map/dungeon_*.stg (stage N de cada sala) + extracted/script/{WallTemplate,EmbarkTemplate}.stg
Saida: converted/stages/<sala>/triggers.txt (e build/game/stages/<sala>/ se existir), walls.txt e embark.txt ao lado de dungeons.txt.
NAO altera stage.txt. O que decide a funcao e o campo FuctionType, nao o nome (os nomes vem trocados em varias fases).
Formato (posicoes ja em px da engine = px do jogo x 0,8; tempos em segundos):
  trig <nome> <ativo> <usar>
  e|c|a <funcao> <repetir> <argumentos...>      e = evento, c = condicao, a = acao
  bloq <x> <y0> <y1> <lados>                    celula de 16 px que barra quem vem da esquerda (1), da direita (2) ou dos dois (3)"""
import re, os, sys, glob, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
PX = 0.8
COND = {1: "kill", 2: "timer", 3: "area", 4: "objdead", 5: "dlgstate", 6: "hp", 7: "wall", 8: "killall"}
ACT = {1: "reward", 2: "win", 3: "lose", 4: "mon", 5: "move", 6: "sound", 7: "loading", 8: "clear", 9: "trigger", 10: "opengate", 11: "nextstage",
       12: "superplayer", 13: "playerpos", 14: "obj", 15: "act15", 16: "title", 17: "ready", 18: "dialogue", 19: "delmon", 20: "fade", 21: "sethp",
       22: "setmp", 23: "motion", 24: "act24", 25: "walkto", 26: "objstate", 27: "gate", 28: "damage", 29: "water", 30: "weather", 31: "embark",
       32: "setwall", 33: "subject", 34: "infinity"}
# argumentos por funcao: (campo, tipo, padrao); tipo p = posicao px, i = inteiro, f = numero, s = texto
A = {"kill": [("MonIndex", "i", 0), ("MonKill", "i", 0)], "timer": [("Timer", "t", 0), ("IsUI", "i", 0)],
     "area": [("Left", "p", 0), ("Top", "p", 0), ("Right", "p", 0), ("Bottom", "p", 0), ("IsPlayer", "i", 1), ("HalfMore", "i", 0), ("Index", "i", 0), ("InOut", "i", 1)],
     "objdead": [("ObjIndex", "i", 0), ("ObjType", "i", 0)], "dlgstate": [("OnOff", "i", 0)],
     "hp": [("ObjectIndex", "i", 0), ("HpPercent", "f", 0), ("ObjectType", "i", 0)], "wall": [("WallSlot", "i", 0), ("IsLive", "i", 0)], "killall": [],
     "mon": [("Index", "i", 0), ("Type", "i", 0), ("Level", "i", 1), ("Boss", "i", 0), ("Right", "i", 0), ("EntranceX", "p", 0), ("EntranceY", "p", 0), ("PROBABILITY", "i", 100), ("RANDOM", "i", 0)],
     "move": [("IsPlayer", "i", 1), ("Slot", "i", 0), ("OnOff", "i", 1)], "sound": [("On", "i", 1), ("FileName", "s", "-")], "loading": [("On", "i", 0)],
     "trigger": [("On", "i", 1), ("TriggerName", "s", "-")], "ready": [("TriggerName", "s", "-")], "opengate": [("Direction", "i", 1)],
     "playerpos": [("PlayerIndex", "i", 0), ("EntranceX", "p", 0), ("EntranceY", "p", 0), ("Right", "i", 1)],
     "obj": [("Slot", "i", 0), ("Type", "i", 0), ("Generate", "i", 1), ("CrashAble", "i", 0), ("Right", "i", 1), ("EntranceX", "p", 0), ("EntranceY", "p", 0), ("Property", "f", .08), ("On", "i", 0)],
     "title": [("TitleTextStringID", "i", 0)], "dialogue": [("Dialogue", "s", "-"), ("OnOff", "i", 1)], "delmon": [("AllSlot", "i", 0), ("Slot", "i", 0)],
     "fade": [("OnOff", "i", 1), ("Speed", "i", 9), ("Red", "i", 0), ("Green", "i", 0), ("Blue", "i", 0)],
     "sethp": [("IsPlayer", "i", 1), ("Slot", "i", 0), ("HP", "f", 0)], "setmp": [("Slot", "i", 0), ("MP", "f", 0)], "motion": [("Slot", "i", 0), ("Motion", "i", 0)],
     "walkto": [("IsPlayer", "i", 1), ("Slot", "i", 0), ("Left", "p", 0), ("Top", "p", 0), ("Right", "p", 0), ("Bottom", "p", 0)],
     "objstate": [("Slot", "i", 0), ("Type", "i", 0), ("State", "i", 0), ("OBJType", "i", 0)],
     "gate": [("Slot", "i", 0), ("Type", "i", 0), ("Generate", "i", 1), ("Direction", "i", 1), ("DelayTime", "m", 0), ("EntranceX", "p", 0), ("EntranceY", "p", 0), ("On", "i", 0)],
     "damage": [("DamageID", "i", 0), ("EntranceX", "p", 0), ("EntranceY", "p", 0), ("RecycleTime", "m", 0), ("Life", "i", 1), ("StartTime", "m", 0), ("Continueance", "m", 0), ("Dir", "i", 0)],
     "water": [("OnOff", "i", 1), ("WaterHeight", "p", 0)], "embark": [("EmbarkType", "i", -1), ("EmbarkSlot", "i", -1), ("EntranceX", "p", 0), ("EntranceY", "p", 0), ("Right", "i", 0), ("EmbarkationCharSlot", "i", -1)],
     "setwall": [("WallType", "i", 0), ("WallSlot", "i", 0), ("EntranceX", "p", 0), ("IsDestroy", "i", 0), ("IsCheckInBound", "i", 1)],
     "weather": [("WeatherID", "i", 0), ("EntranceX", "u", 0), ("EntranceY", "u", 0), ("Width", "u", 0), ("Height", "u", 0), ("WindSpeedX", "f", 0), ("WindSpeedY", "f", 0), ("JumpWindRadio", "f", 0)]}


def rd(p): return re.sub(r"--\[\[.*?\]\]|--[^\n]*", "", open(p, "rb").read().decode("cp949", "replace").replace("\r", ""), flags=re.S)


TOK = re.compile(r'\s*(?:([A-Za-z_]\w*)|"((?:[^"\\]|\\.)*)"|(-?\d+\.?\d*(?:[eE][-+]?\d+)?|-?\.\d+)|(.))', re.S)
def parse(t, i=0):
    """tabela Lua literal -> dict (chaves nomeadas) + lista em ['']"""
    d = {"": []}; key = None
    while (m := TOK.match(t, i)):
        i = m.end(); w, s, n, c = m.groups(); v = None
        if c == "{": v, i = parse(t, i)
        elif c == "}": return d, i
        elif w is not None:
            q = re.compile(r"\s*=(?!=)").match(t, i)
            if q: key = w; i = q.end(); continue
            v = {"true": 1, "TRUE": 1, "false": 0, "FALSE": 0}.get(w, w)
        elif s is not None: v = s
        elif n is not None: v = float(n)
        else: continue
        if key is not None: d[key] = v; key = None
        else: d[""].append(v)
    return d, i


_C = {}
SRC = {os.path.basename(f).lower(): f for f in glob.glob("extracted/fan_map/*.stg")}
def stages(n):
    if n not in _C:
        root = parse(rd(SRC[n]))[0]
        while not any(re.fullmatch(r"stage\d+", k, re.I) for k in root):
            sub = [v for k, v in root.items() if isinstance(v, dict)]
            if not sub: break
            root = max(sub, key=lambda v: len(str(v)))
        _C[n] = {int(k[5:]): v for k, v in root.items() if re.fullmatch(r"stage\d+", k, re.I)}
    return _C[n]


def num(k, pre): return sorted((x for x in k if re.fullmatch(pre + r"\d+", x, re.I)), key=lambda s: int(re.sub(r"\D", "", s)))
def tx(s): return re.sub(r"\s+", "_", str(s).strip()) or "-"


def lines(st, C):
    out = []
    for c in num(st, "Category"):
        for k in num(st[c], "Trigger"):
            T = st[c][k]; out.append("trig %s %d %d" % (tx(T.get("TriggerName", "-")), int(T.get("Active", 1)), int(T.get("Use", 1))))
            for sec, mark in (("Event", "e"), ("Condition", "c"), ("Action", "a")):
                S = T.get(sec)
                for f in num(S, "Function") if isinstance(S, dict) else []:
                    F = S[f]; ty = int(F.get("FuctionType", 0)); fn = (COND if mark == "c" else ACT).get(ty, "t%d" % ty); C[mark + " " + fn] += 1; v = []
                    if fn == "nextstage":   # nivel e pares estagio:porcentagem
                        g = lambda k: [int(x) for x in F.get(k, {"": []})[""] if isinstance(x, float)] if isinstance(F.get(k), dict) else []
                        v = [str(int(F.get("Level", 0) or 0))] + ["%d:%d" % q for q in zip(g("Stage"), g("Percent"))]
                    for key, kind, dv in A.get(fn, []):
                        x = F.get(key, dv)
                        if kind == "s": v.append(tx(x)); continue
                        if not isinstance(x, (int, float)): x = dv
                        v.append("%g" % {"p": round(x * PX, 2), "u": x * 320, "t": x / 100, "m": x / 1000, "i": int(x), "f": x}[kind])
                    out.append(" ".join([mark, fn, str(int(F.get("Repeat", 0) or 0))] + v))
    return out


def blocos(txt, SE):
    """celulas do mapa com bloqueio lateral: FHP_NO_COME_LEFT (quem vem da esquerda) e FHP_NO_COME_RIGHT (quem vem da direita) -> bloq <x> <y> <1|2|3>, juntando a coluna"""
    m = re.match(r"# fase: (.+?\.lua)", txt); lp = m and SE.fan(m[1])
    if not lp: return []
    s = SE.rd(lp); d = collections.defaultdict(int)
    for x, y, f in re.findall(r'\{\s*(\d+),\s*(\d+),\s*([\w +|]+),\s*"', s[s.find("FOOTHOLD_DATA"):]):
        k = ("FHP_NO_COME_LEFT" in f) + 2 * ("FHP_NO_COME_RIGHT" in f)
        if k: d[int(x), int(y)] |= k
    o = []
    for (x, y), k in sorted(d.items()):
        if o and o[-1][0] == x and o[-1][3] == k and o[-1][2] == y: o[-1][2] = y + 1
        else: o.append([x, y, y + 1, k])
    return ["bloq %d %d %d %d" % (x * 16, a * 16, b * 16, k) for x, a, b, k in o]


def main():
    import stages_export as SE; nb = []
    C = collections.Counter(); n = 0; sem = []; only = sys.argv[sys.argv.index("--only") + 1] if "--only" in sys.argv else ""
    for f in sorted(glob.glob("converted/stages/*/stage.txt")):
        d = os.path.basename(os.path.dirname(f)); m = re.search(r"\(([^()]*?\.stg) stage (\d+)\)", open(f, encoding="utf-8").read(3000))
        if only and only not in d: continue
        if not m or m[1].lower() not in SRC or int(m[2]) not in stages(m[1].lower()): sem.append((d, m and m[0])); continue
        L = lines(stages(m[1].lower())[int(m[2])], C); n += 1; b = blocos(open(f, encoding="utf-8").read(400), SE); L += b
        if b: nb.append(d)
        for r in ("converted/stages/", "build/game/stages/"):
            if os.path.isdir(r + d): open(r + d + "/triggers.txt", "w", encoding="utf-8", newline="\n").write("# tools/triggers_export.py: %s stage %s\n" % (m[1], m[2]) + "\n".join(L) + "\n")
    W = parse(rd("extracted/script/WallTemplate.stg"))[0]; E = {k: int(v) for k, v in re.findall(r"\b((?:WALL|EMB)_\w+)\s*=\s*(\d+)", rd("extracted/script/Enum.stg"))}; w = []
    for q in W["WallList"][""]:
        w.append("wall %d %d %g" % (E.get(q["ID"], -1), int(q.get("DIRECTION") == "WALL_RIGHT"), q.get("CHAR_INBOUND_SIZE", 0) * PX))
        for k, a in (("Creat_Particle", "on"), ("Broken_Particle", "off")):
            for p in q.get(k, {"": []})[""]: w.append("%s %s %g %g" % (a, p[""][0], p[""][1] * 320, p[""][2] * 320))
    e = []
    for q in parse(rd("extracted/script/EmbarkTemplate.stg"))[0]["EmbarkList"][""]:
        g = lambda k, dv=0: q.get(k, dv) if isinstance(q.get(k, dv), (int, float)) else dv
        e.append("embark %d %s hp=%g scale=%g aw=%g ah=%g pw=%g ph=%g aox=%g aoy=%g pox=%g poy=%g bone=%d portal=%d script=%s" % (E.get(q["ID"], -1), q["ID"], g("MAXHP"), g("SCALE", 1), g("ATTACK_WIDTH") * PX, g("ATTACK_HEIGHT") * PX,
            g("PUSH_WIDTH") * PX, g("PUSH_HEIGHT") * PX, g("OFFSET_ATTACK_WIDTH") * 320, g("OFFSET_ATTACK_HEIGHT") * 320, g("OFFSET_PUSH_WIDTH") * 320, g("OFFSET_PUSH_HEIGHT") * 320, g("DEFAULT_CHARUP_BONE_ID", -1), g("CHECK_PORTAL"), q.get("ACTION_SCRIPT")))
        for p in q["Mesh"][""]: e.append("mesh %s %s" % tuple(p[""][:2]))
    if not only:
        for r in ("converted/stages/", "build/game/stages/"):
            if os.path.isdir(r): open(r + "walls.txt", "w", newline="\n").write("\n".join(w) + "\n"); open(r + "embark.txt", "w", newline="\n").write("\n".join(e) + "\n")
    print(n, "salas com gatilhos;", len(sem), "sem fonte:", sem[:8]); print(len(nb), "salas com bloqueio lateral:", *nb)
    if "--stats" in sys.argv: print(*("%s=%d" % x for x in C.most_common()), sep="\n")


if __name__ == "__main__": main()

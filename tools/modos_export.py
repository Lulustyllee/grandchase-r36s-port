#!/usr/bin/env python3
"""Dados dos modos de um jogador que nao vinham no export das dungeons -> converted/modos/ (copiar para build/game/modos/).
  modos.txt         portais dimensionais (InfinityDungeonInfo.lua, QuestSign.stg, RankCorrectionValue.stg) e cruzada (MonsterCrusader.stg)
  mons.txt          atributos por monstro + tabela por nivel (MonsterStat.lua), pois o nivel e sorteado na hora
  <mapa>/stage.txt  so os mapas que nenhuma dungeon exportada usa;  _mon/ _tex/  so o que falta em stages/_mon e stages/_tex
Uso: python tools/modos_export.py [--force]"""
import os, re, sys, collections, shutil
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import stages_export as SE, ai_export as AI, _br
ROOT = SE.ROOT; BASE = os.path.join(ROOT, "converted", "stages"); OUT = os.path.join(ROOT, "converted", "modos")
BMON, BTEX = os.path.join(BASE, "_mon"), os.path.join(BASE, "_tex")
SE.OUTBASE = OUT; SE.MONDIR = AI.MONDIR = os.path.join(OUT, "_mon"); SE.TEXDIR = os.path.join(OUT, "_tex"); SE.PREVDIR = os.path.join(SE.EX, "_gen", "prev_modos")
AI.OUTAI = os.path.join(OUT, "_mon", "ai")
SCR = lambda n: re.sub(r"--[^\n]*", "", re.sub(r"--\[\[.*?\]\]", "", SE.rd(os.path.join(SE.EX, "script", n)), flags=re.S))


def stage_index():
    r = {}
    for d in sorted(os.listdir(BASE)):
        p = os.path.join(BASE, d, "stage.txt")
        if os.path.exists(p):
            m = re.search(r"fase: (.+?\.lua)", open(p, errors="replace").readline())
            if m: r.setdefault(m.group(1).lower(), "stages/" + d)
    return r


def main():
    force = "--force" in sys.argv; SE.FORCE = force
    for p in (OUT, SE.MONDIR, SE.TEXDIR, AI.OUTAI): os.makedirs(p, exist_ok=True)
    idx = stage_index(); todo = collections.OrderedDict(); log = []
    def mapdir(lua):
        k = lua.lower()
        if k in idx: return idx[k]
        s = re.sub(r"[^a-z0-9]+", "_", re.sub(r"\.lua$", "", k)).strip("_"); todo[lua] = s; return "modos/" + s
    enum = {a: int(b) for a, b in re.findall(r"(\w+)\s*=\s*(\d+)", SE.rd(os.path.join(SE.EX, "script", "Enum.stg")))}
    br = _br.br(".str"); L = ["# gerado por tools/modos_export.py"]; ids = set(); bosses = set()
    # ---- portais dimensionais
    for l in open(os.path.join(ROOT, "converted", "herodungeon", "infinity.txt"), encoding="utf-8"):
        if not l.startswith("inf"): continue
        n = int(l.split()[1]); q = re.search(r"GC_GM_QUEST(\d+)", l).group(1); num = lambda k: re.search(k + r"=(\d+)", l).group(1)
        tot, dec, hit = SIGN[n]; name = br[str(13196 + n)]
        L.append("inf %d id=%d slug=%s lv=%s req=%d total=%d dec=%d hit=%d regen=%s start=%s wait=%s min=%s max=%s bossrank=%s nome=%s" % (n, enum["GC_GM_QUEST" + q], SLUG[n], num("START_MONSTER_LEVEL"), REQ[n], tot, dec, hit, num("MONSTER_REGEN_TIME"), num("START_MONSTER_LEVEL"), num("REGEN_WAIT_TIME"), num("MIN_BOSS_REGEN_TIME"), num("MAX_BOSS_REGEN_TIME"), num("BOSS_REGEN_RANK"), name))
        st = re.search(r"STAGE_INFO=\{(.*?)\}", l).group(1).split(",")
        L.append("maxn %d %s" % (n, re.search(r"MAX_MONSTER_NUM=\{([\d,]+)\}", l).group(1).split(",")[0]))
        for s in st: L.append("mapa %d %s" % (n, mapdir(s)))
        g = re.search(r"START_MONSTER_GROUP=\{([\d,]+)\}", l).group(1); L.append("ini %d %s" % (n, g)); ids.update(map(int, g.split(",")))
        for r, lv, rate, grp in re.findall(r"RANK=(\d+),LEVEL=(\d+),REGEN_GROUP_RATE=\{(.*?)\}\},?REGEN_MONSTER_GROUP=\{([\d,]+)\}", l.replace("}},REGEN_MON", "}},REGEN_MON")):
            L.append("rank %d %s lv=%s taxa=%s mon=%s" % (n, r, lv, re.sub(r"[{}]", "", rate.replace("},{", ";")).replace(",", ":").replace(";", ","), grp)); ids.update(map(int, grp.split(",")))
        for r, rn, lv, grp in re.findall(r"RANK=(\d+),RNADOM=(\d+),LEVEL=(\d+),BOSS_LIST=\{([\d,]+)\}", l):
            L.append("chefe %d %s um=%s lv=%s mon=%s" % (n, r, rn, lv, grp)); bosses.update(map(int, grp.split(",")))
    # ---- cruzada
    T = SE.templates()
    for k, m in enumerate(re.finditer(r'Map\s*=\s*"([^"]+)",\s*MonsterID\s*=\s*(\w+),\s*TextureIndex\s*=\s*(\d+),\s*ExpRatio\s*=\s*([\d.]+),\s*GPRatio\s*=\s*([\d.]+)', SCR("MonsterCrusader.stg"))):
        i = enum[m.group(2)]; bosses.add(i); extra = "101,102" if i == 100 else "-"
        if i == 100: bosses.update((101, 102))
        L.append("cruz %d mon=%d lv=%d exp=%s gp=%s junto=%s mapa=%s" % (k, i, T[i]["lvl"], m.group(4), m.group(5), extra, mapdir(m.group(1))))
    for i in (12978, 12963, 12964): L.append("msg %d %s" % (i, re.sub(r"#c(X|[0-9A-Fa-f]{6})", "", br[str(i)]).replace("\\n", "\n").replace("\n", "|")))
    # ---- monstros que faltam
    need = [i for i in sorted(ids | bosses) if not os.path.exists(os.path.join(BMON, SE.mon_slug(i) + ".bin"))]
    SE.BOSS_IDS.clear(); print("monstros novos:", len(need))
    for i in need:
        _, r, lg = SE.convert_monster(i); log += lg
        if not r.get("ok"): print("  FALHOU", i, r)
    rep = {}
    for i in need:
        f = T[i]["ai"]; p = SE.fan_ai(f) if f else None
        if p and f.lower() not in rep: rep[f.lower()] = AI.compile_file(p)
    class A: motions = True
    AI.link(rep, SE, A)
    s, w = SE.stat_tables(); mL = ["# nv <nivel> <atk> <vit> <exp>   |   mon <id> <slug> <pasta> ..."]
    mL += ["nv %d %g %g %g" % ((k,) + s[k]) for k in sorted(s)]
    names = {}
    for l in open(os.path.join(BMON, "names.txt"), encoding="utf-8"):
        p = l.rstrip("\n").split(" ", 2); names[p[0]] = p
    byAi = {}
    for i in sorted(T):
        p = names.get(SE.mon_slug(i))
        if p and len(p) > 2 and T[i]["ai"]: byAi.setdefault(T[i]["ai"].lower(), p[2])
    for i in sorted(ids | bosses):
        tp = T[i]; sl = SE.mon_slug(i); a = SE.ai_info(tp["ai"], tp["init"]); ww = w.get(i, [1, 1, 1, 1, 1, 0, 0]); d = os.path.join(BMON if i not in need else SE.MONDIR, sl)
        if not os.path.exists(d + ".bin"): log.append("sem modelo %d %s" % (i, sl)); continue
        nm = names.get(sl, [sl, "0.7", byAi.get((tp["ai"] or "").lower(), "")])
        mL.append("mon %d %s %s esc=%g larg=%g alt=%g wexp=%g watk=%g wvit=%g pct=%g vel=%.0f alc=%d visao=%d rec=%.2f voa=%d defn=%g defs=%g sombra=%s nome=%s" % (
            i, sl, "stages" if i not in need else "modos", tp["scale"], tp["w"] * .8, tp["h"] * .8, ww[0], ww[3], ww[4], a["dmg"] or 15, tp["walk"] * 400 * 55 * .8,
            (a["reach"] or tp["w"] + 40) * .8, (a["sight"] or 400) * .8, a["cooldown"] or 3, a["fly"], ww[5], ww[6], nm[1], nm[2] if len(nm) > 2 else ""))
    # ---- mapas que faltam
    print("mapas novos:", list(todo.values()))
    for lua, slug in todo.items():
        dst = os.path.join(OUT, slug)
        job = dict(k=0, mon={}, d=dict(slug=slug, stg="modos", stages=[dict(n=0, lua=lua, luapath=SE.fan(lua), spawns=[], ppos={}, gate=None, boss=set(), info=dict(has_gen=True))]))
        r = SE.write_stage(job); log += r[4]; print("  ", r[:4]); src = os.path.join(OUT, slug + "_00")
        if os.path.isdir(dst): shutil.rmtree(dst)
        os.rename(src, dst); p = os.path.join(dst, "stage.txt"); t = open(p).read()
        for tx in set(re.findall(r"\.\./_tex/(\S+)", t)):
            if os.path.exists(os.path.join(BTEX, tx)):
                t = re.sub(r"\.\./_tex/%s(?=\s)" % re.escape(tx), "../../stages/_tex/" + tx, t)
        open(p, "w").write(t)
    for f in os.listdir(SE.TEXDIR):
        if os.path.exists(os.path.join(BTEX, f)): os.remove(os.path.join(SE.TEXDIR, f))
    shutil.rmtree(AI.OUTAI, ignore_errors=True)
    for f in os.listdir(SE.MONDIR):
        if f.endswith(".json"): os.remove(os.path.join(SE.MONDIR, f))
    open(os.path.join(OUT, "modos.txt"), "w", encoding="utf-8", newline="\n").write("\n".join(L) + "\n")
    open(os.path.join(OUT, "mons.txt"), "w", encoding="utf-8", newline="\n").write("\n".join(mL) + "\n")
    # ---- musica (TGSoundOnOff das quatro fases) e arte da lista
    snd = os.path.join(OUT, "sound"); os.makedirs(os.path.join(snd, "bgm"), exist_ok=True); shutil.copy(os.path.join(ROOT, "game_data", "Music", "Theme_Karuel.mp3"), os.path.join(snd, "bgm"))
    open(os.path.join(snd, "sound.txt"), "w", newline="\n").write("bgm modo_infinito bgm/Theme_Karuel.mp3\n")
    art = os.path.join(OUT, "art"); os.makedirs(art, exist_ok=True); IM = SE.Image; op = lambda n: IM.open(SE.depot.path(n)).convert("RGBA")
    d = op("infinity_dungeon_loading.dds").crop((250, 85, 550, 385)).resize((128, 128), IM.LANCZOS)   # o portal da tela de carga
    for s in SLUG: SE.write_tex(d, os.path.join(art, "dun_%s.tex" % s))
    full = op("infinity_dungeon_loading.dds").crop((0, 0, 800, 600))
    for i in range(98, 102):   # carregamento e quadro da sala
        SE.write_tex(full.resize((512, 384), IM.LANCZOS), os.path.join(art, "load_%d.tex" % i)); SE.write_tex(full.crop((180, 110, 620, 350)).resize((256, 140), IM.LANCZOS), os.path.join(art, "room_%d.tex" % i))
    for k in range(21):   # quadros da cruzada: 4 por textura, sem a faixa com o nome em coreano
        x, y = (k % 4 % 2) * 256, (k % 4 // 2) * 256; c = op("monstercrusader%d.dds" % (k // 4 + 1)).crop((x + 76, y + 52, x + 214, y + 190)).resize((128, 128), IM.LANCZOS)
        SE.write_tex(c, os.path.join(art, "dun_cruzada_%02d.tex" % k))
        SE.write_tex(op("monstercrusader%d.dds" % (k // 4 + 1)).crop((x + 76, y + 70, x + 214, y + 145)).resize((256, 140), IM.LANCZOS), os.path.join(art, "room_%d.tex" % (2000 + k)))
        if k == 0: SE.write_tex(c, os.path.join(art, "dun_cruzada.tex"))
    print("\n".join(log[:40]))


# QuestSign.stg: RANK_TOTAL_SCORE, RANK_DECREASE_NUM, RANK_DECREASE_NUM_OF_HITTED_BY_MONSTER das quatro dungeons; requisito de DungeonInfo.lua
SIGN = [(1288618, 50, 98), (1602455, 52, 116), (1980671, 54, 132), (2189610, 56, 145)]
SLUG = ["infinito_ellia_00", "infinito_xenia_00", "infinito_aton_00", "infinito_arquimidia_00"]
REQ = [19, 27, 55, 58]
if __name__ == "__main__": main()

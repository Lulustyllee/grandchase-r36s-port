#!/usr/bin/env python3
"""Rank da dungeon -> converted/rank/ (tudo lido dos arquivos do usuario).
rank.txt    row <id da dungeon> <dificuldade 0|1|2|255> <total> <queda por quadro> <perda por ponto de dano recebido>
            atk/dec/atk_inf/dec_inf <1..6 jogadores>   grade <F E D C B A S SS>
            (QuestSign.stg + RankCorrectionValue.stg; numeros de dungeon de Enum.stg)
rankfx.txt  particulas UI_Rank_* (particle_script/rank_particle.KTP), mesmo formato de fx.txt; texturas ao lado
sound.txt   sons da contagem, da troca de nota e do alerta (sound.stg -> wav)
Uso: python tools/rank_export.py"""
import os, re, shutil, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import particles_export as P
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
SC = os.path.join(ROOT, "extracted", "script"); OUT = os.path.join(ROOT, "converted", "rank")
SND = {"rank_up": "972014", "boss_alram": "972015", "result_pop": "Dungeon_result_Pop_up_back", "result_score": "Dungeon_Result_Score"}
LV = {"LEVEL_EASY": 0, "LEVEL_NORMAL": 1, "LEVEL_HARD": 2, "LEVEL_HELL": 255}

def rd(n): return re.sub(r"--[^\n]*", "", open(os.path.join(SC, n), "rb").read().decode("cp949", "replace").replace("--[[", "\x01").replace("--]]", "\x02")) if n != "RankCorrectionValue.stg" else re.sub(r"--[^\n]*", "", re.sub(r"--\[\[.*?--\]\]", "", open(os.path.join(SC, n), "rb").read().decode("cp949", "replace"), flags=re.S))

def main():
    os.makedirs(OUT, exist_ok=True)
    enum = {m.group(1): int(m.group(2)) for m in re.finditer(r"^\s*(GC_GM_\w+)\s*=\s*(\d+)", rd("Enum.stg"), re.M)}
    L = ["# gerado por tools/rank_export.py (QuestSign.stg, RankCorrectionValue.stg)"]; c = rd("RankCorrectionValue.stg")
    for k, n in (("ATTACK_VALUE", "atk"), ("DECREASE_VALUE", "dec"), ("ATTACK_VALUE_IN_INFINITE_DUN", "atk_inf"), ("DECREASE_VALUE_IN_INFINITE_DUN", "dec_inf"), ("RANK_GRADE_RATIO", "grade")):
        m = re.search(r"\b" + k + r"\s*=\s*\{\s*VALUE\s*=\s*\{([^}]*)\}", c); L.append(n + " " + " ".join(x.strip() for x in m.group(1).split(",") if x.strip()))
    seen = {}
    for b in re.split(r"\bID\s*=\s*", rd("QuestSign.stg"))[1:]:
        i = enum.get(re.match(r"\w+", b).group(0))
        if i is None: continue
        for l in re.split(r"\bLevel\s*=\s*", b)[1:]:
            w = re.match(r"\w+", l).group(0); lv = LV[w] if w in LV else int(w)
            g = lambda k: (lambda m: float(m.group(1)) if m else 0.0)(re.search(r"\b" + k + r"\s*=\s*([\d.]+)", l))
            v = (g("RANK_TOTAL_SCORE"), g("RANK_DECREASE_NUM"), g("RANK_DECREASE_NUM_OF_HITTED_BY_MONSTER"))
            if v[0] > 0: seen.setdefault((i, lv), v)
    for (i, lv), v in sorted(seen.items()): L.append("row %d %d %.3f %.6f %.5f" % (i, lv, *v))
    open(os.path.join(OUT, "rank.txt"), "w", newline="\n").write("\n".join(L) + "\n"); print("linhas", len(seen))
    P.OUT = OUT; F = ["# gerado por tools/rank_export.py (rank_particle.KTP; formato de docs/particles.md; tela de 640 px de largura)"]; fal = []
    p = next(q for q in P.ktp_files() if os.path.basename(q).lower() == "rank_particle.ktp")
    for e in P.parse_ktp(P.rd(p)):
        if not e["name"].startswith("UI_Rank_"): continue
        ln = (P.fx_line(e) or "").replace(" tex=", " tex=../rank/"); (F.append(ln) if ln else fal.append(e["name"]))
    open(os.path.join(OUT, "rankfx.txt"), "w", newline="\n").write("\n".join(F) + "\n"); print("particulas", len(F) - 1, "sem textura", fal)
    ids = dict(re.findall(r'ID\s*=\s*"([^"]+)"\s*,\s*FILENAME\s*=\s*"([^"]+)"', rd("sound.stg"))); S = []
    kom = {f.lower(): os.path.join(d, f) for d in reversed(sorted(os.path.join(ROOT, "extracted", "sound", x) for x in os.listdir(os.path.join(ROOT, "extracted", "sound")))) if os.path.isdir(d) for f in os.listdir(d)}
    for k, i in SND.items():
        f = kom.get(ids.get(i, "").lower())
        if not f: print("sem som", k, ids.get(i)); continue
        shutil.copyfile(f, os.path.join(OUT, k + ".wav")); S.append("sfx %s ../rank/%s.wav" % (k, k))
    open(os.path.join(OUT, "sound.txt"), "w", newline="\n").write("\n".join(S) + "\n"); print("sons", len(S))

if __name__ == "__main__": main()

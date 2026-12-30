#!/usr/bin/env python3
"""Exporta som do GC para converted/sound/ (uso: python -I tools/sound_export.py).

Entradas (ja extraidas por tools/kom_extract.py --out extracted/sound/<kom>; este script extrai
sozinho se faltar): game_data/Sound/*.kom (wav), game_data/Music/*.mp3,
extracted/script/sound.stg (ID -> wav), music.stg (Track -> mp3),
extracted/fan_map/dungeon_*.stg (TG_EACTION_SOUND_ONOFF com FileName .mp3 = BGM da fase).
Saida: converted/sound/{sfx,bgm}/ + sound.txt:
    bgm <nome> <arquivo relativo>        sfx <evento> <arquivo relativo>
"""
import os, re, shutil, subprocess, sys, glob

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
EXT = os.path.join(ROOT, "extracted")
OUT = os.path.join(ROOT, "converted", "sound")
MUSIC = os.path.join(ROOT, "game_data", "Music")

# evento -> ID de sound.stg (fonte: PlaySound em Char_Script/Elesis1Script.stg e DAMAGE_SOUND)
SFX_IDS = {
    "ui_move": 73, "ui_ok": 31, "ui_back": 31, "ui_click": 31,
    "elesis_atk1": 1, "elesis_atk2": 2, "elesis_atk3": 1, "elesis_atk4": 2, "elesis_atk5": 1,  # ATK1_1..5
    "elesis_dash": 4, "elesis_dashatk": 2, "elesis_jump": 4, "elesis_jumpatk": 2,
    "elesis_special1": 15, "elesis_special2": 16, "elesis_special3": 17,
    "elesis_hit": 18, "elesis_hit2": 19, "elesis_die": 49, "elesis_win": 56, "elesis_start": 110,
    "hit_slash": 6, "hit_strike": 7, "hit_strong": 8, "block": 12,
    "item_take": 9, "item_use": 10,
    "mon_orc_hit": 233, "mon_orc_die": 234, "mon_die": 48,
    "mon_generic_hit": 50, "mon_generic_die": 48,
    "mon_orc_atk": "mon_BloodyWindOrc_Fighter_Swing.wav",
}
EXTRA_NAMES = {  # eventos por nome de wav (sem ID conhecido no script)
    "gate_open": "gateopen.wav", "boss_alarm": "danger.wav", "stage_clear": "completed.wav",
    "game_over": "failed.wav", "levelup": "LevelUpEffect.wav", "potion": "Potion_Drink.wav", "mon_orc_atk": "mon_BloodyWindOrc_Fighter_Swing.wav",
}
# nome de BGM -> GC_BGM_* (Enum.stg / music.stg mediaN)
BGM_TRACKS = {"title": 19, "menu": 26, "world": 26, "square": 27, "win": 3, "lose": 4, "main_theme": 0,
              "gorgos": 16, "run": 18, "lets_go": 5, "village": 11, "castle": 7, "legend": 6,
              "mon_attack": 2, "game_start": 14, "island": 40, "iceberg": 41, "iceberg_boss": 42,
              "giantrock": 43, "giantrock_boss": 44, "bermesiah": 45, "elia": 46, "xenia": 47,
              "silverland": 48, "atum": 49, "achaemedia": 50, "coordishop": 51}

def rd(p):
    return open(p, "rb").read().decode("cp949", "replace")

def main():
    soundkoms = sorted(glob.glob(os.path.join(ROOT, "game_data", "Sound", "*.kom")))
    wavs = {}  # nome minusculo -> caminho
    for k in soundkoms:
        d = os.path.join(EXT, "sound", os.path.splitext(os.path.basename(k))[0])
        if not os.path.isdir(d):
            subprocess.check_call([sys.executable, "-I", os.path.join(ROOT, "tools", "kom_extract.py"), k, "--out", d],
                                  stdout=subprocess.DEVNULL)
        for f in os.listdir(d):
            wavs.setdefault(f.lower(), os.path.join(d, f))   # primeiro KOM vence
    ids = {}
    for m in re.finditer(r'ID\s*=\s*"(\d+)"\s*,\s*FILENAME\s*=\s*"([^"]+)"', rd(os.path.join(EXT, "script", "sound.stg"))):
        ids[int(m.group(1))] = m.group(2)
    music = {}
    for m in re.finditer(r'media(\d+)\s*=\s*\{\s*file\s*=\s*"([^"]+)"', rd(os.path.join(EXT, "script", "music.stg"))):
        music.setdefault(int(m.group(1)), m.group(2))
    mus_files = {f.lower(): f for f in os.listdir(MUSIC) if f.lower().endswith((".mp3", ".wav", ".ogg"))}

    shutil.rmtree(OUT, ignore_errors=True)
    os.makedirs(os.path.join(OUT, "sfx")); os.makedirs(os.path.join(OUT, "bgm"))
    lines = []
    def put_sfx(ev, name):
        src = wavs.get(name.lower())
        if not src: print("FALTA sfx", ev, name); return
        shutil.copyfile(src, os.path.join(OUT, "sfx", os.path.basename(src)))
        lines.append("sfx %s sfx/%s" % (ev, os.path.basename(src)))
    for ev, v in SFX_IDS.items():
        name = v if isinstance(v, str) else ids.get(v)
        if name: put_sfx(ev, name)
    for ev, name in EXTRA_NAMES.items():
        if not any(l.startswith("sfx %s " % ev) for l in lines): put_sfx(ev, name)

    def put_bgm(nome, fn):
        real = mus_files.get(fn.lower())
        if not real: print("FALTA bgm", nome, fn); return
        dst = os.path.join(OUT, "bgm", real)
        if not os.path.exists(dst): shutil.copyfile(os.path.join(MUSIC, real), dst)
        lines.append("bgm %s bgm/%s" % (nome, real))
    for nome, n in BGM_TRACKS.items():
        if n in music: put_bgm(nome, music[n])
    for n, fn in sorted(music.items()):
        put_bgm("track%d" % n, fn)
    # fases: arquivos .stg de dungeon; BGM = mp3 de SOUND_ONOFF com On=1; ultimo distinto = chefe
    for p in sorted(glob.glob(os.path.join(EXT, "fan_map", "[Dd]ungeon_*.stg"))):
        txt = rd(p)
        seq = []
        for blk in re.findall(r'TG_EACTION_SOUND_ONOFF.*?FileName\s*=\s*"([^"]+\.(?:mp3|wav|ogg))"(.*?)\}', txt, re.S):
            pass
        for m in re.finditer(r'TG_EACTION_SOUND_ONOFF(.*?)FileName\s*=\s*"([^"]+)"', txt, re.S):
            on = re.search(r'On\s*=\s*(\d)', m.group(1))
            if (not on or on.group(1) == "1") and m.group(2).lower() in mus_files and m.group(2) not in seq:
                seq.append(m.group(2))
        if not seq: continue
        base = os.path.splitext(os.path.basename(p))[0].lower()
        put_bgm(base, seq[0])
        if len(seq) > 1: put_bgm(base + "_boss", seq[-1])
    with open(os.path.join(OUT, "sound.txt"), "w", encoding="utf-8") as f:
        f.write("# gerado por tools/sound_export.py\n" + "\n".join(lines) + "\n")
    print("ok:", len(lines), "entradas;", len(os.listdir(os.path.join(OUT, "bgm"))), "bgm,", len(os.listdir(os.path.join(OUT, "sfx"))), "sfx")

main()

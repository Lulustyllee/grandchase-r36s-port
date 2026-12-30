#!/usr/bin/env python3
"""Converte tudo de uma vez: roda os conversores na ordem certa e junta o resultado em jogo/, a pasta que o motor le.

Uso, na raiz do projeto, depois de tools/extrair.py:
    python tools/converter.py                    tudo
    python tools/converter.py --de ui_export     recomeca desse passo
    python tools/converter.py --so ui_export     so esse passo
    python tools/converter.py --lista            mostra a ordem
    python tools/converter.py --continuar        se foi interrompido: pula os passos que ja terminaram
    python tools/converter.py --nucleos 2        quantos processos usar na parte das fases (padrao: metade dos nucleos)

Um passo que falha nao para os outros: o resumo do fim diz quais foram, e a mensagem completa fica em build/logs/.
"""
import argparse, os, shutil, subprocess, sys, time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CONV, GAME, LOGS, OUT = (os.path.join(ROOT, *p) for p in (("converted",), ("build", "game"), ("build", "logs"), ("jogo",)))
G = "build/game"

# "=" copia para build/game o que os passos anteriores gravaram em converted/: alguns conversores leem e completam essa pasta.
STEPS = """
stages_export --all --jobs {nucleos}
ai_export --motions
monnames_export
mon_shading
triggers_export
story_export
chars_export --all --jobs
fix_base_parts converted
forms_export
skills_export
skillatk_export --jobs
combat_export --all
moves_export --all --jobs
wake_export
win_export
portal_export
particles_export
sound_export
charsfx_export
=
dmgobj_export
blows_export
special_export
forms_fx_export
rank_export
hudx_export
sysfx_export
anims_export
=
forms_merge
chain_anims 14 14_1 14_2 14_3 4_2
runloop_export
jumpdash_export converted/moves
slash_windows
trail_apply
jumpdash_export build/game/moves
hardobj_seed
jin4_stance
hardobj_apply
status_export
monfx_export
special_dmg_export --all
items_export
potions_export
coordi_export
equip_export
cash_export
pets_export
petmotion_export
pets_info
petextra_export
skillfx_export
bufffx_export
cards_export
sets_export
rune_export
forge_export
titles_export
attributes_export
ability_export
chase_export
agit_export
progress_export
=
missions_export
=
herodungeon_export
sys_icons_export
maplinks_export
ui_export
ui_texmap
ui_flow
ui_polish converted/ui/screens_rt.txt
=
hud_fix
ui2_export
minigame_export
mounts_export
=
sndrules_export
winsnd_export
monsfx_export
stagebgm_export
menus_export
cashextra_export
craft_export
boxes_export
boxes_same
necklace_export
events_export
agitmap_export
modos_export
clima_export
loading_export
ui3_export --copiar
ui4_export
gates_fix
jumpzone_export
stage_reach fix
=
point_export --go
special_dmg_export --merge build/game/chars
combo_export build/game
epic_export
scrolls_export
itens3_pecas
itens3_export
itens3_modelos
dunglv_gen
fill_exp
mondung_export
icons_fix
fx_names
player_base
""".split("\n")[1:-1]


def sync(src, dst):
    """Copia o que e novo ou mais recente em src."""
    n = 0
    for dp, dn, fn in os.walk(src):
        dn[:] = [d for d in dn if d not in ("_tmp", "_new", "__pycache__")]   # _new: forms_merge e special_dmg_export juntam
        to = os.path.join(dst, os.path.relpath(dp, src)); os.makedirs(to, exist_ok=True)
        for f in fn:
            a, b = os.path.join(dp, f), os.path.join(to, f); s = os.stat(a)
            if os.path.exists(b) and os.stat(b).st_mtime >= s.st_mtime: continue
            shutil.copy2(a, b); n += 1
    return n


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--de", metavar="PASSO"); ap.add_argument("--so", metavar="PASSO"); ap.add_argument("--lista", action="store_true")
    ap.add_argument("--continuar", action="store_true"); ap.add_argument("--sem-copia", action="store_true", help="nao monta jogo/: o resultado fica em build/game")
    ap.add_argument("--nucleos", type=int, default=max(1, (os.cpu_count() or 2) // 2))
    a = ap.parse_args(); steps = [s.replace("{nucleos}", str(a.nucleos)) for s in STEPS]
    if a.lista: print("\n".join(s if s != "=" else "(junta em build/game)" for s in steps)); return 0
    names = [s.split()[0] for s in steps]
    for n in (a.de, a.so):
        if n and n not in names: sys.exit(f"Nao existe o passo {n}. Veja --lista.")
    if a.de: steps = steps[names.index(a.de):]
    if a.so: steps = [s for s in steps if s.split()[0] == a.so]
    if not os.path.isdir(os.path.join(ROOT, "extracted", "script")): sys.exit("Rode antes: python tools/extrair.py")
    try: import PIL, numpy, lupa  # noqa: F401
    except ImportError as ex: sys.exit(f"Falta uma biblioteca: {ex.name}. Instale com: pip install pillow numpy lupa")
    for d in (CONV, GAME, LOGS, os.path.join(ROOT, "build", "ag_vis")): os.makedirs(d, exist_ok=True)
    env = dict(os.environ, PYTHONIOENCODING="utf-8", PYTHONUTF8="1", PYTHONDONTWRITEBYTECODE="1"); bad = []; t0 = time.time()
    done = os.path.join(ROOT, "build", "feitos.txt"); ok = set()   # passos ja terminados, para --continuar
    if a.continuar and os.path.exists(done): ok = set(open(done, encoding="utf-8").read().split("\n"))
    elif not (a.so or a.de): open(done, "w").close()
    sync(os.path.join(ROOT, "dados"), GAME)   # tabelas anotadas a mao pelo autor (precos, bonus da colecao)
    if a.de: sync(CONV, GAME)
    for i, s in enumerate(steps, 1):
        key = f"{i} {s}"
        if key in ok: continue
        if s == "=": print(f"[{i}/{len(steps)}] juntando: {sync(CONV, GAME)} arquivos", flush=True); continue
        n, *args = s.split(); t = time.time(); log = os.path.join(LOGS, n + ".log")
        with open(log, "w", encoding="utf-8") as f:
            rc = subprocess.run([sys.executable, "-B", "-X", "utf8", os.path.join("tools", n + ".py"), *args], cwd=ROOT, env=env, stdout=f, stderr=subprocess.STDOUT).returncode
        print(f"[{i}/{len(steps)}] {s}: {'ok' if rc == 0 else 'FALHOU'} ({time.time() - t:.0f} s)", flush=True)
        if rc: bad.append(n)
        elif not (a.so or a.de):
            with open(done, "a", encoding="utf-8") as f: f.write(key + "\n")
    if not (a.so or a.sem_copia): print(f"montando jogo/: {sync(GAME, OUT)} arquivos")
    print(f"\n{time.time() - t0:.0f} s. " + (f"Falharam {len(bad)}: {', '.join(bad)}. Veja build/logs/." if bad else "Tudo certo."))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())

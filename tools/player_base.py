#!/usr/bin/env python3
"""player/: o personagem que o motor carrega ao abrir, antes de saber qual foi escolhido no save. E a Elesis da 1a classe, copiada de chars/0."""
import os, shutil
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FILES = ["player.bin", "player.tex"] + ["player_%s.bin" % a for a in "anim walk_anim run jump hit die atk1 atk2 atk3 atk4 atk5 airatk dashatk flyatk sp1 sp2 sp3".split()]
for base in ("converted", os.path.join("build", "game")):
    src, dst = (os.path.join(ROOT, base, *p) for p in (("chars", "0"), ("player",)))
    os.makedirs(dst, exist_ok=True)
    for f in FILES: shutil.copy2(os.path.join(src, f), os.path.join(dst, f))
print("player:", len(FILES), "arquivos")

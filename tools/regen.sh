#!/bin/bash
# Refaz personagens, formas, golpes, movimentos, particulas e efeitos a partir de game_data/. Rodar na raiz do projeto.
cd "$(dirname "$0")/.." || exit 1
export PYTHONIOENCODING=utf-8; mkdir -p build
for s in "chars_export --all --jobs" "forms_export" "skillatk_export --jobs" "combat_export --all" "moves_export --all --jobs" "particles_export" "charsfx_export"; do
  set -- $s; echo "=== $s"; n=$1; shift
  python tools/$n.py "$@" > build/regen_$n.log 2>&1; echo "saida $?"; tail -2 build/regen_$n.log
done

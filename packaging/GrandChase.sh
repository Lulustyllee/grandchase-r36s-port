#!/bin/bash
# GrandChase - port nativo para portateis ARM64, estilo PortMaster
XDG_DATA_HOME=${XDG_DATA_HOME:-$HOME/.local/share}
for controlfolder in /opt/system/Tools/PortMaster /opt/tools/PortMaster "$XDG_DATA_HOME/PortMaster" /roms/ports/PortMaster; do
  [ -f "$controlfolder/control.txt" ] && break
done
if [ -f "$controlfolder/control.txt" ]; then
  source "$controlfolder/control.txt"
  [ -f "${controlfolder}/mod_${CFW_NAME}.txt" ] && source "${controlfolder}/mod_${CFW_NAME}.txt"
  get_controls
fi

# A pasta fica ao lado deste arquivo; no muOS os atalhos e as pastas ficam em lugares diferentes.
for dir in "$(dirname "$(readlink -f "$0")")/gcgame" "/$directory/ports/gcgame" /mnt/mmc/ports/gcgame /mnt/sdcard/ports/gcgame; do
  [ -f "$dir/gcgame" ] && break
done
cd "$dir" || exit 1
[ -f log.txt ] && mv -f log.txt log_anterior.txt
exec > log.txt 2>&1
echo "Sistema: ${CFW_NAME:-?} ${CFW_VERSION}, aparelho: ${DEVICE_NAME:-?} (${DEVICE_CPU:-?}), $(uname -r)"
echo "Botoes: ${sdl_controllerconfig:-sem mapa do PortMaster}"

RK3326=/sys/class/devfreq/ff400000.gpu # o chip do R36S
case "$CFW_NAME" in *ArkOS*) arkos=1 ;; "") [ -d $RK3326 ] && arkos=1 ;; esac
# Os outros sistemas escolhem sozinhos como mostrar a imagem.
[ -n "$arkos" ] && [ -z "$WAYLAND_DISPLAY$DISPLAY" ] && export SDL_VIDEODRIVER=${SDL_VIDEODRIVER:-kmsdrm}
[ -n "$sdl_controllerconfig" ] && export SDL_GAMECONTROLLERCONFIG="$sdl_controllerconfig"

root() { if [ "$(id -u)" = 0 ]; then sh -c "$1" 2>/dev/null; else sudo -n sh -c "$1" 2>/dev/null; fi; }
back() { [ -z "$arkos" ] && type pm_finish >/dev/null 2>&1 && pm_finish; }
trap back EXIT
# Ao abrir um jogo, alguns sistemas deixam o limite da parte grafica em 200 MHz e nao devolvem: tudo roda pela metade.
# Volta ao maximo do aparelho; o limite baixo nao e restaurado ao sair.
top=$(tr ' ' '\n' < $RK3326/available_frequencies 2>/dev/null | grep -E '^[0-9]+$' | sort -n | tail -1)
[ -n "$top" ] && root "echo $top > $RK3326/max_freq"
[ -x ./gcgame ] || chmod +x ./gcgame 2>/dev/null || root "chmod +x '$PWD/gcgame'"
[ -z "$arkos" ] && type pm_platform_helper >/dev/null 2>&1 && pm_platform_helper "$PWD/gcgame"
./gcgame .
status=$?
[ "$status" -gt 128 ] && [ "$status" -ne 143 ] && echo "O jogo foi encerrado pelo sinal $((status - 128))."
exit $status

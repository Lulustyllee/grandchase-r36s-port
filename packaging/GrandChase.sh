#!/bin/bash
# GrandChase (port offline R36S). Dpad move, A ataca, B pula, Start = menu, Select+Start sai.
cd "$(dirname "$0")/gcgame" || exit 1
[ gcgame.new -nt gcgame ] && mv -f gcgame.new gcgame   # atualizacao enviada com o jogo aberto
chmod +x ./gcgame
./gcgame . > log.txt 2>&1

#!/bin/sh
# Gera GrandChase.exe (Windows x64) na raiz do projeto. Rodar no Git Bash; na primeira vez, baixa a SDL2 oficial para build/dl.
cd "$(dirname "$0")/.." || exit 1
S=build/dl/SDL2-2.30.9/x86_64-w64-mingw32
if [ ! -d "$S" ]; then
  mkdir -p build/dl && curl -fL -o build/dl/sdl2.tar.gz https://github.com/libsdl-org/SDL/releases/download/release-2.30.9/SDL2-devel-2.30.9-mingw.tar.gz || exit 1
  tar xzf build/dl/sdl2.tar.gz -C build/dl || exit 1
fi
command -v "${ZIG:-zig}" >/dev/null || { echo "Nao achei o zig. Instale (https://ziglang.org/download) ou indique em ZIG=/caminho/zig.exe"; exit 1; }
"${ZIG:-zig}" c++ -target x86_64-windows-gnu -O2 -std=c++17 -w -Iengine/win -Iengine -I$S/include -I$S/include/SDL2 engine/gcgame.cpp -o build/GrandChase_new.exe $S/lib/libSDL2.dll.a -lopengl32 -luser32 -lkernel32 -Wl,--subsystem,windows || exit 1
cp $S/bin/SDL2.dll .
# exe aberto nao pode ser sobrescrito, mas pode ser renomeado: o F5 abre a versao nova
rm -f GrandChase_old.exe 2>/dev/null; [ -f GrandChase.exe ] && mv -f GrandChase.exe GrandChase_old.exe
mv build/GrandChase_new.exe GrandChase.exe && rm -f GrandChase_old.exe 2>/dev/null; echo OK

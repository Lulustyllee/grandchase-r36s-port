#!/bin/sh
# Gera GrandChase.exe (Windows x64) na raiz do projeto. SDL2 oficial em build/dl.
cd "$(dirname "$0")/.." || exit 1
S=build/dl/SDL2-2.30.9/x86_64-w64-mingw32
"${ZIG:-zig}" c++ -target x86_64-windows-gnu -O2 -std=c++17 -w -Iengine/win -Iengine -I$S/include -I$S/include/SDL2 engine/gcgame.cpp -o build/GrandChase_new.exe $S/lib/libSDL2.dll.a -lopengl32 -luser32 -lkernel32 -Wl,--subsystem,windows || exit 1
cp $S/bin/SDL2.dll .
# exe aberto nao pode ser sobrescrito, mas pode ser renomeado: o F5 abre a versao nova
rm -f GrandChase_old.exe 2>/dev/null; [ -f GrandChase.exe ] && mv -f GrandChase.exe GrandChase_old.exe
mv build/GrandChase_new.exe GrandChase.exe && rm -f GrandChase_old.exe 2>/dev/null; echo OK

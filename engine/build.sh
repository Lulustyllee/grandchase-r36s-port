#!/bin/sh
# Rodar no WSL. Uso: sh engine/build.sh [host|aarch64]  -> compila gctest (teste) e gcgame (jogo)
set -e
cd "$(dirname "$0")/.."
mkdir -p build
for SRC in main:gctest gcgame:gcgame; do
  IN=engine/${SRC%%:*}.cpp; OUT=${SRC##*:}
  if [ "$1" = "aarch64" ]; then
    SYSROOT=build/sysroot; LIBDIR=$SYSROOT/usr/lib/aarch64-linux-gnu
    ZIG=${ZIG:-zig}
    "$ZIG" c++ -target aarch64-linux-gnu.2.31 -O2 -s -std=c++17 $IN -Iengine -o build/$OUT \
      -I$SYSROOT/usr/include -I$SYSROOT/usr/include/SDL2 \
      -I$SYSROOT/usr/include/aarch64-linux-gnu -I$SYSROOT/usr/include/aarch64-linux-gnu/SDL2 \
      -Wl,--allow-shlib-undefined $LIBDIR/libSDL2-2.0.so.0.10.0 $LIBDIR/libGLESv2.so.2.1.0
  else
    g++ -O2 -std=c++17 $IN -o build/${OUT}_host $(sdl2-config --cflags --libs) -lGLESv2
  fi
done

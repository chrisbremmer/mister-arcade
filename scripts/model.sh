#!/bin/sh
set -eu
target=$1
obj=build/model-$target
mkdir -p "$obj"
flags="-O3 -std=c++17"
src=sim/replay.cpp
case "$target" in
    rtl|play-rtl) top=vault_core; set -- rtl/vault_*.sv ;;
    fast|play)
        top=fast
        flags="$flags -DFAST"
        set -- rtl/vault_audio.sv rtl/vault_game.sv sim/fast.sv
        ;;
    *) exit 2 ;;
esac
case "$target" in
    play|play-rtl)
        command -v sdl2-config >/dev/null || { echo "Need SDL2 with sdl2-config" >&2; exit 1; }
        src=sim/player.cpp
        flags="$flags $(sdl2-config --cflags)"
        set -- "$@" -LDFLAGS "$(sdl2-config --libs)" ;;
esac
verilator --cc --exe --build -j 4 --top-module "$top" --prefix Vmachine \
    --Mdir "$obj" -CFLAGS "$flags" "$@" "$PWD/$src" > "$obj/build.log" 2>&1 ||
    { tail -40 "$obj/build.log" >&2; exit 1; }

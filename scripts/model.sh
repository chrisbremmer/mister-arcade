#!/bin/sh
set -eu
target=$1
obj=build/model-$target
mkdir -p "$obj"
flags="-O3 -std=c++17"
src=sim/replay.cpp
case "$target" in
    m3-*) flags="$flags -DARENA" ;;
esac
case "$target" in
    m3-rtl|m3-play-rtl|m2-rtl|m2-play-rtl|m2-recovery)
        top=vault_core
        flags="$flags -DCPU_GAME"
        set -- --timescale 1ns/1ps -DVAULT_M2 rtl/vault_audio.sv rtl/vault_raster.sv \
            rtl/vault_video.sv rtl/vault_core.sv rtl/vault_loader.sv rtl/vault_soc.sv build/pico/picorv32.v ;;
    m3-fast|m3-play|m2-fast|m2-play|m2-play-test)
        top=vault_voices
        flags="$flags -DFAST -DHOST_GAME"
        object=native_vault
        if [ "$target" = m2-play-test ]; then object=native_test; fi
        case "$target" in
            m3-*) set -- rtl/vault_audio.sv "$PWD/build/arena.o" "$PWD/build/arena_draw.o" ;;
            *) set -- rtl/vault_audio.sv "$PWD/build/$object.o" ;;
        esac ;;
    rtl|play-rtl)
        top=vault_core
        set -- rtl/vault_audio.sv rtl/vault_raster.sv rtl/vault_game.sv rtl/vault_video.sv rtl/vault_core.sv ;;
    fast|play)
        top=fast
        flags="$flags -DFAST"
        set -- rtl/vault_audio.sv rtl/vault_game.sv sim/fast.sv
        ;;
    *) exit 2 ;;
esac
case "$target" in
    m2-recovery) src=tests/recovery.cpp ;;
    m3-play|m3-play-rtl|play|play-rtl|m2-play|m2-play-rtl|m2-play-test)
        command -v sdl2-config >/dev/null || { echo "Need SDL2 with sdl2-config" >&2; exit 1; }
        src=sim/player.cpp
        flags="$flags $(sdl2-config --cflags)"
        set -- "$@" -LDFLAGS "$(sdl2-config --libs)" ;;
esac
verilator --cc --exe --build -j 4 --top-module "$top" --prefix Vmachine \
    --Mdir "$obj" -CFLAGS "$flags" "$@" "$PWD/$src" > "$obj/build.log" 2>&1 ||
    { tail -40 "$obj/build.log" >&2; exit 1; }

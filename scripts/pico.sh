#!/bin/sh
set -eu
export GIT_NO_REPLACE_OBJECTS=1
pin=ef203c2b0a3fb793280f5114941416c425c5b461
repo=https://github.com/YosysHQ/picorv32.git
dir=build/pico
if [ "$1" = fetch ] && [ ! -e "$dir" ]; then
    mkdir -p build
    tmp=$(mktemp -d build/pico.XXXXXXXX)
    git init -q "$tmp"
    git -C "$tmp" fetch --depth=1 "$repo" "$pin"
    git -C "$tmp" -c core.autocrlf=false checkout -q --detach "$pin"
    mv "$tmp" "$dir"
fi
test -d "$dir/.git" || { echo "Run make fetch-cpu first." >&2; exit 1; }
cd "$dir"
test "$(git rev-parse HEAD)" = "$pin"
shasum -a 256 -c - <<'EOF'
0836050971b3c6cdd28ac3b1e5719a67fb645161912bef1e472e63995ceb0622  picorv32.v
041ebc727233e5bf096dd41260cbb81014d3d29ca007a15f3b1807d4e9ff288e  COPYING
EOF

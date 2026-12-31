#!/bin/sh
set -eu
export GIT_NO_REPLACE_OBJECTS=1
pin=811fc6e597f3d1c7116d9205aef14ab466377f4a
repo=https://github.com/MiSTer-devel/Template_MiSTer.git
dir=build/upstream
if [ "$1" = fetch ] && [ ! -e "$dir" ]; then
    mkdir -p build
    tmp=$(mktemp -d build/fetch.XXXXXXXX)
    git init -q "$tmp"
    git -C "$tmp" fetch --depth=1 "$repo" "$pin"
    git -C "$tmp" -c core.autocrlf=false checkout -q --detach "$pin"
    mv "$tmp" "$dir"
fi
if [ ! -d "$dir/.git" ]; then
    echo 'Missing build/upstream checkout. Run make fetch.' >&2
    exit 1
fi
if [ "$(git -C "$dir" rev-parse HEAD)" != "$pin" ]; then
    echo "Expected upstream $pin" >&2
    exit 1
fi
git -C "$dir" diff --exit-code --quiet HEAD -- || {
    echo 'Upstream checkout modified. Preserve edits and move it aside before make fetch.' >&2
    exit 1
}
# Check the actual simulator inputs even when local Git flags suppress diffs.
for file in rtl/mycore.v rtl/cos.sv; do
    git -C "$dir" cat-file blob "$pin:$file" | cmp - "$dir/$file"
done
echo "Verified Template_MiSTer $pin"
if [ "$1" = vault ] || [ "$1" = cpu ] || [ "$1" = arena ]; then
    if [ "$1" != vault ]; then sh scripts/pico.sh verify; fi
    out=$(mktemp -d "build/$1-fit.XXXXXXXX")
    git -C "$dir" archive --format=tar "$pin" > "$out/upstream.tar"
    python3 tools/overlay.py "$out" "$1"
    exec sh scripts/fit.sh "$out"
fi
if [ "$1" = export ] || [ "$1" = fit ]; then
    out=$(mktemp -d build/fit.XXXXXXXX)
    git -C "$dir" archive --format=tar "$pin" > "$out/source.tar"
    if [ "$1" = fit ]; then
        exec sh scripts/fit.sh "$out"
    fi
    mkdir "$out/Template"
    tar -xf "$out/source.tar" -C "$out/Template"
    echo "Clean fit input only: $out/Template"
fi

#!/bin/sh
set -eu
out=$(mktemp -d build/replay.XXXXXXXX)
echo "Replay evidence: $out"
python3 tests/route.py "$1" > "$out/pad.txt"
cp build/room/*.hex "$out/"
cd "$out"
count=600
case "$1" in
    quick) count=8 ;;
    capture|replay) ;;
    *) exit 2 ;;
esac
../model-fast/Vmachine "$count" pad.txt > fast.txt
if [ "$1" = capture ]; then
    ../model-rtl/Vmachine "$count" pad.txt capture > rtl.txt
else
    ../model-rtl/Vmachine "$count" pad.txt > rtl.txt
fi
diff -u fast.txt rtl.txt
shasum -a 256 rtl.txt
if [ "$count" = 600 ]; then
    shasum -a 256 -c ../../tests/replay.sha256
fi
if [ "$1" = capture ]; then
    python3 ../../tools/capture.py
    # Private scratch in the unique directory created above.
    rm -- video.rgb sound.pcm
fi

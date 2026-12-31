#!/bin/sh
set -eu
case "$1" in
    quick) count=8 ;;
    replay|capture) count=600 ;;
    endurance) count=3600 ;;
    *) exit 2 ;;
esac
out=$(mktemp -d build/m2-replay.XXXXXXXX)
echo "M2 replay evidence: $out"
python3 tests/route.py "$1" > "$out/pad.txt"
cp build/room/*.hex build/firmware/ember-vault.evf "$out/"
cd "$out"
../model-fast/Vmachine "$count" pad.txt > m1.txt
mv events.txt m1-events.txt
../model-m2-fast/Vmachine "$count" pad.txt > native.txt
mv events.txt native-events.txt
# M1 has different audio scheduling. Everything else must match.
cut -d' ' -f1-8 m1.txt > m1-state.txt
cut -d' ' -f1-8 native.txt | cmp m1-state.txt -
if [ "$count" -ge 600 ]; then
    head -600 m1.txt > rtl.txt
    shasum -a 256 -c ../../tests/replay.sha256
    mv rtl.txt m1-prefix.txt
fi
if [ "$1" = capture ]; then
    ../model-m2-rtl/Vmachine "$count" pad.txt capture > rtl.txt
else
    ../model-m2-rtl/Vmachine "$count" pad.txt > rtl.txt
fi
cmp native.txt rtl.txt
cmp native-events.txt events.txt
paste m1-events.txt events.txt | awk '
    NF != 6 || $1 != $4 || $2 != $5 { exit 1 }
    { delta = $6 - $3; if (delta < 57 || delta > 58) exit 1; seen[delta]++ }
    END { print "Triggers delayed 57 / 58 samples:", seen[57]+0, seen[58]+0 }
'
shasum -a 256 rtl.txt
if [ "$count" -ge 600 ]; then
    head -600 rtl.txt > m2-prefix.txt
    shasum -a 256 -c ../../tests/m2.sha256
fi
if [ "$1" = capture ]; then
    python3 ../../tools/capture.py
    rm -- video.rgb sound.pcm
fi

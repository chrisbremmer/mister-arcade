#!/bin/sh
set -eu
mode=$1
out=$(mktemp -d build/trial.XXXXXXXX)
echo "Arena evidence: $out"
for build in 0 1; do
    dir=$out/$build
    mkdir "$dir"
    awk '{for(i=1;i<=NF;i++) {
        split($i,v,"x")
        for(j=0;j<v[1];j++) print v[2]
    }}' "tests/trial-$build.pad" > "$dir/pad.txt"
    build/arena-frames "$dir/pad.txt" "$build"
    if [ "$mode" = host ]; then continue; fi
    cp build/arena/*.hex "$dir/"
    cp build/firmware/trial.evf "$dir/ember-vault.evf"
    (
        cd "$dir"
        count=$(wc -l < pad.txt)
        if [ "$mode" = quick ]; then count=420; fi
        ../../model-m3-fast/Vmachine "$count" pad.txt > native.txt
        mv events.txt native-events.txt
        if [ "$mode" = capture ]; then
            ../../model-m3-rtl/Vmachine "$count" pad.txt capture > rtl.txt
        else
            ../../model-m3-rtl/Vmachine "$count" pad.txt > rtl.txt
        fi
        cmp native.txt rtl.txt
        cmp native-events.txt events.txt
        shasum -a 256 rtl.txt
        if [ "$mode" = capture ]; then
            python3 ../../../tools/capture.py "$count"
        fi
    )
done
if [ "$mode" = replay ] || [ "$mode" = capture ]; then
    (cd "$out" && shasum -a 256 -c ../../tests/m3.sha256)
fi

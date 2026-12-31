#!/bin/sh
set -eu
# Fresh objects every time. Keep logs and a compact timing trace for comparison.
run=$(mktemp -d build/sim.XXXXXXXX)
echo "Simulation output: $run"
verilator --cc --exe --build -j 3 --top-module mycore --language 1800-2017 \
    --Mdir "$run/obj" sim/upstream.vlt build/upstream/rtl/mycore.v \
    build/upstream/rtl/cos.sv sim/lfsr_stub.sv "$PWD/sim/timing.cpp" \
    > "$run/build.log" 2>&1 || { cat "$run/build.log" >&2; exit 1; }
"$run/obj/Vmycore" > "$run/timing.txt"
cat "$run/timing.txt"
diff -u tests/expected.txt "$run/timing.txt"

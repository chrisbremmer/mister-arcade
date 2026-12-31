#!/bin/sh
# Called by make fpga on a new, verified source export. No installation here.
set -eu
out=$1
volume=mister-m0-quartus-1702-aceb060
image=ubuntu@sha256:152dc042452c496007f07ca9127571cb9c29697f42acbfad72324b2bb2e43c98
echo "Local fit evidence: $out"
docker --context desktop-linux volume inspect "$volume" >/dev/null
docker --context desktop-linux run --rm -i --pull=never --platform linux/amd64 \
    --network=none --read-only --cap-drop=ALL --security-opt=no-new-privileges \
    --user=65534:65534 --cpus=4 --memory=6g --memory-swap=6g --pids-limit=256 \
    --ulimit core=0:0 --tmpfs /tmp:rw,nosuid,nodev,size=1536m,mode=1777 \
    --mount "type=volume,src=$volume,dst=/tools,readonly" \
    -e HOME=/tmp/home -w /tmp "$image" /bin/bash -euc '
    # Keep the report archive on stdout and diagnostic text on stderr.
    exec 3>&1 1>&2
    umask 077
    mkdir "$HOME" project
    cd project
    tar -xf -
    root=/tools/m0/intelFPGA_lite/17.0/quartus
    export PATH="$root/bin:$PATH"
    export LD_LIBRARY_PATH=/tools/m0/deps/usr/lib/x86_64-linux-gnu
    export LC_CTYPE=C.UTF-8
    cat "$root/version.txt"
    grep -Fxq "Version=17.0.2.602" "$root/version.txt" || {
        echo "Expected Quartus 17.0.2.602. Refusing to compile."
        exit 1
    }
    version=$(quartus_sh --version)
    echo "$version"
    echo "$version" | grep -Eq "Version 17[.]0[.]2 Build 602 .*Lite Edition" || {
        echo "Unexpected compiler version or edition. Refusing to compile."
        exit 1
    }
    # The translated parallel map workers can stall on their FIFOs. Change
    # only worker count in this temporary copy and retain the exact input.
    grep -q "^set_global_assignment -name NUM_PARALLEL_PROCESSORS ALL" Template.qsf
    sed -i "s/^set_global_assignment -name NUM_PARALLEL_PROCESSORS ALL/set_global_assignment -name NUM_PARALLEL_PROCESSORS 1/" Template.qsf
    cp Template.qsf fit-input.qsf
    grep NUM_PARALLEL_PROCESSORS fit-input.qsf
    start=$(date +%s)
    status=0
    # Keep C and C++ allocations paired ahead of the legacy TBB proxy.
    timeout -k 30s 3600s env LD_PRELOAD="$root/linux64/libstdc++.so.6:/lib/x86_64-linux-gnu/libc.so.6" \
        quartus_sh --flow compile Template || status=$?
    echo "Elapsed seconds: $(($(date +%s)-start))"
    echo "Cgroup memory peak (bytes): $(cat /sys/fs/cgroup/memory.peak)"
    echo "Compile exit: $status"
    shopt -s nullglob
    files=(fit-input.qsf output_files/*.rpt output_files/*.summary
           output_files/*.smsg output_files/*.rbf)
    if [ -f build_id.v ]; then files+=(build_id.v); fi
    archive_status=0
    tar -cf - "${files[@]}" >&3 || archive_status=$?
    if [ "$status" -ne 0 ]; then exit "$status"; fi
    if [ "$archive_status" -ne 0 ]; then exit "$archive_status"; fi
    test -s output_files/Template.rbf
    ' < "$out/source.tar" > "$out/reports.tar" 2> "$out/compile.log" || {
        status=$?
        tail -40 "$out/compile.log" >&2
        exit "$status"
    }
tar -xf "$out/reports.tar" -C "$out"
tail -6 "$out/compile.log"
shasum -a 256 "$out/source.tar" "$out/output_files/Template.rbf"
echo 'Compilation finished. Inspect timing, constraints and warnings before acceptance.'

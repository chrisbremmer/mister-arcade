#!/bin/sh
set -eu
llvm=${LLVM_BIN:-/opt/homebrew/opt/llvm/bin}
ld=${LD_LLD:-ld.lld}
# Avoid host startup files, library discovery and ambient linker defaults.
out=build/firmware
mkdir -p "$out"
name=$1
shift
"$llvm/clang" --target=riscv32-unknown-elf -march=rv32im -mabi=ilp32 \
    -std=c17 -O2 -ffreestanding -fno-builtin -fno-stack-protector -mno-relax \
    -msmall-data-limit=0 -ffunction-sections -fdata-sections -Wall -Wextra -Werror \
    -Ifirmware -Ibuild/room -nostdlib -fuse-ld=lld --ld-path="$(command -v "$ld")" \
    -Wl,--no-relax,--gc-sections,--build-id=none,-T,firmware/link.ld,-Map,"$out/$name.map" \
    firmware/start.S "$@" -o "$out/$name.elf"
"$llvm/llvm-size" "$out/$name.elf"
"$llvm/llvm-objcopy" -O binary "$out/$name.elf" "$out/$name.bin"
python3 tools/evf.py "$out/$name.bin" "$out/$name.evf"
shasum -a 256 "$out/$name.evf"

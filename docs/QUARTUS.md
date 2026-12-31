# M0 local Quartus builder

This is the Linux compatibility experiment for the [M0 gates](M0.md).
The builder runs under Docker Desktop on Apple Silicon. Use a local
`desktop-linux` context. Do not expose an old Quartus installation to the
network. Keep installers, tool files, bitstreams and reports private.

## Inputs

Use the [Altera Linux 17.0 downloads](https://www.altera.com/downloads/fpga-development-tools/quartus-prime-lite-edition-design-software-version-17-0-linux).
The tested route starts with **Multiple Download** and applies **Software
and IP Updates 2** to that installation. Check the vendor SHA-1 and the
following observed SHA-256 values before use.

| File | SHA-256 |
| --- | --- |
| `Quartus-lite-17.0.0.595-linux.tar` | `462348df1a62398f3e124c3ac405910b822525718509d461035de7b09d18bc7e` |
| `QuartusSetup-17.0.2.602-linux.run` | `2c24d26c296e7ccbfe198889ce515a4d8405528c9e9ebd908ce6d0bf1c0be7c9` |

Use the pinned AMD64 Ubuntu 18.04 image from `scripts/amd64-probe.sh`.
Rosetta returned `bss_size overflow` on the two installer executables.
For those installers only, run the unmodified binaries with the ARM64
Linux static x86-64 emulator in [Debian's QEMU package](https://packages.debian.org/bookworm/arm64/qemu-user-static/download).
The reference package is `qemu-user-static_7.2+dfsg-7+deb12u18+b3_arm64.deb`,
SHA-256 `e420c417c12b42ca774795b62888d5388da0e08c1ef263dea1490e5ce4e32a0b`.
Extract only `usr/bin/qemu-x86_64-static`. No binfmt registration is needed.

The base image lacks two libraries used by the Quartus executables.
Use `libglib2.0-0_2.56.4-0ubuntu0.18.04.9_amd64.deb` from Ubuntu's
[archive](https://archive.ubuntu.com/ubuntu/pool/main/g/glib2.0/),
SHA-256 `0f629a40a5ea5e73195365c9a00adb5f7bd8761681bfa6c94adf6f20d1485b4e`.
The reference check used the image's Ubuntu archive keyring to verify the
Bionic updates InRelease signature, the main AMD64 Packages.xz checksum,
then the package digest. Extract with `dpkg-deb -x` into the volume.

## One-time preparation

Obtain the inputs separately and review license terms before proceeding.
No Make target installs the tools or accepts an agreement. Use the same
isolation flags as in `scripts/fit.sh` during preparation, except mount
the named volume `mister-m0-quartus-1702-aceb060` writable at `/tmp`
instead of using a temporary filesystem there. Start in `/tmp`, set
`HOME=/tmp/m0/home`, and use a private umask. Keep the Docker root
read-only and the container offline. Stream the files via stdin into
the volume. The layout inside `/tmp/m0` is

- `home/` for the non-root installer account
- `qemu-x86_64` for the executable emulator
- `deps/usr/lib/x86_64-linux-gnu/` for the extracted GLib libraries
- `source/components/` for the base archive's QuartusLiteSetup executable
  and `cyclonev-17.0.0.595.qdz` only
- `source/QuartusSetup-17.0.2.602-linux.run` for the separate update

In an interactive terminal, run the base installer first. Select Quartus
Lite with its mandatory bundled Nios II EDS and Cyclone V only. Review
the prompts directly. Stop on any unapproved terms. Apply Update 2 to
the same directory once the base installation has finished.

```sh
cd /tmp/m0/source
../qemu-x86_64 ./components/QuartusLiteSetup-17.0.0.595-linux.run \
  --mode text --installdir /tmp/m0/intelFPGA_lite/17.0 \
  --disable-components quartus_help,arria_lite,cyclone,cyclone10lp,max,max10,quartus_update,modelsim_ase,modelsim_ae
../qemu-x86_64 ./QuartusSetup-17.0.2.602-linux.run \
  --mode text --installdir /tmp/m0/intelFPGA_lite/17.0
```

With this version of the updater, choose the installation to update and
enter `/tmp/m0/intelFPGA_lite/17.0` again when prompted. We kept patch
rollback enabled. Both installers reported completion in their UI and
their saved installation logs under `17.0/logs/`, then QEMU stayed idle
and needed a container stop. The base log noted a missing `lsb_release`
utility during OS identification. Verify the completion markers and the
actual compiler version before using the toolchain.

### Compiler compatibility

The unmodified image failed early in `quartus_map` with exit 134 and
`realloc(): invalid old size`. Quartus reported error 293007, but
the cgroup reported no out-of-memory events. Loading Quartus's bundled
TBB proxy first reproduced the abort. Loading only libc first got past
startup but a single-worker run then crashed in TBB's C++ delete path.
The working analysis and synthesis command uses `LD_PRELOAD` to load the
compiler's own `linux64/libstdc++.so.6` followed by the image's
`/lib/x86_64-linux-gnu/libc.so.6`. This changes allocator lookup order
only for the compile process and children inside the container. The
compiler, RTL and host remain unchanged. The launcher uses C.UTF-8.

The stock `NUM_PARALLEL_PROCESSORS ALL` setting saw ten logical CPUs
despite the four-CPU execution quota. In two attempts, analysis workers
exited and the remaining processes waited on named pipes with no progress.
The local baseline therefore sets `NUM_PARALLEL_PROCESSORS 1` in the
disposable `Template.qsf` only. Check `fit-input.qsf` against the
original in `source.tar`. This is a single-worker fit of the stock RTL,
with the original seed and timing constraints. Results with the upstream
parallel setting remain unverified.

## Two clean builds

After `make fetch` and `make test`, run `make fpga` twice, sequentially.
The target checks the pinned Git revision and exports a fresh source
archive each time. It mounts the prepared volume read-only at `/tools`
and uses a separate in-memory working directory and home per invocation.
Each run is limited to four CPU equivalents, 6 GiB RAM, 256 processes
and one hour of compilation. The wrapper checks the installed version
and the shell's own version before running `quartus_sh --flow compile Template`.

Compare the two printed `build/fit.*/` directories. Inspect `compile.log`,
source and RBF digests, the generated build date, compiler diagnostics,
fitter reports and TimeQuest results. The container peak includes cache
and temporary files. A successful compiler exit alone does not close the
timing, CDC or physical hardware gates.

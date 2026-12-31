# The Ember Vault · M1 local results

## Reproducing the demo

Use [the Mac launcher and controls](../README.md#play-on-a-mac). The demo
is one training room. The temporary hardware controller owns movement,
attacks and crystal timers. The health display is illustrative. RISC-V,
firmware, enemies and persistence are later work.

| Reviewed checkpoint | Scope |
| --- | --- |
| [dce34bb](https://github.com/chrisbremmer/mister-arcade/commit/dce34bb97ec196752d6658dd02da8c4e3dbc9bab) | Raster, sprites, tilemap and audio units |
| [b90642a](https://github.com/chrisbremmer/mister-arcade/commit/b90642ab6edb390c0d91305e8f24f389a8c0bcdd) | Original art, demo controller and MiSTer integration |
| [715771c](https://github.com/chrisbremmer/mister-arcade/commit/715771ce7f823cfa8e2e517de50d726867628682) | Final hardware inputs, PLL and synchronized diagnostic indicator |
| [58174cf](https://github.com/chrisbremmer/mister-arcade/commit/58174cf0216e3582cfc5b0f0e64c121fe817772d) | Player, trace comparison, capture tools and controls |

## Native checks

The test machine used Apple Silicon, Apple Clang 21, Verilator 5.054,
GNU Make 3.81, Python 3.9.6, SDL2 2.32.74 and FFmpeg 9.0.2.
The simulator and independent QA used separate exports of the final
player tree. Repeat the [M1 commands](M1.md#play-and-verify) in a clean
checkout with the pinned upstream dependency.

| Check | Observed result |
| --- | --- |
| `make test` | M0 host and 12 timing frames passed. M1 checked 1×, doubled and 1× again, continuous sync and reset, all six effects separately and together. |
| `make stress` | Six complete graphics comparisons matched the reference. In each mode, expected overflow pulses were 0, 16 and 4. No unintended late lines. |
| `make game` | Directed controls and 25,000 seeded randomized updates passed. Peaks of 99 clocks to finish all writes and 13 visible sprites per row. |
| `make quick` | Reset mid-dash, then strike. Both backends produced 6,408 identical stereo sample pairs and matching state and frame traces. |
| `make replay` and `make capture` | 600 frames with normal and doubled output, 480,504 stereo sample pairs, all six effects, all three crystals broken and regrown. Zero unexpected overflow or missed scanlines. |
| `VAULT_SMOKE=1 ./Play.command` | Real Mac window with a scripted 150-frame input sequence and SDL audio. Observed 59.91 fps with a virtual gamepad dash. |
| `make play-rtl` | Independent headless SDL test with the same scripted input averaged 10.19 fps. Full clock simulation runs slower than game time on this Mac. |

Each full replay checks all 46,080,000 logical RGB pixels, repeated lines,
audio triggers and per-frame sample counts. Two runs took 58.95 and 59.06
seconds inside the RTL loop. The accelerated player uses the same RTL
controller and sound calculations but composes its image in C++. It does
not measure FPGA performance. Independent QA compared PNG pixels and WAV
samples back to their trace entries. The stereo capture range was −12,582
through +13,091. The MP4 is a compressed viewing copy.

| Artifact | SHA-256 |
| --- | --- |
| Eight-frame reset trace | `3187998dbaac2c7334da209a2d831b4d45bd519d4753d52d4b5e06db26e922f4` |
| 600-frame trace in both backends | `88ba0edd31f684075a5b9d0c0abe91b38bd5396baeff007ae474ee0dd5bd00b2` |
| Raw 320×240 RGB before packaging | `c12b472862078b437d7ba09d134849f6868dffb54edbc546cab2cd6eef633a0d` |
| Raw 48 kHz signed stereo PCM, little-endian | `ec5d78a1bd5275885a044bef8c88dc11e2f8235f2e5899c5a9526c7ad710d0a6` |

Independent tests detected altered source, overflow reporting, diagonal
speed, audio cadence, RGB, palette and input faults. Reverting the reset
phase fix in scratch reproduced a one-sample mismatch. All four simulator
binaries rejected missing, short, oversized and out-of-range collision maps.

## Local synthesis

We used `make fpga-m1` from the reviewed hardware sources at
`715771c`. The later player changes leave the synthesized files alone.
The [M0 builder](QUARTUS.md) ran Quartus Prime Lite 17.0.2 Build 602,
Cyclone V `5CSEBA6U23I7`, seed 1 and a single worker. Each run gets
an offline unprivileged AMD64 container, read-only tools, a fresh home
and scratch project, four CPU equivalents, 6 GiB and 256 processes.

Two early checks were useful. Quartus flagged mismatched signed audio
ports during elaboration (10897), then rejected direct input clock routing
to the VGA and HDMI clock switches (15836). A preliminary run with the
new PLL passed synthesis and was stopped before fitting to include the
reviewed diagnostic synchronizer. It is excluded from the measurements.

### Reproducibility

Both clean builds completed with zero errors and 64 warnings each.
The source archive, effective QSF, build date `261231`, timing summary,
suppressed messages and 2,538,332-byte RBF matched byte for byte.
Resource counts matched. Differences in run metadata, compiler signature,
durations and memory use are expected. This establishes same-day
repeatability in the tested environment. For repeat runs, use the
[M0 comparison](M0-RESULTS.md#two-clean-builds) with the two
`build/vault-fit.*` directories. Compare against the M1 digests below.

| Run | Wall time | Cgroup peak (bytes) | Fitter peak virtual memory (MB) |
| --- | ---: | ---: | ---: |
| A | 10m 55s | 2,912,403,456 | 3,516 |
| B | 10m 21s | 2,808,287,232 | 3,520 |

| File | SHA-256 |
| --- | --- |
| `source.tar` | `2e4db0eb5547fdc5aa1620cc522db4eada55f9d564915b6420a0810fc232d2a7` |
| `fit-input.qsf` | `480b99cf239b4333f6c5c3d5873531d899e8d0acf565be24c17d8fcfc21f9ddb` |
| `output_files/Template.rbf` | `f0c83f65f8aac5c15467ec23b72c3845b9f0c10abce53a6f1efd5359cd5e3b0d` |
| `output_files/Template.sta.summary` | `27e9152b77894d7e323214b1870518b7eb294a15d7b31b05d000a35305660ca9` |

### Resource comparison

| Resource | M0 template | M1 with shell | Device | M1 budget |
| --- | ---: | ---: | ---: | ---: |
| ALMs | 7,213 | 7,975 (19%) | 41,910 | 35% |
| Registers | 11,690 | 12,934 | — | — |
| Block memory bits | 384,505 | 618,837 (11%) | 5,662,720 | 30% |
| RAM blocks | 58 | 87 (16%) | 553 | — |
| DSP blocks | 33 | 36 (32%) | 112 | 40% |
| PLLs | 3 | 3 (50%) | 6 | 50% |
| Pins | 145 | 145 | 314 | — |

The fitter assigns 32 RAM blocks and three DSPs to `vault_core`. The
row buffers share one RAM block. Tile and sprite ROMs use 8 and 16
respectively. The renderer addresses 256 sprite images, but the fitted
controller only selects part of this range. Quartus reduced sprite storage
to 131,072 bits. The renderer's palette write port is exercised in tests
and tied inactive in this room. A future CPU writer or more art can change
these numbers. No gameplay traffic goes to external DDR or SDRAM.
The shell still uses its [existing scaler and audio arbitration](M0-RESULTS.md#report-findings).

### Timing and warnings

| Analyzed check | Worst slack (ns) | Limiting clock |
| --- | ---: | --- |
| Setup | +1.244 | HDMI |
| Hold | +0.248 | Audio |
| Recovery | +4.177 | HDMI |
| Removal | +0.928 | HDMI |
| Minimum pulse width | +1.122 | HDMI PLL VCO |

All 33 entries in `Template.sta.summary` have zero total negative slack.
The 50 MHz core has +7.620 ns setup and +0.252 ns hold slack. Fitted
audio and HDMI clocks are nominally 24.576 MHz and 148.5 MHz. TimeQuest
covers only the slow 1.1 V, 100 °C model. Multicorner analysis is off.
The same 4 inputs and 50 outputs as M0 lack full timing coverage. For
both setup and hold the report lists 14 input paths and 82 output paths,
down from 98 output paths. No unconstrained clocks were reported.

- `Template.fit.rpt` records a 300 MHz VCO and a single 50 MHz core output.
  Warning 177007 says the fitter chose compensation automatically. The
  source requests direct operation but the report lists Normal with global
  feedback. The reported minimum reference lock frequency is 50 MHz.
  Verify startup, lock, relock and clock switching on the board.
- The fixed 4:3 aspect ratio leaves no matches for the shell's `arc*`,
  `arx*` and `ary*` filters. TimeQuest ignores the empty exception at
  `sys/sys_top.sdc:61` (332174 and 332049). No timing exceptions were added.
- Synthesis reports undriven write controls for read-only tile, map and
  sprite memories (10030), optimization of unused memory and disconnected
  observation ports. The shell retains ignored fast I/O and PLL counter
  assignments, 129 pins missing slew rate specifications and the
  [M0 scaler mode width critical warning](M0-RESULTS.md#report-findings).
  Suppressed messages include the shell audio PLL reset and lock warnings
  and undefined scaler dual-clock RAM collision behavior.
- Event toggles use two receiving registers and remain stable for at
  least one frame. Reset asserts asynchronously at the synchronizers
  and releases locally. The sticky deadline indicator also crosses via
  two registers. Quartus retained both indicator stages and all 12 audio
  synchronizer registers. Exclusive clock groups cut the core-to-audio
  and core-to-reference transfers. M1 also shows HPS-to-core recovery
  and removal false paths in the reset network. Check the reset crossing
  during bring-up. Multicycle exceptions further limit coverage.
  Of 332 reported synchronizer chains, 99.1% lacked
  a computed mean time between failures. Simulation cannot sign off CDC.

## Hardware boundary

The full RTL replay starts at the digital controller, core clock and audio
clock inputs of `vault_core`. It excludes HPS transport, actual PLL lock,
shell scaling and physical outputs. Standalone Verilator lint of the entire
wrapper encountered upstream procedural wire assignments in `hps_io.sv`.
The FPGA build uses the pinned shell through Quartus.

The owner playtest remains open for movement feel, readability, impact,
dash timing and willingness to replay. After the board arrives, verify the
PCB and FPGA marking, then obtain deployment approval. Check the M0 baseline
first, then M1 boot and reload, OSD, real gamepad mapping, HDMI and analog
modes, audio, reset and a 30-minute soak with the overflow counter and
deadline indicator. Check external SDRAM separately. No hardware was loaded.

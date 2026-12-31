# Trial of the Three Seals • Local evidence

The gameplay image is from `149f9b0` on `m3/combat-arena`. The M3 ROM
and fit path are from `3c5ac37`. Later bridge and replay assertions do
not change either input. The M2 base was `f0c4490`. See the [M3 gates](M3.md)
for the design and the [player instructions](../README.md) for controls.
Hardware compatibility and human acceptance remain open.

## Reproduce

Use the prepared M2 environment. Tools used here include Apple Clang
21.0.0, LLVM and LLD 23.1.7, Verilator 5.054, SDL 2.32.74 and Python
3.9.6. The optional video encoder needs FFmpeg with libx264 and AAC.

```sh
make test
make arena-bridge
make arena-quick
make arena-capture
make capture
VAULT_SMOKE=1 ./Play.command
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy VAULT_SMOKE=1 make play-rtl
```

`make arena-replay` performs the full comparison without saving media.
The two hashes in `tests/m3.sha256` identify the complete traces. A
mismatch merits investigation before updating a reference. M2's
600-frame reference still matches, including the original audio sample
timing difference from M1.

The actual Mac launcher passed 150 automated updates at 59.91 fps with
the SDL audio device and a virtual gamepad. The same smoke sequence in
the slower CPU-driven debugger ran at 5.98 fps with dummy SDL drivers.
These runs checked movement, attack, dash, pause and reset. They do not
measure controller-to-screen latency.

## Gameplay and processor

| Measure | Ashstep | Bellbreaker |
| --- | ---: | ---: |
| Complete recording, updates | 2,396 | 2,440 |
| Stereo sample pairs | 1,918,812 | 1,954,049 |
| Successful attempt, unpaused updates | 2,071 | 2,114 |
| Successful attempt, seconds at nominal rate | 34.55 | 35.27 |
| Enemies defeated | 15 | 15 |
| Hearts remaining | 3 | 3 |
| Perfect dodges | 6 | 2 |
| Seals preserved | 1 | 0 |
| Score | 7,409 | 6,895 |
| Active sprite slots, peak during clear route gameplay | 30 | 29 |
| Peak including menus | 58 | 63 |
| Full replay peak submission, clocks | 17,630 | 17,627 |

Each recording includes an idle defeat, one-button retry, pause, every
attack for that build, seal use and a hitless victory. Retry enters play
on the next sampled press. Both recordings compare native C against
RV32IM with the actual raster, sprite, audio and firmware loader RTL.
Both matched on all descriptor and debug hashes, RGB and stereo hashes
and event timing. The simulator compared every active pixel against an
independent renderer. Across 4,836 updates no submissions were missed,
no scanline was late and no sprite overflow was reported. Clock-level
replay took 401.05 and 418.27 seconds respectively. Both 960×720 MP4s
had the expected frame counts and 48 kHz stereo audio. WAV samples
matched the raw PCM without clipping.

The host suite includes 100,000 seeded updates, timing boundaries,
pillar navigation, pause behavior, charged attacks through hitstop,
session scores and two additional controller paths. The latter reach
four active enemies for 555 updates per build, peaking at 34 and 32
active descriptors and 12 per line. A north-wall slash during pause
uses 14 per line. A constructed pileup hits exactly 16. The Bellbreaker
menu leaves only one free descriptor. Recheck both budgets on UI edits.

Independent QA additionally ran 500,000 mixed updates with address and
undefined behavior sanitizers. A separate CPU-only simulation checked
10,392 submissions across controller routes, injected states and timing
offsets. It compared game state, descriptor writes, debug values and
sound commands and skipped idle display time. Four-enemy controller routes
peaked at 14,070 clocks. Injected crowd cases reached 17,942 clocks.
The highest sampled cost was a return to build select
at 19,238 clocks, 384.76 microseconds at 50 MHz or 32.06% of the hard
limit. These additional experiments used local harnesses. They provide
sampled evidence, not an exhaustive worst-case bound.

The final EVF SHA-256 is
`f579e774b4d1ff491c65dae4768aa8be37dc107ed608beafe7212fd0884a17e2`.
Text and constants occupy 16,200 of 49,152 bytes. Data RAM contained
476 bytes of BSS and no initialized data. The observed stack high-water
mark was 640 bytes, leaving 15,268 of 16,384 bytes free.

The HPS bus test sends file-transfer transactions through the pinned
MiSTer bridge. It loads training, alternate training and the trial,
checks knight images during selection and startup, dashes, resets,
changes builds again and returns to training without an FPGA rebuild.
It also rejects a truncated training image and recovers. No physical
HPS or MiSTer Linux process was involved.

## Fitting

Run `make fpga-m3` twice with the [prepared builder](QUARTUS.md).
Both use Quartus Prime Lite 17.0.2 Build 602 targeting Cyclone V
`5CSEBA6U23I7` in separate, unprivileged, network-disabled AMD64
containers limited to four CPUs and 6 GiB with one compiler worker.
Only the sprite and palette initialization files differ from M2 in the
85-member source archive. The processor, clocks, memory arbitration,
reset and crossing logic and constraints are unchanged. Game data uses
no external RAM. The shell retains its DDR paths.

| Measure including MiSTer shell | M3 |
| --- | ---: |
| ALMs | 9,188 / 41,910 |
| Registers | 14,088 |
| Memory bits | 1,276,517 / 5,662,720 |
| M10Ks | 170 / 553 |
| DSP blocks | 36 / 112 |
| PLLs | 3 / 6 |
| Setup / hold slack, worst analyzed | +1.302 / +0.242 ns |
| Setup / hold slack, 50 MHz game clock | +9.327 / +0.251 ns |
| Recovery / removal / minimum pulse | +4.125 / +0.908 / +1.122 ns |

The two clean compiles took 842 and 849 seconds with respective cgroup
peaks of 3,713,945,600 and 2,822,672,384 bytes. Both reported zero errors.
The source archives, effective QSF, timing summaries and 2,816,592-byte
RBFs matched byte for byte. The shell used the same build date code
`261231` in both runs. This establishes repeatability on this builder
with the same date code. Reports contain run-specific metadata.

| Local artifact | SHA-256 |
| --- | --- |
| `source.tar` | `cb3070134ae5f571dfb6761ad9227797aefad93f49f6ac718cac039781b776a0` |
| `output_files/Template.rbf` | `64a5365ba9e9c6606148eda514a6335bc157ebb284ffccf01428bfdb67e7a412` |
| `output_files/Template.sta.summary` | `0c54264af447cf70fd72683eb0d9ec67ed82981ebdbe6fc438b1e62b79d93c18` |

The timing summary matches M2 with zero total negative slack. The
24.576 MHz audio and 148.5 MHz HDMI clocks are unchanged. All 125
compiler warnings have counterparts in M2. The [M2 timing and CDC
limitations](M2-RESULTS.md#warnings-and-limitations) still apply.
TimeQuest analyzed only the slow 1.1 V, 100 °C corner with zero
unconstrained clocks, four incompletely constrained inputs and 50
outputs. The inherited scaler mode width critical warning in the
connectivity report, synchronizer coverage and reset exceptions still
need attention. A successful fit cannot establish board behavior.

## Playtest before moving on

These optimized traces clear faster than the proposed 90–150 second
uncoached target. Standing idle costs all three hearts in about four
seconds. Test whether the opening warning is understandable, whether
releasing the hammer feels natural and whether the seal tradeoff is
clear. Compare both builds, note voluntary retries and record actual
times. Avoid drawing balance conclusions from a route that can look
ahead. The board identification, deployment decision and physical
checks in [M3](M3.md) are pending.

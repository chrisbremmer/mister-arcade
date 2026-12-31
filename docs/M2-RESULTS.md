# The Ember Vault · M2 local results

M2 moves the M1 room into freestanding C. The same simulated FPGA
successfully ran the regular game, a second build with different movement
and crystal timers, then the regular game again. Each transfer replaces
a program in block memory. The FPGA build contains neither EVF.

## Reviewed sources

| Checkpoint | Scope |
| --- | --- |
| [240471b](https://github.com/chrisbremmer/mister-arcade/commit/240471bce96df4ed60af16b2ce9065189391113b) | Pinned PicoRV32, startup, linker, ABI and diagnostic |
| [e7dc764](https://github.com/chrisbremmer/mister-arcade/commit/e7dc76419c3f722d79015638a0d3a2ac353a8589) | Final hardware inputs, loader, C gameplay and Quartus integration |
| [e63ec10](https://github.com/chrisbremmer/mister-arcade/commit/e63ec104306e0ecb2969e26621abf6def6e159dd) | Player, controller replays, CPU and fault tests |
| [911652f](https://github.com/chrisbremmer/mister-arcade/commit/911652fae722fafc693a4976c3b4b9a103757ff6) | Synthetic HPS bus and OSD reset regression |

Use the [M2 setup and commands](M2.md) on the [M1 host environment](M1-RESULTS.md#native-checks)
with LLVM/Clang, LLD and llvm-objcopy 23.1.7 for the RISC-V target.
Two clean exports with separate output directories and the same verified
tool and dependency pins produced byte-identical images. Both gameplay
ELFs have 5,340 bytes of code and constants, zero bytes of initialized
writable data and 56 bytes of BSS. The 16 KiB data RAM also holds the
stack, including the frame under construction.

| Local image | Bytes including header | SHA-256 |
| --- | ---: | --- |
| `ember-vault.evf` | 5,372 | `1e439dec4f992f2d2ebeada3ca0d6437e14deb2d453092ed0c82f256e4540d40` |
| `vault-test.evf` | 5,372 | `20c8fe89bf6979d299d4d7eec5a81d281f3cf6dbeb4ba92bc9a7f6af1dc42afd` |
| `check.evf` | 532 | `2318eeec20c82e422eea208ae76bea1aca669c71c09548a780421ae2ea7946b4` |
| `fault.evf` | 484 | `5da2d3a6e541a6242d35953adc7b5aa6e2eae56235d35f86b1dea89fe0bdc5ad` |

A separate shallow clone of the public branch at `911652f` reused the
local Verilator installation and ran `make fetch` and `make fetch-cpu`
against GitHub. It passed `make test` (32.96 seconds), `make quick`
(11.09 seconds), both native SDL smoke tests with dummy drivers, and
`make replay` (94.56 seconds inside the processor loop). All four EVFs
matched the original checkout and the clone stayed clean.

## Checks and observed results

| Command | Result |
| --- | --- |
| `make -j2 test` | M0 timing, M1 controller, graphics and sound, plus the M2 tests below passed. |
| `make game-host` | 100,648 updates against M1 including 100,000 seeded updates. All 64 descriptors, observable state and events matched, including animation counter wrap. |
| `make soc` | Executed RV32IM startup and C arithmetic. Checked byte and halfword accesses, image bounds, alignment, traps, illegal writes, boot timeout, stale, partial and duplicate submissions and live swaps. Peak submission 7,109 clocks. |
| `make recovery` | Scan timing held through invalid firmware, reset, trap and missed deadline. No new sound events on a miss. Existing voices can decay. Held the previous picture and recovered with a good image. |
| `make bridge` | The real emu adapter and pinned hps_io accepted simulated bus commands, selected the correct file index, transferred both images, delivered joystick input and recovered after truncation. PLL modeled as locked. |
| `make quick` | Eight frames with hot reset mid-dash. Both M2 backends matched across 6,408 stereo sample pairs. |
| `make quick-m1`, `make replay-m1` | The original controller still passed hot reset and the pinned 600-frame M1 replay. |
| `make capture` | All 46,080,000 logical RGB pixels matched M1. Both M2 traces and all 480,504 stereo pairs matched. Peak submission 7,331 clocks. |
| `VAULT_SMOKE=1 ./Play.command` | Real Mac window, scripted keyboard and virtual controller, SDL audio, 150 frames at 59.91 fps. |
| `VAULT_SMOKE=1 make play-test` | Headless SDL, alternate native game at 59.88 fps. |
| `make play-rtl` and `make play-test-rtl` | Same scripted headless check with actual EVFs. Silent, clock-level simulation averaged 6.19 and 4.48 fps under concurrent load. |

The interactive native build compiles the C game directly. It skips CPU
and bus cycles, uses the existing C++ compositor and advances the RTL
voices on sample boundaries. The full simulation loads the EVF byte
stream and clocks the CPU, video, event synchronizers and voices.
The measured warm rebuild of both EVFs plus one verified rightward move
on the existing CPU simulator took 1.41 seconds in QA. A separate timed
Mac run built both images in 1.61 seconds, then the launcher completed
in 4.59 seconds including the 150-frame automated play session.

### Replay evidence

The two capture runs took 100.22 and 99.06 seconds in the clock-level
loop. The room, game state, sprites and event masks matched M1 on the
same frame. The renderer prepares the first row of the submitted picture
before the next visible scan. The fixed publication point delays sound
triggers by 57 samples on 22 frames and 58 samples on 26 frames
(about 1.2 ms at 48 kHz). The two M2 backends agreed on every trigger.
The stereo range was −12,582 through +13,091.

| Artifact | SHA-256 |
| --- | --- |
| Eight-frame M2 trace | `984b6f2abb5f2590659369fc7bf0293affa543d14440c0ff588328d02b6b03c0` |
| 600-frame M2 trace | `e3067003eaeb365481d4bbb7f65475f195461124a53533c95537d949103f0e44` |
| RGB before packaging, same as M1 | `c12b472862078b437d7ba09d134849f6868dffb54edbc546cab2cd6eef633a0d` |
| Signed stereo PCM before packaging | `7490dd7c32dcd0e839a6e40bb6d56c5f17ef0662cbcb5b0e64a004824a86ddd5` |

Independent QA checked all 11 exported frames and every WAV block against
the replay. Additional scratch tests ran the host comparisons with address
and undefined behavior sanitizers, rejected all 4,256 single-bit changes
and 532 truncations of the diagnostic, and exercised 10 interrupted
transfers and 14 live swap timings. A separate 320-frame route peaked at
7,433 clocks. Wrong file index and swapped image controls failed as
expected. These extra experiments are separate from the checked-in suite.

### Continuous replay

`make endurance` passed all 3,600 processor-driven frames without a
missed submission, late scanline, unintended sprite overflow or reset.
The clock-level loop took 594.04 seconds. The M1 reference and both M2
models agreed on the same frames of gameplay and graphics. The M2 models
agreed on all 2,883,023 stereo pairs. Of 229 frames with sound events,
89 had a 57-sample shift from M1 and 140 had a 58-sample shift.
The full M2 trace SHA-256 was
`e1ab4c3c1f11fa1fd6442c9ffc5a3b6bba4e0aa145148366f971a7eef1bad995`.

The slowest observed submission took 7,434 clocks (148.68 microseconds,
12.39% of the 60,000-clock deadline). The ordinary update target was
45,000 clocks. Publishing at a fixed clock leaves 6,800 clocks after
the 64-slot transfer before row 0 preparation. The deadline monitor
latches one failure and halts the CPU until reset or reload. Fault 5
therefore records a miss for that boot. There is no cumulative counter
across resets. The separate M1 sprite overflow counter remains available.

## FPGA results

The [isolated M0 builder](QUARTUS.md) runs Quartus Prime Lite 17.0.2
Build 602 for Cyclone V `5CSEBA6U23I7`, seed 1 with a single compiler
worker. Each `make fpga-m2` uses an offline, unprivileged Linux AMD64
container with a read-only tool volume, a fresh project, four CPU
equivalents, 6 GiB, 256 processes and a one-hour compile bound.

### Resources including the shell

| Resource | M1 | M2 | Device | M2 budget |
| --- | ---: | ---: | ---: | ---: |
| ALMs | 7,975 | 9,188 (22%) | 41,910 | 35% |
| Registers | 12,934 | 14,088 | — | — |
| Block memory bits | 618,837 | 1,276,517 (23%) | 5,662,720 | 30% |
| RAM blocks | 87 | 170 (31%) | 553 | — |
| DSP blocks | 36 | 36 (32%) | 112 | 40% |
| PLLs | 3 | 3 (50%) | 6 | 50% |
| Pins | 145 | 145 | 314 | — |

The memory budget applies to bits. Track physical M10K use separately
because narrow tables and partially filled blocks consume whole blocks.
The SoC accounts for 68 M10Ks. It uses 48 for program storage, 16 for
working memory, two for the CPU register file and two for staged sprite
words. The CPU and its iterative multiplier and divider use no DSP blocks.
The programmable controller can now address all 256 sprite images,
so Quartus retains 32 M10Ks for the sprite ROM compared with 16 in M1.
The game makes no external RAM requests. The MiSTer shell still owns the
existing DDR paths for scaling and audio.

### Analyzed timing

| Check | Worst slack (ns) | Limiting clock |
| --- | ---: | --- |
| Setup | +1.302 | HDMI |
| Hold | +0.242 | HDMI |
| Recovery | +4.125 | HDMI |
| Removal | +0.908 | FPGA_CLK1_50 |
| Minimum pulse width | +1.122 | HDMI PLL VCO |

The 50 MHz game domain has +9.327 ns setup and +0.251 ns hold slack.
All 33 reported total negative slack values are zero. The design keeps
the M1 nominal 24.576 MHz audio and 148.5 MHz HDMI clocks.

### Warnings and limitations

- TimeQuest analyzes only the slow 1.1 V, 100 °C corner. The same 4 input
  and 50 output ports as M1 lack full timing constraints. For both setup
  and hold there are 14 input and 82 output paths without constraints.
  No unconstrained clocks were reported.
- M2 adds the registered loader-valid signal to asynchronous audio mute.
  The audio reset releases through four local stages. The clock groups
  already excluded core-to-audio recovery and removal in M1. The
  HPS-to-core reset exclusions, event toggle synchronizers, indicator
  crossing and inherited multicycle exceptions still need attention.
  TimeQuest could not compute MTBF for 99.1% of 318 synchronizer chains.
- The 125 warnings comprise 110 from synthesis, 10 from fitting and
  five from TimeQuest. Compared with M1 the logs add 77 PicoRV32
  warnings and drop 16 optimization messages. The processor warnings
  include case coverage, treatment of synthesis attributes and width
  truncations in arithmetic and counters. Warning 10259 at
  `picorv32.v:2478` concerns the initial 32-bit divider mask
  `1 << 31`. The intended bit pattern is `0x80000000`. The divider
  survived fitting, and the diagnostic executed signed division and
  remainder in RTL. There is no post-fit arithmetic equivalence result.
  Suppressed messages include bypass logic on both inferred CPU
  register-file memories, mixed assignment style and X/Z extension.
- The [M1 shell findings](M1-RESULTS.md#timing-and-warnings) persist.
  These include the scaler mode width critical warning in the connectivity
  report, unused fixed-aspect timing filters, incomplete pin assignments,
  audio PLL warnings and unspecified dual-clock RAM collision behavior.
  The fitter again selected automatic compensation (warning 177007)
  for the core PLL. Verify reference stability, lock and relock on the
  actual board before accepting the clock path.

### Two clean builds

The two sequential fits passed with zero errors and the same warnings.
Both 2,826,724-byte RBFs matched byte for byte. The timing summaries,
resource counts, date code `261231`, effective QSF, source archives
and suppressed messages matched. Logs and full reports include run-specific
metadata. This confirms same-day reproducibility in this environment.
Use the [M0 comparison](M0-RESULTS.md#two-clean-builds) with the two
printed `build/cpu-fit.*` directories. The original shell and constraints
are unchanged. The local runtime QSF limits Quartus to one worker.

| Run | Wall time | Cgroup peak (bytes) | Fitter peak virtual memory (MB) |
| --- | ---: | ---: | ---: |
| A | 13m 23s | 3,715,112,960 | 3,574 |
| B | 12m 39s | 2,822,615,040 | 3,574 |

| Local file | SHA-256 |
| --- | --- |
| `source.tar` | `518fcd5667b9d234979f922c9d665492dc16a1fa926aaa49104ffb44da410bb3` |
| `fit-input.qsf` | `480b99cf239b4333f6c5c3d5873531d899e8d0acf565be24c17d8fcfc21f9ddb` |
| `output_files/Template.rbf` | `b0d3b4bda7aaaf61b6d0879bb430185bd0d324abf812fc8878cc8db9dbc61e3d` |
| `output_files/Template.sta.summary` | `0c54264af447cf70fd72683eb0d9ec67ed82981ebdbe6fc438b1e62b79d93c18` |

## Remaining acceptance

The owner playtest is open. Compare movement, strike feedback, dash
response, readability and the alternate rules. Scripted input does not
measure subjective feel or real controller latency.

After delivery, identify the PCB and FPGA, obtain separate deployment
approval and verify M0 and M1 first. For M2 check the following on the
actual device with the reviewed core and locally built images.

1. Confirm cold startup, stable sync, PLL lock and OSD access while
   waiting for an image. Check the user indicator mapping.
2. Use **Load firmware** to exercise `check.evf`, then the game. The
   diagnostic submits blank sprite slots over the background on success.
   Check that the indicator stays clear. Verify repeated program changes
   between the two game images without replacing the FPGA core.
3. Compare real controller input, HDMI, analog modes and stereo output.
   Exercise pause, a reset during a dash, mode switching and clock relock.
4. Verify rejection of a truncated project image and recovery from a
   subsequent valid load. Run a 30-minute soak watching the indicator
   and sprite overflow diagnostic. Record any freezes, missed lines,
   audio dropout or unexpected resets.

No physical device was loaded. No save system or external game RAM
is part of this milestone.

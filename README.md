# The Ember Vault

## Trial of the Three Seals

Choose a knight, survive three waves and protect three hearts in an original
320×240 arcade arena. Strike the glowing seal to interrupt the pack or leave
it intact for 500 points. A hitless victory earns another 1,500 points.

## Play on a Mac

Open **Play.command** on a prepared checkout or run `make play`. Use
**Left / Right** to change builds and **Z** to start. On-screen A and B
refer to controller buttons. On a keyboard use Z and X respectively.

| Action | Keyboard | SDL gamepad |
| --- | --- | --- |
| Move | Arrows or WASD | D-pad |
| Start, strike or retry | Z or J | A |
| Dash or return to build select after a run | X or K | B |
| Pause | Return | Start |
| Show sprite overflow count | Tab | Back |
| Reset session / exit | R / Esc | — |

- **Ashstep** carries twin blades. Hold through the first slash for a
  three-hit flurry. Dodge through danger during the first three updates
  of a dash and strike within the next second for a piercing lunge.
- **Bellbreaker** swings a wide hammer. Hold for the bright spark,
  then release for a radial slam that interrupts nearby attackers.
- Watch for the **!** over a foe. Sidestep a hound, break a spitter's
  line of sight behind a pillar or move outside the warden's four markers.
  Dash after connecting a basic strike to cut recovery short.

Bests last until reset or exit. No files are saved. For the M2 training
room use `make play-m2` or `make play-test` for its alternate rules.

## First checkout and firmware

Use a checkout path without spaces and the [M0 native tools](docs/M0.md).
Use SDL2 with `sdl2-config` for play. For processor tests also use
[LLVM and LLD 23.1.7](docs/M2.md#reproducible-inputs) and zlib.
Run the two fetch commands once for the pinned MiSTer and PicoRV32 inputs.
All later commands work offline with the tools in place.

```sh
make fetch
make fetch-cpu
make test
make arena-quick
make play
```

| Command | What to expect |
| --- | --- |
| `make arena-firmware` | Build `build/firmware/trial.evf` for the M3 graphics core |
| `make arena-test` | Exercise gameplay, ROM layout and both recorded clears |
| `make arena-replay` | Compare two complete runs on native C and the RV32IM machine |
| `make arena-capture` | Save raw RGB, PCM, PNG, WAV and optional MP4 with FFmpeg |
| `make arena-bridge` | Exercise training → arena → training EVF swaps through the MiSTer bus model |
| `make play-rtl` | Play M3 in a slower RV32IM simulation with audio checked offscreen |
| `make fpga-m3` | Fit the [M3 graphics core](docs/M3.md) in the [isolated builder](docs/QUARTUS.md) |
| `make firmware` | Build `build/firmware/ember-vault.evf` and `vault-test.evf` |
| `make play-m2-rtl` or `make play-test-rtl` | Boot either image in a slower, silent RV32IM simulation |
| `make replay` | Compare 600 frames of M1, native C and processor-driven RTL |
| `make capture` | Save RTL PNG frames, stereo WAV and optional MP4 with FFmpeg, libx264 and AAC |
| `make endurance` | Compare 3,600 continuous frames across all three models |
| `make fpga-m2` | Fit the programmable core in the prepared [isolated Quartus builder](docs/QUARTUS.md) |

See the [M3 local results and open playtest](docs/M3-RESULTS.md),
[M2 results and limits](docs/M2-RESULTS.md), [firmware interface](docs/M2.md),
[M1 design](docs/M1.md),
[M1 results](docs/M1-RESULTS.md), [M0 results](docs/M0-RESULTS.md)
and [workflow](docs/WORKFLOW.md). Physical compatibility remains pending
board delivery and testing.

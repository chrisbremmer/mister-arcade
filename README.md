# The Ember Vault

An original single-room arcade demo for an experimental MiSTer FPGA platform.
Break the three blue crystals with two strikes each. Use the pillars to test
collision, dash across the floor sigil and watch the crystals grow back.
The three hearts are a HUD preview. The room has no enemy attacks.

## Play on a Mac

On a prepared checkout open **Play.command** or run `make play`. The player
runs the same C gameplay used by our RV32IM firmware, the Verilated
sound generators and a native rendering model. It needs no running Docker
engine or FPGA. Try `make play-test` for faster walking, shorter dashes
and crystals that regrow twice as quickly.

| Action | Keyboard | SDL gamepad |
| --- | --- | --- |
| Move | Arrows or WASD | D-pad |
| Strike | Z or J | A |
| Dash | X or K | B |
| Pause | Return | Start |
| Show sprite overflow count | Tab | Back |
| Reset / exit | R / Esc | — |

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
make quick
make play
```

| Command | What to expect |
| --- | --- |
| `make firmware` | Build `build/firmware/ember-vault.evf` and `vault-test.evf` |
| `make play-rtl` or `make play-test-rtl` | Boot either image in a slower, silent RV32IM simulation |
| `make replay` | Compare 600 frames of M1, native C and processor-driven RTL |
| `make capture` | Save RTL PNG frames, stereo WAV and optional MP4 with FFmpeg, libx264 and AAC |
| `make endurance` | Compare 3,600 continuous frames across all three models |
| `make fpga-m2` | Fit the programmable core in the prepared [isolated Quartus builder](docs/QUARTUS.md) |

See the [M2 results and limits](docs/M2-RESULTS.md), [firmware interface](docs/M2.md),
[M1 design](docs/M1.md),
[M1 results](docs/M1-RESULTS.md), [M0 results](docs/M0-RESULTS.md)
and [workflow](docs/WORKFLOW.md). Physical compatibility remains pending
board delivery and testing.

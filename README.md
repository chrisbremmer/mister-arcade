# The Ember Vault

An original single-room arcade demo for an experimental MiSTer FPGA platform.
Break the three blue crystals with two strikes each. Use the pillars to test
collision, dash across the floor sigil and watch the crystals grow back.
The three hearts are a HUD preview. The room has no enemy attacks.

## Play on a Mac

On a prepared checkout open **Play.command** or run `make play`. The player
uses the hardware controller and sound generators with a native rendering
model for real-time play. It needs no running Docker engine or FPGA.

| Action | Keyboard | SDL gamepad |
| --- | --- | --- |
| Move | Arrows or WASD | D-pad |
| Strike | Z or J | A |
| Dash | X or K | B |
| Pause | Return | Start |
| Show sprite overflow count | Tab | Back |
| Reset / exit | R / Esc | — |

For a first checkout use a path without spaces, the [native M0 tools](docs/M0.md)
and SDL2 with `sdl2-config` for play. Run `make fetch` once for the pinned
MiSTer dependency, then `make test`. Use `make replay` to compare 600 frames
against clock-by-clock RTL or `make capture` to save screenshots and audio.
With FFmpeg, libx264 and AAC available, capture also writes a video.

See [M1 results and limits](docs/M1-RESULTS.md), the [design and tests](docs/M1.md),
[M0 results](docs/M0-RESULTS.md),
[isolated Quartus builder](docs/QUARTUS.md) and [workflow](docs/WORKFLOW.md).
Physical compatibility remains pending board delivery and testing.

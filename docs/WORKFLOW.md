# Arcade HQ workflow

## Team
| Role | Focus | Required evidence |
| --- | --- | --- |
| Arcade HQ (primary conversation) | Architecture, decisions, integration and release recommendation | Accepted scope, exact candidate and gate status |
| FPGA engineer | SystemVerilog, soft CPU interfaces, raster/input/audio | Simulation, timing/resource reports when available |
| Gameplay engineer | C firmware, combat, enemy behavior and progression | Deterministic host tests and controller replay |
| Independent reviewer | Bugs, design risks, regression/security and licensing | Severity, file/line, reproduction, fix direction |
| QA/playtest | Independent acceptance, performance and playability | Test matrix, logs/replays, hardware status |

Use fresh reviewer context rather than inheriting implementation reasoning. Ask it to review an immutable branch/commit against a base. Give QA acceptance criteria and candidate ID, not a desired verdict. Only HQ integrates. No automatic releases or always-on agents.

## Kickoff sequence (proposed)
- **M0:** identify the exact board/FPGA and validate the upstream MiSTer template, simulator/toolchain and x86 Linux synthesis path. Hardware acceptance remains pending until the board arrives.
- **M1:** tile/sprite/controller/audio demonstration with stable 60 Hz output and hardware soak when available.
- **M2:** loadable freestanding game firmware on a soft RISC-V processor; enforce the hardware/firmware interface.
- **M3:** polished combat arena with three enemy types and two distinct builds; measure input feel and replayability.
- **M4:** small vertical slice: curated rooms, boss, upgrades, persistence and seeded runs.

Architecture proposal: 320×240 logical raster, 60 Hz, tile/sprite hardware, controller and original audio, initially PicoRV32 with C firmware, ARM host for normal MiSTer services only. These are candidates pending validation, not guaranteed fit or final commitments. Mac-native simulation; isolate the Quartus x86 Linux path and verify exact support before installation. Full game concept, license, resource budget and milestone order are subject to owner decisions.

## M0 checkpoints
Follow the [M0 acceptance plan](M0.md). The owner authorizes regular commits and pushes of reviewed M0 work to `m0/baseline` on the public `chrisbremmer/mister-arcade` repository. Verify the fetch and push URLs, remote base, exact diff and commit metadata before each push. Confirm the remote SHA afterwards. Use explicit paths and keep tool downloads and upstream checkouts outside tracked source.

Only HQ pushes. Keep main unchanged. Merges, releases, other publication, hardware deployment, vendor agreement acceptance, paid services and permission changes are outside this approval. Report blocked gates explicitly.

## M1 checkpoints

The owner approved The Ember Vault on `m1/arcade-demo` based on `aab8948`.
Apply the same independent review, QA and public checkpoint rules as M0.
Use the [M1 gates](M1.md). Keep the reference template build separate.
No changes to main, releases, merges or deployment are authorized.

## M2 checkpoints

The owner approved the [M2 firmware plan](M2.md) on `m2/riscv-firmware`
from `df22087`. Continue M1's independent review, QA, commit and push rules
on this branch only. Keep generated firmware, maps, third-party source
and synthesis artifacts local. Hardware deployment, releases and merges
remain separate decisions.

## M3 checkpoints

The owner approved [Trial of the Three Seals](M3.md) on
`m3/combat-arena` from `f0c4490`. Apply the same independent review, QA
and public checkpoint rules as M2. Only HQ pushes reviewed source to this
branch. Keep generated graphics, firmware, captures and fits local.
Owner playtesting and device acceptance are distinct from automation.

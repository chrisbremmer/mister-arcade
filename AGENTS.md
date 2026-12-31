# MiSTer Arcade engineering guide

## Mission
Build an original, replayable 2D action roguelite on a custom FPGA arcade platform for MiSTer Pi. Gameplay inspiration is genre-level only; use original assets, mechanics, names, and audio. The project is early-stage; no game code, toolchain, physical-board validation, or license has been finalized.

## Ownership and handoffs
The primary project conversation (Arcade HQ) owns architecture, scope, integration, roadmap and release recommendations. Keep one integrator and one writer for any given file or interface. Inspect the repository, branch, status, existing worktrees and relevant design decisions before touching files.
- `arcade_fpga`: implement scoped RTL, registers, timing, graphics/audio/input and FPGA verification.
- `arcade_gameplay`: implement scoped game firmware and mechanics, using an agreed hardware API.
- `arcade_reviewer`: fresh-context independent review of the exact diff after implementation; findings only, no edits.
- `arcade_qa`: independent reproducible test and gameplay evidence, no production edits.
- Art/audio/design specialists are task-scoped as needed, not permanent parallel writers.

Select only the agents needed for each milestone. Use isolated worktrees/branches for independent edits; define interfaces and acceptance criteria first. Review and QA can run independently on the same immutable candidate. HQ resolves conflicts, requests fixes from the implementer, and checks the final diff. Never let the implementer be the only reviewer.

## Quality gates
1. Define objective acceptance criteria and check baseline behavior.
2. Implement the smallest coherent change and add targeted regressions.
3. Run appropriate host firmware tests and RTL simulation; once available, include whole-machine deterministic controller replays, frame captures/checksums, audio and reset/persistence checks.
4. Require independent review of the exact candidate before merge. Block on unresolved critical/high findings, regressions or missing required evidence. Fix, rerun tests and re-review materially changed code.
5. For RTL changes report timing slack, clocks, resource use, CDC/reset, memory arbitration and any dropped sprites/frames; simulation is not a substitute for synthesis/fitting or real hardware.
6. For playable milestones use observed playtests, including challenge, readability, controller feel, and willingness to replay; distinguish automated checks from human feedback.
7. Report exact commit/diff, commands, results, limitations and recommended next action. No pretend pass when toolchains or physical hardware are absent.

## Safety and publication
M0 through M3 authorize regular commits and normal pushes of independently reviewed, public-safe checkpoints to their respective feature branches (`m0/baseline`, `m1/arcade-demo`, `m2/riscv-firmware` and `m3/combat-arena`) of `https://github.com/chrisbremmer/mister-arcade.git`. Verify origin, base, exact diff and pushed SHA. Keep private agent settings, vendor installers, generated configuration, ROMs, BIOS, saves, credentials, personal information and unreviewed third-party material out of Git.

Separate approval is required for main or protected branch updates, merges, releases, other publication, asset uploads and hardware deployment. Do not change account access, machine-wide configuration, credentials, paid services or security settings. Use only necessary project-scoped tools. Stop before accepting vendor agreements, incurring charges or making unexpected system-wide changes.
Review upstream licenses and asset provenance before distribution. License remains a decision, not a chosen default. Keep secrets and build outputs out of source control.

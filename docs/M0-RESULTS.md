# M0 local build results

The Linux builder on Apple Silicon can compile the MiSTer example for
Cyclone V `5CSEBA6U23I7`. This measures the template and its MiSTer shell.
Physical board identity, electrical margins and game capacity remain open.

## Inputs and checks

- Project [5b6a20c](https://github.com/chrisbremmer/mister-arcade/commit/5b6a20c5187561a7ea7521b747ef1528ff8de95c)
  and [Template_MiSTer 811fc6e](https://github.com/MiSTer-devel/Template_MiSTer/tree/811fc6e597f3d1c7116d9205aef14ab466377f4a).
- Independent QA ran `make test` twice from a clean project archive in
  3.45 s and 3.06 s. Both runs passed four host cases and 12 simulated
  frames. The timing traces matched the [reference](M0.md#local-m0-observations).
  Delaying horizontal sync by one pixel failed at x=544 in the first NTSC
  frame. QA also checked rejection of altered inputs and mocked wrong
  compiler versions and edition.
- Docker Engine 29.10.2, Ubuntu 18.04.6 AMD64, Quartus Prime Lite
  17.0.2 Build 602. Both the installation and `quartus_sh --version` must
  match before compilation. The [builder notes](QUARTUS.md) cover the
  installer, runtime libraries and stalled parallel workers. Use one
  worker in the disposable QSF, seed 1, upstream RTL and constraints.

## Two clean builds

Two sequential `make fpga` runs used separate containers, homes and
project directories. Each completed with zero errors and 41 warnings.
The launcher measured wall time around the compile command.

| Run | Wall time | Cgroup peak (bytes) | Fitter peak virtual memory (MB) |
| --- | ---: | ---: | ---: |
| A | 9m 42s | 2,866,974,720 | 3,478 |
| B | 9m 41s | 2,805,501,952 | 3,479 |

The two 2,415,180-byte bitstreams matched byte for byte. Both used the
generated build date `261231`. A different date may change the output.
Report differences included timestamps, run times, memory peaks, container
hostnames and the per-run compiler signature ID. Resource counts, timing
summaries and warnings matched.

| Matching file | SHA-256 |
| --- | --- |
| `source.tar` | `a011375a2ed65d9d9cb9ad93a329e714c466e570fbdd1b9a59b3e27be50c009d` |
| `fit-input.qsf` | `480b99cf239b4333f6c5c3d5873531d899e8d0acf565be24c17d8fcfc21f9ddb` |
| `output_files/Template.rbf` | `ca022e8fa4e6997277cdb4f186be8984577c57f0cc96fb37778a7eba1add1008` |
| `output_files/Template.sta.summary` | `869f4cdd0f1ca8f658b74344d208cd4b573f83b29579e60bee4f3f409052bd8c` |

To repeat the same-day comparison, set `A` and `B` to the two directories
printed by [the build](QUARTUS.md#two-clean-builds). The first line of
each fit summary contains its completion time.

```sh
(
    set -eu
    for file in source.tar fit-input.qsf build_id.v output_files/Template.rbf output_files/Template.sta.summary
    do
        test -s "$A/$file"
        cmp "$A/$file" "$B/$file"
    done
    for dir in "$A" "$B"
    do
        grep -q '^Fitter Status : Successful' "$dir/output_files/Template.fit.summary"
        tar -xOf "$dir/source.tar" Template.qsf |
            sed 's/NUM_PARALLEL_PROCESSORS ALL/NUM_PARALLEL_PROCESSORS 1/' |
            cmp - "$dir/fit-input.qsf"
    done
    first=$(tail -n +2 "$A/output_files/Template.fit.summary")
    second=$(tail -n +2 "$B/output_files/Template.fit.summary")
    test -n "$first"
    test "$first" = "$second"
)
```

## Fit and timing

| Resource | Used | Available on target |
| --- | ---: | ---: |
| ALMs | 7,213 | 41,910 |
| Block memory bits | 384,505 | 5,662,720 |
| RAM blocks | 58 | 553 |
| DSP blocks | 33 | 112 |
| PLLs | 3 | 6 |
| Pins | 145 | 314 |

The fitter reports 11,690 registers. TimeQuest loaded `sys/sys_top.sdc`
and `Template.sdc`. It reports three 50 MHz references, 100 MHz HPS and
SPI clocks, 10 MHz HDMI I²C, 20 MHz core, 24.58 MHz audio and 148.54 MHz
HDMI. Runtime HDMI reconfiguration remains untested.

| Analyzed check | Worst slack (ns) | Clock |
| --- | ---: | --- |
| Setup | +0.911 | HDMI |
| Hold | +0.245 | Core |
| Recovery | +3.952 | HDMI |
| Removal | +0.937 | HDMI |
| Minimum pulse width | +1.122 | HDMI PLL VCO |

All reported total negative slack values were zero. **Coverage is limited
to the slow 1.1 V, 100 °C model.** Upstream disables multicorner analysis.
TimeQuest reports zero unconstrained clocks. For both setup and hold,
4 inputs (14 paths) and 50 outputs (98 paths) remain unconstrained,
including HDMI signals. The SDC uses exclusive clock groups, false paths
and OSD multicycle exceptions. These results cannot establish full timing
closure or safe clock crossings.

## Report findings

Read the connectivity, ignored assignment and suppressed message panels
alongside the 41 warnings in the flow log.

- **Scaler width.** The `ascal:ascal` connectivity table in
  `Template.map.rpt` flags a critical warning. The four-bit `mode`
  expression in `sys/sys_top.v:791` drives a five-bit VHDL input in
  `sys/ascal.vhd:206`. Bit 4 is marked TBD and the observed consumers
  use bits 3–0. Retain this upstream mismatch for scaler testing.
- **Noise and I/O.** The six-node combinational loop traces to the
  example's noise source in `rtl/lfsr.v:8`. Quartus grounds the unused
  high bit of the 64-bit connection. Simulation stubs the noise source.
  The fitter ignored fast I/O assignments for SDRAM and HDMI TX clock
  and a PLL counter assignment. It lists 129 pins missing slew rate,
  including 48 also missing drive strength.
- **Reset and crossings.** Suppressed messages include core and audio PLL
  reset and lock warnings. The core releases reset at frame origin and
  leaves sync counters running. TimeQuest found 292 synchronizer chains
  and could not estimate mean time between failures for 99% of them.
  Review reset release and clock crossings before relying on this design.
- **Memory.** The example idles core DDR and tri-states external SDRAM.
  The shell still uses DDR. Scaler writes have priority over reads, and
  the service port prioritizes ALSA over palette reads. `Template.map.smsg`
  warns of undefined dual-clock RAM read/write collisions. Latency,
  frame drops, sprite capacity and audio behavior remain unmeasured.

Follow the [hardware gate](M0.md#acceptance-gates) after delivery and
separate deployment approval. Check the PCB revision and FPGA marking
before attempting a load.

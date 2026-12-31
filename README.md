# mister-arcade
An experimental FPGA arcade platform for MiSTer and original homebrew games.

With Verilator 5.054, a C++17 compiler, Python 3, Git and GNU Make, run
`make fetch` once and `make test` offline. See the [M0 setup and acceptance
plan](docs/M0.md) and [engineering workflow](docs/WORKFLOW.md).
The simulation covers template video timing. The [local Quartus build](docs/QUARTUS.md)
fits the example with a single worker. See [M0 results](docs/M0-RESULTS.md)
for timing coverage and hardware checks pending board delivery.

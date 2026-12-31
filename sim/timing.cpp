// Check the pinned Template_MiSTer mycore pins, without PLL, emu or HDMI.
#include "Vmycore.h"
#include <cstdint>
#include <cstdio>

#include "timing.h"

static bool check(const Mode &m) {
    Vmycore dut;
    dut.pal = m.pal;
    dut.scandouble = m.doubled;
    dut.reset = 1;
    auto tick = [&]() {
        dut.clk = 0;
        dut.eval();
        dut.clk = 1;
        dut.eval();
    };

    const int divider = m.divider();
    const int clocks = m.clocks();
    // Align at pixel zero after a full frame has initialized sync and blanking.
    int origins = 0;
    for (int i = 0; i < 2 * clocks && origins < 2; ++i) {
        tick();
        if (dut.hvcnt_atzero) ++origins;
    }
    if (origins != 2) {
        std::fprintf(stderr, "%s: frame alignment timeout\n", m.name);
        return false;
    }

    std::uint64_t trace = 14695981039346656037ULL; // FNV-1a of timing pins and reset
    for (int frame = 0; frame < 3; ++frame) {
        for (int t = 0; t < clocks; ++t) {
            const Timing expected(m, frame, t);
            dut.reset = expected.reset;
            const bool ce = dut.ce_pix;
            const bool origin = dut.hvcnt_atzero;
            tick();
            if (ce != expected.ce || origin != expected.origin ||
                dut.HBlank != expected.hb || dut.HSync != expected.hs ||
                dut.VBlank != expected.vb || dut.VSync != expected.vs) {
                std::fprintf(stderr, "%s: frame=%d clock=%d x=%d y=%d reset=%d "
                             "ce=%d origin=%d hb=%d hs=%d vb=%d vs=%d\n",
                             m.name, frame, t, expected.x, expected.y, dut.reset, ce, origin,
                             dut.HBlank, dut.HSync, dut.VBlank, dut.VSync);
                return false;
            }
            trace ^= ce | origin << 1 | dut.HBlank << 2 | dut.HSync << 3 |
                     dut.VBlank << 4 | dut.VSync << 5 | dut.reset << 6;
            trace *= 1099511628211ULL;
        }
    }
    dut.final();
    std::printf("%s pixels=638 lines=%d clocks/pixel=%d clocks/frame=%d "
                "frames=3 timing=%016llx\n", m.name, m.lines, divider, clocks,
                static_cast<unsigned long long>(trace));
    return true;
}

int main() {
    for (const auto &mode : modes) {
        if (!check(mode)) return 1;
    }
    return 0;
}

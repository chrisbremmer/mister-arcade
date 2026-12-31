// Validate the host timing oracle independently of the Verilated DUT.
#include "../sim/timing.h"
#include <cassert>
#include <cstdio>

int main() {
    for (const auto &m : modes) {
        const int d = m.divider();
        assert(m.clocks() == (m.pal ? 398112 : 334312));
        int pixels = 0, origins = 0, hsync = 0, vsync = 0, blank = 0;
        int active_reset = 0, blank_reset = 0;
        for (int t = 0; t < m.clocks(); ++t) {
            const Timing s(m, 1, t);
            pixels += s.ce;
            origins += s.origin;
            hsync += s.hs;
            vsync += s.vs;
            blank += s.hb;
            if (s.reset) {
                assert(!Timing(m, 0, t).reset && !Timing(m, 2, t).reset);
                if (s.vb) blank_reset++;
                else active_reset++;
            }
            assert(!s.hs || s.hb);
            assert(!s.vs || s.vb);
        }
        assert(pixels == 638 * m.lines && origins == 1);
        assert(hsync == 46 * d * m.lines && blank == 109 * d * m.lines);
        assert(vsync == (m.pal ? 8 : 6) * 638);
        assert(active_reset == 64 * d && blank_reset == 64 * d);
        assert(!Timing(m, 0, 543 * d).hs && Timing(m, 0, 544 * d).hs);
        assert(Timing(m, 0, 589 * d).hs && !Timing(m, 0, 590 * d).hs);
        assert(!Timing(m, 0, (m.lines - 1) * 638 * d).origin);
        std::printf("host %s: timing and reset windows OK\n", m.name);
    }
}

#pragma once

struct Mode {
    const char *name;
    bool pal, doubled;
    int lines, blank_start, sync_start, sync_end;

    int divider() const { return doubled ? 1 : 2; }
    int clocks() const { return 638 * lines * divider(); }
};

constexpr Mode modes[] = {
    {"NTSC",    false, false, 262, 240, 245, 248},
    {"NTSC-2x", false, true,  524, 480, 490, 496},
    {"PAL",     true,  false, 312, 300, 304, 308},
    {"PAL-2x",  true,  true,  624, 601, 609, 617},
};

// At t=0 the rising edge consumes pixel zero. Registered sync and blanking
// sample the pre-edge position even on clocks without a pixel enable.
struct Timing {
    int x, y, line;
    bool ce, origin, hb, hs, vb, vs, reset;

    Timing(const Mode &m, int frame, int t) {
        const int pixel = (t + m.divider() - 1) / m.divider();
        x = pixel % 638;
        y = (pixel / 638) % m.lines;
        line = (y + m.lines - (x < 544)) % m.lines;
        ce = t % m.divider() == 0;
        origin = t == 0;
        hb = x >= 529;
        hs = x >= 544 && x < 590;
        vb = line >= m.blank_start;
        vs = line >= m.sync_start && line < m.sync_end;
        reset = frame == 1 && ((y == 80 && x >= 160 && x < 224) ||
                               (y == m.sync_start && x >= 536 && x < 600));
    }
};

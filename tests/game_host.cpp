// Compare the portable C update with M1's controller on every sampled pad.
// Run from the generated room directory so the reference can read solid.hex.
#include "../firmware/game.h"
#include "Vvault_game.h"
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>

namespace {
Vvault_game ref;
unsigned ticks, heard, broken;

void cycle() {
    ref.clk = 0;
    ref.eval();
    ref.clk = 1;
    ref.eval();
}

void reset(uint8_t held = 0) {
    ref.tick = 0;
    ref.reset = 1;
    ref.pad = held;
    cycle();
    cycle();
    ref.reset = 0;
    cycle();
    game_init(held);
}

void compare(const char *field, unsigned actual, unsigned expected, int slot = -1) {
    if (actual == expected) return;
    std::fprintf(stderr, "tick %u pad %02x field %s slot %d C %08x M1 %08x\n",
                 ticks, unsigned(ref.pad), field, slot, actual, expected);
    std::exit(1);
}

void update(uint8_t pad = 0, uint16_t overflow = 0) {
    ++ticks;
    GameFrame out;
    std::memset(&out, 0xff, sizeof out);
    game_step(pad, overflow, &out);
    ref.pad = pad;
    ref.overflow_bcd = overflow;
    ref.tick = 1;
    unsigned events = 0;
    int n = 0;
    for (int i = 0; i < 256 && n < 64; ++i) {
        cycle();
        ref.tick = 0;
        if (ref.sound) {
            compare("repeated sound", events, 0);
            events = ref.sound;
        }
        if (ref.wr) {
            compare("order", ref.addr, n);
            compare("low", out.sprites[n][0], uint32_t(ref.data), n);
            compare("high", out.sprites[n][1], ref.data >> 32, n);
            ++n;
        }
    }
    compare("count", n, 64);
    cycle();
    compare("idle", ref.wr | ref.sound, 0);
    compare("frame", out.frame, ref.frame);
    compare("sound", out.sound, events);
    compare("debug0", out.debug0, ref.px | (ref.py << 9) | (ref.cooldown << 17)
            | (ref.paused << 23) | (ref.diagnostic << 24) | (ref.alive << 25));
    compare("debug1", out.debug1, ref.action);
    heard |= events;
    broken |= ref.alive ^ 7;
}

void repeat(int ticks, uint8_t pad = 0) {
    while (ticks-- > 0) update(pad);
}

void directed() {
    constexpr int right = 1, left = 2, up = 8, strike = 16, dash = 32;
    reset(0xf0);
    repeat(4, 0xf0);
    update();
    update(right | dash);
    update(64);
    update(128, 0x987);
    update(64);
    reset(dash);
    repeat(8, dash);
    for (int id = 0; id < 3; ++id) {
        reset();
        if (id < 2) repeat(40, id == 0 ? left : right);
        repeat(id == 2 ? 52 : 26, up);
        update(strike);
        repeat(19);
        update(strike);
        repeat(128);
    }
    compare("all effects", heard, 63);
    compare("all crystals", broken, 7);
}
} // namespace

int main() {
    directed();
    std::mt19937 rng(0xeffe);
    reset();
    int dir = 0;
    for (int i = 0; i < 100000; ++i) {
        // Keep the first 70k continuous to exercise animation frame wrap.
        if (i == 70000) compare("wrapped", ref.frame < 5000, 1);
        if (i >= 70000 && i % 251 == 0) reset(rng() & 255);
        if (i % 12 == 0) dir = rng() & 15;
        int pad = dir;
        if (rng() % 22 == 0) pad |= 16;
        if (rng() % 38 == 0) pad |= 32;
        if (rng() % 73 == 0) pad |= 128;
        if (i >= 70000 && rng() % 29 == 0) pad |= 64;
        unsigned overflow = (rng() % 10) << 8;
        overflow |= (rng() % 10) << 4;
        overflow |= rng() % 10;
        update(pad, overflow);
    }
    std::printf("C vs M1: %u ticks (100000 seeded), all state outputs, 64 slots and six sounds match\n", ticks);
}

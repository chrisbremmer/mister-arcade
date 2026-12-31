// Exercise the controller's public pins without waiting through active video.
// The generated room collision ROM must be in the working directory.
#include "Vvault_game.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <random>

namespace {
Vvault_game game;
std::array<uint64_t, 64> slots{};
int peak_latency, peak_sprites;
unsigned heard;

constexpr int right = 1, left = 2, down = 4, up = 8;
constexpr int attack = 16, dash = 32, start = 64, select_button = 128;

#define CHECK(expr) do { if (!(expr)) { \
    std::fprintf(stderr, "game.cpp:%d failed %s at frame %u, feet (%u,%u)\n", \
                 __LINE__, #expr, unsigned(game.frame), unsigned(game.px), unsigned(game.py)); \
    std::exit(1); \
} } while (0)

void cycle() {
    game.clk = 0;
    game.eval();
    game.clk = 1;
    game.eval();
}

void reset(int held = 0) {
    game.pad = held;
    game.tick = 0;
    game.overflow_bcd = 0x097;
    game.reset = 1;
    cycle();
    cycle();
    game.reset = 0;
    cycle();
    CHECK(game.px == 160 && game.py == 162 && game.frame == 0 && game.alive == 7);
    CHECK(!game.cooldown && !game.action && !game.paused && !game.diagnostic);
    CHECK(!game.wr && !game.sound);
}

// Room geometry is deliberately independent of the generator and DUT.
bool wall(int x, int y) {
    bool column = (x >= 56 && x <= 79) || (x >= 240 && x <= 263);
    bool row = (y >= 96 && y <= 111) || (y >= 168 && y <= 183);
    return x < 40 || x > 279 || y < 56 || y > 215 || (column && row);
}

int x_of(uint64_t v) { return int((v & 1023) ^ 512) - 512; }
int y_of(uint64_t v) { return int(((v >> 10) & 511) ^ 256) - 256; }
int image(int n) { return (slots[n] >> 19) & 255; }

int step(int pad = 0) {
    game.pad = pad;
    game.tick = 1;
    int count = 0, command = 0, clocks = 0;
    std::array<int, 240> rows{};
    while (count < 64) {
        cycle();
        game.tick = 0;
        CHECK(++clocks < 4000);
        if (game.sound) {
            CHECK(!command);
            command = game.sound;
            heard |= command;
        }
        if (!game.wr) continue;
        CHECK(game.addr == count);
        const uint64_t value = game.data;
        slots[count++] = value;
        if (!value) continue;
        CHECK((value >> 34) == 1);
        CHECK(x_of(value) > -16 && x_of(value) < 320);
        for (int y = std::max(0, y_of(value)); y < std::min(240, y_of(value) + 16); ++y)
            peak_sprites = std::max(peak_sprites, ++rows[y]);
    }
    cycle(); // Accept the final descriptor.
    CHECK(!game.wr && !game.sound);
    peak_latency = std::max(peak_latency, clocks + 1);
    CHECK(peak_sprites <= 16);
    for (int y = game.py - 4; y <= game.py + 1; ++y)
        for (int x = game.px - 4; x <= game.px + 3; ++x)
            CHECK(!wall(x, y));
    CHECK(x_of(slots[8]) == game.px - 16 && y_of(slots[8]) == game.py - 30);
    CHECK(image(30) == 60 && image(31) == 60 && image(32) == 60);
    CHECK(image(33) == 70 - (game.cooldown + 3) / 4);
    CHECK(image(34) == (game.paused ? 71 : 0));
    CHECK(image(35) == (game.diagnostic ? 72 : 0));
    CHECK(image(36) == (game.diagnostic ? 81 : 0));
    CHECK(image(37) == (game.diagnostic ? 79 : 0));
    return command;
}

void frames(int count, int pad = 0) {
    while (count-- > 0) step(pad);
}

void movement() {
    for (int dx = -1; dx <= 1; ++dx) {
        for (int dy = -1; dy <= 1; ++dy) {
            reset();
            int pad = (dx > 0 ? right : dx < 0 ? left : 0) |
                      (dy > 0 ? down : dy < 0 ? up : 0);
            frames(16, pad);
            int distance = dx && dy ? 17 : 24;
            CHECK(game.px == 160 + distance * dx && game.py == 162 + distance * dy);
        }
    }
    reset();
    frames(5, left | right | up | down);
    CHECK(game.px == 160 && game.py == 162);
    frames(100, left);
    CHECK(game.px == 44);
    frames(100, up);
    CHECK(game.py == 60);
    frames(200, right);
    CHECK(game.px >= 275 && game.px <= 276);
    frames(200, down);
    CHECK(game.py >= 213 && game.py <= 214);

    for (int dir : {left, right}) {
        reset();
        frames(12, down);
        frames(46, dir);
        step(dash | dir);
        frames(5);
        CHECK(game.px == (dir == left ? 85 : 235));
        frames(20, dir | up); // Slide out around the pillar.
        CHECK(game.py < 166 && (dir == left ? game.px < 80 : game.px > 240));
    }
}

void actions() {
    reset();
    CHECK(step(right | dash) == 8 && game.action == (6 << 5) && game.cooldown == 36);
    frames(5, left);
    CHECK(game.px == 196 && game.action == (1 << 5) && image(16) == 32 && image(20) == 32);
    step();
    CHECK(!game.action);
    step(dash); // Too early to buffer.
    frames(25);
    CHECK(!game.action && game.cooldown == 4);
    step(dash);
    frames(2);
    CHECK(!game.action && game.cooldown == 1);
    CHECK(step() == 8 && game.cooldown == 36);

    reset();
    step(attack);
    frames(14);
    CHECK(game.action == 4);
    step(attack);
    frames(2);
    CHECK(game.action == 1);
    CHECK(step() == 2 && game.action == 18);
    frames(30, attack);
    CHECK(!game.action); // Held buttons never auto-repeat.
}

void crystals() {
    for (int id = 0; id < 3; ++id) {
        reset();
        if (id < 2) frames(40, id == 0 ? left : right);
        frames(id < 2 ? 26 : 52, up);
        step(down | attack); // Same distance, facing away.
        frames(18);
        CHECK(game.alive == 7 && image(12 + id) < 42);
        for (int hit = 0; hit < 2; ++hit) {
            CHECK(step(up | attack) == 2 && game.action == 18);
            frames(3);
            CHECK(step() == (hit ? 20 : 4));
            CHECK(game.alive == (hit ? 7 - (1 << id) : 7));
            CHECK(image(12 + id) == 42 + hit && image(4) == 52 && image(0) == 46);
            int f = game.frame;
            frames(2);
            CHECK(game.frame == f && game.action == 14);
            if (!hit) frames(13);
        }
        frames(119);
        CHECK(game.alive != 7);
        CHECK(step() == 32 && game.alive == 7);
    }
}

void controls() {
    for (int button : {attack, dash}) {
        reset();
        step(button | right);
        CHECK(game.action);
        step(start);
        CHECK(game.paused);
        const int f = game.frame;
        const auto frozen = slots;
        frames(30, attack | dash | down);
        CHECK(game.frame == f && slots == frozen);
        step(select_button);
        CHECK(game.paused && game.diagnostic);
        step(start);
        CHECK(!game.paused && game.action);
        reset(attack | dash | start | select_button);
        frames(5, attack | dash | start | select_button);
        CHECK(!game.action && !game.paused && !game.diagnostic);
        step();
        CHECK(step(button) == (button == dash ? 8 : 2));
    }
}
} // namespace

int main() {
    movement();
    actions();
    crystals();
    controls();
    std::mt19937 rng(9001);
    reset();
    for (int i = 0; i < 25000; ++i) {
        if (i % 251 == 0) reset();
        int pad = (i % 8 == 0) ? rng() % 16 : game.pad & 15;
        if (rng() % 32 == 0) pad |= attack;
        if (rng() % 32 == 0) pad |= dash;
        step(pad);
    }
    CHECK(heard == 63);
    std::printf("game OK, 25000 fuzz ticks, peaks %d clocks and %d sprites/line, all six events\n",
                peak_latency, peak_sprites);
}

// The Ember Vault. Integer-only rules shared by native play and RV32IM.
#include "game.h"
#include "solid.h"

enum {
    RIGHT = 1, LEFT = 2, DOWN = 4, UP = 8,
    ATTACK = 16, DASH = 32, PAUSE = 64, DIAGNOSTICS = 128
};
enum { STEP = 1, SWING = 2, CONTACT = 4, RUSH = 8, SHATTER = 16, REGROW = 32 };

#if VAULT_VARIANT
enum { WALK_AXIS = 512, WALK_DIAG = 362, DASH_AXIS = 1280, DASH_DIAG = 905, REGROW_TICKS = 60 };
#else
enum { WALK_AXIS = 384, WALK_DIAG = 272, DASH_AXIS = 1536, DASH_DIAG = 1086, REGROW_TICKS = 120 };
#endif

struct Point { int x, y; };
static const struct Point gems[3] = {{100,104}, {220,104}, {160,66}};

static struct State {
    struct Point pos; // Eight fractional bits. All other points use whole pixels.
    struct Point trail[2], spark;
    uint16_t frame;
    uint8_t prev, paused, diagnostic, facing, left;
    uint8_t swing_queue, dash_queue, swing, dash, cooldown, freeze, stride;
    uint8_t alive, cracked, respawn[3], flash[3], burst;
} g;

void game_init(uint8_t held)
{
    g = (struct State){
        .pos = {160 * 256, 162 * 256}, .prev = held, .facing = UP, .alive = 7
    };
}

static struct Point feet(void)
{
    return (struct Point){g.pos.x / 256, g.pos.y / 256};
}

static int diagonal(int dir)
{
    return (dir & (RIGHT | LEFT)) && (dir & (DOWN | UP));
}

// The solid border is much thicker than the longest move. The bounds
// check also keeps the four probes safe for a malformed collision map.
static int clear_at(int fixed_x, int fixed_y)
{
    int x = fixed_x / 256, y = fixed_y / 256;
    if (x < 4 || x > 316 || y < 4 || y > 238) return 0;
    int top = (y - 4) / 8 * 40, bottom = (y + 1) / 8 * 40;
    int left = (x - 4) / 8, right = (x + 3) / 8;
    return !(solid[top + left] || solid[top + right] ||
             solid[bottom + left] || solid[bottom + right]);
}

static int move(int dir)
{
    int speed = g.dash ? (diagonal(dir) ? DASH_DIAG : DASH_AXIS)
                       : (diagonal(dir) ? WALK_DIAG : WALK_AXIS);
    int x = g.pos.x, y = g.pos.y;
    if (dir & RIGHT) x += speed;
    if (dir & LEFT) x -= speed;
    if (dir & DOWN) y += speed;
    if (dir & UP) y -= speed;

    // Resolve X first for consistent sliding at a pillar corner.
    int moved = 0;
    if (x != g.pos.x && clear_at(x, g.pos.y)) {
        g.pos.x = x;
        moved = 1;
    }
    if (y != g.pos.y && clear_at(g.pos.x, y)) {
        g.pos.y = y;
        moved = 1;
    }
    return moved;
}

static int in_reach(struct Point gem)
{
    struct Point p = feet();
    int dx = gem.x - p.x, dy = gem.y - p.y;
    int along_x = g.facing & LEFT ? -dx : dx;
    int along_y = g.facing & UP ? -dy : dy;
    if (diagonal(g.facing)) {
        // Diagonal projections and limits both include a factor of sqrt(2).
        int fwd = along_x + along_y, side = along_x - along_y;
        return fwd >= 0 && fwd <= 51 && side >= -24 && side <= 24;
    }
    if (g.facing & (RIGHT | LEFT))
        return along_x >= 0 && along_x <= 36 && dy >= -17 && dy <= 17;
    return along_y >= 0 && along_y <= 36 && dx >= -17 && dx <= 17;
}

static uint8_t crystals(void)
{
    uint8_t sound = 0;
    for (int i = 0; i < 3; ++i) {
        uint8_t bit = 1u << i;
        if (g.flash[i]) --g.flash[i];
        if (!(g.alive & bit)) {
            if (--g.respawn[i] == 0) {
                g.alive |= bit;
                g.flash[i] = 5;
                sound |= REGROW;
            }
        } else if (g.swing == 14 && in_reach(gems[i])) {
            g.freeze = 2;
            sound |= CONTACT;
            g.flash[i] = 4;
            if (g.cracked & bit) {
                g.alive &= ~bit;
                g.respawn[i] = REGROW_TICKS;
                sound |= SHATTER;
            }
            g.cracked ^= bit;
            g.burst = 12;
            g.spark = gems[i];
        }
    }
    return sound;
}

static uint8_t advance(uint8_t pad)
{
    int press = pad & ~g.prev;
    g.prev = pad;
    if (press & DIAGNOSTICS) g.diagnostic ^= 1;
    if (press & PAUSE) g.paused ^= 1;
    // Both the pause and resume edges consume one update.
    if (g.paused || (press & PAUSE)) {
        g.swing_queue = g.dash_queue = 0;
        return 0;
    }
    if (press & ATTACK) g.swing_queue = 4;
    if (press & DASH) g.dash_queue = 4;
    if (g.freeze) {
        --g.freeze;
        return 0;
    }

    ++g.frame;
    if (g.cooldown) --g.cooldown;
    if (g.burst) --g.burst;
    g.trail[1] = g.trail[0];
    g.trail[0] = feet();
    int dir = pad & 15;
    if ((dir & (RIGHT | LEFT)) == (RIGHT | LEFT)) dir &= ~(RIGHT | LEFT);
    if ((dir & (DOWN | UP)) == (DOWN | UP)) dir &= ~(DOWN | UP);
    uint8_t sound = 0;
    if (g.swing > 1) {
        --g.swing;
    } else if (g.dash > 1) {
        --g.dash;
        dir = g.facing;
    } else {
        g.swing = g.dash = 0;
        if (dir) g.facing = dir;
        if (dir & (RIGHT | LEFT)) g.left = !!(dir & LEFT);
        if (g.dash_queue && !g.cooldown) {
            g.dash_queue = 0;
            g.dash = 6;
            g.cooldown = 36;
            dir = g.facing;
            sound |= RUSH;
        } else if (g.swing_queue) {
            g.swing_queue = 0;
            g.swing = 18;
            sound |= SWING;
        }
    }
    // Test the queue before decrementing to allow all four chances.
    if (g.swing_queue) --g.swing_queue;
    if (g.dash_queue) --g.dash_queue;
    if (!g.swing && move(dir) && !g.dash) {
        if (g.stride == 5 || g.stride == 17) sound |= STEP;
        g.stride = g.stride == 24 ? 1 : g.stride + 1;
    } else g.stride = 0;
    return sound | crystals();
}

// Descriptor bit 31 is flip X. The upper word holds flip Y, priority
// and enable. Use two 32-bit writes to avoid 64-bit shifts on RV32.
enum { FLIP_X = 1, FLIP_Y = 2, ABOVE = 4 };
static void sprite(struct GameFrame *out, int n, int x, int y,
                   unsigned image, unsigned bank, unsigned flags)
{
    out->sprites[n][0] = ((unsigned)x & 1023u) | (((unsigned)y & 511u) << 10)
                       | (image << 19) | (bank << 27) | ((flags & FLIP_X) << 31);
    out->sprites[n][1] = 4u | (flags >> 1);
}

static void pose(struct GameFrame *out, int n, int x, int y,
                 unsigned base, unsigned bank, unsigned flip)
{
    for (int q = 0; q < 4; ++q)
        sprite(out, n + q, x + ((q & 1) ? 16 : 0), y + ((q & 2) ? 16 : 0),
               base + (q ^ flip), bank, flip);
}

static int hero_pose(void)
{
    if (g.dash) return 32;
    if (g.swing) return g.swing >= 15 ? 24 : 28;
    if (g.stride) return g.stride <= 6 ? 8 : g.stride <= 12 ? 12 : g.stride <= 18 ? 16 : 20;
    return g.frame & 32 ? 4 : 0;
}

void game_step(uint8_t pad, uint16_t overflow_bcd, struct GameFrame *out)
{
    out->sound = advance(pad);
    struct Point p = feet();
    out->frame = g.frame;
    out->debug0 = p.x | (p.y << 9) | (g.cooldown << 17) | (g.paused << 23)
                | (g.diagnostic << 24) | (g.alive << 25);
    out->debug1 = (g.dash << 5) | g.swing;

    for (int i = 0; i < 64; ++i) out->sprites[i][0] = out->sprites[i][1] = 0;
    if (g.burst) {
        int spread = (13 - g.burst) * 2;
        for (int i = 0; i < 4; ++i)
            sprite(out, i, g.spark.x - 8 + (i & 1 ? spread : -spread),
                   g.spark.y - 16 + (i & 2 ? spread / 2 : -spread),
                   i & 2 ? 45 : 46, 12, ABOVE | (i & 1));
    }
    if (g.swing >= 9 && g.swing <= 14) {
        int x = p.x - 16 + (g.facing & RIGHT ? 14 : g.facing & LEFT ? -14 : 0);
        int y = p.y - 28 + (g.facing & DOWN ? 14 : g.facing & UP ? -14 : 0);
        int arc = diagonal(g.facing) ? 56 : g.facing & (RIGHT | LEFT) ? 48 : 52;
        pose(out, 4, x, y, arc, 12,
             (g.facing & LEFT ? FLIP_X : 0) | (g.facing & DOWN ? FLIP_Y : 0));
    }
    pose(out, 8, p.x - 16, p.y - 30, hero_pose(), 8, g.left);
    for (int i = 0; i < 3; ++i) {
        int x = gems[i].x - 8, y = gems[i].y - 15;
        int active = g.alive & (1 << i);
        int image = !active ? 43 : g.cracked & (1 << i) ? 42 : g.frame & 16 ? 41 : 40;
        sprite(out, 12 + i, x, y, image, g.flash[i] ? 11 : 10, 0);
        if (active) sprite(out, 24 + i, x, y + 7, 44, 12, 0);
    }
    if (g.dash) {
        pose(out, 16, g.trail[0].x - 16, g.trail[0].y - 30, 32, 9, g.left);
        if (g.dash < 6)
            pose(out, 20, g.trail[1].x - 16, g.trail[1].y - 30, 32, 9, g.left);
        sprite(out, 28, g.trail[0].x - 8, g.trail[0].y - 8, 47, 12, 0);
    }
    sprite(out, 27, p.x - 8, p.y - 8, 44, 12, 0);
    for (int i = 0; i < 3; ++i) sprite(out, 30 + i, 5 + 14*i, 4, 60, 13, ABOVE);
    sprite(out, 33, 50, 4, 70 - (g.cooldown + 3) / 4, 13, ABOVE);
    if (g.paused) sprite(out, 34, 152, 8, 71, 13, ABOVE);
    if (g.diagnostic) {
        for (int i = 0; i < 3; ++i) {
            int digit = (overflow_bcd >> (8 - 4*i)) & 15;
            sprite(out, 35 + i, 284 + 8*i, 4, 72 + digit, 13, ABOVE);
        }
    }
}

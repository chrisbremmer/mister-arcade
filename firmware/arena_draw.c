// Trial of the Three Seals. Lower descriptor numbers win, including over
// foreground tiles when the high-priority bit is set.
#include "arena.h"

struct List {
    struct GameFrame *frame;
    unsigned next;
};

static void sprite(struct List *list, int x, int y, unsigned image, unsigned bank, unsigned flip)
{
    uint32_t *slot = list->frame->sprites[list->next++];
    slot[0] = ((unsigned)x & 1023u) | (((unsigned)y & 511u) << 10)
            | (image << 19) | (bank << 27) | (flip << 31);
    slot[1] = 6u | (flip >> 1);
}

static void pose(struct List *list, int x, int y, int base, int bank, int flip)
{
    for (int i = 0; i < 4; ++i)
        sprite(list, x + (i & 1) * 16, y + (i >> 1) * 16, base + (i ^ flip), bank, flip);
}

static void text(struct List *list, int x, int y, const char *line, int bank)
{
    for (; *line; ++line, x += 12)
        if (*line != ' ') sprite(list, x, y, 200 + *line - 'A', bank, 0);
}

static void number(struct List *list, int right, int y, unsigned value, int digits, int bank)
{
    for (int i = 0; i < digits; ++i) {
        right -= 12;
        sprite(list, right, y, 226 + value % 10, bank, 0);
        value /= 10;
    }
}

static void label(struct List *list, int x, int y, int base, int bank)
{
    sprite(list, x, y, base, bank, 0);
    sprite(list, x + 16, y, base + 1, bank, 0);
}

static void select_build(struct List *list)
{
    int hammer = a.build == BELLBREAKER;
    int bank = hammer ? 10 : 12;
    text(list, 94, 28, "EMBER VAULT", 13);
    text(list, 94, 48, "THREE SEALS", 8);
    int offset = (a.frame >> 4) & 1;
    sprite(list, 110 - offset * 2, 92, 252, bank, 1);
    sprite(list, 194 + offset * 2, 92, 252, bank, 0);
    pose(list, 144, 81, (hammer ? 120 : 84) + offset * 4, hammer ? 14 : 8, 0);
    sprite(list, 152, 103, 44, 12, 0);
    text(list, hammer ? 94 : 118, 124, hammer ? "BELLBREAKER" : "ASHSTEP", bank);
    if (a.frame & 128)
        text(list, 88, 146, "A HIT B DASH", 8);
    else
        text(list, hammer ? 76 : 82, 146, hammer ? "HOLD A RELEASE" : "HOLD A FLURRY", 8);
    text(list, 118, 182, "A START", 13);
    label(list, 112, 202, 238, 10);
    number(list, 208, 202, a.best[a.build], 5, 8);
}

static void results(struct List *list)
{
    int won = a.mode == VICTORY;
    text(list, won ? 118 : 124, 32, won ? "VICTORY" : "FALLEN", won ? 13 : 12);
    label(list, 106, 61, 236, 13);
    number(list, 214, 61, a.score, 5, 13);
    label(list, 106, 79, 238, 10);
    number(list, 214, 79, a.best[a.build], 5, 8);
    unsigned seconds = a.ticks / 60;
    label(list, 106, 97, 240, 10);
    number(list, 184, 97, seconds / 60, 2, 8);
    sprite(list, 184, 97, 255, 8, 0);
    number(list, 214, 97, seconds % 60, 2, 8);
    label(list, 106, 115, 242, 10);
    number(list, 214, 115, a.dodges, 3, 8);
    label(list, 106, 133, 244, 10);
    number(list, 214, 133, a.preserved, 1, 8);
    label(list, 106, 151, won && a.hearts == 3 ? 250 : 248, 10);
    for (int i = 0; i < 3; ++i)
        sprite(list, 170 + i*15, 151, i < a.hearts ? 60 : 254, 13, 0);
    text(list, 118, 181, "A RETRY", 13);
    text(list, 112, 201, "B SWITCH", 8);
}

static void hud(struct List *list, unsigned overflow)
{
    for (int i = 0; i < 3; ++i)
        sprite(list, 5 + 14*i, 3, i < a.hearts ? 60 : 254, 13, 0);
    sprite(list, 50, 3, a.paused ? 71 : 70 - (a.cooldown + 3)/4, 13, 0);
    label(list, 130, 3, 246, 13);
    number(list, 178, 3, a.wave, 1, 13);
    if (a.diagnostic) {
        for (int i = 0; i < 3; ++i)
            sprite(list, 284 + 8*i, 4, 72 + ((overflow >> (8 - 4*i)) & 15), 13, 0);
    } else number(list, 314, 3, a.score, 5, 8);
}

static void fight(struct List *list, unsigned overflow)
{
    hud(list, overflow);
    int flash = (a.frame >> 2) & 1;
    int shake = a.shake ? (a.shake & 1 ? 2 : -2) : 0;
    int x = a.x + shake, y = a.y;
    // Budget per scanline below HUD: two shots, four foes, two
    // simultaneous warnings (up to 2 each), hero (2), seal, arc or
    // trail (2) and spark. Ground pips mark the slam radius. The HUD
    // ends at y=18 and can overlap only the tip of an upward slash.
    for (int i = 0; i < MAX_SHOTS; ++i) {
        const struct Shot *s = &a.shots[i];
        if (s->life) sprite(list, s->x - 8, s->y - 13, 180 + flash, 15, 0);
    }
    for (int i = 0; i < MAX_FOES; ++i) {
        const struct Foe *f = &a.foes[i];
        if (f->state == WINDUP || f->state == SLAM) {
            int top = f->y - (f->kind == WARDEN ? 47 : 31);
            sprite(list, f->x - 8, top < 19 ? 19 : top, 184 + flash, 15, 0);
            if (f->kind == WARDEN) {
                for (int side = -1; side <= 1; side += 2) {
                    int image = f->state == SLAM ? 188 + flash : 182 + flash;
                    sprite(list, f->x + side*SLAM_RADIUS - 8, f->y - 8, image, 15, 0);
                    sprite(list, f->x - 8, f->y + side*SLAM_RADIUS - 8, image, 15, 0);
                }
            } else if (f->tx != x || f->ty != y) {
                sprite(list, f->tx - 8, f->ty - 8, 182 + flash, 15, 0);
            }
        }
    }
    int hammer = a.build == BELLBREAKER;
    int body = a.dash ? 8 : a.swing ? (a.swing >= 15 ? 6 : 7) :
               a.charge ? 6 : a.stride ? 2 + ((a.stride - 1)/6 & 3) : (a.frame >> 5) & 1;
    int bank = a.hurt || (a.immune && flash) ? 11 : hammer ? 14 : 8;
    pose(list, x - 16, y - 30, (hammer ? 120 : 84) + body*4, bank, a.left);
    for (int i = 0; i < MAX_FOES; ++i) {
        const struct Foe *f = &a.foes[i];
        if (f->state == EMPTY) continue;
        int fx = f->x - 8 + shake, fy = f->y - 15;
        if (f->state == SPAWN) {
            sprite(list, fx, fy, 182 + flash, 15, 0);
            continue;
        }
        int step = f->state == DYING ? 5 : f->state == WINDUP ? 2 :
                   f->flash || f->state == STAGGER ? 4 :
                   f->state == POUNCE || f->state == SLAM ? 3 : (a.frame >> 3) & 1;
        int color = f->flash && f->state != WINDUP ? 11 : 15;
        if (f->kind == WARDEN) {
            sprite(list, fx, fy - 16, 168 + 2*step, color, f->left);
            sprite(list, fx, fy, 169 + 2*step, color, f->left);
        } else sprite(list, fx, fy, 156 + f->kind*6 + step, color, f->left);
    }
    if (a.seal || a.pulse)
        sprite(list, a.seal_x - 8, a.seal_y - 15, a.seal ? 40 + flash : 188 + flash,
               a.seal ? 10 : 15, 0);
    if (a.swing >= (a.move == FLURRY ? 4 : 9) && a.swing <= 14) {
        int h = a.facing & (LEFT | RIGHT), v = a.facing & (UP | DOWN);
        int dx = !h ? 0 : h == RIGHT ? 15 : -15;
        int dy = !v ? 0 : v == DOWN ? 15 : -15;
        if (a.move == HEAVY)
            pose(list, x - 16, y - 17, 192 + 4*flash, 15, 0);
        else
            pose(list, x - 16 + dx, y - 28 + dy, h && v ? 56 : h ? 48 : 52,
                 hammer || a.move == LUNGE || (a.combo && !flash) ? 10 : 12, (dx < 0) | ((dy > 0) << 1));
    } else if (a.dash)
        pose(list, a.trail_x - 16, a.trail_y - 30, hammer ? 152 : 116, 9, a.left);
    if (a.perfect) sprite(list, x - 8, y - 41, 186 + flash, 15, 0);
    else if (a.burst) sprite(list, a.sx - 8, a.sy - 16, 188 + flash, 15, 0);
    else if (a.powered || a.charge)
        sprite(list, x + (a.left ? -22 : 6), y - 32, 190 + flash,
               a.powered || a.charge >= 24 ? 11 : 15, 0);
}

void arena_draw(struct GameFrame *out, uint16_t overflow_bcd)
{
    struct List list = {out, 0};
    if (a.mode == SELECT_BUILD) select_build(&list);
    else if (a.mode == FIGHT) fight(&list, overflow_bcd);
    else results(&list);
    for (unsigned i = list.next; i < 64; ++i)
        out->sprites[i][0] = out->sprites[i][1] = 0;
}

// Trial of the Three Seals. One immutable controller sample per update.
#include "arena.h"
#include "solid.h"

struct Arena a;

enum { STEP = 1, SWING = 2, CONTACT = 4, RUSH = 8, SHATTER = 16, REGROW = 32 };
static const int hp[] = {9, 12, 36};
static const int windup[] = {24, 36, 48};
static const int reach[] = {64, 116, SLAM_RADIUS};
static const int seals[][2] = {{100,104}, {220,104}, {160,66}};

static int sign(int v) { return (v > 0) - (v < 0); }
static int mag(int v) { return v < 0 ? -v : v; }
static int square(int v) { return v*v; }
static void decay(int *v) { if (*v) --*v; }

static int clear_at(int x, int y)
{
    if (x < 4 || x > 316 || y < 4 || y > 238) return 0;
    int top = (y - 4) / 8 * 40, bottom = (y + 1) / 8 * 40;
    int left = (x - 4) / 8, right = (x + 3) / 8;
    return !(solid[top + left] || solid[top + right] ||
             solid[bottom + left] || solid[bottom + right]);
}

// Segment vs. each pillar using separating axes. Coordinates doubled
// so a rectangle covers exactly the solid pixels, including its edges.
static int path_clear(int x, int y, int tx, int ty, int moving)
{
    int dx = tx-x, dy = ty-y;
    // Moving attacks must fit the same foot probes as clear_at. For the
    // NW pillar that excludes x=53..83, y=95..115. A slash needs only
    // point visibility. Rounding a Q8 trajectory toward its start may
    // clip a corner. Allow extra cross-axis clearance near tangents.
    int width = moving ? 31 : 24, height = moving ? 21 : 16;
    if (x >= 84 && x < 236 && tx >= 84 && tx < 236) return 1;
    for (int i = 0; i < 4; ++i) {
        int px = i & 1 ? 503 : 135, py = i & 2 ? 351 : 207;
        int u = x + tx - px - moving, v = y + ty - py - 3*moving;
        if (mag(u) <= width + mag(dx) && mag(v) <= height + mag(dy) &&
            mag(u*dy - v*dx) <= width*mag(dy) + height*mag(dx) +
            (moving ? 3*(mag(dx) + mag(dy)) : 0)) return 0;
    }
    return 1;
}

static int visible(int x, int y, int tx, int ty)
{
    return path_clear(x,y,tx,ty,0);
}

static void wave(int number)
{
    a.wave = number;
    a.seal = 1;
    a.seal_x = seals[number-1][0];
    a.seal_y = seals[number-1][1];
    a.spawned = 0;
    a.spawn_wait = number == 1 ? 1 : 72;
    a.pulse = 0;
}

static void reset(int mode, int build, int held, int ash, int bell, int diagnostic)
{
    a = (struct Arena){0};
    a.mode = mode;
    a.build = build;
    a.x = 160;
    a.y = 162;
    a.facing = UP;
    a.hearts = 3;
    a.prev = held;
    a.best[0] = ash;
    a.best[1] = bell;
    a.diagnostic = diagnostic;
    wave(1);
}

void game_init(uint8_t held)
{
    reset(SELECT_BUILD, ASHSTEP, held, 0, 0, 0);
}

static void result(int mode)
{
    a.mode = mode;
    if (mode == VICTORY) {
        a.score += 1000 + (a.hearts == 3 ? 1500 : 0);
        if (a.ticks < 9000) a.score += (9000 - a.ticks)/3;
    }
    if (a.score > a.best[a.build]) a.best[a.build] = a.score;
}

static void spawn(struct Foe *f)
{
    static const int gates[][2] = {{160,70}, {58,136}, {262,136}, {160,203}};
    static const int order[3][7] = {
        {HOUND, HOUND, HOUND},
        {SPITTER, HOUND, HOUND, SPITTER, HOUND},
        {WARDEN, HOUND, SPITTER, HOUND, WARDEN, SPITTER, HOUND}
    };
    // Prefer an unoccupied portal far from the player.
    int best = -10000, gate = 0;
    for (int i = 0; i < 4; ++i) {
        int x = gates[i][0], y = gates[i][1];
        int weight = mag(a.x-x) + mag(a.y-y);
        if (weight < 64) weight -= 1000;
        for (int j = 0; j < MAX_FOES; ++j) {
            struct Foe *other = &a.foes[j];
            if (other->state && mag(other->x-x) < 24 && mag(other->y-y) < 24)
                weight -= 300;
        }
        if (weight > best) {
            gate = i;
            best = weight;
        }
    }
    int k = order[a.wave-1][a.spawned++];
    *f = (struct Foe){.x=gates[gate][0], .y=gates[gate][1], .kind=k,
                      .hp=hp[k] + 3*(a.wave-1), .state=SPAWN, .timer=36, .left=gates[gate][0] > a.x};
    // Introduce each new type alone, then bring in pairs in later waves.
    a.spawn_wait = a.wave > 1 && !(a.spawned & 1) ? 60 : 186 - 18*a.wave;
}

static int director(void)
{
    struct Foe *slot = 0;
    int live = 0;
    for (int i = 0; i < MAX_FOES; ++i) {
        if (a.foes[i].state) ++live;
        else if (!slot) slot = &a.foes[i];
    }
    if (a.spawned < 2*a.wave + 1) {
        if (!live && a.spawned && a.spawn_wait > 24) a.spawn_wait = 24;
        decay(&a.spawn_wait);
        if (!a.spawn_wait && slot) spawn(slot);
    } else if (!live) {
        for (int i = 0; i < MAX_SHOTS; ++i) a.shots[i].life = 0;
        a.preserved += a.seal;
        a.score += 500*a.seal;
        if (a.wave == 3) result(VICTORY);
        else wave(a.wave + 1);
        return REGROW;
    }
    return 0;
}

// Q8 remainders preserve the M2 diagonal speeds and wall sliding.
static int walk(int dir, int fast)
{
    int dx = !!(dir & RIGHT) - !!(dir & LEFT);
    int dy = !!(dir & DOWN) - !!(dir & UP);
    int speed = dx && dy ? (fast ? 1086 : 272) : (fast ? 1536 : 384);
    int x = a.x, y = a.y;
    int fx = x*256 + a.rx + dx*speed, fy = y*256 + a.ry + dy*speed;
    if (dx && clear_at(fx/256, y)) {
        a.x = fx/256;
        a.rx = fx%256;
    }
    if (dy && clear_at(a.x, fy/256)) {
        a.y = fy/256;
        a.ry = fy%256;
    }
    return x != a.x || y != a.y;
}

static int in_arc(int x, int y)
{
    int dx = x-a.x, dy = y-a.y;
    if (a.move == HEAVY)
        return square(dx) + square(dy) <= square(36) && visible(a.x,a.y,x,y);
    int across = a.build == BELLBREAKER ? 26 : 17;
    int fwd = (a.facing & LEFT ? -dx : dx), side = (a.facing & UP ? -dy : dy);
    int rear = a.move == LUNGE ? 24 : 0;
    int reach_px = 36;
    if (!(a.facing & (LEFT|RIGHT))) {
        fwd = side;
        side = dx;
    } else if (a.facing & (UP|DOWN)) {
        int along = fwd + side;
        side = fwd - side;
        fwd = along;
        across = a.build == BELLBREAKER ? 37 : 24;
        rear = a.move == LUNGE ? 34 : 0;
        reach_px = 51;
    }
    return fwd >= -rear && fwd <= reach_px && mag(side) <= across && visible(a.x,a.y,x,y);
}

static int strike(void)
{
    int seal = a.seal && in_arc(a.seal_x,a.seal_y);
    int sound = 0;
    if (seal) {
        a.seal = 0;
        a.pulse = 30;
        a.sx = a.seal_x;
        a.sy = a.seal_y;
        sound = SHATTER;
    }
    int damage = a.move == HEAVY ? 9 : a.move == LUNGE ? 10 : a.move == FLURRY ? 2 :
                 a.build == ASHSTEP ? 3 : 4;
    for (int i = 0; i < MAX_FOES; ++i) {
        struct Foe *f = &a.foes[i];
        if (f->state < HUNT || f->state >= DYING) continue;
        int hit = in_arc(f->x,f->y);
        if (hit) {
            a.sx = f->x;
            a.sy = f->y;
            f->flash = 4;
            sound |= CONTACT;
            f->hp -= damage;
            if (f->hp <= 0) {
                ++a.kills;
                a.score += f->kind == WARDEN ? 300 : f->kind == HOUND ? 100 : 150;
                f->state = DYING;
                f->timer = 12;
                sound |= SHATTER;
                continue;
            }
        }
        if (seal || (hit && a.move == HEAVY)) {
            f->state = STAGGER;
            f->timer = seal ? 45 : 24;
        }
    }
    if (sound) {
        a.connected = 1;
        a.burst = 8;
        a.freeze = a.move == HEAVY ? 4 : 2;
        if (a.freeze == 4 || seal) a.shake = 4;
    }
    return sound;
}

static int player(int pad)
{
    int dir = pad & 15;
    if ((dir & 3) == 3) dir &= ~3;
    if ((dir & 12) == 12) dir &= ~12;
    a.trail_x = a.x;
    a.trail_y = a.y;
    decay(&a.cooldown);
    decay(&a.dash);
    decay(&a.swing);
    decay(&a.immune);
    decay(&a.hurt);
    decay(&a.powered);
    decay(&a.perfect);
    decay(&a.burst);
    decay(&a.shake);
    decay(&a.pulse);
    int sound = 0;
    if (!a.dash && a.dash_queue && !a.cooldown &&
        (!a.swing || (a.connected && a.move != FLURRY))) {
        a.dash_queue = a.swing = a.charge = 0;
        a.dash = 6;
        a.cooldown = 36;
        if (dir) a.facing = dir;
        sound |= RUSH;
    }
    if (!a.swing && !a.dash) {
        if (dir) a.facing = dir;
        // A new press while fully charged proves a release occurred
        // during hitstop, even if the button is held at resume.
        int follow = a.charge == 24 && (!(pad & ATTACK) || a.swing_queue);
        int flurry = a.build == ASHSTEP && a.charge == 18 && (pad & ATTACK);
        if (!(pad & ATTACK)) a.charge = 0;
        if (follow || flurry || a.swing_queue) {
            a.move = follow ? HEAVY : flurry ? FLURRY : a.powered ? LUNGE : LIGHT;
            a.swing = flurry ? 14 : 18;
            a.combo ^= 1;
            a.swing_queue = a.connected = a.powered = a.charge = 0;
            sound |= SWING;
        }
    }
    if (a.facing & 3) a.left = !!(a.facing & LEFT);
    if (!(pad & ATTACK)) a.charge = 0;
    else if (a.move == LIGHT && a.charge < 24 && (a.charge || a.swing == 18))
        ++a.charge;
    decay(&a.swing_queue);
    decay(&a.dash_queue);
    if (a.dash || (a.move == LUNGE && a.swing > 14)) {
        walk(a.facing,1);
        a.stride = 0;
    } else if (!a.swing && walk(dir,0)) {
        if (a.stride == 5 || a.stride == 17) sound |= STEP;
        a.stride = a.stride == 24 ? 1 : a.stride + 1;
    } else a.stride = 0;
    if (a.swing == 14 || (a.move == FLURRY && (a.swing == 10 || a.swing == 6)))
        sound |= strike();
    return sound;
}

// Keep Q8 for straight locked trajectories. The larger axis advances
// exactly speed pixels per tick, including when attacking at close range.
static void aim(struct Foe *f, int speed)
{
    int x = f->tx-f->x, y = f->ty-f->y;
    int length = mag(x) > mag(y) ? mag(x) : mag(y);
    if (!length) {
        length = 1;
        x = f->left ? -1 : 1;
    }
    f->rx = f->ry = 0;
    f->dx = x*speed*256/length;
    f->dy = y*speed*256/length;
}

static int danger(void)
{
    if (a.dash) {
        // At most one award per dash, even in overlapping attacks.
        if (a.dash >= 4 && !a.perfect) {
            if (a.dodges < 999) ++a.dodges;
            a.perfect = 16;
            if (a.build == ASHSTEP) a.powered = 60;
            return REGROW | CONTACT;
        }
    } else if (!a.immune) {
        --a.hearts;
        a.immune = 60;
        a.hurt = 9;
        a.shake = 4;
        if (a.freeze < 2) a.freeze = 2;
        if (!a.hearts) result(DEFEAT);
        return CONTACT | RUSH;
    }
    return 0;
}

static int shots(void)
{
    int sound = 0;
    for (int i = 0; i < MAX_SHOTS; ++i) {
        struct Shot *s = &a.shots[i];
        if (!s->life) continue;
        --s->life;
        s->rx += s->dx;
        s->ry += s->dy;
        int x = s->x + s->rx/256, y = s->y + s->ry/256;
        s->rx %= 256;
        s->ry %= 256;
        // At point-blank range the first step can cross the outer wall.
        // Resolve contact at the last valid position before expiring.
        if (clear_at(x,y)) {
            s->x = x;
            s->y = y;
        } else s->life = 0;
        if (square(s->x-a.x) + square(s->y-a.y) <= square(9)) {
            s->life = 0;
            sound |= danger();
        }
    }
    return sound;
}

static void fire(struct Foe *f)
{
    aim(f,2);
    for (int i = 0; i < MAX_SHOTS; ++i) {
        if (a.shots[i].life) continue;
        a.shots[i] = (struct Shot){.x=f->x, .y=f->y, .life=128, .dx=f->dx, .dy=f->dy};
        break;
    }
    f->state = RECOVER;
    f->timer = 72;
}

// Chase along each free axis. At a pillar face, slide to the edge on
// the target side. Force the detour until clear, even for aligned goals.
static void pursue(struct Foe *f, int retreat)
{
    int dx = sign(a.x-f->x), dy = sign(a.y-f->y);
    if (retreat) {
        dx = -dx;
        dy = -dy;
    }
    int x = f->x, y = f->y;
    if (dx && !clear_at(x+dx,y)) {
        dx = 0;
        if (!retreat) dy = a.y < (y < 136 ? 104 : 176) ? -1 : 1;
    }
    if (dy && !clear_at(x+dx,y+dy)) {
        dy = 0;
        if (!retreat) dx = a.x < (x < 160 ? 68 : 252) ? -1 : 1;
    }
    if (dx && clear_at(x+dx,y)) f->x += dx;
    if (dy) f->y += dy;
}

static int hunt(struct Foe *f, int *commits, int *reserved)
{
    int dx = a.x-f->x, dy = a.y-f->y;
    int range = square(dx)+square(dy);
    if (dx) f->left = dx < 0;
    int covered = range <= square(reach[f->kind]) &&
                  path_clear(f->x,f->y,a.x,a.y,f->kind != WARDEN);
    if (covered && !a.attack_wait && *commits < 2 &&
        (f->kind != SPITTER || *reserved < MAX_SHOTS)) {
        f->state = WINDUP;
        f->timer = windup[f->kind];
        f->tx = a.x;
        f->ty = a.y;
        ++*commits;
        if (f->kind == SPITTER) ++*reserved;
        // Leave at least 18 ticks between impacts even when a long
        // windup is followed by the fastest possible attack.
        a.attack_wait = f->timer - 6;
        return REGROW;
    }
    if (!covered || (f->kind == SPITTER && range < square(52))) {
        if (f->kind == HOUND || !(a.frame & 1)) pursue(f,covered);
    }
    return 0;
}

static int enemies(void)
{
    int sound = 0, commits = 0, reserved = 0;
    decay(&a.attack_wait);
    for (int i = 0; i < MAX_SHOTS; ++i) reserved += !!a.shots[i].life;
    for (int i = 0; i < MAX_FOES; ++i) {
        struct Foe *f = &a.foes[i];
        commits += f->state >= WINDUP && f->state <= SLAM;
        reserved += f->kind == SPITTER && f->state == WINDUP;
    }
    for (int i = 0; i < MAX_FOES; ++i) {
        struct Foe *f = &a.foes[i];
        if (!f->state) continue;
        decay(&f->flash);
        decay(&f->timer);
        if (f->state == HUNT) {
            sound |= hunt(f,&commits,&reserved);
            continue;
        }
        if (f->state == WINDUP && !f->timer) {
            if (f->kind == HOUND) {
                aim(f,4);
                f->state = POUNCE;
                f->timer = 18;
                sound |= RUSH;
            } else if (f->kind == SPITTER) {
                fire(f);
                sound |= SWING;
            } else {
                f->state = SLAM;
                f->timer = 6;
                if (square(a.x-f->x) + square(a.y-f->y) <= square(SLAM_RADIUS) &&
                    visible(a.x,a.y,f->x,f->y)) sound |= danger();
                sound |= CONTACT;
                a.shake = 4;
            }
        }
        if (f->state == POUNCE && f->timer) {
            f->rx += f->dx;
            f->ry += f->dy;
            int x = f->x + f->rx/256, y = f->y + f->ry/256;
            f->rx %= 256;
            f->ry %= 256;
            if (clear_at(x,y)) {
                f->x = x;
                f->y = y;
            } else f->timer = 0;
            if (square(a.x-f->x) + square(a.y-f->y) <= square(12)) {
                sound |= danger();
                // A bite ends on contact, even if the player evaded it.
                f->state = RECOVER;
                f->timer = 42;
            }
        }
        if (!f->timer) {
            if (f->state == POUNCE || f->state == SLAM) {
                f->state = RECOVER;
                f->timer = f->kind == WARDEN ? 66 : 42;
            } else f->state = f->state == DYING ? EMPTY : HUNT;
        }
    }
    return sound;
}

static int advance(int pad)
{
    int press = pad & ~a.prev;
    a.prev = pad;
    if (press & DIAGNOSTICS) a.diagnostic ^= 1;
    if (a.mode != FIGHT) {
        a.frame = (a.frame + 1) & 65535;
        if (a.mode == SELECT_BUILD) {
            if (press & (LEFT|RIGHT)) a.build ^= 1;
        } else if (press & DASH) {
            reset(SELECT_BUILD,a.build,pad,a.best[0],a.best[1],a.diagnostic);
            return STEP;
        }
        if (press & ATTACK) {
            reset(FIGHT,a.build,pad,a.best[0],a.best[1],a.diagnostic);
            return REGROW;
        }
        return (press & (LEFT|RIGHT)) && a.mode == SELECT_BUILD ? STEP : 0;
    }
    if (press & PAUSE) a.paused ^= 1;
    if (a.paused || (press & PAUSE)) {
        if (!(pad & ATTACK)) a.charge = 0;
        a.dash_queue = a.swing_queue = 0;
        return 0;
    }
    if (press & ATTACK) a.swing_queue = 4;
    if (press & DASH) a.dash_queue = 4;
    if (a.ticks < 59999) ++a.ticks;
    if (a.freeze) {
        // A partial hold must be continuous to charge or start a flurry.
        if (!(pad & ATTACK) && a.charge < 24) a.charge = 0;
        --a.freeze;
        return 0;
    }
    a.frame = (a.frame + 1) & 65535;
    int sound = player(pad);
    sound |= shots();
    sound |= enemies();
    if (a.mode == FIGHT) sound |= director();
    return sound;
}

void game_step(uint8_t pad, uint16_t overflow_bcd, struct GameFrame *out)
{
    out->sound = advance(pad);
    out->frame = a.frame;
    out->debug0 = a.x | (a.y << 9) | (a.cooldown << 17) | (a.paused << 23)
                | (a.diagnostic << 24) | (a.hearts << 25);
    out->debug1 = (a.dash << 5) | a.swing;
    arena_draw(out, overflow_bcd);
}

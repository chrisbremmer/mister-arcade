// Exercise controller updates plus exact combat boundaries that would be
// difficult to reproduce by steering several independent attackers.
#include <assert.h>
#include <stdio.h>
#include "../firmware/arena.c"

void arena_draw(struct GameFrame *out, uint16_t overflow_bcd)
{
    (void)out;
    (void)overflow_bcd;
}

static unsigned step(int pad)
{
    struct GameFrame f;
    game_step(pad,0,&f);
    assert(f.frame == a.frame && (int)(f.debug0 >> 25) == a.hearts);
    return f.sound;
}

static void run(int count, int pad)
{
    while (count--) step(pad);
}

static void begin(int build)
{
    game_init(ATTACK);
    step(ATTACK);
    assert(a.mode == SELECT_BUILD);
    step(build == BELLBREAKER ? RIGHT : 0);
    step(ATTACK);
    assert(a.mode == FIGHT && a.build == build && a.hearts == 3);
    a.spawn_wait = 900;
    step(0);
}

static struct Foe *foe(int kind, int x, int y, int state, int timer)
{
    struct Foe *f = &a.foes[0];
    *f = (struct Foe){.kind=kind, .x=x, .y=y, .tx=a.x, .ty=a.y,
                      .hp=hp[kind], .state=state, .timer=timer};
    return f;
}

static void controls(void)
{
    begin(ASHSTEP);
    run(6,DASH|RIGHT);
    assert(a.x == 196 && a.dash == 1);
    step(0);
    assert(a.dash == 0 && a.cooldown == 30);
    run(26,0);
    step(DASH|LEFT);
    run(3,LEFT);
    assert(a.dash == 6 && a.x == 185); // fourth queue opportunity
    step(PAUSE);
    int frame = a.frame, ticks = a.ticks, x = a.x;
    run(60,ATTACK);
    step(PAUSE);
    assert(!a.paused && a.frame == frame && a.ticks == ticks && a.x == x);
    run(8,0);
    assert(!a.swing);

    begin(ASHSTEP);
    struct Foe *f = foe(HOUND,160,126,RECOVER,60);
    run(4,ATTACK);
    assert(f->hp == hp[HOUND]);
    assert(step(ATTACK) & CONTACT);
    assert(a.freeze == 2 && f->hp == 6);
    int timer = f->timer;
    step(DASH);
    step(0);
    assert(!a.freeze && f->timer == timer && a.swing == 14);
    step(RIGHT);
    assert(!a.swing && a.dash == 6 && a.x == 166);
    begin(ASHSTEP);
    f = foe(HOUND,160,125,RECOVER,60);
    run(5,ATTACK);
    step(DASH);
    assert(f->hp == hp[HOUND] && !a.dash && a.swing == 13);
}

static void builds(void)
{
    begin(ASHSTEP);
    struct Foe *f = foe(HOUND,160,142,RECOVER,60);
    run(34,ATTACK);
    assert(f->state == DYING && a.kills == 1 && a.move == FLURRY);
    run(30,ATTACK);
    assert(!a.swing && a.kills == 1);

    begin(BELLBREAKER);
    run(23,ATTACK);
    step(0);
    assert(!a.charge && !a.swing);
    run(24,ATTACK);
    f = foe(WARDEN,160,192,WINDUP,8);
    run(5,0);
    assert(a.move == HEAVY && a.freeze == 4);
    assert(f->hp == hp[WARDEN]-9 && f->state == STAGGER);
    run(20,0);
    assert(a.hearts == 3);

    // Releasing while paused consumes the charge. Holding across both
    // edges keeps it available for a deliberate release during play.
    for (int hold = 0; hold <= ATTACK; hold += ATTACK) {
        begin(BELLBREAKER);
        run(24,ATTACK);
        step(PAUSE | ATTACK);
        step(hold);
        step(PAUSE | hold);
        step(0);
        assert(a.swing == (hold ? 18 : 0));
    }

    // Releasing and pressing again entirely in hitstop still discharges.
    begin(BELLBREAKER);
    run(24,ATTACK);
    a.freeze = 2;
    step(0);
    run(2,ATTACK);
    assert(a.move == HEAVY && a.swing == 18);
    begin(ASHSTEP);
    run(15,ATTACK);
    a.freeze = 2;
    step(0);
    run(5,ATTACK);
    assert(a.move == LIGHT);

    // Perfect evade through a projectile, followed by a piercing strike.
    begin(ASHSTEP);
    a.shots[0] = (struct Shot){.x=160,.y=148,.life=5,.dy=512};
    step(DASH);
    assert(a.powered == 60 && a.dodges == 1 && !a.shots[0].life);
    run(5,0);
    f = foe(HOUND,160,120,RECOVER,60);
    run(5,ATTACK);
    assert(!a.powered && a.move == LUNGE && a.y == 102 && f->state == DYING);
}

static void threats(void)
{
    for (int tick = 1; tick <= 7; ++tick) {
        begin(ASHSTEP);
        foe(WARDEN,160,151,WINDUP,tick);
        run(tick,DASH|DOWN);
        assert(a.dodges == (tick <= 3));
        assert(a.hearts == 3); // out of range after the dash
    }
    begin(BELLBREAKER);
    foe(WARDEN,160,180,WINDUP,1);
    a.foes[1] = a.foes[0];
    step(DASH|DOWN);
    assert(a.dodges == 1 && !a.powered && a.hearts == 3);

    begin(ASHSTEP);
    foe(WARDEN,160,180,WINDUP,1);
    a.foes[1] = a.foes[0];
    step(0);
    assert(a.hearts == 2 && a.immune == 60);
    run(2+58,0);
    foe(WARDEN,160,180,WINDUP,1);
    step(0);
    assert(a.hearts == 2 && a.immune == 1);
    foe(WARDEN,160,180,WINDUP,1);
    step(0);
    assert(a.hearts == 1);

    for (int kind = HOUND; kind <= WARDEN; ++kind) {
        begin(ASHSTEP);
        struct Foe *f = foe(kind,160,140,HUNT,0);
        step(0);
        assert(f->state == WINDUP && f->timer == windup[kind]);
        run(windup[kind]-1,RIGHT);
        assert(f->state == WINDUP && f->tx == 160 && f->ty == 162);
        run(50,RIGHT);
        assert(a.hearts == 3);
    }
    begin(ASHSTEP);
    struct Foe *f = foe(HOUND,160,140,HUNT,0);
    run(40,0);
    assert(a.hearts == 2 && f->state == RECOVER);
    step(DASH);
    assert(!a.dodges); // the same bite cannot grant a dodge
}

static void test_seals(void)
{
    for (int number = 1; number <= 3; ++number) {
        begin(ASHSTEP);
        wave(number);
        a.x = a.seal_x;
        a.y = a.seal_y + 25;
        struct Foe *f = foe(SPITTER,160,200,WINDUP,6);
        run(5,ATTACK);
        assert(!a.seal && a.pulse && f->state == STAGGER);
        run(30,0);
        assert(!a.shots[0].life);
    }
    begin(BELLBREAKER);
    for (int number = 1; number <= 3; ++number) {
        assert(a.wave == number && a.seal);
        a.spawned = 2*number + 1;
        step(0);
        assert(a.preserved == number);
    }
    assert(a.mode == VICTORY && a.score == 4000 + (9000-a.ticks)/3);
    int best = a.score;
    step(ATTACK);
    assert(a.best[BELLBREAKER] == best && a.score == 0 && a.mode == FIGHT);
    run(1800,0);
    assert(a.mode == DEFEAT);
    step(DASH);
    assert(a.mode == SELECT_BUILD && a.best[BELLBREAKER] == best);
    step(LEFT);
    step(ATTACK);
    assert(a.mode == FIGHT && a.build == ASHSTEP && !a.best[ASHSTEP]);
    game_init(0);
    assert(!a.best[BELLBREAKER]);
}

static void pillars(void)
{
    begin(ASHSTEP);
    for (int x = 44; x <= 276; ++x)
        for (int y = 60; y <= 214; ++y)
            assert(visible(x,y,x,y) == !solid[(y/8)*40 + x/8]);
    a.x = 68;
    a.y = 120;
    struct Foe *f = foe(HOUND,68,92,RECOVER,60);
    run(5,ATTACK);
    assert(f->hp == hp[HOUND]);
    a.shots[0] = (struct Shot){.x=68,.y=92,.life=64,.dy=512};
    run(12,0);
    assert(a.hearts == 3 && !a.shots[0].life);
    run(6,DASH|UP);
    assert(a.y == 120);

    // At the bottom corner a clear center line does not guarantee that
    // an eight-pixel body or bolt can follow it. Do not loop in place.
    game_init(0);
    step(ATTACK);
    run(72,LEFT);
    run(31,UP);
    assert(a.x == 52 && a.y == 115);
    run(900,0);
    assert(a.mode == DEFEAT);
    for (int kind = HOUND; kind <= SPITTER; ++kind) {
        begin(ASHSTEP);
        a.x = 52;
        a.y = 115;
        f = foe(kind,84,115,HUNT,0);
        run(250,0);
        assert(a.hearts < 3);
    }

    for (int kind = HOUND; kind <= SPITTER; ++kind) {
        begin(ASHSTEP);
        a.x = 44;
        a.y = 74;
        foe(kind,45,73,HUNT,0);
        run(60,0);
        assert(a.hearts == 2);
    }
    game_init(0);
    step(0);
    step(ATTACK);
    step(0);
    for (int i = 0; i < 1000 && a.mode == FIGHT; ++i)
        step(DOWN | LEFT | (i%30 ? 0 : ATTACK) | (i%36 ? 0 : DASH));
    run(900,0);
    assert(a.mode == DEFEAT);

    // Static goals on both sides of every pillar, including aligned
    // and tangent approaches. Require a clear route to slam range.
    for (int x = 44; x <= 276; x += 8)
        for (int y = 60; y <= 214; y += 8) {
            if (!clear_at(x,y)) continue;
            for (int tx = 44; tx <= 276; tx += 8)
                for (int ty = 60; ty <= 214; ty += 8) {
                    if (!clear_at(tx,ty) || visible(x,y,tx,ty)) continue;
                    a.x = tx;
                    a.y = ty;
                    f->x = x;
                    f->y = y;
                    for (int i = 0; !visible(f->x,f->y,tx,ty) ||
                         square(tx-f->x)+square(ty-f->y) > square(SLAM_RADIUS); ++i) {
                        assert(i < 300);
                        pursue(f,0);
                        assert(clear_at(f->x,f->y));
                    }
                }
        }
}

static void fuzz(void)
{
    uint32_t seed = 0x7713;
    game_init(0);
    for (int i = 0; i < 100000; ++i) {
        seed = seed*1664525u + 1013904223u;
        step((seed >> 24) & 63);
        assert(clear_at(a.x,a.y) && a.hearts >= 0 && a.hearts <= 3);
        assert(a.wave >= 1 && a.wave <= 3 && a.spawned <= 2*a.wave+1);
        assert(a.cooldown <= 36 && a.dash <= 6 && a.swing <= 18 && a.charge <= 24);
        assert(!a.swing || !a.dash);
        int threats = 0, shots_live = 0;
        for (int j = 0; j < MAX_FOES; ++j) {
            struct Foe *f = &a.foes[j];
            if (f->state) assert(clear_at(f->x,f->y));
            threats += f->state >= WINDUP && f->state <= SLAM;
            shots_live += f->kind == SPITTER && f->state == WINDUP;
        }
        for (int j = 0; j < MAX_SHOTS; ++j)
            shots_live += !!a.shots[j].life;
        assert(threats <= 2 && shots_live <= 2);
    }
}

int main(void)
{
    controls();
    builds();
    threats();
    test_seals();
    pillars();
    fuzz();
    puts("Arena boundary, navigation and 100000 seeded controller updates passed");
}

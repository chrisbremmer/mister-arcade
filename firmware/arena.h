#ifndef VAULT_ARENA_H
#define VAULT_ARENA_H

#include "game.h"

// All visible coordinates are whole pixels at the feet, as in M2.
enum { RIGHT = 1, LEFT = 2, DOWN = 4, UP = 8, ATTACK = 16, DASH = 32,
       PAUSE = 64, DIAGNOSTICS = 128 };
enum { SELECT_BUILD, FIGHT, VICTORY, DEFEAT };
enum { ASHSTEP, BELLBREAKER };
enum { HOUND, SPITTER, WARDEN };
enum { EMPTY, SPAWN, HUNT, WINDUP, POUNCE, SLAM, RECOVER, STAGGER, DYING };
enum { LIGHT, FLURRY, LUNGE, HEAVY };
enum { MAX_FOES = 4, MAX_SHOTS = 2, SLAM_RADIUS = 32 };
struct Foe {
    int x, y, tx, ty; // Locked aim at WINDUP, POUNCE or SLAM
    int kind, state, timer, hp, flash, left;
    int dx, dy, rx, ry;
};
struct Shot {
    int x, y, life, dx, dy, rx, ry;
};
struct Arena {
    int mode, build, paused, diagnostic, prev;
    int x, y, facing, left, stride, hearts, hurt, immune;
    int swing, move, dash, cooldown, charge, powered, perfect, combo;
    // swing counts down. Arc visible on 14..9. move identifies attack.
    // charge 0..24, powered 0..60, perfect counts down on successful evade.
    int freeze, burst, sx, sy, shake, trail_x, trail_y;
    int wave, seal, seal_x, seal_y, preserved, pulse;
    // wave 1..3, seal nonzero while available, pulse counts down after use.
    int frame, ticks, score, best[2], dodges, kills, spawned, spawn_wait;
    // ticks counts unpaused gameplay frames. frame drives animation.
    struct Foe foes[MAX_FOES];
    struct Shot shots[MAX_SHOTS];
    int rx, ry, swing_queue, dash_queue, connected, attack_wait;
};
extern struct Arena a;
void arena_draw(struct GameFrame *out, uint16_t overflow_bcd);
#endif

// Run immutable controller recordings through the production renderer.
// No state injection except for the deliberately adversarial row below.
#include "arena.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static int max_slots, max_line, fight_slots;
static struct GameFrame frame;

static int occupancy(void)
{
    int rows[240] = {0}, peak = 0, count = 0;
    for (int i = 0; i < 64; ++i) {
        const uint32_t *d = frame.sprites[i];
        if (!(d[1] & 4)) continue;
        ++count;
        int y = (int)(((d[0] >> 10) & 511) ^ 256) - 256;
        for (int row = y; row < y+16 && row < 240; ++row)
            if (row >= 0 && ++rows[row] > peak) peak = rows[row];
    }
    assert(peak <= 16);
    if (a.mode == FIGHT && count > fight_slots) fight_slots = count;
    if (count > max_slots) max_slots = count;
    if (peak > max_line) max_line = peak;
    return peak;
}

static void pileup(void)
{
    game_init(0);
    a.mode = FIGHT;
    a.x = a.y = 104;
    a.facing = RIGHT;
    a.swing = 14;
    a.burst = 4;
    a.sx = 145;
    a.sy = 104;
    for (int i = 0; i < MAX_FOES; ++i)
        a.foes[i] = (struct Foe){.x = 120 + 32*i, .y = 104, .kind = WARDEN,
                                 .state = i < 2 ? WINDUP : HUNT};
    for (int i = 0; i < MAX_SHOTS; ++i)
        a.shots[i] = (struct Shot){.x = 90 + 150*i, .y = 104, .life = 20};
    arena_draw(&frame,0);
    assert(occupancy() == 16);
}

// Replay the same opening, then evade without attacking so all four
// slots fill. The ordinary victory routes dispatch enemies too quickly.
static void crowd(FILE *inputs)
{
    rewind(inputs);
    game_init(0);
    int pad;
    while (a.wave != 3) {
        assert(fscanf(inputs,"%d",&pad) == 1);
        game_step(pad,0,&frame);
    }
    uint32_t seed = 2;
    int direction = 0, full = 0;
    for (int i = 0; i < 950 && a.mode == FIGHT; ++i) {
        seed = 1664525u*seed + 1013904223u;
        if (i%24 == 0) direction = seed >> 28;
        game_step(direction | (i%39 == 33 ? DASH : 0),0,&frame);
        occupancy();
        int live = 0;
        for (int j = 0; j < MAX_FOES; ++j) live += !!a.foes[j].state;
        full += live == 4 && a.mode == FIGHT;
    }
    printf("Crowded wave: %d full updates, peaks %d active slots, %d/line\n",
           full,fight_slots,max_line);
    assert(full >= 500 && fight_slots <= 48 && max_line <= 14);
}

int main(int argc, char **argv)
{
    assert(argc == 3);
    FILE *inputs = fopen(argv[1], "r");
    assert(inputs);
    int build = atoi(argv[2]), lost = 0, retry = 0, paused = 0;
    int attacks = 0, pad, sounds = 0, updates = 0, peak_foes = 0;
    game_init(0);
    while (fscanf(inputs,"%d",&pad) == 1) {
        assert(pad >= 0 && pad <= 255);
        game_step(pad,0,&frame);
        occupancy();
        sounds |= frame.sound;
        ++updates;
        if (a.mode == DEFEAT) lost = 1;
        if (lost && a.mode == FIGHT) retry = 1;
        if (retry) assert(a.hearts == 3);
        if (a.paused) paused = 1;
        if (a.swing == 14) attacks |= 1 << a.move;
        int foes = 0;
        for (int i = 0; i < MAX_FOES; ++i) foes += !!a.foes[i].state;
        if (foes > peak_foes) peak_foes = foes;
    }
    assert(feof(inputs) && !ferror(inputs));
    printf("build %d: %d updates, %d clear ticks, %d kills, %d dodges, %d seals, "
           "%d points, moves %x, peaks %d foes, %d active slots, %d including menus, %d/line\n",
           build,updates,a.ticks,a.kills,a.dodges,a.preserved,a.score,attacks,
           peak_foes,fight_slots,max_slots,max_line);
    assert(lost && retry && paused && a.mode == VICTORY && a.hearts == 3);
    assert(a.build == build && a.kills == 15 && a.dodges > 0 && sounds == 63);
    assert(attacks == (build == ASHSTEP ? 7 : 9));
    assert(a.best[build] == a.score && !a.best[!build]);
    assert(fight_slots <= 48 && max_line <= 14);
    crowd(inputs);
    fclose(inputs);
    game_init(0);
    game_step(ATTACK,0,&frame);
    for (int i = 0; i < 68; ++i) game_step(UP,0,&frame);
    for (int i = 0; i < 5; ++i) game_step(UP|ATTACK,0,&frame);
    game_step(PAUSE,0,&frame);
    assert(a.paused && occupancy() <= 14);
    pileup();
}

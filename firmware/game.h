#ifndef VAULT_GAME_H
#define VAULT_GAME_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// A complete logical update, independent of CPU, bus and simulator timing.
// Each slot has the low 32 and high 3 bits of one hardware descriptor.
struct GameFrame {
    uint32_t sprites[64][2];
    uint32_t debug0, debug1;
    uint16_t frame;
    uint8_t sound;
};

// Suppress button edges already held at reset. One step per sampled frame.
void game_init(uint8_t held);
void game_step(uint8_t pad, uint16_t overflow_bcd, struct GameFrame *out);

#ifdef __cplusplus
}
#endif
#endif

#pragma once
#include <stdint.h>

// Arcade ABI v1. Only the target adapter touches these registers.
enum {
    ABI_VERSION = 0, FRAME_ID = 4, INPUT = 8, OVERFLOW_BCD = 12,
    CYCLE_COUNT = 16, STATUS = 20, FAULT = 24, ARM = 28,
    VIDEO_FRAME = 32, AUDIO_EVENTS = 36, DEBUG0 = 40, DEBUG1 = 44,
    FRAME_COMMIT = 48, SPRITES = 0x1000
};
static inline volatile uint32_t *arcade_reg(unsigned offset) {
    return (volatile uint32_t *)(uintptr_t)(0x10000000u + offset);
}
static inline unsigned arcade_read(unsigned offset) {
    return *arcade_reg(offset);
}
static inline void arcade_write(unsigned offset, uint32_t value) {
    *arcade_reg(offset) = value;
}
static inline unsigned arcade_wait_frame(unsigned previous) {
    unsigned id;
    do { id = arcade_read(FRAME_ID); } while (id == previous);
    return id;
}
static inline void arcade_submit(unsigned id, unsigned frame, unsigned sound,
                                 uint32_t debug0, uint32_t debug1,
                                 const uint32_t sprites[64][2]) {
    arcade_write(VIDEO_FRAME, frame);
    arcade_write(AUDIO_EVENTS, sound);
    arcade_write(DEBUG0, debug0);
    arcade_write(DEBUG1, debug1);
    for (unsigned i = 0; i < 64; ++i) {
        arcade_write(SPRITES + i*8, sprites[i][0]);
        arcade_write(SPRITES + i*8 + 4, sprites[i][1]);
    }
    arcade_write(FRAME_COMMIT, id);
}

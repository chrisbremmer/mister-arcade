// Test image. The pad selects one malformed transaction or a control frame.
// Valid output exercises all 35 descriptor bits, the stage registers and
// input latching. The testbench independently checks the resulting pins.
#include "arcade.h"

int main(void)
{
    arcade_write(ARM, 1);
    unsigned id = 0;
    for (;;) {
        id = arcade_wait_frame(id);
        unsigned test = arcade_read(INPUT);
        if (test == 11) continue; // Miss the deadline entirely.

        arcade_write(DEBUG1, arcade_read(OVERFLOW_BCD));
        arcade_write(DEBUG0, arcade_read(STATUS));
        arcade_write(VIDEO_FRAME, test == 1 ? 0x10000 : 7);
        arcade_write(AUDIO_EVENTS, test == 2 ? 64 : 63);
        if (test == 3) arcade_write(VIDEO_FRAME, 7); // Duplicate field.
        for (unsigned i = 0; i < (test == 4 ? 63u : 64u); ++i) {
            arcade_write(SPRITES + i*8, 0x7e001234u + i);
            // Duplicate low word or set a reserved high bit.
            arcade_write(SPRITES + i*8 + (test == 5 ? 0 : 4), test == 6 ? 8 : i%8);
        }
        arcade_write(FRAME_COMMIT, test == 7 ? id - 1 : id);
        if (test == 8) arcade_write(FRAME_COMMIT, id);
        if (test == 9) arcade_write(SPRITES, 123);
        if (test == 10) {
            // Once publication has started, even a CPU trap must allow
            // all 64 descriptors to drain to the renderer.
            while (arcade_read(CYCLE_COUNT) < 60000) {}
            __builtin_trap();
        }
    }
}

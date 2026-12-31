// Boot diagnostic. Volatile operands exercise real loads, stores and RV32M.
#include "arcade.h"

static volatile int32_t a = -98765, b = 23;
static volatile uint32_t one = 1;
static volatile uint8_t bytes[4];
static volatile int16_t halves[2];
static const uint32_t blank[64][2];

int main(void) {
    if (arcade_read(ABI_VERSION) != 1 || bytes[2] || halves[1]) return 1;
    for (unsigned i = 0; i < 4; ++i) bytes[i] = 0x80 + i;
    halves[0] = -31000;
    halves[1] = 23000;
    for (unsigned i = 0; i < 4; ++i)
        if (bytes[i] != 0x80 + i) return 2;
    if (halves[0] != -31000 || halves[1] != 23000 ||
        a * b != -98765 * 23 || a / b != -98765 / 23 ||
        a % b != -98765 % 23 || (one << b) != 0x800000u) return 3;
    arcade_write(ARM, 1);
    unsigned id = 0;
    for (;;) {
        id = arcade_wait_frame(id);
        arcade_submit(id, id & 65535, 0, 0x50415353, arcade_read(INPUT), blank);
    }
}

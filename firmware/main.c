#include "arcade.h"
#include "game.h"
#include <stddef.h>

// Freestanding Clang may emit a call to memset for aggregate initialization.
void *memset(void *dest, int value, size_t count) {
    unsigned char *p = dest;
    while (count--) *p++ = (unsigned char)value;
    return dest;
}

int main(void) {
    if (arcade_read(ABI_VERSION) != 1) return 1;
    game_init(arcade_read(INPUT));
    arcade_write(ARM, 1);
    unsigned id = 0;
    for (;;) {
        struct GameFrame f;
        id = arcade_wait_frame(id);
        game_step(arcade_read(INPUT), arcade_read(OVERFLOW_BCD), &f);
        arcade_submit(id, f.frame, f.sound, f.debug0, f.debug1, f.sprites);
    }
}

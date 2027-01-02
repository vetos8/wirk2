#include "game.h"

int main(void) {
    u16 previous = 0;
    game_init();
    for (;;) {
        u16 held = (~REG_KEYINPUT) & BTN_ALL;
        u16 pressed = held & ~previous;
        game_frame(held, pressed);
        previous = held;
    }
    return 0;
}

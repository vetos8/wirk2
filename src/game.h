#ifndef GAME_H
#define GAME_H

#include "hardware.h"

void game_init(void);
void game_frame(u16 held, u16 pressed);

#endif

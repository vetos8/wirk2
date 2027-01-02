#ifndef HW_H
#define HW_H

#include "game_types.h"

void hw_init(void);
void hw_render(const Fighter fighters[2], const Particle particles[MAX_PARTICLES],
               int screen_mode, int phase, int phase_timer, int round_number,
               int round_winner, const int wins[2], int time_left, int difficulty,
               int training, int paused, int match_winner, int finish_flash,
               int global_anim);

#endif

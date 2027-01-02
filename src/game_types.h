#ifndef GAME_TYPES_H
#define GAME_TYPES_H

#include "hardware.h"

#define GROUND_Y 132
#define MAX_HP 1000
#define ROUND_SECONDS 99
#define MAX_PARTICLES 48

#define ATTACK_NONE 0
#define ATTACK_LIGHT 1
#define ATTACK_HEAVY 2
#define ATTACK_SPECIAL 3

#define FS_IDLE 0
#define FS_WALK 1
#define FS_JUMP 2
#define FS_HIT 3
#define FS_BLOCK 4
#define FS_KO 5

#define PHASE_INTRO 0
#define PHASE_FIGHT 1
#define PHASE_ROUND_OVER 2

#define SCREEN_TITLE 0
#define SCREEN_FIGHT 1
#define SCREEN_MATCH_END 2

typedef struct {
    int x, y;
    int vx, vy;
    int facing;
    int hp, meter;
    int state;
    int anim;
    int attack;
    int attack_timer;
    int attack_hit;
    int hitstun;
    int blockstun;
    int flash;
    int combo;
    int combo_timer;
    int ai_timer;
    int ai_action;
} Fighter;

typedef struct {
    int x, y, vx, vy, life, color;
} Particle;

#endif

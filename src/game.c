#include "game.h"
#include "game_types.h"
#include "colors.h"
#include "hw.h"

static Fighter fighters[2];
static Particle particles[MAX_PARTICLES];
static int screen_mode;
static int phase;
static int phase_timer;
static int round_number;
static int round_winner;
static int wins[2];
static int time_left;
static int time_tick;
static int difficulty;
static int training;
static int paused;
static int match_winner;
static int finish_flash;
static int global_anim;
static u32 random_state = 0x13579BDF;

static int clamp_int(int value, int low, int high) {
    if (value < low) return low;
    if (value > high) return high;
    return value;
}

static int absolute_int(int value) {
    return value < 0 ? -value : value;
}

static u32 next_random(void) {
    random_state = random_state * 1103515245u + 12345u;
    return (random_state >> 16) & 0x7FFF;
}

static void clear_particles(void) {
    int i;
    for (i = 0; i < MAX_PARTICLES; ++i) particles[i].life = 0;
}

static void spawn_particle(int x, int y, int vx, int vy, int life, int color) {
    int i;
    for (i = 0; i < MAX_PARTICLES; ++i) {
        if (particles[i].life <= 0) {
            particles[i].x = x;
            particles[i].y = y;
            particles[i].vx = vx;
            particles[i].vy = vy;
            particles[i].life = life;
            particles[i].color = color;
            return;
        }
    }
}

static void burst(int x, int y, int color, int amount) {
    int i;
    for (i = 0; i < amount; ++i) {
        int angle = (int)(next_random() % 32);
        int speed = 1 + (int)(next_random() % 3);
        int vx = (angle < 16 ? speed : -speed);
        int vy = -1 - (int)(next_random() % 3);
        spawn_particle(x, y, vx, vy, 12 + (int)(next_random() % 14), color);
    }
}

static void update_particles(void) {
    int i;
    for (i = 0; i < MAX_PARTICLES; ++i) {
        Particle *p = &particles[i];
        if (p->life <= 0) continue;
        p->x += p->vx;
        p->y += p->vy;
        p->vy++;
        p->life--;
    }
}

static void reset_fighter(Fighter *f, int x, int facing) {
    f->x = x;
    f->y = GROUND_Y;
    f->vx = 0;
    f->vy = 0;
    f->facing = facing;
    f->hp = MAX_HP;
    f->meter = 0;
    f->state = FS_IDLE;
    f->anim = 0;
    f->attack = ATTACK_NONE;
    f->attack_timer = 0;
    f->attack_hit = 0;
    f->hitstun = 0;
    f->blockstun = 0;
    f->flash = 0;
    f->combo = 0;
    f->combo_timer = 0;
    f->ai_timer = 0;
    f->ai_action = 0;
}

static void setup_round(void) {
    reset_fighter(&fighters[0], 62, 1);
    reset_fighter(&fighters[1], 178, -1);
    phase = PHASE_INTRO;
    phase_timer = 120;
    time_left = ROUND_SECONDS;
    time_tick = 0;
    paused = 0;
    finish_flash = 0;
    clear_particles();
    screen_mode = SCREEN_FIGHT;
}

static void start_match(void) {
    wins[0] = 0;
    wins[1] = 0;
    round_number = 1;
    match_winner = -1;
    setup_round();
}

static void return_to_title(void) {
    screen_mode = SCREEN_TITLE;
    paused = 0;
    phase = PHASE_INTRO;
    phase_timer = 0;
    clear_particles();
}

static int grounded(const Fighter *f) {
    return f->y >= GROUND_Y && f->vy == 0;
}

static void start_attack(Fighter *f, int attack) {
    if (f->attack != ATTACK_NONE || f->hitstun > 0 || f->blockstun > 0 || f->state == FS_KO) return;
    if (attack == ATTACK_SPECIAL) {
        if (f->meter < 30) return;
        f->meter -= 30;
    }
    f->attack = attack;
    f->attack_timer = 0;
    f->attack_hit = 0;
    f->state = grounded(f) ? FS_IDLE : FS_JUMP;
}

static void attack_values(int attack, int *startup, int *active, int *total, int *damage, int *range, int *stun, int *knockback) {
    if (attack == ATTACK_LIGHT) {
        *startup = 5; *active = 4; *total = 18; *damage = 55; *range = 35; *stun = 12; *knockback = 2;
    } else if (attack == ATTACK_HEAVY) {
        *startup = 10; *active = 5; *total = 28; *damage = 100; *range = 43; *stun = 18; *knockback = 4;
    } else {
        *startup = 12; *active = 8; *total = 38; *damage = 180; *range = 54; *stun = 26; *knockback = 6;
    }
}

static void try_hit(Fighter *attacker, Fighter *defender) {
    int startup, active, total, damage, range, stun, knockback;
    int dx, vertical;
    int blocked;
    if (attacker->attack == ATTACK_NONE || attacker->attack_hit || phase != PHASE_FIGHT) return;
    attack_values(attacker->attack, &startup, &active, &total, &damage, &range, &stun, &knockback);
    if (attacker->attack_timer < startup || attacker->attack_timer > startup + active) return;
    dx = (defender->x - attacker->x) * attacker->facing;
    vertical = absolute_int(defender->y - attacker->y);
    if (dx < -12 || dx > range || vertical > 38 || defender->state == FS_KO) return;
    attacker->attack_hit = 1;
    blocked = defender->state == FS_BLOCK && grounded(defender);
    if (blocked) {
        int chip = damage / 10;
        if (chip < 1) chip = 1;
        defender->hp = clamp_int(defender->hp - chip, 0, MAX_HP);
        defender->blockstun = 9;
        defender->vx = attacker->facing * 1;
        attacker->meter = clamp_int(attacker->meter + 5, 0, 100);
        defender->meter = clamp_int(defender->meter + 7, 0, 100);
        burst(defender->x + attacker->facing * 12, defender->y - 30, COL_CYAN, 7);
    } else {
        int was_stunned = defender->hitstun > 0;
        defender->hp = clamp_int(defender->hp - damage, 0, MAX_HP);
        defender->state = FS_HIT;
        defender->hitstun = stun;
        defender->blockstun = 0;
        defender->attack = ATTACK_NONE;
        defender->attack_timer = 0;
        defender->vx = attacker->facing * knockback;
        defender->flash = 5;
        attacker->combo = was_stunned ? attacker->combo + 1 : 1;
        attacker->combo_timer = 70;
        attacker->meter = clamp_int(attacker->meter + (attacker->attack == ATTACK_SPECIAL ? 5 : 10), 0, 100);
        defender->meter = clamp_int(defender->meter + 8, 0, 100);
        burst(defender->x + attacker->facing * 13, defender->y - 32,
              attacker->attack == ATTACK_SPECIAL ? COL_HIT_YELLOW : COL_HIT_ORANGE,
              attacker->attack == ATTACK_SPECIAL ? 22 : 12);
        if (attacker->attack == ATTACK_SPECIAL && defender->hp <= 0 && defender->hp + damage <= 300)
            finish_flash = 55;
    }
}

static void update_attack(Fighter *attacker, Fighter *defender) {
    int startup, active, total, damage, range, stun, knockback;
    if (attacker->attack == ATTACK_NONE) return;
    attacker->attack_timer++;
    try_hit(attacker, defender);
    attack_values(attacker->attack, &startup, &active, &total, &damage, &range, &stun, &knockback);
    if (attacker->attack_timer >= total) {
        attacker->attack = ATTACK_NONE;
        attacker->attack_timer = 0;
        attacker->attack_hit = 0;
    }
}

static void cpu_think(Fighter *cpu, Fighter *player, u16 *held, u16 *pressed) {
    int distance = absolute_int(player->x - cpu->x);
    int direction = player->x > cpu->x ? BTN_RIGHT : BTN_LEFT;
    int reaction = 22 - difficulty * 6;
    *held = 0;
    *pressed = 0;
    if (training || phase != PHASE_FIGHT || cpu->state == FS_KO) return;
    if (cpu->ai_timer > 0) {
        if (cpu->ai_action == 1) *held |= direction;
        else if (cpu->ai_action == 2) *held |= BTN_R;
        else if (cpu->ai_action == 3) *held |= BTN_LEFT;
        cpu->ai_timer--;
        return;
    }
    if (player->attack != ATTACK_NONE && distance < 60 && (int)(next_random() % 100) < 35 + difficulty * 20) {
        *held |= BTN_R;
        cpu->ai_timer = reaction;
        cpu->ai_action = 2;
        return;
    }
    if (distance > 42) {
        *held |= direction;
        if ((int)(next_random() % 100) < 18 + difficulty * 8) {
            cpu->ai_timer = 8 + (int)(next_random() % 12);
            cpu->ai_action = 1;
        }
        if ((int)(next_random() % 100) < 3 + difficulty * 2) *pressed |= BTN_UP;
        return;
    }
    if (distance < 30 && (int)(next_random() % 100) < 12 + difficulty * 5) {
        *held |= direction == BTN_RIGHT ? BTN_LEFT : BTN_RIGHT;
        cpu->ai_timer = 10;
        cpu->ai_action = 3;
        return;
    }
    int choice = (int)(next_random() % 100);
    if (choice < 48 + difficulty * 8) *pressed |= BTN_A;
    else if (choice < 82 + difficulty * 5) *pressed |= BTN_B;
    else if (cpu->meter >= 30 && choice < 94) *pressed |= BTN_L;
    else *held |= direction;
    cpu->ai_timer = reaction + (int)(next_random() % 10);
    cpu->ai_action = 0;
}

static void update_fighter(Fighter *f, Fighter *opponent, u16 held, u16 pressed, int allow_input) {
    int move = 0;
    f->anim++;
    if (f->flash > 0) f->flash--;
    if (f->combo_timer > 0) {
        f->combo_timer--;
        if (f->combo_timer == 0) f->combo = 0;
    }
    if (f->state != FS_KO && f->attack == ATTACK_NONE && f->hitstun == 0) {
        f->facing = opponent->x >= f->x ? 1 : -1;
    }
    if (f->hitstun > 0) {
        f->hitstun--;
        f->x += f->vx;
        f->vx /= 2;
        if (f->hitstun == 0 && f->state != FS_KO) f->state = grounded(f) ? FS_IDLE : FS_JUMP;
    } else if (f->blockstun > 0) {
        f->blockstun--;
        f->x += f->vx;
        f->vx /= 2;
        if (f->blockstun == 0) f->state = grounded(f) ? FS_IDLE : FS_JUMP;
    } else if (f->state != FS_KO) {
        if (allow_input && f->attack == ATTACK_NONE) {
            if (pressed & BTN_L) start_attack(f, ATTACK_SPECIAL);
            else if (pressed & BTN_B) start_attack(f, ATTACK_HEAVY);
            else if (pressed & BTN_A) start_attack(f, ATTACK_LIGHT);
            else if (pressed & BTN_UP && grounded(f)) {
                f->vy = -7;
                f->state = FS_JUMP;
            } else if (held & BTN_R && grounded(f)) {
                f->state = FS_BLOCK;
            } else {
                if (held & BTN_LEFT) move--;
                if (held & BTN_RIGHT) move++;
                if (move) {
                    f->x += move * (grounded(f) ? 2 : 1);
                    f->state = grounded(f) ? FS_WALK : FS_JUMP;
                } else if (grounded(f)) {
                    f->state = FS_IDLE;
                } else {
                    f->state = FS_JUMP;
                }
            }
        } else if (!grounded(f)) {
            f->state = FS_JUMP;
        }
    }
    if (f->attack != ATTACK_NONE) update_attack(f, opponent);
    if (f->y < GROUND_Y || f->vy < 0) {
        f->y += f->vy;
        f->vy++;
        if (f->y >= GROUND_Y) {
            f->y = GROUND_Y;
            f->vy = 0;
            if (f->state == FS_JUMP) f->state = FS_IDLE;
        }
    } else {
        f->y = GROUND_Y;
        f->vy = 0;
    }
    f->x = clamp_int(f->x, 18, 222);
}

static void resolve_round_if_needed(void) {
    if (phase != PHASE_FIGHT) return;
    if (fighters[0].hp <= 0 || fighters[1].hp <= 0 || time_left <= 0) {
        if (fighters[0].hp == fighters[1].hp) round_winner = fighters[0].hp > 0 ? 0 : 1;
        else round_winner = fighters[0].hp > fighters[1].hp ? 0 : 1;
        wins[round_winner]++;
        fighters[0].attack = ATTACK_NONE;
        fighters[1].attack = ATTACK_NONE;
        if (fighters[0].hp <= 0) fighters[0].state = FS_KO;
        if (fighters[1].hp <= 0) fighters[1].state = FS_KO;
        phase = PHASE_ROUND_OVER;
        phase_timer = 180;
    }
}

#define FIGHTER_MIN_DISTANCE 24

static void separate_fighters(int old_cat_x, int old_dog_x) {
    Fighter *cat = &fighters[0];
    Fighter *dog = &fighters[1];
    int cat_on_left = old_cat_x <= old_dog_x;
    int middle, left, right;
    if (cat_on_left && dog->x - cat->x >= FIGHTER_MIN_DISTANCE) return;
    if (!cat_on_left && cat->x - dog->x >= FIGHTER_MIN_DISTANCE) return;
    middle = (cat->x + dog->x) / 2;
    left = middle - FIGHTER_MIN_DISTANCE / 2;
    right = middle + FIGHTER_MIN_DISTANCE / 2;
    if (left < 18) { left = 18; right = left + FIGHTER_MIN_DISTANCE; }
    if (right > 222) { right = 222; left = right - FIGHTER_MIN_DISTANCE; }
    if (cat_on_left) { cat->x = left; dog->x = right; }
    else { dog->x = left; cat->x = right; }
}

static void update_fight(u16 held, u16 pressed) {
    u16 cpu_held = 0, cpu_pressed = 0;
    int old_cat_x = fighters[0].x;
    int old_dog_x = fighters[1].x;
    if (phase == PHASE_INTRO) {
        if (phase_timer > 0) phase_timer--;
        if (phase_timer == 0) phase = PHASE_FIGHT;
        held = 0;
        pressed = 0;
    } else if (phase == PHASE_FIGHT) {
        if (!training) cpu_think(&fighters[1], &fighters[0], &cpu_held, &cpu_pressed);
        time_tick++;
        if (time_tick >= 60) {
            time_tick = 0;
            if (time_left > 0) time_left--;
        }
    } else {
        held = 0;
        pressed = 0;
        cpu_held = 0;
        cpu_pressed = 0;
    }
    update_fighter(&fighters[0], &fighters[1], held, pressed, phase == PHASE_FIGHT);
    update_fighter(&fighters[1], &fighters[0], cpu_held, cpu_pressed, phase == PHASE_FIGHT && !training);
    separate_fighters(old_cat_x, old_dog_x);
    update_particles();
    if (finish_flash > 0) finish_flash--;
    if (phase == PHASE_FIGHT) resolve_round_if_needed();
    if (phase == PHASE_ROUND_OVER && phase_timer > 0) {
        phase_timer--;
        if (phase_timer == 0) {
            if (wins[round_winner] >= 2) {
                match_winner = round_winner;
                screen_mode = SCREEN_MATCH_END;
                clear_particles();
            } else {
                round_number++;
                setup_round();
            }
        }
    }
}


void game_init(void) {
    int i;
    screen_mode = SCREEN_TITLE;
    difficulty = 1;
    training = 0;
    global_anim = 0;
    random_state = 0x13579BDF;
    for (i = 0; i < 2; ++i)
        reset_fighter(&fighters[i], i == 0 ? 62 : 178, i == 0 ? 1 : -1);
    hw_init();
}

void game_frame(u16 held, u16 pressed) {
    global_anim++;
    if (screen_mode == SCREEN_TITLE) {
        if (pressed & (BTN_START | BTN_A)) start_match();
        else if (pressed & BTN_SELECT) training = !training;
        else if (pressed & BTN_LEFT) difficulty = difficulty == 0 ? 2 : difficulty - 1;
        else if (pressed & BTN_RIGHT) difficulty = difficulty == 2 ? 0 : difficulty + 1;
    } else if (screen_mode == SCREEN_MATCH_END) {
        if (pressed & BTN_START) start_match();
        else if (pressed & BTN_SELECT) return_to_title();
    } else {
        if (pressed & BTN_START) paused = !paused;
        if (paused) {
            if (pressed & BTN_SELECT) return_to_title();
        } else {
            update_fight(held, pressed);
        }
    }
    hw_render(fighters, particles, screen_mode, phase, phase_timer, round_number,
              round_winner, wins, time_left, difficulty, training, paused,
              match_winner, finish_flash, global_anim);
}

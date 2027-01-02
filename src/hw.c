#include "hw.h"
#include "assets.h"
#include "colors.h"

#define BG_TILE_VRAM ((u16 *)0x06000000)
#define BG_MAP_VRAM  ((u16 *)0x06008000)
#define OBJ_TILE_VRAM ((u16 *)0x06010000)
#define OBJ_PALETTE  ((vu16 *)0x05000200)
#define OAM_VRAM     ((HwOam *)0x07000000)

#define ATTR0_HIDE_VALUE 0x0200
#define ATTR1_HFLIP_VALUE 0x1000
#define ATTR1_SIZE_16_VALUE 0x4000
#define ATTR1_SIZE_32_VALUE 0x8000

#define BANK_WHITE 1
#define BANK_YELLOW 2
#define BANK_RED 3
#define BANK_GRAY 4
#define BANK_CYAN 5
#define BANK_GREEN 6

#define UI_PANEL 0
#define UI_TEXT 1
#define UI_BORDER 2
#define UI_DARK 3
#define UI_GRAY 4
#define UI_CYAN 5
#define UI_GREEN 6
#define UI_YELLOW 7
#define UI_ORANGE 8
#define UI_RED 9
#define UI_RED_DARK 10
#define UI_BLUE 11
#define UI_PURPLE 12
#define UI_WHITE 13
#define UI_BLACK 14
#define UI_GLYPH_BG 15

typedef struct {
    u16 attr0, attr1, attr2, fill;
} HwOam;

static u16 map_buffer[1024];
static HwOam oam_buffer[128];

static int rgb15(int r, int g, int b) {
    return (r & 31) | ((g & 31) << 5) | ((b & 31) << 10);
}

static void copy16(void *destination, const void *source, int bytes) {
    u16 *d = (u16 *)destination;
    const u16 *s = (const u16 *)source;
    int i;
    for (i = 0; i < bytes / 2; ++i) d[i] = s[i];
}

static void set_ui_bank(int bank, int text_color) {
    int base = bank * 16;
    GBA_BG_PALETTE[base + UI_PANEL] = rgb15(10, 8, 20);
    GBA_BG_PALETTE[base + UI_TEXT] = text_color;
    GBA_BG_PALETTE[base + UI_BORDER] = rgb15(31, 23, 12);
    GBA_BG_PALETTE[base + UI_DARK] = rgb15(10, 5, 17);
    GBA_BG_PALETTE[base + UI_GRAY] = rgb15(15, 15, 20);
    GBA_BG_PALETTE[base + UI_CYAN] = rgb15(5, 25, 28);
    GBA_BG_PALETTE[base + UI_GREEN] = rgb15(5, 26, 8);
    GBA_BG_PALETTE[base + UI_YELLOW] = rgb15(31, 27, 5);
    GBA_BG_PALETTE[base + UI_ORANGE] = rgb15(31, 15, 3);
    GBA_BG_PALETTE[base + UI_RED] = rgb15(30, 4, 5);
    GBA_BG_PALETTE[base + UI_RED_DARK] = rgb15(14, 3, 8);
    GBA_BG_PALETTE[base + UI_BLUE] = rgb15(5, 10, 28);
    GBA_BG_PALETTE[base + UI_PURPLE] = rgb15(20, 7, 27);
    GBA_BG_PALETTE[base + UI_WHITE] = rgb15(31, 31, 31);
    GBA_BG_PALETTE[base + UI_BLACK] = rgb15(0, 0, 0);
    /* Glyph tiles use an opaque background, not color zero. */
    GBA_BG_PALETTE[base + UI_GLYPH_BG] = rgb15(10, 5, 17);
}

static void init_palettes(void) {
    int i;
    for (i = 0; i < 256; ++i) {
        GBA_BG_PALETTE[i] = 0;
        OBJ_PALETTE[i] = 0;
    }
    /* Background bank: the offline quantizer uses these sixteen entries. */
    /* BG color zero falls through to the backdrop on the GBA.  Keep it
       opaque-looking and consistent with the dark UI instead of black. */
    GBA_BG_PALETTE[0]  = rgb15(10, 5, 17);
    GBA_BG_PALETTE[1]  = rgb15(5, 7, 20);
    GBA_BG_PALETTE[2]  = rgb15(20, 12, 24);
    GBA_BG_PALETTE[3]  = rgb15(28, 12, 24);
    GBA_BG_PALETTE[4]  = rgb15(31, 27, 15);
    GBA_BG_PALETTE[5]  = rgb15(8, 8, 18);
    GBA_BG_PALETTE[6]  = rgb15(18, 15, 30);
    GBA_BG_PALETTE[7]  = rgb15(24, 20, 7);
    GBA_BG_PALETTE[8]  = rgb15(12, 9, 18);
    GBA_BG_PALETTE[9]  = rgb15(28, 19, 24);
    GBA_BG_PALETTE[10] = rgb15(20, 14, 24);
    GBA_BG_PALETTE[11] = rgb15(28, 4, 6);
    GBA_BG_PALETTE[12] = rgb15(24, 12, 4);
    GBA_BG_PALETTE[13] = rgb15(15, 15, 20);
    GBA_BG_PALETTE[14] = rgb15(31, 27, 15);
    GBA_BG_PALETTE[15] = rgb15(10, 5, 17);
    set_ui_bank(BANK_WHITE, rgb15(31, 31, 31));
    set_ui_bank(BANK_YELLOW, rgb15(31, 27, 5));
    set_ui_bank(BANK_RED, rgb15(30, 4, 5));
    set_ui_bank(BANK_GRAY, rgb15(15, 15, 20));
    set_ui_bank(BANK_CYAN, rgb15(5, 25, 28));
    set_ui_bank(BANK_GREEN, rgb15(5, 26, 8));
    /* OBJ bank 0: cat, bank 1: dog, bank 2: shadow, banks 3..7: FX. */
    for (i = 0; i < 2; ++i) {
        int base = i * 16;
        OBJ_PALETTE[base + 1] = rgb15(0, 0, 0);
        OBJ_PALETTE[base + 2] = i == 0 ? rgb15(24, 12, 4) : rgb15(14, 16, 22);
        OBJ_PALETTE[base + 3] = i == 0 ? rgb15(31, 22, 10) : rgb15(23, 25, 31);
        OBJ_PALETTE[base + 4] = i == 0 ? rgb15(12, 7, 4) : rgb15(7, 8, 13);
        OBJ_PALETTE[base + 5] = i == 0 ? rgb15(8, 28, 10) : rgb15(31, 27, 5);
        OBJ_PALETTE[base + 6] = rgb15(30, 4, 6);
        OBJ_PALETTE[base + 7] = rgb15(31, 31, 31);
        OBJ_PALETTE[base + 8] = rgb15(31, 27, 5);
        OBJ_PALETTE[base + 9] = rgb15(31, 15, 3);
        OBJ_PALETTE[base + 10] = rgb15(31, 12, 20);
        OBJ_PALETTE[base + 11] = rgb15(5, 25, 28);
        OBJ_PALETTE[base + 12] = rgb15(15, 15, 20);
        OBJ_PALETTE[base + 13] = rgb15(18, 10, 6);
    }
    OBJ_PALETTE[2 * 16 + 1] = rgb15(5, 5, 10);
    OBJ_PALETTE[3 * 16 + 1] = rgb15(31, 31, 31);
    OBJ_PALETTE[4 * 16 + 1] = rgb15(31, 27, 5);
    OBJ_PALETTE[5 * 16 + 1] = rgb15(31, 15, 3);
    OBJ_PALETTE[6 * 16 + 1] = rgb15(30, 4, 5);
    OBJ_PALETTE[7 * 16 + 1] = rgb15(5, 25, 28);
}

static void map_set(int tx, int ty, int tile, int bank) {
    if (tx >= 0 && tx < 32 && ty >= 0 && ty < 32)
        map_buffer[ty * 32 + tx] = (u16)(tile | (bank << 12));
}

static void map_fill_tiles(int tx, int ty, int w, int h, int color, int bank) {
    int x, y;
    for (y = 0; y < h; ++y)
        for (x = 0; x < w; ++x)
            map_set(tx + x, ty + y, BG_SOLID_BASE + color, bank);
}

static void map_panel(int tx, int ty, int w, int h) {
    if (w < 2 || h < 2) return;
    map_fill_tiles(tx, ty, w, h, UI_BORDER, BANK_WHITE);
    map_fill_tiles(tx + 1, ty + 1, w - 2, h - 2, UI_DARK, BANK_WHITE);
}

static int text_scale(int scale) {
    if (scale < 1) return 1;
    if (scale > 3) return 3;
    return scale;
}

static int map_text_width(const char *text, int scale) {
    int n = 0;
    scale = text_scale(scale);
    while (text[n]) ++n;
    return n * 8 * scale;
}

static void map_text(int x, int y, const char *text, int bank, int scale) {
    int tx = x >> 3;
    int ty = y >> 3;
    scale = text_scale(scale);
    while (*text) {
        unsigned char ch = (unsigned char)*text++;
        int index, sx, sy, base, tiles;
        if (ch >= 'a' && ch <= 'z') ch -= 'a' - 'A';
        if (ch < 32 || ch > 90) ch = '?';
        index = ch - 32;
        base = scale == 1 ? BG_GLYPH1_BASE : (scale == 2 ? BG_GLYPH2_BASE : BG_GLYPH3_BASE);
        tiles = scale * scale;
        for (sy = 0; sy < scale; ++sy)
            for (sx = 0; sx < scale; ++sx)
                map_set(tx + sx, ty + sy, base + index * tiles + sy * scale + sx, bank);
        tx += scale;
    }
}

static void map_text_center(int cx, int y, const char *text, int bank, int scale) {
    map_text(cx - map_text_width(text, scale) / 2, y, text, bank, scale);
}

static void map_number(int x, int y, int value, int digits, int bank, int scale) {
    char text[8];
    int i;
    if (digits > 6) digits = 6;
    for (i = digits - 1; i >= 0; --i) {
        text[i] = (char)('0' + value % 10);
        value /= 10;
    }
    text[digits] = '\0';
    map_text(x, y, text, bank, scale);
}

static void map_number_center(int cx, int y, int value, int digits, int bank, int scale) {
    scale = text_scale(scale);
    map_number(cx - digits * 8 * scale / 2, y, value, digits, bank, scale);
}

static void copy_background_map(void) {
    int i;
    for (i = 0; i < 1024; ++i) map_buffer[i] = background_map[i];
}

static void draw_health(int left, int hp, int reverse) {
    int cells = hp * 12 / MAX_HP;
    int color = hp > 300 ? UI_GREEN : UI_YELLOW;
    int i;
    map_fill_tiles(left, 1, 12, 1, UI_RED_DARK, BANK_WHITE);
    for (i = 0; i < cells; ++i) {
        int tx = reverse ? left + 11 - i : left + i;
        map_set(tx, 1, BG_SOLID_BASE + color, BANK_WHITE);
    }
}

static void draw_meter(int tx, int meter, int reverse) {
    int cells = meter * 6 / 100;
    int i;
    map_fill_tiles(tx, 18, 6, 1, UI_PURPLE, BANK_WHITE);
    for (i = 0; i < cells; ++i) {
        int x = reverse ? tx + 5 - i : tx + i;
        map_set(x, 18, BG_SOLID_BASE + (meter >= 30 ? UI_CYAN : UI_PURPLE), BANK_WHITE);
    }
}

static void draw_fight_map(const Fighter fighters[2], int phase, int phase_timer,
                           int round_number, int round_winner, const int wins[2],
                           int time_left, int paused, int finish_flash) {
    int i;
    copy_background_map();
    draw_health(1, fighters[0].hp, 0);
    draw_health(17, fighters[1].hp, 1);
    map_text(8, 20, "CAT", BANK_YELLOW, 1);
    map_text(216, 20, "DOG", BANK_GRAY, 1);
    map_panel(13, 0, 4, 3);
    map_number_center(120, 8, time_left, 2, time_left <= 10 ? BANK_RED : BANK_WHITE, 2);
    /* Only earned round pips are drawn; empty pips must not look like
       gray rectangles floating in the sky or over the moon. */
    for (i = 0; i < 2; ++i) {
        if (wins[0] > i) map_set(1 + i, 0, BG_SOLID_BASE + UI_YELLOW, BANK_WHITE);
        if (wins[1] > i) map_set(27 + i, 0, BG_SOLID_BASE + UI_YELLOW, BANK_WHITE);
    }
    map_text(8, 144, "SP", BANK_CYAN, 1);
    map_text(216, 144, "SP", BANK_CYAN, 1);
    draw_meter(3, fighters[0].meter, 0);
    draw_meter(20, fighters[1].meter, 1);
    if (fighters[0].combo > 1) {
        map_text(8, 40, "COMBO", BANK_YELLOW, 1);
        map_number(8, 48, fighters[0].combo, 2, BANK_WHITE, 2);
    }
    if (fighters[1].combo > 1) {
        map_text_center(192, 40, "COMBO", BANK_YELLOW, 1);
        map_number_center(192, 48, fighters[1].combo, 2, BANK_WHITE, 2);
    }
    if (phase == PHASE_INTRO) {
        map_panel(8, 7, 14, 4);
        if (phase_timer > 60) {
            map_text_center(120, 56, "ROUND", BANK_WHITE, 1);
            map_number_center(120, 64, round_number, 1, BANK_YELLOW, 2);
        } else {
            map_text_center(120, 64, "FIGHT!", BANK_RED, 2);
        }
    } else if (phase == PHASE_ROUND_OVER) {
        map_panel(7, 7, 16, 5);
        map_text_center(120, 56, "K.O.", BANK_RED, 2);
        map_text_center(120, 80, round_winner == 0 ? "CAT WINS" : "DOG WINS", BANK_WHITE, 1);
    }
    if (finish_flash > 0 && (finish_flash / 3) % 2 == 0) {
        map_fill_tiles(0, 0, 30, 20, UI_WHITE, BANK_WHITE);
        map_panel(5, 7, 20, 4);
        map_text_center(120, 64, "FINISHER!", BANK_RED, 2);
    }
    if (paused) {
        map_fill_tiles(0, 0, 30, 20, UI_BLACK, BANK_WHITE);
        map_panel(5, 6, 20, 7);
        map_text_center(120, 56, "PAUSED", BANK_YELLOW, 2);
        map_text_center(120, 80, "START: RESUME", BANK_WHITE, 1);
        map_text_center(120, 96, "SELECT: TITLE", BANK_GRAY, 1);
    }
}

static void draw_title_map(int difficulty, int training) {
    copy_background_map();
    map_fill_tiles(0, 0, 30, 9, UI_DARK, BANK_WHITE);
    map_text(8, 8, "CATS", BANK_YELLOW, 3);
    map_text(136, 8, "DOGS", BANK_WHITE, 3);
    map_text_center(120, 40, "VS", BANK_RED, 2);
    map_text_center(120, 56, "ALPHA ARENA", BANK_YELLOW, 1);
    map_panel(5, 9, 20, 11);
    map_text(48, 80, "START: FIGHT", BANK_WHITE, 1);
    if (training) map_text(48, 96, "MODE: TRAINING", BANK_CYAN, 1);
    else map_text(48, 96, difficulty == 1 ? "CPU: NORMAL" : (difficulty == 0 ? "CPU: EASY" : "CPU: HARD"), BANK_YELLOW, 1);
    map_text(48, 112, "A PUNCH B KICK", BANK_GRAY, 1);
    map_text(48, 128, "L SPECIAL R BLOCK", BANK_GRAY, 1);
    map_text(48, 144, "ARROWS MOVE+JUMP", BANK_GRAY, 1);
}

static void draw_match_map(int match_winner) {
    copy_background_map();
    map_fill_tiles(0, 0, 30, 5, UI_DARK, BANK_WHITE);
    map_text_center(120, 16, match_winner == 0 ? "CAT CHAMPION" : "DOG CHAMPION", BANK_YELLOW, 2);
    map_text_center(120, 48, "ALPHA ARENA", BANK_WHITE, 1);
    map_panel(5, 16, 20, 4);
    map_text_center(120, 136, "START: REMATCH", BANK_WHITE, 1);
    map_text_center(120, 144, "SELECT: TITLE", BANK_GRAY, 1);
}

static void hide_oam(void) {
    int i;
    for (i = 0; i < 128; ++i) {
        oam_buffer[i].attr0 = ATTR0_HIDE_VALUE;
        oam_buffer[i].attr1 = 0;
        oam_buffer[i].attr2 = 0;
        oam_buffer[i].fill = 0;
    }
}

static void set_oam(int index, int x, int y, int tile, int bank, int size,
                    int hflip, int priority) {
    HwOam *o = &oam_buffer[index];
    o->attr0 = (u16)(y & 0xFF);
    o->attr1 = (u16)((x & 0x1FF) | hflip | size);
    o->attr2 = (u16)((tile & 0x3FF) | (bank << 12) | (priority << 10));
    o->fill = 0;
}

static int fighter_pose(const Fighter *f) {
    if (f->state == FS_KO) return 10;
    if (f->attack == ATTACK_LIGHT) return 4;
    if (f->attack == ATTACK_HEAVY) return f->attack_timer > 15 ? 11 : 5;
    if (f->attack == ATTACK_SPECIAL) return 6;
    if (f->state == FS_BLOCK) return 7;
    if (f->state == FS_HIT) return 8;
    if (f->state == FS_JUMP) return 9;
    if (f->state == FS_WALK) return 2 + (f->anim / 5) % 2;
    return (f->anim / 9) % 2;
}

static void draw_fighter_oam(int slot, const Fighter *f, int index) {
    int pose = fighter_pose(f);
    int base = index == 0 ? CAT_SPRITE_BASE : DOG_SPRITE_BASE;
    int tile = base + pose * SPRITE_TILES_PER_POSE;
    set_oam(2 + slot, f->x - 8, GROUND_Y - 8, SHADOW_SPRITE_BASE, 2,
            ATTR1_SIZE_16_VALUE, 0, 1);
    set_oam(slot, f->x - 16, f->y - 31, tile, index,
            ATTR1_SIZE_32_VALUE, f->facing < 0 ? ATTR1_HFLIP_VALUE : 0, 0);
}

static int particle_bank(int color) {
    if (color == COL_CYAN) return 7;
    if (color == COL_HIT_RED) return 6;
    if (color == COL_HIT_ORANGE) return 5;
    if (color == COL_HIT_YELLOW) return 4;
    return 3;
}

static void build_oam(Fighter draw[2], const Particle particles[MAX_PARTICLES],
                      int screen_mode, int match_winner, int global_anim) {
    int i, count = 0;
    hide_oam();
    if (screen_mode == SCREEN_TITLE) {
        draw[0].x = 24; draw[1].x = 216;
        draw[0].y = draw[1].y = GROUND_Y;
        draw[0].facing = 1; draw[1].facing = -1;
        draw[0].state = draw[1].state = FS_IDLE;
        draw[0].attack = draw[1].attack = ATTACK_NONE;
        draw[0].anim = global_anim; draw[1].anim = global_anim + 7;
    } else if (screen_mode == SCREEN_MATCH_END) {
        int winner = match_winner == 0 ? 0 : 1;
        draw[winner].x = 120;
        draw[winner].y = GROUND_Y;
        draw[winner].state = FS_IDLE;
        draw[winner].attack = ATTACK_NONE;
        draw[winner].anim = global_anim;
    }
    for (i = 0; i < 2; ++i) {
        if (screen_mode == SCREEN_MATCH_END && i != match_winner) continue;
        draw_fighter_oam(i, &draw[i], i);
    }
    /* Two animated torch flames. */
    set_oam(4, 10, 66 + (global_anim / 5) % 3, PARTICLE_SPRITE_BASE, 5, 0, 0, 1);
    set_oam(5, 222, 66 + (global_anim / 5 + 1) % 3, PARTICLE_SPRITE_BASE, 4, 0, 0, 1);
    for (i = 0; i < MAX_PARTICLES; ++i) {
        if (particles[i].life > 0 && count < 120) {
            set_oam(6 + count, particles[i].x - 4, particles[i].y - 4,
                    PARTICLE_SPRITE_BASE, particle_bank(particles[i].color), 0, 0, 0);
            ++count;
        }
    }
}

static void wait_vblank(void) {
    while (REG_VCOUNT >= 160) { }
    while (REG_VCOUNT < 160) { }
}

void hw_init(void) {
    int i;
    init_palettes();
    copy16(BG_TILE_VRAM, bg_tiles, sizeof(bg_tiles));
    copy16(OBJ_TILE_VRAM, sprite_tiles, sizeof(sprite_tiles));
    copy16(BG_MAP_VRAM, background_map, sizeof(background_map));
    hide_oam();
    copy16(OAM_VRAM, oam_buffer, sizeof(oam_buffer));
    REG_BG0CNT = (16 << 8) | 3;
    REG_DISPCNT = DCNT_BG0 | DCNT_OBJ | DCNT_OBJ_1D;
    for (i = 0; i < 1024; ++i) map_buffer[i] = background_map[i];
}

void hw_render(const Fighter fighters[2], const Particle particles[MAX_PARTICLES],
               int screen_mode, int phase, int phase_timer, int round_number,
               int round_winner, const int wins[2], int time_left, int difficulty,
               int training, int paused, int match_winner, int finish_flash,
               int global_anim) {
    Fighter draw[2] = { fighters[0], fighters[1] };
    if (screen_mode == SCREEN_TITLE) draw_title_map(difficulty, training);
    else if (screen_mode == SCREEN_MATCH_END) draw_match_map(match_winner);
    else draw_fight_map(fighters, phase, phase_timer, round_number, round_winner,
                        wins, time_left, paused, finish_flash);
    build_oam(draw, particles, screen_mode, match_winner, global_anim);
    /* The pause panel is a full-screen overlay; do not draw fighters or FX
       on top of its text. */
    if (paused) hide_oam();
    wait_vblank();
    copy16(BG_MAP_VRAM, map_buffer, sizeof(map_buffer));
    copy16(OAM_VRAM, oam_buffer, sizeof(oam_buffer));
}

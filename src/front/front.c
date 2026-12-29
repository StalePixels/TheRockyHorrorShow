/* What comes before and after a game: the gate, the dance, who to be, the menu, the keys, the end
 * and the credits. The texts and the steps are the original's. */
#include <string.h>
#include "mem/mem.h"
#include "view/view.h"

#define HOUSE_X 56
#define HOUSE_W 48

static uint16_t word1(uint16_t at)                      /* of bank 1 */
{
    return orig(PAGE_BANK1, at - 0xC000) | (uint16_t)orig(PAGE_BANK1, at - 0xBFFF) << 8;
}

static uint8_t byte1(uint16_t at)
{
    return orig(PAGE_BANK1, at - 0xC000);
}

static uint8_t byte3(uint16_t at)
{
    return orig(PAGE_BANK3, at - 0xC000);
}

static uint8_t game(uint16_t at)
{
    return orig(PAGE_GAME, at - 0x8179);
}

static void keys_up(void)
{
    while (any_key())
        frame_next();
}

static uint8_t random_line(void)
{
    seed += (uint16_t)ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_L) << 8;
    return chance();
}

/* --- the gate ------------------------------------------------------------------ */

/* The colours of the gate, or what lightning makes of them. */
static void gate_colours(uint8_t light)
{
    uint8_t i = 0, c;

    if (!light) {
        colours_set(DATA_GATE, 0, 256);
        return;
    }
    do {
        MAP1(PAGE_DATA);
        c = AT1[DATA_GATE + 2 * (uint16_t)i];
        if (c)
            colour_set(i, c >> 1 & 0x6D | 0x92);
    } while (++i);
}

static void gate(void)
{
    uint8_t n;

    colours_dark();
    l2_other();
    screen_put(PIC_GATE_SCREEN);
    l2_show();
    gate_colours(0);
    keys_up();
    for (;;) {
        for (n = (random_line() & 127) + 1; n; --n) {
            frame_next();
            if (any_key())
                return;
        }
        for (n = random_line() & 3; n != 255; --n) {
            gate_colours(1);
            wait50(3);
            gate_colours(0);
            frame_next();
        }
    }
}

/* --- the dance -------------------------------------------------------------------- */

static void dance_step(uint8_t n)
{
    uint8_t pic = (uint8_t)((word1(0xDF41 + 2 * n) - 0xDB00) / 0x60);
    uint8_t x = byte1(0xE272 + 2 * n) - 12, y = 136 + byte1(0xE273 + 2 * n), i;

    rect_fill(0, 144, 0, 36, T_BLACK);
    for (i = 0; i != 4; ++i, x += 32)
        pic_put(PIC_DANCE_STEP1 + pic, x, y, 0, 32, 0);
}

/* Returns 1 when the player wants to see it again. */
static uint8_t dance(void)
{
    uint8_t i, step = 0, line = 0;
    uint16_t at;

    colours_dark();
    l2_other();
    rect_copy(PAGE_TITLE, 0, 0, 0, 192);
    rect_fill(0, 144, 0, 48, T_BLACK);
    l2_show();
    colours_set(DATA_LOADING, 0, 256);
    tune_start(0xE23D);
    for (i = 0; i != 40; ++i) {
        at = 0xE700 + word1(0xDFD8 + 2 * i);
        while (tune_at < at)
            frame_next();
        if (tune_at != at)
            continue;           /* Fault: one of the places is not a note, so its step is left out */
        if (byte1(0xE02A + i))
            dance_step(step++);
        else {
            rect_fill(0, 184, 0, 8, T_BLACK);
            text(PAGE_BANK1, 0x20C3 + 32 * line++, 32, 0, 184, T_TEXT, 1);
        }
        wait50(9);
    }
    tune_start(0);
    for (;;) {
        frame_next();
        random_line();
        if (key(0xBF, 1))
            return 0;
        if (key(0xF7, 1))
            return 1;
    }
}

/* --- texts of the menu --------------------------------------------------------------- */

extern const uint8_t menu_inks[8];      /* shared.c */

/* Line n of the original's list, on a row of characters. ink 0: its own colour. */
static void menu_line(uint8_t n, uint8_t row, uint8_t ink)
{
    uint16_t at = game(0x979F + 2 * n) | (uint16_t)game(0x97A0 + 2 * n) << 8;

    text(PAGE_GAME, at + 2 - 0x8179, game(at), 16, row << 3, ink ? ink : menu_inks[game(at + 1) & 7], 2);
}

static void black_screen(void)
{
    sprites_off();
    colours_dark();
    l2_other();
    rect_fill(0, 0, 0, 192, C_BLACK);
    l2_show();
    colours_set(DATA_COMMON, 0, 96);
}

/* --- who to be -------------------------------------------------------------------------- */

static uint8_t *walker(uint8_t *to, uint8_t x, uint8_t slot, uint8_t flip)
{
    uint8_t i;
    uint16_t sx = (uint16_t)x + 32;

    for (i = 0; i != 2; ++i) {
        *to++ = (uint8_t)sx;
        *to++ = 64 + (i << 4);
        *to++ = (uint8_t)(sx >> 8) | flip;
        *to++ = 0xC0 | slot + i;
        *to++ = 0;
    }
    return to;
}

static void who(void)
{
    uint8_t n, k, i;

    black_screen();
    menu_line(0, 1, 0);
    menu_line(11, 23, 0);
    for (n = 0; n != 100; ++n) {
        k = (n >> 2 & 3) << 1;
        for (i = 0; i != 2; ++i) {
            upload(i, PAGE_CAST + ((T_BRAD + k + i) >> 5), (T_BRAD + k + i) & 31);
            upload(2 + i, PAGE_CAST + ((T_JANET + k + i) >> 5), (T_JANET + k + i) & 31);
        }
        walker(walker(sprites, n, 0, 0), 0xEE - n, 2, 8);
        sprites_n = 4;
        wait50(2 + (n & 1));
    }
    menu_line(12, 11, 0);
    menu_line(13, 13, 0);
    for (;;) {
        frame_next();
        random_line();
        if (key(0xBF, 8)) {
            janet = 1;
            break;
        }
        if (key(0x7F, 16)) {
            janet = 0;
            break;
        }
    }
}

/* --- own keys ------------------------------------------------------------------------------ */

#define KEYS 40
extern uint8_t chosen[5];               /* fire, right, left, up, down: a place in the list of keys */
extern const uint8_t key_rows[8], key_places[5];    /* shared.c */

static uint8_t key_letter(uint8_t n)
{
    return byte1(0xE557 + n);
}

static void key_draw(uint8_t n, uint8_t colour, uint8_t paper)
{
    uint8_t x = 232 - 24 * (n % 10), y = 88 - 24 * (n / 10);

    rect_fill(x - 6, y - 6, 20, 20, paper);
    letter(x, y, key_letter(n), colour, 1);
    if (n == 0) letter(x, y, '_', colour, 1);
}

static void own_line(uint8_t n, uint8_t colour)
{
    text(PAGE_BANK1, 0x257F + 7 * n, 7, 96, 120 + 16 * n, colour, 2);
    rect_fill(152, 120 + 16 * n, 8, 8, C_BLACK);
    letter(152, 120 + 16 * n, chosen[n] ? key_letter(chosen[n]) : '_', C_WHITE, 1);
}

static void own_store(void)
{
    uint8_t i, n, c;

    for (i = 0; i != 5; ++i) {
        n = chosen[i];
        c = n % 10;
        own_keys[key_places[i]] = key_rows[n / 10 * 2 + (c >= 5)];
        own_keys[key_places[i] + 1] = 1 << (c < 5 ? c : 9 - c);
    }
}

static void own(void)
{
    uint8_t at = 0, what = 0, i;

    black_screen();
    for (i = 0; i != 5; ++i)
        chosen[i] = 39 - byte1(0xE545 + 3 * i);
    for (i = 0; i != KEYS; ++i)
        key_draw(i, C_WHITE, C_KEY);
    for (;;) {
        for (i = 0; i != 5; ++i)
            own_line(i, i == what ? C_YELLOW : C_CYAN);
        key_draw(at, C_BLACK, C_YELLOW);
        keys_up();
        for (;;) {
            frame_next();
            if (key(0xFB, 1)) {                     /* Q */
                own_store();
                keys_up();
                return;
            }
            if (key(0x7F, 1)) {                     /* SPACE: the next key */
                key_draw(at, C_WHITE, C_KEY);
                if (++at == KEYS)
                    at = 0;
                break;
            }
            if (key(0xFE, 1)) {                     /* CAPS SHIFT: the next line */
                if (++what == 5)
                    what = 0;
                break;
            }
            if (key(0xBF, 1)) {                     /* ENTER */
                for (i = 0; i != 5; ++i)
                    if (chosen[i] == at)
                        break;
                if (i == 5)
                    chosen[what] = at;
                break;
            }
        }
    }
}

/* --- the menu --------------------------------------------------------------------------------- */

static void menu(void)
{
    uint8_t i, n = 0;

    black_screen();
    for (i = 0; i != 12; ++i)
        menu_line(i, 1 + 2 * i, 0);
    keys_up();
    for (;;) {
        ++n;
        menu_line(3 + controls, 7 + 2 * controls, n & 8 ? C_WHITE : 0);
        frame_next();
        random_line();
        if (key(0xBF, 1))
            break;
        if (key(0xFE, 1) && key(0xEF, 8) || key(0x7F, 1) || key(0xFE, 1) && key(0xEF, 16)) {
            menu_line(3 + controls, 7 + 2 * controls, 0);
            if (key(0xEF, 8))
                controls = controls ? controls - 1 : 5;
            else if (++controls == 6)
                controls = 0;
            keys_up();
        }
    }
    if (controls == KEYS_OWN)
        own();
    keys_up();
}

void *front_start(void)
{
    gate();
    while (dance())
        ;
    who();
    menu();
    sprites_off();
    tune_start(0xE251);
    return 0;
}

/* --- the end ------------------------------------------------------------------------------------- */

static void fire(uint8_t n)
{
    pic_put(PIC_GATE_FIRE1 + (n & 7), 48, 160, 0, 24, 0);
}

/* The house takes off. */
static void house(void)
{
    uint8_t i, k, y, noise, *to;
    uint16_t from;
    pic_t p;

    colours_dark();
    l2_other();
    screen_put(PIC_GATE_SCREEN);
    l2_show();
    gate_colours(0);
    for (i = 0; i != 14; ++i)
        ay(i, byte3(0xF845 + i));
    noise = byte3(0xF84B);
    for (i = 0; i != 20; ++i) {
        pic_get(PIC_GATE_SCREEN, &p);
        rect_copy(p.page, 48, 160, 64, 24);
        fire(i);
        wait50(5);
    }
    pic_get(PIC_GATE_SCREEN, &p);
    for (k = 1; k != 22; ++k) {
        ay(6, noise--);
        for (y = 0; y != 168; ++y) {
            MAP0(l2 + (y >> 5));
            to = AT0 + ((uint16_t)(y & 31) << 8) + HOUSE_X;
            from = y + 8 * (uint16_t)k;
            if (from < 168) {
                MAP1(p.page + (uint8_t)(from >> 5));
                memcpy(to, AT1 + ((from & 31) << 8) + HOUSE_X, HOUSE_W);
            } else      /* the night and the ground that it was in front of: tools/art/screens.py */
                memset(to, y < GATE_GROUND_Y ? GATE_SKY + y / 22 : GATE_GROUND + (y - 146) / 10, HOUSE_W);
        }
        rect_copy(p.page, 48, 168, 64, 16);
        if (k != 21)
            fire(k + 20);
        wait50(6);
    }
    ay(7, 0xFF);
}

static uint16_t rolled;
static uint8_t roll_part;

static uint8_t roll(uint8_t lines)          /* 1: SPACE */
{
    for (; lines; --lines) {
        if (++rolled == 192)
            rolled = 0;
        ZXN_NEXTREGA(REG_LAYER_2_OFFSET_Y, (uint8_t)rolled);
        roll_part += 160;                   /* 1.6 frames a line */
        wait50(roll_part >= 100 ? 2 : 1);
        if (roll_part >= 100)
            roll_part -= 100;
        /* the line that has just gone behind the clip window is free for new text */
        rect_fill(0, (uint8_t)((rolled + 9) % 192), 0, 1, C_CREDIT_PAPER);
        if (key(0x7F, 1))
            return 1;
    }
    return 0;
}

static void credits(void)
{
    uint16_t at = 0x3BE9;
    uint8_t n, i, y, x, r;

    black_screen();
    rect_fill(0, 0, 0, 192, C_CREDIT_PAPER);
    rolled = 0;
    ZXN_NEXTREG(REG_CLIP_WINDOW_CONTROL, 1);
    ZXN_NEXTREG(REG_CLIP_WINDOW_LAYER_2, 0);
    ZXN_NEXTREG(REG_CLIP_WINDOW_LAYER_2, 255);
    ZXN_NEXTREG(REG_CLIP_WINDOW_LAYER_2, 10);
    ZXN_NEXTREG(REG_CLIP_WINDOW_LAYER_2, 191);
    keys_up();
    for (;;) {
        n = orig(PAGE_BANK3, at++);
        if (n == 0x2A)
            break;
        if (n & 128) {
            if (roll((n & 127) << 3))
                break;
            continue;
        }
        x = (uint8_t)(32 - n) >> 1 << 3;
        y = (uint8_t)rolled;                /* the lines behind the clip window at the top */
        if (y <= 184)
            text(PAGE_BANK3, at, n, x, y, C_BLACK, 1);
        else {                              /* it goes over the end of the picture */
            r = 192 - y;
            if (roll(r))
                break;
            text(PAGE_BANK3, at, n, x, 0, C_BLACK, 1);
        }
        at += n;
        i = roll(16);
        if (i)
            break;
    }
    ZXN_NEXTREG(REG_LAYER_2_OFFSET_Y, 0);
    ZXN_NEXTREG(REG_CLIP_WINDOW_CONTROL, 1);
    ZXN_NEXTREG(REG_CLIP_WINDOW_LAYER_2, 0);
    ZXN_NEXTREG(REG_CLIP_WINDOW_LAYER_2, 255);
    ZXN_NEXTREG(REG_CLIP_WINDOW_LAYER_2, 0);
    ZXN_NEXTREG(REG_CLIP_WINDOW_LAYER_2, 191);
}

void *front_end(void)
{
    tune_start(0);
    if (front_house)
        house();
    credits();
    return 0;
}

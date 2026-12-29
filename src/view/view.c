/* The panel, the talk, and what happens to the picture after a pass. */
#include <string.h>
#include "mem/mem.h"
#include "view/view.h"

static uint8_t shown_time, shown_gauge, shown_curtain, shown_lift, shown_wait, shown_room, shown_button;

void *view_load(void)
{
    rooms_make();
    cast_make();
    {
        pic_t p;

        pic_get(PIC_LAB_MACHINE, &p);
        MAP0(PAGE_LAB_0);
        MAP1(p.page);
        memcpy(AT0, AT1 + p.off, 6912);
    }
    return 0;
}

/* --- the panel --------------------------------------------------------------- */

static void digits_draw(void)
{
    uint8_t n = g.time;

    rect_fill(136, 152, 32, 24, C_TIME_PAPER);
    pic_put(PIC_DIGITS_ALL, 136, 152, n / 10 * 24, 24, 0);
    pic_put(PIC_DIGITS_ALL, 152, 152, n % 10 * 24, 24, 0);
    shown_time = n;
}

static void gauge_draw(void)
{
    uint8_t w = g.gauge - 0x30;

    if (w)
        rect_fill(0x30, 162, w, 4, g.gauge >= 0x5F ? C_GAUGE + 1 : C_GAUGE);
    if (w != 0x48)
        rect_fill(g.gauge, 162, 0x48 - w, 4, C_GAUGE_PAPER);
    shown_gauge = g.gauge;
}

void *view_gauge(void)
{
    gauge_draw();
    return 0;
}

static void slot_draw(uint8_t n, uint8_t bright)
{
    uint8_t x = 184 + ((n % 3) << 4), y = 144 + ((n / 3) << 3);

    rect_fill(x, y, 16, 8, C_SLOT);
    pic_add(PIC_PIECES_ALL, x, y, n << 3, 8, bright ? 0 : C_PIECES_DIM - C_PIECES);
}

void slots_draw(void)
{
    uint8_t n;

    for (n = 0; n != PIECES; ++n)
        slot_draw(n, g.placed[n]);
    if (g.key)
        pic_put(PIC_KEY_KEY, 8, 144, 0, 8, 0);
}

void panel_draw(void)
{
    pic_t p;

    pic_get(PIC_PANEL_ALL, &p);
    rect_copy(p.page - 4, 0, PANEL_Y, 0, 64);
    digits_draw();
    gauge_draw();
    slots_draw();
}

/* --- after a pass -------------------------------------------------------------- */

/* The light comes down to the tank in 8 steps, and Rocky gets out. */
static void tank_light(void)
{
    uint8_t i, y, x, k;

    for (i = 0; i != 8; ++i) {
        rect_copy(PAGE_ROOMS + 24, 112, 32 + 8 * i, 24, 32);
        for (y = 32 + 8 * i, k = 32; k; --k, ++y) {
            MAP0(l2 + (y >> 5));
            for (x = 112 + (y & 1); x < 136; x += 2)
                *(AT0 + ((uint16_t)(y & 31) << 8) + x) = C_LIGHT + (i & 7);
        }
        wait50(10);
    }
    rect_copy(PAGE_ROOMS + 24, 112, 88, 24, 32);
}

void *view_pass(void)
{
    uint8_t room = g.who[PLAYER].room;

    if (g.want & WANT_PIECE) {
        uint8_t n;

        for (n = 0; n != PIECES; ++n)
            if (g.placed[n])
                piece_in(n);
    }
    if ((g.want & (WANT_THINGS | WANT_PIECE | WANT_PANEL)) && !(g.want & WANT_ROOM))
        room_build();
    if (g.want & WANT_ROOM && room == 3)
        partner_in();
    if (shown_room != room) {
        shown_room = room;
        shown_curtain = 5;
        shown_lift = 0xFF;
    }
    if (room == 6 && g.tank == NOWHERE && shown_button) {
        shown_button = 0;
        tank_light();
    }
    if (g.tank != NOWHERE)
        shown_button = 1;
    if (room == 3 && g.curtain == 5 && shown_curtain != 5) {
        rect_copy(PAGE_ROOMS + 12, 56, 32, 144, 48);
        partner_in();
        shown_curtain = 5;
    }
    if (room == 3 && g.curtain != shown_curtain) {
        curtain_row(shown_curtain);
        shown_curtain = g.curtain;
        if (g.curtain & 128) {
            partner_out();
            for (room = 1; room != 5; ++room)
                curtain_row(room);
            room = 3;
        }
    }
    if (room == 8)
        pic_put(tick & 1 ? PIC_CANDLE_ONE : PIC_CANDLE_TWO, 216, 16, 0, 8, 0);
    if (room == 10 && g.lamp_on == 2)
        lamp_draw(tick & 4 ? 1 : 2);
    if (g.carried != NOWHERE)
        slot_draw(g.carried, tick & 4);
    if (g.gauge != shown_gauge)
        gauge_draw();
    cast_pass();
    if ((room == 4 || room == 7) && (g.lift != shown_lift || g.lift_wait != shown_wait || g.riding)) {
        shaft_draw();
        shown_lift = g.lift;
        shown_wait = g.lift_wait;
    }
    if (g.time != shown_time) {
        digits_draw();
        click(15);
    }
    return 0;
}

/* --- the talk --------------------------------------------------------------------- */

static uint8_t bubble_x, bubble_y;

static void bubble_draw(void)
{
    uint8_t i;

    rect_fill(bubble_x, bubble_y + 4, 104, 16, C_BUBBLE);
    rect_fill(bubble_x, bubble_y + 4, 1, 16, C_BUBBLE_EDGE);
    rect_fill(bubble_x + 103, bubble_y + 4, 1, 16, C_BUBBLE_EDGE);
    for (i = 0; i != 4; ++i) {
        rect_fill(bubble_x + bubble_cut[i], bubble_y + i, 104 - 2 * bubble_cut[i], 1, i ? C_BUBBLE : C_BUBBLE_EDGE);
        rect_fill(bubble_x + bubble_cut[i], bubble_y + 23 - i, 104 - 2 * bubble_cut[i], 1, i ? C_BUBBLE : C_BUBBLE_EDGE);
        if (i) {
            rect_fill(bubble_x + bubble_cut[i], bubble_y + i, 1, 1, C_BUBBLE_EDGE);
            rect_fill(bubble_x + 103 - bubble_cut[i], bubble_y + i, 1, 1, C_BUBBLE_EDGE);
            rect_fill(bubble_x + bubble_cut[i], bubble_y + 23 - i, 1, 1, C_BUBBLE_EDGE);
            rect_fill(bubble_x + 103 - bubble_cut[i], bubble_y + 23 - i, 1, 1, C_BUBBLE_EDGE);
        }
    }
    for (i = 0; i != 6; ++i)                /* its tail */
        rect_fill(bubble_x + 48 + i, bubble_y + 23 + i, 8 - i, 1, C_BUBBLE);
}

/* A text of the game's own block, which may start below 0xC000 in page PAGE_GAME. */
static void line(uint16_t at, uint8_t n, uint8_t x, uint8_t y, uint8_t colour, uint8_t thick)
{
    text(PAGE_GAME, at - 0x8179, n, x, y, colour, thick);
}

void *view_talk(void)
{
    uint8_t c = g.talk_x >> 3, b = g.talk_y >> 3, n;
    uint16_t at = g.talk;

    voice();
    bubble_y = (b < 5 ? 1 : b - 4) << 3;
    bubble_x = (c < 8 ? 1 : c >= 25 ? 17 : c - 5) << 3;
    for (n = g.talk_lines; n; --n, at += 11) {
        bubble_draw();
        line(at, 11, bubble_x + 8, bubble_y + 8, C_BUBBLE_TEXT, 1);
        wait50(24);
    }
    room_build();
    return 0;
}

/* --- the ends --------------------------------------------------------------------------- */

/* The screen tears from the top, then the line that says why. */
void *view_dead(void)
{
    uint8_t i, y;

    tune_start(0);
    for (i = 28; i; --i) {
        colours_set(DATA_ROOMS + ((uint16_t)g.who[PLAYER].room << 8), ROOM_FIRST, ROOM_COLOURS);
        for (y = 0; y != 64; ++y)
            colour_set(ROOM_FIRST + (y << 1), tear_colours[i & 7]);
        frame_next();
    }
    for (y = 0; y != 192; ++y) {
        rect_fill(0, y, 0, 1, C_WHITE);
        if ((y & 3) == 3)
            frame_next();
    }
    sprites_off();
    wait50(8);
    rect_fill(0, 0, 0, 192, C_BLACK);
    line(0xAB4E + 32 * (g.over - 1), 32, 0, 96, C_YELLOW, 2);
    while (any_key()) frame_next();
    while (!any_key()) frame_next();
    return 0;
}

void *view_won(void)
{
    line(0x9E31, 26, 24, 48, C_WHITE, 2);
    wait50(100);
    return 0;
}

/* The rooms. Each is made once from the original's lists: a picture of one bit a pixel, with our
 * mask over it. */
#include <string.h>
#include "mem/mem.h"
#include "view/view.h"

#define BITS  AT1                       /* PAGE_BITS in MMU1 */
#define FRONT_BITS (AT1 + 0x1000)

static uint8_t flipped(uint8_t b)
{
    uint8_t r = 0, i;

    for (i = 8; i; --i, b >>= 1)
        r = r << 1 | b & 1;
    return r;
}

/* Draws one part: h rows of w bytes. how: 0 copy, 1 OR, 2 with the mask after it. */
static void part_put(const uint8_t *from, uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t how, uint8_t mirror)
{
    const uint8_t *mask;
    uint8_t *to = BITS + ((uint16_t)y << 5) + x, r, i, b, m;
    uint16_t size = (uint16_t)w * h;

    for (r = h; r; --r, to += 32 - w)
        for (i = 0; i != w; ++i, ++to) {
            mask = from + (mirror ? w - 1 - i : i);
            b = *mask;
            m = mask[size];
            if (mirror) {
                b = flipped(b);
                m = flipped(m);
            }
            if (how == 1)
                b |= *to;
            else if (how == 2)
                b |= *to & m;
            *to = b;
            if (i == w - 1)
                from += w;
        }
}

static void list_put(uint8_t room)
{
    const uint8_t *p = AT2 + 0x1E68 + tab_rooms[2 * room] + ((uint16_t)tab_rooms[2 * room + 1] << 8), *from;
    uint8_t n = *p++, high, times, x, y, w, h, how;
    uint16_t at;

    for (; n; --n) {
        high = *p++;
        at = (uint16_t)(high & 31) << 8 | *p++;
        times = high & 128 ? *p++ : 1;
        x = p[0] & 31;
        how = p[0] >> 6;
        y = p[1] << 3;
        h = p[2] >> 4;
        w = p[2] & 15;
        p += 3;
        if (at >= 0x1838)
            continue;           /* Fault: the wall of the shaft was code. The mask has a wall. */
        from = AT2 + 0x27C8 + at;
        for (; times; --times) {
            part_put(from, x, y, w, h << 3, how, high & 32);
            if (high & 64)
                y += h << 3;
            else
                x += w;
        }
    }
}

/* Columns `last` - i become the mirror of `first` + i, or change places with it. */
static void bits_mirror(uint8_t first, uint8_t last, uint8_t n, uint8_t swap)
{
    uint8_t *row = BITS, y, i, a;

    for (y = ROOM_ROWS; y; --y, row += 32)
        for (i = 0; i != n; ++i) {
            a = row[last - i];
            row[last - i] = flipped(row[first + i]);
            if (swap)
                row[first + i] = flipped(a);
        }
}

/* 1024 bytes of bits over 8192 of the mask in MMU0. */
static void bits_over(const uint8_t *bits) __naked __z88dk_fastcall __preserves_regs(iyl,iyh)
{
    (void)bits;
__asm
    ex de,hl
    ld hl,0
over_byte:
    ld a,(de)
    inc de
    or a
    jr z,over_none
    ld c,a
    ld b,8
over_bit:
    rl c
    sbc a,a
    xor (hl)
    ld (hl),a
    inc hl
    djnz over_bit
    jr over_next
over_none:
    add hl,8
over_next:
    ld a,h
    cp 0x20
    jr nz,over_byte
    ret
__endasm;
}
/* The same in C:
static void bits_over(const uint8_t *bits)
{
    uint8_t *to = AT0, i, b;
    uint16_t n;

    for (n = 1024; n; --n)
        for (i = 8, b = *bits++; i; --i, b <<= 1, ++to)
            if (b & 128)
                *to = ~*to;
}
 */

static void room_make(uint8_t room)
{
    uint8_t i;

    memset(BITS, 0, 0x1000);
    if (room == POOL) {
        part_put(AT2 + 0x2A50, 12, 40, 3, 16, 0, 0);
        part_put(AT2 + 0x2B30, 12, 56, 3, 24, 0, 0);
    } else if (room == 12) {
        list_put(9);
        bits_mirror(1, 30, 15, 1);
    } else {
        list_put(room);
        if (room == 3) {
            bits_mirror(0, 31, 16, 0);
            for (i = 0; i != 8; ++i)
                memset(BITS + ((uint16_t)(96 + i) << 5) + 23, 0, 5);
            part_put(AT2 + 0x2D70, 23, 104, 5, 16, 0, 0);
        }
    }
    for (i = 0; i != 4; ++i) {
        MAP0(PAGE_ROOMS + 4 * room + i);
        bits_over(BITS + ((uint16_t)i << 10));
    }
}

void rooms_make(void)
{
    uint8_t room;

    for (room = 0; room != ROOMS; ++room) {
        MAP1(PAGE_BITS);
        MAP2(PAGE_LOW);
        MAP3(PAGE_LOW + 1);
        room_make(room);
    }
}

/* --- what stands in front of people ------------------------------------------ *
 *
 * The original draws these again over a person, with their masks. They are sprites here, cut from
 * the room, so they have its colours. */
front_t fronts[FRONTS];
uint8_t fronts_n, front_key;

/* Sets the bits that hide what is behind: where the original's AND mask is 0. */
static void hide(const uint8_t *mask, uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t mirror)
{
    uint8_t *to = FRONT_BITS + ((uint16_t)y << 5) + x, i, b;

    for (; h; --h, to += 32, mask += w)
        for (i = 0; i != w; ++i) {
            b = ~mask[mirror ? w - 1 - i : i];
            to[i] |= mirror ? flipped(b) : b;
        }
}

static void front_add(uint8_t x, uint8_t y)
{
    fronts[fronts_n].x = x;
    fronts[fronts_n].y = y;
    ++fronts_n;
}

static void front_block(uint8_t x, uint8_t y, uint8_t across, uint8_t down)
{
    uint8_t i;

    for (; down; --down, y += 16)
        for (i = 0; i != across; ++i)
            front_add(x + (i << 4), y);
}

#define LOW(a)  (AT2 + ((a) - 0x4000))
#define HIGH(a) (AT2 + ((a) - 0xE000))

static void fronts_find(uint8_t room)
{
    uint8_t i;

    fronts_n = 0;
    if (room != 0 && room != 1 && room != 6)
        return;
    MAP1(PAGE_BITS);
    memset(FRONT_BITS, 0, 0x1000);
    front_key = room == 6 ? 0x40 : 0x17;
    if (room == 6) {
        MAP2(PAGE_LOW);
        MAP3(PAGE_LOW + 1);
        hide(LOW(0x76C0), 2, 56, 3, 8, 0);
        hide(LOW(0x76C0), 27, 56, 3, 8, 1);
        hide(LOW(0x76F0), 2, 64, 3, 8, 0);
        hide(LOW(0x76F0), 27, 64, 3, 8, 0);
        for (i = 0; i != 3; ++i) {
            hide(LOW(0x7720), 2, 72 + 8 * i, 3, 8, 0);
            hide(LOW(0x7720), 27, 72 + 8 * i, 3, 8, 0);
        }
        front_block(16, 56, 2, 3);
        front_block(216, 56, 2, 3);
        return;
    }
    MAP2(PAGE_HIGH + 1);
    if (room == 0) {
        for (i = 6; i < 30; i += 4)
            hide(HIGH(0xFB58), i, 40, 4, 16, 0);
        front_block(48, 40, 12, 1);
        MAP2(PAGE_LOW);
        for (i = 0; i != 4; ++i) {
            hide(LOW(0x6C30), 14, 64 + 8 * i, 3, 8, 0);
            hide(LOW(0x6C30), 22, 64 + 8 * i, 3, 8, 0);
        }
        front_block(112, 64, 2, 2);
        front_block(176, 64, 2, 2);
    } else {
        hide(HIGH(0xFC10), 1, 16, 3, 40, 0);
        hide(HIGH(0xFC10), 9, 16, 3, 40, 1);
        for (i = 12; i < 27; i += 4)
            hide(HIGH(0xFB58), i, 40, 4, 16, 1);
        front_block(8, 16, 2, 3);
        front_block(72, 16, 2, 3);
        front_block(104, 40, 8, 1);
    }
}

/* Cuts them from the room. */
static void fronts_make(uint8_t room)
{
    uint8_t n, r, i, y, x, *to;
    const uint8_t *from, *bits;

    MAP2(PAGE_BITS);
    MAP3(PAGE_FRONT);
    for (n = 0; n != fronts_n; ++n) {
        to = AT3 + ((uint16_t)n << 8);
        x = fronts[n].x;
        for (r = 0, y = fronts[n].y; r != 16; ++r, ++y) {
            MAP1(PAGE_ROOMS + 4 * room + (y >> 5));
            from = AT1 + ((uint16_t)(y & 31) << 8) + x;
            bits = AT2 + 0x1000 + ((uint16_t)y << 5);
            for (i = 0; i != 16; ++i, ++to, ++from)
                *to = bits[(uint8_t)(x + i) >> 3] & 0x80 >> (x + i & 7) ? *from : PIC_TRANSPARENT;
        }
        upload(SLOT_FRONT + n, PAGE_FRONT, n);
    }
}

/* --- the things in a room -------------------------------------------------------- */

void things_draw(void)
{
    uint8_t room = g.who[PLAYER].room, n;
    entry_t *e = g.entry + g.first[room];
    thing_t *t = g.thing;
    uint16_t pic;

    for (n = g.entries[room]; n; --n, ++e)
        if (e->there) {
            pic = e->picture == 0xFD30 ? PIC_DOORS_ARCH : e->picture == 0xFD60 ? PIC_DOORS_LOW
                : e->picture == 0xFC88 ? PIC_DOORS_SIDE : PIC_KEY_KEY;
            pic_put(pic, e->column << 3, e->row << 3, 0, e->h << 3, e->mirror ? PUT_MIRROR : 0);
        }
    if (room == 5 && g.button)
        pic_put(PIC_SIGNS_PRESS, 128, 56, 0, 8, 0);
    for (n = 0; n != PIECES + 1; ++n, ++t)
        if (t->room == room)
            pic_put(PIC_PIECES_ALL, t->x, t->y, n << 3, 8, 0);
}

void lamp_draw(uint8_t lit)
{
    rect_fill(80 + 48 * g.lamp, 40, 8, 8, C_LAMP + lit);
}

/* --- the lift ---------------------------------------------------------------------- */

#define CAGE_ROWS 48

/* The player in the cage, cut where the cage is cut: rows from y to `end` of a band. The common
 * colours have those of the two. */
static void rider_draw(uint8_t x, int16_t at, uint8_t y, uint8_t end)
{
    uint8_t t = pose_of[PLAYER], i, c, flip = g.who[PLAYER].flip;
    const uint8_t *q;
    uint8_t *to;

    if (t == 0xFF)
        return;
    for (; y != end; ++y) {
        if (y < at || y >= at + 32)
            continue;
        MAP0(PAGE_SHAFT);
        MAP1(PAGE_CAST + (t >> 5));
        to = AT0 + ((uint16_t)(y & 31) << 8) + x;
        q = AT1 + ((uint16_t)(t & 31) << 8) + ((uint16_t)(uint8_t)(y - at) << 4);
        for (i = 0; i != 16; ++i, ++to) {
            c = q[flip ? 15 - i : i];
            if (c != PIC_TRANSPARENT)
                *to = C_PARTNER + (c & 15);
        }
    }
}

/* The shaft with the cage where the lift is. It is put together in PAGE_SHAFT first. */
void shaft_draw(void)
{
    uint8_t room = g.who[PLAYER].room, x, y0, y1, y, top, i, from, keep = l2;
    int16_t cage;

    if (room == 4) {
        x = 176;
        y1 = 96;
        cage = (int16_t)g.lift - 56;            /* its top */
    } else {
        x = 168;
        y1 = 88;
        cage = (int16_t)g.lift + 40;
    }
    y0 = 8;
    l2 = PAGE_SHAFT - (y0 >> 5);
    /* Three pages would be needed for its rows, so it goes in bands of 32. */
    for (y = y0; y < y1; y = (y & 0xE0) + 32) {
        i = (y & 0xE0) + 32;
        if (i > y1)
            i = y1;
        l2 = PAGE_SHAFT - (y >> 5);
        rect_copy(PAGE_ROOMS + 4 * room, x, y, 24, i - y);
        if (cage > y) {                         /* the rope */
            top = cage > i ? i : (uint8_t)cage;
            rect_fill(x + 11, y, 2, top - y, C_ROPE);
        }
        if (cage < i && cage + CAGE_ROWS > y) {
            from = cage < y ? (uint8_t)(y - cage) : 0;
            top = cage < y ? y : (uint8_t)cage;
            pic_put(PIC_CAGE_LIFT, x, top, from,
                    cage + CAGE_ROWS > i ? i - top : (uint8_t)(cage + CAGE_ROWS) - top, 0);
            if (g.lift_wait > 1 && g.lift_wait < 50) {
                from = cage + 8 < y ? (uint8_t)(y - cage - 8) : 0;
                top = cage + 8 < y ? y : (uint8_t)(cage + 8);
                if (top < i && from < 40)
                    pic_put(g.lift_wait == 49 || g.lift_wait == 2 ? PIC_LIFT_HALF : PIC_LIFT_OPEN,
                            x, top, from, i - top < 40 - from ? i - top : 40 - from, 0);
            }
            if (g.riding)
                rider_draw(x, cage + 16, y, i);
        }
        l2 = keep;
        rect_copy(PAGE_SHAFT - (y >> 5), x, y, 24, i - y);
    }
}

/* --- the machine behind the curtain -------------------------------------------------- *
 *
 * 144x48, in a page with 256 pixels a row. */
void curtain_row(uint8_t row)
{
    uint8_t *to, y = 32 + (row << 3), r;

    for (r = 0; r != 8; ++r, ++y) {
        MAP0(l2 + (y >> 5));
        MAP1(PAGE_LAB);
        to = AT0 + ((uint16_t)(y & 31) << 8) + 56;
        memcpy(to, AT1 + ((uint16_t)(row << 3 | r) * 144), 144);
    }
}

/* A picture's rows into the machine's page. */
static void lab_put(uint16_t pic, uint8_t from, uint8_t rows, uint8_t x, uint8_t y)
{
    pic_t p;
    const uint8_t *q;
    uint8_t *to, i;

    pic_get(pic, &p);
    MAP0(PAGE_LAB);
    MAP1(p.page);
    q = AT1 + p.off + (uint16_t)from * p.w;
    for (; rows; --rows, ++y)
        for (to = AT0 + (uint16_t)y * 144 + x, i = (uint8_t)p.w; i; --i, ++to, ++q)
            if (*q != PIC_TRANSPARENT)
                *to = *q;
}

void piece_in(uint8_t n)
{
    lab_put(PIC_PIECES_ALL, n << 3, 8, (n % 3) << 4, (n / 3) << 3);
}

/* The partner gets out of the machine. */
void partner_out(void)
{
    uint8_t y;
    uint16_t at;

    MAP0(PAGE_LAB);
    MAP1(PAGE_LAB_0);
    for (y = 32, at = 8 * 144 + 72; y; --y, at += 144)
        memcpy(AT0 + at, AT1 + at, 16);
}

/* And is in it again behind the curtain. */
void partner_in(void)
{
    uint8_t y, i, n = janet ? T_BRAD : T_JANET;
    const uint8_t *q;
    uint8_t *to;

    MAP0(PAGE_LAB);
    MAP1(PAGE_CAST + (n >> 5));
    q = AT1 + ((uint16_t)(n & 31) << 8);
    for (y = 8; y != 40; ++y)
        for (to = AT0 + (uint16_t)y * 144 + 72, i = 16; i; --i, ++to, ++q)
            if (*q != PIC_TRANSPARENT)
                *to = C_PARTNER + (*q & 15);
}

void *view_new(void)
{
    MAP0(PAGE_LAB);
    MAP1(PAGE_LAB_0);
    memcpy(AT0, AT1, 6912);
    partner_in();
    tick = 0;
    return 0;
}

/* --- a room ---------------------------------------------------------------------------- */

void room_build(void)
{
    uint8_t room = g.who[PLAYER].room, i;

    l2_other();
    rect_copy(PAGE_ROOMS + 4 * room, 0, 0, 0, ROOM_ROWS);
    panel_draw();
    if (room == 3)
        for (i = 5; i != (uint8_t)(g.curtain & 128 ? 255 : g.curtain); --i)
            curtain_row(i);
    if (room == 4 || room == 7)
        shaft_draw();
    things_draw();
    l2_show();
}

/* Another room: seen in white and black by turns, then in its colours. */
void *view_room(void)
{
    uint8_t room = g.who[PLAYER].room, i, k;
    uint16_t c;

    sprites_off();
    colours_dark();
    fronts_find(room);
    fronts_make(room);
    ups = fronts_n;
    room_build();
    for (i = 0; i != 6; ++i)
        for (k = 0; k != 2; ++k) {
            /* the brightness of each colour, then the opposite */
            for (c = 0; c != ROOM_COLOURS; ++c) {
                MAP1(PAGE_DATA);
                colour_set(ROOM_FIRST + (uint8_t)c, (AT1[DATA_ROOMS + ((uint16_t)room << 8) + 2 * c] & 0x92 ? 0xFF : 0) ^ (k ? 0xFF : 0));
            }
            frame_next();
        }
    colours_set(DATA_ROOMS + ((uint16_t)room << 8), ROOM_FIRST, ROOM_COLOURS);
    colours_set(DATA_COMMON, 0, 96);
    if (room == 0 || room == 1 || room == 6) {      /* the sprites of the room have its colours */
        ZXN_NEXTREG(REG_PALETTE_CONTROL, RPC_SELECT_SPRITES_PALETTE_0);
        MAP1(PAGE_DATA);
        ZXN_NEXTREG(REG_PALETTE_INDEX, ROOM_FIRST);
        for (c = 0; c != 2 * ROOM_COLOURS; ++c)
            ZXN_NEXTREGA(REG_PALETTE_VALUE_16, AT1[DATA_ROOMS + ((uint16_t)room << 8) + c]);
        ZXN_NEXTREG(REG_PALETTE_CONTROL, RPC_SELECT_LAYER_2_PALETTE_0);
    }
    cast_snap();
    return 0;
}

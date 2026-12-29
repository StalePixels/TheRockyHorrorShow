/* Drawing on Layer 2, 256x192. A page of it has 32 rows. */
#include <string.h>
#include "mem/mem.h"
#include "dma/dma.h"
#include "game.h"

uint8_t l2 = PAGE_L2_A, l2_shown = PAGE_L2_A;

void l2_show(void)
{
    ZXN_NEXTREGA(REG_LAYER_2_RAM_PAGE, l2 >> 1);
    l2_shown = l2;
}

void l2_other(void)
{
    l2 = l2_shown == PAGE_L2_A ? PAGE_L2_B : PAGE_L2_A;
}

uint8_t orig(uint8_t page, uint16_t at)
{
    MAP1(page + (uint8_t)(at >> 13));
    return AT1[at & 0x1FFF];
}

static uint8_t *row_at(uint8_t x, uint8_t y)
{
    MAP0(l2 + (y >> 5));
    return AT0 + ((uint16_t)(y & 31) << 8) + x;
}

void rect_fill(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t colour)
{
    for (; h; --h, ++y)
        memset(row_at(x, y), colour, w ? w : 256);
}

void rect_copy(uint8_t from, uint8_t x, uint8_t y, uint8_t w, uint8_t h)
{
    uint8_t *to;

    for (; h; --h, ++y) {
        to = row_at(x, y);
        MAP1(from + (y >> 5));
        if (w)
            memcpy(to, to + 0x2000, w);
        else if (!(y & 31) && h >= 32) {
            sp_dma_copy(to + 0x2000, to, 8192);
            y += 31;
            h -= 31;
        } else
            memcpy(to, to + 0x2000, 256);
    }
}

static uint8_t row_w;

/* row_w pixels without the clear ones. */
static void row_put(const uint8_t *from, uint8_t *to) __naked __z88dk_callee __preserves_regs(iyl,iyh)
{
    (void)from; (void)to;
__asm
    pop bc
    pop hl
    pop de
    push bc
    ld a,(_row_w)
    ld c,a
    ld b,0
    ld a,0xE3
    ldirx
    ret
__endasm;
}

/* The same from right to left: `from` is the last pixel. */
static void row_put_mirror(const uint8_t *from, uint8_t *to) __naked __z88dk_callee __preserves_regs(iyl,iyh)
{
    (void)from; (void)to;
__asm
    pop bc
    pop hl
    pop de
    push bc
    ld a,(_row_w)
    ld c,a
    ld b,0
    ld a,0xE3
    lddrx
    ret
__endasm;
}
/* The same in C:
static void row_put(const uint8_t *from, uint8_t *to)
{
    uint8_t n;

    for (n = row_w; n; --n, ++from, ++to)
        if (*from != PIC_TRANSPARENT)
            *to = *from;
}

static void row_put_mirror(const uint8_t *from, uint8_t *to)
{
    uint8_t n;

    for (n = row_w; n; --n, --from, ++to)
        if (*from != PIC_TRANSPARENT)
            *to = *from;
}
 */

void pic_put(uint16_t n, uint8_t x, uint8_t y, uint8_t from, uint8_t rows, uint8_t how)
{
    pic_t p;
    const uint8_t *q;

    pic_get(n, &p);
    row_w = (uint8_t)p.w;
    q = AT1 + p.off + (uint16_t)from * row_w;
    if (how & PUT_MIRROR)
        q += row_w - 1;
    MAP1(p.page);
    for (; rows; --rows, ++y, q += row_w)
        if (how & PUT_MIRROR)
            row_put_mirror(q, row_at(x, y));
        else
            row_put(q, row_at(x, y));
}

/* Its colours are `add` indexes further on. */
void pic_add(uint16_t n, uint8_t x, uint8_t y, uint8_t from, uint8_t rows, uint8_t add)
{
    pic_t p;
    const uint8_t *q;
    uint8_t *to, i;

    pic_get(n, &p);
    q = AT1 + p.off + (uint16_t)from * p.w;
    MAP1(p.page);
    for (; rows; --rows, ++y)
        for (to = row_at(x, y), i = (uint8_t)p.w; i; --i)
            *to++ = *q++ + add;
}

void screen_put(uint16_t pic)
{
    pic_t p;

    pic_get(pic, &p);
    rect_copy(p.page, 0, 0, 0, 192);
}

/* thick 0: as the ROM has it. 1: bold. 2: bolder. */
void letter(uint8_t x, uint8_t y, uint8_t c, uint8_t colour, uint8_t thick)
{
    const uint8_t *f = AT1 + DATA_FONT + ((uint16_t)(uint8_t)(c - 32) << 3);
    uint8_t *to, i, r, b;

    for (r = 8; r; --r, ++y) {
        to = row_at(x, y);
        MAP1(PAGE_DATA);
        b = *f++;
        if (thick) b |= b >> 1;
        if (thick > 1) b |= b >> 1;
        for (i = 8; i; --i, b <<= 1, ++to)
            if (b & 128)
                *to = colour;
    }
}

void text(uint8_t page, uint16_t at, uint8_t n, uint8_t x, uint8_t y, uint8_t colour, uint8_t thick)
{
    for (; n; --n, x += 8)
        letter(x, y, orig(page, at++) & 127, colour, thick);
}

/* --- colours of Layer 2 ----------------------------------------------------- */

void colour_set(uint8_t index, uint8_t colour)
{
    ZXN_NEXTREG(REG_PALETTE_CONTROL, RPC_SELECT_LAYER_2_PALETTE_0);
    ZXN_NEXTREGA(REG_PALETTE_INDEX, index);
    ZXN_NEXTREGA(REG_PALETTE_VALUE_8, colour);
}

void colours_dark(void)
{
    uint8_t i = 0;

    do
        colour_set(i, 0);
    while (++i);
}

void colours_set(uint16_t data, uint8_t first, uint16_t n)
{
    const uint8_t *p = AT1 + data;

    MAP1(PAGE_DATA);
    ZXN_NEXTREG(REG_PALETTE_CONTROL, RPC_SELECT_LAYER_2_PALETTE_0);
    ZXN_NEXTREGA(REG_PALETTE_INDEX, first);
    for (; n; --n) {
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, *p++);
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, *p++);
    }
}

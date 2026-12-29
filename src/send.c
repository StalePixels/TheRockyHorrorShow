/* Sprites and their patterns, to the hardware in the vertical blank. */
#include <z80.h>
#include "game.h"

uint8_t sprites[128 * 5], sprites_n;
uint8_t up_page[UPLOADS], up_at[UPLOADS], up_slot[UPLOADS], ups;
volatile uint8_t ready;
static uint8_t shown;           /* sprites of the last picture */
uint8_t sent;                   /* pictures sent, for the test */

/* 256 bytes to the pattern RAM. */
static void pattern_out(const uint8_t *from) __naked __z88dk_fastcall __preserves_regs(d,e,iyl,iyh)
{
    (void)from;
__asm
    ld bc,0x5B
    ld a,16
pattern_next:
    outinb
    outinb
    outinb
    outinb
    outinb
    outinb
    outinb
    outinb
    outinb
    outinb
    outinb
    outinb
    outinb
    outinb
    outinb
    outinb
    dec a
    jp nz,pattern_next
    ret
__endasm;
}
/* The same in C:
static void pattern_out(const uint8_t *from)
{
    uint16_t n;

    for (n = 256; n; --n)
        IO_SPRITE_PATTERN = *from++;
}
 */

void upload(uint8_t slot, uint8_t page, uint8_t at)
{
    if (ups == UPLOADS)
        return;
    up_slot[ups] = slot;
    up_page[ups] = page;
    up_at[ups++] = at;
}

void sprites_off(void)
{
    sprites_n = 0;
    frame_next();
}

void send_frame(void)
{
    uint8_t i, old;
    const uint8_t *p;
    uint16_t n;

    if (!ready)
        return;
    if (ups) {
        old = ZXN_READ_REG(REG_MMU3);
        for (i = 0; i != ups; ++i) {
            MAP3(up_page[i]);
            IO_SPRITE_SLOT = up_slot[i];
            pattern_out((const uint8_t *)(0x6000 + ((uint16_t)up_at[i] << 8)));
        }
        ups = 0;
        MAP3(old);
    }
    IO_SPRITE_SLOT = 0;
    p = sprites;
    for (n = (uint16_t)sprites_n * 5; n > 250; n -= 250, p += 250)
        z80_otir(p, 0x57, 250);
    if (n)
        z80_otir(p, 0x57, (uint8_t)n);
    for (i = sprites_n; i < shown; ++i) {       /* a hidden one has five bytes too */
        IO_57 = 0;
        IO_57 = 0;
        IO_57 = 0;
        IO_57 = 0x40;
        IO_57 = 0;
    }
    shown = sprites_n;
    ++sent;
    ready = 0;
}

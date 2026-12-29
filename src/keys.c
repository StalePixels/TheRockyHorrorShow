/* The controls. A table of the original has a port and a bit for each of fire, up, down, left and
 * right. */
#include <z80.h>
#include "game.h"

uint8_t controls;
uint8_t own_keys[10];

uint8_t key(uint8_t row, uint8_t bit)
{
    return !(z80_inp((uint16_t)row << 8 | 0xFE) & bit);
}

uint8_t coin(void) __naked __preserves_regs(b,c,d,e,h,iyl,iyh)
{
__asm
    ld a,r
    and 1
    ld l,a
    ret
__endasm;
}
/* The same in C, with another counter:
uint8_t coin(void)
{
    static uint8_t r;

    return ++r & 1;
}
 */

uint8_t any_key(void)
{
    return (z80_inp(0x00FE) & 31) != 31;
}

uint8_t keys_read(void)
{
    static const uint8_t what[5] = { FIRE, UP, DOWN, LEFT, RIGHT };
    const uint8_t *t;
    uint8_t i, r = 0;

    if (controls == 1)
        return z80_inp(0x001F) & 31;
    if (controls == KEYS_CURSOR) {
        if (key(0xFE, 1)) {
            if (key(0xEF, 4)) r |= RIGHT;
            if (key(0xEF, 8)) r |= UP;
            if (key(0xEF, 16)) r |= DOWN;
            if (key(0xF7, 16)) r |= LEFT;
        }
        if (key(0x7F, 1)) r |= FIRE;
        return r;
    }
    t = controls == KEYS_OWN ? own_keys : tab_keys + 10 * controls;
    for (i = 0; i != 5; ++i, t += 2)
        if (key(t[0], t[1]))
            r |= what[i];
    return r;
}

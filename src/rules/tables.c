/* The random numbers, and small tables of the banks, in main memory.
 *
 * WORKAROUND(z88dk bank-array-integer-range): the plain form has each table where it is used. In a
 * bank, z80asm warns for each index into it. */
#include "rules/rules.h"

const uint8_t people_cells[PEOPLE] = { 2, 4, 2, 3, 5, 2, 2, 2 };
/* How long the original takes, measured with test/rules/time.lua. A pass, in 1/16 of a frame: with the
 * player alone in the room, and more for each person in it. Then the change to a room, in frames. */
const uint8_t room_cost[ROOMS] = { 61, 52, 52, 52, 54, 52, 70, 53, 53, 52, 52, 52, 52, 92 };
const uint8_t people_cost[PEOPLE] = { 6, 15, 8, 13, 17, 0, 0, 11 };
const uint8_t room_change[ROOMS] = { 30, 30, 30, 35, 27, 26, 30, 27, 30, 27, 28, 27, 46, 24 };

/* Where Eddie rides, by room: 0 is nowhere. */
const uint8_t eddie_y0[12] = { 0, 0x55, 0x55, 0x3F, 0, 0x49, 0x4B, 0x49, 0, 0, 0, 0x49 };
const uint8_t eddie_y1[12] = { 0, 0x55, 0x55, 0x5D, 0, 0x53, 0x55, 0x53, 0, 0, 0, 0x53 };

uint8_t chance(void)
{
    seed *= 43;
    return (uint8_t)(seed >> 8);
}

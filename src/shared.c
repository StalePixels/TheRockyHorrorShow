/* Small tables of the banks view and front, in main memory.
 *
 * WORKAROUND(z88dk bank-array-integer-range): the plain form has each table where it is used. In a
 * bank, z80asm warns for each index into it. */
#include "game.h"

const uint8_t slot_of[PEOPLE] = { 0, 2, 6, 8, 12, 18, 20, 22 };
uint8_t pose_of[PEOPLE];
uint8_t order[16], order_keys[16];
uint8_t float_x[4], float_y[4];

const uint8_t bubble_cut[4] = { 5, 3, 2, 1 };          /* the round corners of the speech bubble */
const uint8_t tear_colours[8] = { 0x00, 0x03, 0xE0, 0xE2, 0x1C, 0x1F, 0xFC, 0xFF };

const uint8_t menu_inks[8] = { C_BLACK, C_BLUE, C_RED, C_MAGENTA, C_GREEN, C_CYAN, C_YELLOW, C_WHITE };
uint8_t chosen[5];
const uint8_t key_rows[8] = { 0x7F, 0xFE, 0xBF, 0xFD, 0xDF, 0xFB, 0xEF, 0xF7 };
const uint8_t key_places[5] = { 0, 8, 6, 2, 4 };

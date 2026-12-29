/* What the program is made of: the memory plan, the clock, the sound, the keys and the picture.
 * rules/rules.h has the rules. */
#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include <arch/zxn.h>
#include "spooge.h"
#include "rules/rules.h"

/* --- memory: 8K pages, beside those of SPO/OGE in spooge.h ----------------
 *
 * 18 to 23     Layer 2, one picture
 * 32, 33       bank front
 * 43           the room in one bit a pixel from 0, and what stands in front of people from 0x1000
 * 44 to 47     banks rules and view
 * 48 to 58     the original (tools/tables.py)
 * 59 to 79     finished pictures (tools/tables.py)
 * 80 to 85     the title picture
 * 86 to 90     everybody as sprite patterns
 * 91           the patterns of what stands in front of people in this room
 * 92, 93       the picture behind the curtain, as it is now and as it was
 * 94           the lift's shaft while it is drawn
 * 95           colours and letters: DATA_* below
 * 96 to 151    the rooms, 256x128, 4 pages each
 * 152 to 157   Layer 2, the other picture
 */
#define BANK_FRONT  16
#define BANK_RULES  22
#define BANK_VIEW   23

#define PAGE_L2_A   SPO_PAGE_L2
#define PAGE_BITS   43
#define PAGE_LOW    48              /* 0x4000 of the original */
#define PAGE_GAME   50              /* 0x8179 */
#define PAGE_HIGH   53              /* 0xC000 of bank 0 */
#define PAGE_TUNE   56              /* 0xE000 of bank 1 */
#define PAGE_BANK1  55
#define PAGE_BANK3  57
#define PAGE_TITLE  80
#define PAGE_CAST   86
#define PAGE_FRONT  91
#define PAGE_LAB    92
#define PAGE_LAB_0  93
#define PAGE_SHAFT  94
#define PAGE_DATA   95
#define PAGE_ROOMS  96

/* page PAGE_DATA. A colour has 2 bytes, as in an .nxp file. */
#define DATA_ROOMS   0              /* 256 bytes a room */
#define DATA_COMMON  3584
#define DATA_GATE    4096
#define DATA_LOADING 4608
#define DATA_FONT    5120
#define PAGE_L2_B   152

/* data/rooms.bin: the masks of the rooms, then 128 colours of each room */
#define SIZE_ROOM   32768UL
#define SIZE_ROOMS  (ROOMS * SIZE_ROOM)
#define ROOM_COLOURS 128
#define ROOM_FIRST  96
#define SIZE_OWN    (SIZE_ROOMS + ROOMS * 2UL * ROOM_COLOURS)

#define MAP0(p) ZXN_NEXTREGA(REG_MMU0, (p))     /* 0x0000 */
#define MAP1(p) ZXN_NEXTREGA(REG_MMU1, (p))     /* 0x2000 */
#define MAP2(p) ZXN_NEXTREGA(REG_MMU2, (p))     /* 0x4000 */
#define MAP3(p) ZXN_NEXTREGA(REG_MMU3, (p))     /* 0x6000 */
#define AT0 ((uint8_t *)0x0000)
#define AT1 ((uint8_t *)0x2000)
#define AT2 ((uint8_t *)0x4000)
#define AT3 ((uint8_t *)0x6000)

/* The start loads everything, then no file is read. MMU0 to MMU3 are windows from then on. */
void load_all(void);                            /* load.c */
extern uint8_t tab_rooms[26], tab_keys[60];

/* --- the clock: main.c ----------------------------------------------------
 * The unit is 1/256 of a fiftieth of a second. */
extern uint16_t frame_time;
extern volatile uint8_t playing;    /* the clocks of the rules run */
uint16_t frame_next(void);          /* shows the sprites; the units since the last picture */
void wait50(uint16_t n);
void clock_sync(void);              /* after a sound: the time that went by does not count */

/* --- sound.c -------------------------------------------------------------- */
void tune_start(uint16_t state);    /* the address of its start values, 0: silence */
extern volatile uint16_t tune_at;   /* where its first voice is */
void tune_tick(void);
void voice(void);
void ay(uint8_t r, uint8_t v);
void click(uint8_t n);

/* --- keys.c --------------------------------------------------------------- */
#define KEYS_OWN 4
#define KEYS_CURSOR 5
extern uint8_t controls;            /* 0 to 5 */
extern uint8_t own_keys[10];        /* port and bit for fire, up, down, left, right */
uint8_t keys_read(void);
uint8_t key(uint8_t row, uint8_t bit);
uint8_t any_key(void);

/* --- send.c: to the hardware in the vertical blank ------------------------- */
#define UPLOADS 64
extern uint8_t sprites[128 * 5], sprites_n;
extern uint8_t up_page[UPLOADS], up_at[UPLOADS], up_slot[UPLOADS], ups;
extern volatile uint8_t ready;
void send_frame(void);
void upload(uint8_t slot, uint8_t page, uint8_t at);        /* a pattern at `at` * 256 */
void sprites_off(void);

/* --- draw.c: Layer 2 -------------------------------------------------------
 * `l2` is the first page of the picture that is drawn on. The functions use MMU0 and MMU1. */
extern uint8_t l2, l2_shown;
void l2_show(void);                             /* shows l2 */
void l2_other(void);                            /* l2 is the one that is not shown */
void rect_fill(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t colour);     /* w 0: 256 */
/* From a picture of 256 pixels a row that starts at page `from`, to the same place. */
void rect_copy(uint8_t from, uint8_t x, uint8_t y, uint8_t w, uint8_t h);
#define PUT_MIRROR 1
void pic_put(uint16_t n, uint8_t x, uint8_t y, uint8_t from, uint8_t rows, uint8_t how);
void pic_add(uint16_t n, uint8_t x, uint8_t y, uint8_t from, uint8_t rows, uint8_t add);
void screen_put(uint16_t pic);                  /* 256x192 */
void letter(uint8_t x, uint8_t y, uint8_t c, uint8_t colour, uint8_t thick);
/* n letters of the original at an address of a bank with first page `page` for `first`. */
void text(uint8_t page, uint16_t at, uint8_t n, uint8_t x, uint8_t y, uint8_t colour, uint8_t thick);
uint8_t orig(uint8_t page, uint16_t at);
void colours_dark(void);
void colours_set(uint16_t data, uint8_t first, uint16_t n);     /* from DATA_* */
void colour_set(uint8_t index, uint8_t colour);

/* Colours of the program: gfx/palettes/common.nxp has them (tools/art/palette.py). */
#include "colours.h"

/* --- bank view -------------------------------------------------------------- */
void *view_load(void);
void *view_new(void);           /* a new game */
void *view_room(void);          /* the player's room, with the flashes */
void *view_pass(void);          /* after a pass */
void *view_frame(uint8_t part); /* `part` 16ths of the pass */
void *view_talk(void);
void *view_dead(void);
void *view_gauge(void);
void *view_won(void);

/* --- bank front -------------------------------------------------------------- */
void *front_start(void);        /* from the gate to the start of a game */
void *front_end(void);          /* 1: with the house that takes off, then the credits */
extern uint8_t front_house;
extern uint8_t janet;

#endif

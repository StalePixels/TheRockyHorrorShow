/* Everything that the game reads, once, after the start-up. */
#include <string.h>
#include "mem/mem.h"
#include "file/file.h"
#include "game.h"

uint8_t tab_places[0x70], tab_doors[0xA1], tab_floats[16];
uint8_t tab_rooms[26], tab_keys[60];

static void own_read(uint8_t page, uint16_t n)
{
    MAP3(page);
    sp_nex_data_read(AT3, n);
}

/* A table of the original's region from 0x8179. */
static void table(uint8_t *to, uint16_t from, uint8_t n)
{
    for (from -= 0x8179; n; --n, ++from)
        *to++ = sp_peek(from, PAGE_GAME);
}

/* The colours of a set, by way of the second palette of Layer 2, which nothing shows. */
static void colours_read(uint8_t set, uint16_t to, uint16_t n)
{
    uint16_t i;
    uint8_t *p = AT3 + to;

    load_palette(set, RPC_SELECT_LAYER_2_PALETTE_1);
    MAP3(PAGE_DATA);
    ZXN_NEXTREG(REG_PALETTE_CONTROL, RPC_SELECT_LAYER_2_PALETTE_1);
    for (i = 0; i != n; ++i) {
        ZXN_NEXTREGA(REG_PALETTE_INDEX, (uint8_t)i);
        *p++ = ZXN_READ_REG(REG_PALETTE_VALUE_8);
        *p++ = ZXN_READ_REG(REG_PALETTE_VALUE_16);
    }
}

void load_all(void)
{
    static const uint8_t groups[] = { GROUP_CAST, GROUP_MORE, GROUP_LOW, GROUP_GATE, GROUP_TITLE, GROUP_KEY };
    uint8_t i, old3 = sp_mmu_slot_get(3);

    for (i = 0; i != 6; ++i) {                  /* the start-up has the title on Layer 2 */
        MAP2(PAGE_L2_A + i);
        MAP3(PAGE_TITLE + i);
        memcpy(AT3, AT2, 8192);
    }
    MAP2(10);
    MAP3(PAGE_DATA);
    memcpy(AT3 + DATA_FONT, (uint8_t *)0x3D00, 768);    /* the ROM's letters */
    MAP3(old3);
    for (i = 0; i != sizeof groups; ++i)
        load_group(groups[i]);
    load_palette(SET_CAST, RPC_SELECT_SPRITES_PALETTE_0);
    colours_read(SET_COMMON, DATA_COMMON, 96);
    colours_read(SET_GATE, DATA_GATE, 256);
    colours_read(SET_LOADING, DATA_LOADING, 256);
    sp_nex_data_seek(0UL - SIZE_OWN);
    for (i = 0; i != ROOMS * 4; ++i)
        own_read(PAGE_ROOMS + i, 8192);
    own_read(PAGE_DATA, ROOMS * 256);
    MAP3(old3);
    table(tab_places, 0xB6AB, sizeof tab_places);
    table(tab_doors, 0xB71B, sizeof tab_doors);
    table(tab_floats, 0x8A4B, sizeof tab_floats);
    table(tab_rooms, 0x8270, sizeof tab_rooms);
    table(tab_keys, 0x9617, sizeof tab_keys);
}

/* The tune, from the original's bytes, and the sounds of the beeper. */
#include "mem/mem.h"
#include "game.h"

/* --- the tune -------------------------------------------------------------- *
 *
 * docs/map.md has the format. Page PAGE_TUNE is in MMU3 while a function here reads it. */
#define TUNE(a) (*(uint8_t *)(0x6000 + (uint16_t)((a) - 0xE000)))
#define NOTES_HIGH 0xEC4F
#define NOTES_LOW  0xECCF
#define PARTS      0xEEFE
#define REGISTERS  0xE22F           /* 14 values, the last register first */

typedef struct {
    uint16_t at;
    uint8_t shape, age;             /* age 0: no sound */
} voice_t;

static voice_t voices[3];
static uint8_t part, row_wait, running;
volatile uint16_t tune_at;

void ay(uint8_t r, uint8_t v)
{
    IO_FFFD = r;
    IO_BFFD = v;
}

void tune_start(uint16_t state)
{
    uint8_t i, old;

    running = 0;
    if (!state) {
        ay(7, 0xFF);
        return;
    }
    old = ZXN_READ_REG(REG_MMU3);
    MAP3(PAGE_TUNE);
    if (state == 0xE23D)
        for (i = 0; i != 14; ++i)
            ay(13 - i, TUNE(REGISTERS + i));
    for (i = 0; i != 3; ++i) {
        voices[i].shape = TUNE(state + 1 + i);
        voices[i].age = TUNE(state + 4 + i);
        voices[i].at = TUNE(state + 14 + 2 * i) | (uint16_t)TUNE(state + 15 + 2 * i) << 8;
    }
    part = TUNE(state + 7);
    row_wait = TUNE(state + 8);
    MAP3(old);
    tune_at = voices[0].at;
    running = 1;
}

/* The next row of a voice. */
static void voice_row(uint8_t n)
{
    voice_t *v = voices + n;
    uint8_t c;

    for (;;) {
        c = TUNE(v->at);
        if (c < 0x80) {
            ay(n << 1, TUNE(NOTES_LOW + c));
            ay((n << 1) + 1, TUNE(NOTES_HIGH + c));
            v->age = 1;
            ++v->at;
            return;
        }
        if (c < 0x90) {
            ++v->at;
            if (!(c & 1)) {
                v->age = 0;
                ay(n << 1, 0);
                ay((n << 1) + 1, 0);
            }
            return;
        }
        if ((c & 0xF0) == 0xD0) {
            v->shape = c & 15;
            ay(7, 0xF8);
        } else if ((c & 15) == part) {
            v->at = TUNE(PARTS + 2 * part) | (uint16_t)TUNE(PARTS + 1 + 2 * part) << 8;
            if (++part == 9)
                part = 0;
            return;
        }
        ++v->at;
    }
}

static void voice_level(uint8_t n)
{
    voice_t *v = voices + n;
    uint8_t t = v->age, l;

    if (!t)
        return;
    if (v->shape == 5)
        l = t < 3 ? 15 - (t >> 1) : 12;
    else
        l = 15 ^ (t >> (v->shape == 1 || v->shape == 4 ? 2 : 3) & 15);
    ++v->age;
    ay(8 + n, l);
}

/* 50 times a second, in the interrupt. */
void tune_tick(void)
{
    uint8_t n, old;

    if (!running)
        return;
    old = ZXN_READ_REG(REG_MMU3);
    MAP3(PAGE_TUNE);
    if (++row_wait == 9) {
        row_wait = 0;
        for (n = 0; n != 3; ++n)
            voice_row(n);
        tune_at = voices[0].at;
    }
    for (n = 0; n != 3; ++n)
        voice_level(n);
    MAP3(old);
}

/* --- the beeper -------------------------------------------------------------- *
 *
 * The game stands while one of these plays, as in the original, and they run at its speed. */
static void slow(void)
{
    ZXN_NEXTREG(REG_TURBO_MODE, 0x00);
}

static void fast(void)
{
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);
    clock_sync();
}

static void buzz(uint8_t n) __naked __z88dk_fastcall __preserves_regs(iyl,iyh)
{
    (void)n;
__asm
    ld c,0xFE
    ld de,0x0010
buzz_wave:                    ; d counts 256 waves of l turns each
    ld b,l
    out (c),0
buzz_low:
    dec b
    jr nz,buzz_low
    ld b,l
    out (c),e
buzz_high:
    dec b
    jr nz,buzz_high
    ld a,r
    and e
    ld b,l
    out (c),a
buzz_any:
    dec b
    jr nz,buzz_any
    nop
    dec d
    jr nz,buzz_wave
    dec l
    jr nz,buzz_wave
    ret
__endasm;
}
/* The same in C, with no exact time:
static void buzz(uint8_t n)
{
    uint8_t i = 0, l;

    for (; n; --n)
        do {
            IO_FE = 0;    for (l = n; l; --l) ;
            IO_FE = 0x10; for (l = n; l; --l) ;
            IO_FE = rand() & 0x10; for (l = n; l; --l) ;
        } while (--i);
}
 */

static void chatter(void) __naked __preserves_regs(iyl,iyh)
{
__asm
    ld c,1
chatter_tone:
    ld hl,100
chatter_wave:
    ld a,r
    and 0x10
    out (0xFE),a
    ld e,c
    nop
    nop
    nop
    nop
chatter_wait:
    dec e
    jr nz,chatter_wait
    dec hl
    ld a,h
    or l
    jr nz,chatter_wave
    inc c
    ld a,c
    cp 0x28
    jr nz,chatter_tone
    ret
__endasm;
}
/* The same in C, with no exact time:
static void chatter(void)
{
    uint8_t c, n, e;

    for (c = 1; c != 40; ++c)
        for (n = 100; n; --n) {
            IO_FE = rand() & 0x10;
            for (e = c; e; --e) ;
        }
}
 */

/* n waves of 2 x l turns of 16 T-states. */
static void wave(uint16_t l_n) __naked __z88dk_fastcall __preserves_regs(iyl,iyh)
{
    (void)l_n;
__asm
    xor a
wave_next:
    out (0xFE),a
    ld c,l
wave_1:
    dec c
    jr nz,wave_1
    xor 0x10
    out (0xFE),a
    ld c,l
wave_2:
    dec c
    jr nz,wave_2
    xor 0x10
    dec h
    jr nz,wave_next
    out (0xFE),a
    ret
__endasm;
}
/* The same in C, with no exact time:
static void wave(uint16_t l_n)
{
    uint8_t n = l_n >> 8, l;

    for (; n; --n) {
        IO_FE = 0;    for (l = l_n; l; --l) ;
        IO_FE = 0x10; for (l = l_n; l; --l) ;
    }
    IO_FE = 0;
}
 */

void sound_buzz(uint8_t length)
{
    slow();
    buzz(length);
    fast();
}

void voice(void)
{
    slow();
    chatter();
    fast();
}

void click(uint8_t n)
{
    slow();
    wave((uint16_t)15 << 8 | n);
    fast();
}

/* The gauge falls by one, with a tone that goes with its place. */
void sound_gauge(uint8_t at)
{
    sp_far16(view_gauge, SP_BANK16(BANK_VIEW));
    slow();
    wave((uint16_t)5 << 8 | (uint8_t)(0x88 - at));
    fast();
    frame_next();
}

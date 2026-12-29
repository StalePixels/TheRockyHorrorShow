/* The start, the clock, and the order of a game. */
#include <intrinsic.h>
#include "mem/mem.h"
#include "irq/irq.h"
#include "game.h"

state_t g;
step_t s;
uint16_t seed = 3;
uint8_t janet, front_house;

uint16_t frame_time = 256;
volatile uint8_t playing;
volatile uint8_t frames;            /* interrupts; the test reads it */
static uint8_t frames_seen;
static uint8_t vectors[32 + 31];
static uint16_t part50;

#define RULES SP_BANK16(BANK_RULES)
#define VIEW  SP_BANK16(BANK_VIEW)
#define FRONT SP_BANK16(BANK_FRONT)

/* What the original does in its interrupt. */
static void clock50(void)
{
    tune_tick();
    if (!playing)
        return;
    if (!--g.time_wait) {
        g.time_wait = 480;
        if (g.time)
            --g.time;
    }
    if (g.gauge < 0x78 && ++g.gauge_wait == 145) {
        g.gauge_wait = 0;
        ++g.gauge;
    }
}

static void frame_interrupt(void)
{
    uint8_t speed = ZXN_READ_REG(REG_TURBO_MODE) & 3;

    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);
    ++frames;
    send_frame();
    part50 += frame_time;
    if (part50 >= 256) {
        part50 -= 256;
        clock50();
    }
    ZXN_NEXTREGA(REG_TURBO_MODE, speed);
}

uint16_t frame_next(void)
{
    uint8_t n;

    ready = 1;
    while (ready || frames == frames_seen)
        intrinsic_halt();
    n = frames - frames_seen;
    frames_seen += n;
    if (n > 4)
        n = 4;
    return frame_time * n;
}

void clock_sync(void)
{
    frames_seen = frames;
}

void wait50(uint16_t n)
{
    uint32_t at = 0, end = (uint32_t)n << 8;

    while (at < end)
        at += frame_next();
}

/* The change to another room takes as long as in the original. */
static void room_show(void)
{
    uint8_t start = frames, gone;

    sp_far16(view_room, VIEW);
    gone = (uint8_t)((uint16_t)(uint8_t)(frames - start) * frame_time >> 8);
    if (gone < room_change[g.who[PLAYER].room])
        wait50(room_change[g.who[PLAYER].room] - gone);
}

static void game(void)
{
    uint16_t at, end, over = 0;

    sp_far16(rules_new, RULES);
    sp_far16(view_new, VIEW);
    room_show();
    playing = 1;
    for (;;) {
        g.joy = keys_read();
        sp_far16(rules_pass, RULES);
        if (g.over && g.over < TIME_UP && !g.talk_lines)
            break;
        if (g.want & WANT_ROOM)
            room_show();
        sp_far16(view_pass, VIEW);
        end = (uint16_t)g.cost << 4;
        for (at = over; at < end; at += frame_next())
            sp_far16_u8(view_frame, (uint8_t)((uint32_t)at * 16 / end), VIEW);
        over = at - end;
        if (over > 256)
            over = 256;
        sp_far16_u8(view_frame, 16, VIEW);
        if (g.talk_lines) {
            frame_next();
            sp_far16(view_talk, VIEW);
            if (g.talk_death)
                g.over = g.talk_death;
        }
        if (g.over)
            break;
        if (key(0xDF, 1)) {         /* P: pause */
            playing = 0;
            while (key(0xDF, 1)) frame_next();
            while (!key(0xDF, 1)) frame_next();
            while (key(0xDF, 1)) frame_next();
            playing = 1;
        }
    }
    playing = 0;
    frame_next();
    front_house = g.over >= TIME_UP;
    if (!front_house)
        sp_far16(view_dead, VIEW);
    else if (g.over == ESCAPED)
        sp_far16(view_won, VIEW);
    sprites_off();
    sp_far16(front_end, FRONT);
}

int main(void)
{
    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);      /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    load_all();
    if (sp_video_is_60hz())
        frame_time = 213;
    ZXN_NEXTREG(REG_SPRITE_LAYER_SYSTEM, 0x41);  /* sprites on, over the picture, sprite 0 in front */
    sp_far16(view_load, VIEW);
    sp_irq_im2_on((void *)(((uint16_t)vectors + 31) & ~31), frame_interrupt);
    for (;;) {
        sp_far16(front_start, FRONT);
        game();
    }
}

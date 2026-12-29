/* A new game, and one pass of the rules. */
#include <string.h>
#include "rules/rules.h"

/* --- a new game ----------------------------------------------------------- */

static void doors_new(void)
{
    const uint8_t *t = tab_doors, *e;
    entry_t *q = g.entry;
    uint8_t room, n, count = 0;

    e = tab_doors + 3 * ROOMS;
    for (room = 0; room != ROOMS; ++room, t += 3) {
        g.first[room] = count;
        n = *t;
        g.entries[room] = n;
        count += n;
        for (; n; --n, ++q, e += 7) {
            q->there = 1;
            q->mirror = e[0] & 8;
            q->column = e[1];
            q->row = e[2];
            q->w = e[3];
            q->h = e[4];
            q->picture = e[5] + ((uint16_t)e[6] << 8);
        }
    }
}

static void things_new(void)
{
    thing_t *t, *u;
    const uint8_t *at;
    uint8_t n, room;

    for (n = 0; n != PIECES + 1; ++n)
        g.thing[n].room = NOWHERE;
    for (n = 0, t = g.thing; n != PIECES; ) {
        room = chance() & 15;
        if (room > POOL || room == 3)
            continue;
        at = tab_places + (room << 3) + ((chance() & 3) << 1);
        for (u = g.thing; u != t; ++u)
            if (u->room == room && u->x == at[0] && u->y == at[1])
                break;
        if (u != t)
            continue;
        t->room = room;
        t->x = at[0];
        t->y = at[1];
        ++t;
        ++n;
    }
}

void *rules_new(void)
{
    uint8_t n, m, room;
    person_t *p;

    memset(&g, 0, sizeof g);
    g.time = 99;
    g.time_wait = 480;
    g.gauge = 0x30;
    g.carried = NOWHERE;
    g.curtain = 5;
    g.tank = 16;
    g.lift = 0x50;
    g.lift_up = 1;
    g.lamps = g.lamps_done = 1;
    g.eddie_turn = 0;
    memcpy(g.floating, tab_floats, sizeof g.floating);
    doors_new();
    things_new();
    for (n = 0; n != PEOPLE; ++n)
        g.who[n].room = NOWHERE;
    for (n = 0; n != PEOPLE; ++n) {
        do {
            room = chance() & 15;
            for (m = 0; m != PEOPLE; ++m)
                if (g.who[m].room == room)
                    room = 0;
        } while (!room || room >= POOL || room == 10 || room == 3 || room == 6);
        p = g.who + n;
        p->room = room;
        p->x = p->px = p->y = p->py = 0x5C;
    }
    g.who[ROCKY].room = 6;
    g.who[EDDIE].room = 10;
    p = g.who + PARTNER;
    p->room = NOWHERE;              /* in the machine, until the curtain is up */
    p->x = p->px = 0x80;
    p->y = p->py = 0x28;
    p = g.who + PLAYER;
    p->room = 0;
    p->x = p->px = 0x80;
    p->y = p->py = 0x28;
    g.want = WANT_ROOM;
    return 0;
}

/* --- the lift -------------------------------------------------------------- */

#define LIFT_END 0x68

static uint8_t arrived;

static void lift_pass(void)
{
    if (g.lift_wait) {
        if (!--g.lift_wait)
            g.lift_up = !g.lift_up;
        return;
    }
    g.lift += g.lift_up ? 1 : -1;
    if (!g.lift || g.lift == LIFT_END) {
        g.lift_wait = 50;
        arrived = g.riding;
    }
}

static void lift_enter(void)
{
    if (s.lift && !g.riding && g.lift_wait >= 3 && g.lift_wait < 0x2F
            && g.who[PLAYER].room == (g.lift ? 4 : 7))
        g.riding = 1;
}

static void lift_leave(void)
{
    person_t *p = g.who + PLAYER;

    if (arrived) {
        arrived = g.riding = 0;
        p->room = g.lift ? 4 : 7;
        p->x = p->px = g.lift ? 0xB0 : 0xA8;
        p->y = p->py = g.lift ? 0x48 : 0x40;
    }
    if (!g.riding)
        return;
    if (p->room == 4 && !g.lift_up && g.lift == 0x44) {
        p->room = 7;
        g.want |= WANT_ROOM;
    } else if (p->room == 7 && g.lift_up && g.lift >= 0x28) {
        p->room = 4;
        g.want |= WANT_ROOM;
    }
}

/* --- the player ------------------------------------------------------------ */

static void player_step(void)
{
    person_t *p = g.who + PLAYER;
    uint8_t way = g.joy;

    if (p->room == 10 && !g.grip && !(way & 15))
        way = g.last_way;
    s.room = p->room;
    s.x = s.old_x = p->px = p->x;
    s.y = s.old_y = p->py = p->y;
    s.w = 16;
    s.player = 1;
    if (way) {
        g.last_way = way;
        seed += 0x100;
        if (way & FIRE)
            g.fired = 1;
    }
    step_way(way);
    walk();
    if (s.room != p->room)
        g.want |= WANT_ROOM;
    p->room = s.room;
    p->x = s.x;
    p->y = s.y;
    g.climbs = s.climbs;
    g.grip = s.grip;
    g.at_top = s.at_top;
    g.at_ladder = s.ladder;
    g.ray = s.ray;
    lift_enter();
    if (s.put && g.carried != NOWHERE) {
        g.placed[g.carried] = 1;
        g.carried = NOWHERE;
        ++g.pieces_in;
        g.want |= WANT_PIECE | WANT_PANEL;
        sound_buzz(3);
    }
}

/* --- the pool -------------------------------------------------------------- */

void pool_pass(void)
{
    person_t *p = g.who + PLAYER;
    float_t *f;
    uint8_t way = g.joy, n, x = p->x, y = p->y;

    p->px = x;
    p->py = y;
    if (g.near_floating)
        way += chance();
    s.x = x;
    s.y = y;
    step_way(way);
    if (way) {
        g.last_way = way;
        seed += 0x100;
    }
    if (g.joy & FIRE)
        g.fired = 1;
    x = s.x;
    y = s.y;
    g.near_floating = 0;
    for (n = 4, f = g.floating; n; --n, ++f) {
        f->x += f->dx;
        f->y += f->dy;
        if (f->y < 0x0D || f->y >= 0x62)
            f->dy = -f->dy;
        if (f->x < 0x0D || f->x >= 0xDB)
            f->dx = -f->dx;
        if (touches(x, y, f->x, f->y, 0x11, 0x11))
            g.near_floating = 1;
    }
    if (x < 8 || x >= 0xE8 || y < 8 || y >= 0x5F)
        return;
    if (y == 0x28 && x >= 0x60 && x < 0x68) {
        if (g.entry[15].there && g.key) {
            g.key = 0;
            g.entry[15].there = g.entry[3].there = 0;
        }
        if (!g.entry[15].there) {
            p->room = 1;
            p->x = p->px = 0x6A;
            p->y = p->py = 0x42;
            g.want |= WANT_ROOM;
            return;
        }
    }
    p->x = x;
    p->y = y;
}

/* --- fire ------------------------------------------------------------------ */

static void key_take(void)
{
    person_t *p = g.who + PLAYER;
    entry_t *e;

    if (!g.entries[p->room] || g.key)
        return;
    /* WORKAROUND(z88dk member-array-minus): the plain form takes 1 from g.entry + a sum. zsdcc stops. */
    e = &g.entry[(uint8_t)(g.first[p->room] + g.entries[p->room] - 1)];
    if (e->there && touches(p->x, p->y, e->column << 3, e->row << 3, 8, 8)) {
        e->there = 0;
        g.key = 1;
        g.want |= WANT_THINGS | WANT_PANEL;
        sound_buzz(10);
    }
}

/* 1: he has taken a piece, and the pass ends here. */
static uint8_t fire_pass(void)
{
    person_t *p = g.who + PLAYER;
    thing_t *t = g.thing;
    uint8_t n;

    if (g.carried == NOWHERE)
        for (n = 0; n != PIECES + 1; ++n, ++t)
            if (t->room == p->room && touches(p->x, p->y, t->x, t->y, 16, 8)) {
                t->room = NOWHERE;
                g.curtain = 5;              /* the room is drawn again */
                g.curtain_pushed = 0;
                g.want |= WANT_THINGS | WANT_PANEL;
                sound_buzz(5);
                if (n == CLOTHES) {
                    g.undressed = 0;
                    return 0;
                }
                g.carried = n;
                return 1;
            }
    key_take();
    return 0;
}

/* --- the freezer ------------------------------------------------------------ */

static void lamp_new(void)
{
    uint8_t n;

    do {
        n = chance() & 3;
    } while (n == 3 || n == g.lamp);
    g.lamp = n;
}

static void freezer_pass(void)
{
    if (g.gauge < 0x5F)
        return;
    eddie_pass();
    if (g.who[PLAYER].room != 10)
        return;
    if (!g.lamp_on) {
        g.lamp_on = 2;              /* 2: it can be seen */
        lamp_new();
    } else if (g.at_ladder == g.lamp && g.at_top && g.fired) {
        lamp_new();
        g.lamp_on = 2;
        if (!--g.lamps_done) {
            g.lamp_on = 0;
            g.lamps_done = ++g.lamps;
            while (g.gauge > 0x30)
                sound_gauge(--g.gauge);
            g.who[EDDIE].room = 10;
        }
    }
}

/* --- a pass ------------------------------------------------------------------ */

static void curtain_pass(void)
{
    if (!g.curtain_pushed || g.who[PLAYER].room != 3) {
        g.curtain = 5;
        g.curtain_pushed = 0;
        return;
    }
    if (g.curtain < 0x80 && ++g.curtain_count == 8) {
        g.curtain_count = 0;
        if (!g.curtain)
            g.who[PARTNER].room = 3;
        --g.curtain;
    }
}

/* The length of the pass, from what the original draws in it. */
static void cost_find(void)
{
    uint8_t n, room = g.who[PLAYER].room;

    g.cost = room_cost[room];
    for (n = 0; n != PEOPLE; ++n)
        if (g.who[n].room == room)
            g.cost += people_cost[n];
    if (g.who[PLAYER].x != g.who[PLAYER].px)
        g.cost += 3;
    if (g.shot && g.who[RIFF].room == room)
        g.cost += 11;
}

void *rules_pass(void)
{
    person_t *you = g.who + PLAYER;
    uint8_t room = you->room;

    g.want = g.talk_lines = g.talk_death = g.fired = 0;
    if (g.ray) {
        g.over = DEAD_RAY;
        return 0;
    }
    lift_pass();
    g.ray = 0;
    if (room == POOL)
        pool_pass();
    else if (!g.riding)
        player_step();
    if (you->room == 6 && g.tank != NOWHERE && !--g.tank)
        g.tank = NOWHERE;
    if (room == 5 && s.button && g.fired) {
        if (g.button) {
            you->room = POOL;
            you->x = you->px = 0x68;
            you->y = you->py = 0x2C;
            g.want |= WANT_ROOM;
        } else {
            g.button = 1;
            g.want |= WANT_THINGS;
            sound_buzz(40);
        }
    }
    freezer_pass();
    if (g.at_top && g.fired && (room == 5 || room == 7))
        g.ray_off = 50;
    if (g.ray_off && --g.ray_off)
        g.ray = 0;
    if (you->room != room) {
        g.curtain = 5;
        g.curtain_pushed = 0;
        g.who[PARTNER].room = NOWHERE;
        g.button = 0;
        if (g.lamp_on)
            g.lamp_on = 1;          /* Fault: the lamp that is lit does not show any more */
        s.button = 0;
        if (you->room == POOL)
            chance();               /* so does the original */
        cost_find();
        return 0;
    }
    if (g.fired && fire_pass()) {
        cost_find();
        return 0;
    }
    people_pass();
    curtain_pass();
    meetings();
    if (g.over)
        return 0;
    lift_leave();
    cost_find();
    if (!g.time)
        g.over = TIME_UP;
    else if (g.pieces_in == PIECES && g.curtain >= 0x80 && !g.undressed && you->room == 3)
        g.over = ESCAPED;
    return 0;
}

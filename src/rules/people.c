/* Everybody but the player: walks, chases, shots, meetings and what they say. */
#include "rules/rules.h"

uint8_t level;

/* Moves `s` by 2 pixels in each direction of `way`. */
void step_way(uint8_t way)
{
    if (way & RIGHT) s.x += 2;
    if (way & LEFT) s.x -= 2;
    if (way & DOWN) s.y += 2;
    if (way & UP) s.y -= 2;
}

static void step_from(person_t *p, uint8_t w)
{
    s.room = p->room;
    s.x = s.old_x = p->px = p->x;
    s.y = s.old_y = p->py = p->y;
    s.w = w;
    s.player = 0;
}

static uint8_t step_done(person_t *p)       /* 0: nothing changed */
{
    uint8_t moved = s.room != p->room || s.x != p->x || s.y != p->y;

    p->room = s.room;
    p->x = s.x;
    p->y = s.y;
    return moved;
}

static uint8_t any_way(void)
{
    uint8_t n = chance() >> 4, way = 0;

    if ((n & 9) == 9) n &= 6;
    if ((n & 6) == 6) n &= 9;
    if (n & 1) way = RIGHT;
    if (n & 2) way |= DOWN;
    if (n & 4) way |= UP;
    if (n & 8) way |= LEFT;
    return way;
}

static uint8_t new_count(void)
{
    return 5 + (chance() & 31);
}

void person_walk(person_t *p, uint8_t w)
{
    step_from(p, w);
    if (!p->count) {
        p->count = new_count();
        p->way = any_way();
        if (!p->way)
            p->count = 0;           /* 255 passes of standing, unless he stands already */
    }
    step_way(p->way);
    --p->count;
    walk();
    if (!step_done(p))
        p->count = 0;
}

/* Columbia walks as Magenta does. Fault: only the first step is her own. */
static void columbia_walk(void)
{
    person_t *p = g.who + COLUMBIA;
    uint8_t way = g.who[MAGENTA].way;

    step_from(p, 16);
    if (!p->count) {
        p->count = new_count();
        way = any_way();
        if (!way)
            p->count = 0;
    }
    step_way(way);
    --p->count;
    walk();
    if (!step_done(p))
        p->count = 0;
}

/* --- after the clothes --------------------------------------------------- */

static void chase_step(uint8_t n)
{
    person_t *p = g.who + n, *you = g.who + PLAYER;
    uint8_t room, moved;

    step_from(p, 16);
    step_way(p->chase);
    walk();
    moved = s.x != p->x || s.y != p->y;
    if (s.room == p->room && moved && s.room == you->room && meet(s.x, s.y, 2, you->x, you->y, 2)) {
        do {
            room = chance() & 15;
        } while (room >= POOL || room == you->room || room == 10 || room == 5 || room == 6 || room == 3);
        p->room = g.thing[CLOTHES].room = room;
        p->x = p->px = 0x78;
        p->y = p->py = 0x5C;
        g.thing[CLOTHES].x = 0x58;
        g.thing[CLOTHES].y = 0x78;
        g.undressed = 1;
        g.want |= WANT_ROOM;
        return;
    }
    if (s.room != p->room || !moved)
        p->chase = 0;
    step_done(p);
}

static void chase_start(uint8_t n)
{
    person_t *p = g.who + n;

    if (!g.undressed && !p->chase) {
        g.chase_way = g.who[PLAYER].x < p->x ? LEFT : RIGHT;
        p->chase = g.chase_way;
    } else if (p->chase)
        p->chase = g.chase_way;     /* Fault: the way of whoever began last */
}

/* --- Eddie ---------------------------------------------------------------- */

static void eddie_new(void)
{
    person_t *p = g.who + EDDIE;
    uint8_t room, y;

    g.eddie_back = coin();
    room = chance() & 15;
    if (room >= 12 || room == 11 && g.entry[11].there)
        return;
    if (!eddie_y0[room]) {
        p->room = NOWHERE;
        return;
    }
    g.eddie_goes = 1;
    g.eddie_x0 = room == 5 || room == 11 ? 0x19 : 0x0A;
    g.eddie_x1 = room == 7 || room == 11 ? 0xC2 : 0xCA;
    y = eddie_y0[room] + (chance() & 15);
    p->room = room;
    p->y = y > eddie_y1[room] ? eddie_y1[room] : y;
    p->x = g.eddie_back ? g.eddie_x1 : g.eddie_x0;
}

void eddie_pass(void)
{
    person_t *p = g.who + EDDIE;

    p->px = p->x;
    p->py = p->y;
    if (!g.eddie_goes) {
        eddie_new();
    } else if (g.eddie_back) {
        p->x -= 4;
        if (p->x < g.eddie_x0) {
            p->x = g.eddie_x0;
            g.eddie_goes = 0;
        }
    } else {
        p->x += 4;
        if (p->x >= g.eddie_x1) {
            p->x = g.eddie_x1;
            g.eddie_goes = 0;
        }
    }
}

/* --- the ray of Riff-Raff ------------------------------------------------- */

static void shot_start(void)
{
    person_t *p = g.who + RIFF;

    g.shot_level = 1;
    if (g.shot || p->room != g.who[PLAYER].room && p->room == NOWHERE)
        return;
    if ((g.who[PLAYER].x < p->x) != p->flip)
        return;
    g.shot = 1;
}

/* The ray grows by a cell. The view draws g.shot cells. */
static void shot_pass(void)
{
    person_t *p = g.who + RIFF, *you = g.who + PLAYER;
    uint8_t x;

    if (!g.shot || p->room != you->room)
        return;
    g.shot_flip = p->flip;
    g.shot_x = g.shot_flip ? p->x : p->x + 32;
    g.shot_y = p->y + 8;
    if (g.shot_level) {
        x = g.shot_flip ? g.shot_x - (g.shot << 3) + 8 : g.shot_x;
        if (meet(x, p->y, g.shot, you->x, you->y, 2))
            g.over = DEAD_RIFF;
    }
    if (++g.shot == 11)
        g.shot = 0;
}

/* --- all of them ---------------------------------------------------------- */

void people_pass(void)
{
    if (g.tank == NOWHERE)
        person_walk(g.who + ROCKY, 16);
    if (g.who[MAGENTA].chase)
        chase_step(MAGENTA);
    else
        person_walk(g.who + MAGENTA, 16);
    if (!g.shot)
        person_walk(g.who + RIFF, 32);
    if (g.who[COLUMBIA].chase)
        chase_step(COLUMBIA);
    else
        columbia_walk();
    if (g.who[FRANK].chase)
        chase_step(FRANK);
    else
        person_walk(g.who + FRANK, 16);
}

/* --- meetings -------------------------------------------------------------- */

/* Widths in cells. Sets `level`, returns 1 for a touch. */
uint8_t meet(uint8_t ax, uint8_t ay, uint8_t aw, uint8_t bx, uint8_t by, uint8_t bw)
{
    level = 0;
    by -= 2;
    if (by > ay || (uint8_t)(by + 3) < ay)
        return 0;
    level = 1;
    if (ax < bx)
        return (uint8_t)(ax + (aw << 3)) >= bx;
    return (uint8_t)(bx + (bw << 3)) >= ax;
}

/* A place 16x32 at a, and a thing of w x h at b. */
uint8_t touches(uint8_t ax, uint8_t ay, uint8_t bx, uint8_t by, uint8_t w, uint8_t h)
{
    if (ay >= by ? (uint8_t)(by + h) < ay : (uint8_t)(ay + 32) < by)
        return 0;
    return ax >= bx ? (uint8_t)(bx + w) >= ax : (uint8_t)(ax + 16) >= bx;
}

static void say(uint16_t text, uint8_t lines, person_t *p)
{
    g.talk = text;
    g.talk_lines = lines;
    g.talk_x = p->x;
    g.talk_y = p->y;
}

static void speak(uint8_t n)
{
    person_t *p = g.who + n;
    uint8_t a, no, room;

    if (n == FRANK) {
        p->way = ~p->way & 15;
        no = p->room >= 5 && p->room < 8 ? 1 : NOWHERE;
        do {
            a = chance() & 3;
        } while (a == 3 || a == no);
        if (!a)
            say(0xB2CA, 4, p);
        else if (a == 2)
            say(0xB1FC, 5, p);
        else
            say(0xA9CD, 5, p);
        room = g.who[PLAYER].room;
        if (room == 12 || room == 9)
            g.talk_death = DEAD_FRANK;
    } else if (n == RIFF) {
        p->way = ~p->way & 15;
        if (++g.riff_line >= 3)
            g.riff_line = 0;
        a = g.riff_line;
        if (!a)
            say(0xAA04, 4, p);
        else if (a == 1)
            say(0xAA30, 3, p);
        else
            say(0xAA51, 6, p);
    } else if (n == MAGENTA) {
        p->way = ~p->way & 15;
        say(chance() & 128 ? 0xAABF : 0xAA93, 4, p);
    } else if (n == ROCKY) {
        p->way = ~p->way & 15;
        say(0xAAEB, 1, p);
    } else if (n == COLUMBIA) {
        g.who[MAGENTA].way = ~g.who[MAGENTA].way & 15;
        say(0xB2BF, 1, p);
    } else if (n == EDDIE) {
        if (!(--g.eddie_turn & 3)) {
            g.over = DEAD_EDDIE;
            return;
        }
        do {
            a = chance() & 3;
        } while (a == 3);
        if (!a)
            say(0xAAF6, 4, p);
        else if (a == 1)
            say(0xAB22, 4, p);
        else
            say(0xB29E, 3, p);
    }
}

static void act(uint8_t n)
{
    if (n == FRANK || n == MAGENTA || n == COLUMBIA)
        chase_start(n);
    else if (n == RIFF)
        shot_start();
}

void meetings(void)
{
    person_t *p, *q;
    uint8_t a, b, touch, spoken = NOWHERE;

    for (a = 0; a != PEOPLE - 1; ++a) {
        p = g.who + a;
        for (b = a + 1; b != PEOPLE; ++b) {
            q = g.who + b;
            if (p->room != q->room)
                continue;
            touch = meet(q->x, q->y, people_cells[b], p->x, p->y, people_cells[a]);
            if (touch) {
                if (g.riding && (a == PLAYER || b == PLAYER))
                    continue;
                q->x = q->px;
                q->y = q->py;
                p->x = p->px;
                p->y = p->py;
                if (b == PLAYER)
                    spoken = a;
                else if (a == PLAYER)
                    spoken = b;
            } else if (level)
                act(b == PLAYER ? a : b);
        }
    }
    if (spoken != NOWHERE)
        speak(spoken);
    p = g.who + RIFF;
    if (p->room == g.who[PLAYER].room && p->x != p->px)
        p->flip = p->x < p->px;
    shot_pass();
}

/* Everybody as sprites of 16x16 with 256 colours. Each person has his own slots in the pattern
 * RAM. A pass is longer than a frame, so everybody goes a part of his way in each frame. */
#include <string.h>
#include "mem/mem.h"
#include "view/view.h"

uint8_t tick;


/* What is in the picture, the nearest first. 0 to 7 a person, then these. */
enum { FRONT_GROUP = 8, SHOT, RAY, SPARKS, POOL_1, POOL_2, POOL_3, POOL_4, POOL_LAST };
static uint8_t order_n;

/* --- the start -------------------------------------------------------------- */

static uint8_t *pattern_at(uint8_t n)       /* in MMU0 */
{
    MAP0(PAGE_CAST + (n >> 5));
    return AT0 + ((uint16_t)(n & 31) << 8);
}

/* A picture into patterns from n on, row by row. */
static uint8_t cut(uint16_t pic, uint8_t n)
{
    pic_t p;
    const uint8_t *q;
    uint8_t *to, x, y, i, r;

    pic_get(pic, &p);
    for (y = 0; y < (uint8_t)p.h; y += 16)
        for (x = 0; x < (uint8_t)p.w; x += 16, ++n) {
            to = pattern_at(n);
            memset(to, PIC_TRANSPARENT, 256);
            MAP1(p.page);
            for (r = 0; r != 16 && y + r < (uint8_t)p.h; ++r) {
                q = AT1 + p.off + (uint16_t)(y + r) * p.w + x;
                for (i = 0; i != 16 && x + i < (uint8_t)p.w; ++i)
                    to[(uint8_t)(r << 4 | i)] = q[i];
            }
        }
    return n;
}

static void cut_all(uint16_t pic, uint8_t pics, uint8_t n)
{
    for (; pics; --pics)
        n = cut(pic++, n);
}

static void pattern_copy(uint8_t to, uint8_t from)
{
    uint8_t *q = pattern_at(to);

    MAP1(PAGE_CAST + (from >> 5));
    memcpy(q, AT1 + ((uint16_t)(from & 31) << 8), 256);
}

/* A picture over a part of a pattern row, from pixel row `y` of its patterns. */
static void rows_over(uint16_t pic, uint8_t n, uint8_t y)
{
    pic_t p;
    const uint8_t *q;
    uint8_t *to, x, r;

    pic_get(pic, &p);
    for (r = 0; r != 8; ++r)
        for (x = 0; x != (uint8_t)p.w; ++x) {
            to = pattern_at(n + (x >> 4)) + ((y + r) << 4 | x & 15);
            MAP1(p.page);
            q = AT1 + p.off + (uint16_t)r * p.w + x;
            *to = *q;
        }
}

/* WORKAROUND(z88dk bank-static-local-init): the plain form has it in the function. It would start at 0. */
static uint16_t noise_state = 0x1D2F;

static uint8_t noise(void)
{
    noise_state ^= noise_state << 7;
    noise_state ^= noise_state >> 9;
    noise_state ^= noise_state << 8;
    return (uint8_t)noise_state;
}

/* The shot, the ray and the sparks are only light: they are drawn here. */
static void lights_make(void)
{
    uint8_t *to, n, y, x, a;

    to = pattern_at(T_SHOT);
    memset(to, PIC_TRANSPARENT, 256);
    for (x = 0; x != 8; ++x) {
        to[3 << 4 | x] = C_SHOT;
        to[4 << 4 | x] = C_SHOT + 1;
        to[5 << 4 | x] = C_SHOT;
        if (x & 2)
            to[(noise() & 1 ? 2 : 6) << 4 | x] = C_SHOT;
    }
    for (n = 0; n != 2; ++n) {
        to = pattern_at(T_RAY + n);
        memset(to, PIC_TRANSPARENT, 256);
        a = 3;
        for (y = 0; y != 16; ++y) {
            a += (noise() & 2) - 1;
            if (a > 5) a = 5;
            if (a < 1 || y == 0 || y == 15) a = 3;
            to[y << 4 | a - 1] = C_RAY;
            to[y << 4 | a] = C_RAY + 1;
            to[y << 4 | a + 1] = C_RAY;
        }
    }
    for (n = 0; n != 4; ++n) {
        to = pattern_at(T_SPARKS + n);
        memset(to, PIC_TRANSPARENT, 256);
        for (y = 24; y; --y) {
            a = noise();
            to[a & 0x7F] = C_RAY + (a >> 7);
        }
    }
}

void cast_make(void)
{
    uint8_t i;

    cut_all(PIC_CAST_FRANK_FRONT1, 9, T_FRANK);
    cut_all(PIC_CAST_RIFF1, 4, T_RIFF);
    cut_all(PIC_CAST_MAGENTA1, 4, T_MAGENTA);
    cut_all(PIC_CAST_COLUMBIA1, 4, T_COLUMBIA);
    for (i = 0; i != 8; i += 2)
        rows_over(PIC_CAST_COLUMBIA_HEAD, T_COLUMBIA + i, 0);
    cut_all(PIC_CAST_ROCKY1, 4, T_ROCKY);
    cut(PIC_CAST_EDDIE, T_EDDIE);
    for (i = 0; i != 6; ++i)
        pattern_copy(T_EDDIE + 6 + i, T_EDDIE + i);
    rows_over(PIC_CAST_EDDIE_WHEELS, T_EDDIE + 9, 8);
    cut_all(PIC_CAST_BRAD_SIDE1, 10, T_BRAD);
    cut_all(PIC_BARE_BRAD1, 2, T_BRAD + 20);
    cut_all(PIC_CAST_JANET_SIDE1, 10, T_JANET);
    cut_all(PIC_BARE_JANET1, 2, T_JANET + 20);
    cut_all(PIC_POOL_THING1, 3, T_POOL);
    lights_make();
}

/* --- a pass ------------------------------------------------------------------- */

/* Which way he looks: only a step to the side changes it. Frank's pictures look to the left. */
static uint8_t looks(uint8_t was, person_t *p, uint8_t left)
{
    if (p->x == p->px)
        return was;
    return (p->x < p->px) != left;
}

/* The three pictures of a walk up or down: 1 0 1 2. */
static uint8_t of_three(uint8_t n)
{
    return n & 1 ? 1 : (n & 2 ? 2 : 0);
}

/* The first pattern of his picture. It counts his pictures too. */
static uint8_t pose(uint8_t who)
{
    person_t *p = g.who + who;
    uint8_t n, base, dressed;

    if (who == FRANK) {
        n = ++p->n & 3;
        n = n == 1 ? 0 : n == 3 ? 2 : 1;
        if (p->x != p->px) {
            p->flip = looks(p->flip, p, 1);
            return T_FRANK + 12 + 2 * n;
        }
        p->flip = 0;
        return T_FRANK + (p->y > p->py ? 0 : 6) + 2 * n;
    }
    if (who == RIFF)                /* the rules turn him */
        return T_RIFF + 4 * (++p->n & 3);
    if (who == ROCKY) {
        p->flip = looks(p->flip, p, 0);
        ++p->n;
        return T_ROCKY + 4 * (p->n >> 1 & 3);
    }
    if (who == EDDIE) {
        p->flip = looks(p->flip, p, 0);
        return T_EDDIE + (++p->n >> 2 & 1 ? 6 : 0);
    }
    if (who == MAGENTA || who == COLUMBIA) {
        /* Fault: Columbia turns with Magenta. */
        g.mages_flip = looks(g.mages_flip, g.who + MAGENTA, 0);
        p->flip = g.mages_flip;
        return (who == MAGENTA ? T_MAGENTA : T_COLUMBIA) + 2 * (++p->n & 3);
    }
    base = (who == PLAYER) == !janet ? T_BRAD : T_JANET;
    dressed = who == PARTNER || !g.undressed;
    if (!dressed) {
        ++p->n;
        p->flip = 0;
        return base + 20 + (p->n >> 2 & 1 ? 2 : 0);
    }
    if (p->x != p->px) {
        p->flip = looks(p->flip, p, 0);
        ++p->n;
        return base + 2 * (p->n >> 1 & 3);
    }
    if (p->y == p->py)
        return pose_of[who] == 0xFF ? base : pose_of[who];
    p->flip = 0;
    ++p->n;
    return base + (p->y < p->py || who == PLAYER && g.climbs ? 8 : 14) + 2 * of_three(p->n);
}

static uint8_t in_view(uint8_t who)
{
    person_t *p = g.who + who;

    if (p->room != g.who[PLAYER].room)
        return 0;
    return who != ROCKY || g.tank == NOWHERE;
}

static void patterns_get(uint8_t who)
{
    uint8_t t = pose(who), i, n;

    if (t == pose_of[who])
        return;
    pose_of[who] = t;
    n = people_cells[who] == 2 ? 2 : people_cells[who] == 5 ? 6 : 4;
    for (i = 0; i != n; ++i, ++t)
        upload(slot_of[who] + i, PAGE_CAST + (t >> 5), t & 31);
}

/* The order in the picture: who stands lower is nearer. */
static void order_find(void)
{
    uint8_t i, k, room = g.who[PLAYER].room;

    order_n = 0;
    for (i = 0; i != PEOPLE + 1; ++i) {
        if (i == FRONT_GROUP) {
            if (!fronts_n)
                continue;
            k = front_key;
        } else {
            if (!in_view(i))
                continue;
            k = g.who[i].y;
        }
        order_keys[order_n] = k;
        order[order_n++] = i;
    }
    /* few of them, so by exchange: the largest y first, and for the same y the later one */
    for (i = 1; i < order_n; ++i)
        for (k = i; k && order_keys[k] >= order_keys[k - 1]; --k) {
            uint8_t a = order_keys[k], b = order[k];

            order_keys[k] = order_keys[k - 1];
            order[k] = order[k - 1];
            order_keys[k - 1] = a;
            order[k - 1] = b;
        }
    if (g.shot && g.who[RIFF].room == room) {
        for (i = order_n; i; --i)
            order[i] = order[i - 1];
        order[0] = SHOT;
        ++order_n;
    }
    if (room == POOL)
        for (i = 0; i != 4; ++i)
            order[order_n++] = POOL_1 + i;
    if (room == 6 && g.tank != NOWHERE)
        order[order_n++] = SPARKS;
    if ((room == 5 || room == 7) && !g.ray_off)
        order[order_n++] = RAY;
}

void cast_pass(void)
{
    uint8_t i;

    ++tick;
    for (i = 0; i != PEOPLE; ++i)
        if (in_view(i))
            patterns_get(i);
        else
            pose_of[i] = 0xFF;
    order_find();
}

/* Everybody stands at his place. The patterns are loaded again. */
void cast_snap(void)
{
    uint8_t i, n;
    person_t *p = g.who;

    for (i = 0; i != PEOPLE; ++i, ++p) {
        p->from_x = p->x;
        p->from_y = p->y;
        pose_of[i] = 0xFF;
    }
    upload(SLOT_MORE, PAGE_CAST + (T_SHOT >> 5), T_SHOT & 31);
    for (i = 0; i != 6; ++i)
        upload(SLOT_MORE + 1 + i, PAGE_CAST + ((T_RAY + i) >> 5), (T_RAY + i) & 31);
    if (g.who[PLAYER].room == POOL) {
        for (i = 0; i != 12; ++i)
            upload(SLOT_POOL + i, PAGE_CAST + ((T_POOL + i) >> 5), (T_POOL + i) & 31);
        for (n = 0; n != 4; ++n) {
            float_x[n] = g.floating[n].x;
            float_y[n] = g.floating[n].y;
        }
    }
}

/* --- a frame -------------------------------------------------------------------- */

static uint8_t *to;

static void sprite(uint8_t x, uint8_t y, uint8_t slot, uint8_t flip)
{
    uint16_t sx = (uint16_t)x + 32;

    to[0] = (uint8_t)sx;
    to[1] = y + 32;
    to[2] = (uint8_t)(sx >> 8) | (flip ? 8 : 0);
    to[3] = 0xC0 | slot;
    to[4] = 0;
    to += 5;
    ++sprites_n;
}

/* A picture of w pixels and two rows of patterns. */
static void picture(int16_t x, uint8_t y, uint8_t w, uint8_t slot, uint8_t flip)
{
    uint8_t c, across = (w + 15) >> 4, sx;

    for (c = 0; c != across; ++c) {
        sx = (uint8_t)(flip ? x + w - 16 - (c << 4) : x + (c << 4));
        sprite(sx, y, slot + c, flip);
        sprite(sx, y + 16, slot + across + c, flip);
    }
}

static uint8_t between(uint8_t a, uint8_t b, uint8_t part)
{
    int8_t d = (int8_t)(b - a);

    if (d > 12 || d < -12)
        return b;
    return a + (uint8_t)((int16_t)d * part >> 4);
}

static void person_put(uint8_t who, uint8_t part)
{
    person_t *p = g.who + who;
    uint8_t x, y;

    if (who == PLAYER && g.riding)      /* he is in the picture of the cage: room.c */
        return;
    x = between(p->from_x, p->x, part);
    y = between(p->from_y, p->y, part);
    picture(x, y, people_cells[who] << 3, slot_of[who], p->flip);
}

void *view_frame(uint8_t part)
{
    uint8_t i, n, o, x;
    person_t *p;

    to = sprites;
    sprites_n = 0;
    for (n = 0; n != order_n; ++n) {
        o = order[n];
        if (o < PEOPLE)
            person_put(o, part);
        else if (o == FRONT_GROUP) {
            for (i = 0; i != fronts_n; ++i)
                sprite(fronts[i].x, fronts[i].y, SLOT_FRONT + i, 0);
        } else if (o == SHOT) {
            for (i = 0, x = g.shot_x; i != g.shot - 1 && x >= 8 && x < 0xEF; ++i, x += g.shot_flip ? -8 : 8)
                sprite(x, g.shot_y, SLOT_MORE, 0);
        } else if (o == RAY) {
            x = g.who[PLAYER].room == 5 ? 200 : 56;
            for (i = 0; i != 4; ++i)
                sprite(x, 64 + (i << 4), SLOT_MORE + 1 + ((part >> 2 ^ i ^ tick) & 1), 0);
        } else if (o == SPARKS) {
            sprite(108, 36, SLOT_MORE + 3 + (part >> 2 & 3), 0);
            sprite(124, 36, SLOT_MORE + 3 + (~part >> 2 & 3), 0);
        } else {
            i = o - POOL_1;
            picture(between(float_x[i], g.floating[i].x, part), between(float_y[i], g.floating[i].y, part), 24,
                    SLOT_POOL + 4 * (i == 3 ? 2 : i), 0);
        }
    }
    if (part == 16) {                       /* the next pass starts here */
        for (i = 0, p = g.who; i != PEOPLE; ++i, ++p) {
            p->from_x = p->x;
            p->from_y = p->y;
        }
        for (i = 0; i != 4; ++i) {
            float_x[i] = g.floating[i].x;
            float_y[i] = g.floating[i].y;
        }
    }
    return 0;
}

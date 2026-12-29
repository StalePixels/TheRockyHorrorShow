/* Where one can walk. walk() looks at the step in `s` and lets it be, takes it back, or leads to
 * another room. */
#include "rules/rules.h"

static uint8_t feet, x, r;      /* r: the right edge */

static void stop(void)
{
    s.x = s.old_x;
    s.y = s.old_y;
}

static void lead(uint8_t room, uint8_t to_x, uint8_t to_y)
{
    s.room = room;
    s.x = to_x;
    s.y = to_y;
}

/* To the room at the side, on the same height. */
static void side(uint8_t room, uint8_t to_x)
{
    lead(room, to_x, feet - 32);
}

#define AT_RIGHT ((uint8_t)(0xF6 - s.w))
#define IN(a, from, to) ((a) >= (from) && (a) < (to))

/* The left wall goes down to the left, the right wall to the right. 1: he is in it. */
static uint8_t in_left(uint8_t edge, uint8_t depth)
{
    return x <= edge && (uint8_t)(edge - x) >= depth;
}

static uint8_t in_right(uint8_t edge, uint8_t depth)
{
    return r >= edge && (uint8_t)(r - edge) >= depth;
}

/* 1: the door is open. The player's key opens a closed one. */
static uint8_t door(uint8_t here, uint8_t there)
{
    if (!g.entry[here].there)
        return 1;
    if (g.key && s.player) {
        g.entry[here].there = g.entry[there].there = 0;
        g.key = 0;
        g.want |= WANT_THINGS | WANT_PANEL;
        return 1;
    }
    return 0;
}

/* Entries by room: 0: 0 1 2, 1: 3 4, 8: 5 6, 9: 7 8, 11: 9 10 11 12, 12: 13 14, 13: 15 16. */

/* 1: the ladder has decided. */
static uint8_t ladder(uint8_t left)
{
    s.at_top = feet <= (uint8_t)(s.top + 8);
    if (feet >= 0x61)
        return 0;
    s.grip = 1;
    if (feet >= 0x59) {
        if (x >= left) {
            if (x > (uint8_t)(left + 0x18) || r < (uint8_t)(left + 0x18))
                return 0;
        } else if (r < left)
            return 0;
        stop();
        return 1;
    }
    if (g.undressed) {
        stop();
        return 1;
    }
    s.climbs = 1;
    if (s.top >= feet || left >= x || (uint8_t)(left + 0x16) < r)
        stop();
    return 1;
}

static void hall(void)
{
    if (feet < 0x50) {
        if (x < 0x32) {
            stop();
        } else if (feet < 0x36 && IN(x, 0x70, 0x78)) {
            if (door(0, 11))
                lead(11, 0xD2 - s.w, 0x50);
            else
                stop();
        } else if (r < 0xF7)
            s.y = 0x16;
        else
            lead(1, 8, 0x16);
        return;
    }
    if (IN(feet, 0x62, 0x69) && (r >= 0x76 && x < 0x82 || r >= 0xB6 && x < 0xC2)) {
        stop();                 /* a pillar */
        return;
    }
    if (feet < 0x60) {
        if (IN(x, 0x8E, 0x9A) && door(1, 5))
            lead(8, 0xB4, 0x4B);
        else
            stop();
    } else if (x <= 0x37 && (uint8_t)(feet - 0x60) < (uint8_t)(0x37 - x))
        stop();
    else if (r >= 0xF7)
        lead(1, 8, 0x5C);
}

static void stairs(void)
{
    if (feet < 0x36) {
        stop();
    } else if (s.old_y == 0x16) {           /* the gallery */
        if (x < 8)
            lead(0, AT_RIGHT, 0x16);
        else if (r >= 0xCF)
            stop();
        else if (r >= 0x42 || x < 0x25)
            s.y = 0x16;
    } else if (x <= 0x5F && feet <= 0x67) {
        if (x < 0x0E || x <= 0x25 && (uint8_t)(feet - 0x38) < (uint8_t)((0x25 - x) << 1)
                || x > 0x25 && r >= 0x42 && (uint8_t)(feet - 0x38) < (uint8_t)((r - 0x42) << 1))
            stop();
    } else if (feet < 0x60) {
        if (s.player && door(3, 15) && IN(x, 0x69, 0x71))
            lead(POOL, 0x68, 0x2C);
        else
            stop();
    } else if (x < 8)
        side(0, AT_RIGHT);
    else if (r < 0xE0) {
        if (r >= 0xC8 && feet < 0x70 && (uint8_t)(feet - 0x5A) < (uint8_t)(r - 0xC8))
            stop();
    } else if (feet < 0x70)
        stop();
    else if (r >= 0xF7)
        side(2, 0x0A);
}

static void ballroom_left(void)
{
    if (feet <= 0x5F) {
        stop();
    } else if (x <= 8)
        side(1, 0xDC);
    else if (x < 0x2F) {
        if (feet < 0x70 && (x < 0x1F || (uint8_t)(feet - 0x5F) < (uint8_t)(0x2F - x)))
            stop();
    } else if (r > 0xF7)
        side(3, 8);
}

static void stage(void)
{
    if (feet > 0x5F) {
        if (x < 8)
            side(2, AT_RIGHT);
        else if (r >= 0xF7)
            side(4, 8);
    } else if (feet >= 0x50) {
        if (in_left(0x37, feet - 0x50) || x > 0x37 && in_right(0xC8, feet - 0x50))
            stop();
    } else {
        g.curtain_pushed = x;
        if (g.curtain < 0x80 || !s.player || x < 0x37)
            stop();
        else if (x < 0x69) {
            if (feet < 0x49) {
                s.put = 1;
                stop();
            }
        } else if (feet < 0x41 || in_right(0xB8, feet - 0x41))
            stop();
    }
}

static void ballroom_right(void)
{
    if (feet < 0x60) {
        if (IN(x, 0xB0, 0xB7))
            s.lift = 1;
        stop();
    } else if (x < 8)
        side(3, AT_RIGHT);
    else if (in_right(0xD0, feet - 0x60))
        stop();
}

static void laboratory_left(void)
{
    if (feet < 0x65 && IN(x, 0x82, 0x86) && s.player)
        s.button = 1;
    s.top = 0x2F;
    if (ladder(x < 0xC0 ? 0xA0 : 0xE0))
        return;
    if (r >= 0xC8 && x < 0xD0)
        s.ray = 1;
    if (x <= 0x37) {
        if (in_left(0x37, feet - 0x59)) {
            if (IN(feet, 0x66, 0x78))
                side(10, 0xC8 - s.w);
            else
                stop();
        }
    } else if (r >= 0xF7) {
        if (IN(feet, 0x61, 0x68))
            feet = 0x6A;
        side(6, 8);
    }
}

static void laboratory(void)
{
    s.top = 0x37;
    if (ladder(x < 0x70 ? 0x48 : 0x98))
        return;
    if (IN(feet, 0x61, 0x68) && (r >= 0x15 && x < 0x24 || r >= 0xDC && x < 0xEC)) {
        stop();                 /* a statue */
        return;
    }
    if (x >= 8 && r < 0xF7)
        return;
    if (feet < 0x61)
        feet = 0x63;
    if (x < 8)
        side(5, AT_RIGHT);
    else
        side(7, 8);
}

static void laboratory_right(void)
{
    s.top = 0x2F;
    if (x < 0x40 && r >= 0x38)
        s.ray = 1;
    if (feet < 0x59 && IN(x, 0xA8, 0xAF))
        s.lift = 1;
    if (feet < 0x61) {
        if (x < 0x98 && r >= 0x80) {
            stop();
            return;
        }
        if (ladder(x < 0x30 ? 0x10 : 0x50))
            return;
    }
    if (x < 8) {
        if (feet < 0x68)
            feet = 0x6A;
        side(6, AT_RIGHT);
    } else if (in_right(0xC8, feet - 0x59)) {
        if (IN(feet, 0x65, 0x78))
            side(11, 0x32);
        else
            stop();
    }
}

static void dining(void)
{
    uint8_t depth = feet - 0x61;

    if (feet < 0x61 || in_left(0x30, depth)) {
        stop();
    } else if (x > 0x30) {
        if (feet < 0x73 && x < 0xAF && r >= 0x50)
            stop();             /* the table */
        else if (in_right(0xCF, depth)) {
            if (IN(feet, 0x67, 0x75) && door(5, 1))
                lead(0, 0x90, 0x42);
            else
                stop();
        }
    }
}

static void bedroom_red(void)
{
    uint8_t depth = feet - 0x61;

    if (feet < 0x61) {
        if (x < 0x37 && door(7, 10))
            lead(11, 0x98, 0x3F);
        else
            stop();
    } else if (r >= 0x57) {
        if (feet < 0x67 || r >= 0xD7 && (uint8_t)(feet - 0x67) < (uint8_t)(r - 0xD7))
            stop();
    } else if (in_left(0x30, depth) || in_right(0xD0, depth))
        stop();
}

static void bedroom_blue(void)
{
    if (feet < 0x61) {
        if (IN(x, 0xB8, 0xC0) && door(13, 9))
            lead(11, 0x50, 0x3F);
        else
            stop();
    } else if (x >= 0xA8) {
        if (x >= 0xCF && (uint8_t)(x - 0xCF) >= (uint8_t)(feet - 0x61))
            stop();
    } else if (feet < 0x67)
        stop();
    /* Fault: the left wall does not stop anybody. */
}

static void freezer(void)
{
    uint8_t depth = feet - 0x59;

    s.top = 0x47;
    s.ladder = x < 0x68 ? 0 : x < 0x98 ? 1 : 2;
    if (ladder(0x48 + 0x30 * s.ladder))
        return;
    if (x < 0x5D) {
        if (r >= 0x32 && feet >= 0x72)
            s.grip = 1;
    } else if (x < 0xBD && r >= 0x92 && IN(feet, 0x69, 0x76))
        s.grip = 1;
    if (in_left(0x37, depth)) {
        stop();
    } else if (in_right(0xC8, depth)) {
        if (IN(feet, 0x66, 0x77))
            side(5, 0x37);
        else
            stop();
    }
}

static void corridor(void)
{
    uint8_t depth = feet - 0x59;

    if (feet < 0x61 && (x < 0x4F || r >= 0xB0)) {
        stop();
        return;
    }
    if (feet < 0x59) {
        s.y += 2;
        if (IN(x, 0x4E, 0x52)) {
            if (door(9, 13))
                lead(12, 0xB4, 0x42);
            else
                stop();
        } else if (IN(x, 0x96, 0x9A)) {
            if (door(10, 7))
                lead(9, 0x3C, 0x42);
            else
                stop();
        }
    } else if (x <= 0x37) {
        if (in_left(0x37, depth)) {
            if (IN(feet, 0x65, 0x77))
                lead(7, 0xB4, 0x50);
            else
                stop();
        }
    } else if (in_right(0xC8, depth)) {
        if (IN(feet, 0x68, 0x77) && door(11, 0))
            lead(0, 0x7A, 0x16);
        else
            stop();
    }
}

void walk(void)
{
    s.ray = s.at_top = s.lift = s.button = s.grip = s.put = s.climbs = 0;
    feet = s.y + 32;
    x = s.x;
    r = x + s.w;
    if (feet >= 0x7F) {
        stop();
        return;
    }
    switch (s.room) {
    case 0: hall(); break;
    case 1: stairs(); break;
    case 2: ballroom_left(); break;
    case 3: stage(); break;
    case 4: ballroom_right(); break;
    case 5: laboratory_left(); break;
    case 6: laboratory(); break;
    case 7: laboratory_right(); break;
    case 8: dining(); break;
    case 9: bedroom_red(); break;
    case 10: freezer(); break;
    case 11: corridor(); break;
    case 12: bedroom_blue(); break;
    }
}

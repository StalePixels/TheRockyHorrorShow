/* The rules of the game. They change the state and never draw. docs/map.md has the numbers. */
#ifndef RULES_H
#define RULES_H

#include <stdint.h>

#define PEOPLE 8
enum { FRANK, RIFF, MAGENTA, ROCKY, EDDIE, PARTNER, PLAYER, COLUMBIA };

#define ROOMS 14
#define POOL 13
#define NOWHERE 0xFF
#define PIECES 15
#define CLOTHES 15              /* the 16th thing that lies about */
#define ENTRIES 17              /* doors and keys */

#define RIGHT 1
#define LEFT 2
#define DOWN 4
#define UP 8
#define FIRE 16

typedef struct {
    uint8_t room, x, y;
    uint8_t px, py;             /* the place in the last pass */
    uint8_t count, way;         /* passes to go, and where to */
    uint8_t chase;              /* LEFT or RIGHT when he runs after the player */
    uint8_t n;                  /* pictures that he has had */
    uint8_t flip;               /* he looks to the left */
    uint8_t from_x, from_y;     /* where the view has him at the start of the pass */
} person_t;

typedef struct {
    uint8_t there;              /* 1: the door is closed, the key lies there */
    uint8_t mirror, column, row, w, h;
    uint16_t picture;           /* an address of the original */
} entry_t;

typedef struct {
    uint8_t room, x, y;
} thing_t;

typedef struct {
    uint8_t x, y;
    int8_t dx, dy;
} float_t;

/* What a pass wants from the view, bits of g.want. */
#define WANT_ROOM 1             /* another room: draw it */
#define WANT_THINGS 2           /* something was taken or opened in this one */
#define WANT_PIECE 4            /* a piece went into the machine */
#define WANT_PANEL 8            /* the slots of the pieces */

/* g.over */
enum { ON, DEAD_RAY, DEAD_RIFF, DEAD_FRANK, DEAD_EDDIE, TIME_UP, ESCAPED };

typedef struct {
    person_t who[PEOPLE];
    entry_t entry[ENTRIES];
    uint8_t first[ROOMS], entries[ROOMS];
    thing_t thing[PIECES + 1];
    uint8_t placed[PIECES];     /* in the machine */
    uint8_t carried;            /* a piece, or NOWHERE */
    uint8_t pieces_in;
    uint8_t key;
    uint8_t undressed;
    uint8_t over, want;
    /* the clocks of the interrupt */
    uint8_t time, gauge;
    uint16_t time_wait;
    uint8_t gauge_wait;
    /* places that do something */
    uint8_t ray;                /* he is in it */
    uint8_t ray_off;            /* passes that it is still off */
    uint8_t curtain;            /* 5 down to 0, then up: 255 */
    uint8_t curtain_pushed, curtain_count;
    uint8_t button;             /* 1: pressed once */
    uint8_t tank;               /* passes until Rocky gets out, then 255 */
    uint8_t lift, lift_up, lift_wait;     /* place, way, passes at the end */
    uint8_t riding;
    uint8_t lamp, lamps_done, lamps, lamp_on; /* the lamp that is lit or was */
    uint8_t shot, shot_x, shot_y, shot_level, shot_flip;
    uint8_t eddie_x0, eddie_x1, eddie_back, eddie_goes;
    uint8_t at_top, grip, at_ladder, shaft;
    uint8_t mages_flip;         /* Magenta and Columbia look the same way */
    uint8_t riff_line, eddie_turn, chase_way;
    uint8_t mages_way;
    uint8_t joy, last_way, fired;
    uint8_t climbs;
    uint8_t candle, candle_wait, candle_slow;
    float_t floating[4];
    uint8_t near_floating;
    /* the talk after this pass */
    uint8_t talk_lines, talk_x, talk_y;
    uint16_t talk;              /* address of the text in the original */
    uint8_t talk_death;
    uint8_t cost;               /* length of the pass, 1/16 of a frame */
} state_t;

extern state_t g;
extern uint16_t seed;
uint8_t chance(void);
uint8_t coin(void);             /* 0 or 1, from the CPU's counter R as in the original: keys.c */

/* A step: what walk() gets and what it leaves. Flags are not 0 when the place was touched. */
typedef struct {
    uint8_t room, x, y, w;
    uint8_t old_x, old_y;
    uint8_t player;             /* 1: it is his step */
    uint8_t top, at_top, ladder;    /* the ladder's top, he is at it, its number in room 10 */
    uint8_t lift, button, grip, put, climbs, ray;
} step_t;

extern step_t s;
void walk(void);                /* walk.c */

void sound_buzz(uint8_t length);        /* main memory */
void sound_gauge(uint8_t at);

/* Bank rules. */
void *rules_new(void);
void *rules_pass(void);

/* inside the bank */
void person_walk(person_t *p, uint8_t w);
uint8_t meet(uint8_t ax, uint8_t ay, uint8_t aw, uint8_t bx, uint8_t by, uint8_t bw);
extern uint8_t level;
uint8_t touches(uint8_t ax, uint8_t ay, uint8_t bx, uint8_t by, uint8_t w, uint8_t h);
void chase(uint8_t n);
void people_pass(void);
void meetings(void);
void eddie_pass(void);
void pool_pass(void);
void step_way(uint8_t way);

extern const uint8_t people_cells[PEOPLE], people_cost[PEOPLE], room_cost[ROOMS], room_change[ROOMS], eddie_y0[12], eddie_y1[12];     /* tables.c */

/* Tables of the original, in main memory: tables_get in main.c. */
extern uint8_t tab_places[0x70], tab_doors[0xA1], tab_floats[16];

#endif

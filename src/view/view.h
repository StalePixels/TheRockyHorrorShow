/* Inside the bank view. */
#ifndef VIEW_H
#define VIEW_H

#include "game.h"

#define ROOM_ROWS 128
#define PANEL_Y 128

/* The first pattern of each picture in PAGE_CAST, 256 bytes each. */
enum {
    T_FRANK = 0,                /* front, back, side: 3 pictures of 2 */
    T_RIFF = 18,                /* 4 of 4 */
    T_MAGENTA = 34,             /* 4 of 2 */
    T_COLUMBIA = 42,
    T_ROCKY = 50,               /* 4 of 4 */
    T_EDDIE = 66,               /* 2 of 6 */
    T_BRAD = 78,                /* side 4, back 3, front 3, undressed 2, of 2 */
    T_JANET = 102,
    T_POOL = 126,               /* 3 of 4 */
    T_SHOT = 138,
    T_RAY = 139,                /* 2 */
    T_SPARKS = 141,             /* 4 */
    T_ALL = 145
};

/* Slots in the pattern RAM. */
#define SLOT_FRONT 24
#define SLOT_MORE  48           /* shot, ray, sparks */
#define SLOT_POOL  24

#define FRONTS 24
typedef struct {
    uint8_t x, y;
} front_t;

extern front_t fronts[FRONTS];
extern uint8_t fronts_n, front_key;     /* the y at which they stand */

/* room.c */
void rooms_make(void);
void room_build(void);          /* the player's room on the other picture, then it is shown */
void things_draw(void);
void shaft_draw(void);
void curtain_row(uint8_t row);
void piece_in(uint8_t n);
void partner_in(void);
void partner_out(void);
void lamp_draw(uint8_t lit);

/* people_view.c */
void cast_make(void);
void cast_pass(void);
void cast_snap(void);           /* everybody is where he is, with no way to go */
extern uint8_t tick;            /* passes */

/* The tables of the bank, in main memory: shared.c. */
extern const uint8_t slot_of[PEOPLE];   /* his first slot in the pattern RAM */
extern uint8_t pose_of[PEOPLE];         /* the first pattern of what his slots have */
extern uint8_t order[16], order_keys[16];   /* what is in the picture, the nearest first */
extern const uint8_t bubble_cut[4], tear_colours[8];
extern uint8_t float_x[4], float_y[4];  /* the things in the pool at the start of the pass */

/* view.c */
void panel_draw(void);
void slots_draw(void);

#endif

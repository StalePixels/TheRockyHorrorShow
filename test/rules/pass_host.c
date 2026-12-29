/* Runs each pass that pass.lua recorded through src/rules/, from the original's state before it, and
 * compares the state after it. */
#include <stdio.h>
#include <string.h>
#include "rules/rules.h"

state_t g; step_t s; uint16_t seed;
uint8_t tab_places[0x70], tab_doors[0xA1], tab_floats[16];
void sound_buzz(uint8_t n) { (void)n; }
void sound_gauge(uint8_t n) { (void)n; }
static uint8_t side;            /* what R gives in this pass: pass.lua decides it */
uint8_t coin(void) { return side; }

static const int from[][2] = {{0xA0BB, 129}, {0xA2A3, 2}, {0xA2CE, 2}, {0xA322, 2}, {0xA27D, 1}, {0xA2F0, 2}, {0x9B83, 1}, {0x9B91, 1}, {0x9B29, 1}, {0x9B37, 1},
    {0x9B59, 1}, {0x9B67, 1}, {0xA8B3, 2}, {0x81CB, 2}, {0xB114, 5}, {0xB29C, 1}, {0x97E3, 2}, {0xA7C3, 2}, {0xA196, 1}, {0x86AD, 1}, {0xA8B5, 1},
    {0xA98F, 4}, {0xB552, 5}, {0x97E6, 1}, {0x86AA, 1}, {0x9893, 1}, {0x9649, 48}, {0xA758, 8}, {0xA9C9, 4}, {0x8A4B, 16}, {0x8ADB, 1}, {0xA1D5, 1},
    {0x8ADD, 1}, {0xA1A9, 1}, {0xA19A, 1}, {0x902F, 1}, {0x9B53, 1}, {0x97E0, 1}, {0xA294, 1}, {0xA6FE, 1}, {0xB955, 119}, {0x9030, 2}};
#define N (int)(sizeof from / sizeof from[0])
static int rec_size(void) { int i, n = 0; for (i = 0; i < N; ++i) n += from[i][1]; return n; }

static uint8_t *rec;
static uint8_t at(int a)
{
    int i, o = 0;
    for (i = 0; i < N; o += from[i++][1])
        if (a >= from[i][0] && a < from[i][0] + from[i][1])
            return rec[o + a - from[i][0]];
    printf("no 0x%X\n", a);
    return 0;
}

static uint8_t way(uint8_t h) { return (h & 1 ? RIGHT : 0) | (h & 2 ? DOWN : 0) | (h & 4 ? UP : 0) | (h & 8 ? LEFT : 0); }

static void get(state_t *q)
{
    int i;
    memset(q, 0, sizeof *q);
    for (i = 0; i < 8; ++i) {
        person_t *p = q->who + i;
        p->room = at(0xA0BB + 8 * i); p->x = at(0xA0BC + 8 * i); p->y = at(0xA0BD + 8 * i);
        p->px = at(0xA118 + 2 * i); p->py = at(0xA119 + 2 * i);         /* where he was before his last step */
    }
#define WALK(n, a) q->who[n].count = at(a); q->who[n].way = way(at(a + 1))
    WALK(ROCKY, 0xA2A3); WALK(MAGENTA, 0xA2CE); WALK(RIFF, 0xA322); WALK(FRANK, 0xA2F0);
    q->who[COLUMBIA].count = at(0xA27D);
    q->who[FRANK].chase = at(0x9B83) ? at(0x9B91) : 0;
    q->who[MAGENTA].chase = at(0x9B29) ? at(0x9B37) : 0;
    q->who[COLUMBIA].chase = at(0x9B59) ? at(0x9B67) : 0;
    q->who[RIFF].flip = !at(0xA75B);
    q->chase_way = at(0x81CB);
    q->undressed = !!at(0x81CC);
    q->carried = at(0xB114) ? at(0xB116) : NOWHERE;
    q->key = !!at(0xB29C);
    q->lift = at(0x97E3); q->lift_up = !!at(0x97E4); q->lift_wait = at(0xA112) ? at(0xA100) : 0;
    q->curtain = at(0xA7C3); q->curtain_count = at(0xA7C4); q->curtain_pushed = at(0xA196);
    q->gauge = at(0x86AD);
    q->eddie_goes = at(0xA8B5) >> 1 & 1; q->eddie_back = at(0xA8B5) & 1; q->eddie_x0 = at(0xA991); q->eddie_x1 = at(0xA992);
    q->lamp = at(0xB552); q->at_ladder = at(0xB553); q->lamps = at(0xB554); q->lamps_done = at(0xB555); q->at_top = at(0xB556); q->lamp_on = at(0x97E6);
    q->ray_off = at(0x86AA); q->ray = at(0x9893);
    for (i = 0; i < 16; ++i) { q->thing[i].room = at(0x9649 + 3 * i); q->thing[i].x = at(0x964A + 3 * i); q->thing[i].y = at(0x964B + 3 * i); }
    q->eddie_turn = at(0xA9C9); q->shot = at(0xA9CA) ? at(0xA9CB) : 0; q->riff_line = at(0xA9CC); q->shot_level = at(0xA6FE);
    for (i = 0; i < 16; ++i) ((uint8_t *)q->floating)[i] = at(0x8A4B + i);
    q->near_floating = at(0x8ADB); q->grip = at(0xA1D5); q->last_way = at(0x8ADD);
    q->riding = !!at(0xA1A9); q->pieces_in = at(0x902F); q->button = at(0x97E0);
    q->tank = at(0xA294) ? at(0xA114) : NOWHERE;
    q->time = 50; q->time_wait = 480;
    for (i = 0; i < ENTRIES; ++i) {
        int e = 0xB955 + 7 * i;
        q->entry[i].there = at(e) & 1; q->entry[i].column = at(e + 1); q->entry[i].row = at(e + 2); q->entry[i].w = at(e + 3); q->entry[i].h = at(e + 4);
    }
    {
        static const uint8_t n[ROOMS] = {3, 2, 0, 0, 0, 0, 0, 0, 2, 2, 0, 4, 2, 2};
        int f = 0;
        for (i = 0; i < ROOMS; f += n[i++]) { q->first[i] = f; q->entries[i] = n[i]; }
    }
}

static int bad, passes, what[64], shown;
static const char *names[64];
static void same(int k, const char *name, int o, int m, int pass, int room, int joy)
{
    names[k] = name;
    if (o == m) return;
    ++bad;
    if (what[k]++ < 3 && shown++ < 60) printf("pass %d room %d joy %02x: %s is %d, ours %d\n", pass, room, joy, name, o, m);
}

int main(int n, char **a)
{
    static uint8_t b[2][1024];
    const int REC = rec_size();
    FILE *f = fopen(a[1], "rb");
    static state_t next;
    int i, k, size = REC + 7;
    (void)n;
    fread(b[0], 1, size, f);
    for (i = 1; fread(b[i & 1], 1, size, f) == (size_t)size; ++i) {
        uint8_t *x = b[(i & 1) ^ 1], *y = b[i & 1];
        int joy = x[REC], room, over = y[REC + 1], talk = y[REC + 2];
        if (y[REC + 3]) continue;
        rec = x; get(&g); seed = at(0xA8B3) | at(0xA8B4) << 8; room = g.who[PLAYER].room;
        if (room == 8) {                /* the candle takes random numbers */
            uint8_t m = at(0x9031) ? 0x18 : 0x38, c = at(0x9030) - (m == 0x18 ? 2 : 1);
            if (!c) while (!(chance() & m)) ;
        }
        g.joy = joy;
        side = x[REC + 4];
        memset(&s, 0, sizeof s);
        s.button = at(0xA1A7 - 0xA1A7 + 0x97E0) && 0;
        rules_pass();
        rec = y; get(&next);
        ++passes;
        same(0, "the end", over ? over : 0, g.over ? g.over : g.talk_death, i, room, joy);
        if (over || g.over || g.talk_death) continue;
        same(1, "the talk", talk, g.talk_lines, i, room, joy);
        for (k = 0; k < 8; ++k) {
            static const char *who[8][3] = {{"frank room", "frank x", "frank y"}, {"riff room", "riff x", "riff y"}, {"magenta room", "magenta x", "magenta y"},
                {"rocky room", "rocky x", "rocky y"}, {"eddie room", "eddie x", "eddie y"}, {"partner", "", ""}, {"player room", "player x", "player y"}, {"columbia room", "columbia x", "columbia y"}};
            if (k == PARTNER) continue;
            same(4 + 3 * k, who[k][0], next.who[k].room, g.who[k].room, i, room, joy);
            same(5 + 3 * k, who[k][1], next.who[k].x, g.who[k].x, i, room, joy);
            same(6 + 3 * k, who[k][2], next.who[k].y, g.who[k].y, i, room, joy);
        }
        same(30, "the seed", at(0xA8B3) | at(0xA8B4) << 8, seed, i, room, joy);
        same(31, "clothes", next.undressed, g.undressed, i, room, joy);
        same(32, "key", next.key, g.key, i, room, joy);
        same(33, "carried", next.carried, g.carried, i, room, joy);
        same(34, "lift", next.lift, g.lift, i, room, joy);
        same(35, "lift wait", next.lift_wait, g.lift_wait, i, room, joy);
        same(36, "curtain", next.curtain, g.curtain, i, room, joy);
        same(37, "ray", !!next.ray, !!g.ray, i, room, joy);
        same(38, "shot", next.shot, g.shot, i, room, joy);
        same(39, "riding", next.riding, g.riding, i, room, joy);
        same(40, "frank chase", next.who[0].chase, g.who[0].chase, i, room, joy);
        same(41, "magenta chase", next.who[2].chase, g.who[2].chase, i, room, joy);
        same(42, "columbia chase", next.who[7].chase, g.who[7].chase, i, room, joy);
        same(43, "tank", next.tank, g.tank, i, room, joy);
        same(44, "pieces in", next.pieces_in, g.pieces_in, i, room, joy);
        same(45, "floating", memcmp(next.floating, g.floating, 16) != 0, 0, i, room, joy);
        same(46, "lamps", next.lamps * 16 + next.lamps_done, g.lamps * 16 + g.lamps_done, i, room, joy);
        for (k = 0; k < ENTRIES; ++k) same(47, "a door", next.entry[k].there, g.entry[k].there, i, room, joy);
        for (k = 0; k < 16; ++k) same(48, "a thing", next.thing[k].room, g.thing[k].room, i, room, joy);
        same(49, "ray off", next.ray_off, g.ray_off, i, room, joy);
    }
    printf("%d passes, %d differences\n", passes, bad);
    for (k = 0; k < 64; ++k) if (what[k]) printf("  %s %d\n", names[k], what[k]);
    return bad != 0;
}

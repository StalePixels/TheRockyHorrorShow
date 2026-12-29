/* The same places through src/rules/walk.c, and what differs from the file of walk.lua. */
#include <stdio.h>
#include <string.h>
#include "rules/rules.h"

state_t g;
step_t s;

int main(int n, char **a)
{
    FILE *f = fopen(a[1], "rb");
    int room, k, kind, x, y, i, bad = 0, shown = 0;
    long all = 0;
    unsigned char o[9];

    for (room = 0; room < 13; ++room) for (k = 0; k < 2; ++k) for (kind = 0; kind < 4; ++kind) {
        int here = 0;
        if (k && kind % 3) continue;
        for (y = 0; y < 0x60; y += 2) for (x = 0; x < 256; x += 2) {
            if (fread(o, 1, 9, f) != 9) { puts("the file is too short"); return 1; }
            memset(&g, 0, sizeof g);
            memset(&s, 0, sizeof s);
            for (i = 0; i < ENTRIES; ++i) g.entry[i].there = kind == 0;
            g.curtain = kind == 0 ? 5 : 255;
            g.undressed = kind == 2;
            s.player = kind == 1;
            s.room = room; s.x = x; s.y = y; s.w = k ? 32 : 16; s.old_x = 1; s.old_y = kind == 3 ? 0x16 : 3;
            walk();
            ++all;
            unsigned char m[9] = { s.room, s.x, s.y, s.put, s.lift, s.ray, s.grip, s.button, s.climbs };
            for (i = 0; i < 9 && (i < 3 ? m[i] == o[i] : !m[i] == !o[i]); ++i) ;
            if (i < 9) {
                ++bad;
                if (here++ < 3 && shown++ < 40)
                    printf("room %d w %d kind %d at %02x %02x: original %02x %02x %02x flags %d%d%d%d%d%d, ours %02x %02x %02x %d%d%d%d%d%d\n", room, s.w, kind, x, y,
                        o[0], o[1], o[2], !!o[3], !!o[4], !!o[5], !!o[6], !!o[7], !!o[8], m[0], m[1], m[2], m[3], m[4], m[5], m[6], m[7], m[8]);
            }
        }
    }
    printf("%ld places, %d differ\n", all, bad);
    return bad != 0;
}

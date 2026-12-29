/* Writes the places of the fields of state_t as a Lua table. zsdcc puts no space between fields. */
#include <stdint.h>
#pragma pack(1)
#include "rules/rules.h"
#include <stddef.h>
#include <stdio.h>
#define F(f) printf("  %s = {%zu, %zu},\n", #f, offsetof(state_t, f), sizeof ((state_t *)0)->f);
#define P(f) printf("  %s = {%zu, %zu},\n", #f, offsetof(person_t, f), sizeof ((person_t *)0)->f);
int main(void)
{
    puts("return {\n fields = {");
    F(who) F(entry) F(first) F(entries) F(thing) F(placed) F(carried) F(pieces_in) F(key) F(undressed) F(over) F(want) F(time) F(gauge)
    F(time_wait) F(gauge_wait) F(ray) F(ray_off) F(curtain) F(button) F(tank) F(lift) F(lift_up) F(lift_wait) F(riding) F(lamp) F(lamp_on)
    F(lamps) F(lamps_done) F(shot) F(joy) F(fired) F(at_top) F(at_ladder) F(talk_lines) F(cost) F(eddie_goes) F(eddie_back)
    puts(" },\n person = {");
    P(room) P(x) P(y) P(px) P(py) P(count) P(way) P(chase)
    printf(" },\n person_size = %zu, thing_size = %zu, entry_size = %zu, size = %zu\n}\n", sizeof(person_t), sizeof(thing_t), sizeof(entry_t), sizeof(state_t));
    return 0;
}

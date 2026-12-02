/* The match engine rule options (0.8.0 slices 11 and 29): off gives the original's result, on gives the fix. */
#include "rules.h"
#include <stdio.h>

#define CHECK(x) do { if (!(x)) { printf("FAIL line %d: %s\n", __LINE__, #x); return 1; } } while (0)

static int on = -1;         /* the id of the rule option that is on */
int rule_on(int id) { return id == on; }

uint32_t rt_creativity_fix(void);
uint32_t rt_marking_byte(uint32_t sum);
uint32_t rt_fitness_fix(void);
uint32_t rt_keepers_fix(void);

int main(void)
{
    for (int rule = -1; rule < RULE_IDS; rule++) {
        on = rule;
        int fix = rule == RULE_CREATIVITY_MARKING;
        CHECK(rt_creativity_fix() == (uint32_t)fix);
        CHECK(rt_fitness_fix() == (rule == RULE_FITNESS));
        CHECK(rt_keepers_fix() == (rule == RULE_KEEPERS));
        for (int v = 2; v < 400; v++)
            CHECK(rt_marking_byte((uint32_t)v) == (uint32_t)(fix && v > 127 ? 127 : v & 0xff));
    }
    puts("PASS");
    return 0;
}

/* The rule options for new players (0.8.0 slices 10 and 28, src/recomp_rt/win/regen_rules_rule.c). */
#include "regen_rules.h"

#include <stdio.h>

static int fails;

static void expect(int got, int want, const char *what)
{
    if (got == want) return;
    printf("FAIL %s: %d, not %d\n", what, got, want);
    fails++;
}

static unsigned seed = 1;
static int rnd(int n) { seed = seed * 1103515245u + 12345u; return n > 0 ? (int)((seed >> 16) % (unsigned)n) : 0; }
static int lowest(int n) { (void)n; return 0; }
static int highest(int n) { return n - 1; }

static int mean(int gk, int defender)
{
    long sum = 0;
    for (int i = 0; i < 100000; i++) sum += regen_positioning(gk, 1, defender, 1, rnd);
    return (int)(sum / 100000);
}

int main(void)
{
    /* Positioning: inside the 2001 spread of the position, for keepers, defenders and the others. */
    expect(regen_positioning(20, 1, 1, 1, lowest), -74, "keeper, lowest");
    expect(regen_positioning(20, 1, 1, 1, highest), 68, "keeper, highest");
    expect(regen_positioning(1, 1, 20, 1, lowest), -80, "defender, lowest");
    expect(regen_positioning(1, 1, 1, 15, highest), 113, "anchor, highest");
    expect(regen_positioning(1, 15, 1, 1, highest), 113, "sweeper, highest");
    expect(regen_positioning(1, 14, 14, 14, highest), 90, "other, highest");
    /* The means of the 2001 data are -14.9, -10.0 and -26.3. */
    int m = mean(20, 1);
    expect(m >= -18 && m <= -12, 1, "keeper mean");
    m = mean(1, 20);
    expect(m >= -13 && m <= -7, 1, "defender mean");
    m = mean(1, 1);
    expect(m >= -29 && m <= -23, 1, "other mean");
    expect(regen_strong(7499), 0, "not strong");
    expect(regen_strong(7500), 1, "strong");
    if (!fails) printf("ok\n");
    return fails != 0;
}

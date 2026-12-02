/* The regen fixes (0.8.0 slice 10) without game memory: regen_rules.h. */
#include "regen_rules.h"

/* Positioning of the players with a current ability of 30 or more in the 2001 data after the original's conversion
 * (0x535a80): the lowest value, each twentieth of the players, the highest. Keepers (3,818), players with 15 or more
 * as sweeper, defender or anchor (15,803), and the others (18,356). */
#define STEPS 20
static const int8_t spread[3][STEPS + 1] = {
    {-74, -37, -34, -31, -29, -27, -24, -22, -20, -19, -17, -15, -13, -11, -9, -7, -4, -1, 4, 17, 68},
    {-80, -47, -38, -33, -29, -26, -23, -21, -18, -16, -13, -11, -8, -5, -2, 2, 7, 14, 25, 41, 113},
    {-95, -59, -52, -47, -43, -39, -37, -34, -32, -30, -28, -26, -24, -22, -19, -17, -13, -9, -3, 16, 90},
};

int regen_positioning(int gk, int sweeper, int defender, int anchor, RegenRandom random)
{
    const int8_t *v = spread[gk >= 15 ? 0 : sweeper >= 15 || defender >= 15 || anchor >= 15 ? 1 : 2];
    int step = random(STEPS);
    return v[step] + random(v[step + 1] - v[step] + 1);
}

int regen_strong(int reputation) { return reputation >= 7500; }

/* The regen rule options (0.8.0 slices 10 and 28) without game memory: regen_rules.h. */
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

int regen_positioning_group(int gk, int sweeper, int defender, int anchor)
{
    return gk >= 15 ? 0 : sweeper >= 15 || defender >= 15 || anchor >= 15 ? 1 : 2;
}

int regen_positioning(int gk, int sweeper, int defender, int anchor, RegenRandom random)
{
    const int8_t *v = spread[regen_positioning_group(gk, sweeper, defender, anchor)];
    int step = random(STEPS);
    return v[step] + random(v[step + 1] - v[step] + 1);
}

/* Long game repair. Positioning is stored relative to CA, as 17 other attributes are, so the repair works on
 * d = Positioning - reference, the reference being the mean of 13 of those others (REPAIR_REFERENCE). The spread of d
 * by group in a new game (every player of the test game start.sav, July 2001, English leagues: 701 keepers, 3,101
 * defenders, 3,412 others; docs/research/2026-12-11-long-game-goals.md). The lowest value, each twentieth, the
 * highest. */
static const int16_t repair_spread[3][STEPS + 1] = {
    {-59, -9, -5, 0, 3, 5, 7, 10, 12, 14, 16, 18, 21, 23, 26, 29, 33, 36, 42, 61, 121},
    {-53, -27, -21, -16, -13, -10, -7, -5, -2, 0, 3, 5, 7, 10, 13, 16, 20, 28, 44, 59, 107},
    {-65, -34, -29, -25, -22, -19, -17, -15, -13, -11, -9, -7, -5, -3, -1, 2, 5, 9, 15, 45, 111},
};

const uint8_t repair_reference[REPAIR_REFERENCE] = {
    0x1e, 0x23, 0x24, 0x26, 0x27, 0x2b, 0x31, 0x32, 0x33, 0x37, 0x38, 0x3e, 0x43,
};

int positioning_reference(const int8_t *values)
{
    int sum = 0;
    for (int i = 0; i < REPAIR_REFERENCE; i++) sum += values[i];
    return sum / REPAIR_REFERENCE;                  /* toward zero */
}

int positioning_repair_value(int group, int rank, int count)
{
    if (group < 0 || group > 2 || count <= 0 || rank < 0 || rank >= count) return 0;
    const int16_t *v = repair_spread[group];
    /* The middle of rank's share of the group, on the 20 steps of the spread: (2 rank + 1) / (2 count) x 20. */
    long num = (2L * rank + 1) * STEPS, den = 2L * count;
    int step = (int)(num / den);
    long part = num % den;
    return v[step] + (int)((v[step + 1] - v[step]) * part / den);
}

int regen_strong(int reputation) { return reputation >= 7500; }

int regen_keeps_playing(int retirements, int player, int kind, int age, int goalkeeper)
{
    if (!retirements || !player || (kind != 1 && kind != 2 && kind != 0x10)) return 0;
    return retirements == 2 || age < (goalkeeper ? 37 : 34);
}

int regen_any_age_stays(int player, int kind, int age)
{
    if (player) return (kind == 1 || kind == 2) && age > 45 && age <= 60;
    return kind == 0x20 && age > 75 && age <= 90;
}

int regen_new_game_count(int level, int original, int rows, int rows_kept, int players, int players_kept,
                         int preferences, int preferences_kept)
{
    static const int tenths[] = {10, 13, 15, 19};
    if (level < 1 || level > 3 || original < 0) return original;
    long long n = (long long)original * tenths[level] / 10;
    int room = rows - rows_kept - 0x52d;        /* the spare staff rows that the original keeps (0x525f9b) */
    if (players - players_kept < room) room = players - players_kept;
    if (preferences - preferences_kept < room) room = preferences - preferences_kept;
    if (n > room) n = room;
    return n < original ? original : (int)n;
}

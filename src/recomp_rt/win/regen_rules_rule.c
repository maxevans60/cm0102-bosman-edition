/* The regen rule options (0.8.0 slices 10 and 28) without game memory: regen_rules.h. */
#include "regen_rules.h"

#include <stdlib.h>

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

/* Fresh skills (issue 115, docs/research/2026-12-12-long-game-skills.md). The stored Anticipation and Decisions of
 * every player of the test game start.sav (July 2001, English leagues): outfield players 18 or less (1,130), 19 to 23
 * (2,567), 24 or more (2,816), and keepers at all ages (701), with keeper Reflexes. The lowest value, each twentieth of
 * the players, the highest. A keeper's Handling is the negative of his Reflexes, as the keeper step of 0x538bc0
 * (0x538e7d..0x538e97) leaves it, or with RULE_KEEPERS (which skips that step) a roll of its own. */
static const int8_t fresh_spread[4][2][STEPS + 1] = {
    {{-76, -65, -60, -56, -52, -48, -45, -43, -41, -39, -36, -34, -32, -30, -28, -25, -20, -14, 3, 23, 84},
     {-86, -66, -61, -58, -54, -49, -47, -44, -42, -40, -38, -36, -33, -31, -29, -26, -23, -18, -7, 19, 63}},
    {{-83, -63, -57, -51, -47, -44, -41, -39, -37, -35, -32, -30, -28, -25, -23, -20, -16, -12, -1, 20, 89},
     {-88, -64, -58, -53, -48, -45, -42, -40, -38, -36, -34, -32, -30, -28, -25, -23, -19, -15, -8, 14, 74}},
    {{-81, -56, -48, -43, -39, -36, -34, -32, -30, -28, -25, -24, -21, -19, -17, -14, -11, -7, -2, 14, 64},
     {-88, -57, -49, -44, -41, -38, -36, -34, -32, -30, -28, -26, -24, -22, -20, -18, -15, -12, -7, 4, 89}},
    {{-54, -37, -34, -31, -29, -27, -24, -22, -20, -19, -17, -16, -15, -13, -11, -9, -7, -5, -1, 7, 77},
     {-72, -38, -34, -32, -30, -27, -26, -25, -23, -21, -20, -18, -16, -14, -13, -11, -9, -7, -2, 8, 74}},
};
static const int8_t fresh_reflexes[STEPS + 1] = {
    -66, -25, -12, -8, -5, -3, -3, 0, 0, 0, 2, 2, 2, 5, 5, 7, 8, 10, 14, 22, 58,
};

static const int8_t fresh_handling[STEPS + 1] = {   /* for keepers with RULE_KEEPERS (Handling apart from Reflexes) */
    -57, -22, -14, -10, -9, -8, -5, -5, -3, -3, -2, 0, 0, 0, 2, 2, 5, 7, 11, 24, 66,
};

static int fresh_roll(const int8_t *v, RegenRandom random)
{
    int step = random(STEPS);
    return v[step] + random(v[step + 1] - v[step] + 1);
}

int regen_fresh_group(int gk, int age)
{
    return gk >= 15 ? 3 : age <= 18 ? 0 : age <= 23 ? 1 : 2;
}

FreshSkills regen_fresh_skills(int gk, int age, int keepers_apart, RegenRandom random)
{
    int g = regen_fresh_group(gk, age);
    FreshSkills f = {0, 0, 0, 0, g == 3};
    f.anticipation = (int8_t)fresh_roll(fresh_spread[g][0], random);
    f.decisions = (int8_t)fresh_roll(fresh_spread[g][1], random);
    if (f.keeper) {
        f.reflexes = (int8_t)fresh_roll(fresh_reflexes, random);
        f.handling = keepers_apart ? (int8_t)fresh_roll(fresh_handling, random) : (int8_t)-f.reflexes;
    }
    return f;
}

/* Long game repair. Positioning is stored relative to CA, as 17 other attributes are, so the repair works on
 * d = Positioning - reference, the reference being the mean of 11 of those others (REPAIR_REFERENCE). Anticipation and
 * Decisions are left out: they move with age (0x5d50ab, 0x5d547d) and at each new player (0x7abac0). The spread of d
 * by group in a new game (every player of the test game start.sav, July 2001, English leagues: 701 keepers, 3,101
 * defenders, 3,412 others; docs/research/2026-12-11-long-game-goals.md). The lowest value, each twentieth, the
 * highest. */
static const int16_t repair_spread[3][STEPS + 1] = {
    {-52, -8, -4, 1, 5, 7, 9, 12, 14, 16, 18, 21, 23, 26, 29, 32, 36, 39, 46, 63, 120},
    {-52, -27, -21, -17, -13, -10, -7, -5, -2, 1, 3, 6, 8, 11, 14, 17, 22, 30, 44, 59, 110},
    {-63, -36, -30, -26, -23, -20, -17, -15, -13, -12, -9, -8, -5, -3, -1, 2, 5, 9, 16, 44, 109},
};

const uint8_t repair_reference[REPAIR_REFERENCE] = {
    0x23, 0x26, 0x27, 0x2b, 0x31, 0x32, 0x33, 0x37, 0x38, 0x3e, 0x43,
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

static int repair_order(const void *a, const void *b)
{
    const RepairRow *x = a, *y = b;
    if (x->d != y->d) return x->d < y->d ? -1 : 1;
    return x->row < y->row ? -1 : x->row > y->row;
}

void positioning_repair_rows(int group, RepairRow *rows, int count)
{
    if (count <= 0) return;
    qsort(rows, (size_t)count, sizeof *rows, repair_order);
    for (int k = 0; k < count; k++) {
        int value = rows[k].ref + positioning_repair_value(group, k, count);
        rows[k].value = (int8_t)(value > 125 ? 125 : value < -125 ? -125 : value);  /* the limits of 0x5d61d0 */
    }
}

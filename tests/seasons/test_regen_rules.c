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
    /* Fresh skills: the 2001 spread of the group (age for outfield players, all keepers), keeper Handling = -Reflexes. */
    expect(regen_fresh_group(20, 30), 3, "fresh group of a keeper");
    expect(regen_fresh_group(14, 18), 0, "fresh group, outfield 18");
    expect(regen_fresh_group(14, 19), 1, "fresh group, outfield 19");
    expect(regen_fresh_group(14, 23), 1, "fresh group, outfield 23");
    expect(regen_fresh_group(14, 24), 2, "fresh group, outfield 24");
    FreshSkills f = regen_fresh_skills(1, 16, 0, lowest);
    expect(f.anticipation, -76, "young outfield Anticipation, lowest");
    expect(f.decisions, -86, "young outfield Decisions, lowest");
    expect(f.keeper || f.reflexes || f.handling, 0, "outfield: no Reflexes or Handling");
    f = regen_fresh_skills(1, 26, 0, highest);
    expect(f.anticipation, 64, "older outfield Anticipation, highest");
    expect(f.decisions, 89, "older outfield Decisions, highest");
    f = regen_fresh_skills(20, 17, 1, lowest);
    expect(f.reflexes, -66, "keeper apart, Reflexes lowest");
    expect(f.handling, -57, "keeper apart (goalkeeper_fix), Handling a roll of its own");
    f = regen_fresh_skills(20, 17, 0, highest);
    expect(f.keeper, 1, "keeper");
    expect(f.anticipation, 77, "keeper Anticipation, highest");
    expect(f.decisions, 74, "keeper Decisions, highest");
    expect(f.reflexes, 58, "keeper Reflexes, highest");
    expect(f.handling, -58, "keeper Handling, the negative of Reflexes");
    {
        long a = 0, d = 0;
        for (int i = 0; i < 100000; i++) { f = regen_fresh_skills(1, 17, 0, rnd); a += f.anticipation; d += f.decisions; }
        expect((int)(a / 100000), -31, "young outfield Anticipation, mean (2001: -33.8 at 18 or less; the steps of the spread give -31)");
        expect((int)(d / 100000), -34, "young outfield Decisions, mean (2001: -36.0)");
    }
    /* Long game repair: rank to the same place in the 2001 spread, lowest to highest, in order. */
    expect(regen_positioning_group(20, 20, 20, 20), 0, "group of a keeper");
    expect(regen_positioning_group(1, 1, 15, 1), 1, "group of a defender");
    expect(regen_positioning_group(14, 14, 14, 14), 2, "group of the others");
    expect(positioning_repair_value(1, 0, 1), 3, "defender, the only one: the middle step");
    expect(positioning_repair_value(1, 0, 2000), -52, "defender, lowest of many");
    expect(positioning_repair_value(1, 1999, 2000), 109, "defender, highest of many: 59 + 51 x 0.995");
    expect(positioning_repair_value(0, 999, 2000), 17, "keeper, middle: step 9.995 of the spread");
    expect(positioning_repair_value(2, 0, 0), 0, "no players");
    expect(positioning_repair_value(3, 0, 1), 0, "no such group");
    int last = -1000, order = 1;
    for (int r = 0; r < 5000; r++) {
        int v = positioning_repair_value(1, r, 5000);
        order &= v >= last && v >= -52 && v <= 110;
        last = v;
    }
    int8_t ref[REPAIR_REFERENCE] = {-13, -13, -13, -13, -13, -13, -13, -13, -13, -13, 0};
    expect(positioning_reference(ref), -11, "reference: the mean toward zero (-130 / 11)");
    expect(repair_reference[0] == 0x23 && repair_reference[10] == 0x43, 1, "reference: Crossing to Vision");
    /* Three defenders, two with the same d: the order of d, then of the row. The extremes take the clamp. */
    RepairRow rows[4] = {{40, 100, 7, 0}, {-5, -123, 3, 0}, {40, 0, 2, 0}, {-90, 0, 9, 0}};
    positioning_repair_rows(1, rows, 4);
    expect(rows[0].row == 9 && rows[1].row == 3 && rows[2].row == 2 && rows[3].row == 7, 1, "repair rows: by d, then row");
    expect(rows[0].value, positioning_repair_value(1, 0, 4), "repair rows: lowest, reference 0");
    expect(rows[1].value, -125, "repair rows: reference -123 plus step -4, at the clamp");
    expect(rows[3].value, 125, "repair rows: reference 100 plus the top step, at the clamp");
    positioning_repair_rows(1, rows, 0);
    expect(order, 1, "repair keeps the order and the spread");
    /* The means of the 2001 data are -14.9, -10.0 and -26.3. */
    int m = mean(20, 1);
    expect(m >= -18 && m <= -12, 1, "keeper mean");
    m = mean(1, 20);
    expect(m >= -13 && m <= -7, 1, "defender mean");
    m = mean(1, 1);
    expect(m >= -29 && m <= -23, 1, "other mean");
    expect(regen_strong(7499), 0, "not strong");
    expect(regen_strong(7500), 1, "strong");
    /* Retirements: off, fewer (34, keepers 37), none. An injury (8) and an entry of the database (0x20) stay. */
    expect(regen_keeps_playing(0, 1, 1, 31, 0), 0, "off");
    expect(regen_keeps_playing(1, 1, 1, 33, 0), 1, "fewer, 33");
    expect(regen_keeps_playing(1, 1, 2, 34, 0), 0, "fewer, 34");
    expect(regen_keeps_playing(1, 1, 1, 36, 1), 1, "fewer, keeper of 36");
    expect(regen_keeps_playing(1, 1, 1, 37, 1), 0, "fewer, keeper of 37");
    expect(regen_keeps_playing(1, 1, 0x10, 20, 0), 1, "fewer, no club");
    expect(regen_keeps_playing(2, 1, 1, 45, 0), 1, "none");
    expect(regen_keeps_playing(2, 1, 8, 25, 0), 0, "none, injury");
    expect(regen_keeps_playing(2, 1, 0x20, 36, 0), 0, "none, database");
    expect(regen_keeps_playing(2, 0, 1, 70, 0), 0, "none, no player data");
    /* Made-up players of a new game. */
    expect(regen_new_game_count(0, 200, 100000, 20000, 70000, 15000, 70000, 15000), 200, "count, off");
    expect(regen_new_game_count(1, 200, 100000, 20000, 70000, 15000, 70000, 15000), 260, "count, 1.3");
    expect(regen_new_game_count(2, 200, 100000, 20000, 70000, 15000, 70000, 15000), 300, "count, 1.5");
    expect(regen_new_game_count(3, 200, 100000, 20000, 70000, 15000, 70000, 15000), 380, "count, 1.9");
    expect(regen_new_game_count(3, 200, 22000, 20400, 70000, 15000, 70000, 15000), 275, "count, room");
    expect(regen_new_game_count(3, 200, 100000, 20000, 16000, 15900, 70000, 15000), 200, "count, no room");
    expect(regen_new_game_count(3, 1000, 100000, 60000, 60000 + 16384, 60000, 60000 + 16384, 60000), 1900,
           "count, every player loaded");
    expect(regen_any_age_stays(1, 1, 45), 0, "any age, player of 45");
    expect(regen_any_age_stays(1, 1, 46), 1, "any age, player of 46");
    expect(regen_any_age_stays(1, 1, 61), 0, "any age, player of 61");
    expect(regen_any_age_stays(0, 0x20, 75), 0, "any age, staff of 75");
    expect(regen_any_age_stays(0, 0x20, 90), 1, "any age, staff of 90");
    if (!fails) printf("ok\n");
    return fails != 0;
}

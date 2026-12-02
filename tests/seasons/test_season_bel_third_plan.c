/* The Belgian third tier by season (season_bel_third_plan.c): the facts of the season pages named in that file. */
#include "season_bel_third_plan.h"

#include <stdio.h>

static int fails;

static void want(const char *what, int season, int got, int expected)
{
    if (got == expected) return;
    printf("FAIL %s, season %d: got %d, want %d\n", what, season, got, expected);
    fails++;
}

int main(void)
{
    /* season, divisions, clubs A, clubs B, up A, mini league clubs, place in the round, its kind, down A, ACFF down */
    static const int rows[][10] = {
        {2015, 2, 18, 19, 0, 0, 0, 0, 12, 0}, {2016, 1, 16, 0, 0, 4, 13, 1, 3, 0}, {2017, 1, 16, 0, 0, 4, 14, 1, 2, 0},
        {2018, 1, 16, 0, 0, 4, 13, 1, 3, 0},  {2019, 1, 16, 0, 2, 0, 0, 0, 1, 0},  {2020, 1, 15, 0, 0, 0, 0, 0, 0, 0},
        {2021, 1, 15, 0, 0, 4, 14, 1, 1, 0},  {2022, 1, 20, 0, 3, 0, 17, 2, 3, 0}, {2023, 1, 18, 0, 2, 0, 0, 0, 0, 0},
        {2024, 2, 16, 12, 1, 0, 0, 0, 3, 2},  {2025, 2, 16, 12, 1, 0, 0, 0, 2, 3}, {2026, 2, 16, 12, 1, 0, 0, 0, 2, 2},
        {2030, 2, 16, 12, 1, 0, 0, 0, 2, 2},
    };
    SeasonBelThird f;
    for (int y = 2001; y < 2015; y++) want("the class's groups", y, season_bel_third_form(y, &f), SEASON_BEL3_CLASS);
    for (unsigned i = 0; i < sizeof rows / sizeof rows[0]; i++) {
        const int *r = rows[i];
        want("own", r[0], season_bel_third_form(r[0], &f), SEASON_BEL3_OWN);
        want("divisions", r[0], f.groups, r[1]);
        want("clubs A", r[0], f.size[0], r[2]);
        want("clubs B", r[0], f.size[1], r[3]);
        want("up", r[0], f.up[0], r[4]);
        want("mini league", r[0], f.mini, r[5]);
        want("round place", r[0], f.round_place, r[6]);
        want("round", r[0], f.round, r[7]);
        want("down", r[0], f.down[0], r[8]);
        want("ACFF down", r[0], f.acff_down, r[9]);
        want("the table's places fit", r[0], f.size[0] >= f.up[0] + f.mini + f.down[0] + (f.round ? 1 : 0), 1);
        if (f.round) want("the round is just above the relegation places", r[0], f.round_place, f.size[0] - f.down[0]);
        /* A season that packs its rounds into weeks has a week for each round. */
        for (int g = 0; g < f.groups; g++) {
            int rounds = season_bel_third_rounds(f.size[g], g ? 2 : f.meetings);
            if (!f.weeks[g]) continue;
            for (int k = 1; k < rounds; k++)
                want("a later week", r[0], season_bel_third_week(k, rounds, f.weeks[g]) >
                                               season_bel_third_week(k - 1, rounds, f.weeks[g]), 1);
            want("the last week", r[0], season_bel_third_week(rounds - 1, rounds, f.weeks[g]), f.weeks[g]);
        }
    }
    /* The matchdays of the season pages. */
    want("rounds of 16", 2016, season_bel_third_rounds(16, 2), 30);
    want("rounds of 15", 2021, season_bel_third_rounds(15, 2), 30);
    want("rounds of 20", 2022, season_bel_third_rounds(20, 2), 38);
    want("rounds of 18", 2023, season_bel_third_rounds(18, 2), 34);
    want("rounds of 12", 2024, season_bel_third_rounds(12, 2), 22);
    want("rounds of 19", 2015, season_bel_third_rounds(19, 2), 38);
    want("rounds of 15, one meeting", 2020, season_bel_third_rounds(15, 1), 15);
    for (int y = 2001; y < 2030; y++) want("2008/09", y, season_bel_third_x24(y), y == 2008);
    /* Points after the mini league; equal points go to the club whose start points were not rounded up. */
    int pts[4] = {34, 34, 41, 36}, half[4] = {1, 0, 0, 0}, none[4] = {0}, skip[4] = {0, 0, 1, 0};
    want("the best", 2018, season_bel_third_best(pts, half, none, 4), 2);
    want("the best that may go up", 2018, season_bel_third_best(pts, half, skip, 4), 3);
    int level[2] = {34, 34}, h2[2] = {1, 0}, n2[2] = {0};
    want("level, rounded below", 2018, season_bel_third_best(level, h2, n2, 2), 1);
    /* 2023/24: the lowest VV club from place 16, the lowest ACFF club only from the 18th. */
    want("VV 16th", 2023, season_bel_third_wing_down(0, 16, 18), 1);
    want("VV 15th", 2023, season_bel_third_wing_down(0, 15, 18), 0);
    want("ACFF 17th", 2023, season_bel_third_wing_down(1, 17, 18), 0);
    want("ACFF 18th", 2023, season_bel_third_wing_down(1, 18, 18), 1);
    want("wing of RWDM", 2026, season_bel_third_wing("RWDM Brussels"), 1);
    want("wing of Tienen", 2026, season_bel_third_wing("KVK Tienen"), 0);
    want("wing of Dessel", 2026, season_bel_third_wing("KFC Dessel Sport"), -1);
    want("Virton", 2026, season_bel_third_wing_of(49.57), 1);
    want("Dessel", 2026, season_bel_third_wing_of(51.24), 0);
    if (!fails) printf("season_bel_third_plan: ok\n");
    return fails != 0;
}

/* The plans of the Finnish leagues (0.7.4 slice 16, season_fin_first_plan.c). The texts are those of the rules rows. */
#include <stdio.h>
#include <string.h>

#include "season_fin_first_plan.h"

static int fails;

static void check(int got, int want, const char *what)
{
    if (got == want) return;
    fprintf(stderr, "FAIL %s: got %d, want %d\n", what, got, want);
    fails++;
}

static void plan(const char *row, int clubs, int up, int down, const char *po, const char *split, int meetings, int upper,
                 int ladder, int down_po, int is_split, int stages, int rounds)
{
    FinFirstPlan p;
    memset(&p, 0, sizeof p);
    check(season_fin_first_plan(clubs, up, down, po, split, &p), 1, row);
    check(p.meetings, meetings, "meetings");
    check(p.upper, upper, "the tie above");
    check(p.ladder, ladder, "ladder");
    check(p.down_po, down_po, "relegation ties");
    check(p.split, is_split, "split");
    check(season_fin_first_stages(&p), stages, "stages");
    check(season_fin_first_rounds(&p, clubs), rounds, "rounds");
}

static void europe(int cup_row, int first, int wait)
{
    SeasonEuropeForm f;
    int out[SEASON_EUROPE_PO_MAX_BRACKETS][SEASON_EUROPE_PO_MAX_CLUBS];
    season_fin_europe_build(cup_row, &f);
    check(season_europe_po_valid(&f), 1, "a valid form");
    check(season_europe_po_clubs(&f), 5, "clubs");
    check(f.b[1].from[1].n, wait, "the club that waits");
    check(season_europe_po_pick(&f, season_europe_po_first_row(&f, -1, cup_row, 12), cup_row, 12, out), 1, "pick");
    check(out[0][0], first - 1, "the first entrant");
}

int main(void)
{
    FinFirstPlan p;
    const char *split = "after 22 matches: promotion round (top 6) and relegation round (bottom 6), 5 more matches each, 27 "
                        "in all; points carried";
    check(season_fin_first_plan(18, -1, -1, "zone relegation groups: 5th and 6th v Kakkonen clubs, two legs",
                                "two zones (South, North) of 9, 16 matches; then promotion/relegation group or zone "
                                "relegation group", &p), 0, "row 8");
    plan("row 18", 14, 1, 2, "2nd v Veikkausliiga 13th, two legs; 11th-12th v Kakkonen clubs", "none", 2, 1, 0, 2, 0, 3, 26);
    plan("row 48", 14, 2, 2, "none", "none", 2, 0, 0, 0, 0, 0, 26);
    plan("row 98", 13, 1, 4, "none", "none", 2, 0, 0, 0, 0, 0, 26);
    plan("row 178", 10, 1, 1, "2nd v Veikkausliiga 11th, two legs", "none", 3, 1, 0, 0, 0, 1, 27);
    plan("row 188", 12, 1, 3, "2nd v Veikkausliiga 11th, two legs (no internal play-off)",
         "none: the planned promotion and relegation series were not played; the season ended after 22 matches", 2, 1, 0, 0,
         0, 1, 22);
    plan("row 198", 12, 1, 3, "2nd v Veikkausliiga 11th, two legs", split, 2, 1, 0, 0, 1, 3, 22);
    plan("row 218", 12, 1, 3, "2nd-4th play-off, winner v Veikkausliiga 11th", split, 2, 1, 1, 0, 1, 5, 22);
    plan("row 228", 10, 1, 1, "2nd v Veikkausliiga 11th, two legs; 9th v Ykk\xc3\xb6nen 2nd, two legs", "none", 3, 1, 0, 1, 0,
         2, 27);

    check(season_fin_europe_season(2018), 1, "2019");
    check(season_fin_europe_season(2019), 0, "2020");
    check(season_fin_europe_season(2020), 0, "2021");
    check(season_fin_europe_season(2021), 1, "2022");
    check(season_fin_europe_season(2023), 1, "2024");
    check(season_fin_europe_season(2024), 0, "2025");
    europe(-1, 4, 3);
    europe(3, 5, 3);        /* 2019: the cup winner 4th */
    europe(1, 5, 4);        /* 2022: 2nd */
    europe(7, 4, 3);        /* 2023: 8th */
    europe(0, 5, 4);        /* 2024: 1st */
    if (!fails) printf("ok\n");
    return fails != 0;
}

/* The Argentine play-offs of 0.7.4 slice 20 (season_arg_po_plan.c) against the real seasons of
 * docs/research/2026-12-02-argentina-play-offs.md. */
#include "season_arg_po.h"
#include "season_sizes_arg.h"

#include <stdio.h>
#include <string.h>

static int fails;

#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); \
                                       printf("\n"); } } while (0)

static void halves(void)
{
    SeasonArgHalves h;
    int red;
    CHECK(!season_arg_halves_of(2001, &red) && !season_arg_halves_of(2007, &red), "only rows 2002 to 2006");
    /* 2003/04: Instituto (Apertura, 2nd), Almagro (Clausura, 4th); Huracán de Tres Arroyos (1st) in the second final;
     * Argentinos Juniors (3rd) v Godoy Cruz (5th). */
    CHECK(season_arg_halves_of(2003, &red) && red == 2 && season_arg_halves_pick(20, 1, 3, red, &h) && !h.twice &&
          h.final[0] == 1 && h.final[1] == 3 && h.second == 0 && h.red[0] == 2 && h.red[1] == 4 && h.promo < 0, "2003/04");
    /* 2004/05: Gimnasia de Jujuy (1st) and Tiro Federal (2nd); Huracán (3rd); the Reducido of the 4th to the 7th. */
    CHECK(season_arg_halves_of(2004, &red) && red == 4 && season_arg_halves_pick(20, 0, 1, red, &h) && h.second == 2 &&
          h.red[0] == 3 && h.red[3] == 6, "2004/05");
    /* 2005/06: Godoy Cruz (1st) and Nueva Chicago (8th); Belgrano (2nd); the Reducido of the 3rd to the 6th. */
    CHECK(season_arg_halves_pick(20, 0, 7, 4, &h) && h.final[0] == 0 && h.final[1] == 7 && h.second == 1 &&
          h.red[0] == 2 && h.red[3] == 5, "2005/06");
    /* 2006/07: Olimpo won both; the 2nd v the 3rd; the Reducido of the 4th to the 7th. */
    CHECK(season_arg_halves_pick(20, 0, 0, 4, &h) && h.twice && h.second == 1 && h.second_b == 2 && h.red[0] == 3 &&
          h.red[3] == 6, "2006/07");
    /* 2002/03: Atlético de Rafaela won both; the 2nd v the 3rd; the 4th straight to the promoción. */
    CHECK(season_arg_halves_of(2002, &red) && !red && season_arg_halves_pick(20, 0, 0, red, &h) && h.second == 1 &&
          h.second_b == 2 && h.promo == 3, "2002/03");
    CHECK(!season_arg_halves_pick(7, 0, 1, 4, &h), "too few clubs");
    for (int r = 0; r <= 4; r += 2) CHECK(season_arg_halves_stages(r) != 6, "stages of a Reducido of %d", r);
}

/* The relegation by the averages: es.wikipedia Campeonato de Primera B Nacional. */
static void averages(void)
{
    static const int none[6] = {0};
    int out[4];
    CHECK(!season_arg_second_avg_of(2001) && season_arg_second_avg_of(2002) == 2 && season_arg_second_avg_of(2003) == 2 &&
          season_arg_second_avg_of(2004) == 1 && season_arg_second_avg_of(2011) == 1 && !season_arg_second_avg_of(2012),
          "the rows of the averages");
    /* 2003/04: Gimnasia (CdU) 1.184 and CAI 1.210 (Interior), Los Andes 1.228 and Union 1.236 (direct): Gimnasia and Los
     * Andes go down. */
    const int direct[4] = {0, 0, 1, 1};
    CHECK(season_arg_second_avg_pick(2, direct, none, 4, 2, out) == 2 && out[0] == 0 && out[1] == 2, "2003/04");
    CHECK(season_arg_second_avg_pick(1, direct, none, 4, 2, out) == 2 && out[0] == 0 && out[1] == 1, "the worst two");
    const int one[4] = {1, 1, 1, 1}, skip[4] = {1, 0, 0, 0};
    CHECK(season_arg_second_avg_pick(2, one, none, 4, 2, out) == 2 && out[1] == 1, "one affiliation only");
    CHECK(season_arg_second_avg_pick(1, direct, skip, 4, 2, out) == 2 && out[0] == 1 && out[1] == 2, "a club that goes up");
    CHECK(season_arg_direct("Argentine Metropolitan Zone", "Los Andes") && !season_arg_direct("Argentine Interior Zone", "CAI") &&
          season_arg_direct("Argentine Interior Zone", "Uni\363n de Santa F\351") && !season_arg_direct("", "Boca Unidos"),
          "the affiliation");
}

static void liguilla(void)
{
    int f[SEASON_ARG_LIG_FIRST][2], s[4][2];
    season_arg_liguilla_first(f);
    /* 2015: Racing (4th) v Estudiantes (7th), Independiente (5th) v Belgrano (6th); Banfield (8th) v Argentinos Juniors
     * (20th) to Unión (14th) v Aldosivi (15th), with the 9th left out. */
    CHECK(f[0][0] == 0 && f[0][1] == 3 && f[1][0] == 1 && f[1][1] == 2, "Pre-Libertadores");
    CHECK(f[2][0] == 4 && f[2][1] == 15 && f[7][0] == 9 && f[7][1] == 10, "Pre-Sudamericana");
    /* The second round of 2015: Belgrano (list 2), Estudiantes (3), Banfield (4), Gimnasia (7), Lanús (8), Aldosivi (10),
     * Olimpo (13), Colón (14): Belgrano v Colón, Estudiantes v Olimpo, Banfield v Aldosivi, Gimnasia v Lanús. */
    const int in[8] = {14, 3, 2, 7, 10, 8, 4, 13};
    season_arg_liguilla_second(in, s);
    CHECK(s[0][0] == 2 && s[0][1] == 14 && s[1][0] == 3 && s[1][1] == 13 && s[2][0] == 4 && s[2][1] == 10 &&
          s[3][0] == 7 && s[3][1] == 8, "the second round");
}

static int round_[SEASON_ARG_ZONE_ROUNDS][SEASON_ARG_ZONE_TIES][2];

/* Two zones of z clubs with derbies: each club once a round at most, each zone pair twice, each derby pair twice with
 * the venues reversed, every other inter-zone pair never. */
static void derbies(int z, int kind, int want_rounds)
{
    static int home[40][40];
    memset(home, 0, sizeof home);
    int rounds = season_arg_second_zone_plan(z, z, kind, round_), per = z;
    CHECK(rounds == want_rounds, "zones of %d: %d rounds", z, rounds);
    for (int r = 0; r < rounds; r++) {
        int seen[40] = {0};
        for (int k = 0; k < per; k++) {
            int h = round_[r][k][0], w = round_[r][k][1];
            if (h < 0) continue;
            CHECK(h != w && !seen[h]++ && !seen[w]++, "zones of %d: round %d: a club plays twice", z, r + 1);
            home[h][w]++;
        }
    }
    for (int i = 0; i < 2 * z; i++)
        for (int j = 0; j < 2 * z; j++) {
            int same = (i < z) == (j < z), pair = i % z == j % z && !same;
            CHECK(home[i][j] == (i != j && same) || (pair && kind && home[i][j] == 1), "zones of %d: %d v %d: %d", z, i, j,
                  home[i][j]);
        }
    if (kind == 2)
        for (int k = 0; k < z; k++)
            CHECK((round_[6][k][0] < z) != (round_[6][k][1] < z) && (round_[24][k][0] < z) != (round_[24][k][1] < z),
                  "the derbies are the 7th and the 25th matchday");
}

static void text(const char *file, int row, const char *want)
{
    char b[200];
    CHECK(!strcmp(season_arg_form_text(file, row, b, sizeof b), want), "%s %d: %s", file, row, b);
}

int main(void)
{
    halves();
    liguilla();
    derbies(19, 1, 38);             /* 2024 */
    derbies(18, 2, 36);             /* 2026 */
    derbies(18, 0, 34);             /* 2025 */
    CHECK(season_arg_second_derbies(2023, 19, 19) == 1 && season_arg_second_derbies(2025, 18, 18) == 2 &&
          season_arg_second_derbies(2027, 18, 18) == 2 && !season_arg_second_derbies(2024, 18, 18) &&
          !season_arg_second_derbies(2022, 19, 18), "the seasons with derbies");
    int avg, tab;
    season_arg_tiebreak_of(2022, &avg, &tab);
    CHECK(!avg && tab && season_arg_tiebreak_slots(2022) == 3 && season_arg_tiebreak_slots(2010) == 3 &&
          !season_arg_tiebreak_slots(2011) && !season_arg_tiebreak_slots(2023), "the tie-break rows");
    CHECK(season_arg_tiebreak_next(1, 1, 0) == 0 && season_arg_tiebreak_next(1, 1, 1) == -1, "two level clubs: one match");
    CHECK(season_arg_tiebreak_next(2, 1, 0) == 0 && season_arg_tiebreak_next(2, 1, 1) == 1 &&
          season_arg_tiebreak_next(2, 1, 2) == -1, "three level clubs, one goes down: two matches");
    CHECK(season_arg_tiebreak_next(1, 2, 2) == 0 && season_arg_tiebreak_next(1, 2, 3) == -1, "three, two go down");
    text("arg_prm", 2012, "APvCL.1en");
    text("arg_prm", 2015, "1Av1B.1en,2Av2B.1en");
    text("arg_second", 2005, "APvCL.2e,LvBEST.2e,next4.2b,17vR.2b,18vL.2b,downavg");
    text("arg_second", 2003, "APvCL.2e,LvBEST.2e,next2.2b,17vR.2b,18vL.2b,downavg.affil");
    text("arg_second", 2011, "17v4.2b,18v3.2b,downavg");
    averages();
    text("arg_second", 2023, "1Av1B.1en,down.1en,2-8AB,14.1b,loser,8.2b,4.2b,2.1en,derbies.rest");
    text("arg_second", 2026, "1Av1B.1en,2-8AB,14.1b,loser,8.2b,4.2b,2.2p,derbies.7+25");
    text("arg_second", 2016, "");
    /* The zone lists: each row's sizes. */
    static const struct { int row, a, b; } z[] = {{2019, 16, 16}, {2020, 17, 18}, {2022, 19, 18}, {2023, 19, 19},
                                                  {2024, 18, 18}, {2025, 18, 18}};
    for (unsigned i = 0; i < sizeof z / sizeof z[0]; i++) {
        int n[2] = {0, 0};
        for (int k = 0; k < season_arg_second_zone_count; k++)
            if (season_arg_second_zone_table[k].season == z[i].row) n[season_arg_second_zone_table[k].zone == 'B']++;
        CHECK(n[0] == z[i].a && n[1] == z[i].b, "row %d: zones of %d and %d", z[i].row, n[0], n[1]);
    }
    if (fails) return 1;
    printf("arg play-offs: PASS\n");
    return 0;
}

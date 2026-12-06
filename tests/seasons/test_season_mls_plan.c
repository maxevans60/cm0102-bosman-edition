/* Unit test of the MLS plan (0.7.2 gap row 7, season_mls_plan.c): the season table, the conferences by name, and
 * the regular season of every real season and of other club counts. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "season_mls_plan.h"

static int fails;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); \
                                       printf("\n"); } } while (0)

/* The real conference sizes (East, West) of each season, from the research table. */
static const int REAL[][3] = {
    {2002, 5, 5},   {2003, 5, 5},   {2004, 5, 5},   {2005, 6, 6},   {2006, 6, 6},   {2007, 7, 6},   {2008, 7, 7},
    {2009, 7, 8},   {2010, 8, 8},   {2011, 9, 9},   {2012, 10, 9},  {2013, 10, 9},  {2014, 10, 9},  {2015, 10, 10},
    {2016, 10, 10}, {2017, 11, 11}, {2018, 11, 12}, {2019, 12, 12}, {2020, 14, 12}, {2021, 14, 13}, {2022, 14, 14},
    {2023, 15, 14}, {2024, 15, 14}, {2025, 15, 15}, {2026, 15, 15}, {2027, 15, 15},
};

static void test_table(void)
{
    CHECK(!season_mls_schedule(2001), "2001 is the original's form");
    CHECK(!season_mls_playoff(2001), "2001 is the original's play-off");
    const MlsSchedule *s = season_mls_schedule(2002);
    CHECK(s && s->own == 4 && s->other == 2 && s->games == 28 && s->unit == 2, "2002: 4 own, 2 other, 28 games, unit 2");
    s = season_mls_schedule(2011);
    CHECK(s && s->own == 2 && s->other == 2 && s->games == 34, "2011: every club twice, 34 games");
    s = season_mls_schedule(2023);
    CHECK(s && s->own == 2 && s->other == 0 && s->own_to == 28 && s->games == 34, "2023: 28 own, 34 games");
    CHECK(season_mls_schedule(2030) == season_mls_schedule(MLS_LAST_KNOWN), "later seasons keep the last known form");
    const MlsPlayoff *p = season_mls_playoff(2003);
    CHECK(p && p->east == 4 && p->west == 4 && p->legs[2] == 2 && p->legs[3] == 1 && p->final_neutral,
          "2003: 4 a conference, two-leg semi-finals, one-match conference final, neutral final");
    p = season_mls_playoff(2023);
    CHECK(p && p->east == 9 && p->west == 9 && p->legs[0] == 1 && p->legs[1] == MLS_SERIES && !p->final_neutral,
          "2023: 9 a conference, wild card match, round one a best-of-three series, final at the better club");
    /* 0.7.4 slice 19 (P72): the series. 2023, 15 and 14 clubs: rounds to 8 (wild card), 4 (series), 2, 1, so 2 tables,
     * 1 + 3 + 1 + 1 rounds and the final. */
    CHECK(season_mls_round_legs(p, 4) == MLS_SERIES && season_mls_round_legs(p, 8) == 1, "2023: round one a series");
    CHECK(season_mls_stage_count(p, 15, 14) == 2 + 6 + 1, "2023: 9 stages at most");
    CHECK(season_mls_series_winner(2, 0) == 0 && season_mls_series_winner(1, 2) == 1 &&
              season_mls_series_winner(1, 1) == -1 && season_mls_series_winner(1, 0) == -1,
          "a series goes to the first to win two");
    p = season_mls_playoff(2002);
    /* 0.7.4 slice 19b: one bracket of 8, points series of three games and a fourth for 4 points to 4. */
    CHECK(p && p->single && p->points && season_mls_round_legs(p, 4) == MLS_SERIES &&
              season_mls_round_legs(p, 2) == MLS_SERIES, "2002: one bracket, first round and semi-finals series");
    CHECK(season_mls_stage_count(p, 5, 5) == 2 + 4 + 4 + 1, "2002: 11 stages at most");
    {
        int b[2], t[4], pairs[16];
        CHECK(season_mls_playoff_rounds(p, 5, 5, b, t) == 2 && b[0] == 8 && b[1] == 0 && t[0] == 4 && t[1] == 2,
              "2002: 8 clubs to 4 to the 2 of the final");
        /* Los Angeles 1 v Kansas City 8, New England 2 v Chicago 7, San Jose 3 v Columbus 6, Dallas 4 v Colorado 5. */
        CHECK(season_mls_round_pairs(8, 4, pairs) == 4 && pairs[0] == 0 && pairs[1] == 7 && pairs[6] == 3 && pairs[7] == 4,
              "2002: 1 v 8, ..., 4 v 5");
        CHECK(!season_mls_reseeds(p, 4) && !season_mls_reseeds(p, 2), "2002: no re-seeding");
        /* Real series: LA 6-3 (win, loss, win), NE 5-2 Columbus (draw, win, draw), Columbus 6-0, Dallas 4-4 Colorado. */
        int la[4] = {MLS_GAME_A, MLS_GAME_B, MLS_GAME_A, 0}, ne[4] = {MLS_GAME_DRAW, MLS_GAME_A, MLS_GAME_DRAW, 0};
        int cc[4] = {MLS_GAME_B, MLS_GAME_B, 0, 0}, dc[4] = {MLS_GAME_A, MLS_GAME_B, 0, 0};
        CHECK(season_mls_points_winner(la, 2) == -1 && season_mls_points_winner(la, 3) == 0, "LA win in three games");
        CHECK(season_mls_points_winner(ne, 2) == -1 && season_mls_points_winner(ne, 3) == 0, "5 points with two draws");
        CHECK(!season_mls_points_decides(ne, 2), "4 points to 1: a level third game is a draw");
        CHECK(season_mls_points_winner(cc, 2) == 1, "two wins end a series");
        CHECK(season_mls_points_decides(dc, 2), "3 points each: a level third game goes to sudden death");
        dc[2] = MLS_GAME_B;
        CHECK(season_mls_points_winner(dc, 3) == 1, "Colorado go on");
        int back[4] = {MLS_GAME_DRAW, MLS_GAME_A, MLS_GAME_B, MLS_GAME_B};
        CHECK(season_mls_points_winner(back, 3) == -1 && season_mls_points_decides(back, 3) &&
                  season_mls_points_winner(back, 4) == 1, "4 points to 4: a fourth game");
        char form[64];
        season_mls_form(p, form, sizeof form);
        CHECK(!strcmp(form, "1+1+6.0330.fixed.top.pts.n"), "2002: the form");
        /* A save of 0.7.3: two brackets of two legs. */
        CHECK(season_mls_playoff_saved(2002, 5)->legs[3] == 2 && !season_mls_playoff_saved(2002, 5)->single &&
                  season_mls_playoff_saved(2002, 11) == p && season_mls_playoff_saved(2002, 7) == p, "2002: an old save");
    }
    CHECK(season_mls_reseeds(season_mls_playoff(2018), 2) && !season_mls_reseeds(season_mls_playoff(2019), 4) &&
              season_mls_reseeds(season_mls_playoff(2020), 8) && !season_mls_reseeds(season_mls_playoff(2020), 4) &&
              !season_mls_reseeds(season_mls_playoff(2023), 4) && !season_mls_reseeds(season_mls_playoff(2025), 2),
          "re-seeding to 2018, and after the play-in round of 2020");
    CHECK(season_mls_playoff(2027)->east == 8 && season_mls_round_legs(season_mls_playoff(2027), 4) == 1 &&
              !season_mls_playoff(2027)->divisions, "2027: 8 a conference, single matches");
    CHECK(season_mls_schedule(2027)->games == 14 && season_mls_schedule(2027)->other == 0 &&
              season_mls_schedule(2028)->games == 34, "2027: 14 matches inside the conference, 34 again in 2027-28");
    p = season_mls_playoff(2019);
    CHECK(p && p->east == 7 && p->legs[1] == 1, "2019: 7 a conference, one-match rounds");
    p = season_mls_playoff(2020);
    CHECK(p && p->east == 10 && p->west == 8, "2020: 10 East and 8 West");
    p = season_mls_playoff(2008);
    CHECK(p && p->east == 2 && p->west == 2 && p->wild == 4, "2008: 2 a conference and 4 wild cards");
}

static void test_names(void)
{
    CHECK(season_mls_conference("MetroStars", 2002) == MLS_EAST, "MetroStars East");
    CHECK(season_mls_conference("Kansas City Wizards", 2004) == MLS_WEST, "Kansas City West in 2004");
    CHECK(season_mls_conference("Kansas City Wizards", 2005) == MLS_EAST, "Kansas City East in 2005");
    CHECK(season_mls_conference("Sporting Kansas City", 2015) == MLS_WEST, "Sporting Kansas City West in 2015");
    CHECK(season_mls_conference("Houston Dynamo", 2011) == MLS_EAST, "Houston East in 2011");
    CHECK(season_mls_conference("Houston Dynamo", 2016) == MLS_WEST, "Houston West in 2016");
    CHECK(season_mls_conference("Nashville SC", 2022) == MLS_WEST, "Nashville West in 2022");
    CHECK(season_mls_conference("Nashville SC", 2023) == MLS_EAST, "Nashville East in 2023");
    CHECK(season_mls_conference("New York City FC", 2016) == MLS_EAST, "NYCFC East");
    CHECK(season_mls_conference("New York Red Bulls", 2016) == MLS_EAST, "Red Bulls East");
    CHECK(season_mls_conference("LA Galaxy", 2016) == MLS_WEST, "LA Galaxy West");
    CHECK(season_mls_conference("Los Angeles Galaxy", 2016) == MLS_WEST, "Los Angeles Galaxy West");
    CHECK(season_mls_conference("Los Angeles FC", 2018) == MLS_WEST, "LAFC West");
    CHECK(season_mls_conference("D.C. United", 2002) == MLS_EAST, "D.C. United East");
    CHECK(season_mls_conference("Dallas Burn", 2002) == MLS_WEST, "Dallas West");
    CHECK(season_mls_conference("Toronto FC", 2007) == MLS_EAST, "Toronto East");
    CHECK(season_mls_conference("CF Montreal", 2021) == MLS_EAST, "Montreal East");
    CHECK(season_mls_conference("Unknown Town", 2010) == -1, "an unknown club");
}

/* Checks one plan: every club plays `games` (or one fewer when n * games is odd), no club twice in a round, the
 * base meetings kept, the home games balanced. */
static void check_plan(const MlsSchedule *s, int n, const int *conf, int season, int exact)
{
    static MlsPlan p;
    char why[200] = "";
    int r = season_mls_plan(s, n, conf, season, &p, why, sizeof why);
    CHECK(r > 0, "%d: %d clubs: no plan (%s)", season, n, why);
    if (r <= 0) return;
    CHECK(r <= s->games + 8, "%d: %d clubs: %d rounds for %d games", season, n, r, s->games);
    int played[MLS_MAX_CLUBS] = {0}, homes[MLS_MAX_CLUBS] = {0};
    static int busy[MLS_MAX_ROUNDS][MLS_MAX_CLUBS];
    memset(busy, 0, sizeof busy);
    int meet[MLS_MAX_CLUBS][MLS_MAX_CLUBS];
    memset(meet, 0, sizeof meet);
    for (int k = 0; k < p.matches; k++) {
        const MlsMatch *m = &p.m[k];
        if (m->round < 0 || m->round >= r || m->home == m->away) {
            CHECK(0, "%d: match %d has round %d of %d, clubs %d and %d", season, k, m->round, r, m->home, m->away);
            continue;
        }
        CHECK(!busy[m->round][m->home] && !busy[m->round][m->away], "%d: a club plays twice in round %d", season,
              m->round);
        busy[m->round][m->home] = busy[m->round][m->away] = 1;
        played[m->home]++;
        played[m->away]++;
        homes[m->home]++;
        meet[m->home][m->away]++;
        meet[m->away][m->home]++;
    }
    int low = s->games, high = s->games;
    if (!exact) low = s->games - 1;
    /* 2027: a conference of 16 plays its round robin of 15. */
    int in[MLS_MAX_GROUPS] = {0};
    for (int i = 0; i < n; i++) in[p.conf[i]]++;
    for (int c = 0; c < p.groups && p.own == 1 && p.other == 0 && !exact; c++)
        if (in[c] - 1 > high) high = in[c] - 1;
    if (exact) CHECK(p.own == s->own && p.other == s->other, "%d: the real season keeps its base meetings", season);
    int most = season_mls_row_games(s, n, conf);        /* the length of the rows' lists */
    CHECK(most >= s->games && (!exact || most == s->games), "%d: %d clubs: lists of %d", season, n, most);
    for (int i = 0; i < n; i++) CHECK(played[i] <= most, "%d: %d clubs: %d games, a list of %d", season, n, played[i], most);
    for (int i = 0; i < n; i++) {
        CHECK(played[i] >= low && played[i] <= high, "%d: %d clubs: club %d plays %d of %d", season, n, i, played[i],
              s->games);
        CHECK(abs(2 * homes[i] - played[i]) <= 2, "%d: club %d has %d home games of %d", season, i, homes[i],
              played[i]);
        for (int j = 0; j < n; j++) {
            if (j == i) continue;
            int base = p.conf[i] == p.conf[j] ? p.own : p.other;
            CHECK(meet[i][j] >= base, "%d: clubs %d and %d meet %d times, base %d", season, i, j, meet[i][j], base);
            CHECK(meet[i][j] == p.meet[i][j], "%d: the meeting table and the matches differ", season);
        }
    }
}

static void test_real_seasons(void)
{
    for (size_t k = 0; k < sizeof REAL / sizeof REAL[0]; k++) {
        int season = REAL[k][0], east = REAL[k][1], n = east + REAL[k][2], conf[MLS_MAX_CLUBS];
        for (int i = 0; i < n; i++) conf[i] = i < east ? MLS_EAST : MLS_WEST;
        check_plan(season_mls_schedule(season), n, conf, season, 1);
    }
}

/* Club counts that are not real (a game whose database lacks a club): 10 to 30, splits near half, and clubs of
 * no known conference. */
static void test_other_counts(void)
{
    for (int season = MLS_FIRST_SEASON; season <= MLS_LAST_KNOWN + 1; season++)
        for (int n = 10; n <= 30; n++)
            for (int d = -1; d <= 1; d++) {
                int east = n / 2 + d, conf[MLS_MAX_CLUBS];
                for (int i = 0; i < n; i++) conf[i] = i < east ? MLS_EAST : MLS_WEST;
                if (d == 1) conf[n - 1] = -1;
                check_plan(season_mls_schedule(season), n, conf, season, 0);
            }
}

static void test_row_games(void)
{
    int conf[MLS_MAX_CLUBS];
    for (int i = 0; i < 32; i++) conf[i] = i < 17 ? MLS_EAST : MLS_WEST;
    conf[16] = -1;                          /* not known: to the smaller conference, 16 and 16 */
    CHECK(season_mls_row_games(season_mls_schedule(2027), 32, conf) == 15, "2027: 16 and 16 clubs, lists of 15");
    conf[16] = MLS_EAST;
    CHECK(season_mls_row_games(season_mls_schedule(2027), 32, conf) == 16, "2027: 17 clubs in the East, lists of 16");
    check_plan(season_mls_schedule(2027), 32, conf, 2027, 0);
    CHECK(season_mls_row_games(season_mls_schedule(2026), 32, conf) == 34, "2026: lists of 34");
}

static void test_playoff_shape(void)
{
    int b[2], t[4], pairs[32];
    int r = season_mls_playoff_rounds(season_mls_playoff(2023), 15, 14, b, t);
    CHECK(r == 4 && b[0] == 9 && b[1] == 9 && t[0] == 8 && t[3] == 1, "2023: brackets of 9, rounds to 8, 4, 2, 1");
    r = season_mls_playoff_rounds(season_mls_playoff(2003), 5, 5, b, t);
    CHECK(r == 2 && b[0] == 4 && t[0] == 2 && t[1] == 1, "2003: brackets of 4, rounds to 2 and 1");
    r = season_mls_playoff_rounds(season_mls_playoff(2020), 14, 12, b, t);
    CHECK(r == 4 && b[0] == 10 && b[1] == 8, "2020: 10 East and 8 West, four rounds");
    r = season_mls_playoff_rounds(season_mls_playoff(2008), 7, 7, b, t);
    CHECK(r == 2 && b[0] == 4 && b[1] == 4, "2008: 2 a conference and 4 wild clubs make brackets of 4");
    r = season_mls_playoff_rounds(season_mls_playoff(2019), 12, 12, b, t);
    CHECK(r == 3 && b[0] == 7 && t[0] == 4, "2019: brackets of 7, rounds to 4, 2, 1");
    r = season_mls_playoff_rounds(season_mls_playoff(2023), 3, 3, b, t);
    CHECK(r == 2 && b[0] == 3 && t[0] == 2, "a small league: brackets of 3, rounds to 2 and 1");
    int m = season_mls_round_pairs(9, 8, pairs);
    CHECK(m == 1 && pairs[0] == 7 && pairs[1] == 8, "9 to 8: the 8th against the 9th");
    m = season_mls_round_pairs(8, 4, pairs);
    CHECK(m == 4 && pairs[0] == 0 && pairs[1] == 7 && pairs[6] == 3 && pairs[7] == 4, "8 to 4: 1 v 8 .. 4 v 5");
    m = season_mls_round_pairs(7, 4, pairs);
    CHECK(m == 3 && pairs[0] == 1 && pairs[1] == 6 && pairs[4] == 3 && pairs[5] == 4, "7 to 4: the first has a bye");
    m = season_mls_round_pairs(4, 8, pairs);
    CHECK(m == 0, "4 to 8: no match");
}

/* 2027-28 (mlssoccer.com, 3 December 2026): five divisions of six, 34 matches, the Division Series rounds, a
 * play-off of 16 with two-leg first round and quarter-finals. */
static void test_2027_28(void)
{
    const MlsSchedule *s = season_mls_schedule(2028);
    CHECK(s && s->divisions == 5 && s->own == 2 && s->other == 1 && s->games == 34, "2027-28: 5 divisions, 34 games");
    CHECK(season_mls_schedule(2031) == s, "2028-29 and later keep the form of 2027-28");
    const MlsPlayoff *p = season_mls_playoff(2028);
    CHECK(p && p->divisions && p->single && p->east == 5 && p->wild == 11 && !p->final_neutral && p->fixed == MLS_FIXED,
          "2027-28: 5 division winners and 11 others in one fixed bracket, final at the better seed");
    CHECK(season_mls_round_legs(p, 8) == 2 && season_mls_round_legs(p, 4) == 2 && season_mls_round_legs(p, 2) == 1 &&
              season_mls_round_legs(p, 1) == 1, "2027-28: two legs to the quarter-finals, then one match");
    int b[2], t[4], pairs[32];
    CHECK(season_mls_playoff_rounds(p, 30, 0, b, t) == 3 && b[0] == 16 && b[1] == 0 && t[0] == 8 && t[1] == 4 &&
              t[2] == 2, "2027-28: 16 to 8 to 4 to the 2 of the final");
    CHECK(season_mls_stage_count(p, 30, 0) == 2 + 3 + 1, "2027-28: two tables, three rounds and the final");
    CHECK(season_mls_round_pairs(16, 8, pairs) == 8 && pairs[0] == 0 && pairs[1] == 15 && pairs[14] == 7 &&
              pairs[15] == 8, "2027-28: 1 v 16 .. 8 v 9");
    char form[64];
    season_mls_form(p, form, sizeof form);
    CHECK(!strcmp(form, "5+0+11.2211.fixed.top.div"), "2027-28: the form (%s)", form);
    /* The divisions of the announcement. */
    static const struct { const char *name; int d; } CLUBS[] = {
        {"CF Montreal", MLS_NORTHEAST}, {"New England Revolution", MLS_NORTHEAST}, {"New York City FC", MLS_NORTHEAST},
        {"Philadelphia Union", MLS_NORTHEAST}, {"New York Red Bulls", MLS_NORTHEAST}, {"Toronto FC", MLS_NORTHEAST},
        {"Atlanta United", MLS_SOUTHEAST}, {"Charlotte FC", MLS_SOUTHEAST}, {"D.C. United", MLS_SOUTHEAST},
        {"Inter Miami CF", MLS_SOUTHEAST}, {"Nashville SC", MLS_SOUTHEAST}, {"Orlando City SC", MLS_SOUTHEAST},
        {"Colorado Rapids", MLS_NORTHWEST}, {"Portland Timbers", MLS_NORTHWEST}, {"Real Salt Lake", MLS_NORTHWEST},
        {"Seattle Sounders FC", MLS_NORTHWEST}, {"San Jose Earthquakes", MLS_NORTHWEST},
        {"Vancouver Whitecaps FC", MLS_NORTHWEST}, {"Austin FC", MLS_SOUTHWEST}, {"FC Dallas", MLS_SOUTHWEST},
        {"Houston Dynamo FC", MLS_SOUTHWEST}, {"Los Angeles FC", MLS_SOUTHWEST}, {"LA Galaxy", MLS_SOUTHWEST},
        {"San Diego FC", MLS_SOUTHWEST}, {"Chicago Fire FC", MLS_CENTRAL}, {"FC Cincinnati", MLS_CENTRAL},
        {"Columbus Crew", MLS_CENTRAL}, {"Sporting Kansas City", MLS_CENTRAL}, {"Minnesota United FC", MLS_CENTRAL},
        {"St. Louis CITY SC", MLS_CENTRAL},
    };
    int per[MLS_MAX_GROUPS] = {0};
    for (size_t k = 0; k < sizeof CLUBS / sizeof CLUBS[0]; k++) {
        int d = season_mls_division(CLUBS[k].name);
        CHECK(d == CLUBS[k].d, "%s: division %d, not %d", CLUBS[k].name, d, CLUBS[k].d);
        CHECK(season_mls_group(CLUBS[k].name, 2028) == d && season_mls_group(CLUBS[k].name, 2026) ==
                  season_mls_conference(CLUBS[k].name, 2026), "%s: the group by season", CLUBS[k].name);
        if (d >= 0) per[d]++;
    }
    for (int d = 0; d < MLS_MAX_GROUPS; d++) CHECK(per[d] == 6, "division %s holds %d clubs", season_mls_division_name(d), per[d]);
    CHECK(season_mls_division("Unknown Town") == -1, "an unknown club has no division");
    /* The real schedule, for both parities of the season. */
    for (int turn = 2027; turn <= 2028; turn++) {
        int conf[30];
        for (int i = 0; i < 30; i++) conf[i] = (i * 7) % 5;     /* the divisions mixed in the club order */
        static MlsPlan pl;
        char why[200] = "";
        int r = season_mls_plan(s, 30, conf, turn, &pl, why, sizeof why);
        CHECK(r == 34 && pl.real && pl.matches == 510, "%d: 34 rounds of the real schedule (%d, %d matches, %s)", turn, r,
              pl.matches, why);
        int busy[34][30], per_round[34] = {0}, homes[30] = {0}, host[30][5];
        memset(busy, 0, sizeof busy);
        memset(host, 0, sizeof host);
        for (int k = 0; k < pl.matches; k++) {
            const MlsMatch *m = &pl.m[k];
            if (m->round < 0 || m->round >= 34) continue;
            CHECK(!busy[m->round][m->home] && !busy[m->round][m->away], "%d: a club plays twice in round %d", turn,
                  m->round);
            busy[m->round][m->home] = busy[m->round][m->away] = 1;
            per_round[m->round]++;
            homes[m->home]++;
            int same = conf[m->home] == conf[m->away];
            CHECK(same == season_mls_division_round(m->round), "%d: round %d holds a match of the wrong kind", turn,
                  m->round);
            if (!same) host[m->home][conf[m->away]]++;
        }
        for (int q = 0; q < 34; q++) CHECK(per_round[q] == 15, "%d: round %d has %d matches", turn, q, per_round[q]);
        for (int i = 0; i < 30; i++) {
            CHECK(pl.games[i] == 34 && homes[i] == 17, "%d: club %d: %d games, %d at home", turn, i, pl.games[i],
                  homes[i]);
            for (int d = 0; d < 5; d++)
                if (d != conf[i])
                    CHECK(host[i][d] == 3, "%d: club %d hosts %d of division %d", turn, i, host[i][d], d);
            for (int j = 0; j < 30; j++)
                if (j != i)
                    CHECK(pl.meet[i][j] == (conf[i] == conf[j] ? 2 : 1), "%d: clubs %d and %d meet %d times", turn, i, j,
                          pl.meet[i][j]);
        }
        /* The home club of a pair of two divisions changes with the season. */
        static MlsPlan other;
        season_mls_plan(s, 30, conf, turn + 1, &other, why, sizeof why);
        int swapped = 0, pairs_seen = 0;
        for (int k = 0; k < pl.matches; k++)
            if (conf[pl.m[k].home] != conf[pl.m[k].away]) {
                pairs_seen++;
                for (int q = 0; q < other.matches; q++)
                    if (other.m[q].home == pl.m[k].away && other.m[q].away == pl.m[k].home) {
                        swapped++;
                        break;
                    }
            }
        CHECK(pairs_seen == 360 && swapped == 360, "%d: every pair of two divisions is at the other ground the next "
                                                   "season (%d of %d)", turn, swapped, pairs_seen);
    }
    /* A league of another size: the plan of the groups. */
    int conf[29];
    for (int i = 0; i < 29; i++) conf[i] = i % 5;
    check_plan(s, 29, conf, 2028, 0);
    conf[3] = -1;
    check_plan(s, 29, conf, 2029, 0);
}

int main(void)
{
    test_2027_28();
    test_table();
    test_playoff_shape();
    test_row_games();
    test_names();
    test_real_seasons();
    test_other_counts();
    if (fails) {
        printf("%d failures\n", fails);
        return 1;
    }
    printf("season_mls_plan: all checks pass\n");
    return 0;
}

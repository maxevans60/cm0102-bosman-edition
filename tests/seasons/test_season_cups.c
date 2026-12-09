/* Test of the cup round types and the cup table (0.6.0 slice 21, src/recomp_rt/win/season_cups.c).
 * The first checks use rounds as the original makes them (docs/research/2026-10-17-cup-round-record.md, section 4;
 * values from create_round_table of EngFaCup 0x56f320, EngCcCup 0x56c570, SpaCup 0x84d220): a type must leave a
 * round that already is that type as it is, so a row never changes what the base game does by mistake. */
#include "season_cups.h"
#include "cup_class_dates.h"

#include <stdio.h>
#include <string.h>

static int failures;

#define CHECK(cond, ...) do { if (!(cond)) { failures++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static void same(const char *what, char type, SeasonCupRound r)
{
    SeasonCupRound before = r;
    int changed = season_cups_apply(type, &r);
    CHECK(!changed && r.first == before.first && r.deciding == before.deciding && r.replays == before.replays &&
              r.legs == before.legs && r.days == before.days,
          "%s: type %c changed the round of the original (first 0x%x deciding 0x%x replays %d legs %d days %d)", what,
          type, r.first, r.deciding, r.replays, r.legs, r.days);
}

/* 0.7.4 slice 5: the cup engine (season_cups.c). */
static void engine_checks(void)
{
    /* A knockout: an even number of clubs in each round, 2 in the last. */
    int16_t ita[] = {36, 22, 12, 0, 8, 0, 0, 0};             /* the Coppa Italia of 78 clubs, 2008/09 on */
    CHECK(season_cup_engine_check(ita, 8) && season_cup_engine_clubs(ita, 8) == 78, "Coppa Italia 2008 layout");
    int16_t odd[] = {36, 21, 12, 0, 8, 0, 0, 0};
    CHECK(!season_cup_engine_check(odd, 8), "a round of 39 clubs passed");
    int16_t long_[] = {64, 0, 0, 0, 0, 0, 0};
    CHECK(!season_cup_engine_check(long_, 7), "64 clubs in 7 rounds passed (the last round holds 1)");
    CHECK(!season_cup_engine_check(ita, 1) && !season_cup_engine_check(ita, SEASON_CUP_ENGINE_MAX + 1),
          "a round count out of range passed");

    /* The fit: fewer clubs make the first round smaller, the rounds from the second keep their size. */
    int16_t knvb[] = {64, 8, 32, 6, 0, 0, 0, 0}, out[SEASON_CUP_ENGINE_MAX];
    CHECK(season_cup_engine_fit(knvb, 8, 200, out) == 110 && out[0] == 64, "KNVB 2024 with clubs to spare");
    CHECK(season_cup_engine_fit(knvb, 8, 90, out) == 90 && out[0] == 24 && out[1] == 28 &&
              season_cup_engine_check(out, 8) && out[0] / 2 + out[1] == 40, "KNVB 2024 with 90 clubs: %d %d", out[0], out[1]);
    /* 0.7.4 slice 23: with round 1 at 2 clubs, round 2 gives up clubs to round 3, and so on. */
    CHECK(season_cup_engine_fit(knvb, 8, 70, out) == 70 && out[0] == 2 && season_cup_engine_check(out, 8),
          "KNVB 2024 with 70 clubs: %d %d %d %d", out[0], out[1], out[2], out[3]);
    CHECK(season_cup_engine_fit(knvb, 8, 9, out) == 9 && season_cup_engine_fit(knvb, 8, 8, out) == 0, "KNVB 2024: 9 clubs, the least of 8 rounds");
    /* The Greek Cup of 2010/11 (67 clubs) in a database of 52 Greek clubs with a squad. */
    int16_t gre[] = {6, 29, 16, 16, 0, 0, 0, 0}, g8[SEASON_CUP_ENGINE_MAX];
    CHECK(season_cup_engine_fit(gre, 8, 52, g8) == 52 && season_cup_engine_check(g8, 8), "Greek Cup 2010 with 52 clubs");

    /* 0.7.4 slice 23: winners with byes (below 0). The Greek Cup of 2002/03: 26 winners, 20 of them play round 2, six
     * go to the round of 16; the one of 2006/07: 17 winners, four of them play the additional round. */
    int16_t g02[] = {52, -6, 0, 0, 0, 0}, g06[] = {32, 18, -13, 17, 0, 0, 0, 0};
    CHECK(season_cup_engine_check(g02, 6) && season_cup_engine_clubs(g02, 6) == 52 &&
              season_cup_engine_teams(g02, 6, 1) == 20 && season_cup_engine_teams(g02, 6, 2) == 16, "Greek Cup 2002");
    CHECK(season_cup_engine_check(g06, 8) && season_cup_engine_clubs(g06, 8) == 67 &&
              season_cup_engine_teams(g06, 8, 2) == 4 && season_cup_engine_teams(g06, 8, 3) == 32, "Greek Cup 2006");
    /* Fewer clubs: the round of byes keeps its ties, the round that the byes lead to takes a new club. */
    CHECK(season_cup_engine_fit(g02, 6, 50, out) == 50 && season_cup_engine_check(out, 6) &&
              season_cup_engine_teams(out, 6, 1) == 20 && season_cup_engine_teams(out, 6, 2) == 16 && out[2] == 2,
          "Greek Cup 2002 with 50 clubs: %d %d %d", out[0], out[1], out[2]);
    for (int have = 12; have < 67; have++) {
        int got = season_cup_engine_fit(g06, 8, have, out);
        CHECK(got == 0 || (got <= have && season_cup_engine_check(out, 8)), "Greek Cup 2006 with %d clubs: %d", have, got);
    }
    int16_t b0[] = {-2, 8, 0}, b1[] = {8, -2, -1, 0}, b2[] = {8, -1, 0}, b3[] = {12, -2, 0};
    CHECK(!season_cup_engine_check(b0, 3) && !season_cup_engine_check(b1, 4) && !season_cup_engine_check(b2, 3) &&
              season_cup_engine_check(b3, 3) == (season_cup_engine_teams(b3, 3, 2) == 2),
          "byes in round 1, in two rounds in a row or in an odd round passed");
    int16_t b4[] = {6, -2};
    CHECK(!season_cup_engine_check(b4, 2), "byes into the round after the final passed");

    /* The entrant rule of a row. */
    int wn[SEASON_CUP_WHO_MAX], wl[SEASON_CUP_WHO_MAX], wp[SEASON_CUP_WHO_MAX];
    CHECK(season_cup_engine_who("2@1 1@2 1@3 48@3+", wn, wl, wp) == 4 && wn[0] == 2 && wl[0] == 1 && !wp[0] &&
              wn[3] == 48 && wl[3] == 3 && wp[3], "the Emperor's Cup of 2020");
    CHECK(!season_cup_engine_who("2@1 x", wn, wl, wp) && !season_cup_engine_who("48@3+ 2@1", wn, wl, wp) &&
              !season_cup_engine_who("2", wn, wl, wp) && !season_cup_engine_who("0@1", wn, wl, wp) &&
              !season_cup_engine_who(NULL, wn, wl, wp), "a bad entrant rule passed");
    const SeasonCupRow *e20 = season_cups_row("jap_emp_cup", 2019);
    CHECK(e20 && e20->who && season_cup_engine_who(e20->who, wn, wl, wp) == 4 &&
              season_cup_engine_teams(e20->entry, e20->rounds, 5) == 4, "the row of the Emperor's Cup of 2020");
    CHECK(!season_cups_row("jap_emp_cup", 2020)->who, "an entrant rule on the next row");

    /* The class round of each engine round: aligned to the final. */
    CHECK(season_cup_engine_source(10, 8, 0) == 0 && season_cup_engine_source(10, 8, 2) == 0 &&
              season_cup_engine_source(10, 8, 3) == 1 && season_cup_engine_source(10, 8, 9) == 7,
          "Belgian Cup of 10 rounds on the class's 8");
    CHECK(season_cup_engine_source(5, 7, 0) == 2 && season_cup_engine_source(5, 7, 4) == 6, "5 rounds on 7");
    CHECK(season_cup_engine_code(10, 9) == 150 && season_cup_engine_code(10, 8) == 130 &&
              season_cup_engine_code(10, 7) == 120 && season_cup_engine_code(10, 6) == 70 &&
              season_cup_engine_code(10, 0) == 10, "round codes");

    /* Days: 29 February counts, a serial goes back to its day. */
    CHECK(season_cup_day_serial(2000, 0) == 0 && season_cup_day_serial(2001, 0) == 366 &&
              season_cup_day_serial(1999, 364) == -1, "serial days");
    for (int s = -800; s < 40000; s += 37) {
        int y = 0, d = 0;
        season_cup_day_split(s, &y, &d);
        CHECK(season_cup_day_serial(y, d) == s, "serial %d split to %d day %d", s, y, d);
    }

    /* The dates: BelFaCup::create_round_table 0x41d310 in 2012 (draw, match; the semi-final second leg 14 days on). */
    static const int bel[8][4] = {{6, 7, 12, 7}, {13, 7, 19, 7}, {20, 7, 26, 7}, {15, 8, 5, 10},
                                  {6, 10, 29, 10}, {30, 10, 24, 12}, {25, 12, 28, 13}, {12, 15, 27, 16}};
    static const int month_start[17] = {0, 31, 60, 91, 121, 152, 182, 213, 244, 274, 305, 335,
                                        366, 397, 425, 456, 486}; /* 2012 is a leap year; months 12 on are 2013 */
    SeasonCupWhen tw[8], w[SEASON_CUP_ENGINE_MAX];
    int base = season_cup_day_serial(2012, 0);
    for (int k = 0; k < 8; k++) {
        tw[k].draw = base + month_start[bel[k][1]] + bel[k][0] - 1;
        tw[k].match = base + month_start[bel[k][3]] + bel[k][2] - 1;
        tw[k].last = tw[k].match + (k == 6 ? 14 : 0);
    }
    int span[10] = {0, 0, 0, 0, 0, 0, 0, 7, 14, 0};            /* 2012: quarter-finals and semi-finals two legs */
    CHECK(season_cup_engine_when(tw, 8, 10, span, w), "Belgian Cup 2012 dates");
    for (int r = 1; r < 10; r++)
        CHECK(w[r].match - w[r - 1].match >= 7 && w[r].draw > w[r - 1].last && w[r].draw <= w[r].match,
              "Belgian Cup round %d: match %d after %d, draw %d", r + 1, w[r].match, w[r - 1].match, w[r].draw);
    CHECK(w[9].match == tw[7].match && w[8].match == tw[6].match && w[7].match == tw[5].match,
          "the last three rounds keep the class's dates");
    CHECK(w[0].match == tw[0].match, "the first round keeps the class's date");
    int extra = 0;
    for (int r = 0; r < 10; r++) {
        int known = 0;
        for (int k = 0; k < 8; k++) known |= w[r].match == tw[k].match;
        if (!known) {
            extra++;
            CHECK((w[r].match - w[r - 1].match) % 7 == 0, "extra round %d is not whole weeks after the round before", r);
        }
    }
    CHECK(extra == 2, "%d extra rounds, not 2", extra);
    int span11[11] = {0};
    span11[9] = 7;
    CHECK(season_cup_engine_when(tw, 8, 11, span11, w), "Belgian Cup of 11 rounds");
    int span12[12] = {0};
    span12[10] = 7;
    CHECK(season_cup_engine_when(tw, 8, 12, span12, w) && w[11].match == tw[7].match, "Belgian Cup of 12 rounds (2025/26)");
    CHECK(season_cup_engine_when(tw, 8, 6, NULL, w) && w[0].match == tw[2].match, "6 rounds on the class's 8");
    /* Rounds that cannot fit: the class's rounds a week apart, no gap before the last three, and the class's first draw
     * only a week before its first match, so a round before the first would come before its draw (0.7.4 slice 23). */
    SeasonCupWhen tight[3] = {{0, 7, 7}, {8, 14, 14}, {15, 21, 21}};
    CHECK(!season_cup_engine_when(tight, 3, 5, NULL, w), "5 rounds fitted into 3 rounds a week apart");
    /* A second leg on the day of the next round's first match does not fit. */
    int span2[3] = {7, 0, 0};
    CHECK(!season_cup_engine_when(tight, 3, 3, span2, w), "a second leg on the next round's day fitted");
    /* 0.7.4 slice 23: two class rounds in a row keep the class's own gap (the Emperor's Cup: semi-finals six days
     * before the final), on the class's count of rounds, on fewer and with extra rounds before them. An extra round
     * still needs a week. */
    SeasonCupWhen emp[4] = {{0, 30, 30}, {40, 70, 70}, {90, 100, 100}, {101, 106, 106}};
    CHECK(season_cup_engine_when(emp, 4, 4, NULL, w) && w[3].match == 106, "the class's six-day gap refused");
    CHECK(season_cup_engine_when(emp, 4, 3, NULL, w) && w[2].match == 106, "three rounds on the class's four");
    CHECK(season_cup_engine_when(emp, 4, 6, NULL, w) && w[5].match == 106, "extra rounds before the six-day gap");
    /* The Emperor's Cup: 7 class rounds a week apart or less (29 November to 2 January, drawn from 1 November), so
     * an extra round goes a week before the first, drawn on the class's first draw day; the next draw follows it. */
    SeasonCupWhen jec[7] = {{0, 28, 28}, {29, 35, 35}, {36, 42, 42}, {43, 49, 49}, {50, 52, 52}, {53, 56, 56},
                            {57, 62, 62}};
    CHECK(season_cup_engine_when(jec, 7, 8, NULL, w) && w[0].match == 21 && w[0].draw == 0 && w[1].match == 28 &&
              w[1].draw == 22 && w[7].match == 62, "Emperor's Cup of 8 rounds: %d %d %d", w[0].match, w[0].draw,
          w[1].draw);
    CHECK(season_cup_engine_when(jec, 7, 9, NULL, w) && w[0].match == 14 && w[1].match == 21 && w[2].match == 28,
          "Emperor's Cup of 9 rounds");
    /* 0.7.4 slice 23: the Greek Cup of nine rounds on GreCup's five (create_schedule 0x5e8bf0 for 2019/20: the
     * first round's draw on 16 September and match on 15 December, then 13 January, 24 February, 5 April, 10 May; the
     * five last rounds two legs to the semi-finals). The gaps leave a two-leg round a week before the next, so the
     * extra rounds go before the first round, a week apart. */
    static const int gre_day[5][2] = {{258, 348}, {349, 377}, {378, 419}, {432, 460}, {475, 495}};
    SeasonCupWhen gw[5];
    for (int k = 0; k < 5; k++)
        gw[k].draw = gre_day[k][0], gw[k].match = gre_day[k][1], gw[k].last = gw[k].match + (k < 4 ? 7 : 0);
    int gspan[9] = {0, 0, 0, 0, 7, 7, 7, 7, 0};
    CHECK(season_cup_engine_when(gw, 5, 9, gspan, w) && w[4].match == 348 && w[3].match == 341 && w[0].match == 320 &&
              w[8].match == 495, "Greek Cup of nine rounds: %d %d %d", w[0].match, w[3].match, w[4].match);
    /* A round before the first needs the class's first draw a week or more before the first match. */
    SeasonCupWhen late[2] = {{25, 30, 30}, {31, 40, 40}};
    CHECK(!season_cup_engine_when(late, 2, 3, NULL, w), "a round before the first fitted before its draw");
}

/* 0.7.4 slice 23: an engine row with group stages (season_cup_phases, season_cup_phase_when). */
static SeasonCupRow make_row(const char *types, const int16_t *entry, const SeasonCupGroupSpec *g, int specs)
{
    SeasonCupRow r;
    memset(&r, 0, sizeof r);
    r.file = "test_cup";
    r.season = 2020;
    r.rounds = (int)strlen(types);
    r.types = types;
    for (int i = 0; i < r.rounds; i++) r.entry[i] = entry[i];
    for (int i = 0; i < specs; i++) r.groups[i] = g[i];
    r.sentence = "";
    return r;
}

static void phase_checks(void)
{
    SeasonCupPhase ph[SEASON_CUP_PHASE_MAX];
    /* The Russian Cup of 2020/21: three rounds, ten groups of three (single round robin), the winners and six byes to
     * the last 16. */
    int16_t rus[] = {8, 12, 32, 10, 16, 0, 0, 0};
    SeasonCupGroupSpec rg = {10, 1, 1, 0, 0};
    SeasonCupRow r = make_row("PPPGPPPP", rus, &rg, 1);
    int n = season_cup_phases(&r, ph);
    CHECK(n == 3 && ph[0].kind == 'K' && ph[0].rounds == 3 && ph[0].out == 20 && ph[1].kind == 'G' &&
              ph[1].clubs == 30 && ph[1].out == 10 && ph[1].stages == 10 && ph[1].days == 3 && ph[2].kind == 'K' &&
              ph[2].clubs == 16 && ph[2].list_new == 6 && ph[2].ko_first == 3,
          "Russian Cup 2020 phases: %d", n);
    CHECK(season_cup_engine_entrants(&r) == 68 && season_cup_engine_ko_rounds(&r) == 7 &&
              season_cup_engine_group_count(&r) == 10 && season_cup_engine_groups_row(&r),
          "Russian Cup 2020: %d entrants", season_cup_engine_entrants(&r));
    /* The regions path (pass): the winners of the knockout before the groups skip them and join the last 16. */
    int16_t rus22[] = {24, 20, 0, 0, 16, 16, 0, 0, 0};
    SeasonCupGroupSpec pg = {4, 2, 3, 0, 1};
    r = make_row("EEEEGELLE", rus22, &pg, 1);
    n = season_cup_phases(&r, ph);
    CHECK(n == 3 && ph[0].out == 4 && ph[1].clubs == 16 && ph[1].out == 12 && ph[1].days == 6 && ph[2].passed == 4 &&
              ph[2].list_new == 0 && season_cup_engine_entrants(&r) == 60,
          "Russian Cup 2022 regions path");
    /* 0.8.3 (issue 184, X29): the double elimination of the Russian Cup, the rows of the table. 2022/23: the regions path
     * (4 winners), 16 clubs in 4 groups, then 10 bracket rounds of one phase each; 2023/24 on: 9. */
    const SeasonCupRow *rr = season_cups_row("rus_cup", 2022);
    n = rr ? season_cup_phases(rr, ph) : 0;
    {
        static const int16_t want[10] = {8, 8, 8, 4, 4, 4, 2, 2, 2, 2};
        int ok = n == 12 && ph[0].out == 4 && ph[1].kind == 'G' && ph[1].out == 12 && rr->groups[0].pens == 1;
        for (int b = 0; ok && b < 10; b++)
            ok = ph[2 + b].kind == 'K' && ph[2 + b].rounds == 1 && ph[2 + b].bracket == b + 1 && ph[2 + b].clubs == want[b] &&
                 ph[2 + b].list_new == 0 && ph[2 + b].ko_first == 6 + b && ph[2 + b].passed == (b == 1 ? 4 : 0);
        CHECK(ok && season_cup_engine_entrants(rr) == 103 && season_cup_engine_ko_rounds(rr) == 16,
              "Russian Cup 2022 double elimination: %d phases, %d entrants", n, rr ? season_cup_engine_entrants(rr) : 0);
    }
    static const int rus_clubs[][2] = {{2023, 107}, {2024, 107}, {2025, 104}, {2026, 102}, {2027, 102}};
    for (int k = 0; k < 5; k++) {
        rr = season_cups_row("rus_cup", rus_clubs[k][0]);
        n = rr ? season_cup_phases(rr, ph) : 0;
        CHECK(n == 11 && ph[10].bracket == 9 && ph[10].clubs == 2 && ph[9].clubs == 2 && ph[8].clubs == 2 &&
                  season_cup_engine_entrants(rr) == rus_clubs[k][1] && rr->groups[0].de == (rus_clubs[k][0] >= 2026 ? 3 : 2),
              "Russian Cup %d double elimination: %d phases", rus_clubs[k][0], n);
    }
    rr = season_cups_row("rus_cup", 2021);
    CHECK(rr && rr->groups[0].pens == 1 && !rr->groups[0].de, "Russian Cup 2021: the bonus point of a shoot-out");
    SeasonCupBracket br[SEASON_CUP_BRACKET_MAX];
    CHECK(season_cup_bracket(1, br) == 10 && br[8].a == 'w' && br[8].a_from == 7 && br[8].b == 'l' && br[8].b_from == 6 &&
              br[9].b_from == 8 && season_cup_bracket(2, br) == 9 && br[8].b_from == 7 && br[2].host == 'd' &&
              season_cup_bracket(3, br) == 9 && br[2].host == 'o' && br[5].host == 'o' && br[3].host == 'p' &&
              br[6].host == 'p' && br[0].host == 'a' && !season_cup_bracket(4, br),
          "the bracket forms");
    /* A bracket after groups that do not give 4 x 3 clubs and 4 passed winners is refused. */
    {
        SeasonCupRow bad = *season_cups_row("rus_cup", 2023);
        bad.groups[0].per = 2;
        CHECK(!season_cup_phases(&bad, ph), "a bracket after groups of 2 qualifiers passed");
        bad = *season_cups_row("rus_cup", 2023);
        bad.entry[8] = 2;
        CHECK(!season_cup_phases(&bad, ph), "a bracket round with new clubs passed");
    }
    /* A row that starts with groups, with byes after them (the J.League Cup of 2017: the winners straight to the
     * quarter-finals, the second and third placed to the play-off, four byes). */
    int16_t jap[] = {14, 4, 6, 0, 0};
    SeasonCupGroupSpec jg = {2, 1, 3, 0, 0};
    r = make_row("GLLLE", jap, &jg, 1);
    n = season_cup_phases(&r, ph);
    CHECK(n == 2 && ph[0].kind == 'G' && ph[0].clubs == 14 && ph[0].out == 6 && ph[0].days == 7 && ph[1].clubs == 4 &&
              ph[1].list_new == 4 && season_cup_engine_entrants(&r) == 18,
          "J.League Cup 2016 phases");
    /* Two group stages (the Coppa Italia Serie C of 2008/09). */
    int16_t itc[] = {63, 48, 0, 0, 4, 0};
    SeasonCupGroupSpec ig[2] = {{15, 1, 1, 6, 0}, {4, 1, 1, 0, 0}};
    r = make_row("GEEGLL", itc, ig, 2);
    n = season_cup_phases(&r, ph);
    CHECK(n == 4 && ph[0].out == 21 && ph[1].list_new == 27 && ph[2].clubs == 12 && ph[2].out == 4 &&
              ph[3].clubs == 4 && season_cup_engine_entrants(&r) == 90 && season_cup_engine_group_count(&r) == 19,
          "Coppa Italia Serie C 2008 phases");
    /* Rows the engine refuses: groups last, too few clubs for the groups, more qualifiers than a group holds, a pool
     * that holds fewer clubs than the qualifiers, a spec with no G, groups of more than 10 match days. */
    int16_t bad1[] = {16, 16};
    SeasonCupGroupSpec g4 = {4, 1, 2, 0, 0};
    r = make_row("EG", bad1, &g4, 1);
    CHECK(!season_cup_phases(&r, ph), "groups as the last word passed");
    int16_t bad2[] = {6, 4, 0};
    r = make_row("GEE", bad2, &g4, 1);
    CHECK(!season_cup_phases(&r, ph), "6 clubs in 4 groups passed");
    int16_t bad3[] = {8, 8, 0, 0};
    SeasonCupGroupSpec g3 = {4, 1, 2, 1, 0};
    r = make_row("GEEE", bad3, &g3, 1);
    CHECK(!season_cup_phases(&r, ph), "three of a group of two through passed");
    int16_t bad4[] = {16, 4, 0};
    r = make_row("GEE", bad4, &g4, 1);
    CHECK(!season_cup_phases(&r, ph), "a pool of 4 for 8 qualifiers passed");
    int16_t ko[] = {32, 16, 0, 0, 0, 0};
    SeasonCupGroupSpec stray = {4, 1, 1, 0, 0};
    r = make_row("EEEEEE", ko, &stray, 1);
    CHECK(!season_cup_phases(&r, ph), "a group spec with no G passed");
    int16_t big[] = {14, 4, 0};
    /* 0.7.4 slice 24: a title table, the upper and lower groups, two sections. */
    const SeasonCupRow *q = season_cups_row("kor_league_cup", 2006);
    CHECK(q && season_cup_phases(q, ph) == 1 && ph[0].kind == 'G' && ph[0].days == 13 && ph[0].clubs == 14 &&
          season_cup_engine_ko_rounds(q) == 0 && season_cup_engine_entrants(q) == 14, "K League Cup 2006: one table of 14");
    q = season_cups_row("kor_league_cup", 2004);
    CHECK(q && season_cup_phases(q, ph) == 1 && ph[0].days == 13 && ph[0].clubs == 13, "K League Cup 2004: one table of 13");
    q = season_cups_row("fin_cup", 2019);
    CHECK(q && season_cup_phases(q, ph) == 2 && ph[0].out == 12 && ph[1].list_new == 4 && ph[1].clubs == 16 &&
          season_cup_engine_entrants(q) == 26, "Finnish Cup 2019: 12 of the groups and 4 more to the last 16");
    q = season_cups_row("fin_cup", 2021);
    CHECK(q && season_cup_phases(q, ph) == 2 && ph[0].out == 11 && ph[0].days == 3 && ph[1].list_new == 2 && ph[1].clubs == 10,
          "Finnish Cup 2021: ten clubs in the play-off round");
    int sz[SEASON_CUP_GROUPS_MAX];
    q = season_cups_row("fin_cup", 2019);
    CHECK(q && season_cup_spec_sizes(&q->groups[0], 22, sz) && sz[0] == 6 && sz[1] == 6 && sz[2] == 5 && sz[3] == 5,
          "Finnish Cup 2019: groups of 6, 6, 5 and 5");
    q = season_cups_row("sco_chal_cup", 2025);
    CHECK(q && q->groups[0].north == 12 && season_cup_spec_sizes(&q->groups[0], 30, sz) && season_cup_spec_north(&q->groups[0], 30) == 12 &&
              season_cup_spec_sizes(&q->groups[0], 28, sz) && !season_cup_spec_north(&q->groups[0], 28),
          "Challenge Cup 2025: 12 and 18, one draw with 28");
    q = season_cups_row("wel_lge_cup", 2021);
    CHECK(q && q->regions == 4, "Welsh League Cup 2021: four regional rounds");
    SeasonCupRow bad = *season_cups_row("kor_league_cup", 2006);
    bad.groups[0].title = 0;
    CHECK(!season_cup_phases(&bad, ph), "a group stage with no knockout that is no title table passed");
    SeasonCupGroupSpec g6 = {2, 2, 1, 0, 0};
    r = make_row("GEE", big, &g6, 1);
    CHECK(!season_cup_phases(&r, ph), "groups of seven home and away (14 days) passed");
    /* A knockout row is one phase. */
    r = make_row("EEEEEE", ko, NULL, 0);
    CHECK(season_cup_phases(&r, ph) == 1 && ph[0].list_new == 48 && !season_cup_engine_groups_row(&r),
          "a knockout row");

    /* The dates: each match day of a group stage is a week from the next, the class's last three rounds keep their
     * dates. The class: 6 rounds from day 30 (RusCup 0x7e9530: 30 June to 21 May). */
    SeasonCupWhen tw[6] = {{23, 30, 30}, {100, 104, 104}, {130, 135, 135}, {270, 276, 276}, {300, 305, 305},
                           {320, 326, 326}};
    SeasonCupWhen kw[SEASON_CUP_ENGINE_MAX];
    int day[SEASON_CUP_ENGINE_MAX][SEASON_CUP_GROUP_DAYS];
    r = make_row("PPPGPPPP", rus, &rg, 1);
    int span[8] = {0};
    CHECK(season_cup_phase_when(tw, 6, &r, 2020, (int *)span, kw, day), "Russian Cup 2020 dates");
    CHECK(day[3][0] > kw[2].last && day[3][1] - day[3][0] >= 7 && day[3][2] - day[3][1] >= 7 &&
              kw[3].draw > day[3][2] && kw[6].match == 326 && kw[5].match == 305 && kw[4].match == 276,
          "Russian Cup 2020: group days %d %d %d after round 3 (%d), the last 16 drawn on %d", day[3][0], day[3][1],
          day[3][2], kw[2].match, kw[3].draw);
    /* A day as the game's date setters take it: 29 February 2024 and 1 January of the next year. */
    int dd = 0, mm = 0, yy = 0;
    season_cup_day_date(season_cup_day_serial(2024, 59), 2023, &dd, &mm, &yy);
    CHECK(dd == 29 && mm == 1 && yy == 1, "29 February 2024: %d %d %d", dd, mm, yy);
    season_cup_day_date(season_cup_day_serial(2025, 0), 2024, &dd, &mm, &yy);
    CHECK(dd == 1 && mm == 0 && yy == 1, "1 January 2025: %d %d %d", dd, mm, yy);
}

/* 0.7.4 slice 24: the draw of a league phase (Scottish Challenge Cup). */
static int draw_random(int n)
{
    static unsigned seed = 7;
    seed = seed * 1103515245u + 12345u;
    return (int)((seed >> 16) % (unsigned)n);
}

static void league_checks(void)
{
    /* {clubs, pots}: the sections of 2025/26 and 2026/27, the whole fields, and fields with clubs missing (38, 32, 14). */
    static const int counts[][2] = {{12, 3}, {18, 3}, {30, 3}, {20, 4}, {40, 4}, {12, 4}, {36, 3}, {38, 4}, {32, 3}, {14, 3}};
    for (size_t t = 0; t < sizeof counts / sizeof counts[0]; t++) {
        int n = counts[t][0], pots = counts[t][1], p = n / pots, full = season_cup_league_pots(n, pots), guest = n - p;
        int16_t h[SEASON_CUP_LEAGUE_CLUBS * 3], a[SEASON_CUP_LEAGUE_CLUBS * 3];
        int m = season_cup_league_draw(n, pots, draw_random, h, a);
        CHECK(m == n * 3, "league phase of %d clubs: %d matches", n, m);
        int home[40] = {0}, met[40][40] = {{0}}, pot[40][4] = {{0}}, home_in[40][4] = {{0}};
        for (int d = 0; d < 6; d++) {
            int day[40] = {0};
            for (int i = d * n / 2; i < (d + 1) * n / 2 && i < m; i++) {
                day[h[i]]++, day[a[i]]++, home[h[i]]++, met[h[i]][a[i]]++, met[a[i]][h[i]]++;
                if (full) pot[h[i]][a[i] / p]++, pot[a[i]][h[i] / p]++, home_in[h[i]][a[i] / p]++;
            }
            for (int c = 0; c < n; c++) CHECK(day[c] == 1, "%d clubs, day %d: club %d plays %d", n, d, c, day[c]);
        }
        for (int c = 0; c < n; c++) {
            if (c >= guest) CHECK(home[c] == 0, "%d clubs, %d pots: guest %d has %d home matches", n, pots, c, home[c]);
            else if (full) CHECK(home[c] == 4 || (pots == 3 && home[c] == 5), "%d clubs: club %d has %d home matches", n, c, home[c]);
            for (int o = 0; o < n; o++) CHECK(met[c][o] <= 1, "%d clubs: %d meets %d twice", n, c, o);
            for (int k = 0; k < pots && full; k++) {
                CHECK(pot[c][k] == (k == c / p ? 0 : 6 / (pots - 1)), "%d clubs: %d plays %d of pot %d", n, c, pot[c][k], k);
                if (pots == 4 && c < guest && k < 3 && k != c / p)
                    CHECK(home_in[c][k] == 1, "%d clubs: %d at home to %d of pot %d", n, c, home_in[c][k], k);
            }
        }
    }
    CHECK(season_cup_league_draw(30, 2, draw_random, (int16_t[120]){0}, (int16_t[120]){0}) == 0, "no draw of two pots");
    const SeasonCupRow *chal = season_cups_row("sco_chal_cup", 2025);
    CHECK(chal && chal->groups[0].pots == 3 && chal->groups[0].pair == 2 && season_cup_spec_north(&chal->groups[0], 30) == 12 &&
          !season_cup_spec_north(&chal->groups[0], 28) && !strcmp(chal->types, "GPPPPE"), "Challenge Cup 2025: pots and sections");
    chal = season_cups_row("sco_chal_cup", 2026);
    CHECK(chal && chal->groups[0].pots == 4 && season_cup_spec_north(&chal->groups[0], 40) == 20, "Challenge Cup 2026: pots and sections");
    /* A cup that begins in the next year. */
    {
        SeasonCupWhen f = {0, 0, 0}, w[SEASON_CUP_ENGINE_MAX];
        int span[SEASON_CUP_ENGINE_MAX];
        const SeasonCupRow *x = season_cups_row("wel_lge_cup", 2011);
        CHECK(x && !*season_cups_row("wel_lge_cup", 2015)->sentence && season_cup_row_dates(x, 2011, &f, w, span) == 4 && w[0].match == season_cup_day_serial(2012, 19) &&
              span[0] == 18 && w[3].match == season_cup_day_serial(2012, 118), "Welsh League Cup 2011/12: January to April 2012");
        x = season_cups_row("wel_lge_cup", 2003);
        CHECK(x && season_cup_engine_clubs(x->entry, x->rounds) == 17, "Welsh League Cup 2003/04: 17 clubs");
    }
    /* 0.7.4 slice 24: every row with dates plans them in its season and the ten after it. */
    for (int i = 0; i < season_cup_row_count; i++) {
        const SeasonCupRow *x = &season_cup_rows[i];
        if (!x->dates) continue;
        for (int y = x->season; y <= x->season + 10; y++) {
            SeasonCupWhen f = {season_cup_day_serial(y + 1, 130), season_cup_day_serial(y + 1, 140), season_cup_day_serial(y + 1, 140)};
            SeasonCupWhen w[SEASON_CUP_ENGINE_MAX], ko[SEASON_CUP_ENGINE_MAX];
            int span[SEASON_CUP_ENGINE_MAX], day[SEASON_CUP_ENGINE_MAX][SEASON_CUP_GROUP_DAYS];
            int n = season_cup_row_dates(x, y, &f, w, span);
            CHECK(n > 0, "%s %d: the dates do not plan in %d", x->file, x->season, y);
            for (int r = 0; r < n && strchr(x->types, 'G') == NULL; r++)
                CHECK((strchr("LNQH", x->types[r]) != NULL) == (span[r] > 0), "%s %d round %d: legs and days", x->file, x->season, r + 1);
            if (strchr(x->types, 'G')) CHECK(season_cup_phase_when(&f, 1, x, y, span, ko, day), "%s %d: phases in %d", x->file, x->season, y);
        }
    }
    CHECK(!season_cup_league_can(11, 6) && !season_cup_league_can(42, 6) && !season_cup_league_can(30, 8), "league_can");
    const SeasonCupRow *r = season_cups_row("sco_chal_cup", 2025);
    CHECK(r && season_cup_engine_entrants(r) == 40 && season_cup_engine_ko_rounds(r) == 5, "Challenge Cup 2025: 40 clubs, 5 rounds");
    r = season_cups_row("kor_league_cup", 2007);
    CHECK(r && season_cup_engine_entrants(r) == 14 && r->groups[0].early == 1, "K League Cup 2007: 14 clubs, the byes early");
    CHECK(!season_cups_row("kor_league_cup", 2003), "K League Cup 2003: no row");
    r = season_cups_row("pol_lge_cup", 2008);
    CHECK(r && season_cup_engine_entrants(r) == 16, "Ekstraklasa Cup 2008: 16 clubs");
    r = season_cups_row("wel_lge_cup", 2008);
    CHECK(r && !season_cup_engine_row(r), "Welsh League Cup 2008: the class's groups");
}

/* 0.7.4 slice 24: every engine row plans on the real dates of its class, in each season that it holds (build_table and
 * plan_on of the game: the spans from the types, the class's rounds as the template). */
static void class_checks(void)
{
    int planned = 0;
    for (size_t c = 0; c < sizeof class_dates / sizeof class_dates[0]; c++) {
        const ClassDates *d = &class_dates[c];
        const SeasonCupRow *row = season_cups_row(d->file, d->year);
        if (!row || !season_cup_engine_row(row)) continue;
        SeasonCupWhen tw[12], w[SEASON_CUP_ENGINE_MAX];
        for (int r = 0; r < d->rounds; r++) {
            tw[r].draw = season_cup_day_serial(d->year + d->r[r].dy, d->r[r].draw);
            tw[r].match = season_cup_day_serial(d->year + d->r[r].my, d->r[r].match);
            tw[r].last = tw[r].match + d->r[r].gap;
        }
        int K = season_cup_engine_ko_rounds(row), span[SEASON_CUP_ENGINE_MAX], k = 0, ok;
        for (int i = 0; i < row->rounds; i++) {
            if (row->types[i] == 'G') continue;
            const ClassRound *src = &d->r[season_cup_engine_source(K, d->rounds, k)];
            SeasonCupRound x = {0, 0, 0, (uint8_t)(src->gap ? 2 : 1), src->gap};
            season_cups_apply(row->types[i], &x);
            span[k++] = x.legs == 2 ? x.days : 0;
        }
        if (season_cup_engine_groups_row(row)) {
            int day[SEASON_CUP_ENGINE_MAX][SEASON_CUP_GROUP_DAYS];
            ok = season_cup_phase_when(tw, d->rounds, row, d->year, span, w, day);
        } else if (row->dates) {
            ok = season_cup_row_dates(row, d->year, &tw[d->rounds - 1], w, span) == row->rounds;
        } else {
            ok = season_cup_engine_when(tw, d->rounds, row->rounds, span, w);
        }
        CHECK(ok, "%s: the row of %d does not fit the class's dates of %d", d->file, row->season, d->year);
        for (int r = 1; ok && r < K; r++)
            CHECK(w[r].match > w[r - 1].last && w[r].draw <= w[r].match, "%s %d round %d: match %d after %d", d->file, d->year,
                  r + 1, w[r].match, w[r - 1].last);
        planned += ok;
    }
    CHECK(planned > 300, "%d seasons planned", planned);
}

int main(void)
{
    /* EngFaCup: round 1 (first round proper) replays once, the replay has extra time and penalties; the semi-final
     * and the final are settled on the day. */
    same("FA Cup round 1", 'R', (SeasonCupRound){0, 3, 1, 1, 10});
    same("FA Cup semi-final", 'E', (SeasonCupRound){3, 0, 0, 1, 10});
    /* EngCcCup: the early rounds hold the seeded draw bit 0x400 and 0x200 on top of extra time and penalties; the
     * semi-final is over two legs with the League Cup away goals rule. */
    same("League Cup round 1", 'E', (SeasonCupRound){0x403, 3, 0, 1, 0});
    same("League Cup quarter-final", 'E', (SeasonCupRound){0x203, 0, 0, 1, 0});
    same("League Cup semi-final", 'H', (SeasonCupRound){0x4200, 0x4003, 0, 2, 21});
    /* SpaCup: rounds over two legs with away goals. */
    same("Copa del Rey round 4", 'L', (SeasonCupRound){0, 3, 0, 2, 7});

    /* A change keeps the draw bits. */
    SeasonCupRound r = {0x403, 3, 0, 1, 0};
    CHECK(season_cups_apply('P', &r) && r.first == 0x401 && r.legs == 1 && r.replays == 0, "P on 0x403 gave 0x%x", r.first);
    r = (SeasonCupRound){0x4200, 0x4003, 0, 2, 21};
    CHECK(season_cups_apply('N', &r) && r.first == 0x200 && r.deciding == 7 && r.legs == 2, "N on the League Cup semi-final");
    r = (SeasonCupRound){0, 3, 1, 1, 10};
    CHECK(season_cups_apply('E', &r) && r.first == 3 && r.replays == 0, "E on a replay round");
    r = (SeasonCupRound){3, 0, 0, 1, 10};
    CHECK(season_cups_apply('L', &r) && r.legs == 2 && r.days == 7 && r.first == 0 && r.deciding == 3, "L on a single match");
    r = (SeasonCupRound){0, 3, 0, 2, 14};
    CHECK(season_cups_apply('E', &r) && r.legs == 1 && r.first == 3 && r.days == 14, "E on a two-leg round");
    r = (SeasonCupRound){0x4200, 0x4003, 0, 2, 21};
    CHECK(season_cups_apply('Q', &r) && r.first == 0x200 && r.deciding == 5 && r.legs == 2, "Q on the League Cup semi-final");
    r = (SeasonCupRound){3, 0, 0, 1, 7};
    CHECK(season_cups_apply('S', &r) && r.deciding == 1 && r.replays == 1 && r.first == 0 && r.days == 10, "S on a single match");
    r = (SeasonCupRound){3, 0, 0, 1, 7};
    CHECK(season_cups_apply('R', &r) && r.days == 10 && r.deciding == 3, "R sets the replay days");
    CHECK(!season_cups_apply('.', &r) && !season_cups_apply('x', &r), "a letter that is no type changed a round");

    /* The table: the latest row not later than the season. */
    CHECK(season_cup_row_count > 10, "the table holds %d rows", season_cup_row_count);
    const SeasonCupRow *row0 = season_cups_row("eng_fa_cup", 2015);         /* 0.8.3 G7: the engine row of 156 clubs from 2002/03 (C1-4) */
    CHECK(row0 && row0->season == 2002 && row0->rounds == 9 && !strcmp(row0->types, "........."), "FA Cup 2015 row");
    const SeasonCupRow *row = season_cups_row("eng_fa_cup", 2019);
    CHECK(row && row->season == 2018 && row->rounds == 9 && !strcmp(row->types, "RRRRREEEE"), "FA Cup 2019 row");
    row = season_cups_row("eng_fa_cup", 2099);
    CHECK(row && row->season == 2024 && !strcmp(row->types, "REEEEEEEE"), "FA Cup 2099 row (the rule stays)");
    CHECK(!season_cups_row("eng_no_such_cup", 2020), "a cup that is not in the table has a row");
    /* 0.7.4 slice 24 (C22): the Supercopa is one match from 2018/19; the class's two legs before. */
    CHECK(!season_cups_row("spa_super", 2017), "Supercopa 2017 has a row");
    row = season_cups_row("spa_super", 2018);
    CHECK(row && row->season == 2018 && row->rounds == 1 && !strcmp(row->types, "E") && !season_cup_engine_row(row),
          "Supercopa 2018 row");
    for (int i = 0; i < season_cup_row_count; i++) {
        const SeasonCupRow *x = &season_cup_rows[i];
        CHECK(x->season >= 2002 && (int)strlen(x->types) == x->rounds, "row %d (%s %d) is bad", i, x->file, x->season);
        if (season_cup_engine_row(x)) {
            SeasonCupPhase ph[SEASON_CUP_PHASE_MAX];
            if (season_cup_engine_groups_row(x))
                CHECK(season_cup_phases(x, ph) > (x->groups[0].title ? 0 : 1), "engine row %s %d with groups is not a cup of phases", x->file,
                      x->season);
            else
                CHECK(season_cup_engine_check(x->entry, x->rounds) && season_cup_phases(x, ph) == 1,
                      "engine row %s %d is not a knockout", x->file, x->season);
        }
    }
    engine_checks();
    phase_checks();
    league_checks();
    class_checks();
    if (failures) {
        printf("%d failures\n", failures);
        return 1;
    }
    printf("season cups: all checks pass\n");
    return 0;
}

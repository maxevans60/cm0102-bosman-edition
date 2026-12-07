/* Test of the host part of slice 21c (0.6.0, src/recomp_rt/win/season_cups_more.c): the four-club super cups,
 * with the rules table of the build.
 *
 * Usage: season_cups_more_test <rules.tsv made by tools/seasons/make_rules.py>
 * ctest makes the table first (test season_rules_table). The values come from the rules table parts
 * (docs/research/rules-0.6.0/ita.tsv, spa.tsv, rus-tur.tsv): the Supercoppa Italiana has four clubs from
 * 2023/24 to 2025/26 and two again from 2026/27, the Supercopa de Espana four clubs from 2019/20, with penalties
 * after 90 minutes from 2024/25, the Turkish Super Cup four clubs from 2025/26; the new cups (rus-tur.tsv,
 * nor-fin.tsv, eng.tsv, wal-nir-irl.tsv) and the knockout layout of a new cup. */
#include "season_cups.h"
#include "season_rules.h"

#include <stdio.h>
#include <string.h>

static int failures;

#define CHECK(cond, ...) \
    do { \
        if (!(cond)) { \
            failures++; \
            printf("FAIL line %d: ", __LINE__); \
            printf(__VA_ARGS__); \
            printf("\n"); \
        } \
    } while (0)

static void four_clubs(void)
{
    const SeasonSuperFour *f = season_super_four("ita_super", 2022);
    CHECK(!f, "Supercoppa 2022/23 has two clubs");
    f = season_super_four("ita_super", 2023);
    CHECK(f && f->flags == CUP_PENALTIES, "Supercoppa 2023/24: four clubs, penalties after 90 minutes");
    CHECK(f && f->sf_day == 18 && f->sf_month == 0 && f->sf_year == 1 && f->f_day == 22, "Supercoppa 2023/24 dates");
    f = season_super_four("ita_super", 2025);
    CHECK(f && f->sf_month == 11 && f->sf_year == 0, "Supercoppa 2025/26 in December 2025");
    CHECK(!season_super_four("ita_super", 2026), "Supercoppa 2026/27 has two clubs again");
    CHECK(!season_super_four("spa_super", 2018), "Supercopa 2018/19 has two clubs");
    f = season_super_four("spa_super", 2019);
    CHECK(f && f->flags == (CUP_PENALTIES | CUP_EXTRA_TIME), "Supercopa 2019/20: extra time and penalties");
    f = season_super_four("spa_super", 2024);
    CHECK(f && f->flags == CUP_PENALTIES, "Supercopa 2024/25: penalties after 90 minutes");
    f = season_super_four("spa_super", 2026);
    CHECK(f && f->sf_month == 1, "Supercopa 2026/27 in February 2027");
    /* After the last row of the table the rule stays (Q248). */
    f = season_super_four("spa_super", 2035);
    CHECK(f && f->flags == CUP_PENALTIES, "Supercopa after the table");
    CHECK(!season_super_four("new_tur_super", 2024), "Turkish Super Cup 2024/25 has two clubs");
    CHECK(season_super_four("new_tur_super", 2025) != NULL, "Turkish Super Cup 2025/26 has four clubs");
    CHECK(!season_super_four("fra_super", 2023), "no four-club row for another cup");
}

static void picks(void)
{
    /* league: the league clubs by place (1 first), then cup winner and runner-up. out: the semi-final pairs, league
     * winner v cup runner-up, cup winner v league runner-up. A place a club already holds goes to the next league
     * club (O342). */
    uint32_t out[4];
    const uint32_t lg[6] = {1, 2, 3, 4, 5, 6};
    CHECK(season_super_four_pick(lg, 6, 7, 8, out) && out[0] == 1 && out[1] == 8 && out[2] == 7 && out[3] == 2,
          "four clubs: league winner v cup runner-up, cup winner v league runner-up");
    CHECK(season_super_four_pick(lg, 6, 1, 8, out) && out[1] == 8 && out[2] == 3, "cup winner first: the third");
    CHECK(season_super_four_pick(lg, 6, 2, 8, out) && out[1] == 8 && out[2] == 3, "cup winner second: the third");
    CHECK(season_super_four_pick(lg, 6, 3, 1, out) && out[1] == 4 && out[2] == 3,
          "cup winner third, the champion lost the final: the fourth (gate (a) run 5)");
    CHECK(season_super_four_pick(lg, 6, 1, 2, out) && out[0] == 1 && out[1] == 4 && out[2] == 3 && out[3] == 2,
          "both finalists in the top two: the third and the fourth");
    CHECK(season_super_four_pick(lg, 6, 2, 1, out) && out[1] == 4 && out[2] == 3, "the same, the other way round");
    CHECK(season_super_four_pick(lg, 6, 3, 4, out) && out[1] == 4 && out[2] == 3, "finalists third and fourth");
    CHECK(season_super_four_pick(lg, 6, 7, 0, out) && out[1] == 3 && out[2] == 7, "no cup runner-up: the third");
    CHECK(season_super_four_pick(lg, 6, 7, 7, out) && out[1] == 3 && out[2] == 7, "one cup club twice");
    const uint32_t two[2] = {1, 2};
    CHECK(!season_super_four_pick(two, 2, 1, 2, out), "two league clubs only: the two-club format");
    const uint32_t g[3] = {0, 2, 3};
    CHECK(!season_super_four_pick(g, 3, 4, 5, out), "no league winner");
    for (int a = 1; a <= 8; a++)
        for (int b = 0; b <= 8; b++) {
            if (!season_super_four_pick(lg, 6, (uint32_t)a, (uint32_t)b, out)) continue;
            int distinct = out[0] != out[1] && out[0] != out[2] && out[0] != out[3] && out[1] != out[2] &&
                           out[1] != out[3] && out[2] != out[3];
            CHECK(distinct, "every pick holds four different clubs");
        }
}

static void new_cups(void)
{
    /* The Turkish Super Cup: first held in 2006/07, cancelled in 2011/12 (rus-tur.tsv). */
    CHECK(season_new_cup_held("new_tur_super", 2005) == 0, "Turkish Super Cup 2005/06");
    CHECK(season_new_cup_held("new_tur_super", 2006) == 1, "Turkish Super Cup 2006/07");
    CHECK(season_new_cup_held("new_tur_super", 2011) == 0, "Turkish Super Cup 2011/12");
    CHECK(season_new_cup_held("new_tur_super", 2040) == 1, "Turkish Super Cup after the table (Q248)");
    /* The Russian Super Cup: the edition of March 2003 is in row 2002/03, the edition of July 2012 in row 2012/13. */
    CHECK(season_new_cup_held("new_rus_super", 2002) == 0, "Russian Super Cup 2002");
    CHECK(season_new_cup_held("new_rus_super", 2003) == 1, "Russian Super Cup 2003");
    CHECK(season_new_cup_held("new_rus_super", 2011) == 1, "Russian Super Cup 2011");
    CHECK(season_new_cup_held("new_rus_super", 2012) == 1, "Russian Super Cup 2012");
    const SeasonNewCup *f = season_new_cup("new_rus_super", 2011);
    CHECK(f && f->round[0].month == 2, "Russian Super Cup 2011 in March");
    f = season_new_cup("new_rus_super", 2012);
    CHECK(f && f->round[0].month == 6, "Russian Super Cup 2012 in July");
    /* The Norwegian Super Cup: editions 2009, 2010, 2017 and 2018 (rows 2008/09, 2009/10, 2016/17, 2017/18). */
    CHECK(season_new_cup_held("new_nor_super", 2008) == 0, "Norwegian Super Cup 2008");
    CHECK(season_new_cup_held("new_nor_super", 2009) == 1, "Norwegian Super Cup 2009");
    CHECK(season_new_cup_held("new_nor_super", 2011) == 0, "Norwegian Super Cup 2011");
    CHECK(season_new_cup_held("new_nor_super", 2017) == 1, "Norwegian Super Cup 2017");
    CHECK(season_new_cup_held("new_nor_super", 2018) == 1, "Norwegian Super Cup 2018");
    CHECK(season_new_cup_held("new_nor_super", 2019) == 0, "Norwegian Super Cup 2019");
    CHECK(season_new_cup_next("new_nor_super", 2011) == 2017, "Norwegian Super Cup next from 2011");
    /* The edition that a season's row holds (a start with changing rules off makes that edition). */
    CHECK(season_new_cup_row_edition("new_rus_lge_cup", 2002) == 2003, "Russian Premier League Cup in row 2002/03");
    CHECK(season_new_cup_row_edition("new_rus_super", 2010) == 2011, "Russian Super Cup of March 2011 in row 2010/11");
    CHECK(season_new_cup_row_edition("new_rus_super", 2012) == 2012, "Russian Super Cup of July 2012 in row 2012/13");
    CHECK(season_new_cup_row_edition("new_nor_super", 2008) == 2009, "Norwegian Super Cup of 2009 in row 2008/09");
    CHECK(season_new_cup_row_edition("new_conf_cup", 2007) == 2007, "Conference League Cup in row 2007/08");
    /* The format played (open item 131). Changing rules on: the edition's own (the National League Cup of 2024/25:
     * groups, 0.7.4 slice 24). Off: the rules of the start season stay, so a 2008 game plays the cup of
     * 2008 in every season (the row of 2024 gave rounds of day 0 and the box "Date..cpp 52"). */
    f = season_new_cup_played("new_conf_cup", 2024, 1, 2008);
    CHECK(f && f->clubs == 16, "National League Cup 2024/25, changing rules on: 16 clubs before the guests");
    f = season_new_cup_played("new_conf_cup", 2024, 0, 2008);
    CHECK(f && f->clubs == 0 && f->round[0].day == 22, "Conference League Cup 2024/25 of a 2008 game, rules off");
    f = season_new_cup_played("new_conf_cup", 2040, 0, 2004);
    CHECK(f && f->clubs == 0, "Conference League Cup 2040/41 of a 2004 game, rules off");
    f = season_new_cup_played("new_rus_super", 2012, 0, 2010);
    CHECK(f && f->round[0].month == 2, "Russian Super Cup 2012 of a 2010 game, rules off: in March as in 2011");
    f = season_new_cup_played("new_rus_super", 2012, 1, 2010);
    CHECK(f && f->round[0].month == 6, "Russian Super Cup 2012 of a 2010 game, rules on: in July");
    f = season_new_cup_played("new_all_ireland", 2014, 0, 2010);
    CHECK(f && f->clubs == 12, "All-Ireland cup 2014/15 of a 2010 game, rules off: 12 clubs as in 2010");
    CHECK(season_new_cup_next("new_conf_cup", 2009) == 2024, "Conference League Cup: the next edition after 2008/09");
    CHECK(season_new_cup_next("new_nor_super", 2019) == SEASON_CUPS_NEVER, "Norwegian Super Cup after 2018");
    /* The Russian Premier League Cup: one edition, 2003 (row 2002/03). */
    CHECK(season_new_cup_held("new_rus_lge_cup", 2003) == 1, "Russian Premier League Cup 2003");
    CHECK(season_new_cup_held("new_rus_lge_cup", 2004) == 0, "Russian Premier League Cup 2004");
    f = season_new_cup("new_rus_lge_cup", 2003);
    CHECK(f && f->round[0].legs == 2 && f->round[1].legs == 2, "Russian Premier League Cup: two legs");
    /* The Conference League Cup: 2004/05, 2007/08 and 2008/09; the National League Cup from 2024/25. */
    CHECK(season_new_cup_held("new_conf_cup", 2004) == 1, "Conference League Cup 2004/05");
    CHECK(season_new_cup_held("new_conf_cup", 2005) == 0, "Conference League Cup 2005/06");
    CHECK(season_new_cup_held("new_conf_cup", 2008) == 1, "Conference League Cup 2008/09");
    CHECK(season_new_cup_held("new_conf_cup", 2024) == 1, "National League Cup 2024/25");
    /* The All-Ireland cup: the knockout seasons 2010/11 to 2013/14 (12 clubs, then 8). */
    CHECK(season_new_cup_held("new_all_ireland", 2010) == 1, "Setanta Cup 2010/11");
    CHECK(season_new_cup_held("new_all_ireland", 2014) == 0, "Setanta Cup 2014/15");
    f = season_new_cup("new_all_ireland", 2013);
    CHECK(f && f->clubs == 8 && f->extra == NEW_CUP_PAIRED, "Setanta Cup 2013/14: 8 clubs, paired first round");
    CHECK(season_new_cup_held("unknown_cup", 2010) == -1, "no row");
}

static void layouts(void)
{
    int ties0 = 0, rounds = 0;
    CHECK(season_new_cup_layout(16, &ties0, &rounds) && ties0 == 8 && rounds == 4, "16 clubs: 4 rounds");
    CHECK(season_new_cup_layout(12, &ties0, &rounds) && ties0 == 4 && rounds == 4, "12 clubs: 4 ties, 4 byes");
    CHECK(season_new_cup_layout(22, &ties0, &rounds) && ties0 == 6 && rounds == 5, "22 clubs: 6 ties, 10 byes");
    CHECK(season_new_cup_layout(2, &ties0, &rounds) && ties0 == 1 && rounds == 1, "2 clubs: the final");
    CHECK(!season_new_cup_layout(1, &ties0, &rounds), "1 club");
    CHECK(season_new_cup_round_code(5, 0) == 10 && season_new_cup_round_code(5, 1) == 20 &&
          season_new_cup_round_code(5, 2) == 120 && season_new_cup_round_code(5, 4) == 150, "round codes");
}

static void groups(void)
{
    const SeasonCupGroups *g = season_cup_groups("sco_lge_cup", 2015);
    CHECK(!g, "Scottish League Cup 2015/16 has no groups");
    g = season_cup_groups("sco_lge_cup", 2016);
    CHECK(g && g->groups == 8 && g->ko_clubs == 16 && g->byes == 1 && g->base_rounds == 0,
          "Scottish League Cup 2016/17");
    CHECK(season_cup_groups("sco_lge_cup", 2030) == season_cup_groups("sco_lge_cup", 2022), "Scottish League Cup after the table");
    /* 0.7.4 slice 23: the cup engine plays the Turkish Cup groups of 2005/06 to 2010/11 and 2024/25 to 2025/26. */
    CHECK(!season_cup_groups("tur_cup", 2005) && !season_cup_groups("tur_cup", 2010), "Turkish Cup 2005/06 groups here");
    CHECK(!season_cup_groups("tur_cup", 2011), "Turkish Cup 2011/12 has no groups");
    g = season_cup_groups("tur_cup", 2012);
    CHECK(g && g->base_rounds == 4 && g->groups == 2 && g->meetings == 2 && g->ko_clubs == 4, "Turkish Cup 2012/13");
    g = season_cup_groups("tur_cup", 2014);
    CHECK(g && g->base_rounds == 2 && g->groups == 8 && g->ko_clubs == 16, "Turkish Cup 2014/15");
    CHECK(!season_cup_groups("tur_cup", 2017), "Turkish Cup 2017/18 has no groups");
    CHECK(!season_cup_groups("tur_cup", 2024), "Turkish Cup 2024/25 groups here");
    CHECK(!season_cup_groups("tur_cup", 2026), "Turkish Cup 2026/27 has no groups");
    g = season_cup_groups("eng_auto_cup", 2016);
    CHECK(g && g->groups == 16 && g->per_group == 2 && g->ko_clubs == 32, "EFL Trophy 2016/17");
    /* Every format: the knockout is a power of 2 that its rounds hold, the group days are in order. */
    const char *files[] = {"sco_lge_cup", "eng_auto_cup", "tur_cup", "test_eng_cc_cup", "new_all_ireland"};
    for (int f = 0; f < 5; f++)
        for (int y = 2001; y <= 2027; y++) {
            g = season_cup_groups(files[f], y);
            if (!g) continue;
            int ties0 = 0, rounds = 0;
            CHECK(season_new_cup_layout(g->ko_clubs, &ties0, &rounds) && 2 * ties0 == g->ko_clubs && rounds <= 5 &&
                  g->ko[rounds - 1].day > 0, "%s %d: knockout of %d clubs", files[f], y, g->ko_clubs);
            for (int r = 0; r + 1 < rounds; r++) {
                const SeasonNewRound *a = &g->ko[rounds - 1 - r], *b = &g->ko[rounds - 2 - r];
                CHECK(a->year * 400 + a->month * 31 + a->day < b->year * 400 + b->month * 31 + b->day,
                      "%s %d: knockout round %d after round %d", files[f], y, r, r + 1);
            }
            for (int d = 0; d + 1 < 10 && g->days[d + 1][0]; d++)
                CHECK(g->days[d][2] * 400 + g->days[d][1] * 31 + g->days[d][0] <
                      g->days[d + 1][2] * 400 + g->days[d + 1][1] * 31 + g->days[d + 1][0],
                      "%s %d: group day %d", files[f], y, d);
        }
    int sizes[16];
    CHECK(season_cup_group_sizes(36, 8, sizes) && sizes[0] == 5 && sizes[3] == 5 && sizes[4] == 4 && sizes[7] == 4,
          "36 clubs in 8 groups: four of 5, four of 4");
    CHECK(season_cup_group_sizes(48, 16, sizes) && sizes[15] == 3, "48 clubs in 16 groups of 3");
    CHECK(!season_cup_group_sizes(15, 8, sizes), "fewer than 2 clubs a group");
    CHECK(season_cup_group_days(5, 1) == 5 && season_cup_group_days(4, 1) == 3 && season_cup_group_days(4, 2) == 6 &&
          season_cup_group_days(3, 1) == 3, "group days");
}

/* Item 145: the All-Ireland cup (the Setanta Cup) in every edition from its first, of 2005 (row 2004/05), to the
 * knockout of 2010/11 (docs/research/2026-11-05-setanta-cup.md). For each edition: held or not, the clubs (count and
 * the rule of each league), the groups (count, sizes, meetings, who goes through, the mix of the leagues), the
 * knockout and the dates of the first group match day, the draw and the final. */
static void setanta(void)
{
    static const struct {
        int edition, held, clubs, picks0, picks1, extra, groups, size0, per_group, ko, nation_pots;
        int day0, month0, year0, draw_day, draw_month, final_day, final_month;
    } want[] = {
        {2004, 1, 6, 2, 2, NEW_CUP_CUP_WINNERS, 2, 3, 1, 2, 0, 15, 2, 1, 13, 11, 21, 4},
        {2005, 1, 8, 4, 4, 0, 2, 4, 2, 4, 1, 20, 1, 1, 12, 11, 22, 3},
        {2006, 1, 8, 4, 4, 0, 2, 4, 2, 4, 1, 26, 1, 1, 7, 11, 12, 4},
        {2007, 1, 8, 4, 4, 0, 2, 4, 2, 4, 1, 26, 1, 1, 17, 0, 10, 4},
        {2008, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {2009, 1, 9, 4, 4, NEW_CUP_HOLDERS, 3, 3, 1, 4, 0, 29, 7, 0, 28, 6, 15, 4},
        {2010, 1, 12, 0, 0, NEW_CUP_PAIRED, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 21, 4},
    };
    for (size_t i = 0; i < sizeof want / sizeof want[0]; i++) {
        int e = want[i].edition;
        CHECK(season_new_cup_held("new_all_ireland", e) == want[i].held, "Setanta Cup %d/%02d held %d", e,
              (e + 1) % 100, want[i].held);
        const SeasonCupGroups *g = season_cup_groups("new_all_ireland", e);
        if (!want[i].held) {
            CHECK(!g, "Setanta Cup %d/%02d: no groups", e, (e + 1) % 100);
            continue;
        }
        const SeasonNewCup *f = season_new_cup("new_all_ireland", e);
        CHECK(f && f->clubs == want[i].clubs && f->picks[0] == want[i].picks0 && f->picks[1] == want[i].picks1 &&
                  f->extra == want[i].extra,
              "Setanta Cup %d/%02d: %d clubs by the rule of the edition", e, (e + 1) % 100, want[i].clubs);
        CHECK(f && f->round[0].day == want[i].final_day && f->round[0].month == want[i].final_month &&
                  f->round[0].year == 1 && f->round[0].legs == 1,
              "Setanta Cup %d/%02d: the final", e, (e + 1) % 100);
        if (!want[i].groups) {
            CHECK(!g, "Setanta Cup %d/%02d: a knockout, no groups", e, (e + 1) % 100);
            continue;
        }
        int sizes[16] = {0};
        CHECK(g && g->groups == want[i].groups && g->base_rounds == 0 && g->meetings == 2 &&
                  g->per_group == want[i].per_group && g->byes == 0 && g->ko_clubs == want[i].ko &&
                  g->nation_pots == want[i].nation_pots,
              "Setanta Cup %d/%02d: %d groups, home and away, %d through, a knockout of %d", e, (e + 1) % 100,
              want[i].groups, want[i].per_group, want[i].ko);
        if (!g) continue;
        CHECK(season_cup_group_sizes(want[i].clubs, g->groups, sizes) && sizes[0] == want[i].size0 &&
                  sizes[g->groups - 1] == want[i].size0,
              "Setanta Cup %d/%02d: groups of %d", e, (e + 1) % 100, want[i].size0);
        int days = season_cup_group_days(want[i].size0, g->meetings);
        CHECK(days == 6 && g->days[days - 1][0] > 0 && (days == 10 || g->days[days][0] == 0),
              "Setanta Cup %d/%02d: 6 group match days", e, (e + 1) % 100);
        CHECK(g->days[0][0] == want[i].day0 && g->days[0][1] == want[i].month0 && g->days[0][2] == want[i].year0,
              "Setanta Cup %d/%02d: the first group match day", e, (e + 1) % 100);
        CHECK(g->draw[0] == want[i].draw_day && g->draw[1] == want[i].draw_month,
              "Setanta Cup %d/%02d: the draw", e, (e + 1) % 100);
        /* The draw comes before the first group match day, the last group match day before the knockout. */
        CHECK(g->draw[2] * 400 + g->draw[1] * 31 + g->draw[0] < g->days[0][2] * 400 + g->days[0][1] * 31 + g->days[0][0],
              "Setanta Cup %d/%02d: draw before the groups", e, (e + 1) % 100);
        int ties0 = 0, rounds = 0;
        CHECK(season_new_cup_layout(g->ko_clubs, &ties0, &rounds) &&
                  g->ko[rounds - 1].year * 400 + g->ko[rounds - 1].month * 31 + g->ko[rounds - 1].day >
                      g->days[days - 1][2] * 400 + g->days[days - 1][1] * 31 + g->days[days - 1][0],
              "Setanta Cup %d/%02d: the knockout after the groups", e, (e + 1) % 100);
        CHECK(g->ko[0].day == want[i].final_day && g->ko[0].month == want[i].final_month,
              "Setanta Cup %d/%02d: the final of the knockout stage", e, (e + 1) % 100);
    }
    /* The late start on 20 June (season_new_cups_day): only that day, only when the entry has another day, only for
     * an edition behind the year that the game plays. */
    CHECK(season_new_cup_late(170, 50, 2004, 2005, 1), "late start: 20 June 2005, edition 2004, entry on 20 February");
    CHECK(!season_new_cup_late(171, 50, 2004, 2005, 1), "late start: not on 21 June");
    CHECK(!season_new_cup_late(170, 170, 2004, 2005, 1), "late start: not when the entry's own day is 20 June");
    CHECK(!season_new_cup_late(170, 50, 2005, 2005, 1), "late start: not when the edition is the year (started)");
    CHECK(!season_new_cup_late(170, 50, 2007, 2008, 0), "late start: not in a season without the cup (2008)");
    /* Each final of the rows is before 20 June of the year after its edition, and the first date of the next
     * edition (its draw, its first group day or its first round) is after that 20 June: the late start never meets a
     * running edition or past dates. Dates as month (0 to 11) x 31 + day, years after the edition year. */
    const int late = 5 * 31 + 20;
    for (int e = 2004; e <= 2013; e++) {
        const SeasonNewCup *f = season_new_cup("new_all_ireland", e);
        const SeasonCupGroups *gr = season_cup_groups("new_all_ireland", e);
        if (season_new_cup_held("new_all_ireland", e) == 1 && f) {
            const SeasonNewRound *fin = gr ? &gr->ko[0] : &f->round[0];
            CHECK(fin->year == 1 && fin->month * 31 + fin->day < late, "Setanta Cup %d/%02d: the final before 20 June",
                  e, (e + 1) % 100);
        }
        int n = e + 1;
        const SeasonNewCup *fn = season_new_cup("new_all_ireland", n);
        const SeasonCupGroups *gn = season_cup_groups("new_all_ireland", n);
        if (season_new_cup_held("new_all_ireland", n) != 1 || !fn) continue;
        int y, m, d;
        if (gn && gn->draw[0] > 0) y = gn->draw[2], m = gn->draw[1], d = gn->draw[0];
        else if (gn) y = gn->days[0][2], m = gn->days[0][1], d = gn->days[0][0];
        else {
            int r = 4;
            while (r > 0 && fn->round[r].day == 0) r--;
            y = fn->round[r].year, m = fn->round[r].month, d = fn->round[r].day;
        }
        CHECK(y >= 1 || m * 31 + d > late, "Setanta Cup %d/%02d: the first date after 20 June %d", n, (n + 1) % 100, n);
    }
    /* 2009/10: two-legged semi-finals, 14 days apart. */
    const SeasonCupGroups *g = season_cup_groups("new_all_ireland", 2009);
    CHECK(g && g->ko[1].legs == 2 && g->ko[1].gap == 14 && g->ko[1].day == 3 && g->ko[1].month == 3,
          "Setanta Cup 2009/10: two-legged semi-finals from 3 April 2010");
    /* With changing rules off, a 2006 game plays the 2006/07 format every season, also 2010/11 (open item 131). */
    const SeasonNewCup *f = season_new_cup_played("new_all_ireland", 2010, 0, 2006);
    CHECK(f && f->clubs == 8, "Setanta Cup 2010/11 of a 2006 game, rules off: 8 clubs as in 2006/07");
    CHECK(season_new_cup_next("new_all_ireland", 2008) == 2009, "Setanta Cup: next edition after 2008/09");
}

/* 0.7.4 slice 25: the super cups of the items O03, O07, O08, O09, O12, O13 and O14. */
static void super_cups(void)
{
    /* Held by edition (the rows of each cup; docs/research/2026-12-02-super-cups.md). */
    CHECK(season_new_cup_held("new_ger_super", 2007) == 0, "DFL-Supercup 2007/08: not held");
    CHECK(season_new_cup_held("new_ger_super", 2008) == 1, "DFL-Supercup 2008 (T-Home Supercup)");
    CHECK(season_new_cup_held("new_ger_super", 2027) == 1, "DFL-Supercup 2027");
    CHECK(season_new_cup_held("new_bra_super", 2019) == 0, "Supercopa do Brasil 2019: not held");
    CHECK(season_new_cup_held("new_bra_super", 2020) == 1, "Supercopa do Brasil 2020 in row 2019/20");
    CHECK(season_new_cup_row_edition("new_bra_super", 2026) == 2027, "Supercopa do Brasil of 24 January 2027 in row 2026/27");
    CHECK(season_new_cup_held("new_swe_super", 2006) == 0, "Svenska Supercupen 2006: not held");
    CHECK(season_new_cup_held("new_swe_super", 2007) == 1, "Svenska Supercupen 2007 in row 2006/07");
    CHECK(season_new_cup_held("new_swe_super", 2015) == 1, "Svenska Supercupen 2015 in row 2014/15");
    CHECK(season_new_cup_held("new_swe_super", 2016) == 0, "Svenska Supercupen 2016: not held");
    CHECK(season_new_cup_held("new_cro_super", 2001) == 0, "Croatian Super Cup 2001: not played (no agreed rules)");
    CHECK(season_new_cup_held("new_cro_super", 2002) == 1, "Croatian Super Cup 2002");
    CHECK(season_new_cup_held("new_cro_super", 2019) == 1, "Croatian Super Cup 2019");
    CHECK(season_new_cup_held("new_cro_super", 2020) == 0, "Croatian Super Cup 2020: postponed, not played");
    CHECK(season_new_cup_held("new_cro_super", 2021) == 1, "Croatian Super Cup 2021 (played unless a double)");
    CHECK(season_new_cup_held("new_den_super", 2002) == 1, "Danish Super Cup 2002");
    CHECK(season_new_cup_held("new_den_super", 2003) == 0, "Danish Super Cup 2003: not held");
    CHECK(season_new_cup_held("new_den_super", 2004) == 1, "Danish Super Cup 2004");
    CHECK(season_new_cup_held("new_den_super", 2005) == 0, "Danish Super Cup 2005: not held");
    CHECK(season_new_cup_next("new_den_super", 2005) == SEASON_CUPS_NEVER, "Danish Super Cup: no edition after 2004");
    CHECK(season_new_cup_held("new_ita_c2_super", 2004) == 0, "Supercoppa di Serie C2 2004/05: not held");
    CHECK(season_new_cup_held("new_ita_c2_super", 2005) == 1, "Supercoppa di Serie C2 2005/06");
    CHECK(season_new_cup_held("new_ita_c2_super", 2013) == 1, "Supercoppa di Lega di Seconda Divisione 2013/14");
    CHECK(season_new_cup_held("new_ita_c2_super", 2014) == 0, "Supercoppa di Seconda Divisione 2014/15: not held");
    CHECK(season_new_cup_held("new_arg_super", 2010) == 0, "Supercopa Argentina 2010/11: not held");
    CHECK(season_new_cup_held("new_arg_super", 2011) == 1, "Supercopa Argentina 2011/12");
    CHECK(season_new_cup_held("new_arg_super", 2019) == 0, "Supercopa Argentina 2019/20: not held");
    CHECK(season_new_cup_held("new_arg_super", 2021) == 1, "Supercopa Argentina 2021/22");
    CHECK(season_new_cup_held("new_arg_trofeo", 2017) == 0, "Trofeo de Campeones 2017/18: not held");
    CHECK(season_new_cup_held("new_arg_trofeo", 2018) == 1, "Trofeo de Campeones de la Superliga 2018/19");
    CHECK(season_new_cup_held("new_arg_trofeo", 2019) == 0, "Trofeo de Campeones 2019/20: the final was never played");
    CHECK(season_new_cup_held("new_arg_trofeo", 2020) == 1, "Trofeo de Campeones 2020/21");
    CHECK(season_new_cup_held("new_arg_intl", 2020) == 0, "Supercopa Internacional 2020/21: not held");
    CHECK(season_new_cup_held("new_arg_intl", 2021) == 1, "Supercopa Internacional 2021/22");
    /* The formats: one match, the T-Home Supercup and the Danish Super Cup give the cup runner-up on a double, the
     * Croatian Super Cup is not played; the Serie C2 triangular is one group of 3 with no knockout, then two legs. */
    const SeasonNewCup *f = season_new_cup("new_ger_super", 2008);
    CHECK(f && f->clubs == 2 && (f->extra & NEW_CUP_DOUBLE_CUP_RU), "T-Home Supercup 2008: cup runner-up on a double");
    f = season_new_cup("new_ger_super", 2010);
    CHECK(f && !(f->extra & (NEW_CUP_DOUBLE_CUP_RU | NEW_CUP_DOUBLE_NOT_PLAYED)) && f->round[0].flags == CUP_PENALTIES,
          "DFL-Supercup 2010: league runner-up on a double, penalties after 90 minutes");
    /* Slice 7b: the home sides, the golden goal of 2002 and the real dates. */
    f = season_new_cup("new_ger_super", 2010);
    CHECK(f && (f->extra & NEW_CUP_NEUTRAL), "DFL-Supercup 2010: at Augsburg");
    f = season_new_cup("new_ger_super", 2023);
    CHECK(f && (f->extra & NEW_CUP_HOME_FIRST), "DFL-Supercup 2023: at the champion");
    f = season_new_cup("new_ger_super", 2025);
    CHECK(f && (f->extra & NEW_CUP_HOME_SECOND), "DFL-Supercup 2025: at the cup winner");
    for (int e = 2007; e <= 2015; e++) {
        f = season_new_cup("new_swe_super", e);
        CHECK(f && (f->extra & NEW_CUP_HOME_FIRST), "Svenska Supercupen %d: at the champion", e);
    }
    f = season_new_cup("new_cro_super", 2002);
    CHECK(f && f->round[0].flags == 0x83, "Croatian Super Cup 2002: golden goal");
    f = season_new_cup("new_cro_super", 2003);
    CHECK(f && f->round[0].flags == 0x03, "Croatian Super Cup 2003: no golden goal");
    f = season_new_cup("new_cro_super", 2014);
    CHECK(f && (f->extra & NEW_CUP_HOME_SECOND), "Croatian Super Cup 2014: at the cup winner");
    f = season_new_cup("new_bra_super", 2021);
    CHECK(f && f->round[0].day == 11 && f->round[0].month == 3, "Supercopa do Brasil: 11 April 2021");
    f = season_new_cup("new_ita_c2_super", 2012);
    CHECK(f && f->round[0].day == 19 && f->round[0].month == 4 && f->round[0].gap == 6, "19 and 25 May 2013");
    f = season_new_cup("new_cro_super", 2023);
    CHECK(f && (f->extra & NEW_CUP_DOUBLE_NOT_PLAYED), "Croatian Super Cup 2023: not played on a double");
    const SeasonCupGroups *g = season_cup_groups("new_ita_c2_super", 2008);
    CHECK(g && g->groups == 1 && g->ko_clubs == 1 && g->meetings == 1 && season_cup_group_days(3, 1) == 3,
          "Supercoppa di Serie C2 2008/09: one group of 3, each pair once, no knockout");
    CHECK(!season_cup_groups("new_ita_c2_super", 2011), "Supercoppa di Seconda Divisione 2011/12: no group");
    f = season_new_cup("new_ita_c2_super", 2012);
    CHECK(f && f->clubs == 2 && f->round[0].legs == 2, "Supercoppa di Seconda Divisione 2012/13: two legs");
    /* Every round of these rows has a date (a day 0 gives the box Date..cpp 52, open item 131). */
    static const char *const files[] = {"new_ger_super", "new_bra_super", "new_swe_super", "new_cro_super",
                                        "new_den_super", "new_ita_c2_super", "new_arg_super", "new_arg_trofeo",
                                        "new_arg_intl"};
    for (size_t i = 0; i < sizeof files / sizeof files[0]; i++)
        for (int e = 2001; e <= 2030; e++) {
            f = season_new_cup(files[i], e);
            if (!f || f->clubs < 0 || season_new_cup_held(files[i], e) != 1) continue;
            int rounds = f->clubs == 3 ? 2 : 1;
            for (int r = 0; r < rounds; r++)
                CHECK(f->round[r].day >= 1 && f->round[r].day <= 31 && f->round[r].month >= 0 && f->round[r].month <= 11,
                      "%s: a round with no date", files[i]);
        }
    /* The names kind finds a def's rows by nation and comp with no comp_file test (season_comps.c table_name): every
     * row of these pairs must be a row of the new cup (a Svenska Supercupen with comp "cup" took the name of the
     * Svenska Cupen). */
    static const char *const pairs[][2] = {
        {"Germany", "Supercup"}, {"Brazil", "Supercopa do Brasil"}, {"Sweden", "super cup"}, {"Croatia", "super cup"},
        {"Denmark", "super cup"}, {"Italy", "Supercoppa di Lega di Seconda Divisione"},
        {"Argentina", "Supercopa Argentina"}, {"Argentina", "Trofeo de Campeones"},
        {"Argentina", "Supercopa Internacional"}};
    for (size_t p = 0; p < sizeof pairs / sizeof pairs[0]; p++) {
        int rows = 0;
        for (int i = 0; i < season_rules_count(); i++) {
            const SeasonRule *r = season_rules_row(i);
            if (strcmp(r->nation, pairs[p][0]) || strcmp(r->comp, pairs[p][1])) continue;
            rows++;
            CHECK(!strcmp(r->comp_file, "new"), "%s %s: a row of another file (%s)", pairs[p][0], pairs[p][1],
                  r->comp_file);
        }
        CHECK(rows >= 9, "%s %s: %d rows", pairs[p][0], pairs[p][1], rows);
    }
    /* The pick of two clubs (season_super_two_pick). */
    uint32_t out[2] = {0, 0};
    CHECK(season_super_two_pick(1, 2, 3, 4, 0, out) == 2 && out[0] == 1 && out[1] == 3, "champion v cup winner");
    CHECK(season_super_two_pick(1, 2, 1, 4, 0, out) == 2 && out[1] == 2, "a double: the league runner-up");
    CHECK(season_super_two_pick(1, 2, 1, 4, NEW_CUP_DOUBLE_CUP_RU, out) == 2 && out[1] == 4,
          "a double with the cup runner-up rule");
    CHECK(season_super_two_pick(1, 2, 1, 0, NEW_CUP_DOUBLE_CUP_RU, out) == 2 && out[1] == 2,
          "a double with no cup runner-up: the league runner-up");
    CHECK(season_super_two_pick(1, 2, 1, 4, NEW_CUP_DOUBLE_NOT_PLAYED, out) == 0, "a double: not played");
    CHECK(season_super_two_pick(1, 2, 0, 0, 0, out) == 2 && out[1] == 2, "no cup winner in the game: the league runner-up");
    CHECK(season_super_two_pick(0, 2, 3, 4, 0, out) == 0, "no champion: not played");
    CHECK(season_super_two_pick(1, 0, 0, 0, 0, out) == 0, "no second club: not played");

    /* F376: the before hook's pick goes to the picker of the same cup and edition, once. The 2010 format run saved
     * on 29 January 2014 with no team list on the Supercopa Argentina 2013: the before hook found two clubs, the
     * picker after it none ("no second club"), and the save stopped at Cup..cpp 5246. */
    SeasonSuperKept kept = {0};
    uint32_t two[2] = {0x71ced938u, 0x71d99a29u}, got[32] = {0};
    season_super_keep(&kept, 0x7a539100u, 2013, two, 2);
    CHECK(season_super_take(&kept, 0x7a5391a0u, 2013, got) == -1, "another cup takes nothing");
    CHECK(season_super_take(&kept, 0x7a539100u, 2013, got) == 2 && got[0] == two[0] && got[1] == two[1],
          "the picker takes the before hook's two clubs");
    CHECK(season_super_take(&kept, 0x7a539100u, 2013, got) == -1, "a kept pick is taken once");
    season_super_keep(&kept, 0x7a539100u, 2013, two, 2);
    CHECK(season_super_take(&kept, 0x7a539100u, 2014, got) == -1, "another edition takes nothing");
    CHECK(season_super_take(&kept, 0x7a539100u, 2013, got) == -1, "and clears the kept pick");
}

int main(int argc, char **argv)
{
    if (argc != 3) {
        fprintf(stderr, "usage: season_cups_more_test <rules.tsv> <eng-academy.tsv>\n");
        return 2;
    }
    if (season_rules_load(argv[1]) <= 0) {
        fprintf(stderr, "cannot read %s\n", argv[1]);
        return 2;
    }
    four_clubs();
    picks();
    new_cups();
    layouts();
    groups();
    setanta();
    super_cups();
    /* 0.7.4 slice 24 (C18): the academy sides of the EFL Trophy. */
    const char *side[16];
    CHECK(season_academy_clubs(2015, side) == 0 && season_academy_clubs(2016, side) == 16, "academy sides from 2016/17");
    CHECK(season_academy_clubs(2030, side) == 16, "the last season's sides stay");
    CHECK(season_academy_side("Chelsea Reserves", "Chelsea") && season_academy_side("Chelsea FC U21", "Chelsea") &&
          season_academy_side("Brighton & Hove Albion U23", "Brighton & Hove Albion"), "second teams by name");
    CHECK(!season_academy_side("Chelsea", "Chelsea") && !season_academy_side("Chelsea Ladies", "Chelsea") &&
          !season_academy_side("Manchester United U21", "Manchester City"), "other clubs");
    CHECK(season_academy_side("Southampton FC B", "Southampton") && season_academy_side("Sunderland AFC U21", "Sunderland") &&
          !season_academy_side("Southampton FC", "Southampton") && !season_academy_side("Sunderland AFC", "Sunderland"),
          "a B team and an AFC");
    /* Every side of the list that a database holds (db_club) is found by its club. */
    FILE *list = fopen(argv[2], "r");
    int sides = 0;
    char line[512];
    CHECK(list != NULL, "no %s", argv[2]);
    while (list && fgets(line, sizeof line, list)) {
        char *col[7], *at = line;
        int k = 0;
        for (; k < 7 && at; k++) {
            col[k] = at;
            at = strchr(at, '\t');
            if (at) *at++ = 0;
        }
        if (k < 6 || !strcmp(col[0], "season") || !*col[5] || !*col[4]) continue;
        const char *side_name = col[5];
        CHECK(season_academy_side(side_name, col[2]), "%s %s: %s is not found for %s", col[0], col[1], side_name, col[2]);
        sides++;
    }
    if (list) fclose(list);
    CHECK(sides > 100, "%d sides in the list", sides);
    /* 0.7.4 slice 24 (C17 to C19): the groups with penalties, the guests and the regions. */
    const SeasonCupGroups *g = season_cup_groups("sco_lge_cup", 2021);
    CHECK(g && g->pens && g->regions && g->bye_seeds && g->plain_order && !g->guests, "Scottish League Cup 2021");
    g = season_cup_groups("sco_lge_cup", 2022);
    CHECK(g && g->pens && !g->regions && g->days[0][0] == 9, "Scottish League Cup 2022: no regions");
    g = season_cup_groups("eng_auto_cup", 2016);
    CHECK(g && g->pens && g->guests == 1 && g->regions && g->ko_regions == 1, "EFL Trophy 2016");
    g = season_cup_groups("eng_auto_cup", 2022);
    CHECK(g && g->ko_regions == 2, "EFL Trophy 2022: a regional last 16");
    g = season_cup_groups("eng_auto_cup", 2023);
    CHECK(g && g->ko_regions == 3, "EFL Trophy 2023: regional quarter-finals");
    CHECK(!season_cup_groups("new_conf_cup", 2008), "Conference League Cup 2008: a knockout");
    g = season_cup_groups("new_conf_cup", 2024);
    CHECK(g && g->groups == 4 && g->guests == 2 && g->ko_clubs == 8 && g->draw[0] == 19, "National League Cup 2024");
    CHECK(season_nlc_academy_clubs(2023, side) == 0 && season_nlc_academy_clubs(2025, side) == 16 &&
          !strcmp(side[2], "Burnley"), "National League Cup sides");
    for (int kind = 0; kind <= 2; kind++) {
        int8_t h[16], a[16];
        int days = 0, m = season_cup_guest_matches(kind, h, a, &days), hosts = kind == 1 ? 3 : 4, n = kind == 1 ? 4 : 8;
        CHECK(m == (kind == 0 ? 0 : kind == 1 ? 6 : 16), "guests %d: %d matches", kind, m);
        int met[8][8] = {{0}}, plays[8] = {0};
        for (int i = 0; i < m; i++) {
            CHECK(h[i] < hosts, "guests %d: a guest at home", kind);
            met[h[i]][a[i]]++, met[a[i]][h[i]]++, plays[h[i]]++, plays[a[i]]++;
        }
        for (int d = 0; m && d < days; d++) {
            int day[8] = {0};
            for (int i = d * m / days; i < (d + 1) * m / days; i++) day[h[i]]++, day[a[i]]++;
            for (int c = 0; c < n; c++) CHECK(day[c] == 1, "guests %d, day %d: club %d plays %d", kind, d, c, day[c]);
        }
        for (int x = 0; m && x < n; x++)
            for (int y = 0; y < n; y++)
                CHECK(met[x][y] == (x != y && (kind == 1 || (x < 4) != (y < 4))), "guests %d: %d and %d meet %d", kind, x, y, met[x][y]);
    }
    if (failures) printf("%d failures\n", failures);
    else printf("season_cups_more: all checks passed\n");
    return failures ? 1 : 0;
}

/* The plans of Portugal's third tier after its series (0.7.4 slices 12 and 12b): season_por_third_plan.c. The first
 * argument is the rules table of Portugal (docs/research/rules-0.6.0/por.tsv): each por_second_b row must give its
 * season's form, so a row whose text changes shows here first. */
#include "season_por_third_plan.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failed;

static void same(const char *what, int got, int want)
{
    if (got == want) return;
    fprintf(stderr, "FAIL %s: got %d, want %d\n", what, got, want);
    failed = 1;
}

/* The form of each season of the rows (the start year), as the spec's items give them. */
static PorForm want_form(int season)
{
    if (season <= 2003) return POR_PLAYOUT3;            /* P24 */
    if (season == 2004 || season == 2012) return POR_NONE;     /* P25 (accepted: outside the game); no item */
    if (season <= 2006) return POR_KO4;                 /* S13 */
    if (season == 2007) return POR_GROUPS_KO4;          /* S12 */
    if (season == 2008) return POR_GROUPS_KO4_ONE;      /* S12 */
    if (season <= 2011) return POR_GROUP3;              /* S13 */
    if (season <= 2014) return POR_GROUPS_TIE;          /* S12 */
    if (season == 2015) return POR_GROUPS_TIE2;         /* S12 */
    if (season == 2016) return POR_GROUPS_CROSS;        /* S12, P22 */
    if (season <= 2018) return POR_KO8;                 /* S13 */
    if (season == 2019) return POR_BEST2;               /* S13 under L22 */
    if (season == 2020) return POR_GROUPS2;             /* S13 */
    if (season <= 2022) return POR_LIGA3_TWO;           /* S12, P23 */
    return POR_LIGA3_ONE;                               /* S12, P23 */
}

/* The column of a tab-separated line (0 first), copied to out. */
static void column(const char *line, int col, char *out, size_t n)
{
    const char *p = line;
    for (int c = 0; c < col && p; c++) {
        p = strchr(p, '\t');
        if (p) p++;
    }
    size_t k = 0;
    while (p && *p && *p != '\t' && *p != '\n' && *p != '\r' && k + 1 < n) out[k++] = *p++;
    out[k] = 0;
}

static int rows_of_table(const char *path)
{
    FILE *f = fopen(path, "r");
    if (!f) {
        fprintf(stderr, "FAIL cannot read %s\n", path);
        failed = 1;
        return 0;
    }
    static char line[16384];
    char head[256], file[64], season[16], playoffs[4096], split[1024], up[1024];
    int pc = -1, sc = -1, fc = -1, yc = -1, uc = -1, rows = 0;
    if (!fgets(line, sizeof line, f)) {
        fclose(f);
        return 0;
    }
    for (int c = 0; c < 40; c++) {
        column(line, c, head, sizeof head);
        if (!strcmp(head, "playoffs")) pc = c;
        if (!strcmp(head, "split")) sc = c;
        if (!strcmp(head, "comp_file")) fc = c;
        if (!strcmp(head, "season")) yc = c;
        if (!strcmp(head, "up")) uc = c;
    }
    while (fgets(line, sizeof line, f)) {
        column(line, fc, file, sizeof file);
        if (strcmp(file, "por_second_b")) continue;
        column(line, yc, season, sizeof season);
        column(line, pc, playoffs, sizeof playoffs);
        column(line, sc, split, sizeof split);
        column(line, uc, up, sizeof up);
        int y = atoi(season);
        char what[64];
        snprintf(what, sizeof what, "row por_second_b %d", y);
        same(what, (int)season_por_third_form(y, playoffs, split, up), (int)want_form(y));
        rows++;
    }
    fclose(f);
    return rows;
}

static int list4(const int *v) { return v[0] * 1000 + v[1] * 100 + v[2] * 10 + v[3]; }

int main(int argc, char **argv)
{
    /* The rows of the table: 2001/02 to 2027/28. */
    if (argc > 1) same("por_second_b rows", rows_of_table(argv[1]), 27);

    /* A changed text plays no second stage. */
    same("changed text", (int)season_por_third_form(2024, "3rd plays the 16th", "x", ""), (int)POR_NONE);
    same("no text", (int)season_por_third_form(2010, NULL, NULL, NULL), (int)POR_NONE);
    same("later row", (int)season_por_third_form(2031, "3rd of promotion series v 16th of Liga Portugal 2", "", ""),
         (int)POR_LIGA3_ONE);

    /* The slots of the phases: real forms, no stage left out (0.7.4 slice 12b). */
    int first[3], last[3];
    same("ko4 phases", season_por_third_phases(POR_KO4, 2, first, last), 1);
    same("ko4 knockout of four in one stage", first[0] * 10 + last[0], 22);
    same("ko4 count", season_por_third_count(POR_KO4, 2), 4);
    same("2007/08 phases", season_por_third_phases(POR_GROUPS_KO4, 2, first, last), 2);
    same("2007/08 groups: 4 promotion, 8 relegation", first[0] * 100 + last[0], 213);
    same("2007/08 knockout", first[1] * 100 + last[1], 1414);
    same("2008/09 groups: 4 promotion, 4 relegation", (season_por_third_phases(POR_GROUPS_KO4_ONE, 2, first, last),
                                                       first[0] * 100 + last[0]), 209);
    same("2013/14 phases", season_por_third_phases(POR_GROUPS_TIE, 2, first, last), 2);
    same("2013/14 groups: 2 promotion, 8 relegation", first[0] * 100 + last[0], 211);
    same("2013/14 tie, final, 4 play-out ties", first[1] * 100 + last[1], 1217);
    same("2015/16 phases", season_por_third_phases(POR_GROUPS_TIE2, 2, first, last), 3);
    same("2015/16 play-out round 2", first[2] * 100 + last[2], 1819);
    same("2016/17 phases", season_por_third_phases(POR_GROUPS_CROSS, 2, first, last), 3);
    same("2016/17 cross ties, final, 4 play-out ties", first[1] * 100 + last[1], 1218);
    same("2016/17 count", season_por_third_count(POR_GROUPS_CROSS, 2), 22);
    same("2020/21 with no Liga 3 next", season_por_third_count(POR_GROUPS2_NOQ, 2), 6);
    same("ko8 phases", season_por_third_phases(POR_KO8, 2, first, last), 2);
    same("ko8 quarter-finals", first[0] * 10 + last[0], 25);
    same("ko8 knockout of four", first[1] * 10 + last[1], 66);
    same("2020/21 phases", season_por_third_phases(POR_GROUPS2, 2, first, last), 2);
    same("2020/21 2 promotion and 8 qualification groups", first[0] * 100 + last[0], 211);
    same("2020/21 final", first[1] * 100 + last[1], 1212);
    same("liga3 two phases", season_por_third_phases(POR_LIGA3_TWO, 1, first, last), 3);
    same("liga3 two series", first[0] * 10 + last[0], 16);
    same("liga3 two final and runners-up", first[1] * 10 + last[1], 78);
    same("liga3 two tie", first[2] * 10 + last[2], 99);
    same("liga3 one count", season_por_third_count(POR_LIGA3_ONE, 1), 6);
    same("play-out count", season_por_third_count(POR_PLAYOUT3, 2), 4);
    same("2019/20 (L22) count", season_por_third_count(POR_BEST2, 2), 3);
    same("2019/20 (L22) phases", season_por_third_phases(POR_BEST2, 2, first, last), 0);
    same("none", season_por_third_count(POR_NONE, 2), 0);

    /* The play-out's relegated clubs by the rows' texts (por-3, por-12). */
    same("2001 play-out down", season_por_third_playout_down("16th of each zone to a three-club play-off (liguilha) at "
                                                             "neutral venues; the winner stays, the other two go down"), 2);
    same("2002 play-out down", season_por_third_playout_down("16th of each zone to a three-club play-off (poule) at "
                                                             "neutral venues; the last club goes down"), 1);

    /* The rank by points a match: 40 in 38 (1.05) beats 39 in 38; 36 in 34 (1.06) beats both; a level pair keeps
     * its order. */
    int pts[4] = {40, 39, 36, 40}, played[4] = {38, 38, 34, 38}, out[64];
    season_por_third_rank(pts, played, 4, out);
    same("rank", list4(out), 2031);

    /* The snakes. */
    int a[4], b[4];
    same("snake 8", season_por_third_snake(8, a, b), 4);
    same("snake 8 a", list4(a), 347);
    same("snake 8 b", list4(b), 1256);
    same("snake 4", season_por_third_snake(4, a, b), 2);
    same("snake 4 a b", a[0] * 1000 + a[1] * 100 + b[0] * 10 + b[1], 312);
    same("snake 6", season_por_third_snake(6, a, b), 0);
    same("8 groups of 4", season_por_third_snake_groups(8, 4, out), 8);
    same("8 groups of 4: group 1", out[0] * 1000000 + out[1] * 10000 + out[2] * 100 + out[3], 151631);
    same("8 groups of 4: group 8", out[28] * 1000000 + out[29] * 10000 + out[30] * 100 + out[31], 7082324);

    same("2007/08 groups a series", season_por_third_rel_groups(POR_GROUPS_KO4), 2);
    same("2008/09 groups a series", season_por_third_rel_groups(POR_GROUPS_KO4_ONE), 1);
    same("2013/14 groups a series", season_por_third_rel_groups(POR_GROUPS_TIE), 1);
    same("no relegation groups", season_por_third_rel_groups(POR_KO8), 0);

    /* The real series of the rows' clubs texts. */
    int sz[POR_SERIES_MAX];
    same("2001/02: the class's zones", season_por_third_series("60 (Norte 20, Centro 20, Sul 20)", sz), 0);
    same("2002/03", season_por_third_series("59 (Norte 20, Centro 19, Sul 20)", sz), 3);
    same("2002/03 Centro", sz[1], 19);
    same("2005/06", season_por_third_series("58 (S\xc3\xa9rie A 14, B 14, C 14, D 16)", sz), 4);
    same("2005/06 D", sz[0] * 100 + sz[3], 1416);
    same("2008/09", season_por_third_series("47 (S\xc3\xa9rie A 12, B 12, C 11, D 12)", sz), 4);
    same("2013/14", season_por_third_series("80 (8 series of 10)", sz), 8);
    same("2013/14 H", sz[7], 10);
    same("2017/18", season_por_third_series("80 (5 series of 16)", sz), 5);
    same("2020/21", season_por_third_series("96 (8 series of 12)", sz), 8);
    same("Liga 3", season_por_third_series("24 (2 series of 12)", sz), 0);
    same("a wrong sum", season_por_third_series("58 (14, 14, 14, 14)", sz), 0);
    int dn[POR_SERIES_MAX];
    season_por_third_series_down("14 (3, 3, 3, 5)", 4, dn);
    same("2005/06 down", dn[0] * 10 + dn[3], 35);
    season_por_third_series_down("11 (Norte 4, Centro 3, Sul 4)", 3, dn);
    same("2002/03 down", dn[0] * 100 + dn[1] * 10 + dn[2], 434);
    season_por_third_series_down("12 (3 per series)", 4, dn);
    same("2006/07 down", dn[3], 3);
    season_por_third_series_down("30 (bottom 6 of each series)", 5, dn);
    same("2017/18 down", dn[4], 6);
    season_por_third_series_down("bottom 4 of each series to district level (32)", 8, dn);
    same("2020/21 down", dn[7], 4);
    season_por_third_series_down("14 (last 4 of each zone and the 2 worst 12th-placed clubs)", 3, dn);
    same("2009/10 down", dn[2], 4);
    same("2009/10 worst", season_por_third_worst("14 (last 4 of each zone and the 2 worst 12th-placed clubs)"), 2);
    season_por_third_series_down("6 to district level (2 per zone); the rest join the new Campeonato", 3, dn);
    same("2012/13 down", dn[1], 2);
    season_por_third_series_down("0 (no club relegated)", 4, dn);
    same("2019/20 down", dn[0], 0);

    /* The knockout of four: Penafiel (B) v Chaves (A) and Carregado (D) v Fatima (C) in 2009, Covilha (C) v Olivais (D)
     * in 2008. */
    int tree[4];
    season_por_third_ko4_tree(2008, tree);
    same("2008/09 tree", tree[0] * 1000 + tree[1] * 100 + tree[2] * 10 + tree[3], 1032);
    season_por_third_ko4_tree(2007, tree);
    same("2007/08 tree", tree[0] * 1000 + tree[1] * 100 + tree[2] * 10 + tree[3], 1023);
    /* 2020/21 series 1: A2 A3 B4 B5; series 2: B2 B3 A4 A5; series 8: H2 H3 G4 G5 (the page's tables). */
    static const int q[3][5] = {{0, 2, 3, 104, 105}, {1, 102, 103, 4, 5}, {7, 702, 703, 604, 605}};
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 4; j++) {
            int s, p = season_por_third_qualify(q[i][0], j, &s);
            same("2020/21 qualification", s * 100 + p, q[i][1 + j]);
        }
    /* 2016/17 series A: A3 to A6 and B7 to B10; 2015/16: A3 to A10 (the pages' tables). */
    for (int j = 0; j < 8; j++) {
        int s, p = season_por_third_rel8(2016, 0, j, &s);
        same("2016/17 relegation A", s * 100 + p, (j < 4 ? 0 : 100) + 3 + j);
        p = season_por_third_rel8(2015, 0, j, &s);
        same("2015/16 relegation A", s * 100 + p, 3 + j);
    }

    /* The relegated places of a group. */
    int flags[8];
    same("2007/08 group of 4 down", season_por_third_rel_places(POR_GROUPS_KO4, 4, 0, flags), 2);
    same("2007/08 flags", list4(flags), 311);
    same("2007/08 group of 3 down", season_por_third_rel_places(POR_GROUPS_KO4, 3, 0, flags), 1);
    same("2007/08 group of 3: the runner-up", flags[1], 3);
    same("2013/14 group of 7 down", season_por_third_rel_places(POR_GROUPS_TIE, 7, 0, flags), 2);
    same("2013/14 group of 7: the 5th plays out", flags[4], 2);
    same("2008/09 group of 6 down", season_por_third_rel_places(POR_GROUPS_KO4_ONE, 6, 0, flags), 3);
    same("2008/09 group of 7 down", season_por_third_rel_places(POR_GROUPS_KO4_ONE, 7, 0, flags), 3);
    same("2008/09 group of 7: the last three", flags[3] * 1000 + flags[4] * 100 + flags[5] * 10 + flags[6], 111);
    same("2013/14 group of 8 down", season_por_third_rel_places(POR_GROUPS_TIE, 8, 0, flags), 2);
    same("2013/14 6th plays out", flags[5] * 100 + flags[6] * 10 + flags[7], 211);
    same("liga3 2021/22 series of 4", season_por_third_rel_places(POR_LIGA3_TWO, 4, 1, flags), 1);

    /* The points taken into a group. */
    same("2007/08 promotion group 44", season_por_third_carry(POR_GROUPS_KO4, 0, 44), 22);
    same("2008/09 promotion group 51", season_por_third_carry(POR_GROUPS_KO4_ONE, 0, 51), 26);
    same("2013/14 relegation 33", season_por_third_carry(POR_GROUPS_TIE, 1, 33), 17);
    same("2013/14 promotion group", season_por_third_carry(POR_GROUPS_TIE, 0, 33), 0);
    same("2016/17 relegation 33", season_por_third_carry(POR_GROUPS_CROSS, 1, 33), 9);
    same("liga3 2021 5th", season_por_third_liga3_bonus(POR_LIGA3_TWO, 2021, 5, 36), 8);
    same("liga3 2021 12th", season_por_third_liga3_bonus(POR_LIGA3_TWO, 2021, 12, 7), 1);
    same("liga3 2023 5th", season_por_third_liga3_bonus(POR_LIGA3_ONE, 2023, 5, 25), 6);
    same("liga3 2023 4th", season_por_third_liga3_bonus(POR_LIGA3_ONE, 2023, 4, 30), 0);
    /* Every club of the real relegation series of 2024/25 and 2025/26: {season, place, first stage points, start
     * points} (the pages' tables; Anadia's 19 points of 2024/25 from the Portuguese page's table). */
    static const int real[24][4] = {
        {2024, 5, 27, 9}, {2024, 6, 26, 8}, {2024, 7, 23, 6}, {2024, 8, 19, 4}, {2024, 9, 12, 2}, {2024, 10, 8, 0},
        {2024, 5, 26, 9}, {2024, 6, 24, 7}, {2024, 7, 23, 6}, {2024, 8, 22, 5}, {2024, 9, 16, 3}, {2024, 10, 13, 1},
        {2025, 5, 27, 9}, {2025, 6, 25, 8}, {2025, 7, 24, 6}, {2025, 8, 19, 4}, {2025, 9, 14, 2}, {2025, 10, 13, 1},
        {2025, 5, 22, 8}, {2025, 6, 22, 7}, {2025, 7, 21, 6}, {2025, 8, 21, 5}, {2025, 9, 17, 3}, {2025, 10, 14, 1}};
    for (int i = 0; i < 24; i++) {
        char w[64];
        snprintf(w, sizeof w, "liga3 bonus %d place %d points %d", real[i][0], real[i][1], real[i][2]);
        same(w, season_por_third_liga3_bonus(POR_LIGA3_ONE, real[i][0], real[i][1], real[i][2]), real[i][3]);
    }

    /* Liga 3 2021/22 and 2022/23: the promotion series cross (1A 2B 3B 4A, 1B 2A 3A 4B), the relegation series do not
     * (5A 7A 9A 11A, 6A 8A 10A 12A, and the same of B). */
    static const int cross[2][4] = {{0, 1, 1, 0}, {1, 0, 0, 1}};
    for (int g = 0; g < 2; g++)
        for (int p = 0; p < 4; p++) same("liga3 cross", season_por_third_liga3_cross(g, p), cross[g][p]);
    static const int rel[4][5] = {{0, 5, 7, 9, 11}, {0, 6, 8, 10, 12}, {1, 5, 7, 9, 11}, {1, 6, 8, 10, 12}};
    for (int g = 0; g < 4; g++)
        for (int j = 0; j < 4; j++) {
            int series = -1, place = season_por_third_liga3_rel(g, j, &series);
            same("liga3 rel series", series, rel[g][0]);
            same("liga3 rel place", place, rel[g][1 + j]);
        }

    /* Who is at home first. 2016/17: the Segunda Liga's 17th hosts the North runner-up first, the South runner-up
     * hosts the 18th first. Liga 3: the Liga 3 club first to 2024/25, Farense (16th) first in 2025/26. */
    same("2016/17 17th", season_por_third_upper_first(2016, 0), 1);
    same("2016/17 18th", season_por_third_upper_first(2016, 1), 0);
    for (int y = 2021; y <= 2024; y++) same("liga3 tie first leg", season_por_third_upper_first(y, 0), 0);
    same("2025/26 tie first leg", season_por_third_upper_first(2025, 0), 1);
    /* The runners-up: Benfica e Castelo Branco (S) 2014, Varzim (N) 2015, Casa Pia (S) 2016; Liga 3: series 1. */
    same("runners-up 2013/14", season_por_third_runner_first(2013), 1);
    same("runners-up 2014/15", season_por_third_runner_first(2014), 0);
    same("runners-up 2015/16", season_por_third_runner_first(2015), 1);
    same("runners-up 2021/22", season_por_third_runner_first(2021), 0);
    /* Play-outs of the eight groups (the pages): the pairs of each season, and the second round of 2015/16 and 2016/17. */
    static const int pairs[4] = {7162534, 31025476, 36472105, 41502637};
    for (int y = 2013; y <= 2016; y++) {
        int home[4], away[4], code = 0;
        same("play-out ties", season_por_third_playout_ties(y, home, away), 4);
        for (int i = 0; i < 4; i++) code = code * 100 + home[i] * 10 + away[i];
        same("play-outs", code, pairs[y - 2013]);
    }
    int h2[2], a2[2];
    same("no second round 2014/15", season_por_third_playout_second(2014, h2, a2), 0);
    same("second round 2015/16", season_por_third_playout_second(2015, h2, a2), 2);
    same("second round 2015/16 ties", h2[0] * 1000 + a2[0] * 100 + h2[1] * 10 + a2[1], 2103);
    season_por_third_playout_second(2016, h2, a2);
    same("second round 2016/17 ties", h2[0] * 1000 + a2[0] * 100 + h2[1] * 10 + a2[1], 2013);

    /* The days of each form after the series: the groups of 6 and of 8 need more than the 68 days that the zones of
     * 38 rounds leave (last round 11 June, the change on 19 June plus the 60 days of the wait). */
    same("2007/08 days", season_por_third_need_days(POR_GROUPS_KO4), 85);
    same("2013/14 days", season_por_third_need_days(POR_GROUPS_TIE), 109);
    same("2016/17 days", season_por_third_need_days(POR_GROUPS_CROSS), 118);
    same("2001/02 days", season_por_third_need_days(POR_PLAYOUT3), 23);
    same("2020/21 days", season_por_third_need_days(POR_GROUPS2), 49);

    /* The zones' dates of PorSecondB::create_schedule 0x7d1c40 (38 dates, 29 August to 11 June, the class's months
     * and days at 0x7d1d14..0x7d23ce), moved to end by 19 February (day 365 + 49 of 2013/14): every date on or before
     * it, 38 dates, the class's dates before it kept. */
    static const int md[38][2] = {{8, 29}, {9, 12}, {9, 26}, {10, 2}, {10, 17}, {10, 24}, {10, 31}, {11, 7},
                                  {11, 21}, {11, 28}, {12, 4}, {12, 8}, {12, 12}, {12, 19}, {1, 2}, {1, 16},
                                  {1, 23}, {1, 30}, {2, 6}, {2, 13}, {2, 20}, {2, 27}, {3, 4}, {3, 12},
                                  {3, 19}, {3, 26}, {4, 2}, {4, 9}, {4, 16}, {4, 22}, {4, 30}, {5, 7},
                                  {5, 10}, {5, 14}, {5, 20}, {5, 28}, {6, 4}, {6, 11}};
    static const int cum[12] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};
    int days[38];
    /* Each date snaps to its record's weekday (Sunday, Date::Date 0x549f70 moves to the nearest), as the game holds
     * them; the class's two Wednesdays (8 December, 10 May) stay. */
    for (int i = 0; i < 38; i++) {
        days[i] = (md[i][0] >= 8 ? 0 : 365) + cum[md[i][0] - 1] + md[i][1] - 1;
        if (i == 11 || i == 32) continue;
        int y = days[i] >= 365 ? 2014 : 2013, d = days[i] % 365, wd = season_template_weekday(y, d);
        int fwd = (6 - wd + 7) % 7;
        days[i] += fwd <= 3 ? fwd : fwd - 7;
    }
    SeasonTemplateDate plan[SEASON_TEMPLATE_MAX];
    char why[160] = "";
    int target = 365 + 49;
    same("zone dates moved", season_por_third_zone_dates(2013, days, 38, target, SEASON_TEMPLATE_SHUFFLED, plan, why,
                                                         sizeof why), 38);
    if (why[0]) fprintf(stderr, "why: %s\n", why);
    int late = 0, kept = 0, order = 1;
    for (int i = 0; i < 38; i++) {
        late += plan[i].day > target;
        kept += !plan[i].added;
        if (i && plan[i].day <= plan[i - 1].day) order = 0;
    }
    same("no date after the target", late, 0);
    /* 20 class dates before it, two of them on the day of another after the snap: 18 kept. */
    same("the class's dates before it kept", kept, 18);
    same("dates in order", order, 1);
    same("no room", season_por_third_zone_dates(2013, days, 38, 365 - 120, SEASON_TEMPLATE_SHUFFLED, plan, why,
                                                sizeof why), 0);

    /* L28: series that lack clubs. */
    int eight[8] = {10, 9, 10, 9, 8, 10, 10, 8}, four[4] = {14, 11, 10, 12}, c8[4] = {12, 10, 8, 10}, l3[2] = {12, 11};
    same("2013/14 start holds", season_por_third_holds(POR_GROUPS_TIE, 2013, 8, eight), 1);
    same("2007/08 start holds", season_por_third_holds(POR_GROUPS_KO4, 2007, 4, four), 1);
    same("2008/09 start holds", season_por_third_holds(POR_GROUPS_KO4_ONE, 2008, 4, c8), 1);
    same("2021/22 start holds", season_por_third_holds(POR_LIGA3_TWO, 2021, 2, l3), 1);
    c8[2] = 7, eight[7] = 4, l3[1] = 7;
    same("2008/09 with 7 left out", season_por_third_holds(POR_GROUPS_KO4_ONE, 2008, 4, c8), 0);
    same("2013/14 with 4 left out", season_por_third_holds(POR_GROUPS_TIE, 2013, 8, eight), 0);
    same("2021/22 with 7 left out", season_por_third_holds(POR_LIGA3_TWO, 2021, 2, l3), 0);
    same("2005/06 with 3 series left out", season_por_third_holds(POR_KO4, 2005, 3, four), 0);
    same("2019/20 any", season_por_third_holds(POR_BEST2, 2019, 2, l3), 1);
    /* Series of 3, 0, 1, 2 clubs: the second left out, the club of the third joins the smaller neighbour, 2 plays. */
    int of[6] = {0, 0, 0, 2, 3, 3};
    same("few: two series", season_por_third_few(4, of, 6), 2);
    same("few: 3 and 3", of[0] * 1000 + of[3] * 100 + of[4] * 10 + of[5], 111);
    int alone[1] = {2};
    same("few: one club", season_por_third_few(3, alone, 1), 1);
    int nobody[1] = {-1};
    same("few: none", season_por_third_few(3, nobody, 1), 0);
    int full20[22];
    for (int i = 0; i < 22; i++) full20[i] = i == 21;
    for (int i = 0; i < 20; i++) full20[i] = 0;
    full20[20] = 1, full20[21] = -1;
    same("few: a series of 20 gives one", season_por_third_few(2, full20, 22) * 10 + full20[19], 21);
    int few[4] = {14, 13, 14, 14};
    same("short: 53 of 55", season_por_third_short(4, few, 53), 53);
    same("short: the last of the largest gave", few[0] * 1000000 + few[1] * 10000 + few[2] * 100 + few[3], 14131313);
    int full[3] = {16, 16, 16};
    same("short: enough", season_por_third_short(3, full, 50), 48);
    same("short: none left", season_por_third_short(3, full, 0), 0);
    same("down cap", season_por_third_down_cap(8, 4) * 10 + season_por_third_down_cap(7, 5), 43);
    int fl[8];
    same("2008/09 group of 2", season_por_third_rel_places(POR_GROUPS_KO4_ONE, 2, 0, fl), 1);
    same("2008/09 group of 2: the last", fl[0] * 10 + fl[1], 1);
    same("2008/09 group of 5", season_por_third_rel_places(POR_GROUPS_KO4_ONE, 5, 0, fl), 3);
    same("2013/14 group of 6", season_por_third_rel_places(POR_GROUPS_TIE, 6, 0, fl), 2);
    same("2013/14 group of 6: 4th plays out", fl[2] * 1000 + fl[3] * 100 + fl[4] * 10 + fl[5], 211);
    same("2013/14 group of 3", season_por_third_rel_places(POR_GROUPS_TIE, 3, 0, fl) * 10 + fl[0], 22);
    same("2007/08 group of 2", season_por_third_rel_places(POR_GROUPS_KO4, 2, 0, fl) * 100 + fl[0] * 10 + fl[1], 101);
    same("2007/08 group of 3", season_por_third_rel_places(POR_GROUPS_KO4, 3, 0, fl) * 100 + fl[1] * 10 + fl[2], 131);

    if (!failed) printf("season_por_third_plan: PASS\n");
    return failed;
}

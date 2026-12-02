/* The Danish 2nd Divisions by season (0.7.4 slice 15b): season_den_second_plan.c and season_den_groups_table.c. The club
 * counts and the direct places are those of the rows den-swe-28 to den-swe-118, the matches those of the season pages. */
#include "season_den_second_plan.h"

#include <stdio.h>
#include <string.h>

static int failed;

static void is(const char *what, int season, long got, long want)
{
    if (got == want) return;
    fprintf(stderr, "FAIL %d %s: got %ld, want %ld\n", season, what, got, want);
    failed = 1;
}

static void text(int season, const char *want)
{
    Den2Plan p;
    char buf[40];
    season_den2_plan(season, &p);
    if (!strcmp(season_den2_text(&p, buf, sizeof buf), want)) return;
    fprintf(stderr, "FAIL %d text: got %s, want %s\n", season, buf, want);
    failed = 1;
}

/* Each club plays at most once a round, each pair (by `meets`) home and away or once, and nobody else. */
static void rounds(int season, const Den2Plan *p, const Den2Rounds *r, const int *group, const int *section, int n)
{
    int meet[DEN2_CLUBS_MAX][DEN2_CLUBS_MAX] = {{0}}, homes[DEN2_CLUBS_MAX] = {0}, all[DEN2_CLUBS_MAX] = {0};
    for (int d = 0; d < r->rounds; d++) {
        int seen[DEN2_CLUBS_MAX] = {0};
        for (int k = 0; k < r->count[d]; k++) {
            int h = r->home[d][k], a = r->away[d][k];
            if (seen[h]++ || seen[a]++) is("one match a round", season, d, -1);
            meet[h][a]++, homes[h]++, all[h]++, all[a]++;
        }
    }
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            int same = group[i] == group[j];
            if (i == j) is("a club against itself", season, meet[i][j], 0);
            else if (!section) is("the group", season, meet[i][j], same);
            else if (section[i] != section[j]) is("the other section", season, meet[i][j], 0);
            else if (p->stage == DEN2_CARRY_ALL) is("one meeting", season, meet[i][j] + meet[j][i], 1);
            else is("the other groups", season, meet[i][j], !same);
        }
        if (2 * homes[i] - all[i] > 1 || all[i] - 2 * homes[i] > 1) is("home and away", season, homes[i], all[i] / 2);
    }
}

static void season(int y, const int *size)
{
    Den2Plan p;
    Den2Rounds r;
    int group[DEN2_CLUBS_MAX], section[DEN2_CLUBS_MAX], n = 0, most = 0;
    season_den2_plan(y, &p);
    for (int g = 0; g < p.groups; g++)
        for (int k = 0; k < size[g]; k++, n++) {
            group[n] = g;
            section[n] = season_den2_section(&p, k);
            if (2 * (size[g] + (size[g] & 1) - 1) > most) most = 2 * (size[g] + (size[g] & 1) - 1);
        }
    is("rounds of the groups", y, season_den2_first(&p, group, n, &r), most);
    rounds(y, &p, &r, group, NULL, n);
    int second = season_den2_second(&p, group, section, n, &r), room = season_den2_second_rounds(&p, size);
    is("room for the second stage", y, second <= room, 1);
    if (p.stage) rounds(y, &p, &r, group, section, n);
}

int main(void)
{
    Den2Plan p;
    /* the clubs, the clubs up and down directly, the matches of a club in its last table, the rounds played */
    static const int want[][6] = {
        {2005, 28, 2, 4, 26, 26}, {2006, 28, 2, 0, 26, 26}, {2007, 32, 2, 4, 30, 30}, {2008, 32, 2, 2, 30, 30},
        {2009, 32, 2, 0, 30, 30}, {2010, 32, 0, 8, 30, 30}, {2011, 32, 0, 8, 30, 30}, {2012, 32, 2, 4, 30, 30},
        {2013, 32, 2, 6, 30, 30}, {2014, 32, 2, 10, 30, 30}, {2015, 24, 3, 2, 22, 30}, {2016, 24, 2, 4, 22, 30},
        {2017, 24, 2, 4, 22, 30}, {2018, 24, 2, 4, 33, 33}, {2019, 24, 1, 2, 33, 33}, {2020, 28, 2, 16, 26, 26}};
    for (unsigned i = 0; i < sizeof want / sizeof want[0]; i++) {
        int y = want[i][0], group[DEN2_CLUBS_MAX], section[DEN2_CLUBS_MAX], size[DEN2_GROUPS_MAX];
        is("plan", y, season_den2_plan(y, &p), 1);
        int n = p.groups * p.size;
        for (int k = 0; k < n; k++) group[k] = k / p.size, section[k] = season_den2_section(&p, k % p.size);
        for (int g = 0; g < DEN2_GROUPS_MAX; g++) size[g] = p.size;
        is("clubs", y, n, want[i][1]);
        is("up", y, season_den2_up(&p), want[i][2]);
        is("down", y, season_den2_down(&p), want[i][3]);
        is("matches", y, season_den2_matches(&p, group, section, n, 0), want[i][4]);
        is("rounds", y, 2 * (p.size - 1) + season_den2_second_rounds(&p, size), want[i][5]);
        if (p.stage) is("the promotion group", y, p.groups * p.top, DEN2_STAGE);
        is("a promotion tie", y, p.promo_place > 0, y <= 2011);
        is("a relegation tie", y, p.releg_place > 0, y == 2008 || y == 2009 || y == 2012 || y == 2014);
        if (p.promo_place) is("promotion place", y, p.promo_place, p.up + 1);
        if (p.releg_place) is("relegation place", y, p.releg_place, p.size - p.down);
        season(y, size);
    }
    /* groups that lack clubs (the second teams of 2007/08, Dalum in 2015/16) */
    season(2007, (int[]){14, 11, 0});
    season(2015, (int[]){8, 7, 8});
    season(2018, (int[]){12, 11, 0});
    is("one table", 2004, season_den2_plan(2004, &p), 0);
    is("one table", 2021, season_den2_plan(2021, &p), 0);
    text(2006, "E2vW2.2");
    text(2008, "E2vW2.2,W15vE15.2");
    text(2011, "W1vE1.2");
    text(2012, "E14vW14.2");
    text(2013, "");
    /* The real groups: no group over its size, no club twice, names of the databases. */
    for (int y = 2005; y <= 2020; y++) {
        int n[DEN2_GROUPS_MAX] = {0};
        season_den2_plan(y, &p);
        for (int i = 0; i < season_den2_club_count; i++)
            if (season_den2_clubs[i].season == y) {
                is("group", y, season_den2_clubs[i].group < p.groups, 1);
                n[season_den2_clubs[i].group]++;
            }
        for (int g = 0; g < p.groups; g++) is("clubs of a group", y, n[g] > 0 && n[g] <= p.size, 1);
    }
    is("Thisted 2007", 2007, season_den2_real_group(2007, "Thisted FC"), 1);
    is("FC Roskilde 2007", 2007, season_den2_real_group(2007, "FC Roskilde"), 0);
    is("BGA, the record of Albertslund IF, 2010", 2010, season_den2_real_group(2010, "Albertslund Idr\346tsforening"), 0);
    is("no such club", 2007, season_den2_real_group(2007, "Lyngby"), -1);
    return failed;
}

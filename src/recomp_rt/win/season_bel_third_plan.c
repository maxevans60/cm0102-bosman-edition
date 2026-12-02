/* The Belgian third tier by season (0.7.4 slice 13b, issue 180, items P65, X01, X12 and the 2008/09 round). Sources, read on
 * 2 December 2026: en.wikipedia "2015-16 Belgian Third Division", "2016-17" to "2019-20 Belgian First Amateur Division",
 * "2020-21" to "2023-24 Belgian National Division 1", "2024-25" to "2026-27 Belgian Division 1", "2016-17" to "2018-19
 * Belgian Second Amateur Division", "2021-22" and "2022-23 Belgian Division 2"; nl.wikipedia "Derde klasse 2008-09" and
 * "Tweede klasse 2008-09"; RSSSF belg09 (2008/09).
 *
 * - 2008/09: the period clubs of the groups (three each) and the second division's 15th, 16th and 17th play for one
 *   place, all ties over two legs. The third clubs of the groups play a preliminary tie (B at home first). Then the 17th
 *   v its winner, the 16th v the first of A, the 15th v the first of B, the second of B v the second of A, semi-finals
 *   and a final. A second-division club that does not win goes down.
 * - 2015/16: groups of 18 and 19, no periods. The first two of each stay in the third tier, the 3rd to 6th play
 *   semi-finals and a final of two legs in their group (drawn), the two winners stay, and the losing finalists play
 *   two legs for the last place. Nobody goes up, every other club goes down.
 * - 2016/17 to 2018/19 and 2021/22: one division (16, 15 in 2021/22). The first four play a mini league of 6 rounds with
 *   half their points, rounded up (a club whose points were rounded stands below one with the same points), and one goes
 *   up. The 13th (the 14th in 2017/18 and 2021/22) plays semi-finals and a final of two legs with two VV clubs and one
 *   ACFF club of the fourth tier for one place. The clubs below it go down.
 * - 2019/20: stopped; no mini league and no round; one club went down (two others were spared for folded clubs). Four
 *   went up: the champion and three for the top flight's growth and for clubs that lost a licence. The game plays the
 *   season (L22) and sends two up, the places that its second division has.
 * - 2020/21: 15 clubs, one round robin, cancelled: nobody up, nobody down.
 * - 2022/23: 20 clubs, three up, the last three down, the 17th in a round of single matches, the final at a neutral
 *   ground. 2023/24: 18 clubs, two up; the lowest VV club goes down from place 16 or lower, the lowest ACFF club only
 *   from the last place.
 * - From 2024/25: VV of 16 (the champion up, the last three down in 2024/25, two from 2025/26) and ACFF of 12 (22
 *   rounds, then the first six and the last six 10 rounds each with half their points, rounded up; the winner goes up;
 *   the last two go down in 2024/25, three in 2025/26). From 2026/27 no source gives the ACFF relegation places: two, as
 *   in 2024/25, when no extra club came down. */
#include "season_bel_third_plan.h"

#include <stddef.h>
#include <string.h>

#define BORDER 50.745

static void one(SeasonBelThird *f, int clubs, int up, int down)
{
    f->groups = 1;
    f->size[0] = clubs;
    f->meetings = 2;
    f->up[0] = up;
    f->down[0] = down;
}

static void mini(SeasonBelThird *f, int place, const char *form)
{
    f->mini = 4;
    f->round_place = place;
    f->round = SEASON_BEL3_TWO_LEGS;
    f->stages = 2;
    f->weeks[0] = 31;               /* 30 rounds to about 8 April, then 6 weekly rounds to about 20 May */
    f->form = form;
}

int season_bel_third_form(int season, SeasonBelThird *f)
{
    memset(f, 0, sizeof *f);
    if (season < 2015) return SEASON_BEL3_CLASS;
    if (season == 2015) {
        f->groups = 2;
        f->size[0] = 18;
        f->size[1] = 19;
        f->meetings = 2;
        f->down[0] = 12;
        f->down[1] = 13;
        f->reform = 1;
        f->stages = 3;
        f->form = "3-6A.sf2.f2,3-6B.sf2.f2,LvL.2";
        return SEASON_BEL3_OWN;
    }
    if (season >= 2024) {
        f->groups = 2;
        f->size[0] = 16;
        f->size[1] = 12;
        f->meetings = 2;
        f->up[0] = 1;
        f->down[0] = season == 2024 ? 3 : 2;
        f->acff = 1;
        f->acff_down = season == 2025 ? 3 : 2;
        f->weeks[1] = 25;           /* 22 rounds to late February, then 10 weekly rounds */
        f->stages = 2;
        f->form = season == 2025 ? "B1-6g6x2half.up1,B7-12g6x2half.down3" : "B1-6g6x2half.up1,B7-12g6x2half.down2";
        return SEASON_BEL3_OWN;
    }
    switch (season) {
    case 2016: case 2018:
        one(f, 16, 0, 3);
        mini(f, 13, "1-4g4x2half,13+L3.sf2.f2");
        break;
    case 2017:
        one(f, 16, 0, 2);
        mini(f, 14, "1-4g4x2half,14+L3.sf2.f2");
        break;
    case 2019:
        one(f, 16, 2, 1);
        break;
    case 2020:
        one(f, 15, 0, 0);
        f->meetings = 1;
        f->weeks[0] = 28;
        break;
    case 2021:
        one(f, 15, 0, 1);
        mini(f, 14, "1-4g4x2half,14+L3.sf2.f2");
        break;
    case 2022:
        one(f, 20, 3, 3);
        f->round_place = 17;
        f->round = SEASON_BEL3_ONE_MATCH;
        f->stages = 1;
        f->form = "17+L3.sf1.f1n";
        break;
    default:
        one(f, 18, 2, 0);
        f->by_wing = 1;
    }
    return SEASON_BEL3_OWN;
}

int season_bel_third_x24(int season) { return season == 2008; }

int season_bel_third_rounds(int n, int meetings)
{
    if (n < 2 || meetings < 1) return 0;
    return meetings * (n + (n & 1) - 1);
}

int season_bel_third_week(int k, int rounds, int weeks)
{
    if (rounds < 2) return 0;
    return (k * weeks + (rounds - 1) / 2) / (rounds - 1);
}

int season_bel_third_best(const int *points, const int *half, const int *skip, int n)
{
    int best = -1;
    for (int i = 0; i < n; i++) {
        if (skip[i]) continue;
        if (best < 0 || points[i] > points[best] || (points[i] == points[best] && half[i] < half[best])) best = i;
    }
    return best;
}

int season_bel_third_wing_of(double latitude) { return latitude < BORDER; }

/* The clubs near the language border and in Brussels, where the latitude of the city alone does not tell. Words of the
 * database names, from the VV and ACFF clubs of the lists in docs/research/rules-0.6.0/hol-bel-clubs.tsv and of the
 * Division 2 pages of 2023/24 and 2024/25. */
static const struct { const char *word; int wing; } WINGS[] = {
    {"Schaerbeek", 1}, {"RWD", 1}, {"Saint-Gilloise", 1}, {"Union SG", 1}, {"Ganshoren", 1}, {"Jette", 1}, {"Bruxelles", 1},
    {"Brussels", 1}, {"White Star", 1}, {"Mouscron", 1}, {"Comines", 1}, {"Vis\xe9", 1}, {"Li\xe8ge", 1}, {"Tubize", 1},
    {"Kelmis", 1}, {"Raeren", 1}, {"Ronse", 0}, {"Halle", 0}, {"Geraardsbergen", 0}, {"Tongeren", 0}, {"Overijse", 0},
    {"Huldenberg", 0}, {"Brakel", 0}, {"Tienen", 0},
};

int season_bel_third_wing(const char *name)
{
    for (size_t i = 0; i < sizeof WINGS / sizeof WINGS[0]; i++)
        if (strstr(name, WINGS[i].word)) return WINGS[i].wing;
    return -1;
}

int season_bel_third_wing_down(int wing, int place, int n) { return wing ? place == n : place >= n - 2; }

/* The rules of the Belgian play-offs by season (issue 150). Sources: RSSSF tablesb/belg2010 to belg2019, en, nl and fr
 * Wikipedia season pages of the Belgian Pro League, First Division A, Second Division and First Division B, and
 * "Belgian Second Division play-offs", read 18 November 2026.
 *
 * - Play-off II final: the two group winners, two legs 2009/10 to 2015/16, one match 2016/17 to 2018/19.
 * - Europa League play-off: the final's winner against a Play-off I club, two legs 2009/10 to 2015/16, one match
 *   2016/17 to 2018/19. The Play-off I club is the 4th. From 2014/15 it is the 5th when the cup winner ends in the top
 *   four (2014/15 Club Brugge 2nd, Charleroi 5th played; 2017/18 Standard 2nd, Genk 5th played). In 2009/10 and 2010/11
 *   the cup winner ended 2nd and the 4th kept the tie.
 * - Second-division clubs in Play-off II, 2016/17 to 2018/19: group A the 7th, 9th, 12th, 14th and the clubs ranked 1
 *   and 3, group B the 8th, 10th, 11th, 13th, 15th and the club ranked 2.
 * - The relegation play-off of the 15th and 16th: 2010/11 to 2014/15. The loser goes down, the winner plays the second
 *   division's final round and must win it to stay up.
 * - Top-division clubs in the final round: the 17th in 2005/06 and 2006/07, the 15th and 16th in 2008/09, the 15th in
 *   2009/10.
 *
 * 0.7.4 slice 13, read on 2 December 2026 (RSSSF belg06 to belg2026; en, nl and fr Wikipedia season pages of both
 * divisions; proleague.be and sporza.be for 2024 on; the federal rulebook, Book B art. B7.25 of 2024/25 and 2025/26 and
 * Book P art. P7.89 to P7.99):
 * - 2008/09: the 2nd to 5th of the second division play two ties of two legs, 4th v 2nd and 5th v 3rd, the better club
 *   at home in the second leg. The winners, the top flight's 15th and the 16th play a double round robin for one place.
 * - First Division B 2016/17 to 2019/20: the winners of the two periods play a final of two legs, the club that stands
 *   higher in the aggregate table at home in the second leg. A club that wins both goes up with no final. To 2018/19 the
 *   last four of the aggregate table (the club that goes up left out) then play a double round robin with half their
 *   points, rounded up, and its last club goes down. 2019/20: that play-off was cancelled, no club went down, and both
 *   finalists went up (the top flight grew to 18).
 * - 2020/21 and 2021/22: the best second-division club that does not go up directly (no U23 side) plays the top flight's
 *   17th over two legs, the top-flight club at home in the second.
 * - 2022/23: the champion alone goes up, three clubs go down from the top flight, no play-off.
 * - 2023/24 to 2025/26: the 3rd to 6th (no U23 side; the next club takes its place) play 3rd v 6th and 4th v 5th, then a
 *   final, all two legs, the better club at home in the second. The winner plays the top flight's 14th (2025/26: the
 *   16th, with no direct relegation) over two legs, the top-flight club at home in the second.
 * - From 2026/27: the 2nd to 5th play the same rounds for a place in the top flight, no tie.
 * - The European match: 2020/21 to 2022/23 the first club of Play-off II against the 4th, two legs, not played when the
 *   cup winner ended in Play-off I (2020/21 and 2022/23: the Play-off II winner had the place) or won Play-off II
 *   (2021/22). 2023/24 to 2025/26 one match at the 4th, or at the 5th when the cup winner ended in the top four. From
 *   2020/21 to 2022/23 the 3rd plays when the winner of the regular season ended 4th (en.wikipedia 2020-21; 2021/22 the same
 *   format; 2022/23 its note on the regular season winners). The legs of 2020/21 to 2022/23: "two home-and-away matches" (en.wikipedia 2020-21); none was played. */
#include "season_bel_plan.h"

#include <stddef.h>

#define FIRST_FINAL 2009
#define LAST_TWO_LEGS 2015
#define LAST_FINAL 2018
#define FIRST_ONE_GROUP 2020    /* one Europe play-off group, no final */
#define LAST_TWO_LEG_MATCH 2022
#define LAST_MATCH 2025
#define FIRST_FIFTH 2014        /* the first season when the cup winner's place moves the tie to the 5th */

int season_bel_form(int season, SeasonBelForm *f)
{
    if (season >= FIRST_ONE_GROUP && season <= LAST_MATCH) {
        if (f) {
            int early = season <= LAST_TWO_LEG_MATCH;
            f->final_legs = 0;
            f->europa_legs = early ? 2 : 1;
            f->b_clubs = 0;
            f->stages = 1;
            f->po1 = early ? 4 : 6;
            f->po1_free = early;
        }
        return 1;
    }
    if (season < FIRST_FINAL || season > LAST_FINAL) return 0;
    int two = season <= LAST_TWO_LEGS;
    if (f) {
        f->final_legs = two ? 2 : 1;
        f->europa_legs = two ? 2 : 1;
        f->b_clubs = two ? 0 : 3;
        f->po1 = 6;
        f->po1_free = 0;
        f->stages = two ? 2 : 4;    /* the final and the Europa match, after the two groups when they are stages */
    }
    return 1;
}

int season_bel_europa_place(int season, int cup_winner_place)
{
    return season >= FIRST_FIFTH && cup_winner_place >= 1 && cup_winner_place <= 4 ? 5 : 4;
}

int season_bel_group_of_place(int place)
{
    switch (place) {
    case 7: case 9: case 12: case 14: return 0;
    case 8: case 10: case 11: case 13: case 15: return 1;
    default: return -1;
    }
}

int season_bel_group_of_b(int b)
{
    return b == 0 || b == 2 ? 0 : b == 1 ? 1 : -1;
}

int season_bel_relegation_playoff(int season)
{
    return season >= 2010 && season <= 2014;
}

int season_bel_top_entrants(int season, int n, int row[2])
{
    if (season_bel_relegation_playoff(season)) return SEASON_BEL_PO3_WINNER;
    if (season == 2005 || season == 2006) {
        row[0] = n - 2;
        return 1;
    }
    if (season == 2008) {
        row[0] = n - 4;
        row[1] = n - 3;
        return 2;
    }
    if (season == 2009) {
        row[0] = n - 2;
        return 1;
    }
    return 0;
}

/* 2015/16: no final round (reform year; RSSSF belg2016). 2022/23: none (RSSSF belg2023). 2016/17 to 2019/20: the final of First Division B. */
int season_bel_second_up(int season)
{
    return season == 2015 || season == 2022 ? SEASON_BEL_UP_CHAMPION
         : season >= 2016 && season <= 2019 ? SEASON_BEL_UP_FINAL : SEASON_BEL_UP_BOTH;
}

int season_bel_final_round_down(int entrants, int winner, int k)
{
    return k >= 0 && k < entrants && k != winner;
}

/* ---- The second division's own stages (0.7.4 slice 13) ---- */

#define WEEKLY_END 472          /* the last weekly round at about 17 April: days from 1 January of the first year */
#define BREAK_MIN 21
#define BREAK_MAX 42

static void places(SeasonBelSecond *f, int up, int down_po, int down, int top_down_po, int top_down)
{
    f->up = up;
    f->down_po = down_po;
    f->down = down;
    f->top_down_po = top_down_po;
    f->top_down = top_down;
}

int season_bel_second_form(int season, SeasonBelSecond *f)
{
    int k = SEASON_BEL_KEEP;
    SeasonBelSecond z = {SEASON_BEL_CLASS, 0, 0, 0, 0, 0, k, k, k, k, k, 0, 0};
    *f = z;
    switch (season) {
    case 2001: case 2002: case 2003: case 2004:
        f->clubs = 4;
        break;
    case 2005: case 2006:
        f->clubs = 3;
        f->form = "P3+T17,g4x2";
        places(f, k, k, k, 1, 1);
        break;
    case 2007:
        f->first = 2, f->clubs = 4;
        f->form = "2-5,g4x2";
        places(f, k, k, k, 0, 2);
        break;
    case 2008:
        f->kind = SEASON_BEL_QUALIFY;
        f->stages = 3;
        f->first = 2, f->clubs = 4;
        f->form = "4v2.2,5v3.2,W1+W2+T15+T16,g4x2";
        places(f, k, k, k, 2, 2);
        break;
    case 2009:
        f->first = 2, f->clubs = 3;
        f->form = "2-4+T15,g4x2";
        break;
    case 2010: case 2011: case 2012: case 2013: case 2014:
        f->clubs = 3;
        break;
    case 2015:
        places(f, k, 0, 8, k, k);
        break;
    case 2016: case 2017: case 2018:
        f->kind = SEASON_BEL_FINAL;
        f->stages = 2;
        f->clubs = 2, f->playout = 4, f->europe = 3;
        f->form = "P1vP2.2,last4g4x2half";
        places(f, k, 4, 0, k, k);
        break;
    case 2019:
        f->kind = SEASON_BEL_FINAL;
        f->stages = 1;
        f->clubs = 2;
        f->form = "P1vP2.2,up2";
        places(f, k, 0, 0, 0, 0);
        break;
    case 2020: case 2021:
        f->kind = SEASON_BEL_TIE;
        f->stages = 1;
        f->first = 2, f->clubs = 1, f->top_from_end = 2;
        f->form = "2vT17.2";
        places(f, 1, 0, season == 2020 ? 0 : 1, 1, 1);
        break;
    case 2022:
        places(f, 1, 0, 1, 0, 3);
        break;
    case 2023: case 2024: case 2025:
        f->kind = SEASON_BEL_LADDER;
        f->stages = 2;
        f->first = 3, f->clubs = 4, f->top_from_end = season == 2025 ? 1 : 3;
        f->form = season == 2025 ? "6v3.2,5v4.2,W.2,WvT16.2" : "6v3.2,5v4.2,W.2,WvT14.2";
        places(f, 2, 0, 2, 1, season == 2025 ? 0 : 2);
        break;
    default:
        if (season < 2026) return 0;
        f->kind = SEASON_BEL_LADDER;
        f->stages = 1;
        f->first = 2, f->clubs = 4;
        f->form = "5v2.2,4v3.2,W.2";
        places(f, 1, 0, 2, 0, 2);
    }
    return f->kind != SEASON_BEL_CLASS;
}

int season_bel_weekly(int season)
{
    return (season >= 2016 && season <= 2018) || season == 2020 || season == 2021 || season >= 2023;
}

/* First Division B 2016/17 to 2018/19 ends before its final of early March. */
int season_bel_winter_break(int season, int first, int rounds)
{
    int slack = (WEEKLY_END - (first + 7 * (rounds - 1))) / 7 * 7;
    if (season <= 2018) return BREAK_MIN;
    return slack < BREAK_MIN ? BREAK_MIN : slack > BREAK_MAX ? BREAK_MAX : slack;
}

int season_bel_playout_last(const int *points, const int *half, int n)
{
    int last = -1;
    for (int i = 0; i < n; i++)
        if (last < 0 || points[i] < points[last] || (points[i] == points[last] && half[i] >= half[last])) last = i;
    return last;
}

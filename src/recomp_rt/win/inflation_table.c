/* Inflation (0.8.0 slice 13, corrected in 0.8.3 for issue 240): the growth table and the arithmetic. No game memory
 * here.
 *
 * The rise in July at the start of each season, in tenths of a percent. 2001/02 is the base. No series falls. The
 * sources and the method are in docs/research/2026-12-08-inflation-start-level.md, and the reference figures are in
 * tests/seasons/inflation_series_check.py:
 * - wages: the Premier League wage bill (Deloitte) to 2015/16; from 2016/17 the level at which the English top
 *   division of the season database gets the real Premier League pay (Spotrac): the geometric mean of the top 10 and
 *   the median ratio is 1 in 2016/17, 2021/22 and 2026/27, with even yearly steps between;
 * - fees: the mean of the 10 highest transfer fees of each summer in pounds (Transfermarkt, ECB rates), over three
 *   summers;
 * - club income: Premier League club income (Deloitte) to 2015/16, as in 0.8.0. From 2016/17 it follows the wage
 *   level (the income column is 0, and the higher of the two counts): real clubs spent the rest of their growth on
 *   squads and staff that the game does not have, and in the game the balance of income against wages counts.
 * Club income takes the higher of its own level and the wage level of the season, so that a club can pay its squad.
 * One table for every nation. The seasons after the last row keep its level. */
#include "inflation.h"

#include <math.h>

static const struct { short wage, fee, income; } rise[INFL_LAST - INFL_FIRST] = {
    { 84, 0, 100 },     /* 2002/03 */
    { 66, 0, 60 },
    { 0, 0, 15 },
    { 53, 0, 29 },
    { 135, 0, 109 },    /* 2006/07 */
    { 234, 0, 263 },
    { 110, 245, 25 },
    { 50, 122, 20 },    /* 2009/10 */
    { 141, 52, 119 },
    { 43, 0, 43 },
    { 75, 73, 70 },     /* 2012/13 */
    { 67, 144, 291 },
    { 68, 70, 28 },
    { 121, 15, 86 },    /* 2015/16 */
    { 161, 334, 0 },
    { 6, 201, 0 },
    { 7, 159, 0 },   /* 2018/19 */
    { 6, 0, 0 },
    { 6, 0, 0 },
    { 6, 0, 0 },       /* 2021/22 */
    { 7, 0, 0 },
    { 7, 0, 0 },
    { 7, 0, 0 },       /* 2024/25 */
    { 7, 0, 0 },
    { 8, 79, 0 },     /* 2026/27 */
};

double infl_factor(int kind, int season)
{
    double wage = 1.0, fee = 1.0, income = 1.0;
    if (season > INFL_LAST) season = INFL_LAST;
    for (int y = INFL_FIRST; y < season; y++) {
        wage *= 1.0 + rise[y - INFL_FIRST].wage / 1000.0;
        fee *= 1.0 + rise[y - INFL_FIRST].fee / 1000.0;
        income *= 1.0 + rise[y - INFL_FIRST].income / 1000.0;
    }
    if (kind == INFL_WAGE) return wage;
    if (kind == INFL_FEE) return fee;
    return income > wage ? income : wage;
}

int infl_season(int day, int year, int start_year)
{
    int leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
    int season = day >= 181 + leap ? year : year - 1;     /* 1 July */
    return season > start_year ? season : start_year;     /* the days before 1 July of a new game: its own season */
}

int64_t infl_mul(int64_t v, double f)
{
    return f == 1.0 ? v : llround((double)v * f);
}

int64_t infl_div(int64_t v, double f)
{
    return f == 1.0 ? v : llround((double)v / f);
}

int32_t infl_sum(int kind, int32_t v, double f)
{
    if (f == 1.0) return v;
    int64_t cap = kind == INFL_WAGE ? INFL_WAGE_CAP : INFL_SUM_CAP, size = v < 0 ? -(int64_t)v : v;
    int64_t r = infl_mul(size, f);
    if (r > cap) r = size > cap ? size : cap;
    return (int32_t)(v < 0 ? -r : r);
}

/* The original lets a person ask up to 250,000 a week, 2.5 times the top wage of its database. Scaled by the wage
 * factor that is about 1,000,000 in 2026/27, and about 500 people ask it. The highest real wages are about 525,000 a
 * week (docs/research/2026-12-08-inflation-start-level.md, "Wage demands"). */
int32_t infl_demand_over(int32_t wage, double f)
{
    int32_t cap = (int32_t)(INFL_DEMAND_CAP / f);     /* down, so that the cap times f is not above it */
    return wage > cap ? wage - cap : 0;
}

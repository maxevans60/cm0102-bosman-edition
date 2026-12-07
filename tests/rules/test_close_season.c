/* The rule of the close-season fix (issue 225, src/recomp_rt/win/close_season_rule.c). Index day 106 is today. */
#include "close_season.h"
#include <stdio.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { printf("FAIL line %d: %s\n", __LINE__, #x); return 1; } } while (0)

static uint64_t days[2];
static void play(int k) { days[k >> 6] |= (uint64_t)1 << (k & 63); }
static void clear(void) { memset(days, 0, sizeof days); }

/* The club's matches as days from today (0 today, -1 yesterday). */
static int in_season(int end_from_today, const int *from_today, int n)
{
    clear();
    for (int i = 0; i < n; i++) play(CLOSE_SEASON_TODAY + from_today[i]);
    return close_season_in_season(days, CLOSE_SEASON_TODAY + end_from_today, CLOSE_SEASON_TODAY);
}

int main(void)
{
    /* Panathinaikos 2028 (issue 225): league 7 May, cup final 17 May, nation's end 18 May, Champions League final
     * 27 May. As days from 18 May: -11, -1, 0 (end), +9. */
    for (int t = 1; t <= 9; t++) {                     /* 19 May to 27 May, the final's day too */
        int m[3] = {-11 - t, -1 - t, 9 - t};
        CHECK(in_season(-t, m, 3));
    }
    {   /* 28 May: the day after the final rests */
        int m[3] = {-21, -11, -1};
        CHECK(!in_season(-10, m, 3));
    }
    {   /* The original's rest: no match after the end */
        int m[2] = {-12, -2};
        CHECK(!in_season(-1, m, 2));
    }
    {   /* The Intertoto Cup: league over 3 days before the end, first match 30 days after it */
        int m[2] = {-13, 17};
        CHECK(!in_season(-10, m, 2));
        int n[3] = {-40, -33, 0};                       /* on its first match day, 33 days after the end */
        CHECK(!in_season(-33, n, 3));
    }
    {   /* A league over 25 days before the end, a match after it: no chain from the end */
        int m[2] = {-30, 3};
        CHECK(!in_season(-5, m, 2));
    }
    {   /* English play-off final: semi-final 9 days before the end, final 5 days after; today 3 days after */
        int m[2] = {-12, 2};
        CHECK(in_season(-3, m, 2));
    }
    {   /* A chain of 21-day gaps holds; a gap of 22 days breaks it */
        int m[3] = {-25, -4, 17};
        CHECK(in_season(-5, m, 3));
        int n[3] = {-25, -3, 19};
        CHECK(!in_season(-5, n, 3));
    }
    {   /* Today on or before the end: the nation's own answer */
        int m[1] = {0};
        CHECK(!in_season(0, m, 1));
        CHECK(!in_season(2, m, 1));
    }
    {   /* An end too far back for the index */
        int m[1] = {0};
        CHECK(!in_season(-(CLOSE_SEASON_TODAY - CLOSE_SEASON_GAP + 1), m, 1));
    }
    puts("PASS");
    return 0;
}

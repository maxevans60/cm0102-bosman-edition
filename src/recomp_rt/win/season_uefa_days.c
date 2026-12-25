/* The match days of the UEFA group stages and league phases. */
#include "season_uefa_days.h"

#include <stddef.h>

/* ---- Dates ---- */

static int is_leap(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }
static int days_in(int y) { return is_leap(y) ? 366 : 365; }

/* 0 Monday to 6 Sunday (Sakamoto, 0 Sunday, moved). */
static int weekday_of(int y, int m, int d)
{
    static const int t[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    if (m < 3) y--;
    return ((y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7 + 6) % 7;
}

static void add_days(int *y, int *m, int *d, int n)        /* m 1 to 12 */
{
    int doy = season_day_of_year(*y, *m, *d) + n;
    while (doy < 0) doy += days_in(--*y);
    while (doy >= days_in(*y)) doy -= days_in((*y)++);
    season_from_day_of_year(*y, doy, m, d);
}

void season_weekday_date(int y, int m, int d, int wd, int *oy, int *om, int *od)
{
    int mm = m + 1, k = ((weekday_of(y, mm, d) - wd) % 7 + 7) % 7;
    if (k > 3) k -= 7;                      /* 0x54a2d0: the difference to the weekday, -3 to 3, taken off */
    add_days(&y, &mm, &d, -k);
    *oy = y, *om = mm - 1, *od = d;
}

int season_fifa_meets(int y, int m, int d)
{
    int doy = season_day_of_year(y, m, d), prev = -100, next = 1000, days[SEASON_FIFA_YEAR_MAX];
    for (int dy = -1; dy <= 1; dy++) {      /* the FIFA days of the year and those beside it, as days of year y */
        int yy = y + dy, base = dy < 0 ? -days_in(yy) : dy > 0 ? days_in(y) : 0;
        int n = season_fifa_year_days(yy, days, SEASON_FIFA_YEAR_MAX);
        for (int i = 0; i < n; i++) {
            int fd = base + days[i];
            if (fd - doy >= -1 && fd - doy <= 1) return 1;
            if (fd < doy && fd > prev) prev = fd;
            if (fd > doy && fd < next) next = fd;
        }
    }
    return next - prev <= 6;
}

/* The first leg on weekday 3 (Thursday) nearest day d of month m (1 to 12) of season, a week later while a leg meets
 * a FIFA day (at most 4 weeks). */
static void two_legs(int season, int m0, int d0, int *y, int *m, int *d)
{
    int mm;
    season_weekday_date(season, m0 - 1, d0, 3, y, &mm, d);
    *m = mm + 1;
    long z = season_abs_day(*y, *m, *d);
    for (int week = 0; week < 4; week++) {
        int y2, m2, d2;
        season_from_abs_day(z + 14, &y2, &m2, &d2);
        if (!season_fifa_meets(*y, *m, *d) && !season_fifa_meets(y2, m2, d2)) return;
        z += 7;
        season_from_abs_day(z, y, m, d);
    }
}

void season_uefa_cup_q2_day(int season, int *y, int *m, int *d) { two_legs(season, 8, 10, y, m, d); }

void season_uefa_cup_r1_day(int season, int *y, int *m, int *d) { two_legs(season, 9, 14, y, m, d); }

void season_uefa_cup_r1_draw(int season, int *y, int *m, int *d)
{
    season_uefa_cup_q2_day(season, y, m, d);
    season_from_abs_day(season_abs_day(*y, *m, *d) + 15, y, m, d);
}

/* ---- The league phase. */
static const SeasonLeagueDay CL_DAYS[3][8] = {
    {{18, 8, 0}, {2, 9, 0}, {23, 9, 0}, {6, 10, 0}, {27, 10, 0}, {11, 11, 0}, {22, 0, 1}, {29, 0, 1}},  /* 2024/25 */
    {{17, 8, 0}, {1, 9, 0}, {22, 9, 0}, {5, 10, 0}, {26, 10, 0}, {10, 11, 0}, {21, 0, 1}, {28, 0, 1}},  /* 2025/26 */
    {{9, 8, 0}, {14, 9, 0}, {21, 9, 0}, {4, 10, 0}, {25, 10, 0}, {9, 11, 0}, {20, 0, 1}, {27, 0, 1}},   /* 2026/27 */
};
static const SeasonLeagueDay EL_DAYS[3][8] = {
    {{26, 8, 0}, {3, 9, 0}, {24, 9, 0}, {7, 10, 0}, {28, 10, 0}, {12, 11, 0}, {23, 0, 1}, {30, 0, 1}},
    {{25, 8, 0}, {2, 9, 0}, {23, 9, 0}, {6, 10, 0}, {27, 10, 0}, {11, 11, 0}, {22, 0, 1}, {29, 0, 1}},
    {{17, 8, 0}, {15, 9, 0}, {22, 9, 0}, {5, 10, 0}, {26, 10, 0}, {10, 11, 0}, {21, 0, 1}, {28, 0, 1}},
};
static const SeasonLeagueDay ECL_DAYS[3][6] = {
    {{3, 9, 0}, {24, 9, 0}, {7, 10, 0}, {28, 10, 0}, {12, 11, 0}, {19, 11, 0}},
    {{2, 9, 0}, {23, 9, 0}, {6, 10, 0}, {27, 10, 0}, {11, 11, 0}, {18, 11, 0}},
    {{15, 9, 0}, {22, 9, 0}, {5, 10, 0}, {26, 10, 0}, {10, 11, 0}, {17, 11, 0}},
};
#define LAST_PUBLISHED 2026

/* The day of a date k years on (season_uefa_ko_lookup.c, carry). */
static long carry(int y, int m, int d, int k)
{
    long z = season_abs_day(y, m, d) + 364L * k;
    while (z - season_abs_day(y + k, m, d) < -3) z += 7;
    return z;
}

const SeasonLeagueDay *season_uefa_league_days(char comp, int season, int *weekday)
{
    static SeasonLeagueDay later[3][8];
    int k = season <= 2024 ? 0 : season == 2025 ? 1 : 2, c = comp == 'c' ? 0 : comp == 'k' ? 2 : 1;
    int n = c == 2 ? 6 : 8;
    const SeasonLeagueDay *base = c == 0 ? CL_DAYS[k] : c == 2 ? ECL_DAYS[k] : EL_DAYS[k];
    *weekday = c == 0 ? 2 : 3;
    if (season <= LAST_PUBLISHED) return base;
    long prev = 0;
    for (int i = 0; i < n; i++) {
        /* 364 days a year keeps the weekday, 7 days more when the date has come more than 3 days early. */
        int y = LAST_PUBLISHED + base[i].year_off, m = base[i].month + 1, d = base[i].day;
        long z = carry(y, m, d, 1);
        if (season > LAST_PUBLISHED + 1) {
            season_from_abs_day(z, &y, &m, &d);
            z = carry(y, m, d, season - LAST_PUBLISHED - 1);
        }
        if (i && z < prev + 7) z = prev + 7;            /* the matchdays a week apart at least */
        season_from_abs_day(z, &y, &m, &d);
        while (season_fifa_meets(y, m, d)) z += 7, season_from_abs_day(z, &y, &m, &d);
        later[c][i].day = d, later[c][i].month = m - 1, later[c][i].year_off = y - season;
        prev = z;
    }
    return later[c];
}

/* ---- The Champions League group stages. */
static const SeasonLeagueDay CL_P1[2][6] = {
    {{12, 8, 0}, {20, 8, 0}, {27, 8, 0}, {17, 9, 0}, {25, 9, 0}, {7, 10, 0}},
    {{13, 8, 0}, {19, 8, 0}, {26, 8, 0}, {18, 9, 0}, {24, 9, 0}, {8, 10, 0}},
};
static const int CL_P1_WD[2][6] = {{1, 2, 2, 1, 2, 1}, {2, 1, 1, 2, 1, 2}};
static const SeasonLeagueDay CL_P2[2][6] = {
    {{21, 10, 0}, {6, 11, 0}, {14, 1, 1}, {20, 1, 1}, {7, 2, 1}, {13, 2, 1}},
    {{22, 10, 0}, {5, 11, 0}, {13, 1, 1}, {21, 1, 1}, {6, 2, 1}, {14, 2, 1}},
};
static const int CL_P2_WD[2][6] = {{1, 2, 2, 1, 2, 1}, {2, 1, 1, 2, 1, 2}};

typedef struct {
    short season;
    signed char phase;                  /* 1, or 2 for the second group stage (2002/03) */
    SeasonLeagueDay tue[6];             /* the Tuesday of each matchday's week */
} ClRealDays;

/* CL_REAL: the real matchdays of each season. */
#include "season_uefa_days_cl.inc"

int season_uefa_cl_group_days(int season, int phase, int set, SeasonLeagueDay out[6], int wd[6])
{
    for (int i = 0; i < 6; i++) {
        out[i] = phase == 2 ? CL_P2[set][i] : CL_P1[set][i];
        wd[i] = phase == 2 ? CL_P2_WD[set][i] : CL_P1_WD[set][i];
    }
    for (size_t r = 0; r < sizeof CL_REAL / sizeof CL_REAL[0]; r++)
        if (CL_REAL[r].season == season && CL_REAL[r].phase == phase) {
            for (int i = 0; i < 6; i++) {
                int y = season + CL_REAL[r].tue[i].year_off, m = CL_REAL[r].tue[i].month + 1,
                    d = CL_REAL[r].tue[i].day;
                if (wd[i] == 2) add_days(&y, &m, &d, 1);
                out[i].day = d, out[i].month = m - 1, out[i].year_off = y - season;
            }
            return 1;
        }
    return 0;
}

/* ---- The UEFA Cup, Europa League and Conference League group stages. */
static const SeasonLeagueDay GROUP_DATES_5[5] = {{21, 9, 0}, {4, 10, 0}, {25, 10, 0}, {2, 11, 0}, {16, 11, 0}};
static const SeasonLeagueDay GROUP_DATES_6[6] = {{17, 8, 0}, {1, 9, 0}, {22, 9, 0}, {5, 10, 0}, {2, 11, 0},
                                                 {17, 11, 0}};
#include "season_uefa_days_uc.inc"

const SeasonLeagueDay *season_uefa_group_days(int season, int days)
{
    if (days != 6) return season == 2007 ? UC_2007 : GROUP_DATES_5;
    for (size_t r = 0; r < sizeof EL_REAL / sizeof EL_REAL[0]; r++)
        if (EL_REAL[r].season == season) return EL_REAL[r].thu;
    return GROUP_DATES_6;
}

/* The real 2025 Club World Cup began on 14 June, four days after the June window's last day of 10 June (FIFA Club
 * World Cup 2025, en.wikipedia.org "2025 FIFA Club World Cup", read 9 November 2026). */
int season_cwc_after_window(int y, int first)
{
    int june = season_day_of_year(y, 6, 1), july = season_day_of_year(y, 7, 1);
    if (first < june || first >= july) return first;
    int doys[SEASON_FIFA_YEAR_MAX], n = season_fifa_year_days(y, doys, SEASON_FIFA_YEAR_MAX), end = -1;
    for (int i = 0; i < n; i++)
        if (doys[i] >= june && doys[i] < july && doys[i] > end) end = doys[i];
    return end >= 0 && first < end + SEASON_CWC_AFTER_WINDOW ? end + SEASON_CWC_AFTER_WINDOW : first;
}

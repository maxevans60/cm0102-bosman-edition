/* The calendar of the Argentine leagues: the editions, their rows and their dates (season_arg_cal.h). Pure. */
#include "season_arg_cal.h"
#include "season_template.h"

SeasonArgEdition season_arg_cal_first(int start_year)
{
    SeasonArgEdition e = {start_year, SEASON_ARG_WINTER};
    if (start_year == 2015 || start_year >= 2020) e.mode = SEASON_ARG_YEAR;
    if (start_year == 2020) e.edition = 2021;
    return e;
}

SeasonArgEdition season_arg_cal_next(SeasonArgEdition e, int changing_rules)
{
    SeasonArgEdition next = {e.edition + 1, e.mode};
    if (!changing_rules) return next;
    switch (e.mode) {
    case SEASON_ARG_WINTER:
        if (e.edition == 2013) next.mode = SEASON_ARG_TRANS;
        if (e.edition >= 2019) next = (SeasonArgEdition){e.edition + 2, SEASON_ARG_YEAR};
        break;
    case SEASON_ARG_TRANS:
        next.mode = SEASON_ARG_YEAR;
        break;
    case SEASON_ARG_YEAR:
        if (e.edition == 2015) next.mode = SEASON_ARG_SHORT;
        break;
    case SEASON_ARG_SHORT:
        next = (SeasonArgEdition){e.edition, SEASON_ARG_WINTER};
        break;
    }
    return next;
}

int season_arg_cal_january(SeasonArgEdition e, int changing_rules)
{
    SeasonArgMode m = season_arg_cal_next(e, changing_rules).mode;
    return m == SEASON_ARG_YEAR || m == SEASON_ARG_SHORT;
}

SeasonArgMode season_arg_cal_natural(int year, int start_year, int changing_rules)
{
    SeasonArgEdition e = season_arg_cal_first(start_year);
    if (!changing_rules || year <= e.edition) return e.mode;
    while (e.edition < year) {
        e = season_arg_cal_next(e, 1);
        if (e.mode == SEASON_ARG_SHORT) e = season_arg_cal_next(e, 1);      /* edition 2016 twice: the second one */
    }
    return e.mode;                                                          /* 2020: the mode of 2021 */
}

int season_arg_cal_row(SeasonArgEdition e, int *n)
{
    *n = 0;
    switch (e.mode) {
    case SEASON_ARG_TRANS:
        *n = 1;
        return e.edition - 1;
    case SEASON_ARG_YEAR:
        return e.edition == 2020 ? 2020 : e.edition - 1;    /* 2020 is no edition: a lookup takes the row of 2021 */
    case SEASON_ARG_SHORT:
        return e.edition - 1;
    default:
        return e.edition;
    }
}

SeasonArgMode season_arg_cal_made(int edition, int first_day, int clubs, int start_year, int changing_rules)
{
    /* The class's first date is 9 August (0x404604); no Argentine row needs an earlier start (the rows of one table have
     * the dates of both halves). The calendar years begin by 16 July (2021). */
    if (first_day < 203) return edition == 2016 && changing_rules ? SEASON_ARG_SHORT : SEASON_ARG_YEAR;
    return edition == 2014 && clubs == 20 && changing_rules && start_year < 2014 ? SEASON_ARG_TRANS : SEASON_ARG_WINTER;
}

/* The windows of the dates: first and last day {day, month, day, month} of the rounds of the Primera's one table or
 * Apertura, of its Clausura, and of the second division. Sources: docs/research/2026-12-02-argentina-calendar.md. An
 * edition after 2026 takes the window of 2025. */
typedef struct { int edition; int8_t prm[2][4], second[4]; } Window;
static const Window windows[] = {
    {2014, {{8, 8, 8, 12}, {0}}, {9, 8, 8, 12}},
    {2015, {{13, 2, 9, 11}, {0}}, {13, 2, 17, 11}},
    {2016, {{5, 2, 22, 5}, {0}}, {29, 1, 19, 6}},
    {2021, {{16, 7, 13, 12}, {0}}, {12, 3, 14, 11}},
    {2022, {{3, 6, 25, 10}, {0}}, {11, 2, 9, 10}},
    {2023, {{27, 1, 30, 7}, {0}}, {3, 2, 22, 10}},
    {2024, {{10, 5, 16, 12}, {0}}, {2, 2, 27, 10}},
    {2025, {{23, 1, 11, 5}, {10, 7, 23, 11}}, {6, 2, 5, 10}},
    {2026, {{22, 1, 3, 5}, {23, 7, 15, 11}}, {13, 2, 8, 11}},
};
#define WINDOW_COUNT ((int)(sizeof windows / sizeof windows[0]))

static int doy_of(int year, int month, int day)
{
    static const int before[12] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};
    return before[month - 1] + day - 1 + (month > 2 && season_template_year_days(year) == 366);
}

int season_arg_cal_days(SeasonArgEdition e, int window, int second, int half, int halves, int weekday, int *out, int max)
{
    int at = -1, n = 0, year = window > 2026 ? 2025 : window;
    if (e.mode == SEASON_ARG_WINTER) return 0;
    for (int i = 0; i < WINDOW_COUNT; i++)
        if (windows[i].edition <= year) at = i;
    if (at < 0) return 0;
    const Window *w = &windows[at];
    /* Halves in an edition whose window is one table's, as with changing rules off: none today. */
    if (!second && halves && !w->prm[1][0]) return 0;
    int8_t d[4];
    for (int i = 0; i < 4; i++)
        d[i] = second ? w->second[i] : !halves ? w->prm[i < 2 || !w->prm[1][0] ? 0 : 1][i] : w->prm[half == 0][i];
    int from = doy_of(e.edition, d[1], d[0]), to = doy_of(e.edition, d[3], d[2]);
    for (int day = from; day <= to && n < max; day++)
        if (season_template_weekday(e.edition, day) == weekday) out[n++] = day;
    return n;
}

int season_arg_trans_level(const int *points, int n, int up, int *from)
{
    if (n <= up || points[up - 1] != points[up]) return 0;
    int a = up - 1, b = up;
    while (a > 0 && points[a - 1] == points[up]) a--;
    while (b + 1 < n && points[b + 1] == points[up]) b++;
    *from = a;
    return b - a + 1;
}

void season_arg_trans_order(const int *wins, int m, int *order)
{
    for (int i = 0; i < m; i++) {
        int j = i;
        for (; j > 0 && wins[order[j - 1]] < wins[i]; j--) order[j] = order[j - 1];
        order[j] = i;
    }
}

int season_arg_trans_pair(int m, int k, int *a, int *b)
{
    for (*a = 0; *a < m; ++*a)
        for (*b = *a + 1; *b < m; ++*b)
            if (!k--) return 1;
    return 0;
}

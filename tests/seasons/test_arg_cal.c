/* Test of the calendar of the Argentine leagues (0.7.4 slice 22b, src/recomp_rt/win/season_arg_cal.c). Pure. */
#include "season_arg_cal.h"
#include "season_arg_po.h"
#include "season_sizes_arg.h"
#include "season_template.h"

#include <stdio.h>

static int failed;
#define CHECK(c, ...) do { if (!(c)) { failed++; printf("FAIL: " __VA_ARGS__); printf("\n"); } } while (0)

/* The editions of a game: edition, mode, row, row index, January change into it. */
typedef struct { int edition; SeasonArgMode mode; int row, n, january; } Want;

static void chain(int start, SeasonArgEdition e, const Want *w, int count)
{
    int january = -1;
    for (int i = 0; i < count; i++) {
        int n, row = season_arg_cal_row(e, &n);
        CHECK(e.edition == w[i].edition && e.mode == w[i].mode, "start %d step %d: edition %d mode %d", start, i, e.edition, e.mode);
        CHECK(row == w[i].row && n == w[i].n, "start %d edition %d: row %d %d", start, e.edition, row, n);
        CHECK(i == 0 || january == w[i].january, "start %d edition %d: January %d", start, e.edition, january);
        january = season_arg_cal_january(e, 1);
        e = season_arg_cal_next(e, 1);
    }
}

/* The dates of a half hold its rounds, inside its window, on one weekday. */
static void dates(SeasonArgEdition e, int second, int half, int halves, int rounds, int mode, int first, int last)
{
    int days[SEASON_TEMPLATE_MAX], n = season_arg_cal_days(e, e.edition, second, half, halves, 6, days, SEASON_TEMPLATE_MAX);
    SeasonTemplateDate plan[SEASON_TEMPLATE_MAX];
    char why[160] = "";
    CHECK(n > 1, "edition %d second %d half %d: %d days", e.edition, second, half, n);
    if (n < 2) return;
    int got = season_template_plan_from(e.edition, days, n, rounds, mode, SEASON_TEMPLATE_EARLIER, plan, why, sizeof why);
    CHECK(got == rounds, "edition %d second %d half %d: %d of %d rounds on %d days: %s", e.edition, second, half, got, rounds, n, why);
    int lo = 1000, hi = -1;
    for (int k = 0; k < got; k++) {
        if (plan[k].day < lo) lo = plan[k].day;
        if (plan[k].day > hi) hi = plan[k].day;
        for (int j = 0; j < k; j++) CHECK(plan[j].day != plan[k].day, "edition %d: two rounds on day %d", e.edition, plan[k].day);
    }
    CHECK(got < 1 || (lo >= first - 14 && hi <= last), "edition %d second %d half %d: days %d to %d, window %d to %d", e.edition, second,
          half, lo, hi, first, last);
    CHECK(season_arg_cal_made(e.edition, lo, 20, 2001, 1) == e.mode || second || half == 0, "edition %d: its first day %d is read as another mode",
          e.edition, lo);
}

int main(void)
{
    const Want from2001[] = {
        {2012, SEASON_ARG_WINTER, 2012, 0, 0}, {2013, SEASON_ARG_WINTER, 2013, 0, 0}, {2014, SEASON_ARG_TRANS, 2013, 1, 0},
        {2015, SEASON_ARG_YEAR, 2014, 0, 1},   {2016, SEASON_ARG_SHORT, 2015, 0, 1},  {2016, SEASON_ARG_WINTER, 2016, 0, 0},
        {2017, SEASON_ARG_WINTER, 2017, 0, 0}, {2018, SEASON_ARG_WINTER, 2018, 0, 0}, {2019, SEASON_ARG_WINTER, 2019, 0, 0},
        {2021, SEASON_ARG_YEAR, 2020, 0, 1},   {2022, SEASON_ARG_YEAR, 2021, 0, 1},   {2023, SEASON_ARG_YEAR, 2022, 0, 1},
    };
    chain(2001, (SeasonArgEdition){2012, SEASON_ARG_WINTER}, from2001, 12);
    const Want from2025[] = {{2025, SEASON_ARG_YEAR, 2024, 0, 0}, {2026, SEASON_ARG_YEAR, 2025, 0, 1}};
    chain(2025, season_arg_cal_first(2025), from2025, 2);
    const Want from2020[] = {{2021, SEASON_ARG_YEAR, 2020, 0, 0}, {2022, SEASON_ARG_YEAR, 2021, 0, 1}};
    chain(2020, season_arg_cal_first(2020), from2020, 2);
    /* A save of 0.7.3 in edition 2014 (30 clubs, August) and 2024 (August): the next edition joins the real calendar. */
    CHECK(season_arg_cal_made(2014, 220, 30, 2001, 1) == SEASON_ARG_WINTER, "0.7.3 edition 2014");
    const Want old2014[] = {{2014, SEASON_ARG_WINTER, 2014, 0, 0}, {2015, SEASON_ARG_WINTER, 2015, 0, 0},
                            {2016, SEASON_ARG_WINTER, 2016, 0, 0}};
    chain(2014, season_arg_cal_first(2014), old2014, 3);
    CHECK(season_arg_cal_made(2024, 220, 28, 2001, 1) == SEASON_ARG_WINTER, "0.7.3 edition 2024");
    const Want old2024[] = {{2024, SEASON_ARG_WINTER, 2024, 0, 0}, {2026, SEASON_ARG_YEAR, 2025, 0, 1}};
    chain(2024, (SeasonArgEdition){2024, SEASON_ARG_WINTER}, old2024, 2);
    /* Changing rules off: the calendar of the start season stays. */
    SeasonArgEdition off = season_arg_cal_next((SeasonArgEdition){2013, SEASON_ARG_WINTER}, 0);
    CHECK(off.edition == 2014 && off.mode == SEASON_ARG_WINTER, "changing rules off");
    off = season_arg_cal_next((SeasonArgEdition){2022, SEASON_ARG_YEAR}, 0);
    CHECK(off.edition == 2023 && off.mode == SEASON_ARG_YEAR && season_arg_cal_january(off, 0), "changing rules off, years");
    CHECK(season_arg_cal_made(2016, 40, 30, 2015, 0) == SEASON_ARG_YEAR && season_arg_cal_made(2014, 220, 20, 2014, 1) == SEASON_ARG_WINTER,
          "a 2015 start with changing rules off has no short season; a 2014 start no transition");
    int off_days[SEASON_TEMPLATE_MAX];
    int off_n = season_arg_cal_days((SeasonArgEdition){2023, SEASON_ARG_YEAR}, 2022, 0, -1, 0, 6, off_days, SEASON_TEMPLATE_MAX);
    CHECK(off_n > 1 && off_days[0] >= 153 && off_days[off_n - 1] > 280, "a 2022 start with changing rules off keeps the window of 2022");
    CHECK(season_arg_cal_natural(2014, 2001, 1) == SEASON_ARG_TRANS && season_arg_cal_natural(2015, 2001, 1) == SEASON_ARG_YEAR &&
          season_arg_cal_natural(2016, 2001, 1) == SEASON_ARG_WINTER && season_arg_cal_natural(2019, 2001, 1) == SEASON_ARG_WINTER &&
          season_arg_cal_natural(2020, 2001, 1) == SEASON_ARG_YEAR && season_arg_cal_natural(2030, 2001, 1) == SEASON_ARG_YEAR &&
          season_arg_cal_natural(2014, 2001, 0) == SEASON_ARG_WINTER, "the mode of a year");
    /* The dates (rounds of the rows). */
    dates((SeasonArgEdition){2014, SEASON_ARG_TRANS}, 0, -1, 0, 19, SEASON_TEMPLATE_SEQUENTIAL, 219, 341);
    dates((SeasonArgEdition){2014, SEASON_ARG_TRANS}, 1, -1, 0, 22, SEASON_TEMPLATE_SHUFFLED, 220, 341);
    dates((SeasonArgEdition){2015, SEASON_ARG_YEAR}, 0, -1, 0, 30, SEASON_TEMPLATE_SEQUENTIAL, 43, 312);
    dates((SeasonArgEdition){2015, SEASON_ARG_YEAR}, 1, -1, 0, 42, SEASON_TEMPLATE_SHUFFLED, 43, 320);
    dates((SeasonArgEdition){2016, SEASON_ARG_SHORT}, 0, -1, 0, 16, SEASON_TEMPLATE_SEQUENTIAL, 35, 142);
    dates((SeasonArgEdition){2016, SEASON_ARG_SHORT}, 1, -1, 0, 21, SEASON_TEMPLATE_SHUFFLED, 28, 170);
    static const int prm[][2] = {{2021, 25}, {2022, 27}, {2023, 27}, {2024, 27}};
    static const int prm_window[][2] = {{196, 346}, {153, 297}, {26, 210}, {130, 350}};
    for (int i = 0; i < 4; i++)
        dates((SeasonArgEdition){prm[i][0], SEASON_ARG_YEAR}, 0, -1, 0, prm[i][1], SEASON_TEMPLATE_SEQUENTIAL, prm_window[i][0],
              prm_window[i][1]);
    static const int sec[][2] = {{2021, 34}, {2022, 37}, {2023, 36}, {2024, 36}, {2025, 36}, {2026, 36}, {2030, 36}};
    for (int i = 0; i < 7; i++)
        dates((SeasonArgEdition){sec[i][0], SEASON_ARG_YEAR}, 1, -1, 0, sec[i][1], SEASON_TEMPLATE_SHUFFLED, 30, 320);
    for (int y = 2025; y <= 2030; y++) {
        SeasonArgEdition e = {y, SEASON_ARG_YEAR};
        int rounds = y < 2027 ? 16 : 15;
        dates(e, 0, -1, 1, rounds, SEASON_TEMPLATE_SEQUENTIAL, 21, 131);
        dates(e, 0, 0, 1, rounds, SEASON_TEMPLATE_SEQUENTIAL, 190, 327);
    }
    /* The fifth place. Zone A and B of 2014 (RSSSF Argentina 2014). */
    const int za[11] = {31, 31, 31, 30, 30, 30, 27, 25, 25, 18, 16}, zb[11] = {41, 33, 32, 30, 29, 29, 24, 22, 22, 22, 17};
    const int clear[6] = {10, 9, 8, 7, 6, 5};
    int from = -1, a, b, order[3];
    CHECK(season_arg_trans_level(za, 11, 5, &from) == 3 && from == 3, "Zone A: 4th to 6th level");
    CHECK(season_arg_trans_level(zb, 11, 5, &from) == 2 && from == 4, "Zone B: 5th and 6th level");
    CHECK(!season_arg_trans_level(clear, 6, 5, &from), "a clear line");
    CHECK(season_arg_trans_pair(3, 0, &a, &b) && a == 0 && b == 1 && season_arg_trans_pair(3, 2, &a, &b) && a == 1 && b == 2 &&
          !season_arg_trans_pair(3, 3, &a, &b) && !season_arg_trans_pair(2, 1, &a, &b), "the round-robin");
    const int wins[3] = {1, 2, 0};
    season_arg_trans_order(wins, 3, order);
    CHECK(order[0] == 1 && order[1] == 0 && order[2] == 2, "the order by wins");
    /* The rules of other rows do not reach the transition. */
    int avg = -1, tab = -1, za_n = 0, zb_n = 0, red;
    char form[64];
    season_arg_down_places(SEASON_ARG_TRANSITION, &avg, &tab);
    CHECK(avg == 0 && tab == 0, "no relegation in 2014");
    CHECK(!season_arg_tiebreak_slots(SEASON_ARG_TRANSITION) && !season_arg_halves_of(SEASON_ARG_TRANSITION, &red) &&
          !season_arg_second_derbies(SEASON_ARG_TRANSITION, 11, 11), "no play-off of another row");
    CHECK(!*season_arg_form_text("arg_second", SEASON_ARG_TRANSITION, form, sizeof form), "no form text");
    for (int i = 0; i < season_arg_second_zone_count; i++)
        if (season_arg_second_zone_table[i].season == SEASON_ARG_TRANSITION) {
            za_n += season_arg_second_zone_table[i].zone == 'A';
            zb_n += season_arg_second_zone_table[i].zone == 'B';
        }
    CHECK(za_n == 11 && zb_n == 11, "the zones of 2014: %d and %d", za_n, zb_n);
    printf(failed ? "%d failed\n" : "ok\n", failed);
    return failed != 0;
}

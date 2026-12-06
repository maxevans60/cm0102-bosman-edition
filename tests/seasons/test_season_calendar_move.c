/* Test of the calendar moves of the rules table (0.7.4 slice 6, src/recomp_rt/win/season_calendar_move.c): the state
 * of an edition, the dates of the long season and of the new calendar, and the entry. Pure: no game memory.
 *
 * Usage: season_calendar_move_test */
#include "season_calendar.h"
#include "season_calendar_move.h"
#include "season_template.h"

#include <stdio.h>
#include <string.h>

static int failures;

#define CHECK(cond, ...) do { if (!(cond)) { failures++; fprintf(stderr, "FAIL %s:%d: ", __FILE__, __LINE__); \
    fprintf(stderr, __VA_ARGS__); fputc('\n', stderr); } } while (0)

/* The class's dates of edition 2010 as the game made them (run-logs 0.7.4-s06 formats-try1, "league sizes: rus_prm
 * template 2010: class 30" and "rus_first template 2010: class 36"): RusPrm::create_schedule 0x7ead50 and
 * RusFirst::create_schedule 0x7ea220, each date snapped to its weekday (20 June twice). */
static const int PRM_2010[][2] = {
    {3,27}, {4,3}, {4,10}, {4,17}, {4,24}, {5,2}, {5,9}, {5,15}, {5,19}, {5,23}, {6,10}, {6,14}, {6,20}, {6,20}, {6,29},
    {7,10}, {7,17}, {7,24}, {7,31}, {8,7}, {8,15}, {8,21}, {8,29}, {9,8}, {9,25}, {10,3}, {10,16}, {10,23}, {11,7},
    {11,14}
};
static const int FIRST_2010[][2] = {
    {4,4}, {4,10}, {4,17}, {4,23}, {4,29}, {5,5}, {5,11}, {5,17}, {5,23}, {5,29}, {6,4}, {6,10}, {6,16}, {6,22}, {6,28},
    {7,7}, {7,13}, {7,17}, {7,28}, {8,3}, {8,9}, {8,15}, {8,21}, {8,27}, {9,2}, {9,8}, {9,12}, {9,16}, {9,22}, {9,28},
    {10,4}, {10,10}, {10,16}, {10,23}, {10,29}, {11,4}
};

static int days_of(const int (*md)[2], int n, int base, int *out)
{
    for (int i = 0; i < n; i++) out[i] = season_move_day(base, base, md[i][0], md[i][1]);
    return n;
}

static void test_state(void)
{
    /* Russia: the long season is edition 2011. */
    CHECK(season_move_state(2011, 2001, 1, 2010) == SEASON_MOVE_BEFORE, "2001 start, edition 2010");
    CHECK(season_move_state(2011, 2001, 1, 2011) == SEASON_MOVE_LONG, "2001 start, edition 2011");
    CHECK(season_move_state(2011, 2001, 1, 2012) == SEASON_MOVE_AFTER, "2001 start, edition 2012");
    CHECK(season_move_state(2011, 2010, 1, 2030) == SEASON_MOVE_AFTER, "2010 start, edition 2030");
    CHECK(season_move_state(2011, 2011, 1, 2011) == SEASON_MOVE_LONG, "2011 start, rules on");
    /* Changing rules off (Q232): the start season's calendar stays, unless the game starts after the long season. */
    CHECK(season_move_state(2011, 2001, 0, 2001) == SEASON_MOVE_BEFORE, "base game");
    CHECK(season_move_state(2011, 2010, 0, 2012) == SEASON_MOVE_BEFORE, "2010 start, rules off");
    CHECK(season_move_state(2011, 2011, 0, 2011) == SEASON_MOVE_BEFORE, "2011 start, rules off");
    CHECK(season_move_state(2011, 2016, 0, 2016) == SEASON_MOVE_AFTER, "2016 start, rules off");
    CHECK(season_move_state(0, 2016, 1, 2016) == SEASON_MOVE_BEFORE, "no long season");
}

static void test_table(void)
{
    const SeasonMove *m = season_move_of("rus_first");
    CHECK(m && m == season_move_of("rus_prm") && m->entry == 27, "Russia's move holds both leagues, entry 27");
    CHECK(!season_move_of("eng_prm") && !season_move_of(NULL), "no move of other files");
}

/* The long season: 30 rounds of the class's 2010 dates, then 14 in the spring of 2011, up to 31 May. */
static void test_long(void)
{
    const SeasonMove *m = season_move_of("rus_prm");
    int days[64];
    int n = days_of(PRM_2010, 30, 2010, days);
    SeasonTemplateDate out[SEASON_TEMPLATE_MAX];
    char why[160];
    int got = season_move_long_days(m, 2010, days, n, 30, 14, SEASON_TEMPLATE_SEQUENTIAL, 4, out, why, sizeof why);
    CHECK(got == 44, "rus_prm long season: %d dates (%s), want 44", got, why);
    int march = season_move_day(2010, 2011, 3, 1), may = season_move_day(2010, 2011, 5, 31);
    int nov = season_move_day(2010, 2010, 11, 14);
    for (int k = 0; k < got; k++) {
        CHECK(k == 0 || out[k].day > out[k - 1].day, "rus_prm long season: date %d not after the one before", k);
        CHECK(out[k].from >= 0 && out[k].from < n, "rus_prm long season: date %d copies record %d", k, out[k].from);
        if (k < 30) CHECK(out[k].day <= nov, "rus_prm first stage: date %d after 14 November 2010", k);
        else CHECK(out[k].day >= march && out[k].day <= may, "rus_prm second stage: date %d (day %d) not from March "
                   "to May 2011", k, out[k].day);
        if (!out[k].added)
            CHECK(season_template_weekday(2010, out[k].day) == season_template_weekday(2010, days[out[k].from]),
                  "rus_prm long season: date %d has another weekday than its record", k);
    }
    /* The FNL: 38 rounds of 20 clubs from 36 class dates, then the 14 rounds of the promotion group. */
    n = days_of(FIRST_2010, 36, 2010, days);
    m = season_move_of("rus_first");
    got = season_move_long_days(m, 2010, days, n, 38, 14, SEASON_TEMPLATE_SHUFFLED, 4, out, why, sizeof why);
    CHECK(got == 52, "rus_first long season: %d dates (%s), want 52", got, why);
    for (int k = 38; k < got; k++)
        CHECK(out[k].day > out[37].day && out[k].day <= may, "rus_first second stage: date %d (day %d)", k, out[k].day);
    /* No room: more rounds after the split than the spring can hold. */
    got = season_move_long_days(m, 2010, days, n, 38, 60, SEASON_TEMPLATE_SHUFFLED, 4, out, why, sizeof why);
    CHECK(got == 0 && why[0], "rus_first long season of 60 more rounds: %d dates, want none and a reason", got);
}

/* The real dates of 2011-12 (RSSSF rus2012): Premier League 12 March 2011 to 13 May 2012, rounds 31 and 32 in November
 * 2011, none from December to February; the FNL 4 April 2011 to 12 May 2012, its second stage from 12 March. */
static void test_real(void)
{
    int days[64];
    SeasonTemplateDate out[SEASON_TEMPLATE_MAX];
    int n = days_of(PRM_2010, 30, 2011, days);
    int got = season_move_real_days("rus_prm", 2011, days, n, 30, 14, out);
    CHECK(got == 44, "rus_prm real dates: %d, want 44", got);
    CHECK(out[0].day == season_move_day(2011, 2011, 3, 12), "rus_prm starts on 12 March 2011");
    CHECK(out[29].day == season_move_day(2011, 2011, 11, 5), "rus_prm round 30 on 5 November 2011");
    CHECK(out[30].day == season_move_day(2011, 2011, 11, 19) && out[31].day == season_move_day(2011, 2011, 11, 26),
          "rus_prm rounds 31 and 32 in November 2011");
    CHECK(out[32].day == season_move_day(2011, 2012, 3, 3) && out[43].day == season_move_day(2011, 2012, 5, 13),
          "rus_prm rounds 33 to 44 from 3 March to 13 May 2012");
    for (int k = 1; k < got; k++) CHECK(out[k].day > out[k - 1].day, "rus_prm real date %d not after the one before", k);
    for (int k = 0; k < got; k++) CHECK(out[k].from >= 0 && out[k].from < n, "rus_prm real date %d record", k);
    n = days_of(FIRST_2010, 36, 2011, days);
    got = season_move_real_days("rus_first", 2011, days, n, 38, 14, out);
    CHECK(got == 52, "rus_first real dates: %d, want 52", got);
    CHECK(out[0].day == season_move_day(2011, 2011, 4, 4) && out[37].day == season_move_day(2011, 2011, 11, 7) &&
          out[38].day == season_move_day(2011, 2012, 3, 12) && out[51].day == season_move_day(2011, 2012, 5, 12),
          "rus_first real dates");
    for (int k = 1; k < got; k++) CHECK(out[k].day > out[k - 1].day, "rus_first real date %d not after the one before", k);
    CHECK(!season_move_real_days("rus_prm", 2010, days, n, 30, 14, out), "no real dates of another edition");
    CHECK(!season_move_real_days("rus_prm", 2011, days, n, 34, 14, out), "no real dates of another size");
}

/* The new calendar: the class's dates before 1 July move 52 weeks on; those after 31 May of the next year go. */
static void test_after(void)
{
    const SeasonMove *m = season_move_of("rus_prm");
    int days[64], out[64], from[64];
    int n = days_of(PRM_2010, 30, 2010, days);
    int got = season_move_after_days(m, 2010, days, n, out, from);
    CHECK(got == 25, "rus_prm new calendar: %d days, want 25 (the five June dates go)", got);
    int july = season_move_day(2010, 2010, 7, 1), may = season_move_day(2010, 2011, 5, 31);
    for (int k = 0; k < got; k++) {
        CHECK(out[k] >= july && out[k] <= may, "rus_prm new calendar: day %d outside July 2010 to May 2011", out[k]);
        CHECK(season_template_weekday(2010, out[k]) == season_template_weekday(2010, days[from[k]]),
              "rus_prm new calendar: day %d has another weekday", out[k]);
    }
    /* The plan then gives the 30 rounds of 16 clubs from the 25 days (Wednesdays in the gaps of the autumn). */
    SeasonTemplateDate plan[SEASON_TEMPLATE_MAX];
    char why[160];
    int r = season_template_plan(2010, out, got, 30, SEASON_TEMPLATE_SEQUENTIAL, plan, why, sizeof why);
    CHECK(r == 30, "rus_prm new calendar: plan of 30 rounds gives %d (%s)", r, why);
    for (int k = 0; k < r; k++)
        CHECK(plan[k].day >= season_move_day(2010, 2010, 6, 21) && plan[k].day <= may,
              "rus_prm new calendar: planned date %d (day %d) before the change of 20 June or after May", k,
              plan[k].day);
}

/* F133: every edition of the new calendar plays the rules table's rounds. The class records of
 * RusFirst::create_schedule 0x7ea220 (stage -1, 0x7ea2db..0x7ea68d): 36 calls of league_round_set_date 0x68a160 with
 * day, month (0 to 11) and weekday (0 Monday .. 6 Sunday); Date::Date 0x549f70 moves each date to the nearest such
 * weekday, at most 3 days either way (0x54a2d0). The FNL's clubs from 2012/13 (docs/research/rules-0.6.0/rus.tsv,
 * rows rus-tur-39 to 53): 17, 19, 18, 20 to 2019/20, 22 in 2020/21, 20, then 18. Before the fix the plan of the moved
 * days started 3 or 4 weeks before 1 July in each season of 38 rounds (before the change of 20 June) and found no
 * room for the 42 rounds of 2020/21. */
static const int FIRST_RECORDS[36][3] = {
    {1,3,6}, {7,3,5}, {14,3,5}, {20,3,4}, {26,3,3}, {2,4,2}, {8,4,1}, {14,4,0}, {20,4,6}, {26,4,5}, {1,5,4}, {7,5,3},
    {13,5,2}, {19,5,1}, {25,5,0}, {4,6,2}, {10,6,1}, {14,6,5}, {25,6,2}, {31,6,1}, {6,7,0}, {12,7,6}, {18,7,5},
    {24,7,4}, {30,7,3}, {5,8,2}, {9,8,6}, {13,8,3}, {19,8,2}, {25,8,1}, {1,9,0}, {7,9,6}, {13,9,5}, {20,9,5},
    {26,9,4}, {1,10,3}
};

static int class_day(int y, const int *r)
{
    int doy = season_calendar_doy(y, r[1] + 1, r[0]);
    int k = ((season_template_weekday(y, doy) - r[2]) % 7 + 7) % 7;
    return doy - (k > 3 ? k - 7 : k);
}

static void test_after_plan(void)
{
    static const int clubs[] = {17, 19, 18, 20, 20, 20, 20, 20, 22, 20, 18, 18, 18, 18, 18};   /* 2012/13 to 2026/27 */
    const SeasonMove *m = season_move_of("rus_first");
    for (int y = 2012; y <= 2026; y++) {
        int n = clubs[y - 2012], rounds = 2 * (n + (n & 1) - 1), days[36];
        for (int i = 0; i < 36; i++) days[i] = class_day(y, FIRST_RECORDS[i]);
        SeasonTemplateDate plan[SEASON_TEMPLATE_MAX];
        char why[160] = "";
        int got = season_move_after_plan(m, y, days, 36, rounds, SEASON_TEMPLATE_SHUFFLED, plan, why, sizeof why);
        CHECK(got == rounds, "rus_first %d/%02d: %d clubs, %d rounds, plan %d (%s)", y, (y + 1) % 100, n, rounds, got, why);
        int july = season_move_day(y, y, 7, 1), may = season_move_day(y, y + 1, 5, 31);
        int dec = season_move_day(y, y, 12, 5), feb = season_move_day(y, y + 1, 2, 27);
        for (int k = 0; k < got; k++) {
            CHECK(plan[k].day >= july && plan[k].day <= may, "rus_first %d: date %d (day %d) outside July to May", y, k,
                  plan[k].day);
            CHECK(plan[k].day <= dec || plan[k].day >= feb, "rus_first %d: date %d (day %d) in the winter break", y, k,
                  plan[k].day);
            CHECK(plan[k].from >= 0 && plan[k].from < 36, "rus_first %d: date %d copies record %d", y, k, plan[k].from);
            for (int j = 0; j < k; j++) CHECK(plan[j].day != plan[k].day, "rus_first %d: two rounds on day %d", y, plan[k].day);
            if (plan[k].added && plan[k].day % 7 != days[plan[k].from] % 7)
                CHECK(season_template_weekday(y, plan[k].day) == SEASON_TEMPLATE_WEDNESDAY,
                      "rus_first %d: a new date %d off its record's weekday is not a Wednesday", y, k);
        }
    }
    /* A season of 34 rounds needs no date of the break: the plan is the one of 0.7.4. */
    int days[36], moved[36], from[36];
    for (int i = 0; i < 36; i++) days[i] = class_day(2024, FIRST_RECORDS[i]);
    int k = season_move_after_days(m, 2024, days, 36, moved, from);
    SeasonTemplateDate a[SEASON_TEMPLATE_MAX], b[SEASON_TEMPLATE_MAX];
    int ga = season_move_after_plan(m, 2024, days, 36, 34, SEASON_TEMPLATE_SHUFFLED, a, NULL, 0);
    int gb = season_template_plan_from(2024, moved, k, 34, SEASON_TEMPLATE_SHUFFLED, 4, b, NULL, 0);
    CHECK(ga == 34 && gb == 34, "2024/25: 34 rounds both ways");
    for (int i = 0; i < ga && ga == gb; i++)
        CHECK(a[i].day == b[i].day && a[i].from == from[b[i].from], "2024/25: date %d as in 0.7.4", i);
    /* No room: more rounds than the gaps and the break hold. */
    char why[160] = "";
    CHECK(!season_move_after_plan(m, 2020, days, 36, 60, SEASON_TEMPLATE_SHUFFLED, a, why, sizeof why) && why[0],
          "60 rounds: no plan, and a reason");
}

static void test_entry(void)
{
    const SeasonMove *m = season_move_of("rus_prm");
    int update;
    SeasonMoveDate start, end;
    CHECK(!season_move_entry(m, SEASON_MOVE_BEFORE, 2010, 2010, 0, &update, &start, &end), "BEFORE keeps the original's");
    /* The long season starts at the change of 27 December 2010: no update day in 2010 and 2011, 20 June in 2012. */
    CHECK(season_move_entry(m, SEASON_MOVE_LONG, 2011, 2010, 0, &update, &start, &end) &&
          update == SEASON_MOVE_NO_UPDATE && start.day == 1 && start.month == 3 && start.year == 2011 &&
          end.day == 31 && end.month == 5 && end.year == 2012, "the long season: 1 March 2011 to 31 May 2012");
    CHECK(season_move_entry(m, SEASON_MOVE_LONG, 2011, 2011, 0, &update, &start, &end) &&
          update == SEASON_MOVE_NO_UPDATE, "the long season has no update day in 2011");
    CHECK(season_move_entry(m, SEASON_MOVE_LONG, 2011, 2012, 0, &update, &start, &end) && update == 170,
          "the long season changes on 20 June 2012 (day 170)");
    /* The new calendar: edition 2012 starts at the change of 20 June 2012 and changes on 20 June 2013. An edition 2012
     * that began at the change of 27 December 2011 (a 0.7.3 save of 2011) has no update day in 2012 either. */
    CHECK(season_move_entry(m, SEASON_MOVE_AFTER, 2012, 2012, 0, &update, &start, &end) &&
          update == SEASON_MOVE_NO_UPDATE && start.day == 1 && start.month == 7 && start.year == 2012 &&
          end.year == 2013, "the new calendar: 1 July 2012 to 31 May 2013, no update day in 2012");
    CHECK(season_move_entry(m, SEASON_MOVE_AFTER, 2012, 2011, 0, &update, &start, &end) &&
          update == SEASON_MOVE_NO_UPDATE, "edition 2012 made in December 2011: no update day");
    CHECK(season_move_entry(m, SEASON_MOVE_AFTER, 2012, 2013, 0, &update, &start, &end) && update == 170,
          "edition 2012 changes on 20 June 2013");
    /* A new game keeps the update day for the start season's hooks of its run to the start date. */
    CHECK(season_move_entry(m, SEASON_MOVE_AFTER, 2025, 2025, 1, &update, &start, &end) && update == 170,
          "a new game of 2025: update day 170");
    /* A new game in the long season keeps the original's update day (27 December) until the end of the new game. */
    CHECK(season_move_entry(m, SEASON_MOVE_LONG, 2011, 2011, 1, &update, &start, &end) &&
          update == SEASON_MOVE_KEEP_UPDATE && start.year == 2011 && end.year == 2012,
          "a new game of 2011: the update day stays");
}

/* The short kind (0.7.4 slice 22): the class's days as the original makes them (0x662ec6.., 0x907a00..), month and day. */
static const int J1[][2] = {{3,11},{3,18},{3,25},{4,1},{4,8},{4,15},{4,22},{4,29},{5,6},{5,13},{5,20},{6,24},{7,1},{7,8},
    {7,15},{7,22},{7,29},{8,5},{8,12},{8,19},{11,11},{11,18},{11,26}};
static const int MLS[][2] = {{3,22},{3,29},{4,5},{4,12},{4,19},{4,26},{5,3},{5,10},{5,17},{5,22},{5,24},{9,6}};

static int count_between(const int *d, int n, int from, int to)
{
    int c = 0;
    for (int i = 0; i < n; i++) c += d[i] >= from && d[i] <= to;
    return c;
}

static void test_short(void)
{
    const SeasonMove *j = season_move_of("jap_j2"), *u = season_move_of("usa_mls");
    CHECK(j && j == season_move_of("jap_j1") && j->entry == 22 && u && u->entry == 33 && j->short_kind && u->short_kind,
          "Japan and the MLS are short moves");
    if (!j || !u) return;
    /* 20 June of a game year is day 170 (Japan), 31 May day 150 (the MLS). */
    CHECK(season_move_state_on(j, 2026, 2025, 1, 2025, 2026, 10) == SEASON_MOVE_BEFORE, "edition 2025");
    CHECK(season_move_state_on(j, 2026, 2025, 1, 2026, 2026, 24) == SEASON_MOVE_LONG, "25 January 2026");
    CHECK(season_move_state_on(j, 2026, 2025, 1, 2026, 2026, 169) == SEASON_MOVE_LONG, "19 June 2026");
    CHECK(season_move_state_on(j, 2026, 2025, 1, 2026, 2026, 170) == SEASON_MOVE_AFTER, "20 June 2026");
    CHECK(season_move_state_on(j, 2026, 2025, 1, 2026, 2027, 5) == SEASON_MOVE_AFTER, "January 2027");
    CHECK(season_move_state_on(j, 2026, 2025, 1, 2027, 2027, 170) == SEASON_MOVE_AFTER, "edition 2027");
    CHECK(season_move_state_on(j, 2026, 2026, 1, 2026, 2026, 10) == SEASON_MOVE_AFTER, "a game that starts in 2026");
    CHECK(season_move_state_on(j, 2026, 2026, 0, 2026, 2026, 10) == SEASON_MOVE_AFTER, "the same with changing rules off");
    CHECK(season_move_state_on(j, 2026, 2025, 0, 2026, 2026, 10) == SEASON_MOVE_BEFORE, "2025 start, rules off");
    CHECK(season_move_state_on(u, 2027, 2025, 1, 2027, 2027, 149) == SEASON_MOVE_LONG &&
          season_move_state_on(u, 2027, 2025, 1, 2027, 2027, 150) == SEASON_MOVE_AFTER, "the MLS changes on 31 May 2027");
    CHECK(season_move_repeats(j, 2026, 2025, 1, 2026, 2026, 170) && !season_move_repeats(j, 2026, 2025, 1, 2026, 2026, 24) &&
          season_move_repeats(j, 2026, 2025, 1, 2026, 2026, 180) &&
          !season_move_repeats(j, 2026, 2025, 1, 2026, 2027, 170) && !season_move_repeats(j, 2026, 2026, 1, 2026, 2026, 170) &&
          !season_move_repeats(j, 2026, 2025, 0, 2026, 2026, 170), "a change from 20 June 2026 on repeats the edition");
    CHECK(!season_move_repeats(season_move_of("rus_prm"), 2011, 2010, 1, 2011, 2011, 170), "Russia repeats nothing");

    int days[64], out[SEASON_TEMPLATE_MAX], from[SEASON_TEMPLATE_MAX];
    SeasonTemplateDate plan[SEASON_TEMPLATE_MAX];
    char why[160] = "";
    int n = days_of(J1, (int)(sizeof J1 / sizeof J1[0]), 2023, days);      /* 2023: 11 March is a Saturday */
    n = days_of(J1, n, 2026, days);
    for (int i = 0; i < n; i++) days[i] -= (season_template_weekday(2026, days[i]) + 2) % 7;    /* each on a Saturday */
    int k = season_move_weekly_days(j, "jap_j1", SEASON_MOVE_LONG, 2026, days, n, out, from);
    CHECK(k == 16 && out[0] == season_move_day(2026, 2026, 2, 7) && out[k - 1] == season_move_day(2026, 2026, 5, 23),
          "2026: 16 Saturdays from 7 February to 23 May, %d", k);
    CHECK(season_template_plan_from(2026, out, k, 18, SEASON_TEMPLATE_SHUFFLED, 4, plan, why, sizeof why) == 18 &&
          plan[0].day >= season_move_day(2026, 2026, 2, 6) && plan[17].day == season_move_day(2026, 2026, 5, 23),
          "18 rounds: %s", why);
    for (int s = 0; s < 2; s++) {
        const char *file = s ? "jap_j2" : "jap_j1";
        k = season_move_weekly_days(j, file, SEASON_MOVE_AFTER, 2026, days, n, out, from);
        int last = s ? season_move_day(2026, 2027, 5, 22) : season_move_day(2026, 2027, 6, 5);
        CHECK(out[0] == season_move_day(2026, 2026, 8, 8) && out[k - 1] == last, "%s 2026/27: 8 August to the last day", file);
        CHECK(!count_between(out, k, season_move_day(2026, 2026, 12, 14), season_move_day(2026, 2027, 2, 17)), "no winter day");
        CHECK(season_template_plan_from(2026, out, k, 38, SEASON_TEMPLATE_SHUFFLED, 4, plan, why, sizeof why) == 38 &&
              plan[0].day == out[0], "%s: 38 rounds in %d weeks: %s", file, k, why);
    }
    n = days_of(MLS, (int)(sizeof MLS / sizeof MLS[0]), 2027, days);
    for (int i = 0; i < n; i++) days[i] -= (season_template_weekday(2027, days[i]) + 2) % 7;
    k = season_move_weekly_days(u, "usa_mls", SEASON_MOVE_LONG, 2027, days, n, out, from);
    CHECK(out[0] == season_move_day(2027, 2027, 2, 20) && out[k - 1] == season_move_day(2027, 2027, 5, 8), "the sprint season");
    CHECK(season_template_plan_from(2027, out, k, 15, SEASON_TEMPLATE_SEQUENTIAL, 0, plan, why, sizeof why) == 15,
          "15 rounds: %s", why);
    k = season_move_weekly_days(u, "usa_mls", SEASON_MOVE_AFTER, 2027, days, n, out, from);
    CHECK(out[0] == season_move_day(2027, 2027, 7, 17) && out[k - 1] == season_move_day(2027, 2028, 4, 22) &&
          !count_between(out, k, season_move_day(2027, 2027, 12, 13), season_move_day(2027, 2028, 2, 3)), "2027-28");
    CHECK(season_template_plan_from(2027, out, k, 42, SEASON_TEMPLATE_SEQUENTIAL, 0, plan, why, sizeof why) == 42,
          "42 rounds in %d weeks: %s", k, why);

    int update;
    SeasonMoveDate start, end;
    CHECK(season_move_entry(j, SEASON_MOVE_LONG, 2026, 2026, 0, &update, &start, &end) && update == 170 && start.year == 2026 &&
          start.month == 2 && end.month == 6 && end.year == 2026, "the short season ends on its own year's update day");
    CHECK(season_move_entry(j, SEASON_MOVE_AFTER, 2026, 2026, 0, &update, &start, &end) &&
          update == SEASON_MOVE_NO_UPDATE && start.month == 8 && end.year == 2027, "2026/27 has no update day in 2026");
    CHECK(season_move_entry(u, SEASON_MOVE_AFTER, 2027, 2028, 0, &update, &start, &end) && update == 150, "31 May 2028");
    int cup[3] = {season_move_day(2027, 2027, 4, 12), season_move_day(2027, 2027, 7, 5), season_move_day(2027, 2027, 11, 4)};
    int w = season_move_cup_weeks(cup, 3, season_move_day(2027, 2027, 8, 1));
    CHECK(w == 16 && cup[2] + 7 * w < season_move_day(2027, 2028, 6, 1), "the J.League Cup moves 16 weeks, %d", w);
    CHECK(season_move_cup_weeks(cup + 2, 1, season_move_day(2027, 2027, 8, 1)) == 0, "a cup of November stays");
}

int main(void)
{
    test_short();
    test_state();
    test_table();
    test_long();
    test_real();
    test_after();
    test_after_plan();
    test_entry();
    if (failures) {
        fprintf(stderr, "season_calendar_move_test: %d failures\n", failures);
        return 1;
    }
    printf("season_calendar_move_test: PASS\n");
    return 0;
}

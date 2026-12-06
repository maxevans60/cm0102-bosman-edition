/* Calendar moves of the rules table: the table, the states and the dates (season_calendar_move.h). Pure: no game
 * memory. */
#include "season_calendar_move.h"
#include "season_calendar.h"
#include "season_template.h"

#include <stdio.h>
#include <string.h>

#define WEEKS_52 364

/* Russia (rows rus-tur-10, 11, 37 and 38 of docs/research/rules-0.6.0/rus.tsv). The long season 2011-12 ran from 12
 * March 2011 to 22 May 2012 (Premier League) and from April 2011 to May 2012 (FNL); the 2012-13 season from 21 July
 * 2012 to 26 May 2013 (en.wikipedia.org 2011-12 and 2012-13 Russian Premier League, 2011-12 Russian Football National
 * League). key_nation_build_table 0x667150 writes entry 27 (0xb644f8, 0x668a0d..0x668abb): the start 25 March of the
 * game year + 1 (0x668a09..0x668a2d), the end 12 November (0x668a4a..0x668a70) and the update day of 27 December
 * (0x668a75..0x668a9e); its creator 0x836ac0 writes the parts (0x836b5b..0x836b8f) and the step +0x1d = 1 (0x836d9d).
 * After the move the entry changes on 20 June, the update day of England's entries (season_change.h), so a season of
 * July to May ends before it. The class's dates before 1 July (RusPrm::create_schedule 0x7ead50: 25 March to 29 June,
 * 0x7eb17f..0x7eb337; RusFirst::create_schedule 0x7ea220: 3 April to June) move to the spring of the next year, and
 * those after 31 May there are left out.
 * The winter break of the new calendar (F133): the moved class dates hold 31 or 32 days from July to October and from
 * the end of March to May, and the FNL needs 38 rounds (20 clubs) or 42 (22 clubs, 2020/21). The real FNL played them
 * in the break: 2020/21, 42 rounds from 1 August 2020 to 5 December 2020 (rounds 1 to 26) and from 27 February 2021 to
 * 15 May 2021 (rounds 27 to 42); 2018/19, rounds 1 to 24 from 17 July to 24 November 2018 and 25 to 38 from 3 March to
 * 25 May 2019 (RSSSF "Russia 2020/21" tablesr/rus2021.html and "Russia 2018/19" tablesr/rus2019.html, National League,
 * read 6 December 2026). So the break runs from 5 December to 27 February, the limits of 2020/21. */
const SeasonMove season_moves[] = {
    {"Russia", 27, {"rus_prm", "rus_first", NULL, NULL}, 20, 6, 1, 7, 31, 5, 1, 7, 1, 3,
     "The Russian leagues move to a season from July to May: the %d/%02d season is a long one, from March 2011 to May "
     "2012, with a split after the first stage.",
     .winter_last = {5, 12}, .winter_first = {27, 2}},
    /* Japan (entry 22 at 0xb64390: start 6 March + 1, 0x66856b..0x6685a5, end 28 November, update day 25 January of
     * 0x668600..0x668613; its creator 0x835900 writes the parts, 14 March at 0x8359a4..0x8359bd, end 28 November). The
     * transition season of 2026: J1 100 Year Vision League, 6 February to 23 May and ties to 7 June 2026 (its Wikipedia
     * page, read 2 December 2026). 2026/27: J1 7 August 2026 to 6 June 2027, J2 8 August to 22 and 23 May, winter break
     * from about the second week of December to the third week of February (J.League "season timing to transition from
     * 2026/27 season", jleague.co; goal.com 28 October 2025 for the last days). The entry changes on 20 June. */
    {"Japan", 22, {"jap_j1", "jap_j2", NULL, NULL}, 20, 6, 1, 8, 6, 6, 1, 8, 1, 2,
     "The Japanese leagues move to a season from August to June: the %d season is a short one, from February to June, "
     "in two regions, with no relegation.",
     1, {7, 8}, {6, 6}, {23, 5}, {14, 12}, {18, 2}, {6, 2}, {24, 5},
     "The Japanese leagues play from August to June from the %d/%02d season, with a winter break.", {0, 0}, {0, 0}},
    /* The MLS (entry 33 at 0xb646a8: start 22 March + 1, 0x668f89..0x668fa8, end 6 November, update day 20 of 0x669010).
     * The sprint season of 2027: 19 February to 8 May, the MLS Cup on 29 to 31 May ("2027 Major League Soccer season",
     * and mlssoccer.com "2027 MLS Sprint Season: what to know", read 2 December 2026). 2027-28: a regular season from July
     * 2027 to April 2028 with no match from mid-December to early February, the MLS Cup in May 2028 (both pages; the days
     * inside these months are an inference). The entry changes on 31 May: the US Open Cup draws on 1 June (0x90b238). */
    {"United States", 33, {"usa_mls", NULL, NULL, NULL}, 31, 5, 10, 7, 30, 5, 1, 7, 1, 2,
     "The MLS moves to a season from July to May: the %d season is a sprint season of 14 matches, from February to May, "
     "inside the conferences.",
     1, {17, 7}, {23, 4}, {23, 4}, {13, 12}, {4, 2}, {19, 2}, {9, 5},
     "The MLS plays from July to May from the %d/%02d season, with a winter break.", {0, 0}, {0, 0}},
};
const int season_move_count = (int)(sizeof season_moves / sizeof season_moves[0]);

const SeasonMove *season_move_of(const char *file)
{
    for (int i = 0; file && i < season_move_count; i++)
        for (int k = 0; k < SEASON_MOVE_FILES && season_moves[i].files[k]; k++)
            if (!strcmp(season_moves[i].files[k], file)) return &season_moves[i];
    return NULL;
}

int season_move_state(int long_edition, int start_year, int changing_rules, int edition)
{
    if (long_edition <= 0) return SEASON_MOVE_BEFORE;
    if (start_year > long_edition) return SEASON_MOVE_AFTER;
    /* With changing rules off the start season's rules and calendar stay (Q232): a game that starts in the long
     * season's year or before keeps the class's calendar. */
    if (!changing_rules) return SEASON_MOVE_BEFORE;
    if (edition < long_edition) return SEASON_MOVE_BEFORE;
    return edition == long_edition ? SEASON_MOVE_LONG : SEASON_MOVE_AFTER;
}

int season_move_state_on(const SeasonMove *m, int long_edition, int start_year, int changing_rules, int edition,
                         int game_year, int doy)
{
    if (!m || !m->short_kind) return season_move_state(long_edition, start_year, changing_rules, edition);
    if (long_edition <= 0) return SEASON_MOVE_BEFORE;
    if (start_year >= long_edition) return SEASON_MOVE_AFTER;
    if (!changing_rules || edition < long_edition) return SEASON_MOVE_BEFORE;
    if (edition > long_edition) return SEASON_MOVE_AFTER;
    if (game_year != long_edition) return game_year < long_edition ? SEASON_MOVE_LONG : SEASON_MOVE_AFTER;
    /* The update day as the entry holds it: the day of the year of a date in 2001, compared with the game's day. */
    return doy < season_calendar_doy(2001, m->update_month, m->update_day) ? SEASON_MOVE_LONG : SEASON_MOVE_AFTER;
}

int season_move_repeats(const SeasonMove *m, int long_edition, int start_year, int changing_rules, int edition,
                        int game_year, int doy)
{
    return m && m->short_kind && long_edition > 0 && changing_rules && start_year < long_edition &&
           edition == long_edition && game_year == long_edition &&
           doy >= season_calendar_doy(2001, m->update_month, m->update_day);
}

int season_move_weekly_days(const SeasonMove *m, const char *file, int state, int base, const int *days, int n,
                            int *out_days, int *out_from)
{
    int count[7] = {0}, record[7] = {0}, week = 5, k = 0;
    for (int i = n - 1; i >= 0; i--) {
        int w = season_template_weekday(base, days[i]);
        count[w]++;
        record[w] = i;
    }
    for (int w = 0; w < 7; w++)
        if (count[w] > count[week]) week = w;
    int from, to, off_from = 0, off_to = 0;
    if (state == SEASON_MOVE_LONG) {
        from = season_move_day(base, base, m->short_first[1], m->short_first[0]);
        to = season_move_day(base, base, m->short_last[1], m->short_last[0]);
    } else {
        const int *last = file && m->files[0] && strcmp(file, m->files[0]) ? m->lower_last : m->last;
        from = season_move_day(base, base, m->first[1], m->first[0]);
        to = season_move_day(base, base + 1, last[1], last[0]);
        off_from = season_move_day(base, base, m->break_from[1], m->break_from[0]);
        off_to = season_move_day(base, base + 1, m->break_to[1], m->break_to[0]);
    }
    for (int d = from; d <= to && k < SEASON_TEMPLATE_MAX; d++) {
        if (season_template_weekday(base, d) != week || (d >= off_from && d < off_to)) continue;
        out_days[k] = d;
        out_from[k++] = record[week];
    }
    return k;
}

int season_move_cup_weeks(const int *days, int n, int from)
{
    int first = n > 0 ? days[0] : from;
    for (int i = 1; i < n; i++)
        if (days[i] < first) first = days[i];
    return first < from ? (from - first + 6) / 7 : 0;
}

int season_move_day(int base, int y, int month, int day)
{
    return season_template_day(base, y - base, season_calendar_doy(y, month, day));
}

int season_move_after_days(const SeasonMove *m, int base, const int *days, int n, int *out_days, int *out_from)
{
    int fold = season_move_day(base, base, m->fold_month, m->fold_day);
    int end = season_move_day(base, base + 1, m->end_month, m->end_day);
    int k = 0;
    for (int i = 0; i < n && k < SEASON_TEMPLATE_MAX; i++) {
        int d = days[i] < fold ? days[i] + WEEKS_52 : days[i];
        if (d > end) continue;
        out_days[k] = d;
        out_from[k++] = i;
    }
    return k;
}

int season_move_after_plan(const SeasonMove *m, int base, const int *days, int n, int rounds, int mode,
                           SeasonTemplateDate *out, char *why, int why_size)
{
    char none[1];
    if (!why || why_size <= 0) { why = none; why_size = 1; }
    why[0] = 0;
    int d[SEASON_TEMPLATE_MAX], f[SEASON_TEMPLATE_MAX];
    int k = season_move_after_days(m, base, days, n, d, f);
    if (k < 2) {
        snprintf(why, (size_t)why_size, "%d class dates in the new calendar", k);
        return 0;
    }
    /* The break: the largest gap between two of the moved days. */
    int a = -1, s = -1, gap = 0;
    for (int i = 0; i < k; i++) {
        int next = -1;
        for (int j = 0; j < k; j++)
            if (d[j] > d[i] && (next < 0 || d[j] < d[next])) next = j;
        if (next >= 0 && d[next] - d[i] > gap) gap = d[next] - d[i], a = i, s = next;
    }
    int has_break = m->winter_last[0] && m->winter_first[0] && a >= 0 && mode != SEASON_TEMPLATE_MIRRORED;
    int a_lim = has_break ? season_move_day(base, base, m->winter_last[1], m->winter_last[0]) : 0;
    int s_lim = has_break ? season_move_day(base, base + 1, m->winter_first[1], m->winter_first[0]) : 0;
    int a_day = a >= 0 ? d[a] : 0, s_day = s >= 0 ? d[s] : 0, a_from = a >= 0 ? f[a] : 0, s_from = s >= 0 ? f[s] : 0;
    int na = 0, ns = 0, moved = k;
    for (;;) {
        if (season_template_plan_from(base, d, k, rounds, mode, 0, out, why, why_size) == rounds) {
            for (int i = 0; i < rounds; i++) {
                if (out[i].from >= moved) out[i].added = 1;     /* a date of the break: its record's weekday */
                out[i].from = f[out[i].from];
            }
            return rounds;
        }
        int next_a = a_day + 7 * (na + 1), next_s = s_day - 7 * (ns + 1);
        int can_a = has_break && next_a <= a_lim && next_a < s_day - 7 * ns;
        int can_s = has_break && next_s >= s_lim && next_s > a_day + 7 * na;
        if (k >= SEASON_TEMPLATE_MAX || (!can_a && !can_s)) {
            char plan_why[120];
            snprintf(plan_why, sizeof plan_why, "%s", why);
            snprintf(why, (size_t)why_size, "%s; the winter break holds no more dates", plan_why);
            return 0;
        }
        if (can_a && (na <= ns || !can_s)) {
            d[k] = next_a;
            f[k++] = a_from;
            na++;
        } else {
            d[k] = next_s;
            f[k++] = s_from;
            ns++;
        }
    }
}

int season_move_long_days(const SeasonMove *m, int base, const int *days, int n, int rounds, int more, int mode,
                          int earlier, SeasonTemplateDate *out, char *why, int why_size)
{
    if (why && why_size > 0) why[0] = 0;
    if (n < 1 || rounds < 1 || more < 0 || rounds + more > SEASON_TEMPLATE_MAX) {
        if (why) snprintf(why, (size_t)why_size, "%d class dates for %d and %d rounds", n, rounds, more);
        return 0;
    }
    if (season_template_plan_from(base, days, n, rounds, mode, earlier, out, why, why_size) != rounds) return 0;
    int last = out[0].day;
    for (int k = 0; k < rounds; k++)
        if (out[k].day > last) last = out[k].day;
    if (!more) return rounds;
    int fold = season_move_day(base, base, m->fold_month, m->fold_day);
    int end = season_move_day(base, base + 1, m->end_month, m->end_day);
    int spring[SEASON_TEMPLATE_MAX], from[SEASON_TEMPLATE_MAX], s = 0;
    for (int i = 0; i < n; i++) {
        int d = days[i] + WEEKS_52;
        if (days[i] < fold && d > last && d <= end) {
            spring[s] = d;
            from[s++] = i;
        }
    }
    if (!s) {
        if (why) snprintf(why, (size_t)why_size, "no class date before the fold for the second stage");
        return 0;
    }
    SeasonTemplateDate second[SEASON_TEMPLATE_MAX];
    if (season_template_plan_from(base, spring, s, more, SEASON_TEMPLATE_SEQUENTIAL, earlier, second, why, why_size) !=
        more)
        return 0;
    for (int k = 0; k < more; k++) {
        if (second[k].day <= last) {
            if (why) snprintf(why, (size_t)why_size, "the second stage starts before the first ends");
            return 0;
        }
        out[rounds + k] = (SeasonTemplateDate){second[k].day, from[second[k].from], second[k].added};
    }
    return rounds + more;
}

/* The real dates of a long season (0.7.4 slice 7b, audit A, S3), month, day and year after the edition: for each round
 * the day on which most of its matches were played (the earlier of two), both groups of the second stage together.
 * Source: RSSSF "Russia 2011/12" (tablesr/rus2012.html), which gives each match of both leagues. Rounds 31 and 32 of the
 * Premier League were played in November 2011, its other rounds from 3 March to 13 May 2012. The FNL's second stage ran
 * from 12 March to 12 May 2012 (its relegation group to 27 May on dates of its own: the game has one date a round for
 * both groups, so it takes the first 11 of the promotion group's). */
typedef struct {
    const char *file;
    int edition, rounds, more;
    int8_t day[52][3];
} RealDates;

static const RealDates real_dates[] = {
    {"rus_prm", 2011, 30, 14, {
    {3, 12, 0}, {3, 20, 0}, {4, 2, 0}, {4, 10, 0}, {4, 17, 0}, {4, 24, 0}, {5, 1, 0}, {5, 7, 0}, {5, 14, 0},
    {5, 21, 0}, {5, 29, 0}, {6, 10, 0}, {6, 14, 0}, {6, 18, 0}, {6, 22, 0}, {6, 26, 0}, {7, 24, 0}, {7, 31, 0},
    {8, 6, 0}, {8, 13, 0}, {8, 20, 0}, {8, 28, 0}, {9, 11, 0}, {9, 18, 0}, {9, 25, 0}, {10, 1, 0}, {10, 15, 0},
    {10, 22, 0}, {10, 29, 0}, {11, 5, 0}, {11, 19, 0}, {11, 26, 0}, {3, 3, 1}, {3, 11, 1}, {3, 18, 1},
    {3, 25, 1}, {3, 31, 1}, {4, 7, 1}, {4, 14, 1}, {4, 21, 1}, {4, 27, 1}, {5, 2, 1}, {5, 6, 1}, {5, 13, 1},
    }},
    {"rus_first", 2011, 38, 14, {
    {4, 4, 0}, {4, 7, 0}, {4, 15, 0}, {4, 18, 0}, {4, 25, 0}, {4, 28, 0}, {5, 4, 0}, {5, 7, 0}, {5, 15, 0},
    {5, 18, 0}, {5, 24, 0}, {5, 27, 0}, {6, 4, 0}, {6, 7, 0}, {6, 14, 0}, {6, 17, 0}, {6, 24, 0}, {6, 27, 0},
    {7, 11, 0}, {8, 9, 0}, {8, 12, 0}, {8, 19, 0}, {8, 22, 0}, {8, 29, 0}, {9, 1, 0}, {9, 6, 0}, {9, 12, 0},
    {9, 15, 0}, {9, 22, 0}, {9, 25, 0}, {10, 3, 0}, {10, 6, 0}, {10, 14, 0}, {10, 17, 0}, {10, 24, 0},
    {10, 27, 0}, {11, 4, 0}, {11, 7, 0}, {3, 12, 1}, {3, 16, 1}, {3, 20, 1}, {3, 27, 1}, {3, 31, 1}, {4, 4, 1},
    {4, 11, 1}, {4, 15, 1}, {4, 19, 1}, {4, 25, 1}, {4, 29, 1}, {5, 3, 1}, {5, 8, 1}, {5, 12, 1},
    }},
};

int season_move_real_days(const char *file, int base, const int *days, int n, int rounds, int more,
                          SeasonTemplateDate *out)
{
    for (size_t i = 0; file && n > 0 && i < sizeof real_dates / sizeof real_dates[0]; i++) {
        const RealDates *d = &real_dates[i];
        if (strcmp(d->file, file) || d->edition != base || d->rounds != rounds || d->more != more) continue;
        for (int k = 0; k < rounds + more; k++) {
            int day = season_move_day(base, base + d->day[k][2], d->day[k][0], d->day[k][1]);
            int weekday = season_template_weekday(base, day), best = 0, best_far = -1, same = 0;
            /* The class record that the round copies (its kick-off slots): the nearest of the same weekday, else the
             * nearest. A date of the spring after is 52 weeks from the class's. */
            for (int c = 0; c < n; c++) {
                int far = day - days[c], w = season_template_weekday(base, days[c]) == weekday;
                if (d->day[k][2]) far -= WEEKS_52;
                if (far < 0) far = -far;
                if (best_far < 0 || (w && !same) || (w == same && far < best_far)) best = c, best_far = far, same = w;
            }
            out[k] = (SeasonTemplateDate){day, best, !same};
        }
        return rounds + more;
    }
    return 0;
}

int season_move_entry(const SeasonMove *m, int state, int y, int game_year, int creating, int *update_doy,
                      SeasonMoveDate *start, SeasonMoveDate *end)
{
    if (state == SEASON_MOVE_BEFORE) return 0;
    /* An edition of the long season or of the new calendar ends in the year after its own, so it has no update day up
     * to the end of its own year: the update day of that year would come in the middle of the long season, or before
     * an edition that began at a change of the year before (27 December) had played, and the pass would run the
     * entry's hooks and start its complete competitions (0x5d5ccb). In a new game the new calendar has its update
     * day: the run to the start date (0x5cc850) gives the entry its start season's hooks on it, and the edition is not
     * complete then. A new game in the long season keeps the original's update day (27 December): the run to the
     * start date does not reach it, and season_change_new_game gives the entry its start season's hooks at the end
     * of the new game, after which the entry gets SEASON_MOVE_NO_UPDATE. */
    if (m->short_kind && state == SEASON_MOVE_LONG) {
        /* The short season ends on the update day of its own year, where the new calendar starts. */
        *update_doy = season_calendar_doy(2001, m->update_month, m->update_day);
        *start = (SeasonMoveDate){m->long_start_day, m->long_start_month, y};
        *end = (SeasonMoveDate){m->end_day, m->end_month, y};
        return 1;
    }
    if (creating && state == SEASON_MOVE_LONG)
        *update_doy = SEASON_MOVE_KEEP_UPDATE;
    else
        *update_doy = !creating && game_year <= y ? SEASON_MOVE_NO_UPDATE
                                                  : season_calendar_doy(2001, m->update_month, m->update_day);
    if (state == SEASON_MOVE_LONG)
        *start = (SeasonMoveDate){m->long_start_day, m->long_start_month, y};
    else
        *start = (SeasonMoveDate){m->start_day, m->start_month, y};
    *end = (SeasonMoveDate){m->end_day, m->end_month, y + 1};
    return 1;
}

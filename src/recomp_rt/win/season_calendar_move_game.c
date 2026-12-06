/* Calendar moves of the rules table in the game (season_calendar_move.h has the rules and the dates; 0.7.4 slice 6).
 *
 * The league table entry. key_nation_build_table 0x667150 writes each entry from fixed code, with no field for the
 * calendar, and the nation's creator writes the parts (Russia: entry 27 at 0xb644f8, 0x668a0d..0x668abb, creator
 * 0x836ac0). The fields are those of season_calendar_game.c: +0x15 the update day (s16 day of the year of a date in
 * 2001), +0x17 the two-years flag, +0x1d the step of the parts' years (s8, 1), +0x2a the start and +0x39 the end
 * (Date: +0 s16 day of the year, +2 s16 year, +4 the leap flag), +0x32 the start parts (u16 day, u8 month from 0, u16
 * year, u16 weekday) and +0x41 the end parts. game_season_update_pass 0x5d5ae0, on the update day (0x5d5bc8), steps
 * +0x35 and +0x44 by +0x1d when +0x35 is not the game year (0x5d5bef..0x5d5c0f), builds both dates from the parts
 * (0x5d5c0e..0x5d5c56) and calls start_new_season (vtable +8, 0x5d5d1c) of each competition of the entry that is
 * complete (vtable +0xc, 0x5d5ccb). So a long season that is not complete on the old update day goes on, and the new
 * update day starts the next edition when the long season is over.
 *
 * Nothing of the entry is in the save: a load builds it again (0x667150 at 0x82b845, 0x669180 at 0x82c5aa). The state
 * comes from the start year, changing rules and the edition +0x40 of the top league, which the save holds, and the
 * entry is written after every 0x669180 (a new game and a load) and after each start_new_season of the top league
 * (the rule kind below). No save field (L10).
 *
 * The leagues: season_sizes_schedule asks season_move_template for the dates of each league of a move (their classes
 * are GROWN in tools/recomp/league_sizes.py). The two-years flag (+0x17) stays the original's: the history rows keep
 * the class's one-year label (the year in which the season ends). */
#include "win.h"
#include "season.h"
#include "season_arg_cal.h"
#include "season_calendar.h"
#include "season_calendar_move.h"
#include "season_change.h"
#include "season_league.h"
#include "season_rules.h"
#include "season_shape.h"
#include "season_sizes.h"
#include "season_split.h"
#include "season_template.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ENTRIES 0xb63d60u
#define ENTRY_SIZE 0x48u
#define E_UPDATE 0x15u              /* s16 day of the year */
#define E_START 0x2au               /* Date */
#define E_START_PARTS 0x32u         /* u16 day, u8 month from 0 (+2), u16 year (+3), u16 weekday (+5) */
#define E_END 0x39u                 /* Date */
#define E_END_PARTS 0x41u
#define NO_WEEKDAY 0xffffu          /* Date::Date keeps the date (0x54a0f2) */
#define COMP_CLUBS 0x3eu            /* s16 the club count (League::check_complete 0x689b3d) */
#define COMP_YEAR 0x40u             /* s16 the edition (start_new_season adds 1, 0x574c10) */
#define COMP_MATCHES 0xa7u          /* s16 the matches of each club (season_sizes.c, season_split.c) */
#define GAME_DATE 0xae2c90u         /* s16 day of the year, s16 year */
#define MOVES_MAX 8
#define SHORT_LATE 28               /* the days that the change of a short season can wait */
#define SHORT_MATCHES 20            /* the most matches of a short transition season */
#define LAST_EDITION 2099           /* the seasons of a rules table row (SEASON_RULE_FIRST to 2099) */

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

static int logging(void)
{
    static int on = -1;
    if (on < 0) on = getenv("RECOMP_CALENDAR_LOG") && *getenv("RECOMP_CALENDAR_LOG");
    return on;
}

static const char *const STATE_NAMES[] = {"the class's calendar", "the long season", "the new calendar"};

static int index_of(const SeasonMove *m) { return (int)(m - season_moves); }

int season_move_long_edition(const SeasonMove *m)
{
    static int found[MOVES_MAX], made[MOVES_MAX];
    int i = index_of(m);
    if (i < 0 || i >= MOVES_MAX) return 0;
    if (made[i]) return found[i];
    made[i] = 1;
    for (int y = SEASON_RULE_FIRST; y <= LAST_EDITION && !found[i]; y++) {
        if (m->short_kind) {        /* the transition row whose real season is the year alone, in the row before it */
            const SeasonRule *s = season_rules_find(y - 1, m->files[0], 0);
            const SeasonLeagueRule *t = s ? season_league_rule_of(m->files[0], s) : NULL;
            if (t && t->calendar == 2 && season_league_real_starts(s, y)) found[i] = y;
            continue;
        }
        const SeasonRule *r = season_league_edition_row(m->files[0], y);
        const SeasonLeagueRule *e = r ? season_league_rule_of(m->files[0], r) : NULL;
        if (e && e->calendar == 2 && season_league_real_starts(r, y)) found[i] = y;
    }
    return found[i];
}

static int game_year(void) { return (int16_t)rd16(g_mem, GAME_DATE + 2); }
static int game_doy(void) { return (int16_t)rd16(g_mem, GAME_DATE); }

static int state_at(const SeasonMove *m, int edition)
{
    if (!season_sizes_on()) return SEASON_MOVE_BEFORE;
    return season_move_state_on(m, season_move_long_edition(m), season_start_year(), season_changing_rules(), edition,
                                game_year(), game_doy());
}

/* The row of a short move's transition season (season_league_edition_row asks it first): edition L plays the row of
 * L - 1 (real season "L") until the update day of L, then the row of L ("L/..."). */
static const SeasonRule *transition_row(const char *file, int year)
{
    const SeasonRule *arg = season_arg_cal_move_row(file, year);    /* slice 22b: the Argentine leagues */
    if (arg) return arg;
    const SeasonMove *m = season_move_of(file);
    if (!m || !m->short_kind || year != season_move_long_edition(m) || state_at(m, year) != SEASON_MOVE_LONG) return NULL;
    return season_rules_find(year - 1, file, 0);
}

int season_move_names_season(const char *file, int season)
{
    const SeasonMove *m = season_move_of(file);
    int l = m && m->short_kind && season_sizes_on() ? season_move_long_edition(m) : 0;
    if (!m) return season_arg_cal_names_season(file, season);
    return l && (season == l || season == l - 1) ? season_league_edition(file, season) : season;
}

/* The competitions that start again in edition L now (move_before). */
#define REPEATS_MAX 32
static uint32_t repeated[REPEATS_MAX];

static int starts_again(uint32_t obj)
{
    for (int i = 0; i < REPEATS_MAX; i++)
        if (repeated[i] == obj) return 1;
    return 0;
}

/* A short move: the league holds the transition season's matches (18 in Japan, 14 in the MLS) in edition L, against the
 * class's 34 or more (a 0.7.3 save, or the first season of the new calendar) or -1 (no room for the template). */
static int short_made(const SeasonMove *m, uint32_t obj)
{
    int matches = (int16_t)rd16(g_mem, obj + COMP_MATCHES), l = season_move_long_edition(m);
    return m->short_kind && l && season_sizes_on() && season_changing_rules() && season_start_year() < l &&
           (int16_t)rd16(g_mem, obj + COMP_YEAR) == l && matches > 0 && matches <= SHORT_MATCHES;
}

int season_move_state_of(uint32_t obj, const char *file)
{
    const SeasonMove *m = season_move_of(file);
    if (!m || !readable(obj)) return SEASON_MOVE_BEFORE;
    int edition = (int16_t)rd16(g_mem, obj + COMP_YEAR), state = state_at(m, edition);
    /* A short season that runs past its change day stays what it is until its start_new_season. */
    if (state == SEASON_MOVE_AFTER && short_made(m, obj) && !starts_again(obj)) return SEASON_MOVE_LONG;
    return state;
}

int season_move_split_allowed(uint32_t obj, const char *file, int row_calendar)
{
    if (row_calendar != 2 || !season_move_of(file)) return 1;
    return season_move_state_of(obj, file) == SEASON_MOVE_LONG;
}

/* 1 when a league of the long season holds its long template: the matches of the table and of the split's largest
 * section in +0xa7, as season_sizes_schedule writes them (season_split.c reads the same, state()). An edition that a
 * 0.7.3 game made (a save of 2011 loaded), or whose long template had no room, holds the class's 30 and plays the
 * class's calendar to its end: its entry keeps the original's update day, and the next edition takes the new calendar
 * at the change of 27 December (L10: a save from before the move loads and plays on). */
static int long_made(uint32_t obj, const char *file)
{
    const SeasonMove *m = season_move_of(file);
    if (m && m->short_kind) return short_made(m, obj);
    SeasonSplit sp;
    int n = (int16_t)rd16(g_mem, obj + COMP_CLUBS);
    if (!season_split_of(obj, file, n, season_split_meetings(obj), &sp)) return 1;
    return (int16_t)rd16(g_mem, obj + COMP_MATCHES) == sp.after + sp.matches_max;
}

/* The top league object of a move, or 0 when its nation is not selected. */
static uint32_t top_league(const SeasonMove *m)
{
    uint32_t comps[32];
    int n = season_change_entry_comps(m->entry, comps, 32);
    for (int i = 0; i < n; i++)
        if (!strcmp(season_change_file(comps[i]), m->files[0])) return comps[i];
    return 0;
}

static void write_date(uint32_t at, SeasonMoveDate d)
{
    wr16(g_mem, at, (uint16_t)season_calendar_doy(d.year, d.month, d.day));
    wr16(g_mem, at + 2, (uint16_t)d.year);
    wr32(g_mem, at + 4, season_template_year_days(d.year) == 366);
}

static void write_parts(uint32_t at, SeasonMoveDate d)
{
    wr16(g_mem, at, (uint16_t)d.day);
    g_mem[at + 2] = (uint8_t)(d.month - 1);
    wr16(g_mem, at + 3, (uint16_t)d.year);
    wr16(g_mem, at + 5, NO_WEEKDAY);
}

/* The state of the entry of a move whose top league is top (season_move_state, and long_made). */
static int entry_state(const SeasonMove *m, uint32_t top)
{
    int state = season_move_state_of(top, m->files[0]);
    return state == SEASON_MOVE_LONG && !long_made(top, m->files[0]) ? SEASON_MOVE_BEFORE : state;
}

/* Writes the entry of a move in a state for the season of edition y (BEFORE leaves the original's). creating: in a
 * new game, before its end (season_move_entry). */
static void write_entry_as(const SeasonMove *m, int state, int y, int creating, const char *why)
{
    int update;
    SeasonMoveDate start, end;
    if (!season_move_entry(m, state, y, (int16_t)rd16(g_mem, GAME_DATE + 2), creating, &update, &start, &end)) return;
    uint32_t at = ENTRIES + (uint32_t)m->entry * ENTRY_SIZE;
    if (update == SEASON_MOVE_KEEP_UPDATE) update = (int16_t)rd16(g_mem, at + E_UPDATE);
    else wr16(g_mem, at + E_UPDATE, (uint16_t)update);
    write_parts(at + E_START_PARTS, start);
    write_parts(at + E_END_PARTS, end);
    write_date(at + E_START, start);
    write_date(at + E_END, end);
    if (logging())
        fprintf(stderr, "recomp: calendar: %s %d: %s (%s), %d-%02d-%02d to %d-%02d-%02d, update day %d\n", m->nation, y,
                STATE_NAMES[state], why, start.year, start.month, start.day, end.year, end.month, end.day, update);
}

static void write_entry(const SeasonMove *m, int state, int y, const char *why)
{
    write_entry_as(m, state, y, season_change_is_creating(), why);
}

/* The format-row check (season_shape.h): a long season notes "transition" for each transition row that it holds, the
 * row of its edition and that of the season before (Russia: rows 2010/11, the first stage, and 2011/12). */
static void note_transition(uint32_t obj, const char *file, int edition)
{
    const SeasonMove *m = season_move_of(file);
    if (m && m->short_kind) {
        season_shape_transition(obj, edition - 1);
        return;
    }
    for (int s = edition - 1; s <= edition; s++) {
        const SeasonLeagueRule *e = season_league_rule(file, s);
        if (e && e->calendar == 2) season_shape_transition(obj, s);
    }
}

/* ---- The leagues ---- */

static void log_days(const char *what, const char *file, int base, const SeasonTemplateDate *p, const int *d, int n)
{
    fprintf(stderr, "recomp: calendar: %s %d: %s %d", file, base, what, n);
    for (int k = 0; k < n; k++) {
        int yoff, doy;
        season_template_split(base, p ? p[k].day : d[k], &yoff, &doy);
        fprintf(stderr, " %d/%d", doy, base + yoff);
    }
    fprintf(stderr, "\n");
}

int season_move_template(uint32_t obj, const char *file, int base, const int *days, int n, int rounds, int more,
                         int mode, int earlier, int probe, int *out_days, int *out_from, int *count,
                         SeasonTemplateDate *plan)
{
    *count = season_arg_cal_move_days(obj, file, base, days, n, out_days, out_from);
    if (*count > 0) return 1;
    const SeasonMove *m = season_move_of(file);
    if (!m || !readable(obj)) return 0;
    int state = m->short_kind ? season_move_state_of(obj, file) : state_at(m, base);
    if (m->short_kind && state != SEASON_MOVE_BEFORE) {
        if (state == SEASON_MOVE_LONG && !probe) note_transition(obj, file, base);
        *count = season_move_weekly_days(m, file, state, base, days, n, out_days, out_from);
        if (logging() && !probe)
            log_days(state == SEASON_MOVE_LONG ? "days of the short season" : "days of the new calendar", file, base, NULL,
                     out_days, *count);
        return *count > 0 ? 1 : 0;
    }
    if (state == SEASON_MOVE_AFTER) {
        *count = season_move_after_days(m, base, days, n, out_days, out_from);
        if (logging() && !probe) log_days("days of the new calendar", file, base, NULL, out_days, *count);
        /* F133: the whole plan, with no earlier start (it would come before the change of 20 June) and the rounds
         * the gaps cannot hold in the winter break. */
        char why[160];
        int got = rounds + more <= SEASON_TEMPLATE_MAX
                      ? season_move_after_plan(m, base, days, n, rounds + more, mode, plan, why, sizeof why) : 0;
        if (!got) {
            if (!probe)
                fprintf(stderr, "recomp: calendar: %s %d: no room in the new calendar for %d rounds: %s; the plan "
                                "of the moved days\n", file, base, rounds + more, rounds + more <= SEASON_TEMPLATE_MAX ?
                                why : "too many rounds");
            return 1;
        }
        *count = got;
        if (logging() && !probe) log_days("the season of the new calendar", file, base, plan, NULL, got);
        return 2;
    }
    if (state != SEASON_MOVE_LONG) return 0;
    if (!probe) note_transition(obj, file, base);
    char why[160];
    int got = season_move_real_days(file, base, days, n, rounds, more, plan);
    if (!got) got = season_move_long_days(m, base, days, n, rounds, more, mode, earlier, plan, why, sizeof why);
    if (!got) {
        if (!probe)
            fprintf(stderr, "recomp: calendar: %s %d: no room for the long season of %d and %d rounds: %s; the class's "
                            "dates stay\n", file, base, rounds, more, why);
        return -1;
    }
    *count = got;
    if (logging() && !probe) log_days("the long season", file, base, plan, NULL, got);
    return 2;
}

/* ---- The entry ---- */

static void write_all(const char *why)
{
    for (int i = 0; i < season_move_count; i++) {
        const SeasonMove *m = &season_moves[i];
        uint32_t top = top_league(m);
        if (!top) continue;
        int edition = (int16_t)rd16(g_mem, top + COMP_YEAR), state = entry_state(m, top);
        write_entry(m, state, edition, why);
        if (state != SEASON_MOVE_LONG) continue;
        /* A load in the long season: its notes again (they are not in the save). */
        uint32_t comps[32];
        int n = season_change_entry_comps(m->entry, comps, 32);
        for (int k = 0; k < n; k++) {
            const char *file = season_change_file(comps[k]);
            if (season_move_of(file) == m && (int16_t)rd16(g_mem, comps[k] + COMP_YEAR) == edition)
                note_transition(comps[k], file, edition);
        }
    }
}

void season_move_register(void) { season_league_set_move_row(transition_row); }

void season_move_comps_made(void)
{
    memset(repeated, 0, sizeof repeated);
    season_arg_cal_comps_made();
    write_all("the competitions made");
}

static uint8_t start_keep[MOVES_MAX][ENTRY_SIZE];
static int start_kept[MOVES_MAX];

void season_move_start_date_before(int start_year)
{
    for (int i = 0; i < season_move_count && i < MOVES_MAX; i++) {
        const SeasonMove *m = &season_moves[i];
        int state = state_at(m, start_year);
        start_kept[i] = state != SEASON_MOVE_BEFORE;
        if (!start_kept[i]) continue;
        memcpy(start_keep[i], g_mem + ENTRIES + (uint32_t)m->entry * ENTRY_SIZE, ENTRY_SIZE);
        write_entry(m, state, start_year, "the start date");
    }
}

void season_move_start_date_after(void)
{
    for (int i = 0; i < season_move_count && i < MOVES_MAX; i++) {
        if (!start_kept[i]) continue;
        memcpy(g_mem + ENTRIES + (uint32_t)season_moves[i].entry * ENTRY_SIZE, start_keep[i], ENTRY_SIZE);
        start_kept[i] = 0;
    }
}

/* The change of a short move that starts the new calendar in the transition season's own year: each competition of the
 * entry that starts again keeps its edition (its start_new_season adds 1, JapJ1 0x6637cb, JapJ2 0x66522e, UsaMls
 * 0x908e68). One that a before hook skips (a cup that is not held) gets its edition back in the after hook. */
static const SeasonMove *entry_move(int entry)
{
    for (int i = 0; i < season_move_count; i++)
        if (season_moves[i].entry == entry && season_moves[i].short_kind) return &season_moves[i];
    return NULL;
}

static void move_before(const SeasonChange *c)
{
    season_arg_cal_before(c->comp, c->file);
    const SeasonMove *m = c->comp && !c->creating ? entry_move(c->entry) : NULL;
    if (!m || !season_sizes_on() || !top_league(m)) return;
    int edition = (int16_t)rd16(g_mem, c->comp + COMP_YEAR);
    if (!season_move_repeats(m, season_move_long_edition(m), season_start_year(), season_changing_rules(), edition,
                             game_year(), game_doy()))
        return;
    for (int i = 0; i < REPEATS_MAX; i++)
        if (!repeated[i]) {
            repeated[i] = c->comp;
            wr16(g_mem, c->comp + COMP_YEAR, (uint16_t)(edition - 1));
            fprintf(stderr, "recomp: calendar: %s starts edition %d again: the first season of the new calendar\n",
                    c->file, edition);
            return;
        }
}

static void repeat_after(const SeasonChange *c)
{
    for (int i = 0; i < REPEATS_MAX; i++)
        if (repeated[i] == c->comp) {
            repeated[i] = 0;
            const SeasonMove *m = entry_move(c->entry);
            int edition = (int16_t)rd16(g_mem, c->comp + COMP_YEAR);
            if (m && edition == season_move_long_edition(m) - 1) wr16(g_mem, c->comp + COMP_YEAR, (uint16_t)(edition + 1));
        }
}

/* The rule kind: after the start_new_season of a move's top league. The original's pass has already stepped the
 * parts; the entry of the new edition's state replaces them. The change that starts the long season gives the news. */
static void move_after(const SeasonChange *c)
{
    if (!c->comp) return;
    season_arg_cal_after(c->comp, c->file);
    repeat_after(c);
    const SeasonMove *m = season_move_of(c->file);
    if (!m || c->entry != m->entry || strcmp(c->file, m->files[0])) return;
    /* The end of a new game in the long season (season_change_new_game: the start season's hooks of an entry whose
     * update day is from 1 October, c->started 0): the entry of the game, with no update day in the long season's
     * first year. */
    if (!c->started) {
        if (!m->short_kind && c->creating && c->start && entry_state(m, c->comp) == SEASON_MOVE_LONG)
            write_entry_as(m, SEASON_MOVE_LONG, (int16_t)rd16(g_mem, c->comp + COMP_YEAR), 0, "the new game made");
        return;
    }
    int edition = (int16_t)rd16(g_mem, c->comp + COMP_YEAR), state = entry_state(m, c->comp);
    write_entry(m, state, edition, "the season change");
    if (state == SEASON_MOVE_LONG && !c->start && m->news) season_change_news(m->news, edition, (edition + 1) % 100);
    if (m->short_kind && state == SEASON_MOVE_AFTER && edition == season_move_long_edition(m) && !c->start && m->after_news)
        season_change_news(m->after_news, edition, (edition + 1) % 100);
}

void season_move_daily(void)
{
    season_arg_cal_daily();
    for (int i = 0; i < season_move_count; i++) {
        const SeasonMove *m = &season_moves[i];
        uint32_t at = ENTRIES + (uint32_t)m->entry * ENTRY_SIZE;
        uint32_t top = top_league(m);
        int change = season_calendar_doy(2001, m->update_month, m->update_day), l = season_move_long_edition(m);
        if (m->short_kind && top && l && (int16_t)rd16(g_mem, top + COMP_YEAR) == l && game_year() == l &&
            game_doy() > change && rd16(g_mem, at + E_UPDATE) != SEASON_MOVE_NO_UPDATE && season_start_year() < l &&
            season_changing_rules() && season_sizes_on()) {
            /* A transition season with a match open on its change day: each day is an update day until the league is
             * complete (at most four weeks). Any other edition L (a 0.7.3 save of that year) takes the new calendar's
             * entry, as after a load. */
            if (short_made(m, top) && game_doy() <= change + SHORT_LATE) wr16(g_mem, at + E_UPDATE, (uint16_t)game_doy());
            else write_entry(m, SEASON_MOVE_AFTER, l, "after the change day");
        }
        if (rd16(g_mem, at + E_UPDATE) != SEASON_MOVE_NO_UPDATE) continue;
        int edition = top ? (int16_t)rd16(g_mem, top + COMP_YEAR) : 0;
        /* The state alone: the entry got no update day in the long state (an edition without the long template,
         * long_made, keeps the original's), and a split that fell back to one table later must still change. */
        int state = top ? state_at(m, edition) : SEASON_MOVE_BEFORE;
        if (state == SEASON_MOVE_BEFORE || (int16_t)rd16(g_mem, GAME_DATE + 2) <= edition) continue;
        write_entry(m, state, edition, "the last year of the edition");
    }
}

const SeasonRuleKind season_kind_calendar_move = {"calendar move", NULL, NULL, NULL, NULL, move_before, move_after};

void season_move_log_entries(const char *when)
{
    if (!logging()) return;
    for (int i = 0; i < season_move_count; i++) {
        const SeasonMove *m = &season_moves[i];
        uint32_t top = top_league(m), at = ENTRIES + (uint32_t)m->entry * ENTRY_SIZE;
        if (!top) continue;
        fprintf(stderr, "recomp: calendar: %s entry at %s on day %d of %d: edition %d, update day %d, start %d/%d, "
                        "end %d/%d, start year %d, end year %d\n", m->nation, when, (int16_t)rd16(g_mem, GAME_DATE),
                (int16_t)rd16(g_mem, GAME_DATE + 2), (int16_t)rd16(g_mem, top + COMP_YEAR),
                (int16_t)rd16(g_mem, at + E_UPDATE), (int16_t)rd16(g_mem, at + E_START),
                (int16_t)rd16(g_mem, at + E_START + 2), (int16_t)rd16(g_mem, at + E_END),
                (int16_t)rd16(g_mem, at + E_END + 2), (int16_t)rd16(g_mem, at + E_START_PARTS + 3),
                (int16_t)rd16(g_mem, at + E_END_PARTS + 3));
    }
}

/* The dates of a Japanese cup whose class dates begin before the new calendar's season: from the transition year on every
 * round moves by the same whole weeks, so that the first match comes in August or later (the J.League Cup 0x665640: 12
 * April to 4 November; the Super Cup 0x666020: March). The Emperor's Cup (0x661ff0: 29 November to January) stays, in
 * the winter break. The round table: +0 and +2 the draw, +3 and +5 the match (cup_set_round_match_date 0x521eb0). */
#define ROUND_SIZE 0x68u

static void cup_dates(uint32_t self, uint32_t count_at)
{
    const SeasonMove *m = season_move_of("jap_j1");
    uint32_t table = cpu.eax;
    int rounds = readable(count_at) ? (int16_t)rd16(g_mem, count_at) : 0, days[16];
    if (!m || !season_sizes_on() || !readable(table) || !readable(self) || rounds < 1 || rounds > 16) return;
    int base = (int16_t)rd16(g_mem, self + COMP_YEAR), l = season_move_long_edition(m);
    if (!l || base < l || (season_start_year() < l && !season_changing_rules())) return;
    for (int r = 0; r < rounds; r++) {
        uint32_t at = table + (uint32_t)r * ROUND_SIZE + 3u;
        days[r] = season_template_day(base, (int8_t)g_mem[at + 2], (int16_t)rd16(g_mem, at));
    }
    int weeks = season_move_cup_weeks(days, rounds, season_move_day(base, base, 8, 1));
    for (int r = 0; weeks && r < rounds; r++)
        for (int k = 0; k < 2; k++) {
            uint32_t at = table + (uint32_t)r * ROUND_SIZE + (k ? 3u : 0u);
            int yoff, doy, d = season_template_day(base, (int8_t)g_mem[at + 2], (int16_t)rd16(g_mem, at));
            season_template_split(base, d + 7 * weeks, &yoff, &doy);
            wr16(g_mem, at, (uint16_t)doy);
            g_mem[at + 2] = (uint8_t)(int8_t)yoff;
        }
    if (weeks && logging())
        fprintf(stderr, "recomp: calendar: %s %d: its %d rounds move %d weeks\n", season_change_file(self), base, rounds,
                weeks);
}

/* The J League Cup's rounds 0x665640 (wrap in season_kind_cups.c): after the cup engine's table. */
void season_calendar_move_cup_dates(uint32_t self, uint32_t count_at) { cup_dates(self, count_at); }

void o_00666020(void);
RT_WRAP(00666020, jap_super_rounds)
{
    uint32_t self = cpu.ecx, count_at = rt_arg(1);
    o_00666020();
    if (!rt_unwinding) cup_dates(self, count_at);
}

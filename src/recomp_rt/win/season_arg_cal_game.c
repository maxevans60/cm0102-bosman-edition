/* The calendar of the Argentine leagues in the game (season_arg_cal.h).
 *
 * The change of 1 August is the original's: game_season_update_pass 0x5d5ae0 starts each complete competition of entry 8
 * (0x5d5ccb..0x5d5d1c). The change of January is this file's: both leagues complete, from 5 January of the year of the
 * next edition, season_change_late_start of ArgPrm and then of ArgSecond. ArgPrm::start_new_season 0x4056f0 makes the
 * exchange with the third division (0x4068d0 at 0x40573f), the chain (0x68a980 at 0x405760 and 0x40577c) and the size step
 * (free_table at 0x405789), and only then adds 1 to its edition (inc word [esi+0x40] at 0x4057d9). So for the change both
 * leagues hold the next edition less one, and the lookups below give that year the row of the edition that ends.
 *
 * The relegation averages hold no edition: ArgPrm::update_relegation_averages 0x406570 moves the three seasons of points
 * one place on at a change (0x406651..0x406699), so each edition is one season of them. */
#include "win.h"
#include "season.h"
#include "season_arg_cal.h"
#include "season_change.h"
#include "season_league.h"
#include "season_sizes.h"
#include "season_template.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ENTRY_ARGENTINA_DAY (0xb63fa0u + 0x15u)     /* the update day of entry 8 (0x66791f) */
#define KEY_PRM 0x9cf654u           /* the record id of each division (0x8322a4, 0x8322f9), and the objects by it (0x405765) */
#define KEY_SECOND 0x9cf658u
#define COMP_OBJECTS 0xadadfcu
#define COMP_CLUBS 0x3eu
#define COMP_YEAR 0x40u
#define COMP_DATES 0xa9u            /* s16 the records of the template */
#define COMP_TEMPLATE 0xbau         /* the template: 0x41 bytes a record, +0 s16 day, +2 s16 year offset; it is in the save
                                     * (League::save_to_temp_file 0x6891c0) */
#define DATE_SIZE 0x41u
#define GAME_DATE 0xae2c90u         /* s16 day of the year, s16 year */

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }
static int game_year(void) { return (int16_t)rd16(g_mem, GAME_DATE + 2); }
static int game_doy(void) { return (int16_t)rd16(g_mem, GAME_DATE); }
static int year_of(uint32_t obj) { return (int16_t)rd16(g_mem, obj + COMP_YEAR); }
static int is_file(const char *file) { return file && (!strcmp(file, "arg_prm") || !strcmp(file, "arg_second")); }

/* The calendar acts in a season game with a rules table only: with no table the base game stays the original (L2), as
 * season_comps_def_held does for the new competitions. */
int season_arg_cal_on(void) { return season_sizes_on() && season_rules_count(); }

int season_arg_cal_is(uint32_t obj) { return readable(obj) && is_file(season_change_file(obj)); }

static uint32_t league(const char *file)
{
    uint32_t table = rd32(g_mem, COMP_OBJECTS);
    int32_t key = (int32_t)rd32(g_mem, strcmp(file, "arg_prm") ? KEY_SECOND : KEY_PRM);
    uint32_t obj = readable(table) && key >= 0 ? rd32(g_mem, table + 4u * (uint32_t)key) : 0;
    return readable(obj) && !strcmp(season_change_file(obj), file) ? obj : 0;
}

/* The change being made. */
static struct { int on; SeasonArgEdition from, to; } change;

/* The first date of a league's template, in days from 1 January of its edition, or INT32_MIN. */
static int first_day(uint32_t obj)
{
    uint32_t t = rd32(g_mem, obj + COMP_TEMPLATE);
    int n = (int16_t)rd16(g_mem, obj + COMP_DATES), best = INT32_MIN;
    for (int i = 0; readable(t) && i < n && i < SEASON_TEMPLATE_MAX; i++) {
        uint32_t r = t + (uint32_t)i * DATE_SIZE;
        int d = season_template_day(year_of(obj), (int16_t)rd16(g_mem, r + 2), (int16_t)rd16(g_mem, r));
        if (best == INT32_MIN || d < best) best = d;
    }
    return best;
}

/* The edition that the leagues play now. 0 when Argentina is not selected or the Primera is being made. */
static int current(SeasonArgEdition *e)
{
    uint32_t prm = league("arg_prm");
    int day = prm ? first_day(prm) : INT32_MIN;
    if (!prm || day == INT32_MIN) return 0;
    e->edition = year_of(prm);
    e->mode = season_arg_cal_made(e->edition, day, (int16_t)rd16(g_mem, prm + COMP_CLUBS),
                                  season_start_year(), season_changing_rules());
    return 1;
}

/* The edition of a year for a lookup. */
static SeasonArgEdition edition_of(int year)
{
    SeasonArgEdition e, next;
    int changing = season_changing_rules();
    if (change.on) {
        if (year == change.to.edition) return change.to;
        if (year == change.to.edition - 1 || year == change.from.edition) return change.from;
        next = season_arg_cal_next(change.to, changing);
        if (year == change.to.edition + 1) return next;
    } else if (!season_change_is_creating() && current(&e)) {
        if (year == e.edition) return e;
        next = season_arg_cal_next(e, changing);
        if (year == e.edition + 1 || year == next.edition) return next;
    } else if (year == season_start_year()) {
        return season_arg_cal_first(year);
    }
    e.edition = year;
    e.mode = season_arg_cal_natural(year, season_start_year(), changing);
    return e;
}

const SeasonRule *season_arg_cal_move_row(const char *file, int year)
{
    if (!is_file(file) || !season_arg_cal_on()) return NULL;
    /* With changing rules off a lookup is of the start season (row_now, season_sizes.c). */
    int n, season = season_arg_cal_row(edition_of(year), &n);
    const SeasonRule *r = season_rules_find(season, file, n);
    if (r) return r;
    season = season_rules_last_season(season, file);
    return season ? season_rules_find(season, file, 0) : NULL;
}

int season_arg_cal_row_season(const char *file, const SeasonRule *r)
{
    if (is_file(file) && r == season_rules_find(2013, file, 1) && season_league_real_starts(r, 2014)) return SEASON_ARG_TRANSITION;
    return r->season;
}

int season_arg_cal_names_season(const char *file, int season)
{
    const SeasonRule *r = season_arg_cal_move_row(file, season);
    return r ? r->season : season;
}

int season_arg_cal_transition(uint32_t obj)
{
    return season_arg_cal_is(obj) && season_sizes_row_season(obj, season_change_file(obj)) == SEASON_ARG_TRANSITION;
}

int season_arg_cal_change_day(uint32_t obj, int entry_day)
{
    SeasonArgEdition e;
    if (!season_arg_cal_on() || !season_arg_cal_is(obj) || !current(&e)) return entry_day;
    return season_arg_cal_january(e, season_changing_rules()) ? SEASON_ARG_JANUARY_DAY : entry_day;
}

/* ---- The dates ---- */

/* The weekday of most of n days, and a record of it. */
static int weekday_of(int base, const int *days, int n, int *record)
{
    int count[7] = {0}, first[7] = {0}, best = 6;
    for (int i = n - 1; i >= 0; i--) {
        int w = season_template_weekday(base, days[i]);
        count[w]++;
        first[w] = i;
    }
    for (int w = 0; w < 7; w++)
        if (count[w] > count[best]) best = w;
    *record = first[best];
    return best;
}

/* The edition that a league's template is made for: the one of the change or of the new game, or the one played. */
static SeasonArgEdition making(int base) { return edition_of(base); }

static int window_of(SeasonArgEdition e)
{
    return season_changing_rules() ? e.edition : season_arg_cal_first(season_start_year()).edition;
}

int season_arg_cal_template(uint32_t prm, int half, int halves, uint32_t old, int have, uint32_t *block, int *count)
{
    int base = year_of(prm), days[SEASON_TEMPLATE_MAX], out[SEASON_TEMPLATE_MAX], record;
    SeasonArgEdition e = making(base);
    if (!season_arg_cal_on() || e.mode == SEASON_ARG_WINTER || have < 1 || have > SEASON_TEMPLATE_MAX) return 0;
    for (int i = 0; i < have; i++) {
        uint32_t r = old + (uint32_t)i * DATE_SIZE;
        days[i] = season_template_day(base, (int16_t)rd16(g_mem, r + 2), (int16_t)rd16(g_mem, r));
    }
    int w = weekday_of(base, days, have, &record);
    int n = season_arg_cal_days(e, window_of(e), 0, half, halves, w, out, SEASON_TEMPLATE_MAX);
    if (n < 2) return 0;
    uint32_t b = season_sizes_game_malloc((uint32_t)n * DATE_SIZE);
    if (rt_unwinding || !b) return 0;
    for (int i = 0; i < n; i++) {
        uint32_t to = b + (uint32_t)i * DATE_SIZE;
        int yoff, doy;
        memcpy(g_mem + to, g_mem + old + (uint32_t)record * DATE_SIZE, DATE_SIZE);
        season_template_split(base, out[i], &yoff, &doy);
        wr16(g_mem, to, (uint16_t)doy);
        wr16(g_mem, to + 2, (uint16_t)yoff);
    }
    *block = b;
    *count = n;
    return 1;
}

int season_arg_cal_move_days(uint32_t obj, const char *file, int base, const int *days, int n, int *out_days, int *out_from)
{
    if (!season_arg_cal_on() || !readable(obj) || !file || strcmp(file, "arg_second") || n < 1) return 0;
    SeasonArgEdition e = making(base);
    int record, w = weekday_of(base, days, n, &record);
    int k = season_arg_cal_days(e, window_of(e), 1, -1, 0, w, out_days, SEASON_TEMPLATE_MAX);
    for (int i = 0; i < k; i++) out_from[i] = record;
    return k;
}

/* ---- The change ---- */

/* Both leagues to the next edition less one: their start_new_season adds 1. */
static void open_change(SeasonArgEdition from)
{
    const char *const files[2] = {"arg_prm", "arg_second"};
    change.on = 1;
    change.from = from;
    change.to = season_arg_cal_next(from, season_changing_rules());
    for (int i = 0; i < 2; i++) {
        uint32_t obj = league(files[i]);
        if (obj && year_of(obj) == from.edition) wr16(g_mem, obj + COMP_YEAR, (uint16_t)(change.to.edition - 1));
    }
    if (change.to.edition != from.edition + 1 || change.to.mode != from.mode)
        fprintf(stderr, "recomp: calendar: Argentina: edition %d (%s), after %d (%s)\n", change.to.edition,
                change.to.mode == SEASON_ARG_TRANS ? "the transition" : change.to.mode == SEASON_ARG_YEAR ? "a calendar year" :
                change.to.mode == SEASON_ARG_SHORT ? "the short season" : "August to June", from.edition,
                from.mode == SEASON_ARG_WINTER ? "August to June" : from.mode == SEASON_ARG_TRANS ? "the transition" :
                from.mode == SEASON_ARG_YEAR ? "a calendar year" : "the short season");
}

/* A league that did not start (its season was not complete) gets its edition back. */
static void close_change(void)
{
    const char *const files[2] = {"arg_prm", "arg_second"};
    if (!change.on) return;
    for (int i = 0; i < 2; i++) {
        uint32_t obj = league(files[i]);
        if (obj && year_of(obj) == change.to.edition - 1) wr16(g_mem, obj + COMP_YEAR, (uint16_t)change.from.edition);
    }
    change.on = 0;
}

/* The stages of a league are complete: check_complete (vtable +0x10, (1, 1)), as all_stages_complete 0x48ce10 asks at
 * 0x48ce25. That function itself is no test of ArgSecond: it is false for a league with a division above (+0x1c, 0x48ce13). */
static int complete(uint32_t obj)
{
    Cpu saved = cpu;
    uint32_t a[2] = {1, 1};
    cpu.ecx = obj;
    uint32_t r = rt_callback(rd32(g_mem, rd32(g_mem, obj) + 0x10u), 2, a);
    if (!rt_unwinding) cpu = saved;
    return !rt_unwinding && (r & 0xffu);
}

static int both_complete(void)
{
    uint32_t prm = league("arg_prm"), second = league("arg_second");
    return prm && second && complete(prm) && !rt_unwinding && complete(second) && !rt_unwinding;
}

static int holding;

static void hold(int on)
{
    uint32_t prm = league("arg_prm"), second = league("arg_second");
    holding = on;
    if (prm) season_change_hold(prm, on);
    if (second) season_change_hold(second, on);
}

void season_arg_cal_comps_made(void)
{
    change.on = 0;
    holding = 0;
}

void season_arg_cal_daily(void)
{
    SeasonArgEdition e;
    close_change();
    if (game_doy() != (int16_t)rd16(g_mem, ENTRY_ARGENTINA_DAY) || !season_arg_cal_on() || !current(&e)) return;
    if (season_arg_cal_january(e, season_changing_rules()) || !both_complete()) {
        if (!rt_unwinding) hold(1);
    }
}

void season_arg_cal_before(uint32_t comp, const char *file)
{
    SeasonArgEdition e;
    if (!comp || !is_file(file) || change.on || !season_arg_cal_on() || !current(&e)) return;
    open_change(e);
}

void season_arg_cal_after(uint32_t comp, const char *file)
{
    if (comp && file && !strcmp(file, "arg_second") && change.on && year_of(comp) == change.to.edition) close_change();
}

void season_arg_cal_january_day(void)
{
    SeasonArgEdition e, to;
    if (holding) hold(0);
    if (change.on || !season_arg_cal_on() || season_change_is_creating() || !current(&e)) return;
    to = season_arg_cal_next(e, season_changing_rules());
    int january = season_arg_cal_january(e, season_changing_rules());
    if (game_year() < to.edition || (game_year() == to.edition && game_doy() < (january ? SEASON_ARG_JANUARY_DAY : SEASON_ARG_AUGUST_DAY + 1)))
        return;
    if (!both_complete()) return;
    uint32_t prm = league("arg_prm"), second = league("arg_second");
    open_change(e);
    int started = season_change_late_start(prm);
    if (rt_unwinding) return;
    if (started && year_of(second) != to.edition) season_change_late_start(second);
    if (rt_unwinding) return;
    close_change();
}

/* ---- A new game ----
 *
 * The creator gives both constructors the game year (0x8322a4..0x8322c1 and 0x8322f9..0x832316; thiscall (year, record),
 * ret 8). A game that starts in 2020 has no Argentine league before 2021 (season_arg_cal_first). */
static void ctor(void (*original)(void))
{
    if (season_change_is_creating() && season_arg_cal_on()) {
        uint32_t slot = cpu.esp + 4, arg = rd32(g_mem, slot);
        int start = season_start_year(), first = season_arg_cal_first(start).edition;
        if ((int16_t)(arg & 0xffffu) == start && first != start)
            wr32(g_mem, slot, (arg & 0xffff0000u) | ((uint32_t)first & 0xffffu));
    }
    original();
}

void o_00404250(void);
void o_00406bf0(void);
RT_WRAP(00404250, arg_prm_ctor) { ctor(o_00404250); }
RT_WRAP(00406bf0, arg_second_ctor) { ctor(o_00406bf0); }

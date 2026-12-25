/* A match moved for a call-up stays before its competition's season change (O288: the Danish Superliga stalled one
 * season). */
#include "intl_news.h"
#include "win.h"
#include "season.h"
#include "season_nat_qual.h"
#include "../rt.h"
#include "../rt_host.h"
#include "season_bra_champ.h"
#include "season_subgroups.h"
#include "season_jap_vision.h"
#include "season_den_groups.h"
#include "season_change.h"
#include "season_cup_forms_game.h"
#include "season_tie_legs.h"
#include "season_names.h"
#include "fixture_season_end.h"
#include "duty_log.h"
#include "season_ned_playoff.h"
#include "season_arg_cal.h"
#include "season_sizes_arg.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ENTRIES 0x00b63d60u     /* league table entries, 0x48 bytes each (0x5d5bc8) */
#define ENTRY_SIZE 0x48u
#define ENTRY_COUNT 35
#define ENTRY_UPDATE_DAY 0x15u
#define COMP_OBJECTS 0x00adadfcu
#define TODAY 0x00ae2c90u       /* Date: day of the year +0, year +2 */
#define LEG_CHECKS 0x00ae2a48u  /* LLIST: count (word) +0, head +2, tail +6 */
#define ADD_TRIES 0x00ae2a40u   /* add_fixture's try count (word) */
#define FIX_COMP 0x14u          /* the competition's record */
#define FIX_YEAR 0x28u
#define FIX_DAY 0x2au
#define FIX_PRIORITY 0x3au
#define FIX_SLICE 0x3fu
#define FIX_CODE 0x30u          /* the round code (comp_util_get_round_variant 0x4b0850) */

/* The moves of a fixture that the rule covers: the return addresses of the call of 0x5ab510, of the add_fixture that
 * follows it and of the queue_fixture_moved_news after that (0 for none). */
typedef struct {
    uint32_t new_date, add, news;
    const char *what;
    int cup_only;               /* 1: only a cup tie's next round bound applies, other fixtures keep the original */
} MoveSite;
static const MoveSite SITES[] = {
    {0x005abbd7u, 0x005abbe1u, 0x005abbf0u, "call-up"},              /* 0x5abb10: 0x5abbd2, 0x5abbdc, 0x5abbeb */
    {0x005aa973u, 0x005aa97du, 0, "clash"},                         /* add_fixture moves the new fixture: 0x5aa96e, 0x5aa978 */
    {0x005aaa2au, 0x005aaa38u, 0x005aaa4bu, "clash"},               /* add_fixture moves a weaker stored one: 0x5aaa25, 0x5aaa33, 0x5aaa46 */
    {0x005ae561u, 0x005ae56fu, 0x005ae57eu, "same-day clash"},      /* resolve_same_day_clash: 0x5ae55c, 0x5ae56a, 0x5ae579 */
    {0x005ae5ddu, 0x005ae5ebu, 0x005ae5fau, "same-day clash"},      /* resolve_same_day_clash: 0x5ae5d8, 0x5ae5e6, 0x5ae5f5 */
    {0, 0x005aeddbu, 0x005aedf1u, "nearby"},                        /* move_nearby_club_fixtures, no 0x5ab510 */
    {0x005aa72eu, 0, 0, "past date", 1},                            /* add_fixture, a date before today: 0x5aa729 */
};
#define SITE_NEARBY 5
#define SITE_COUNT ((int)(sizeof SITES / sizeof SITES[0]))

#define DATE_NEW 0x00549ef0u            /* Date::Date (day of the year, year), ret 8 */
#define DATE_WEEKDAY 0x0054a3f0u        /* Date::get_weekday, 0 Monday..6 Sunday */
#define TIME_SLICE 0x005af2f0u          /* FIXTURE_MANAGER::get_time_slice (comp, weekday), ret 8 */
#define FIND_CLASHES 0x005ad780u        /* FIXTURE_MANAGER::find_fixture_clashes (fixture, &severity, flag), ret 0xc */
#define LIST_FREE 0x0068d040u           /* LLIST::~LLIST */
#define GAME_DELETE 0x00944c94u         /* operator delete, cdecl */
#define LIST_REMOVE_NODE 0x0068d280u    /* LLIST::remove_node (node), ret 4 */

static uint32_t kept;           /* the fixture that keeps its date, from its 0x5ab510 call to its add (and news) */
static int kept_site;

/* RECOMP_TEST_FIXTURE_HOLD: 0 off, 1 "log", 2 "1" (forced). */
static int test_mode(void)
{
    static int mode = -1;
    if (mode < 0) {
        const char *v = getenv("RECOMP_TEST_FIXTURE_HOLD");
        mode = !v ? 0 : !strcmp(v, "log") ? 1 : !strcmp(v, "1") ? 2 : 0;
    }
    return mode;
}

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

static uint32_t call_this(uint32_t fn, uint32_t self, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, n, args);
    if (!rt_unwinding) cpu = saved;
    return r;
}

/* The update day of the entry that holds the competition of record rec, or -1. */
static int update_day(uint32_t rec)
{
    uint32_t table = rd32(g_mem, COMP_OBJECTS);
    if (!readable(rec) || !readable(table)) return -1;
    int32_t id = (int32_t)rd32(g_mem, rec);
    if (id < 0 || id > 0xffff) return -1;
    uint32_t obj = rd32(g_mem, table + 4u * (uint32_t)id);
    if (!readable(obj)) return -1;
    uint32_t comps[128];
    for (int e = 0; e < ENTRY_COUNT; e++) {
        int n = season_change_entry_comps(e, comps, 128);
        for (int i = 0; i < n; i++)
            if (comps[i] == obj)
                return season_arg_cal_change_day(obj, (int16_t)rd16(g_mem, ENTRIES + ENTRY_SIZE * (uint32_t)e + ENTRY_UPDATE_DAY));
    }
    return -1;
}

static int before(int y1, int d1, int y2, int d2) { return y1 < y2 || (y1 == y2 && d1 < d2); }

/* A tie of a cup round with a next round: 1 with the next round's match day in *y and *d. */
#define FIX_HOME 0x1cu
#define FIX_AWAY 0x20u
#define CUP_STAGE_VTABLE 0x00969468u  /* Cup_Stage (0x522e80) */
static int cup_next_round(uint32_t cup, uint32_t home, uint32_t away, int playoff, int *y, int *d)
{
    uint32_t rounds_at = rd32(g_mem, cup + 0xa3u), ties_at = rd32(g_mem, cup + 0xadu), places = rd32(g_mem, cup + 0xa7u);
    int rounds = (int16_t)rd16(g_mem, cup + 0x3cu);
    if (rounds < 2 || rounds > 32 || !readable(rounds_at) || !readable(ties_at) || !readable(places)) return 0;
    for (int r = 0; r + 1 < rounds; r++) {
        uint32_t ties = rd32(g_mem, ties_at + 4u * (uint32_t)r);
        int n = (int16_t)rd16(g_mem, rounds_at + 0x68u * (uint32_t)r + 0x1au);
        if (!readable(ties) || n < 1 || n > 512) continue;
        for (int k = 0; k < n; k++) {
            uint32_t tie = ties + 0x35u * (uint32_t)k;
            int h = (int16_t)rd16(g_mem, tie), a = (int16_t)rd16(g_mem, tie + 2u);
            if (!g_mem[tie + 0x34u] || h < 0 || a < 0) continue;
            uint32_t ch = rd32(g_mem, places + 6u * (uint32_t)h), ca = rd32(g_mem, places + 6u * (uint32_t)a);
            if (!((ch == home && ca == away) || (ch == away && ca == home))) continue;
            uint32_t next = rounds_at + 0x68u * (uint32_t)(r + 1);
            if (playoff && (rd16(g_mem, next + 0x0du) & 0x200u)) {
                /* A play-off round of fixed pairs. */
                *d = (int16_t)rd16(g_mem, next);
                *y = (int16_t)rd16(g_mem, cup + 0x40u) + (int8_t)g_mem[next + 2u];
            } else {
                *d = (int16_t)rd16(g_mem, next + 3u);
                *y = (int16_t)rd16(g_mem, cup + 0x40u) + (int8_t)g_mem[next + 5u];
            }
            return *d >= 0 && *d < 366;
        }
    }
    return 0;
}

static int next_round_day(uint32_t rec, uint32_t fix, int *y, int *d)
{
    uint32_t table = rd32(g_mem, COMP_OBJECTS);
    if (!readable(rec) || !readable(table)) return 0;
    int32_t id = (int32_t)rd32(g_mem, rec);
    if (id < 0 || id > 0xffff) return 0;
    uint32_t obj = rd32(g_mem, table + 4u * (uint32_t)id);
    uint32_t home = rd32(g_mem, fix + FIX_HOME), away = rd32(g_mem, fix + FIX_AWAY);
    if (!readable(obj) || !home || !away) return 0;
    if (cup_next_round(obj, home, away, 0, y, d)) return 1;         /* a cup: a league has no tie there */
    /* A league's play-off is a Cup_Stage in the league's stage array (+0xc, count +0x2c), with the league's record:
     * the play-offs of season_playoffs.c and the Dutch nacompetitie (sp2021, 2022/23. */
    uint32_t stages = rd32(g_mem, obj + 0x0cu);
    int count = (int32_t)rd32(g_mem, obj + 0x2cu), slots = season_ned_playoff_slots(obj);
    /* Item 307. */
    if (count < slots) count = slots;
    if (!readable(stages) || count < 1 || count > 16) return 0;
    for (int i = 0; i < count; i++) {
        uint32_t st = rd32(g_mem, stages + 4u * (uint32_t)i);
        if (readable(st) && rd32(g_mem, st) == CUP_STAGE_VTABLE && rd32(g_mem, st + 4u) == rd32(g_mem, obj + 4u) &&
            rd16(g_mem, st + 0x40u) == rd16(g_mem, obj + 0x40u) && cup_next_round(st, home, away, 1, y, d))
            return 2;
    }
    return 0;
}

static int days_in(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0 ? 366 : 365; }

/* 1 when day d of year y is free for the fixture: it gets that date and the slice of get_time_slice, and
 * find_fixture_clashes finds no clash. */
static int free_day(uint32_t manager, uint32_t fix, int y, int d)
{
    uint32_t esp = cpu.esp;
    cpu.esp -= 0x40u;
    uint32_t date = cpu.esp + 0x20u, sev = cpu.esp + 0x30u;
    uint32_t a[3] = {(uint32_t)d, (uint32_t)y, 0};
    call_this(DATE_NEW, date, 2, a);
    int weekday = rt_unwinding ? 0 : (int)call_this(DATE_WEEKDAY, date, 0, a);
    int ok = 0;
    if (!rt_unwinding) {
        wr16(g_mem, fix + FIX_YEAR, (uint16_t)y);
        wr16(g_mem, fix + FIX_DAY, (uint16_t)d);
        a[0] = rd32(g_mem, fix + FIX_COMP);
        a[1] = (uint32_t)(int16_t)weekday;
        g_mem[fix + FIX_SLICE] = (uint8_t)call_this(TIME_SLICE, manager, 2, a);
    }
    if (!rt_unwinding) {
        wr32(g_mem, sev, 0);
        a[0] = fix;
        a[1] = sev;
        a[2] = 0;
        uint32_t list = call_this(FIND_CLASHES, manager, 3, a);
        int severity = (int32_t)rd32(g_mem, sev);
        ok = (!list && !severity) || severity == 1 || (int8_t)g_mem[fix + FIX_PRIORITY] > severity;
        if (list && !rt_unwinding) {
            call_this(LIST_FREE, list, 0, a);
            a[0] = list;
            if (!rt_unwinding) rt_callback(GAME_DELETE, 1, a);
        }
    }
    if (!rt_unwinding) cpu.esp = esp;
    return ok;
}

/* Test log (any RECOMP_TEST_FIXTURE_HOLD test mode): the severity that find_fixture_clashes gives a fixture at its
 * date, and the nations of a national side's teams (club +0x53). */
static void log_clash(uint32_t manager, uint32_t fix)
{
    uint32_t esp = cpu.esp;
    cpu.esp -= 0x40u;
    uint32_t sev = cpu.esp + 0x30u, a[3] = {fix, sev, 0};
    wr32(g_mem, sev, 0);
    uint32_t list = call_this(FIND_CLASHES, manager, 3, a);
    int severity = rt_unwinding ? -1 : (int32_t)rd32(g_mem, sev);
    if (list && !rt_unwinding) {
        call_this(LIST_FREE, list, 0, a);
        a[0] = list;
        if (!rt_unwinding) rt_callback(GAME_DELETE, 1, a);
    }
    if (!rt_unwinding) cpu.esp = esp;
    uint32_t h = rd32(g_mem, fix + FIX_HOME), w = rd32(g_mem, fix + FIX_AWAY);
    uint32_t hn = readable(h) ? rd32(g_mem, h + 0x53u) : 0, wn = readable(w) ? rd32(g_mem, w + 0x53u) : 0;
    fprintf(stderr, "recomp: fixtures: test: clash severity %d, priority %d, %s v %s\n", severity,
            (int8_t)g_mem[fix + FIX_PRIORITY], readable(hn) ? win_str(hn + 4u) : "?",
            readable(wn) ? win_str(wn + 4u) : "?");
}

/* The leg digit of the fixture's round code. */
static int leg_variant(uint32_t fix)
{
    int code = (int16_t)rd16(g_mem, fix + FIX_CODE);
    return code >= 0 && code < 1000 ? code % 10 : 0;
}

/* The other leg of the tie of a leg on day d of year y (item 90): a stored fixture of the same competition (+0) and
 * clubs whose round code is the leg's code + 1 (the second leg of a first leg) or - 1 (the first leg of a second
 * leg). */
#define FIX_HOME_CLUB 0x1cu
#define FIX_AWAY_CLUB 0x20u
#define FIXTURES 0x00ae2a58u            /* the fixture manager */
#define DAY_LIST 0x005ae6a0u            /* fix_man_get_fixture_list_for_date, thiscall (Date *, slice, type) */
#define TYPE_COUNT 0x00b64738u          /* s8: the fixture types of a day (season_friendly_dates.c) */
#define LEG_DAYS 60
/* 1 when year y has a fixture block in memory. */
static int year_in_memory(int y)
{
    uint32_t b = rd32(g_mem, FIXTURES);
    for (int n = 0; readable(b) && n < 100; b = rd32(g_mem, b + 0x112cu), n++)
        if ((int16_t)rd16(g_mem, b + 0x1130u) == y) return 1;
    return 0;
}

static int other_leg(uint32_t fix, int y, int d, int forward, int *ld)
{
    uint32_t manager = rd32(g_mem, FIXTURES);
    if (!readable(manager) || !year_in_memory(y)) return 0;
    int code = (int16_t)rd16(g_mem, fix + FIX_CODE), want = forward ? code + 1 : code - 1;
    uint32_t comp = rd32(g_mem, fix), h = rd32(g_mem, fix + FIX_HOME_CLUB), w = rd32(g_mem, fix + FIX_AWAY_CLUB);
    int types = (int8_t)g_mem[TYPE_COUNT];
    if (types < 2 || types > 40) types = 2;
    for (int k = forward ? 1 : 0; k <= LEG_DAYS && !rt_unwinding; k++) {
        int day = forward ? d + k : d - k;
        if (day < 0 || day >= days_in(y)) break;
        for (int slice = 0; slice < 3 && !rt_unwinding; slice++)
            for (int type = 0; type < types && !rt_unwinding; type++) {
                uint32_t esp = cpu.esp;
                cpu.esp -= 16;
                uint32_t date = cpu.esp;
                wr16(g_mem, date, (uint16_t)day);
                wr16(g_mem, date + 2, (uint16_t)y);
                wr32(g_mem, date + 4, 0);
                uint32_t a[3] = {date, (uint32_t)slice, (uint32_t)type};
                uint32_t list = call_this(DAY_LIST, manager, 3, a);
                if (rt_unwinding) return 0;
                cpu.esp = esp;
                for (uint32_t node = readable(list) ? rd32(g_mem, list + 2) : 0, n = 0; readable(node) && n < 4000;
                     node = rd32(g_mem, node + 6), n++) {
                    uint32_t f = rd32(g_mem, node);
                    if (!readable(f) || rd32(g_mem, f) != comp || (int16_t)rd16(g_mem, f + FIX_CODE) != want) continue;
                    uint32_t fh = rd32(g_mem, f + FIX_HOME_CLUB), fw = rd32(g_mem, f + FIX_AWAY_CLUB);
                    if ((fh == h && fw == w) || (fh == w && fw == h)) {
                        *ld = day;
                        return 1;
                    }
                }
            }
    }
    return 0;
}

void o_005ab510(void);

/* A match that a shared stadium moves to another weekday keeps that day when only weaker matches clash there. */
static const uint32_t MINOR_COMPS[] = {0x009cf794u, 0x009cf684u, 0x009cf798u, 0x009cf6b0u, 0x009cf5d8u, 0x009cf548u};
static uint32_t kept_home, kept_away;   /* the clubs of the last match that keeps its day, for the log below */

static int same_day_keeps(uint32_t fix, uint32_t ret)
{
    if ((ret != 0x005ae561u && ret != 0x005ae5ddu) || !readable(fix) || !season_game_changes()) return 0;
    uint32_t caller = cpu.esp + 8u;                             /* 0x5ae380's esp: the return address, the fixture */
    int top = (int32_t)rd32(g_mem, caller + 0x10u);             /* the top severity of the new day */
    int priority = (int8_t)g_mem[fix + FIX_PRIORITY];
    uint32_t rec = rd32(g_mem, fix + FIX_COMP), given = rd32(g_mem, caller + 0x2e4u);
    if (top >= priority || priority == 9 || (int16_t)rd16(g_mem, ADD_TRIES) >= 10 || !readable(rec) ||
        !readable(given))
        return 0;
    for (int i = 0; i < (int)(sizeof MINOR_COMPS / sizeof MINOR_COMPS[0]); i++)
        if (rd32(g_mem, rec) == rd32(g_mem, MINOR_COMPS[i])) return 0;
    int year = (int16_t)rd16(g_mem, fix + FIX_YEAR), day = (int16_t)rd16(g_mem, fix + FIX_DAY);
    int old_year = (int16_t)rd16(g_mem, given + FIX_YEAR), old_day = (int16_t)rd16(g_mem, given + FIX_DAY);
    int today_year = (int16_t)rd16(g_mem, TODAY + 2u), today = (int16_t)rd16(g_mem, TODAY);
    int min_year = today_year, min_day = today + 2;
    if (min_day >= days_in(min_year)) min_day -= days_in(min_year), min_year++;
    if (before(year, day, min_year, min_day)) return 0;
    if (before(old_year, old_day, year, day)) {
        int last = update_day(rec), v = leg_variant(fix);
        if (v == 3 || v == 4 || year != old_year || (last >= 0 && old_day < last && day >= last)) return 0;
    }
    kept_home = rd32(g_mem, fix + FIX_HOME), kept_away = rd32(g_mem, fix + FIX_AWAY);
    fprintf(stderr, "recomp: fixtures: a same-day clash move of %.40s keeps day %d of %d (clash severity %d, "
                    "priority %d)\n", win_str(rec + 4), day, year, top, priority);
    return 1;
}

/* Test log (RECOMP_CLASH_LOG, names joined by ","): a fixture whose competition's long name (record +4) holds one of
 * the names. clash_log_fix prints the competition, round code (+0x30), date, clubs and priority (+0x3a). */
static int clash_log_match(uint32_t fix)
{
    static const char *want;
    static int read;
    if (!read) want = getenv("RECOMP_CLASH_LOG"), read = 1;
    if (!want || !*want || !readable(fix)) return 0;
    uint32_t rec = rd32(g_mem, fix + FIX_COMP);
    if (!readable(rec)) return 0;
    const char *name = win_str(rec + 4);
    for (const char *w = want; *w;) {
        size_t len = strcspn(w, ",");
        char part[64];
        if (len && len < sizeof part) {
            memcpy(part, w, len);
            part[len] = 0;
            if (strstr(name, part)) return 1;
        }
        w += len + (w[len] == ',');
    }
    return 0;
}

static void clash_log_fix(uint32_t f)
{
    uint32_t rec = rd32(g_mem, f + FIX_COMP), h = rd32(g_mem, f + FIX_HOME), w = rd32(g_mem, f + FIX_AWAY);
    fprintf(stderr, "%.40s code %d day %d/%d prio %d %.30s v %.30s", readable(rec) ? win_str(rec + 4) : "?",
            (int16_t)rd16(g_mem, f + FIX_CODE), (int16_t)rd16(g_mem, f + FIX_DAY), (int16_t)rd16(g_mem, f + FIX_YEAR),
            (int8_t)g_mem[f + FIX_PRIORITY], readable(h) ? win_str(h + 4) : "?", readable(w) ? win_str(w + 4) : "?");
}

static void new_date_body(void);
RT_WRAP(005ab510, fixture_new_date)
{
    uint32_t fix = rt_arg(0), ret = rd32(g_mem, cpu.esp), today = rd32(g_mem, TODAY);
    int logged = clash_log_match(fix);
    int y0 = logged ? (int16_t)rd16(g_mem, fix + FIX_YEAR) : 0, d0 = logged ? (int16_t)rd16(g_mem, fix + FIX_DAY) : 0;
    new_date_body();
    if (!logged || rt_unwinding) return;
    fprintf(stderr, "recomp: clash log: new date from %08x on day %d/%d: ", ret, (int16_t)today, (int16_t)(today >> 16));
    clash_log_fix(fix);
    fprintf(stderr, " (was day %d/%d)\n", d0, y0);
}

/* ---- A state match and the later rounds of a league stage that is being made (F394) ---- League::create_fixtures
 * 0x6835c0 stores a stage's fixtures round by round (add_fixture at 0x683a55). */
#define LEAGUE_ROUND_SEARCH 60
static uint32_t making_league;

uint32_t season_fixtures_league_begin(uint32_t league)
{
    uint32_t outer = making_league;
    making_league = league;
    return outer;
}

void season_fixtures_league_end(uint32_t outer) { making_league = outer; }

static int state_match(uint32_t rec)
{
    uint32_t table = rd32(g_mem, COMP_OBJECTS);
    if (!readable(rec) || !readable(table)) return 0;
    int32_t id = (int32_t)rd32(g_mem, rec);
    if (id < 0 || id > 0xffff) return 0;
    uint32_t obj = rd32(g_mem, table + 4u * (uint32_t)id);
    return readable(obj) && !strncmp(season_change_file(obj), "bra_reg_", 8);
}

static int in_league(uint32_t league, uint32_t club)
{
    uint32_t t = rd32(g_mem, league + 0xb1u);
    int n = (int16_t)rd16(g_mem, league + 0x3eu);
    for (int i = 0; readable(t) && club && i < n && i < 64; i++)
        if (rd32(g_mem, t + 0x3bu * (uint32_t)i) == club) return 1;
    return 0;
}

/* 1 when day d of year y lies within one day of a round of the league. */
static int near_round(uint32_t league, int y, int d)
{
    uint32_t r = rd32(g_mem, league + 0xbau);
    int n = (int16_t)rd16(g_mem, league + 0xa9u), base = (int16_t)rd16(g_mem, league + 0x40u);
    long at = season_cup_forms_day_of(y, d);
    for (int i = 0; readable(r) && i < n && i < 64; i++) {
        uint32_t e = r + 0x41u * (uint32_t)i;
        long rd = season_cup_forms_day_of(base + (int16_t)rd16(g_mem, e + 2u), (int16_t)rd16(g_mem, e));
        if (rd - at <= 1 && at - rd <= 1) return 1;
    }
    return 0;
}

static void clear_of_rounds(uint32_t manager, uint32_t fix, uint32_t ret)
{
    uint32_t league = making_league;
    if (ret != 0x005aaa2au || !readable(league) || !season_changing_rules() || !state_match(rd32(g_mem, fix + FIX_COMP)) ||
        (!in_league(league, rd32(g_mem, fix + FIX_HOME)) && !in_league(league, rd32(g_mem, fix + FIX_AWAY))))
        return;
    int y = (int16_t)rd16(g_mem, fix + FIX_YEAR), d = (int16_t)rd16(g_mem, fix + FIX_DAY);
    uint8_t slice = g_mem[fix + FIX_SLICE];
    if (!near_round(league, y, d)) return;
    for (int k = 1, ty = y, td = d; k <= LEAGUE_ROUND_SEARCH && !rt_unwinding; k++) {
        if (++td >= days_in(ty)) td = 0, ty++;
        if (near_round(league, ty, td)) continue;
        if (free_day(manager, fix, ty, td)) {
            fprintf(stderr, "recomp: fixtures: a match of %.40s moves to day %d of %d, clear of the rounds of a stage "
                            "being made (the clash move gave day %d of %d)\n", win_str(rd32(g_mem, fix + FIX_COMP) + 4),
                    td, ty, d, y);
            return;
        }
    }
    if (rt_unwinding) return;
    wr16(g_mem, fix + FIX_YEAR, (uint16_t)y);              /* none: the original's day */
    wr16(g_mem, fix + FIX_DAY, (uint16_t)d);
    g_mem[fix + FIX_SLICE] = slice;
}

static void new_date_body(void)
{
    uint32_t fix = rt_arg(0), manager = cpu.ecx, ret = rd32(g_mem, cpu.esp);
    if (same_day_keeps(fix, ret)) {
        kept = 0;
        cpu.esp += 8;                                   /* ret 4: the return address and the fixture */
        return;
    }
    int site = 0;
    while (site < SITE_COUNT && SITES[site].new_date != ret) site++;
    if (site == SITE_COUNT || !season_game_changes() || !readable(fix)) {
        o_005ab510();
        return;
    }
    if (test_mode()) {
        log_clash(manager, fix);
        if (rt_unwinding) return;
    }
    kept = 0;               /* a kept fixture's add and news come before the next covered move (none nests there) */
    int year = (int16_t)rd16(g_mem, fix + FIX_YEAR), day = (int16_t)rd16(g_mem, fix + FIX_DAY);
    uint8_t slice = g_mem[fix + FIX_SLICE];
    uint16_t legs = rd16(g_mem, LEG_CHECKS);
    o_005ab510();
    if (rt_unwinding) return;
    clear_of_rounds(manager, fix, ret);                     /* F394 */
    if (rt_unwinding) return;
    uint32_t rec = rd32(g_mem, fix + FIX_COMP);
    int last = update_day(rec);
    int new_year = (int16_t)rd16(g_mem, fix + FIX_YEAR), new_day = (int16_t)rd16(g_mem, fix + FIX_DAY);
    /* The weaker match that add_fixture moves after a kept same-day move (0x5aaa25): one of its clubs is a club
     * of the kept match. */
    uint32_t mh = rd32(g_mem, fix + FIX_HOME), mw = rd32(g_mem, fix + FIX_AWAY);
    if (ret == 0x005aaa2au && kept_home && (mh == kept_home || mh == kept_away || mw == kept_home || mw == kept_away))
        fprintf(stderr, "recomp: fixtures: after a kept same-day move, a match of %.40s moves from day %d of %d to "
                        "day %d of %d\n", win_str(rec + 4), day, year, new_day, new_year);
    if (test_mode())
        fprintf(stderr, "recomp: fixtures: test: a %s move of %.40s from day %d of %d to day %d of %d (update "
                        "day %d)\n", SITES[site].what, win_str(rec + 4), day, year, new_day, new_year, last);
    if (test_mode() == 2 && new_year == year && new_day > day) last = new_day;
    int last_year = day < last ? year : year + 1;
    /* A cup tie stays before its next round's match day (jap-cup-stall). */
    int round_year, round_day, kind = next_round_day(rec, fix, &round_year, &round_day);
    int cup_tie = kind && before(year, day, round_year, round_day);
    if (cup_tie && (last < 0 || SITES[site].cup_only || before(round_year, round_day, last_year, last)))
        last_year = round_year, last = round_day;
    else
        cup_tie = 0;
    /* A leg stays before the other leg of its tie (item 90; the bounds above are later days). */
    int variant = leg_variant(fix);                         /* 3 a first leg, 4 a second leg */
    int leg_year = year, leg_day, leg = variant == 3 && other_leg(fix, year, day, 1, &leg_day) && !rt_unwinding;
    /* F393: a first leg that Cup::create_tie_fixtures stores now, before its second leg: the second leg's day. */
    if (!leg && variant == 3 && !rt_unwinding && season_tie_first_leg_bound(fix, &leg_year, &leg_day) &&
        before(year, day, leg_year, leg_day))
        leg = 1;
    int prev_year = year, prev_day, prev = variant == 4 && !rt_unwinding && other_leg(fix, year, day, 0, &prev_day);
    if (rt_unwinding) return;
    if (test_mode())
        fprintf(stderr, "recomp: fixtures: test: other leg %d (day %d of %d), previous leg %d (day %d of %d); comp %d "
                        "code %d clubs %d %d\n", leg, leg ? leg_day : -1, leg ? leg_year : -1, prev, prev ? prev_day : -1,
                prev ? prev_year : -1, (int32_t)rd32(g_mem, fix), (int16_t)rd16(g_mem, fix + FIX_CODE),
                (int32_t)rd32(g_mem, fix + 0x10u), (int32_t)rd32(g_mem, fix + 0xcu));
    if (SITES[site].cup_only && !cup_tie && !leg) return;
    if (leg && (last < 0 || before(leg_year, leg_day, last_year, last) || (leg_year == last_year && leg_day == last))) {
        last_year = leg_year, last = leg_day;
        cup_tie = 0;            /* the other leg bounds it: no fallback past it */
    } else {
        leg = 0;
    }
    if (last < 0) return;
    uint8_t new_slice = g_mem[fix + FIX_SLICE];
    if (before(new_year, new_day, last_year, last)) return;
    int today_year = (int16_t)rd16(g_mem, TODAY + 2u), today = (int16_t)rd16(g_mem, TODAY);
    const char *name = win_str(rec + 4);
    /* The last free day before the update day, after the old date and not before today + 2 (0x5ab92d). */
    int min_year = today_year, min_day = today + 2;
    if (min_day >= days_in(min_year)) min_day -= days_in(min_year), min_year++;
    for (int y = last_year, d = last - 1;; d--) {
        if (d < 0) y--, d = days_in(y) - 1;
        if (!before(year, day, y, d) || before(y, d, min_year, min_day)) break;
        if (free_day(manager, fix, y, d)) {
            fprintf(stderr, "recomp: fixtures: a match of %.40s moves from day %d of %d to day %d of %d, before its "
                            "%s on day %d (the %s move gave day %d of %d)\n",
                    name, day, year, d, y, leg ? "other leg" : cup_tie ? (kind == 2 ? "next draw" : "next round") : "season change", last,
                    SITES[site].what,
                    new_day, new_year);
            return;
        }
        if (rt_unwinding) return;
    }
    /* A league's play-off tie with no free day before the next draw is not moved past it: it goes on as a league
     * match before the update day (the branches below), mostly keeping its old day before the draw. */
    if (cup_tie && kind == 1) {
        wr16(g_mem, fix + FIX_YEAR, (uint16_t)new_year);
        wr16(g_mem, fix + FIX_DAY, (uint16_t)new_day);
        g_mem[fix + FIX_SLICE] = new_slice;
        fprintf(stderr, "recomp: fixtures: a match of %.40s goes to day %d of %d after its next round on day %d of %d "
                        "(no free day before it, old day %d of %d)\n",
                name, new_day, new_year, last, last_year, day, year);
        return;
    }
    if (!before(today_year, today, year, day)) {
        wr16(g_mem, fix + FIX_YEAR, (uint16_t)new_year);
        wr16(g_mem, fix + FIX_DAY, (uint16_t)new_day);
        g_mem[fix + FIX_SLICE] = new_slice;
        fprintf(stderr, "recomp: fixtures: a match of %.40s goes to day %d of %d after its %s on day %d "
                        "(no free day before it, the old day %d of %d is not in the future)\n",
                name, new_day, new_year, leg ? "other leg" : cup_tie ? "next draw" : "season change", last, day, year);
        return;
    }
    /* A kept date on or before the previous leg of its tie would put the legs out of order (item 90): the first leg
     * was moved to this day while this second leg was not yet stored. */
    if (prev && !before(prev_year, prev_day, year, day)) {
        wr16(g_mem, fix + FIX_YEAR, (uint16_t)new_year);
        wr16(g_mem, fix + FIX_DAY, (uint16_t)new_day);
        g_mem[fix + FIX_SLICE] = new_slice;
        fprintf(stderr, "recomp: fixtures: a match of %.40s goes to day %d of %d after its %s on day %d (its first leg "
                        "is on day %d of %d, its old day %d of %d)\n",
                name, new_day, new_year, leg ? "other leg" : cup_tie ? "next draw" : "season change", last, prev_day, prev_year, day, year);
        return;
    }
    wr16(g_mem, fix + FIX_YEAR, (uint16_t)year);
    wr16(g_mem, fix + FIX_DAY, (uint16_t)day);
    g_mem[fix + FIX_SLICE] = slice;
    if (rd16(g_mem, LEG_CHECKS) == (uint16_t)(legs + 1u)) {
        uint32_t a[1] = {rd32(g_mem, LEG_CHECKS + 6u)};
        call_this(LIST_REMOVE_NODE, LEG_CHECKS, 1, a);
        if (rt_unwinding) return;
    }
    kept = fix;
    kept_site = site;
    fprintf(stderr, "recomp: fixtures: a match of %.40s stays on day %d of %d (no free day before its %s "
                    "on day %d; the %s move gave day %d of %d)\n",
            name, day, year, leg ? "other leg" : cup_tie ? "next draw" : "season change", last, SITES[site].what, new_day, new_year);
}

/* The moves by one day that set the date with no call of 0x5ab510. */
static int tv_kept;
static uint32_t nearby_skip;    /* the copy of a nearby move that is not made, from its remove to its news */
static int nearby_skips;        /* the nearby moves not made, for the test of item 194 */

void o_005abc30(void);
RT_WRAP(005abc30, fixture_remove)
{
    uint32_t ret = rd32(g_mem, cpu.esp), old = rt_arg(0);
    if ((ret == 0x005aec13u || ret == 0x005aedcdu) && season_game_changes() && readable(old)) {
        uint32_t copy = cpu.esp + 8u + 0x38u;           /* the caller's esp after the call, + 0x38 */
        int year = (int16_t)rd16(g_mem, old + FIX_YEAR), day = (int16_t)rd16(g_mem, old + FIX_DAY);
        int new_year = (int16_t)rd16(g_mem, copy + FIX_YEAR), new_day = (int16_t)rd16(g_mem, copy + FIX_DAY);
        int today_year = (int16_t)rd16(g_mem, TODAY + 2u), today = (int16_t)rd16(g_mem, TODAY);
        if (!before(today_year, today, year, day) || !before(today_year, today, new_year, new_day)) {
            nearby_skip = copy;
            nearby_skips++;
            fprintf(stderr, "recomp: fixtures: a match of %.40s stays on day %d of %d (the nearby move gave day %d "
                            "of %d, today is day %d of %d)\n", win_str(rd32(g_mem, old + FIX_COMP) + 4), day, year,
                    new_day, new_year, today, today_year);
            rt_ret_stdcall(0, 1);
            return;
        }
    }
    if (ret != 0x005aedcdu || !season_game_changes() || !readable(old)) {
        if (ret == 0x005abbcbu && duty_log_on()) {      /* the call-up move 0x5abb10 (0x5abbc6) */
            o_005abc30();
            if (!rt_unwinding) duty_log_remove(old, (int)cpu.eax);
            return;
        }
        o_005abc30();
        return;
    }
    uint32_t copy = cpu.esp + 8u + 0x38u;               /* the caller's esp after the call, + 0x38 */
    int year = (int16_t)rd16(g_mem, old + FIX_YEAR), day = (int16_t)rd16(g_mem, old + FIX_DAY);
    int new_year = (int16_t)rd16(g_mem, copy + FIX_YEAR), new_day = (int16_t)rd16(g_mem, copy + FIX_DAY);
    int last = update_day(rd32(g_mem, old + FIX_COMP));
    int last_year = day < last ? year : year + 1;
    int today_year = (int16_t)rd16(g_mem, TODAY + 2u), today = (int16_t)rd16(g_mem, TODAY);
    o_005abc30();
    if (rt_unwinding || last < 0 || before(new_year, new_day, last_year, last) || !before(today_year, today, year, day))
        return;
    wr16(g_mem, copy + FIX_YEAR, (uint16_t)year);
    wr16(g_mem, copy + FIX_DAY, (uint16_t)day);
    g_mem[copy + FIX_SLICE] = g_mem[old + FIX_SLICE];
    kept = copy;
    kept_site = SITE_NEARBY;
    fprintf(stderr, "recomp: fixtures: a match of %.40s stays on day %d of %d (the nearby move gave day %d of %d, on or "
                    "after its season change on day %d)\n", win_str(rd32(g_mem, old + FIX_COMP) + 4), day, year,
            new_day, new_year, last);
}

void o_007861e0(void);
RT_WRAP(007861e0, fixture_tv_news)
{
    if (intl_news_hidden(rt_arg(0), rt_arg(1))) {                 /* hide_international_news (intl_news.c) */
        rt_ret_stdcall(0, 2);
        return;
    }
    uint32_t ret = rd32(g_mem, cpu.esp);
    if ((ret != 0x00685bf8u && ret != 0x00685c10u) || !season_game_changes()) {
        o_007861e0();
        return;
    }
    uint32_t frame = cpu.esp + 12u, fix = frame + 0x50u;       /* the caller's esp after the call (ret 8) */
    if (ret == 0x00685bf8u) {
        tv_kept = 0;
        int year = (int16_t)rd16(g_mem, fix + FIX_YEAR), day = (int16_t)rd16(g_mem, fix + FIX_DAY);
        int new_year = (int16_t)rd16(g_mem, frame + 0x1eu), new_day = (int16_t)rd16(g_mem, frame + 0x1cu);
        int last = update_day(rd32(g_mem, fix + FIX_COMP));
        int last_year = day < last ? year : year + 1;
        int today_year = (int16_t)rd16(g_mem, TODAY + 2u), today = (int16_t)rd16(g_mem, TODAY);
        if (last >= 0 && !before(new_year, new_day, last_year, last) && before(today_year, today, year, day)) {
            wr16(g_mem, frame + 0x1eu, (uint16_t)year);
            wr16(g_mem, frame + 0x1cu, (uint16_t)day);
            tv_kept = 1;
            fprintf(stderr, "recomp: fixtures: a match of %.40s stays on day %d of %d (the TV move gave day %d of %d, on "
                            "or after its season change on day %d)\n", win_str(rd32(g_mem, fix + FIX_COMP) + 4), day,
                    year, new_day, new_year, last);
        }
    }
    if (tv_kept) {
        if (ret == 0x00685c10u) tv_kept = 0;
        rt_ret_stdcall(0, 2);
        return;
    }
    o_007861e0();
}

/* add_fixture 0x5aa680 (its wrap is in season_kind_cup_breaks.c): the call at 0x5abbdc for a kept fixture inserts it
 * on its old date with flag 0 and the try count at 10, so the clash code does not move it again. */
void o_005aa680(void);

/* The test of item 194 (RECOMP_TEST_NEARBY_TODAY=1, tests/seasons/fixture_nearby_today_run.py). */
#define NEARBY_MOVE 0x005ae9d0u
#define FIX_SIZE 0x4fu
#define NEARBY_SKIPS 0x005c6710u        /* Friendly::is_friendly_competition, thiscall (comp record) */
#define NEARBY_SKIPS_THIS 0x00ae2c74u
#define TEST_TRIES 32

/* The matches of day d of year y that the move acts on, into out (at most max); or 1 when m is among them. */
static int matches_on(uint32_t manager, int y, int d, uint32_t m, uint32_t *out, int max)
{
    int types = (int8_t)g_mem[TYPE_COUNT], k = 0;
    if (types < 2 || types > 40) types = 2;
    for (int slice = 0; slice < 3 && !rt_unwinding; slice++)
        for (int type = 0; type < types && !rt_unwinding; type++) {
            uint32_t esp = cpu.esp;
            cpu.esp -= 16;
            uint32_t date = cpu.esp;
            wr16(g_mem, date, (uint16_t)d);
            wr16(g_mem, date + 2, (uint16_t)y);
            wr32(g_mem, date + 4, 0);
            uint32_t a[3] = {date, (uint32_t)slice, (uint32_t)type};
            uint32_t list = call_this(DAY_LIST, manager, 3, a);
            cpu.esp = esp;
            if (rt_unwinding) return 0;
            for (uint32_t node = readable(list) ? rd32(g_mem, list + 2) : 0, n = 0; readable(node) && n < 4000;
                 node = rd32(g_mem, node + 6), n++) {
                uint32_t f = rd32(g_mem, node);
                if (!readable(f)) continue;
                if (m) {
                    if (f == m) return 1;
                    continue;
                }
                uint32_t club = rd32(g_mem, f + FIX_HOME_CLUB), nation = readable(club) ? rd32(g_mem, club + 0x53u) : 0;
                uint32_t rec = rd32(g_mem, f + FIX_COMP), arg[1] = {rec};
                if (k < max && readable(nation) && g_mem[nation + 0x11cu] && readable(rec) &&
                    !call_this(NEARBY_SKIPS, rd32(g_mem, NEARBY_SKIPS_THIS), 1, arg) && !rt_unwinding)
                    out[k++] = f;
            }
        }
    return m ? 0 : k;
}

static void nearby_today_test(void)
{
    static int state = -1;                      /* -1 not read, 0 off or done, 1 waits, 2 runs */
    if (state < 0) {
        const char *v = getenv("RECOMP_TEST_NEARBY_TODAY");
        state = v && *v == '1';
    }
    if (state != 1) return;
    uint32_t manager = rd32(g_mem, FIXTURES);
    int y = (int16_t)rd16(g_mem, TODAY + 2u), d = (int16_t)rd16(g_mem, TODAY);
    if (!readable(manager) || !year_in_memory(y) || d < 2) return;
    state = 2;
    uint32_t cand[TEST_TRIES];
    int n = matches_on(manager, y, d, 0, cand, TEST_TRIES);
    for (int i = 0; i < n && !rt_unwinding; i++) {
        uint32_t m = cand[i];
        if (!matches_on(manager, y, d, m, NULL, 0) || (int16_t)rd16(g_mem, m + FIX_DAY) != d) continue;
        int skips = nearby_skips;
        uint32_t esp = cpu.esp;
        cpu.esp -= 0x100u;
        uint32_t copy = cpu.esp;
        memcpy(g_mem + copy, g_mem + m, FIX_SIZE);
        wr16(g_mem, copy + FIX_DAY, (uint16_t)(d - 2));
        uint32_t a[1] = {copy};
        char name[48];
        snprintf(name, sizeof name, "%.40s", win_str(rd32(g_mem, m + FIX_COMP) + 4));
        call_this(NEARBY_MOVE, manager, 1, a);
        cpu.esp = esp;
        if (rt_unwinding) return;
        int kept = matches_on(manager, y, d, m, NULL, 0) && (int16_t)rd16(g_mem, m + FIX_DAY) == d;
        if (kept && nearby_skips == skips) continue;           /* the move did not act on this match */
        fprintf(stderr, "recomp: test nearby today: a match of %s on day %d of %d, the nearby move of a copy on day "
                        "%d (try %d)\n", name, d, y, d - 2, i + 1);
        fprintf(stderr, "recomp: test nearby today: the match of today %s\n", kept ? "stays on today" : "is moved");
        state = 0;
        return;
    }
    state = 1;
}

void fixture_season_end_add_fixture(void)
{
    /* 0.7.3 item 291 and 0.7.4 S14: a round of two zones or subgroups with no match here (one club twice) */
    if (season_arg_second_drop_fixture(rt_arg(0)) || season_subgroups_drop_fixture(rt_arg(0)) ||
        season_jap_vision_drop_fixture(rt_arg(0)) || season_den2_drop_fixture(rt_arg(0)) ||
        season_bra_champ_drop_fixture(rt_arg(0))) {
        rt_ret_stdcall(1, 2);
        return;
    }
    uint32_t ret = rd32(g_mem, cpu.esp);
    nearby_today_test();
    if (nearby_skip && rt_arg(0) == nearby_skip && (ret == 0x005aec21u || ret == 0x005aeddbu)) {
        rt_ret_stdcall(1, 2);                   /* a nearby move that is not made (item 194): the match stays */
        return;
    }
    if (!kept || rt_arg(0) != kept || rd32(g_mem, cpu.esp) != SITES[kept_site].add) {
        o_005aa680();
        return;
    }
    uint16_t tries = rd16(g_mem, ADD_TRIES);
    if (!SITES[kept_site].news) kept = 0;       /* no news call follows */
    wr32(g_mem, cpu.esp + 8u, 0);
    wr16(g_mem, ADD_TRIES, 10);
    o_005aa680();
    if (!rt_unwinding) wr16(g_mem, ADD_TRIES, tries);
}

/* queue_fixture_moved_news 0x5aac70 (thiscall (moved, cause, old date) ret 0xc): no news for a kept fixture. */
void o_005aac70(void);

RT_WRAP(005aac70, fixture_moved_news)
{
    if (rd32(g_mem, cpu.esp) == 0x005abbf0u) duty_log_moved(rt_arg(0), rt_arg(2));     /* the call-up move 0x5abbeb */
    if (nearby_skip && rt_arg(0) == nearby_skip &&
        (rd32(g_mem, cpu.esp) == 0x005aec37u || rd32(g_mem, cpu.esp) == 0x005aedf1u)) {
        nearby_skip = 0;                        /* no news for a nearby move that is not made (item 194) */
        rt_ret_stdcall(0, 3);
        return;
    }
    if (kept && rt_arg(0) == kept && rd32(g_mem, cpu.esp) == SITES[kept_site].news) {
        kept = 0;
        rt_ret_stdcall(0, 3);
        return;
    }
    o_005aac70();
}

/* ---- One ground for the ties of a round. */
#define F_LIST_FREE 0x0068d040u                 /* LLIST destructor, thiscall */
#define F_DELETE 0x00944c94u                    /* operator delete, cdecl */
#define FIX_COMP_REC 0x14u
#define FIX_HOME_SIDE 0x1cu
#define FIX_AWAY_SIDE 0x20u
#define FIX_YEAR_W 0x28u
#define FIX_DAY_W 0x2au
#define FIX_ROUND 0x30u
#define CLUB_TABLE 0xae23b4u
#define CLUB_TOTAL 0xae235cu
#define CLUB_BYTES 0x245u
#define NATION_COUNT 0xae2350u

void o_005ad780(void);

static int national_club(uint32_t club)
{
    uint32_t clubs = rd32(g_mem, CLUB_TABLE);
    int count = (int32_t)rd32(g_mem, CLUB_TOTAL), nations = (int32_t)rd32(g_mem, NATION_COUNT);
    if (!readable(club) || !clubs || club < clubs || (club - clubs) % CLUB_BYTES) return 0;
    int i = (int)((club - clubs) / CLUB_BYTES);
    return i < count && i >= count - 2 * nations;
}

static int same_round_tie(uint32_t a, uint32_t b)
{
    uint32_t ah = rd32(g_mem, a + FIX_HOME_SIDE), aw = rd32(g_mem, a + FIX_AWAY_SIDE);
    uint32_t bh = rd32(g_mem, b + FIX_HOME_SIDE), bw = rd32(g_mem, b + FIX_AWAY_SIDE);
    return rd32(g_mem, a + FIX_COMP_REC) == rd32(g_mem, b + FIX_COMP_REC) &&
           rd16(g_mem, a + FIX_ROUND) == rd16(g_mem, b + FIX_ROUND) &&
           rd16(g_mem, a + FIX_YEAR_W) == rd16(g_mem, b + FIX_YEAR_W) &&
           rd16(g_mem, a + FIX_DAY_W) == rd16(g_mem, b + FIX_DAY_W) &&
           national_club(bh) && national_club(bw) && bh != ah && bh != aw && bw != ah && bw != aw;
}

/* Test log. */
static void clash_log_list(uint32_t ret, uint32_t fix, uint32_t list, uint32_t sev)
{
    int hit = clash_log_match(fix);
    for (uint32_t node = readable(list) ? rd32(g_mem, list + 2) : 0, k = 0; !hit && readable(node) && k < 4000;
         node = rd32(g_mem, node + 6), k++)
        hit = clash_log_match(rd32(g_mem, node));
    if (!hit) return;
    fprintf(stderr, "recomp: clash log: clashes from %08x: ", ret);
    clash_log_fix(fix);
    fprintf(stderr, ": severity %d", readable(sev) ? (int32_t)rd32(g_mem, sev) : -1);
    for (uint32_t node = readable(list) ? rd32(g_mem, list + 2) : 0, k = 0; readable(node) && k < 40;
         node = rd32(g_mem, node + 6), k++) {
        fprintf(stderr, " | ");
        if (readable(rd32(g_mem, node))) clash_log_fix(rd32(g_mem, node));
    }
    fputc('\n', stderr);
}

RT_WRAP(005ad780, nat_qual_clashes)
{
    uint32_t ret = rd32(g_mem, cpu.esp), fix = rt_arg(0), sev = rt_arg(1);
    o_005ad780();
    if (!rt_unwinding && readable(fix)) clash_log_list(ret, fix, cpu.eax, sev);
    if (rt_unwinding || ret != 0x005aa89fu || !season_changing_rules() || !readable(fix) || !readable(sev)) return;
    uint32_t list = cpu.eax, rec = rd32(g_mem, fix + FIX_COMP_REC);
    if (!readable(list) || (int32_t)rd32(g_mem, sev) != 20 || !season_nat_qual_record(rec) ||
        !national_club(rd32(g_mem, fix + FIX_HOME_SIDE)) ||
        !national_club(rd32(g_mem, fix + FIX_AWAY_SIDE)))
        return;
    int n = 0;
    for (uint32_t node = rd32(g_mem, list + 2), k = 0; readable(node) && k < 4000; node = rd32(g_mem, node + 6), k++) {
        uint32_t f = rd32(g_mem, node);
        if (!readable(f) || !same_round_tie(fix, f)) return;
        n++;
    }
    if (!n) return;
    Cpu saved = cpu;
    cpu.ecx = list;
    rt_callback(F_LIST_FREE, 0, NULL);
    if (rt_unwinding) return;
    cpu = saved;
    uint32_t a[1] = {list};
    rt_callback(F_DELETE, 1, a);
    if (rt_unwinding) return;
    cpu = saved;
    cpu.eax = 0;
    wr32(g_mem, sev, 0);
    fprintf(stderr, "recomp: national qualifying: %.40s round %d on day %d of %d: %d match%s at the same ground, no clash\n",
            win_str(rec + 4), (int16_t)rd16(g_mem, fix + FIX_ROUND), (int16_t)rd16(g_mem, fix + FIX_DAY_W),
            (int16_t)rd16(g_mem, fix + FIX_YEAR_W), n, n == 1 ? "" : "es");
}

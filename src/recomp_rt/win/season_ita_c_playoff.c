/* The promotion play-offs of the Serie C1 groups (2013/14) and of the single Serie C (2014/15 on), and the play-out
 * between two groups of 2018/19 (0.7.4 slice 10, items P13 to P16; the forms and their sources: season_ita_c_plan.h).
 * A shape that only Italy plays (L7).
 *
 * The classes. ItaSerC1a (vtable 0x96c534), ItaSerC1b (0x96c5e8) and ItaSerC2a (0x96c69c, group C of the Serie C era)
 * share their result handler +0x44 0x654180 (ItaSerC2a::update_staff_records_for_status). advance_stage (C1a 0x64b9e0,
 * C1b 0x64fba0, C2a 0x653e00) adds 1 to +0x30 and calls the stage builder when +0x30 becomes 0 (0x64ba5b..0x64ba63,
 * 0x653e7b..0x653e83); else it does nothing more, and past +0x2c - 1 it shows an error box (0x64b9ef, 0x653e0f).
 * League::update_for_date 0x6847c0 calls advance_stage on each day the table is final (+0xdd 1, 0x684997) while every
 * stage 0 to +0x30 is complete (0x6849b3..0x6849cf) and +0x30 is below +0x2c - 1 (0x6849d1..0x6849e3), and closes the
 * season when it is not (0x6849e8). The builders (C1a 0x64ba70, C1b 0x64fc30, C2a 0x653e90) put the champion of C1/A
 * and C1/B into the Serie C1 Super Cup's list (the object of [0x9cf938], list +0xa7: slot 0, or slot 1 at +6 when slot 0
 * holds a club; 0x64ba8b..0x64bacc, 0x64fc4b..0x64fc8c; C2/A has none), then build the play-off of places 2 to 5
 * (stage 0, id 0, 0x64bb5b..0x64bbfd, drawn at once by Cup::set_up_round 0x51c800, which calls Cup::draw_round 0x51c410
 * at 0x51c86c) and the play-out (stage 1, id 1, 0x64bc1f..0x64bd57). start_new_season deletes the stages 0 to +0x30
 * (0x64b85c..0x64b87c, 0x653c7c..0x653c9c). The result handler (club, code, stage id, ...) looks for the club in its own
 * table (0x654234..0x654266): for stage 0, code 1 (the winner of a last-round tie, 0x51af97) gives the row status 0
 * (0x65429c), which the chain sends up, and code 2 (a loser) 0xfe (0x6542f2); for stage 1, code 1 gives 0xfe (0x654353)
 * and code 2 status 3 (0x654382), which the chain sends down; another club or stage changes nothing.
 *
 * In a season of a form (with changing rules and the league sizes on, as the C1 play-out of season_divisions_ita.c),
 * the builder wrap there calls season_ita_c_build in place of the class's builder:
 * - GROUP8 (2013/14): each C1 group builds its own play-off of 8 (stage 0, id 0) and the Super Cup entry; the season
 *   has no play-out (season_ita_rules.h, ita_c1_playout 2013).
 * - CROSS8, NAT16, NAT: group A (C1/A) hosts one stage of every round of the play-off (stage 0, id 0) once the tables of
 *   groups B and C are final too (else +0x30 goes back to -1 and advance_stage runs again the next day); its clubs come
 *   from the three tables. Each group builds its play-out as the class does (create_schedule +0x3c stage 1, the rows and
 *   the points gap of season_ita_playout_final) as its next stage. A stage's id is its slot: League +0x04 0x685d30 finds
 *   the stage by it (0x685dd0..0x685dec).
 * - The play-out between groups (2018/19, P16): after the play-outs of groups A and C, their winners (the play-out row
 *   that did not get status 3) play one tie of two legs in group C, the better place at home in the second leg, extra
 *   time and penalties (it.wikipedia "Serie C 2018-2019": Lucchese of group A v Bisceglie of group C; "si disputeranno
 *   due tempi supplementari"); its loser goes down. The wrap of C2/A's advance_stage builds it when group C's stages are
 *   complete, or waits a day while group A's play-out is not over. The real plan was the winners of groups A and B; after
 *   the two exclusions groups A and C played it, and the game plays the tie that was held (lead decision of slice 10).
 *
 * The results. The wrap of 0x654180 sends a result of these stages to the table of the club's own group (cpu.ecx), with
 * the stage id 0 for a stage of two or more rounds (the play-off) and 1 for a stage of one round (a play-out): so the
 * play-off's winner gets status 0 in its group and goes up with the three group winners (season_divisions_ita.c,
 * choose_promoted, Q627), and a play-out loser status 3.
 *
 * The ties. Before Cup::draw_round builds a round of the play-off (season_playoffs_draw_round), season_ita_c_draw_round
 * reads the plan again from the three tables and the cup (a save holds no plan) and writes the round's ties
 * (season_ita_c_plan.c ita_c_pairs; every round has fixed pairs 0x200, so the draw 0x51e220 is skipped,
 * 0x51c5e4..0x51c5f1): the sides of a tie record are +0x00 the list slot, +0x0a the tie of the round before that the
 * side won, +0x0e that round, +0x34 1 once built. The draws use the game's utils_random 0x90cfc0. One match with the
 * better side through on a level score: its list byte +4 below the other's (Cup::create_tie_fixtures 0x51cd87..0x51cdce,
 * as the ladder). Two legs: the better side at home in the second leg, through on a level aggregate (+0x0f 0x800 | 0x4,
 * 0x51f64c..0x51f670) or, for extra time and penalties, +0x0f 0x2 | 0x1 | 0x4 (no away goals). The round table copies
 * EngFirst's (EngFirst::create_schedule 0x571980 stage 0: a two-leg row and a one-match row with extra time and
 * penalties), as season_ladder.c does; the dates run from the day the table is final, a round drawn the day after the
 * last match before it.
 *
 * Time. When the play-off cannot end before the season change can wait (season_playoffs_days_left plus 60 days), it is
 * not held: in 2013/14 the 2nd goes up (status 0), as the ladder; in the Serie C the chain then takes the next club by
 * points (choose_promoted). An entry waits for these stages at its season change (season_playoffs.c entry_playoffs,
 * season_ita_c_pending).
 *
 * The base game and RECOMP_SEASON_CODE=off: season_playoffs_on is 0, so every wrap passes to the original. */
#include "win.h"
#include "../rt_host.h"
#include "season.h"
#include "season_change.h"
#include "season_divisions_ita.h"
#include "season_ita_c_plan.h"
#include "season_ita_c_playoff.h"
#include "season_ladder.h"
#include "season_playoffs.h"
#include "season_po_shapes.h"
#include "season_rules.h"
#include "season_shape.h"
#include "season_sizes.h"
#include "season_sizes_ita.h"

#include <stdio.h>
#include <string.h>

int season_cup_engine_ita_c_schedule(void (*original)(void));     /* season_cup_engine.c */

#define F_ENG_ROUNDS 0x00571980u        /* EngFirst::create_schedule, thiscall (stage, &rounds, &name, flag) */
#define F_CUP_STAGE 0x00522e00u         /* Cup_Stage::Cup_Stage, thiscall, 15 arguments */
#define F_SET_UP_ROUND 0x0051c800u      /* Cup::set_up_round, thiscall (round) */
#define F_LEAGUE_ROW 0x006826d0u        /* League::get_table_row, thiscall (index) */
#define F_RANDOM 0x0090cfc0u            /* utils_random, cdecl (n): 0 to n - 1 */
#define F_DRAW_DATE 0x00521e60u         /* cdecl (table, round, day, month, year+, weekday, year) */
#define F_MATCH_DATE 0x00521eb0u        /* cdecl (table, round, day, month, year+, weekday, a7, year, venue) */
#define GAME_DATE 0x00ae2c90u           /* s16 the day of the year */
#define F_MALLOC 0x00944e46u
#define F_FREE 0x009452cau
#define F_NEW 0x00944cf1u

#define COMP_OBJECTS 0x00adadfcu
#define COMP_SLOTS 0x00adadf8u
#define COMP_RECORDS 0x00ae23d0u
#define COMP_RECORD_SIZE 0x6bu
#define HISTORY 0x00ae23d4u             /* the honours: 0x1a bytes, +4 the record, +8 s16 the year, +0xa the winner, +0xe
                                         * the runner-up (history_club 0x4afd80, the compare 0x540780) */
#define HISTORY_COUNT 0x00ae237cu
#define KEY_C_CUP 0x009cf720u           /* ItaCCup (create_italian_comps 0x8357b4..0x8357d1) */
#define KEY_C1_SUPER 0x009cf938u        /* the Serie C1 Super Cup (0x64ba9a) */
static const uint32_t GROUP_KEY[ITA_C_GROUPS] = {0x009cf578u, 0x009cf57cu, 0x009cf580u};

#define COMP_RECORD 4u
#define COMP_STAGES 0xcu
#define COMP_STAGE_COUNT 0x2cu
#define COMP_STAGE_NOW 0x30u
#define COMP_CLUBS 0x3eu
#define COMP_YEAR 0x40u
#define COMP_TYPE 0x43u                 /* 1 a Cup_Stage (0x522e87), 2 a League_Stage */
#define COMP_SECTION 0xadu              /* the table section that sort_table reads (0x683264..0x683275) */
#define COMP_TABLE 0xb1u
#define COMP_FINAL 0xddu                /* s32 1 once the table is final (0x684997) */
#define UP 0xbeu
#define UP_PLAYOFF 0xbfu
#define ROW_STATUS 0x37u
#define ROW_GF 0x15u                    /* s16 goals for, +0x17 against, +0x19 points, 0xe bytes a section */
#define ROW_GA 0x17u
#define ROW_POINTS 0x19u
#define STATUS_PLAYOUT 2
#define STATUS_DOWN 3
#define STATUS_SAFE 0xfeu

#define ROUND_SIZE 0x68u
#define CUP_ROUND_COUNT 0x3cu
#define CUP_ROUNDS 0xa3u
#define CUP_LIST 0xa7u                  /* 6 bytes a slot: the club +0, byte +4, code +5 */
#define CUP_TIES 0xadu
#define TIE_SIZE 0x35u
#define TIE_BUILT 0x34u
#define WAIT_DAYS 60                    /* season_playoffs.c: the longest wait of a season change */

#define FLAG_PEN 0x0001u
#define FLAG_ET 0x0002u
#define FLAG_NO_AWAY 0x0004u
#define FLAG_FIXED 0x0200u

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

static uint32_t call_this(uint32_t fn, uint32_t self, int nargs, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, nargs, args);
    if (!rt_unwinding) cpu = saved;
    return r;
}

static uint32_t call_cdecl(uint32_t fn, int nargs, const uint32_t *args)
{
    Cpu saved = cpu;
    uint32_t r = rt_callback(fn, nargs, args);
    if (!rt_unwinding) cpu = saved;
    return r;
}

static uint32_t game_malloc(uint32_t size)
{
    uint32_t a[1] = {size};
    uint32_t p = call_cdecl(F_MALLOC, 1, a);
    if (!rt_unwinding && readable(p)) memset(g_mem + p, 0, size);
    return rt_unwinding || !readable(p) ? 0 : p;
}

static void game_free(uint32_t p)
{
    uint32_t a[1] = {p};
    if (readable(p) && !rt_unwinding) call_cdecl(F_FREE, 1, a);
}

static uint32_t object_of(uint32_t key)
{
    int32_t id = (int32_t)rd32(g_mem, key), slots = (int32_t)rd32(g_mem, COMP_SLOTS);
    uint32_t table = rd32(g_mem, COMP_OBJECTS);
    if (id < 0 || id >= slots || !readable(table)) return 0;
    uint32_t obj = rd32(g_mem, table + 4u * (uint32_t)id);
    return readable(obj) ? obj : 0;
}

static uint32_t group_obj(int g) { return g >= 0 && g < ITA_C_GROUPS ? object_of(GROUP_KEY[g]) : 0; }

static int on(void) { return season_playoffs_on() && season_sizes_on() && season_rules_count(); }

static const char *name_of(uint32_t obj) { return win_str(rd32(g_mem, obj + COMP_RECORD) + 4); }

/* ---- The form and the plan of a group's season ---- */

/* The form of obj's season (its rules row, as the ladder reads it), *year its start year; NONE outside the forms. */
static int form_of(uint32_t obj, int *year)
{
    int g = season_ita_group(obj);
    if (!on() || g < 0) return ITA_C_NONE;
    const char *file = season_change_file(obj);
    if (!file || file[0] == '?') return ITA_C_NONE;
    const SeasonRule *r = season_rules_row_of(file, season_playoffs_season_now(obj, file));
    if (!r) return ITA_C_NONE;
    int form = ita_c_form(r->season, r->playoffs_text);
    if (form == ITA_C_GROUP8 && g > 1) return ITA_C_NONE;
    if (form != ITA_C_GROUP8 && form != ITA_C_NONE && !season_ita_serie_c(obj)) return ITA_C_NONE;
    if (year) *year = r->season;
    return form;
}

static const char *playoffs_text(uint32_t obj)
{
    const char *file = season_change_file(obj);
    const SeasonRule *r = file ? season_rules_row_of(file, season_playoffs_season_now(obj, file)) : NULL;
    return r ? r->playoffs_text : NULL;
}

static uint32_t table_row(uint32_t league, int i)
{
    uint32_t a[1] = {(uint32_t)i};
    uint32_t row = call_this(F_LEAGUE_ROW, league, 1, a);
    return rt_unwinding || !readable(row) ? 0 : row;
}

static uint32_t row_club(uint32_t league, int i)
{
    uint32_t row = table_row(league, i);
    return row ? rd32(g_mem, row) : 0;
}

static int row_status(uint32_t league, int i)
{
    uint32_t row = table_row(league, i);
    return row ? g_mem[row + ROW_STATUS] : -1;
}

static void set_status(uint32_t league, int i, int st)
{
    uint32_t row = table_row(league, i);
    if (row) g_mem[row + ROW_STATUS] = (uint8_t)st;
}

/* A group's final table for the plan. */
static int read_group(uint32_t league, ItaCGroup *g)
{
    memset(g, 0, sizeof *g);
    int n = (int16_t)rd16(g_mem, league + COMP_CLUBS);
    if (n < 2 || n > ITA_C_CLUBS) return 0;
    g->clubs = n;
    uint32_t sec = 14u * rd32(g_mem, league + COMP_SECTION);
    for (int i = 0; i < n && !rt_unwinding; i++) {
        uint32_t row = table_row(league, i);
        if (!row) return 0;
        g->points[i] = (int16_t)rd16(g_mem, row + sec + ROW_POINTS);
        g->gf[i] = (int16_t)rd16(g_mem, row + sec + ROW_GF);
        g->gd[i] = g->gf[i] - (int16_t)rd16(g_mem, row + sec + ROW_GA);
    }
    /* The play-out and direct relegation rows of the season (+0xc0, +0xc1, season_sizes_ita_playout_places). */
    int down = (int8_t)g_mem[league + 0xc0] + (int8_t)g_mem[league + 0xc1];
    g->first_down = down > 0 && down < n ? n - down + 1 : n + 1;
    return !rt_unwinding;
}

/* The group (0 to 2) and place of a club in the three tables, or -1. */
static int club_place(uint32_t club, int *place)
{
    for (int g = 0; club && g < ITA_C_GROUPS; g++) {
        uint32_t obj = group_obj(g);
        int n = obj ? (int16_t)rd16(g_mem, obj + COMP_CLUBS) : 0;
        for (int i = 0; i < n && n <= ITA_C_CLUBS && !rt_unwinding; i++)
            if (row_club(obj, i) == club) {
                *place = i + 1;
                return g;
            }
    }
    return -1;
}

/* The Coppa Italia Serie C final of the season that ends in `year`: the honours row of the cup's record for `year`, its spring
 * (k 0 the winner, 1 the runner-up). An honours row holds the year when its final was played, the year where the season
 * ends (comp_util_add_history_record 0x4afce0; docs/research/2026-10-17-season-date-shifts.md), and that final is in the
 * spring. No row (the final is not played yet, or the cup is not held, as in 2020/21): group -1. */
static ItaCCupClub cup_club(int k, int year)
{
    ItaCCupClub c = {-1, 0};
    int32_t id = (int32_t)rd32(g_mem, KEY_C_CUP);
    uint32_t recs = rd32(g_mem, COMP_RECORDS), hist = rd32(g_mem, HISTORY);
    int count = (int)rd32(g_mem, HISTORY_COUNT);
    if (id < 0 || !readable(recs) || !readable(hist) || count <= 0 || count > 100000) return c;
    uint32_t rec = recs + COMP_RECORD_SIZE * (uint32_t)id;
    for (int i = 0; i < count; i++) {
        uint32_t h = hist + 0x1au * (uint32_t)i;
        if (rd32(g_mem, h + 4) != rec || (int16_t)rd16(g_mem, h + 8) != year) continue;
        uint32_t club = rd32(g_mem, h + (k ? 0xeu : 0xau));
        if (readable(club)) c.group = club_place(club, &c.place);
        break;
    }
    return c;
}

/* 1 when the season's cup final is still to play: the cup's edition (+0x40) is the season of obj and no honours row of
 * its spring exists. Only to 20 May: a later plan takes the place of the cup's club from the table. */
static int cup_pending(int year)
{
    uint32_t cup = object_of(KEY_C_CUP), recs = rd32(g_mem, COMP_RECORDS), hist = rd32(g_mem, HISTORY);
    int32_t id = (int32_t)rd32(g_mem, KEY_C_CUP);
    int count = (int)rd32(g_mem, HISTORY_COUNT);
    if (!cup || id < 0 || (int16_t)rd16(g_mem, cup + COMP_YEAR) != year || !readable(recs) || !readable(hist) ||
        count <= 0 || count > 100000 || (int16_t)rd16(g_mem, GAME_DATE) > 139)
        return 0;
    for (int i = 0; i < count; i++) {
        uint32_t h = hist + 0x1au * (uint32_t)i;
        if (rd32(g_mem, h + 4) == recs + COMP_RECORD_SIZE * (uint32_t)id && (int16_t)rd16(g_mem, h + 8) == year + 1) return 0;
    }
    return 1;
}

/* ItaCCup::create_schedule 0x63cf90, thiscall (stage, &rounds, &name, flag) ret 0x10: stage 15 is the knockout (5 rounds:
 * the semi-finals the fourth, matches 0x63d380, days to the second leg +0x22 0x63d3de, the final the fifth, draw 0x63d40c,
 * first leg 0x63d424, days 0x63d487). In the Serie C era both take their real dates (ita_c_cup_dates). The semi-finals keep
 * their draw of 30 November (0x63d36a). */
static void cup_match_date(uint32_t table, uint32_t round, int day, int month, int gap, uint32_t year)
{
    uint32_t m[9] = {table, round, (uint32_t)day, (uint32_t)(month - 1), 1, 0xffffffffu, 2, year, 0};
    call_cdecl(F_MATCH_DATE, 9, m);
    if (!rt_unwinding) g_mem[table + round * ROUND_SIZE + 0x22u] = (uint8_t)gap;
}

void o_0063cf90(void);
RT_WRAP(0063cf90, ita_c_cup_schedule)
{
    uint32_t self = cpu.ecx, count_at = rd32(g_mem, cpu.esp + 8);
    int stage = (int8_t)g_mem[cpu.esp + 4];
    if (season_cup_engine_ita_c_schedule(o_0063cf90)) return;      /* 0.7.4 slice 23: the Italian Cup of Serie C in the engine */
    if (rt_unwinding || stage < 15 || !on() || !readable(cpu.eax) || !readable(count_at) ||
        (int16_t)rd16(g_mem, count_at) != 5)
        return;
    uint32_t table = cpu.eax, year = (uint32_t)(int16_t)rd16(g_mem, self + COMP_YEAR);
    ItaCCupDates d;
    if (!ita_c_cup_dates((int)year, &d)) return;
    Cpu saved = cpu;
    cup_match_date(table, 3, d.semi_day, d.semi_month, d.semi_gap, year);
    if (rt_unwinding) return;
    uint32_t a[7] = {table, 4, (uint32_t)d.draw_day, (uint32_t)(d.draw_month - 1), 1, 0xffffffffu, year};
    call_cdecl(F_DRAW_DATE, 7, a);
    if (rt_unwinding) return;
    cup_match_date(table, 4, d.day, d.month, d.gap, year);
    if (rt_unwinding) return;
    cpu = saved;
}

/* The log of the cup's honours rows of the season that ends in `year`. */
static void log_cup(int year)
{
    int32_t id = (int32_t)rd32(g_mem, KEY_C_CUP);
    uint32_t recs = rd32(g_mem, COMP_RECORDS), hist = rd32(g_mem, HISTORY);
    int count = (int)rd32(g_mem, HISTORY_COUNT), found = 0;
    if (id < 0 || !readable(recs) || !readable(hist) || count <= 0 || count > 100000) return;
    for (int i = 0; i < count; i++) {
        uint32_t h = hist + 0x1au * (uint32_t)i, w = rd32(g_mem, h + 0xau), ru = rd32(g_mem, h + 0xeu);
        if (rd32(g_mem, h + 4) != recs + COMP_RECORD_SIZE * (uint32_t)id || (int16_t)rd16(g_mem, h + 8) != year) continue;
        fprintf(stderr, "recomp: serie c play-off: the cup final of %d: %.40s beat %.40s\n", year,
                readable(w) ? win_str(w + 4) : "?", readable(ru) ? win_str(ru + 4) : "?");
        found = 1;
    }
    if (!found) fprintf(stderr, "recomp: serie c play-off: no cup final in %d\n", year);
}

/* The plan of obj's season: GROUP8 from obj's table, the others from the three groups. tables[] gets the objects of
 * the plan's groups. no_cup 1: as if the cup had no result (a stage built before the cup's final, read again after it:
 * season_ita_c_draw_round tries both). */
static int plan_of(uint32_t obj, ItaCPlan *p, uint32_t *tables, int no_cup)
{
    int year = 0, form = form_of(obj, &year);
    if (form == ITA_C_NONE) return 0;
    ItaCGroup g[ITA_C_GROUPS];
    int groups = form == ITA_C_GROUP8 ? 1 : ITA_C_GROUPS;
    for (int i = 0; i < groups; i++) {
        tables[i] = form == ITA_C_GROUP8 ? obj : group_obj(i);
        if (!tables[i] || !read_group(tables[i], &g[i])) return 0;
    }
    ItaCCupClub none = {-1, 0}, w = none, ru = none;
    int cup_year = (int16_t)rd16(g_mem, obj + COMP_YEAR);
    if (form != ITA_C_GROUP8 && !no_cup) w = cup_club(0, cup_year + 1), ru = cup_club(1, cup_year + 1);
    if (rt_unwinding) return 0;
    return ita_c_plan(year, playoffs_text(obj), g, groups, w, ru, p);
}

/* 1 when the stage's list is the plan's clubs in order. */
static int list_fits(uint32_t cup, const ItaCPlan *p, const uint32_t *tables)
{
    uint32_t list = rd32(g_mem, cup + CUP_LIST);
    if (!readable(list)) return 0;
    for (int i = 0; i < p->n && !rt_unwinding; i++)
        if (rd32(g_mem, list + 6u * (uint32_t)i) != row_club(tables[p->e[i].group], p->e[i].place - 1)) return 0;
    return !rt_unwinding;
}

static uint32_t entrant_club(const ItaCPlan *p, const uint32_t *tables, int i)
{
    return row_club(tables[p->e[i].group], p->e[i].place - 1);
}

static const char *place_word(int place)
{
    static char buf[4][8];
    static int k;
    char *b = buf[k++ & 3];
    snprintf(b, 8, "%d%s", place, place % 10 == 1 && place != 11 ? "st" : place % 10 == 2 && place != 12 ? "nd"
                                  : place % 10 == 3 && place != 13 ? "rd" : "th");
    return b;
}

/* ---- The places of each season ---- */

void season_ita_c_rules(uint32_t obj)
{
    int year = 0, form = form_of(obj, &year);
    if (form == ITA_C_NONE || rt_unwinding) return;
    int clubs = form == ITA_C_GROUP8 ? 8 : form == ITA_C_CROSS8 ? 3 : 9;    /* the group's places in the play-off */
    g_mem[obj + UP] = 1;
    g_mem[obj + UP_PLAYOFF] = (uint8_t)clubs;
    /* No stage yet: advance_stage runs on the day the table is final (-1 < +0x2c - 1), and the builder sets the stage
     * count of what it built. A load in the middle of the stages keeps them. */
    if ((int32_t)rd32(g_mem, obj + COMP_STAGE_NOW) < 0) wr32(g_mem, obj + COMP_STAGE_COUNT, 1);
    season_shape_ladder(obj, season_sizes_row_season(obj, season_change_file(obj)), clubs);
}

/* ---- The stages ---- */

/* The stage array holds at least n slots (a load allocates +0x2c x 4, 0x688e4b; the constructor 2). */
static uint32_t stage_array(uint32_t obj, int n)
{
    uint32_t arr = rd32(g_mem, obj + COMP_STAGES);
    if (readable(arr) && rt_is_block(arr) && rt_block_size(arr) >= 4u * (uint32_t)n) return arr;
    uint32_t grown = season_sizes_game_malloc(4u * (uint32_t)n);
    if (rt_unwinding || !grown) return 0;
    memset(g_mem + grown, 0, 4u * (uint32_t)n);
    if (readable(arr) && rt_is_block(arr)) {
        uint32_t old = rt_block_size(arr);
        memcpy(g_mem + grown, g_mem + arr, old < 4u * (uint32_t)n ? old : 4u * (uint32_t)n);
        season_sizes_game_free(arr);
        if (rt_unwinding) return 0;
    }
    wr32(g_mem, obj + COMP_STAGES, grown);
    return grown;
}

/* EngFirst's round table of stage 0 (two rows: two-leg semi-finals, a one-match final), or 0 (as season_ladder.c). */
static uint32_t eng_rounds(uint32_t obj)
{
    uint32_t outs = game_malloc(8);
    if (!outs) return 0;
    uint32_t ra[4] = {0, outs, outs + 4, 0};
    uint32_t eng = call_this(F_ENG_ROUNDS, obj, 4, ra);
    int n = (int16_t)rd16(g_mem, outs);
    game_free(outs);
    if (rt_unwinding) return 0;
    if (!readable(eng) || n != 2) {
        game_free(eng);
        return 0;
    }
    return eng;
}

/* Round r of a stage's table from EngFirst's rows: two legs from the semi-final row, one match from the final row. */
static void write_round(uint32_t t, uint32_t eng, int r, int name, int clubs, int ties, int add, int from, int legs,
                        int level)
{
    memcpy(g_mem + t, g_mem + (legs == 2 ? eng : eng + ROUND_SIZE), ROUND_SIZE);
    wr16(g_mem, t + 0x07, (uint16_t)name);
    wr16(g_mem, t + 0x09, (uint16_t)r);
    wr16(g_mem, t + 0x18, (uint16_t)clubs);
    wr16(g_mem, t + 0x1a, (uint16_t)ties);
    wr16(g_mem, t + 0x1c, (uint16_t)add);
    wr16(g_mem, t + 0x1e, (uint16_t)from);
    unsigned first, decide, extra;
    season_ladder_round_flags(level == ITA_C_LEVEL_PEN ? LADDER_PENALTIES : LADDER_HIGHER_PLACE, legs,
                              rd16(g_mem, t + 0x0d) & ~FLAG_FIXED, rd16(g_mem, t + 0x0f), &first, &decide, &extra);
    /* Extra time and penalties over two legs: no away goals (every form, season_ita_c_plan.h). */
    if (level == ITA_C_LEVEL_PEN && legs == 2) decide = season_ladder_points_decide(decide, 1);
    wr16(g_mem, t + 0x0d, (uint16_t)(first | FLAG_FIXED));
    wr16(g_mem, t + 0x0f, (uint16_t)decide);
    wr16(g_mem, t + 0x11, (uint16_t)extra);
    g_mem[t + 0x0b] &= (uint8_t)~0x09u;     /* no home swap (Cup::set_home_teams_for_round 0x51e8b7, 0x51e9c7) */
}

/* The days of the stage's rounds from today: round 0 drawn on day 1 and played on day 3, each later round drawn the day
 * after the last match before it and played 3 days after the draw; a second leg `gap` days after the first. Gives the
 * day of the last match; with table, writes the dates. */
static int stage_days(uint32_t table, const ItaCPlan *p, int gap, uint32_t year)
{
    int last = 0;
    for (int r = 0; r < p->rounds && !rt_unwinding; r++) {
        int draw = last + 1, match = r == 0 ? 3 : last + 4;
        if (table)
            season_playoffs_round_dates(table, r, draw, match, r == p->rounds - 1 ? 2 : 1,
                                        p->round[r].home == ITA_C_HOME_NEUTRAL ? 4 : 0, year);
        last = match + (p->round[r].legs == 2 ? gap : 0);
    }
    return last;
}

static uint32_t new_stage(uint32_t obj, int clubs, uint32_t list, int rounds, uint32_t table, uint32_t year,
                          uint32_t id, uint32_t seeds, uint32_t order)
{
    uint32_t sz[1] = {0xb2};
    uint32_t stage = call_cdecl(F_NEW, 1, sz);
    if (rt_unwinding || !readable(stage)) return 0;
    uint32_t args[15] = {obj, (uint32_t)clubs, list, (uint32_t)rounds, rd32(g_mem, obj + COMP_RECORD), table, year, id,
                         1, seeds, 0x14, 0, 0, 0, order};    /* as 0x64bb79..0x64bba7 and 0x64bc90..0x64bcbf */
    call_this(F_CUP_STAGE, stage, 15, args);
    return rt_unwinding ? 0 : stage;
}

/* The play-off's stage (id 0), or 0. */
static uint32_t make_playoff(uint32_t obj, const ItaCPlan *p, const uint32_t *tables, uint32_t eng, int gap,
                             uint32_t year)
{
    uint32_t table = game_malloc((uint32_t)p->rounds * ROUND_SIZE);
    if (!table) return 0;
    for (int r = 0; r < p->rounds; r++) {
        const ItaCRound *x = &p->round[r];
        write_round(table + (uint32_t)r * ROUND_SIZE, eng, r, x->name, x->clubs, x->ties, x->add, x->from, x->legs,
                    x->level);
    }
    stage_days(table, p, gap, year);
    uint32_t list = rt_unwinding ? 0 : game_malloc(4u * (uint32_t)p->n);
    if (!list) {
        game_free(table);
        return 0;
    }
    for (int i = 0; i < p->n && !rt_unwinding; i++) wr32(g_mem, list + 4u * (uint32_t)i, entrant_club(p, tables, i));
    uint32_t stage = rt_unwinding ? 0 : new_stage(obj, p->n, list, p->rounds, table, year, 0, 0xa0, 0);
    game_free(list);
    game_free(table);
    return stage;
}

/* The group's play-out as the class builds it (0x64bc0d..0x64bcd7): create_schedule (+0x3c) stage 1 gives the round
 * table (one round of the season's ties, season_sizes_ita_playout_template while the play-out is set), the list holds
 * the rows of the ties (lower, higher, ...), the seeds the same rows (0x64bc61..0x64bc70) and the order bytes 4, 1, 3, 2
 * (0x64ba95..0x64bab0). The points gap first (season_ita_playout_final): a tie it takes out sends its lower row down
 * (status 3) and keeps its higher row (0xfe), as the builder wrap of season_divisions_ita.c. Gives the stage or 0. */
static uint32_t make_playout(uint32_t obj, uint32_t id, uint32_t year)
{
    ItaPlayout p;
    int gone[2], safe[2];
    int out = season_ita_playout_final(obj, &p, gone, safe);
    if (rt_unwinding) return 0;
    for (int k = 0; k < out && !rt_unwinding; k++) {
        set_status(obj, gone[k], STATUS_DOWN);
        set_status(obj, safe[k], STATUS_SAFE);
        fprintf(stderr, "recomp: serie c play-off: %.50s %u: play-out %s down and %s safe by the points gap\n",
                name_of(obj), year, place_word(gone[k] + 1), place_word(safe[k] + 1));
    }
    if (p.ties <= 0 || rt_unwinding) return 0;
    uint32_t outs = game_malloc(8), order = outs ? game_malloc(4) : 0, list = order ? game_malloc(16) : 0;
    if (!list) {
        game_free(outs), game_free(order);
        return 0;
    }
    season_sizes_ita_playout_set(obj, &p);
    uint32_t ra[4] = {1, outs, outs + 4, 0};
    uint32_t table = call_this(rd32(g_mem, rd32(g_mem, obj) + 0x3c), obj, 4, ra);
    season_sizes_ita_playout_set(obj, NULL);
    int rounds = (int16_t)rd16(g_mem, outs);
    uint32_t stage = 0, seeds = 0;
    if (!rt_unwinding && readable(table) && rounds == 1) {
        for (int k = 0; k < 2 * p.ties; k++) {
            wr32(g_mem, list + 4u * (uint32_t)k, row_club(obj, p.slot[k]));
            seeds |= (uint32_t)(p.slot[k] & 0xff) << (8 * k);
        }
        g_mem[order] = 4, g_mem[order + 1] = 1, g_mem[order + 2] = 3, g_mem[order + 3] = 2;
        if (!rt_unwinding) stage = new_stage(obj, 2 * p.ties, list, 1, table, year, id, seeds, order);
    }
    game_free(table), game_free(list), game_free(order), game_free(outs);
    if (stage && !rt_unwinding) {
        fprintf(stderr, "recomp: serie c play-off: %.50s %u: play-out of %d ties", name_of(obj), year, p.ties);
        for (int k = 0; k < 2 * p.ties; k++) fprintf(stderr, "%s%d", k % 2 ? " v " : k ? ", " : " (", p.slot[k] + 1);
        fprintf(stderr, ")\n");
    }
    return stage;
}

/* The Super Cup entry of the champion of C1/A and C1/B (0x64ba8b..0x64bacc, 0x64fc4b..0x64fc8c). */
static void super_cup_entry(uint32_t obj)
{
    uint32_t cup = object_of(KEY_C1_SUPER), list = cup ? rd32(g_mem, cup + CUP_LIST) : 0;
    uint32_t champion = row_club(obj, 0);
    if (!readable(list) || !champion || rt_unwinding) return;
    if (rd32(g_mem, list)) wr32(g_mem, list + 6, champion);
    else wr32(g_mem, list, champion);
}

static int table_final(uint32_t obj) { return obj && (int32_t)rd32(g_mem, obj + COMP_FINAL) == 1; }

/* The play-out winner of a group (the row of its tie that did not go down), 0 for none, -1 while it plays. */
static int64_t playout_winner(uint32_t obj)
{
    if (!table_final(obj)) return -1;
    ItaPlayout p;
    season_sizes_ita_playout_shape(obj, &p);
    if (p.ties != 1) return 0;
    int a = row_status(obj, p.slot[0]), b = row_status(obj, p.slot[1]);
    if (a == STATUS_PLAYOUT || b == STATUS_PLAYOUT) return -1;
    if (a == STATUS_DOWN && b != STATUS_DOWN) return row_club(obj, p.slot[1]);
    if (b == STATUS_DOWN && a != STATUS_DOWN) return row_club(obj, p.slot[0]);
    return 0;
}

/* The play-out between groups A and C (2018/19) as stage `slot` of group C: 1 built, 0 not held, -1 wait. */
static int make_intergroup(uint32_t c, int slot, uint32_t year)
{
    uint32_t a = group_obj(0);
    int64_t wa = playout_winner(a), wc = playout_winner(c);
    int left = season_playoffs_days_left(c);
    if (rt_unwinding) return 0;
    if ((wa < 0 || wc < 0) && left >= 0 && 10 <= left + WAIT_DAYS) return -1;
    if (wa <= 0 || wc <= 0 || left < 0 || 10 > left + WAIT_DAYS) {
        fprintf(stderr, "recomp: serie c play-off: %u: no play-out between groups A and C\n", year);
        return 0;
    }
    int pa = 0, pc = 0;
    club_place((uint32_t)wa, &pa), club_place((uint32_t)wc, &pc);
    /* The better place (then the points) at home in the second leg: list slot 0 is at home first (fixed pair). */
    uint32_t sec_a = 14u * rd32(g_mem, a + COMP_SECTION), sec_c = 14u * rd32(g_mem, c + COMP_SECTION);
    uint32_t ra = table_row(a, pa - 1), rc = table_row(c, pc - 1);
    int pts_a = ra ? (int16_t)rd16(g_mem, ra + sec_a + ROW_POINTS) : 0, pts_c = rc ? (int16_t)rd16(g_mem, rc + sec_c + ROW_POINTS) : 0;
    int a_better = pa != pc ? pa < pc : pts_a >= pts_c;
    uint32_t eng = eng_rounds(c), table = eng ? game_malloc(ROUND_SIZE) : 0, list = table ? game_malloc(8) : 0;
    if (!list) {
        game_free(eng), game_free(table);
        return 0;
    }
    write_round(table, eng, 0, 150, 2, 1, 2, 0, 2, ITA_C_LEVEL_PEN);
    season_playoffs_round_dates(table, 0, 1, 3, 2, 0, year);
    wr32(g_mem, list, (uint32_t)(a_better ? wc : wa));
    wr32(g_mem, list + 4, (uint32_t)(a_better ? wa : wc));
    uint32_t stage = rt_unwinding ? 0 : new_stage(c, 2, list, 1, table, year, (uint32_t)slot, 0xa0, 0);
    game_free(list), game_free(table), game_free(eng);
    if (!stage || rt_unwinding) return 0;
    uint32_t arr = stage_array(c, slot + 1);
    if (!arr) return 0;
    wr32(g_mem, arr + 4u * (uint32_t)slot, stage);
    wr32(g_mem, c + COMP_STAGE_COUNT, (uint32_t)(slot + 1));
    wr32(g_mem, c + COMP_STAGE_NOW, (uint32_t)slot);
    uint32_t r0[1] = {0};
    call_this(F_SET_UP_ROUND, stage, 1, r0);
    if (!rt_unwinding)
        fprintf(stderr, "recomp: serie c play-off: %u: play-out between groups: %.40s (group A %s) v %.40s (group C "
                        "%s), two legs\n", year, win_str((uint32_t)wa + 4), place_word(pa), win_str((uint32_t)wc + 4),
                place_word(pc));
    return 1;
}

int season_ita_c_build(uint32_t obj)
{
    int year = 0, form = form_of(obj, &year);
    if (form == ITA_C_NONE) return 0;
    int g = season_ita_group(obj);
    uint32_t y = (uint32_t)(int16_t)rd16(g_mem, obj + COMP_YEAR);
    /* Group A hosts the play-off of the three groups: it waits for their tables and for the cup's final. */
    if (form != ITA_C_GROUP8 && g == 0 &&
        (!table_final(group_obj(1)) || !table_final(group_obj(2)) ||
         ((form == ITA_C_NAT16 || form == ITA_C_NAT) && cup_pending((int)y)))) {
        /* Slot 0 can hold the pointer of the stage that start_new_season deleted (0x64b866..0x64b87c). */
        uint32_t first = stage_array(obj, 1);
        if (rt_unwinding) return 1;
        if (first) wr32(g_mem, first, 0);
        wr32(g_mem, obj + COMP_STAGE_NOW, 0xffffffffu);
        wr32(g_mem, obj + COMP_STAGE_COUNT, 1);
        return 1;
    }
    if (g < 2) super_cup_entry(obj);
    if (rt_unwinding) return 1;
    uint32_t stages[3];
    int k = 0;
    if (form == ITA_C_GROUP8 || g == 0) {
        ItaCPlan p;
        uint32_t tables[ITA_C_GROUPS] = {0, 0, 0};
        if (form != ITA_C_GROUP8 && form != ITA_C_CROSS8) log_cup((int)y + 1);
        int held = plan_of(obj, &p, tables, 0), left = season_playoffs_days_left(obj);
        uint32_t eng = held ? eng_rounds(obj) : 0;
        if (rt_unwinding) return 1;
        int gap = eng ? g_mem[eng + 0x22] : 0, span = held ? stage_days(0, &p, gap, y) : 0;
        if (held && (!eng || left < 0 || span > left + WAIT_DAYS)) {
            fprintf(stderr, "recomp: serie c play-off: %.50s %u: %d days to the season change, %d needed, no play-off\n",
                    name_of(obj), y, left, span);
            held = 0;
        }
        uint32_t s = held ? make_playoff(obj, &p, tables, eng, gap, y) : 0;
        game_free(eng);
        if (rt_unwinding) return 1;
        if (s) {
            stages[k++] = s;
            fprintf(stderr, "recomp: serie c play-off: %.50s %u: %d clubs, %d rounds, the last match on day %d after the "
                            "table\n", name_of(obj), y, p.n, p.rounds, span);
            for (int i = 0; i < p.n; i++)
                fprintf(stderr, "recomp: serie c play-off: %u: entrant %d: %.40s (group %c %s)%s\n", y, i + 1,
                        win_str(entrant_club(&p, tables, i) + 4), form == ITA_C_GROUP8 ? "AB"[g] : "ABC"[p.e[i].group],
                        place_word(p.e[i].place), p.e[i].kind == ITA_C_KIND_CUP ? " for the cup" : "");
        } else if (form == ITA_C_GROUP8) {
            /* No play-off: the 2nd goes up, as the ladder's nearest form. */
            set_status(obj, 1, 0);
            fprintf(stderr, "recomp: serie c play-off: %.50s %u: no play-off, the 2nd goes up\n", name_of(obj), y);
        } else {
            fprintf(stderr, "recomp: serie c play-off: %u: no play-off, the chain takes the next club by points\n", y);
        }
    }
    if (form != ITA_C_GROUP8) {
        uint32_t s = make_playout(obj, (uint32_t)k, y);
        if (rt_unwinding) return 1;
        if (s) stages[k++] = s;
    }
    /* Group C of 2018/19 keeps one more slot for the play-out between groups (season_ita_c_advance). */
    int extra = form == ITA_C_NAT && g == 2 && year == 2018 && k > 0;
    uint32_t arr = stage_array(obj, k + extra > 0 ? k + extra : 1);
    if (!arr || rt_unwinding) return 1;
    /* The slots past the stages hold 0: start_new_season deletes stages 0 to +0x30 and leaves their pointers
     * (0x64b866..0x64b87c), and the class's play-out of an earlier season was slot 1 (0x64bcd7, 0x6540cc). */
    uint32_t cap = rt_is_block(arr) ? rt_block_size(arr) / 4u : (uint32_t)(k + extra);
    for (uint32_t i = 0; i < cap; i++) wr32(g_mem, arr + 4u * i, i < (uint32_t)k ? stages[i] : 0);
    /* Only now: the save reads stages 0 to +0x30 (0x689918). */
    wr32(g_mem, obj + COMP_STAGE_COUNT, (uint32_t)k);
    wr32(g_mem, obj + COMP_STAGE_NOW, (uint32_t)(k - 1));
    for (int i = 0; i < k && !rt_unwinding; i++) {
        uint32_t r0[1] = {0};
        call_this(F_SET_UP_ROUND, stages[i], 1, r0);
    }
    if (rt_unwinding) return 1;
    /* Group C of 2018/19: the play-out between groups follows its own play-out (season_ita_c_advance), or comes now. */
    if (form == ITA_C_NAT && g == 2 && year == 2018) {
        if (extra) {
            wr32(g_mem, obj + COMP_STAGE_COUNT, (uint32_t)(k + 1));
        } else if (make_intergroup(obj, 0, y) < 0 && !rt_unwinding) {
            wr32(g_mem, obj + COMP_STAGE_NOW, 0xffffffffu);
            wr32(g_mem, obj + COMP_STAGE_COUNT, 1);
        }
    }
    return 1;
}

/* ItaSerC2a::advance_stage 0x653e00, thiscall () ret 0: group C of 2018/19 builds the play-out between groups as its
 * next stage when its stages are complete (update_for_date calls it then), or waits a day for group A's play-out. */
void o_00653e00(void);
RT_WRAP(00653e00, ita_c_advance)
{
    uint32_t obj = cpu.ecx;
    int year = 0, form = form_of(obj, &year);
    int now = (int32_t)rd32(g_mem, obj + COMP_STAGE_NOW), count = (int32_t)rd32(g_mem, obj + COMP_STAGE_COUNT);
    uint32_t arr = rd32(g_mem, obj + COMP_STAGES);
    /* Only the state that season_ita_c_build leaves for it: a stage count one past the stages built. A load reads the
     * stages 0 to +0x30 into an array of +0x2c slots that it does not clear (0x688e44..0x688e5b, 0x688ea1), so the
     * slot itself is not read. */
    if (form == ITA_C_NAT && year == 2018 && season_ita_group(obj) == 2 && now >= 0 && now + 1 < count &&
        readable(arr)) {
        int r = make_intergroup(obj, now + 1, (uint32_t)(int16_t)rd16(g_mem, obj + COMP_YEAR));
        if (rt_unwinding) return;
        if (r == 0) wr32(g_mem, obj + COMP_STAGE_COUNT, (uint32_t)(now + 1));    /* none: the season closes */
        rt_ret_stdcall(0, 0);
        return;
    }
    o_00653e00();
}

/* ---- Results ---- */

/* The result handler 0x654180 (club, code, stage, &status, fixture, arg) ret 0x18 of the three groups: a result of these
 * stages goes to the table of the club's own group, with id 0 for the play-off (two or more rounds) and 1 for a
 * play-out (one round). */
void o_00654180(void);
RT_WRAP(00654180, ita_c_result)
{
    uint32_t obj = cpu.ecx, club = rd32(g_mem, cpu.esp + 4);
    int stage = g_mem[cpu.esp + 0xc];
    if (stage != 0xff && form_of(obj, NULL) != ITA_C_NONE) {
        uint32_t arr = rd32(g_mem, obj + COMP_STAGES);
        int now = (int32_t)rd32(g_mem, obj + COMP_STAGE_NOW);
        uint32_t cup = readable(arr) && stage <= now ? rd32(g_mem, arr + 4u * (uint32_t)stage) : 0;
        int place = 0, g = club_place(club, &place);
        if (rt_unwinding) return;
        if (readable(cup) && g >= 0) {
            int rounds = (int16_t)rd16(g_mem, cup + CUP_ROUND_COUNT);
            g_mem[cpu.esp + 0xc] = rounds >= 2 ? 0 : 1;
            cpu.ecx = group_obj(g);
            int code = (int8_t)g_mem[cpu.esp + 8];
            if (code == 1)
                fprintf(stderr, "recomp: serie c play-off: %d: %s won by %.40s (group %c %s)\n",
                        (int16_t)rd16(g_mem, obj + COMP_YEAR), rounds >= 2 ? "play-off" : "play-out", win_str(club + 4),
                        "ABC"[g], place_word(place));
        }
    }
    o_00654180();
}

/* ---- The ties of a round ---- */

static int game_random(int n, void *ctx)
{
    (void)ctx;
    uint32_t a[1] = {(uint32_t)n};
    uint32_t r = call_cdecl(F_RANDOM, 1, a);
    return rt_unwinding ? 0 : (int)r;
}

int season_ita_c_draw_round(uint32_t cup, int round)
{
    if (!on() || !readable(cup) || round < 0) return 0;
    uint32_t rec = rd32(g_mem, cup + COMP_RECORD), objects = rd32(g_mem, COMP_OBJECTS);
    if (!readable(rec) || !readable(objects)) return 0;
    int32_t id = (int32_t)rd32(g_mem, rec), slots = (int32_t)rd32(g_mem, COMP_SLOTS);
    uint32_t league = id >= 0 && id < slots ? rd32(g_mem, objects + 4u * (uint32_t)id) : 0;
    if (!readable(league) || season_ita_group(league) < 0) return 0;
    uint32_t arr = rd32(g_mem, league + COMP_STAGES);
    int nr = (int16_t)rd16(g_mem, cup + CUP_ROUND_COUNT);
    if (nr < 2 || !readable(arr) || rd32(g_mem, arr) != cup || form_of(league, NULL) == ITA_C_NONE) return 0;
    ItaCPlan p;
    uint32_t tables[ITA_C_GROUPS] = {0, 0, 0};
    int held = 0;
    for (int no_cup = 0; no_cup < 2 && !held && !rt_unwinding; no_cup++)
        held = plan_of(league, &p, tables, no_cup) && p.rounds == nr && list_fits(cup, &p, tables);
    if (rt_unwinding) return 1;
    uint32_t rounds = rd32(g_mem, cup + CUP_ROUNDS), ties = rd32(g_mem, cup + CUP_TIES), list = rd32(g_mem, cup + CUP_LIST);
    if (!held || round >= nr || !readable(rounds) || !readable(ties) || !readable(list)) {
        fprintf(stderr, "recomp: serie c play-off: round %d: the plan does not fit the stage, the ties stay\n", round + 1);
        return 1;
    }
    uint32_t t0 = rd32(g_mem, ties + 4u * (uint32_t)round);
    int k = (int16_t)rd16(g_mem, rounds + (uint32_t)round * ROUND_SIZE + 0x1a);
    if (k < 1 || k > ITA_C_MAX / 2 || k != p.round[round].ties || !readable(t0)) return 1;
    ItaCSide s[ITA_C_MAX];
    int16_t raw[ITA_C_MAX][3];
    for (int t = 0; t < k; t++) {
        uint32_t tie = t0 + (uint32_t)t * TIE_SIZE;
        if (g_mem[tie + TIE_BUILT]) return 1;                  /* a round already built */
        for (int side = 0; side < 2; side++) {
            int i = 2 * t + side;
            raw[i][0] = (int16_t)rd16(g_mem, tie + 2u * (uint32_t)side);
            raw[i][1] = (int16_t)rd16(g_mem, tie + 0x0au + 2u * (uint32_t)side);
            raw[i][2] = (int16_t)rd16(g_mem, tie + 0x0eu + 2u * (uint32_t)side);
            if (raw[i][0] < 0 || raw[i][0] >= p.n) return 1;   /* a winner to come */
            s[i].entrant = raw[i][0];
            s[i].tie = raw[i][1] >= 0 && raw[i][2] == round - 1 ? raw[i][1] : -1;
        }
    }
    int pair[ITA_C_MAX / 2][2], through[ITA_C_MAX / 2];
    if (ita_c_pairs(&p, round, s, 2 * k, game_random, NULL, pair, through) != k || rt_unwinding) {
        fprintf(stderr, "recomp: serie c play-off: round %d: the sides do not fit the round, the ties stay\n", round + 1);
        return 1;
    }
    int high = p.round[round].level != ITA_C_LEVEL_PEN;
    int16_t out[ITA_C_MAX][3];
    for (int t = 0; t < k; t++)
        for (int side = 0; side < 2; side++) memcpy(out[2 * t + side], raw[pair[t][side]], sizeof out[0]);
    for (int t = 0; t < k; t++) {
        uint32_t tie = t0 + (uint32_t)t * TIE_SIZE;
        for (int side = 0; side < 2; side++) {
            wr16(g_mem, tie + 2u * (uint32_t)side, (uint16_t)out[2 * t + side][0]);
            wr16(g_mem, tie + 0x0au + 2u * (uint32_t)side, (uint16_t)out[2 * t + side][1]);
            wr16(g_mem, tie + 0x0eu + 2u * (uint32_t)side, (uint16_t)out[2 * t + side][2]);
        }
        int h = s[pair[t][0]].entrant, a = s[pair[t][1]].entrant;
        /* The side through on a level score: its list byte +4 below the other's. One match: 0x51cdb6..0x51cdc1. Two legs:
         * apply_round_rules 0x521d60 compares the bytes when it ORs +0x0f 0x800 into the second leg: the second leg's
         * home side through (0x521ddf) or its away side (0x1000, 0x521dcb), and penalties with equal bytes (0x521deb). */
        if (high) {
            g_mem[list + 6u * (uint32_t)(through[t] ? a : h) + 4] = 1;
            g_mem[list + 6u * (uint32_t)(through[t] ? h : a) + 4] = 2;
        }
        fprintf(stderr, "recomp: serie c play-off: %d round %d tie %d: %.40s (%c %s) v %.40s (%c %s)%s\n",
                (int16_t)rd16(g_mem, league + COMP_YEAR), round + 1, t + 1, win_str(entrant_club(&p, tables, h) + 4),
                p.form == ITA_C_GROUP8 ? "AB"[season_ita_group(league)] : "ABC"[p.e[h].group], place_word(p.e[h].place),
                win_str(entrant_club(&p, tables, a) + 4),
                p.form == ITA_C_GROUP8 ? "AB"[season_ita_group(league)] : "ABC"[p.e[a].group], place_word(p.e[a].place),
                p.round[round].legs == 2 ? " (two legs)" : "");
    }
    return 1;
}

/* ---- The season change ---- */

/* ItaSerC1a and ItaSerC1b record_final_positions 0x650050 (slot +0xa4, thiscall () ret 0): each row's place, as
 * League::record_final_positions 0x68aa30 (0x650062..0x6500a3), then the clubs of stage 0 (0x65005b) by their result in
 * it, with no test of the stage: the winner gets place 2, the runner-up 3, the others 4 and on (0x6500a7..0x6500ef). That
 * is right for the group's own play-off (the class's, and the complete one of 2013/14, whose eight clubs are places 2 to
 * 9). In the other forms stage 0 is not made, is the play-out or holds clubs of three groups: there the table gives the
 * places. */
void o_00650050(void);
RT_WRAP(00650050, ita_c1_final_places)
{
    uint32_t obj = cpu.ecx;
    if (on()) {
        int form = form_of(obj, NULL), table = form != ITA_C_NONE;
        uint32_t stage = season_po_stage_at(obj, 0), win, second;
        if (form == ITA_C_GROUP8) table = !season_po_knockout_winners(stage, &win, &second);
        else if (!table) table = !stage || g_mem[stage + COMP_TYPE] != 1;
        if (table) {
            rt_jump(0x0068aa30u);
            return;
        }
    }
    o_00650050();
}

int season_ita_c_all_up(uint32_t obj)
{
    int form = form_of(obj, NULL);
    return form == ITA_C_CROSS8 || form == ITA_C_NAT16 || form == ITA_C_NAT;
}

int season_ita_c_pending(uint32_t obj)
{
    if (!readable(obj) || form_of(obj, NULL) == ITA_C_NONE || !table_final(obj)) return 0;
    int now = (int32_t)rd32(g_mem, obj + COMP_STAGE_NOW), count = (int32_t)rd32(g_mem, obj + COMP_STAGE_COUNT);
    if (now < 0) return count >= 1;
    if (now + 1 < count) return 1;          /* the play-out between groups to come */
    uint32_t vt = rd32(g_mem, obj), args[2] = {1, 1};
    return !(call_this(rd32(g_mem, vt + 0x10), obj, 2, args) & 0xff);     /* check_complete(1, 1) */
}

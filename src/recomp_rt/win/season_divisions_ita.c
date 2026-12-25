/* Italy's single Serie C of three groups, 2014/15 on (season_divisions_ita.h, 0.6.0 slice 20b). */
#include "win.h"
#include "../rt_host.h"
#include "season.h"
#include "season_change.h"
#include "season_comps.h"
#include "season_rules.h"
#include "season_names.h"
#include "season_divisions_ita.h"
#include "season_cup_sizes_west.h"
#include "season_ita_second.h"
#include "season_ita_c_playoff.h"
#include "season_sizes.h"
#include "season_sizes_ita.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define COMP_OBJECTS 0xadadfcu          /* g_comp_object_table */
#define COMP_RECORDS 0xae23d0u          /* club_comp records, 0x6b bytes each (as 0x6422ed..0x642306) */
#define COMP_RECORD_SIZE 0x6bu
#define CLUBS 0xae23b4u
#define CLUB_COUNT 0xae235cu
#define CLUB_SIZE 0x245u
#define NATION_COUNT 0xae2350u          /* the national teams: 2 rows each at the end of the club table */
#define KEY_A 0x9cf570u
#define KEY_B 0x9cf574u
#define KEY_C1A 0x9cf578u
#define KEY_C1B 0x9cf57cu
#define KEY_C2A 0x9cf580u
#define KEY_C2B 0x9cf584u
#define KEY_C2C 0x9cf588u
#define KEY_SERIE_D 0x9cf58cu
#define KEY_ITALY 0x9cf360u             /* the nation record of Italy (0x6422af) */
#define HUMANS 0xb7431cu                /* the manager list: 0x7875e0 (club) tells a human manager (0x6426ec) */

#define F_RELEGATE_TO 0x006831a0u       /* thiscall (club, record, 1) ret 0xc: the club's division becomes record */
#define F_PROMOTE_TO 0x006830b0u        /* thiscall (club, record, vacancy): 1 as 0x6422f4, 0 as 0x689d68 */
#define F_PROMOTE_RELEGATE 0x00689c80u  /* league_promote_and_relegate, thiscall (upper, lower, 1, pairwise, up, down) */
#define F_TIER_LIMIT 0x0068a980u        /* League::limit_club_division_tier, thiscall (1, 3, -3, 1) (0x6418e0) */
#define F_SHUFFLE 0x004afbd0u           /* cdecl (array, count, k), as 0x6422de */
#define F_QSORT 0x00945333u
#define F_LATITUDE 0x0053fd40u          /* database_compare_clubs_by_latitude (qsort of club pointers, 0x642826) */
#define F_LEAGUE_ROW 0x006826d0u        /* League::get_table_row, thiscall (index) */
#define F_MALLOC 0x00944e46u
#define F_FREE 0x009452cau
#define F_IS_HUMAN 0x007875e0u          /* thiscall on [HUMANS] (club), 0x6426ec */
#define F_NEWS_NEW 0x0077bbe0u          /* news item constructor, thiscall (0x13, 0), 0x642700 */
#define F_NEWS_ARG 0x00785790u          /* thiscall (index, id), 0x64271e and 0x64272f */
#define F_NEWS_SEND 0x007861e0u         /* thiscall on [HUMANS] (news, club), 0x642745 */
#define F_GROUP_DATE 0x0068a160u        /* league_round_set_date, cdecl (table, round, day, month, year+, weekday, time, year, 0) */
#define F_GROUP_SLOT 0x0068a1c0u        /* league_round_set_match_slot, cdecl (table, round, slot, -1, -1, -1, 0) */

#define ROW_SIZE 0x3bu
#define ROW_STATUS 0x37u
#define STATUS_DOWN 3
#define GROUP_ROUND_SIZE 0x41u
#define ORIGINAL_CLUBS 18
#define MAX_CLUBS 20
#define GROUPS 3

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

static uint32_t object_of(uint32_t key)
{
    int32_t id = (int32_t)rd32(g_mem, key);
    uint32_t table = rd32(g_mem, COMP_OBJECTS);
    if (id < 0 || !readable(table)) return 0;
    uint32_t obj = rd32(g_mem, table + 4u * (uint32_t)id);
    return readable(obj) ? obj : 0;
}

static uint32_t record_of(uint32_t key)
{
    int32_t id = (int32_t)rd32(g_mem, key);
    uint32_t recs = rd32(g_mem, COMP_RECORDS);
    return id >= 0 && readable(recs) ? recs + COMP_RECORD_SIZE * (uint32_t)id : 0;
}

static const uint32_t GROUP_KEY[GROUPS] = {KEY_C1A, KEY_C1B, KEY_C2A};

/* ---- The rows ---- */

/* The row of group g in season s, or NULL when not held. */
static const SeasonRule *group_row(int s, int g)
{
    static const char *const comp[GROUPS] = {"Serie C group A", "Serie C group B", "Serie C group C"};
    static const char *const file[GROUPS] = {"ita_ser_c1a", "ita_ser_c1b", "ita_ser_c2a"};
    const SeasonRule *last = NULL;      /* the latest row before season s that is not unknown */
    int later = 0, unknown = 0;         /* the file has a row in season s or after it; the row of s is unknown */
    for (int i = 0, n = season_rules_count(); i < n; i++) {
        const SeasonRule *r = season_rules_row(i);
        if (strcmp(r->comp_file, file[g])) continue;
        if (r->season >= s) later = 1;
        if (strcmp(r->comp, comp[g])) continue;
        if (r->season == s) {
            if (r->clubs != SEASON_RULE_UNKNOWN) return r->clubs >= 2 && r->clubs <= MAX_CLUBS ? r : NULL;
            unknown = 1;
        }
        if (r->season < s && r->clubs != SEASON_RULE_UNKNOWN && (!last || r->season > last->season)) last = r;
    }
    /* A last row that is not held (or na) still ends the era. */
    if (!last || last->clubs < 2 || last->clubs > MAX_CLUBS) return NULL;
    return !later || unknown ? last : NULL;
}

/* The rules season of a season year: the year itself with changing rules on, the start year with them off; 0
 * in the base game and with the season code off. */
static int rules_season(int year)
{
    if (!season_game_changes()) return 0;
    return season_changing_rules() ? year : season_start_year();
}

/* 1 when the table holds a row of a Serie C group in any season. */
static int groups_in_table(void)
{
    static const char *const comp[GROUPS] = {"Serie C group A", "Serie C group B", "Serie C group C"};
    static const char *const file[GROUPS] = {"ita_ser_c1a", "ita_ser_c1b", "ita_ser_c2a"};
    for (int i = 0, n = season_rules_count(); i < n; i++) {
        const SeasonRule *r = season_rules_row(i);
        for (int g = 0; g < GROUPS; g++)
            if (!strcmp(r->comp_file, file[g]) && !strcmp(r->comp, comp[g])) return 1;
    }
    return 0;
}

#define IDLE_YEAR 2999                  /* a competition that never returns waits for year 2999 with no fixtures */

static int extra_division_flag(void);

/* The game is in the era by its state. */
static int era_by_state(void)
{
    uint32_t c2a = object_of(KEY_C2A), c2b = object_of(KEY_C2B);
    if (!c2a) return 0;
    if (!extra_division_flag()) return 1;
    return !c2b || (int16_t)rd16(g_mem, c2b + 0x40) == IDLE_YEAR;
}

static int era_of_year(int year)
{
    int s = rules_season(year);
    if (s && !groups_in_table()) return era_by_state();
    return s && group_row(s, 0) && group_row(s, 1) && group_row(s, 2);
}

/* The clubs of group g in season s: its row, or with no group row in the table (above) the clubs its table holds now
 * (+0x3e: the season just played while the season change runs), so the regroup keeps each group's count. */
static int group_clubs(int s, int g)
{
    const SeasonRule *r = group_row(s, g);
    if (r) return r->clubs;
    if (!s || groups_in_table() || !era_by_state()) return 0;
    uint32_t obj = object_of(GROUP_KEY[g]);
    int n = obj ? (int16_t)rd16(g_mem, obj + 0x3e) : 0;
    return n >= 2 && n <= MAX_CLUBS ? n : 0;
}

/* ---- The two-group Serie C2, 2011/12 to 2013/14 ---- With the extra division flag the original plays C2 in
 * three groups of 18 (C2/A, C2/B, C2/C, 0x835678..0x835721). */
static const SeasonRule *c2_row(int s, int g)
{
    static const char *const comp[GROUPS] = {"Serie C2 group A", "Serie C2 group B", "Serie C2 group C"};
    static const char *const file[GROUPS] = {"ita_ser_c2a", "ita_ser_c2b", "ita_ser_c2c"};
    for (int i = 0, n = season_rules_count(); i < n; i++) {
        const SeasonRule *r = season_rules_row(i);
        if (r->season == s && !strcmp(r->comp_file, file[g]) && !strcmp(r->comp, comp[g]))
            return r->clubs >= 2 ? r : NULL;
    }
    return NULL;
}

static int two_c2_of_year(int year)
{
    int s = rules_season(year);
    return s && extra_division_flag() && !era_of_year(year) && c2_row(s, 0) && c2_row(s, 1) && !c2_row(s, 2);
}

/* The clubs of C2 group g (0 or 1) in a two-group season s: its row, at most 20. */
static int c2_clubs(int s, int g)
{
    const SeasonRule *r = c2_row(s, g);
    int n = r ? r->clubs : 0;
    return n > MAX_CLUBS ? MAX_CLUBS : n;
}

static const uint32_t C2_KEY[GROUPS] = {KEY_C2A, KEY_C2B, KEY_C2C};

/* The C2 group (0 A, 1 B, 2 C) of a league object by its record (+4), or -1. */
static int c2_group(uint32_t obj)
{
    uint32_t rec = readable(obj) ? rd32(g_mem, obj + 4) : 0;
    for (int g = 0; g < GROUPS; g++)
        if (rec && rec == record_of(C2_KEY[g])) return g;
    return -1;
}

/* 1 when obj is C2/A or C2/B in a two-group season of its year. */
static int two_c2(uint32_t obj)
{
    int g = c2_group(obj);
    return g >= 0 && g < 2 && two_c2_of_year((int16_t)rd16(g_mem, obj + 0x40));
}

int season_ita_group(uint32_t obj)
{
    if (!readable(obj)) return -1;
    /* By the object's record (+4): while the constructor runs, the object is not yet in [0xadadfc] (the module and
     * build_comp_object_table 0x8386f0 fill it later). */
    uint32_t rec = rd32(g_mem, obj + 4);
    for (int g = 0; g < GROUPS; g++)
        if (rec && rec == record_of(GROUP_KEY[g])) return g;
    return -1;
}

int season_ita_serie_c(uint32_t obj)
{
    return season_ita_group(obj) >= 0 && era_of_year((int16_t)rd16(g_mem, obj + 0x40));
}

/* The clubs whose division is the record of a key id. */
static int clubs_of(uint32_t key)
{
    uint32_t rec = record_of(key), table = rd32(g_mem, CLUBS);
    int count = (int)rd32(g_mem, CLUB_COUNT), n = 0;
    for (int i = 0; rec && readable(table) && i < count; i++) n += rd32(g_mem, table + CLUB_SIZE * (uint32_t)i + 0x57) == rec;
    return n;
}

int season_ita_division_size(const char *name, int season)
{
    static const char *const div[5] = {"Italian Serie C1/A", "Italian Serie C1/B", "Italian Serie C2/A",
                                       "Italian Serie C2/B", "Italian Serie C2/C"};
    if (name && two_c2_of_year(season)) {
        for (int k = 0; k < GROUPS; k++)
            if (!strcmp(name, div[GROUPS - 1 + k])) return k < 2 ? c2_clubs(rules_season(season), k) : 0;
        return -1;
    }
    if (!name || !era_of_year(season)) return -1;
    for (int k = 0; k < 5; k++)
        if (!strcmp(name, div[k])) {
            if (k >= GROUPS) return 0;          /* the division ends: no league is built for it (below) */
            return group_clubs(rules_season(season), k);
        }
    return -1;
}

/* ---- Sizes ---- */

int season_ita_cap(uint32_t obj, int cap)
{
    int g = season_ita_group(obj);
    return g >= 0 && g < 2 && season_ita_serie_c(obj) && cap < MAX_CLUBS ? MAX_CLUBS : cap;
}

uint32_t rt_ita_table_bytes(uint32_t obj, uint32_t original)
{
    if ((season_ita_serie_c(obj) || two_c2(obj)) && original < MAX_CLUBS * ROW_SIZE) return MAX_CLUBS * ROW_SIZE;
    /* Outside the era C1/A and C1/B are grown classes of the size engine (league_sizes.py GROWN, 0.7.2 slice 9: 19 in
     * C1/A in 2004/05). */
    return rt_league_table_bytes(obj, original);
}

/* The count store of C2/A's create_table (0x653aa2), and of C2/B's (0x657f62, through rt_ita_c2_end_clubs): the clubs
 * of its division, at most 20, in the Serie C era (C2/A) and in a two-group C2 season. */
static uint32_t own_clubs(uint32_t obj, uint32_t key, uint32_t original)
{
    int have = clubs_of(key), n = have > MAX_CLUBS ? MAX_CLUBS : have;
    if (n < 2) return original;
    /* check_complete 0x689ad0 counts the matches again: a group of 20 that goes back to 18 (C2 from 2012/13) kept the
     * 38 of its last season, was never complete, and Serie A never started 2013/14. */
    if ((uint32_t)n != original || (int16_t)rd16(g_mem, obj + 0x3e) != n) wr16(g_mem, obj + 0xa7, 0xffffu);
    return (uint32_t)n;
}

uint32_t rt_ita_c2a_clubs(uint32_t obj, uint32_t original)
{
    return season_ita_serie_c(obj) || two_c2(obj) ? own_clubs(obj, KEY_C2A, original) : original;
}

/* The match days of a group of 20 (38): the original's 34 of C1/A (create_schedule 0x64ad80, 0x64ae06..0x64b3a0. */
typedef struct { int8_t day, month, year, weekday, time; } Day;
static const Day DAYS_38[38] = {
    {22, 7, 0, 6, 1}, {29, 7, 0, 6, 1}, {5, 8, 0, 6, 1}, {12, 8, 0, 6, 1}, {19, 8, 0, 6, 1}, {26, 8, 0, 6, 1},
    {3, 9, 0, 6, 1}, {10, 9, 0, 6, 1}, {17, 9, 0, 6, 1}, {24, 9, 0, 6, 1}, {27, 9, 0, 3, 2}, {31, 9, 0, 6, 1},
    {7, 10, 0, 6, 1}, {14, 10, 0, 6, 1}, {21, 10, 0, 6, 1}, {28, 10, 0, 6, 1}, {5, 11, 0, 6, 1}, {12, 11, 0, 6, 1},
    {19, 11, 0, 6, 1}, {6, 0, 1, 3, 2}, {16, 0, 1, 6, 1}, {23, 0, 1, 6, 1}, {30, 0, 1, 6, 1}, {13, 1, 1, 6, 1},
    {20, 1, 1, 6, 1}, {27, 1, 1, 6, 1}, {5, 2, 1, 6, 1}, {9, 2, 1, 3, 2}, {12, 2, 1, 6, 1}, {19, 2, 1, 6, 1},
    {26, 2, 1, 6, 1}, {2, 3, 1, 6, 1}, {5, 3, 1, 2, 2}, {9, 3, 1, 6, 1}, {16, 3, 1, 6, 1}, {23, 3, 1, 6, 1},
    {30, 3, 1, 6, 1}, {7, 4, 1, 6, 1}};

/* create_schedule of C1/A, C1/B and C2/A, thiscall (stage, &rounds, &name, &flag) ret 0x10. */
static int schedule(uint32_t key)
{
    uint32_t obj = cpu.ecx;
    if ((int8_t)rt_arg(0) != -1 || !(season_ita_serie_c(obj) || two_c2(obj))) return 0;
    int n = clubs_of(key);
    if (n > MAX_CLUBS) n = MAX_CLUBS;
    if (n <= ORIGINAL_CLUBS) return 0;
    int rounds = 2 * (n + (n & 1) - 1);
    if (rounds > 38) rounds = 38;
    uint32_t sz[1] = {(uint32_t)rounds * GROUP_ROUND_SIZE};
    uint32_t t = call_cdecl(F_MALLOC, 1, sz);
    if (rt_unwinding) return 1;
    if (!readable(t)) return 0;
    uint32_t year = (uint32_t)(int16_t)rd16(g_mem, obj + 0x40);
    for (int r = 0; r < rounds && !rt_unwinding; r++) {
        const Day *d = &DAYS_38[r + 38 - rounds];
        uint32_t a[9] = {t, (uint32_t)r, (uint32_t)d->day, (uint32_t)d->month, (uint32_t)d->year, (uint32_t)d->weekday,
                         (uint32_t)d->time, year, 0};
        call_cdecl(F_GROUP_DATE, 9, a);
        uint32_t s[7] = {t, (uint32_t)r, 0, 0xffffffffu, 0xffffffffu, 0xffffffffu, 0};
        if (!rt_unwinding) call_cdecl(F_GROUP_SLOT, 7, s);
    }
    if (rt_unwinding) return 1;
    uint32_t out_rounds = rt_arg(1), out_name = rt_arg(2), out_flag = rt_arg(3);
    if (readable(out_flag)) wr32(g_mem, out_flag, 1);      /* as 0x64ada4 */
    if (readable(out_rounds)) wr16(g_mem, out_rounds, (uint16_t)rounds);
    if (readable(out_name)) wr16(g_mem, out_name, 0);
    fprintf(stderr, "recomp: serie c: %.50s %u: %d clubs, %d match days\n", win_str(rd32(g_mem, obj + 4) + 4), year, n,
            rounds);
    rt_ret_stdcall(t, 4);
    return 1;
}

void o_0064ad80(void);
void o_0064ef30(void);
void o_006531a0(void);
void o_00657660(void);
/* C1/A and C1/B are also grown classes of the size engine. */
static void c1_schedule(uint32_t key, void (*original)(void))
{
    uint32_t self = cpu.ecx, count_at = rt_arg(1);
    int stage = (int8_t)(rt_arg(0) & 0xff);
    if (schedule(key)) return;
    original();
    if (!rt_unwinding) season_sizes_schedule(self, stage, count_at);
    if (!rt_unwinding) season_sizes_ita_playout_template(self, stage, cpu.eax);   /* open item 253 */
}
RT_WRAP(0064ad80, c1a_schedule) { c1_schedule(KEY_C1A, o_0064ad80); }
RT_WRAP(0064ef30, c1b_schedule) { c1_schedule(KEY_C1B, o_0064ef30); }
RT_WRAP(006531a0, c2a_schedule)
{
    uint32_t self = cpu.ecx;
    int stage = (int8_t)(rt_arg(0) & 0xff);
    if (schedule(KEY_C2A)) return;
    o_006531a0();
    if (!rt_unwinding) season_sizes_ita_playout_template(self, stage, cpu.eax);   /* open item 253 */
}
/* ItaSerC2b::create_schedule 0x657660 (D 0x22 at 0x65769d, block 0x8a2 at 0x657698): C2/B of 20 in 2011/12. */
RT_WRAP(00657660, c2b_schedule) { if (!schedule(KEY_C2B)) o_00657660(); }

/* ---- The season change ---- */

/* The era of the season that ItaSerA starts: its year + 1 (start_new_season adds 1 at 0x641789, after the chain). */
static int next_era(uint32_t serie_a) { return era_of_year((int16_t)rd16(g_mem, serie_a + 0x40) + 1); }
static int next_season(uint32_t serie_a) { return rules_season((int16_t)rd16(g_mem, serie_a + 0x40) + 1); }

static uint32_t row_club(uint32_t league, int i, int *status)
{
    uint32_t a[1] = {(uint32_t)i};
    uint32_t row = call_this(F_LEAGUE_ROW, league, 1, a);
    if (rt_unwinding || !readable(row)) return 0;
    if (status) *status = g_mem[row + ROW_STATUS];
    return rd32(g_mem, row);
}

/* The clubs that the chain of this season change sends to the Serie D: the regroup does not take them back up (the
 * original takes its Serie D clubs up before it sends C2 clubs down, 0x6422de..0x64230c, then 0x642367). */
static uint32_t just_down[256];
static int just_down_n;

static int went_down(uint32_t club)
{
    for (int i = 0; i < just_down_n; i++)
        if (just_down[i] == club) return 1;
    return 0;
}

static void send_down(uint32_t serie_a, uint32_t club, uint32_t serie_d)
{
    uint32_t r[3] = {club, serie_d, 1};
    call_this(F_RELEGATE_TO, serie_a, 3, r);
    if (just_down_n < 256) just_down[just_down_n++] = club;
}

/* The Italian clubs whose division is record (0 for none: no division), less this season's relegated clubs. */
static int pool(uint32_t record, uint32_t *out, int max)
{
    uint32_t table = rd32(g_mem, CLUBS), italy = rd32(g_mem, KEY_ITALY);
    int count = (int)rd32(g_mem, CLUB_COUNT), n = 0;
    if (record == 0) count -= 2 * (int)rd32(g_mem, NATION_COUNT);
    for (int i = 0; readable(table) && i < count && n < max; i++) {
        uint32_t c = table + CLUB_SIZE * (uint32_t)i, nat = rd32(g_mem, c + 0x53);
        if (rd32(g_mem, c + 0x57) != record || !readable(nat) || rd32(g_mem, nat) != italy) continue;
        if (record == 0 && (int16_t)rd16(g_mem, c + 0x80) <= 1) continue;       /* no extinct or empty club */
        if (went_down(c)) continue;
        if (season_ita_second_pool_skip(c)) continue;   /* open item 117: no second team in its club's division */
        out[n++] = c;
    }
    return n;
}

static void shuffle(uint32_t *clubs, int n, int k)
{
    if (n <= 1) return;
    uint32_t sz[1] = {4u * (uint32_t)n};
    uint32_t a = call_cdecl(F_MALLOC, 1, sz);
    if (rt_unwinding || !readable(a)) return;
    for (int i = 0; i < n; i++) wr32(g_mem, a + 4u * (uint32_t)i, clubs[i]);
    uint32_t s[3] = {a, (uint32_t)n, (uint32_t)k};
    call_cdecl(F_SHUFFLE, 3, s);
    if (rt_unwinding) return;
    for (int i = 0; i < n; i++) clubs[i] = rd32(g_mem, a + 4u * (uint32_t)i);
    uint32_t f[1] = {a};
    call_cdecl(F_FREE, 1, f);
}

static int by_reputation(const void *a, const void *b)
{
    int x = (int16_t)rd16(g_mem, *(const uint32_t *)a + 0x80), y = (int16_t)rd16(g_mem, *(const uint32_t *)b + 0x80);
    return (y > x) - (y < x);
}

/* An ended league leaves the links of the leagues: +0x1c the record of the league above, +0x20 the one below (-1 for
 * none). */
static void ita_unlink(uint32_t obj)
{
    uint32_t table = rd32(g_mem, COMP_OBJECTS), slots = rd32(g_mem, 0xadadf8u);
    int32_t id = (int32_t)rd32(g_mem, rd32(g_mem, obj + 4)), below = (int32_t)rd32(g_mem, obj + 0x20);
    for (uint32_t i = 0; readable(table) && i < slots && i < 4096; i++) {
        uint32_t o = rd32(g_mem, table + 4u * i);
        if (readable(o) && o != obj && (int32_t)rd32(g_mem, o + 0x20) == id) wr32(g_mem, o + 0x20, (uint32_t)below);
        if (readable(o) && o != obj && below >= 0 && i == (uint32_t)below)
            wr32(g_mem, o + 0x1c, rd32(g_mem, obj + 0x1c));
    }
    wr32(g_mem, obj + 0x20, 0xffffffffu);
}

static void unlink_ended(void)
{
    const uint32_t keys[2] = {KEY_C2B, KEY_C2C};
    for (int k = 0; k < 2; k++) {
        uint32_t obj = object_of(keys[k]);
        if (obj && (int16_t)rd16(g_mem, obj + 0x40) == IDLE_YEAR) ita_unlink(obj);
    }
}

/* C2/B or C2/C ends while the game runs: the year 2999, so it makes no fixtures and the chain never starts it again
 * (0x641986). */
static void idle(uint32_t obj)
{
    if (!obj) return;
    wr16(g_mem, obj + 0x40, IDLE_YEAR);
    ita_unlink(obj);
    fprintf(stderr, "recomp: serie c: %.50s ends (year %d)\n", win_str(rd32(g_mem, obj + 4) + 4), IDLE_YEAR);
}

/* The change into the era. */
static void change_into_era(uint32_t serie_a)
{
    uint32_t serie_d = record_of(KEY_SERIE_D), group_c = record_of(KEY_C2A);
    const uint32_t keys[2] = {KEY_C2B, KEY_C2C};
    for (int k = 0; k < 2 && !rt_unwinding; k++) {
        uint32_t obj = object_of(keys[k]);
        if (!obj) continue;
        if ((int16_t)rd16(g_mem, obj + 0x40) == IDLE_YEAR) {
            /* Ended before: its table is old, so its clubs go by their
             * division (+0x57), into group C. */
            uint32_t rec = rd32(g_mem, obj + 4), table = rd32(g_mem, CLUBS);
            int count = (int)rd32(g_mem, CLUB_COUNT), joined = 0;
            for (int i = 0; rec && readable(table) && i < count; i++)
                if (rd32(g_mem, table + CLUB_SIZE * (uint32_t)i + 0x57) == rec) {
                    wr32(g_mem, table + CLUB_SIZE * (uint32_t)i + 0x57, group_c);
                    joined++;
                }
            fprintf(stderr, "recomp: serie c: %.50s (ended): %d clubs to the Serie C\n", win_str(rec + 4), joined);
            continue;
        }
        int n = (int16_t)rd16(g_mem, obj + 0x3e), joined = 0, down = 0;
        for (int i = 0; i < n && n <= 60 && !rt_unwinding; i++) {
            int st = 0;
            uint32_t club = row_club(obj, i, &st);
            if (!readable(club)) continue;
            if (st == STATUS_DOWN) {
                send_down(serie_a, club, serie_d);
                down++;
            } else {
                wr32(g_mem, club + 0x57, group_c);              /* a move within the tier, as the regroup 0x642852 */
                joined++;
            }
        }
        if (rt_unwinding) return;
        fprintf(stderr, "recomp: serie c: %.50s: %d clubs to the Serie C, %d to the Serie D\n",
                win_str(rd32(g_mem, obj + 4) + 4), joined, down);
        idle(obj);
    }
}

/* The last season of each group club. */
static void mark_last_season(void)
{
    for (int i = 0; i < GROUPS; i++) {
        uint32_t obj = object_of(GROUP_KEY[i]), rec = record_of(GROUP_KEY[i]);
        uint32_t rows = obj ? rd32(g_mem, obj + 0xb1) : 0;
        if (!obj || !readable(rows) || !g_mem[rows + 0x11]) continue;
        int n = (int16_t)rd16(g_mem, obj + 0x3e);
        for (int k = 0; k < n && n <= 60 && !rt_unwinding; k++) {
            uint32_t club = row_club(obj, k, NULL);
            if (!readable(club)) continue;
            wr32(g_mem, club + 0x5b, rec);
            g_mem[club + 0x5f] = (uint8_t)(k + 1);
        }
    }
}

/* The points of row k of league (the column that sort_table reads: league_compare_table_rows 0x683210 takes row +
 * [league + 0xad] x 14 + 0x19, 0x683264..0x683275). */
static int row_points(uint32_t league, int k)
{
    uint32_t a[1] = {(uint32_t)k};
    uint32_t row = call_this(F_LEAGUE_ROW, league, 1, a);
    if (rt_unwinding || !readable(row)) return -1;
    return (int16_t)rd16(g_mem, row + 14u * rd32(g_mem, league + 0xad) + 0x19);
}

static void set_status(uint32_t league, int k, uint8_t st)
{
    uint32_t a[1] = {(uint32_t)k};
    uint32_t row = call_this(F_LEAGUE_ROW, league, 1, a);
    if (!rt_unwinding && readable(row)) g_mem[row + ROW_STATUS] = st;
}

/* ---- The C1 play-out of the season (open item 253) ---- */

/* create_playoff_stages of C1/A 0x64ba70, C1/B 0x64fc30 and C2/A 0x653e90 (group C of the Serie C era), thiscall, no
 * arguments. */
static void stage_slots(uint32_t self)
{
    uint32_t stages = rd32(g_mem, self + 0xcu);
    if (readable(stages) && rt_is_block(stages) && rt_block_size(stages) < 8u) {
        uint32_t old_bytes = rt_block_size(stages), grown = season_sizes_game_malloc(8u);
        /* A failed malloc of 8 bytes ends the game anyway (the original's own operator new 0x944cf1 has no fallback
         * either), so nothing more is done here. */
        if (rt_unwinding || !grown) return;
        memcpy(g_mem + grown, g_mem + stages, old_bytes);
        wr32(g_mem, self + 0xcu, grown);
        season_sizes_game_free(stages);
        if (rt_unwinding) return;
    }
    wr32(g_mem, self + 0x2cu, 2);
}

/* The play-out of the season once the table is final: the shape (season_sizes_ita_playout_shape) less the ties of the
 * points gap, whose rows go to gone[] and safe[]. */
int season_ita_playout_final(uint32_t self, ItaPlayout *p, int *gone, int *safe)
{
    int n = (int16_t)rd16(g_mem, self + 0x3e);
    season_sizes_ita_playout_shape(self, p);
    if (!ita_c1_gap_rule(season_rule_year((int16_t)rd16(g_mem, self + 0x40))) || p->ties <= 0 || n > MAX_CLUBS)
        return 0;
    int pts[MAX_CLUBS];
    for (int k = 0; k < n && !rt_unwinding; k++) pts[k] = row_points(self, k);
    if (rt_unwinding) return 0;
    return ita_c1_playout_gap(p, pts, gone, safe);
}

static void playout_build(void (*original)(void), int group_c)
{
    uint32_t self = cpu.ecx;
    /* 0.7.4 slice 10: a season of the Serie C play-offs builds its own stages (season_ita_c_playoff.c). */
    if (season_ita_c_build(self)) {
        if (!rt_unwinding) rt_ret_stdcall(0, 0);
        return;
    }
    int n = (int16_t)rd16(g_mem, self + 0x3e);
    if (!season_sizes_on() || (group_c && !season_ita_serie_c(self)) || n < 6 || n > MAX_CLUBS) {
        original();
        return;
    }
    ItaPlayout p;
    int gone[2], safe[2], year = season_rule_year((int16_t)rd16(g_mem, self + 0x40));
    int out = season_ita_playout_final(self, &p, gone, safe);
    if (rt_unwinding) return;
    stage_slots(self);
    if (rt_unwinding) return;
    season_sizes_ita_playout_set(self, &p);
    original();
    season_sizes_ita_playout_set(self, NULL);
    uint32_t block = season_sizes_ita_playout_block();
    if (rt_unwinding) return;
    if (p.ties == 0) {
        season_sizes_game_free(block);
        if (rt_unwinding) return;
        wr32(g_mem, self + 0x30u, 0);
        wr32(g_mem, self + 0x2cu, 1);
    }
    for (int k = 0; k < out && !rt_unwinding; k++) {
        set_status(self, gone[k], 3);
        if (!rt_unwinding) set_status(self, safe[k], 0xfe);
    }
    if (rt_unwinding) return;
    fprintf(stderr, "recomp: league sizes: %.50s %d: play-out of %d ties", win_str(rd32(g_mem, self + 4) + 4), year,
            p.ties);
    for (int k = 0; k < 2 * p.ties; k++) fprintf(stderr, "%s%d", k % 2 ? " v " : k ? ", " : " (", p.slot[k] + 1);
    fprintf(stderr, "%s", p.ties ? ")" : "");
    for (int k = 0; k < out; k++) fprintf(stderr, "; %d down and %d safe by the points gap", gone[k] + 1, safe[k] + 1);
    fprintf(stderr, "\n");
}

void o_0064ba70(void);
void o_0064fc30(void);
void o_00653e90(void);
RT_WRAP(0064ba70, c1a_playout) { playout_build(o_0064ba70, 0); }
RT_WRAP(0064fc30, c1b_playout) { playout_build(o_0064fc30, 0); }
RT_WRAP(00653e90, c2a_playout) { playout_build(o_00653e90, 1); }

/* The clubs that go up to Serie B. */
/* The clubs that choose_promoted sends up, for the check after the moves (chain). */
static uint32_t chosen_up[16];
static int chosen_n;

static void choose_promoted(uint32_t b, const uint32_t *g, int no_c)
{
    chosen_n = 0;
    int nb = (int16_t)rd16(g_mem, b + 0x3e), want = 0;
    for (int k = 0; k < nb && nb <= 60; k++) {
        int st = 0;
        row_club(b, k, &st);
        want += st == STATUS_DOWN;
    }
    typedef struct { int g, k, st, rank, points; uint32_t club; } Cand;   /* st: the row's status, for the log */
    Cand c[GROUPS * MAX_CLUBS];
    int n = 0, read[GROUPS] = {0, 0, 0};
    for (int i = 0; i < GROUPS && !rt_unwinding; i++) {
        int rows = g[i] && !(no_c && i == 2) ? (int16_t)rd16(g_mem, g[i] + 0x3e) : 0;
        for (int k = 0; k < rows && k < MAX_CLUBS && n < GROUPS * MAX_CLUBS; k++) {
            int st = 0;
            uint32_t club = row_club(g[i], k, &st);
            if (!readable(club) || st == STATUS_DOWN) continue;
            if (season_ita_second_up_barred(club)) continue;       /* open item 117 */
            c[n++] = (Cand){i, k, st, st == 5 ? 0 : st == 0 ? 1 : 2, row_points(g[i], k), club};
            read[i] |= st == 0 || st == 5;
        }
    }
    if (rt_unwinding) return;
    /* 0.7.4 slice 10. */
    int down_b = want;
    if (g[0] && season_ita_c_all_up(g[0])) {
        int need = 0;
        for (int i = 0; i < n; i++) need += c[i].rank < 2;
        if (need > want) {
            fprintf(stderr, "recomp: serie c: %d winners and play-off winners go up, %d down from Serie B\n", need, want);
            want = need;
        }
    }
    /* By rank (winner, play-off winner, other), then points, then place, then group order. */
    for (int i = 1; i < n; i++)
        for (int j = i; j > 0; j--) {
            Cand x = c[j - 1], y = c[j];
            int later = x.rank != y.rank ? x.rank > y.rank : x.points != y.points ? x.points < y.points
                      : x.k != y.k ? x.k > y.k : x.g > y.g;
            if (!later) break;
            c[j - 1] = y, c[j] = x;
        }
    int up[GROUPS] = {0, 0, 0};
    for (int i = 0; i < n && !rt_unwinding; i++) {
        if (i < want) {
            if (c[i].rank == 2) set_status(g[c[i].g], c[i].k, 5);
            up[c[i].g]++;
            if (chosen_n < 16) chosen_up[chosen_n++] = c[i].club;
            fprintf(stderr, "recomp: serie c: up to Serie B: %.51s (group %c, status %d)\n", win_str(c[i].club + 0x04),
                    "ABC"[c[i].g], c[i].st);
        } else if (c[i].rank < 2) set_status(g[c[i].g], c[i].k, 0xff);
    }
    /* A group with no row of status 5 or 0 to choose. */
    fprintf(stderr, "recomp: serie c: %d up to Serie B (groups A %d, B %d, C %d), %d down from Serie B%s%s%s\n",
            up[0] + up[1] + up[2], up[0], up[1], up[2], down_b, read[0] ? "" : ", group A not read",
            read[1] ? "" : ", group B not read", read[2] ? "" : ", group C not read");
}

/* The chain of the Serie C era, in place of ItaSerA::process_promotion_relegation_chain 0x642410. */
static void chain(uint32_t serie_a)
{
    just_down_n = 0;
    uint32_t a = object_of(KEY_A), b = object_of(KEY_B), g[GROUPS];
    for (int i = 0; i < GROUPS; i++) g[i] = object_of(GROUP_KEY[i]);
    uint32_t list[4] = {a, b, g[0], g[1]};
    /* The final places of each table first (vtable +0xa4, League::record_final_positions 0x68aa30, as
     * 0x642423..0x642465). */
    for (int i = 0; i < 4 && !rt_unwinding; i++)
        if (list[i]) call_this(rd32(g_mem, rd32(g_mem, list[i]) + 0xa4), list[i], 0, NULL);
    if (g[2] && !rt_unwinding) call_this(rd32(g_mem, rd32(g_mem, g[2]) + 0xa4), g[2], 0, NULL);
    if (rt_unwinding || !a || !b) return;
    mark_last_season();
    if (rt_unwinding) return;
    /* Serie A and B in pairs with the counts of their places (0x64248e, 0x642476); B and each group in pairs (as
     * 0x6424b6, 0x6424de), after the choice of the clubs that go up. */
    season_ita_second_before_ab(a, b, g, GROUPS);              /* open item 117: second teams */
    uint32_t ab[6] = {a, b, 1, 1, rt_promote_expected(b, 1, 4), rt_promote_expected(a, 0, 4)};
    call_this(F_PROMOTE_RELEGATE, serie_a, 6, ab);
    /* The change into the era with the extra division flag. */
    int played = (int16_t)rd16(g_mem, serie_a + 0x40);
    int no_c = g[2] && extra_division_flag() && !(rules_season(played) ? era_of_year(played) : era_by_state());
    if (!rt_unwinding && no_c) {
        int n = (int16_t)rd16(g_mem, g[2] + 0x3e);
        for (int k = 0; k < n && n <= 60 && !rt_unwinding; k++) {
            int st = 0;
            if (readable(row_club(g[2], k, &st)) && (st == 0 || st == 5)) set_status(g[2], k, 0xff);
        }
    }
    if (!rt_unwinding) season_ita_second_before_promoted(g, GROUPS);
    if (!rt_unwinding) choose_promoted(b, g, no_c);
    for (int i = 0; i < GROUPS && !rt_unwinding; i++) {
        if (!g[i]) continue;
        uint32_t bg[6] = {b, g[i], 1, 1, 0xffffffffu, 0xffffffffu};
        call_this(F_PROMOTE_RELEGATE, serie_a, 6, bg);
    }
    if (rt_unwinding) return;
    /* A club that choose_promoted sent up and that is not in Serie B now (club +0x57) goes there on its own
     * (League::move_club_to_division 0x6830b0, as the second-team code does). */
    uint32_t serie_b = record_of(KEY_B);
    for (int i = 0; i < chosen_n && !rt_unwinding; i++) {
        if (rd32(g_mem, chosen_up[i] + 0x57u) == serie_b) continue;
        uint32_t m[3] = {chosen_up[i], serie_b, 0};     /* 0, as a promotion of 0x689c80 (0x689d68, 0x689f0a) */
        call_this(F_PROMOTE_TO, serie_a, 3, m);
        if (!rt_unwinding)
            fprintf(stderr, "recomp: serie c: %.51s goes up to Serie B on its own (no partner in the pairs)\n",
                    win_str(chosen_up[i] + 0x04));
    }
    /* The relegated rows of each group. */
    uint32_t serie_d = record_of(KEY_SERIE_D);
    int down = 0;
    for (int i = 0; i < GROUPS && !rt_unwinding; i++) {
        if (!g[i]) continue;
        int n = (int16_t)rd16(g_mem, g[i] + 0x3e);
        for (int k = 0; k < n && n <= 60 && !rt_unwinding; k++) {
            int st = 0;
            uint32_t club = row_club(g[i], k, &st);
            if (!readable(club) || st != STATUS_DOWN) continue;
            send_down(serie_a, club, serie_d);
            down++;
        }
    }
    if (rt_unwinding) return;
    fprintf(stderr, "recomp: serie c: %d clubs to the Serie D\n", down);
    season_ita_second_settle(serie_a, next_season(serie_a), send_down);
    if (rt_unwinding) return;
    if (!era_of_year((int16_t)rd16(g_mem, serie_a + 0x40))) change_into_era(serie_a);
    /* The clubs that come up are taken in the regroup: it fills each group to its count. */
}

/* The regroup of the Serie C era, in place of regroup_serie_c2_clubs 0x642790. */
/* The counts of the regroup: from[] the records whose clubs it takes, want[] the clubs of each (0 for a record that
 * keeps none); the clubs sorted by latitude fill the last record with a count first (the south). */
typedef struct { int from_d, from_none, cut, news; } RegroupLog;

static int regroup_into(uint32_t serie_a, const uint32_t *rec, const int *want, int groups, RegroupLog *log)
{
    int total = 0;
    for (int g = 0; g < groups; g++) {
        if (!rec[g]) return 0;
        total += want[g];
    }
    uint32_t serie_d = record_of(KEY_SERIE_D);
    static uint32_t clubs[4096], extra[4096];
    int n = 0;
    uint32_t table = rd32(g_mem, CLUBS);
    int count = (int)rd32(g_mem, CLUB_COUNT);
    for (int i = 0; readable(table) && i < count && n < 4096; i++) {
        uint32_t c = table + CLUB_SIZE * (uint32_t)i, d = rd32(g_mem, c + 0x57);
        for (int g = 0; g < groups; g++)
            if (d == rec[g]) {
                clubs[n++] = c;
                break;
            }
    }
    int from_d = 0, from_none = 0, cut = 0;
    if (n < total) {
        int m = pool(serie_d, extra, 4096);
        shuffle(extra, m, m);
        if (rt_unwinding) return 0;
        for (int i = 0; i < m && n < total; i++) clubs[n++] = extra[i], from_d++;
    }
    if (n < total) {
        int m = pool(0, extra, 4096);
        qsort(extra, (size_t)m, sizeof *extra, by_reputation);
        for (int i = 0; i < m && n < total; i++) clubs[n++] = extra[i], from_none++;
    }
    if (n > total) {
        /* Too many clubs: the lowest reputations go to the Serie D. */
        uint32_t idx[4096];
        for (int i = 0; i < n; i++) idx[i] = clubs[i];
        qsort(idx, (size_t)n, sizeof *idx, by_reputation);
        /* A club with a human manager is not cut (it has no news of it): it takes the place of the lowest club with
         * no human above the cut. */
        for (int i = total, j = total - 1; i < n && j >= 0 && !rt_unwinding; i++) {
            uint32_t h[1] = {idx[i]};
            if (!call_this(F_IS_HUMAN, rd32(g_mem, HUMANS), 1, h) || rt_unwinding) continue;
            while (j >= 0 && !rt_unwinding) {
                uint32_t hj[1] = {idx[j]};
                if (!call_this(F_IS_HUMAN, rd32(g_mem, HUMANS), 1, hj)) break;
                j--;
            }
            if (j < 0 || rt_unwinding) break;
            uint32_t t = idx[i];
            idx[i] = idx[j], idx[j--] = t;
        }
        for (int i = total; i < n && !rt_unwinding; i++) {
            uint32_t r[3] = {idx[i], serie_d, 1};
            call_this(F_RELEGATE_TO, serie_a, 3, r);
            cut++;
        }
        n = 0;
        for (int i = 0; i < total; i++) clubs[n++] = idx[i];
    }
    if (rt_unwinding) return 0;
    /* Sort by latitude with the game's qsort on a game array. */
    uint32_t sz[1] = {4u * (uint32_t)n};
    uint32_t arr = call_cdecl(F_MALLOC, 1, sz);
    if (rt_unwinding || !readable(arr)) return 0;
    for (int i = 0; i < n; i++) wr32(g_mem, arr + 4u * (uint32_t)i, clubs[i]);
    uint32_t q[4] = {arr, (uint32_t)n, 4, F_LATITUDE};
    call_cdecl(F_QSORT, 4, q);
    if (rt_unwinding) return 0;
    int news = 0;
    for (int i = 0; i < n && !rt_unwinding; i++) {
        uint32_t club = rd32(g_mem, arr + 4u * (uint32_t)i);
        int g = groups - 1, upto = want[g];
        while (g > 0 && i >= upto) upto += want[--g];
        int was = 0;
        uint32_t old = rd32(g_mem, club + 0x57);
        for (int k = 0; k < groups; k++) was |= old == rec[k];
        if (old != rec[g] && was) {
            uint32_t h[1] = {club};
            uint32_t human = call_this(F_IS_HUMAN, rd32(g_mem, HUMANS), 1, h);
            if (rt_unwinding) return 0;
            if (human) {
                uint32_t saved_esp = cpu.esp;
                cpu.esp -= 0x200;
                uint32_t item = cpu.esp + 0x10;
                uint32_t c[2] = {0x13, 0};
                call_this(F_NEWS_NEW, item, 2, c);
                uint32_t a0[2] = {0, rd32(g_mem, club)}, a1[2] = {1, rd32(g_mem, rec[g])};
                if (!rt_unwinding) call_this(F_NEWS_ARG, item, 2, a0);
                if (!rt_unwinding) call_this(F_NEWS_ARG, item, 2, a1);
                uint32_t sn[2] = {item, club};
                if (!rt_unwinding) call_this(F_NEWS_SEND, rd32(g_mem, HUMANS), 2, sn);
                if (rt_unwinding) return 0;
                cpu.esp = saved_esp;
                news++;
            }
        }
        if (old != rec[g]) {
            if (was) wr32(g_mem, club + 0x57, rec[g]);         /* as 0x642852 */
            else {
                uint32_t p[3] = {club, rec[g], 1};
                call_this(F_PROMOTE_TO, serie_a, 3, p);
            }
        }
    }
    uint32_t f[1] = {arr};
    if (!rt_unwinding) call_cdecl(F_FREE, 1, f);
    *log = (RegroupLog){from_d, from_none, cut, news};
    return n;
}

static void regroup(uint32_t serie_a)
{
    int s = next_season(serie_a), want[GROUPS], total = 0;
    uint32_t rec[GROUPS];
    for (int g = 0; g < GROUPS; g++) {
        want[g] = group_clubs(s, g);
        total += want[g];
        rec[g] = record_of(GROUP_KEY[g]);
    }
    if (total < 2 * GROUPS) return;
    RegroupLog l = {0, 0, 0, 0};
    int n = regroup_into(serie_a, rec, want, GROUPS, &l);
    if (!rt_unwinding) season_ita_second_after_regroup();         /* open item 117 */
    if (rt_unwinding || !n) return;
    int y = (int16_t)rd16(g_mem, serie_a + 0x40) + 1;      /* the season that starts (the rules of s) */
    fprintf(stderr, "recomp: serie c %d/%02d: %d clubs in groups of %d, %d and %d (%d from the Serie D, %d with no "
                    "division, %d to the Serie D, %d news)\n", y, (y + 1) % 100, n, want[0], want[1], want[2], l.from_d,
            l.from_none, l.cut, l.news);
}

/* ---- The season change of the two-group Serie C2 ---- */

static int c2c_ended(void)
{
    uint32_t c = object_of(KEY_C2C);
    if (c) return (int16_t)rd16(g_mem, c + 0x40) == IDLE_YEAR;
    /* A23: no league is made for an ended C2/C, so a game that starts in a two-group season has C2/A and C2/B and no
     * C2/C object (the original's chain would call through it: 0x64252d). */
    return object_of(KEY_C2A) && object_of(KEY_C2B);
}

/* The season that ItaSerA starts is a two-group season, or C2/C has ended. */
static int c2_code(uint32_t serie_a)
{
    return two_c2_of_year((int16_t)rd16(g_mem, serie_a + 0x40) + 1) || c2c_ended();
}

static int rows_of_status(uint32_t league, int up)
{
    int n = league ? (int16_t)rd16(g_mem, league + 0x3e) : 0, got = 0;
    for (int k = 0; k < n && n <= 60 && !rt_unwinding; k++) {
        int st = 0;
        if (!readable(row_club(league, k, &st))) continue;
        got += up ? st == 0 || st == 5 : st == STATUS_DOWN;
    }
    return got;
}

/* The chain with two C2 groups, in place of 0x642410 once C2/C has ended. */
static void c2_chain(uint32_t serie_a)
{
    uint32_t a = object_of(KEY_A), b = object_of(KEY_B), c1a = object_of(KEY_C1A), c1b = object_of(KEY_C1B);
    uint32_t c2a = object_of(KEY_C2A), c2b = object_of(KEY_C2B);
    uint32_t list[6] = {a, b, c1a, c1b, c2a, c2b};
    for (int i = 0; i < 6 && !rt_unwinding; i++)
        if (list[i]) call_this(rd32(g_mem, rd32(g_mem, list[i]) + 0xa4), list[i], 0, NULL);
    if (rt_unwinding || !a || !b || !c1a || !c1b || !c2a || !c2b) return;
    const uint32_t pairs[3][6] = {{a, b, 1, 1, rt_promote_expected(b, 1, 4), rt_promote_expected(a, 0, 4)},
                                  {b, c1a, 1, 1, 0xffffffffu, 0xffffffffu},
                                  {b, c1b, 1, 1, 0xffffffffu, 0xffffffffu}};
    for (int i = 0; i < 3 && !rt_unwinding; i++) call_this(F_PROMOTE_RELEGATE, serie_a, 6, pairs[i]);
    if (rt_unwinding) return;
    int down_a = rows_of_status(c1a, 0), down_b = rows_of_status(c1b, 0);
    int up_a = rows_of_status(c2a, 1), up_b = rows_of_status(c2b, 1);
    /* The class's play-off takes places 2 to 5 whatever the direct places are. */
    int by_place = up_a + up_b;
    for (int turn = 0; up_a + up_b < down_a + down_b && turn < 2 * MAX_CLUBS && !rt_unwinding; turn++) {
        uint32_t c2 = turn % 2 ? c2b : c2a;
        int n = (int16_t)rd16(g_mem, c2 + 0x3e);
        for (int k = 0; k < n && n <= 60 && !rt_unwinding; k++) {
            int st = 0;
            if (!readable(row_club(c2, k, &st)) || st == 0 || st == 5 || st == STATUS_DOWN) continue;
            set_status(c2, k, 0);
            if (turn % 2) up_b++;
            else up_a++;
            break;
        }
    }
    const uint32_t lower[4][6] = {{c1a, c2a, 1, 1, 0xffffffffu, 0xffffffffu}, {c1b, c2a, 0, 1, 0xffffffffu, 0xffffffffu},
                                  {c1a, c2b, 1, 1, 0xffffffffu, 0xffffffffu}, {c1b, c2b, 0, 1, 0xffffffffu, 0xffffffffu}};
    for (int i = 0; i < 4 && !rt_unwinding; i++) call_this(F_PROMOTE_RELEGATE, serie_a, 6, lower[i]);
    if (rt_unwinding) return;
    by_place = up_a + up_b - by_place;
    fprintf(stderr, "recomp: serie c2: %d down from Serie C1 (A %d, B %d), %d up from Serie C2 (A %d, B %d; %d by "
                    "place)\n", down_a + down_b, down_a, down_b, up_a + up_b, up_a, up_b, by_place);
}

/* The Serie D exchange with two C2 groups, in place of exchange_serie_d_clubs 0x6421c0: the relegated rows (status 3)
 * of each C2 group that still plays go to the Serie D (as 0x642317..0x6423e6, each group to its own count). */
static void c2_exchange(uint32_t serie_a)
{
    just_down_n = 0;
    uint32_t serie_d = record_of(KEY_SERIE_D);
    int down = 0;
    for (int g = 0; g < GROUPS && !rt_unwinding; g++) {
        uint32_t obj = object_of(C2_KEY[g]);
        if (!obj || (int16_t)rd16(g_mem, obj + 0x40) == IDLE_YEAR) continue;
        int n = (int16_t)rd16(g_mem, obj + 0x3e);
        for (int k = 0; k < n && n <= 60 && !rt_unwinding; k++) {
            int st = 0;
            uint32_t club = row_club(obj, k, &st);
            if (!readable(club) || st != STATUS_DOWN) continue;
            send_down(serie_a, club, serie_d);
            down++;
        }
    }
    if (!rt_unwinding) fprintf(stderr, "recomp: serie c2: %d clubs to the Serie D\n", down);
}

/* The regroup with two C2 groups, in place of regroup_serie_c2_clubs 0x642790. */
static void c2_regroup(uint32_t serie_a)
{
    int s = next_season(serie_a), want[GROUPS] = {c2_clubs(s, 0), c2_clubs(s, 1), 0};
    uint32_t rec[GROUPS] = {record_of(KEY_C2A), record_of(KEY_C2B), record_of(KEY_C2C)};
    if (want[0] < 2 || want[1] < 2) return;
    RegroupLog l = {0, 0, 0, 0};
    int n = regroup_into(serie_a, rec, want, GROUPS, &l);
    if (rt_unwinding) return;
    uint32_t c = object_of(KEY_C2C);
    if (c && (int16_t)rd16(g_mem, c + 0x40) != IDLE_YEAR) idle(c);
    int y = (int16_t)rd16(g_mem, serie_a + 0x40) + 1;
    fprintf(stderr, "recomp: serie c2 %d/%02d: %d clubs in groups of %d and %d (%d from the Serie D, %d with no "
                    "division, %d to the Serie D, %d news)\n", y, (y + 1) % 100, n, want[0], want[1], l.from_d,
            l.from_none, l.cut, l.news);
}

/* The era's code for the season that ItaSerA starts. */
static int era_code(uint32_t serie_a)
{
    return next_era(serie_a) || (object_of(KEY_C2A) && !object_of(KEY_C2B));
}

void o_00642410(void);
void o_006421c0(void);
void o_00642790(void);
void o_00641fc0(void);
void o_00642630(void);

/* ItaSerA::process_promotion_relegation_chain, thiscall (1) ret 4. */
RT_WRAP(00642410, ita_chain)
{
    uint32_t serie_a = cpu.ecx;
    if (!era_code(serie_a) && !c2c_ended()) {
        o_00642410();
        return;
    }
    if (era_code(serie_a)) chain(serie_a);
    else c2_chain(serie_a);
    if (!rt_unwinding) rt_ret_stdcall(cpu.eax, 1);
}

/* exchange_serie_d_clubs, exchange_serie_c2_clubs_unplayed and regroup_serie_c1_clubs, thiscall () ret: in the Serie
 * C era the chain and the regroup do their work. */
RT_WRAP(006421c0, ita_exchange_d)
{
    uint32_t serie_a = cpu.ecx;
    if (era_code(serie_a)) rt_ret_cdecl(cpu.eax);
    else if (!c2_code(serie_a)) o_006421c0();
    else {
        c2_exchange(serie_a);
        if (!rt_unwinding) rt_ret_cdecl(cpu.eax);
    }
}
RT_WRAP(00641fc0, ita_exchange_c2)
{
    if (!era_code(cpu.ecx)) {
        o_00641fc0();
        return;
    }
    regroup(cpu.ecx);           /* no C2/A object: the regroup still makes the three groups it can */
    if (!rt_unwinding) rt_ret_cdecl(cpu.eax);
}
RT_WRAP(00642630, ita_regroup_c1)
{
    if (!era_code(cpu.ecx)) {
        int run = season_sizes_ita_regroup_begin(cpu.ecx);     /* 0.7.2 slice 9: the counts of the C1 groups */
        if (rt_unwinding) return;
        if (run) o_00642630();
        else rt_ret_cdecl(cpu.eax);
        season_sizes_ita_regroup_end();
    } else rt_ret_cdecl(cpu.eax);
}
RT_WRAP(00642790, ita_regroup_c2)
{
    if (!era_code(cpu.ecx) && !c2_code(cpu.ecx)) {
        o_00642790();
        return;
    }
    if (era_code(cpu.ecx)) regroup(cpu.ecx);
    else c2_regroup(cpu.ecx);
    if (!rt_unwinding) rt_ret_cdecl(cpu.eax);
}

/* 0x6418d5, the load of the C2/A object that picks the tier block (C2/A, B, C or C1/A, B, 0x6418dc): in the Serie C
 * era the tier call goes to C2/A here, and 0 sends the block to C1/A and C1/B (0x641915). */
uint32_t rt_ita_tier_c2(uint32_t c2a)
{
    uint32_t serie_a = object_of(KEY_A);
    if (!c2a || !serie_a) return c2a;
    if (!era_of_year((int16_t)rd16(g_mem, serie_a + 0x40))) return c2a;
    uint32_t a[4] = {1, 3, 0xfffffffdu, 1};
    call_this(F_TIER_LIMIT, c2a, 4, a);
    return 0;
}

/* 0x641936, the load of the object of the last tier call of both blocks (C2/C after 0x641913 with the flag, C1/B
 * else). */
uint32_t rt_ita_tier_last(uint32_t obj)
{
    uint32_t serie_a = object_of(KEY_A), c2b = object_of(KEY_C2B);
    if (!serie_a || !c2b || !two_c2_of_year((int16_t)rd16(g_mem, serie_a + 0x40))) return obj;
    return obj && c2_group(obj) != 2 ? obj : c2b;          /* no C2/C object after a load of such a season */
}

#define F_FREE_TABLE 0x00687970u        /* League::free_table, thiscall (0: its own table) ret 4 */
#define F_C2A_TABLE 0x00653a90u         /* ItaSerC2a::create_table, thiscall () */
#define F_CREATE_FIXTURES 0x006835c0u   /* League::create_fixtures, thiscall () */
#define F_SORT_TABLE 0x006827d0u        /* League::sort_table, thiscall (0) ret 4 */
#define F_EXPECTATIONS 0x0068aa80u      /* League::set_club_season_expectations, thiscall () */

/* The group C object that the module makes in a season change pass, which waits for its fixtures (below). */
static uint32_t c2a_pending, c2a_making;

/* 0x641986, the load of the C2/A object that starts the C2 groups (0x64198b): in the Serie C era C2/A starts here
 * (its vtable +8, as 0x64198f) and 0 skips C2/B and C2/C. ItaSerA's year is already the new season (0x641789). */
uint32_t rt_ita_start_c2(uint32_t c2a)
{
    uint32_t serie_a = object_of(KEY_A);
    if (!c2a || !serie_a) return c2a;
    int y = (int16_t)rd16(g_mem, serie_a + 0x40), cy = (int16_t)rd16(g_mem, c2a + 0x40);
    if (two_c2_of_year(y)) {
        /* Two C2 groups: C2/A and C2/B start (0x64198f, 0x6419a3), the ended C2/C does not (0x6419b7). */
        uint32_t c2b = object_of(KEY_C2B);
        if (cy < y) call_this(rd32(g_mem, rd32(g_mem, c2a) + 8), c2a, 0, NULL);
        if (c2b && !rt_unwinding && (int16_t)rd16(g_mem, c2b + 0x40) < y)
            call_this(rd32(g_mem, rd32(g_mem, c2b) + 8), c2b, 0, NULL);
        if (!rt_unwinding) unlink_ended();
        return 0;
    }
    if (!era_of_year(y)) return c2a;
    if (c2a == c2a_pending) {
        /* Made by the module in this pass. */
        c2a_pending = 0;
        uint32_t zero[1] = {0};
        wr32(g_mem, c2a + 0x4c, 0);
        call_this(F_FREE_TABLE, c2a, 1, zero);
        uint32_t days = rd32(g_mem, c2a + 0xba);
        if (!rt_unwinding && days) {
            uint32_t f[1] = {days};
            call_cdecl(F_FREE, 1, f);
            wr32(g_mem, c2a + 0xba, 0);
        }
        if (!rt_unwinding) call_this(rd32(g_mem, rd32(g_mem, c2a) + 0x8c), c2a, 0, NULL);
        if (!rt_unwinding) call_this(F_C2A_TABLE, c2a, 0, NULL);
        if (!rt_unwinding) call_this(F_CREATE_FIXTURES, c2a, 0, NULL);
        if (!rt_unwinding) call_this(F_SORT_TABLE, c2a, 1, zero);
        if (!rt_unwinding) call_this(rd32(g_mem, rd32(g_mem, c2a) + 0x5c), c2a, 0, NULL);
        if (!rt_unwinding) call_this(F_EXPECTATIONS, c2a, 0, NULL);
        if (rt_unwinding) return 0;
        fprintf(stderr, "recomp: serie c: group C %d: table and fixtures of %d clubs\n", y,
                (int16_t)rd16(g_mem, c2a + 0x3e));
    } else if (cy < y) {
        call_this(rd32(g_mem, rd32(g_mem, c2a) + 8), c2a, 0, NULL);
    }
    if (!rt_unwinding) unlink_ended();
    return 0;
}

/* ---- Group C without the extra division flag ---- create_italian_comps 0x835320 makes C2/A (constructor 0x652e90,
 * thiscall (year, record) ret 8, operator new 0xee as 0x835696..0x8356ce) only with bit 4 of nation +0x11c
 * (0x835407). */
#define F_NEW 0x00944cf1u
#define F_C2A_NEW 0x00652e90u
#define NATIONS 0xae23a8u
#define NATION_SIZE 0x122u
#define NATION_FLAGS 0x11cu
#define FLAG_EXTRA 4

static int extra_division_flag(void)
{
    int32_t italy = (int32_t)rd32(g_mem, KEY_ITALY);
    uint32_t table = rd32(g_mem, NATIONS);
    return italy >= 0 && readable(table) && (g_mem[table + NATION_SIZE * (uint32_t)italy + NATION_FLAGS] & FLAG_EXTRA);
}

/* In a season change pass. */
static uint32_t group_c_make(const SeasonCompDef *d, uint32_t rec, int year, int loading)
{
    (void)d;
    if (extra_division_flag() || object_of(KEY_C2A)) return 0;
    uint32_t serie_a = object_of(KEY_A);
    int pass = !loading && serie_a && (int16_t)rd16(g_mem, serie_a + 0x40) == year - 1;
    uint32_t sz[1] = {0xee};
    uint32_t obj = call_cdecl(F_NEW, 1, sz);
    if (rt_unwinding || !readable(obj)) return 0;
    uint32_t a[2] = {(uint32_t)year, rec};
    c2a_making = pass ? obj : 0;
    call_this(F_C2A_NEW, obj, 2, a);
    c2a_making = 0;
    if (rt_unwinding) return 0;
    if (pass) c2a_pending = obj;
    fprintf(stderr, "recomp: serie c: group C object made on the C2/A record for %d%s\n", year,
            loading ? " (load)" : "");
    return obj;
}

int season_ita_no_fixtures(uint32_t league)
{
    return c2a_making && league == c2a_making;
}

const SeasonCompDef season_ita_group_c = {"Serie C group C", "ita_ser_c2a", "Italian Serie C2/A", 21, group_c_make,
                                          NULL, NULL, 0};

/* ---- News ---- The names of the groups ("Lega Pro girone A" to 2016/17, "Serie C girone A" from 2017/18) come from
 * the names table (slice 15). */
static void kind_season(int s)
{
    if (!era_of_year(s) || era_of_year(s - 1)) return;
    const SeasonRule *a = group_row(s, 0), *b = group_row(s, 1), *c = group_row(s, 2);
    season_change_news("Serie C1 and Serie C2 end: the Serie C is now one division of three groups of %d, %d and %d "
                       "clubs.", a->clubs, b->clubs, c->clubs);
}

/* A load: the constructors and set_up_rules give C2/A, C2/B and C2/C their links again (0x653bf5..0x653c0c). */
static void kind_loaded(int y)
{
    (void)y;
    unlink_ended();
}

const SeasonRuleKind season_kind_ita_serie_c = {"ita_serie_c", NULL, kind_loaded, kind_season, NULL, NULL, NULL};

/* ---- No league for an ended C2 division. */
uint32_t rt_ita_c2_none(uint32_t group)
{
    uint32_t key = group == 1 ? KEY_C2B : group == 2 ? KEY_C2C : 0;
    int none = key && season_game_changes() && clubs_of(key) == 0;
    if (none) fprintf(stderr, "recomp: serie c: no league for %.50s (its division has no clubs)\n",
                      win_str(record_of(key) + 4));
    return (uint32_t)none;
}

/* create_italian_comps, cdecl (entry) ret: the entry's competitions +0x10 (count +0xc, 0xb with the flag at 0x835410)
 * lose the empty slots that rt_ita_c2_none left; the cups after them (0x835739 on) move up. */
void o_00835320(void);

RT_WRAP(00835320, ita_create_comps)
{
    uint32_t entry = rt_arg(0);
    o_00835320();
    if (rt_unwinding || !readable(entry)) return;
    uint32_t eax = cpu.eax, arr = rd32(g_mem, entry + 0x10);
    int n = (int32_t)rd32(g_mem, entry + 0xc), k = 0;
    for (int i = 0; readable(arr) && i < n && i < 64; i++) {
        uint32_t obj = rd32(g_mem, arr + 4u * (uint32_t)i);
        if (obj) wr32(g_mem, arr + 4u * (uint32_t)k++, obj);
    }
    if (readable(arr) && k < n) {
        for (int i = k; i < n; i++) wr32(g_mem, arr + 4u * (uint32_t)i, 0);
        wr32(g_mem, entry + 0xc, (uint32_t)k);
    }
    cpu.eax = eax;
}

/* The links below of the C2 groups: set_up_rules writes +0x20 = [0x9cf584] in C2/A (0x653bf5..0x653c0c) and the next
 * group's id in C2/B, at every start and at a load. */
static void c2_link(uint32_t obj)
{
    int32_t below = (int32_t)rd32(g_mem, obj + 0x20);
    for (int k = 1; k < GROUPS && !rt_unwinding; k++)
        if (below >= 0 && below == (int32_t)rd32(g_mem, C2_KEY[k]) && season_game_changes() && clubs_of(C2_KEY[k]) == 0)
            wr32(g_mem, obj + 0x20, 0xffffffffu);
}

void o_00653b90(void);
void o_00658050(void);
void o_0065c1e0(void);

RT_WRAP(00653b90, c2a_set_up_rules)
{
    uint32_t o = cpu.ecx;
    o_00653b90();
    if (rt_unwinding) return;
    uint32_t a = cpu.eax;
    c2_link(o);
    if (!rt_unwinding && season_ita_serie_c(o)) season_sizes_ita_playout_places(o);   /* group C, open item 253 */
    if (!rt_unwinding) season_ita_c_rules(o);      /* 0.7.4 slice 10: the Serie C play-off */
    cpu.eax = a;
}
RT_WRAP(00658050, c2b_set_up_rules) { uint32_t o = cpu.ecx; o_00658050(); if (!rt_unwinding) { uint32_t a = cpu.eax; c2_link(o); cpu.eax = a; } }
RT_WRAP(0065c1e0, c2c_set_up_rules) { uint32_t o = cpu.ecx; o_0065c1e0(); if (!rt_unwinding) { uint32_t a = cpu.eax; c2_link(o); cpu.eax = a; } }

/* The count store of C2/B's create_table (0x657f62) in a two-group C2 season: the clubs of its division (C2/C's store
 * 0x65c0f2 keeps the original's. */
uint32_t rt_ita_c2_end_clubs(uint32_t obj, uint32_t original)
{
    if (c2_group(obj) == 1 && two_c2(obj)) return own_clubs(obj, KEY_C2B, original);
    return original;
}

/* The fixed fixture lists of C2/B and C2/C. */
void o_00658750(void);
void o_0065c8e0(void);

static int no_fixed_list(void)
{
    uint32_t obj = cpu.ecx;
    int y = (int16_t)rd16(g_mem, obj + 0x40);
    if (!era_of_year(y) && !two_c2_of_year(y)) return 0;
    wr32(g_mem, obj + 0xea, 0);
    rt_ret_cdecl(cpu.eax);
    return 1;
}

RT_WRAP(00658750, c2b_fixed_list) { if (!no_fixed_list()) o_00658750(); }
RT_WRAP(0065c8e0, c2c_fixed_list) { if (!no_fixed_list()) o_0065c8e0(); }

/* ---- The Coppa Italia Serie C in the era. */
#define CCUP_GROUPS 16
#define CCUP_KO 32
#define F_SHUFFLE_LIST 0x004afb40u      /* comp_util_shuffle_pointer_array, cdecl (list, count), as 0x63e1ae */
#define F_LONGITUDE 0x0053fe50u         /* database_compare_clubs_by_longitude, as 0x63e1b9 */

static const uint32_t CCUP_KEY[4] = {KEY_C1A, KEY_C1B, KEY_C2A, KEY_C2B};

/* The divisions that play (the cup's clubs): the three groups in the era, C1 and the two C2 groups in a two-group
 * season; 0 for the original's cup. */
static int ccup_divisions(uint32_t cup)
{
    if (!readable(cup)) return 0;
    int y = (int16_t)rd16(g_mem, cup + 0x40);
    return era_of_year(y) ? 3 : two_c2_of_year(y) ? 4 : 0;
}

/* The clubs of the cup (N), or 0 (the original's cup). */
static int ccup_clubs(uint32_t cup)
{
    int d = ccup_divisions(cup), n = 0;
    for (int k = 0; k < d; k++) n += clubs_of(CCUP_KEY[k]);
    return n >= CCUP_GROUPS * 3 && n <= CCUP_GROUPS * 6 ? n : 0;      /* groups of 3 to 5 */
}

/* The group size g of N clubs: 16 x g <= N <= 16 x g + 16. */
static int ccup_group(int n) { return (n - 1) / CCUP_GROUPS; }

/* The seed order: the clubs relegated from Serie B, then the best last places, then reputation. */
static uint32_t seed_b;
static int by_seed(const void *a, const void *b)
{
    uint32_t x = *(const uint32_t *)a, y = *(const uint32_t *)b;
    uint32_t lx = rd32(g_mem, x + 0x5b), ly = rd32(g_mem, y + 0x5b);
    int kx = lx && lx == seed_b ? 0 : lx ? g_mem[x + 0x5f] : 99, ky = ly && ly == seed_b ? 0 : ly ? g_mem[y + 0x5f] : 99;
    if (kx != ky) return kx - ky;
    return by_reputation(a, b);
}

void o_0063dfe0(void);

/* select_entrants, thiscall () returning 1 (0x63e25d). */
RT_WRAP(0063dfe0, ita_ccup_entrants)
{
    uint32_t cup = cpu.ecx;
    int n = ccup_clubs(cup);
    if (!n) {
        o_0063dfe0();
        return;
    }
    static uint32_t clubs[96];
    uint32_t rec[4];
    int d = ccup_divisions(cup);
    for (int k = 0; k < 4; k++) rec[k] = k < d ? record_of(CCUP_KEY[k]) : 0;
    uint32_t table = rd32(g_mem, CLUBS);
    int count = (int)rd32(g_mem, CLUB_COUNT), m = 0;
    for (int i = 0; readable(table) && i < count && m < n; i++) {
        uint32_t c = table + CLUB_SIZE * (uint32_t)i, dv = rd32(g_mem, c + 0x57);
        for (int k = 0; k < 4 && dv; k++)
            if (dv == rec[k]) {
                clubs[m++] = c;
                break;
            }
    }
    seed_b = record_of(KEY_B);
    qsort(clubs, (size_t)m, sizeof *clubs, by_seed);
    int g = ccup_group(m), seeds = m - CCUP_GROUPS * g, grouped = m - seeds;
    uint32_t sz[1] = {4u * (uint32_t)m};
    uint32_t list = call_cdecl(F_MALLOC, 1, sz);
    if (rt_unwinding || !readable(list)) return;
    for (int i = 0; i < grouped; i++) wr32(g_mem, list + 4u * (uint32_t)i, clubs[seeds + i]);
    for (int i = 0; i < seeds; i++) wr32(g_mem, list + 4u * (uint32_t)(grouped + i), clubs[i]);
    wr32(g_mem, cup + 0xee, list);
    wr32(g_mem, cup + 0xf2, (uint32_t)m);
    uint32_t a[2] = {list, (uint32_t)grouped};
    call_cdecl(F_SHUFFLE_LIST, 2, a);
    uint32_t q[4] = {list, (uint32_t)grouped, 4, F_LONGITUDE};
    if (!rt_unwinding) call_cdecl(F_QSORT, 4, q);
    for (int i = 0; i < grouped && !rt_unwinding; i += 2 * g) {
        uint32_t b[2] = {list + 4u * (uint32_t)i, 2u * (uint32_t)g};
        call_cdecl(F_SHUFFLE_LIST, 2, b);
    }
    if (rt_unwinding) return;
    fprintf(stderr, "recomp: serie c: Coppa Italia Serie C %d: %d clubs, %d groups of %d and %d seeds in the "
                    "knockout of %d\n", (int16_t)rd16(g_mem, cup + 0x40), m, CCUP_GROUPS, g, seeds, CCUP_KO);
    rt_ret_cdecl(1);
}

/* The group size (init_first_group 0x63d5ee, read by create_group_stage at 0x63dac5). */
uint32_t rt_ita_ccup_group(uint32_t cup, uint32_t original)
{
    int n = ccup_clubs(cup);
    if (!n) return original;
    int g = ccup_group(n), m = (int16_t)rd16(g_mem, cup + 0xa7), meet = (int)g_mem[cup + 0x3c];
    if (m != -1 && m != (g - 1) * meet) {
        wr16(g_mem, cup + 0xa7, 0xffffu);
        fprintf(stderr, "recomp: serie c: Coppa Italia Serie C %d: group 1 counts its matches again (%d of the last "
                        "edition, groups of %d now)\n", (int16_t)rd16(g_mem, cup + 0x40), m, g);
    }
    return (uint32_t)g;
}

/* The match days of a group (create_schedule 0x63cfd8): the first of the original's five dates. */
uint32_t rt_ita_ccup_days(uint32_t cup, uint32_t original)
{
    int n = ccup_clubs(cup), g = n ? ccup_group(n) : 0;
    return n ? (uint32_t)(g & 1 ? g : g - 1) : original;
}

/* The knockout. */
uint32_t rt_ita_ccup_seconds(uint32_t cup, uint32_t original)
{
    int n = ccup_clubs(cup);
    return n ? (uint32_t)(CCUP_GROUPS - (n - CCUP_GROUPS * ccup_group(n))) * ROW_SIZE : original;
}

uint32_t rt_ita_ccup_first_seed(uint32_t cup, uint32_t original)
{
    int n = ccup_clubs(cup);
    if (!n) return original;
    uint32_t list = rd32(g_mem, cup + 0xee), stages = rd32(g_mem, cup + 0xc);
    int left = 0, sizes = (int16_t)rd16(g_mem, cup + 0x3e);
    for (int i = 0; readable(list) && i < (int)rd32(g_mem, cup + 0xf2); i++) left += rd32(g_mem, list + 4u * (uint32_t)i) != 0;
    for (int i = 0; readable(stages) && i < CCUP_GROUPS - 1; i++) {
        uint32_t st = rd32(g_mem, stages + 4u * (uint32_t)i);
        sizes += readable(st) ? (int16_t)rd16(g_mem, st + 0x3e) : 0;
    }
    fprintf(stderr, "recomp: serie c: Coppa Italia Serie C knockout: %d clubs in the groups, %d seeds left, %d best "
                    "runners-up\n", sizes, left, CCUP_GROUPS - (n - CCUP_GROUPS * ccup_group(n)));
    return (uint32_t)(CCUP_KO - (n - CCUP_GROUPS * ccup_group(n)));
}

/* The slot the seed loop writes first (0x63de86, lea edx, [ecx + 0x58]). */
uint32_t rt_ita_ccup_seed_slot(uint32_t cup, uint32_t list, uint32_t first)
{
    if (!ccup_clubs(cup)) return list + 0x58u;
    fprintf(stderr, "recomp: serie c: Coppa Italia Serie C knockout: seeds from place %u of %d\n", first, CCUP_KO);
    return list + 4u * first;
}

/* ItaCup. */
uint32_t rt_ita_cup_c1b(uint32_t id, uint32_t c1b)
{
    uint32_t serie_a = object_of(KEY_A);
    int y = serie_a ? (int16_t)rd16(g_mem, serie_a + 0x40) : 0;      /* the cup can start before Serie A: y + 1 */
    if (id == rd32(g_mem, KEY_C2A) && serie_a && (era_of_year(y) || era_of_year(y + 1))) return id;
    return c1b;
}

/* ItaCup::select_entrants 0x63fd28 (cmp si, 0x20 after the next position, 0x63fd22..0x63fd30): the list of lower
 * clubs is on the stack at esp + 0x1c (4 bytes a club, 0x63fd12), count clubs so far. */
uint32_t rt_ita_cup_fill(uint32_t esp, uint32_t count, uint32_t position)
{
    uint32_t serie_a = object_of(KEY_A);
    int y = serie_a ? (int16_t)rd16(g_mem, serie_a + 0x40) : 0;
    if (count >= 0x20 || position <= 40 || !serie_a || !(era_of_year(y) || era_of_year(y + 1))) return count;
    uint32_t list = esp + 0x1c;
    int nulls = 0;
    for (uint32_t j = 0; j < count; j++) nulls += !readable(rd32(g_mem, list + 4u * j));
    fprintf(stderr, "recomp: serie c: Coppa Italia: %u lower clubs at position %u (%d empty)\n", count, position, nulls);
    static uint32_t cand[4096];
    int n = 0;
    uint32_t table = rd32(g_mem, CLUBS), italy = rd32(g_mem, KEY_ITALY);
    uint32_t rec[GROUPS] = {record_of(KEY_C1A), record_of(KEY_C1B), record_of(KEY_C2A)};
    int clubs = (int)rd32(g_mem, CLUB_COUNT) - 2 * (int)rd32(g_mem, NATION_COUNT);
    for (int i = 0; readable(table) && i < clubs && n < 4096; i++) {
        uint32_t c = table + CLUB_SIZE * (uint32_t)i, nat = rd32(g_mem, c + 0x53), last = rd32(g_mem, c + 0x5b);
        if (!readable(nat) || rd32(g_mem, nat) != italy || !last) continue;
        if (last == rec[0] || last == rec[1] || last == rec[2]) cand[n++] = c;
    }
    qsort(cand, (size_t)n, sizeof *cand, by_reputation);
    for (int i = 0; i < n && count < 0x20; i++) {
        int have = 0;
        for (uint32_t j = 0; j < count && !have; j++) have = rd32(g_mem, list + 4u * j) == cand[i];
        if (!have) wr32(g_mem, list + 4u * count++, cand[i]);
    }
    fprintf(stderr, "recomp: serie c: Coppa Italia: the lower places filled to %u from the groups\n", count);
    return count;
}

void o_0063faf0(void);

/* ItaCup. */
RT_WRAP(0063faf0, ita_cup_entrants)
{
    uint32_t cup = cpu.ecx;
    int y = (int16_t)rd16(g_mem, cup + 0x40);
    if (era_of_year(y) || era_of_year(y + 1)) {
        uint32_t saved = cpu.ecx;
        const uint32_t keys[2] = {KEY_A, KEY_B};
        for (int i = 0; i < 2 && !rt_unwinding; i++) {
            uint32_t obj = object_of(keys[i]);
            int oy = obj ? (int16_t)rd16(g_mem, obj + 0x40) : 0;
            if (obj && oy > 0 && oy < y) call_this(rd32(g_mem, rd32(g_mem, obj) + 0xa4), obj, 0, NULL);
        }
        if (!rt_unwinding) mark_last_season();
        if (rt_unwinding) return;
        cpu.ecx = saved;
    }
    season_sizes_ita_cup_pick(y);    /* 0.7.2 gap row 32: the pots of a Serie B of any count */
    o_0063faf0();
    if (!rt_unwinding && cpu.eax) season_cup_sizes_ita_cup(cup);     /* 0.7.2 slice 5: Serie A and B take part */
}

/* ---- The manager of the year of an ended C2 group ---- ItalyAwards. */
void o_00768940(void);

/* An ended C2 group. */
static int ended_c2(int32_t id, uint32_t obj)
{
    if (readable(obj)) return c2_group(obj) >= 1 && (int16_t)rd16(g_mem, obj + 0x40) == IDLE_YEAR;
    return id >= 0 && (id == (int32_t)rd32(g_mem, KEY_C2B) || id == (int32_t)rd32(g_mem, KEY_C2C));
}

RT_WRAP(00768940, ita_manager_award)
{
    int32_t id = (int32_t)rt_arg(2);
    uint32_t table = rd32(g_mem, COMP_OBJECTS), obj = id >= 0 && readable(table) ? rd32(g_mem, table + 4u * (uint32_t)id) : 0;
    if (ended_c2(id, obj)) {
        rt_ret_stdcall(cpu.eax, 3);
        return;
    }
    o_00768940();
}

/* The player awards of the Italian divisions. */
void o_00768cf0(void);

RT_WRAP(00768cf0, ita_player_award)
{
    int32_t id = (int32_t)rt_arg(0);
    uint32_t table = rd32(g_mem, COMP_OBJECTS), obj = id >= 0 && readable(table) ? rd32(g_mem, table + 4u * (uint32_t)id) : 0;
    if (ended_c2(id, obj)) {
        rt_ret_stdcall(cpu.eax, 10);
        return;
    }
    o_00768cf0();
}

/* The team of the season of a division. */
void o_007698f0(void);

RT_WRAP(007698f0, ita_team_award)
{
    int32_t id = (int32_t)rt_arg(0);
    uint32_t table = rd32(g_mem, COMP_OBJECTS), obj = id >= 0 && readable(table) ? rd32(g_mem, table + 4u * (uint32_t)id) : 0;
    if (ended_c2(id, obj)) {
        rt_ret_stdcall(cpu.eax, 2);
        return;
    }
    o_007698f0();
}

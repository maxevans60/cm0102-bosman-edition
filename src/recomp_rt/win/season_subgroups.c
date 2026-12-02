/* The subgroups shape, game part (season_subgroups.h; 0.7.4 slice 11, item S14).
 *
 * How the original makes a league's fixtures. League::create_fixtures 0x6835c0 has two paths: a round robin
 * (0x683ac9), or a fixed list at +0xea when the year word +2 of its first entry equals the league's year +0x40
 * (0x68382e..0x68383d). Entry d * (clubs / 2) + i of the list is match i of match day d (0x6838ef..0x683906), +8 the
 * home club id and +0xc the away club id (0x683914..0x68391a), dated by match day d of the round table +0xba (0x41
 * bytes a day, +0xa9 days; 0x6839f8..0x683a10); the list is freed after (0x683aa1..0x683abe) and +0xea cleared. A
 * League_Stage's constructor 0x68b100 calls it too (0x68b3b9), so a group of a tier (SpaSecondB's groups, 0x857210)
 * makes its fixtures the same way. An entry with one club twice is no match: the wrap of FIXTURE_MANAGER::add_fixture
 * 0x5aa680 does not add it (fixture_season_end.c), as for the two zones of the Argentine second division (0.7.3 item
 * 291). The fixture takes its competition, stage and year from the league (0x683708..0x68379b), so a fixture of a
 * group's list goes to the group's table.
 *
 * Phase 1. The wrap of 0x6835c0 gives a group of a subgroups season the list of phase 1: each subgroup a round robin
 * on r1 of the round table's days, spread over the days before the last r2 (season_subgroups_days), byes on the
 * others. The subgroups: a club of the real season takes its real subgroup while there is room
 * (season_spa_groups_sub), the others by their places in the original's compare of the group deals 0x53fd40 (the city's
 * latitude, inference; the real subgroups were regional), then the club id: the same clubs always make the same
 * subgroups, also after a load.
 *
 * Phase 2. After League::update_for_date 0x6847c0 (season_split.c), on the first day that every club has played its
 * phase 1, the table is sorted (League::sort_table 0x6827d0, with the order below), each club's section comes from its
 * place in its subgroup, and create_fixtures runs once more with the list of phase 2 on the last r2 days of the round
 * table (a copy whose other days are no TV days: the type byte +0xb 3 makes the original move matches for TV,
 * 0x683e73..0x683ea6). Days that are past move on together, so that the first is tomorrow (as the split engine).
 *
 * The state. The section of each club is kept in its row's position array (row +9, +0xa7 bytes, init_table_row
 * 0x687570): the last byte holds 0x70 + the section once phase 2 is made. The sort writes only index played - 1
 * (0x682b0f) and a club plays fewer matches than +0xa7, so the byte stays, and the League save keeps the rows and their
 * arrays (League::save_to_temp_file 0x6891c0, League_Stage::save_to_file 0x68ca40). The save format does not change.
 *
 * The table order (+0xa3, 0 for the points): a comparator of two rows that keeps each subgroup (phase 1) or section
 * (phase 2) together, as the split engine's (League::sort_table calls it before the points, 0x683248..0x683255 and
 * 0x683438..0x683454). +0xa3 is not saved, so a load sets it again (season_load.c).
 *
 * The end of the table. League::check_complete 0x689ad0 wants each row's played count to reach +0xa7 (38 for 20 clubs
 * that meet twice; 0x689b47..0x689b58). A club plays 2 x (subgroup - 1) + 2 x (the clubs of the other subgroup in its
 * section): rt_league_played_target gives 0 (complete) once every club has played its own count.
 *
 * Only a season game with play-offs on (season_playoffs_on) and RECOMP_SUBGROUPS not off. */
#include "win.h"
#include "../rt_host.h"
#include "season_change.h"
#include "season_playoffs.h"
#include "season_po_shapes.h"
#include "season_sizes.h"
#include "season_spa_groups.h"
#include "season_spa_playoffs.h"
#include "season_subgroups.h"
#include "season_rules.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define COMP_OBJECTS 0x00adadfcu
#define COMP_SLOTS 0x00adadf8u
#define TODAY 0x00ae2c90u               /* s16 day of the year, s16 year */
#define SORTED_LEAGUE 0x00b679fcu       /* the league that the table sort sorts (0x68281e) */
#define F_CREATE_FIXTURES 0x006835c0u   /* League::create_fixtures, thiscall () */
#define F_SORT_TABLE 0x006827d0u        /* League::sort_table, thiscall (rows or 0) */
#define F_BY_LATITUDE 0x0053fd40u       /* the compare of the group deals, cdecl (&club a, &club b) (0x85067f) */
#define F_NEW 0x00944cf1u               /* operator new, cdecl (size) */
#define VT_LEAGUE_STAGE 0x0096d0f0u     /* League_Stage::League_Stage 0x68b196 */

#define OBJ_RECORD 4u
#define OBJ_STAGES 0xcu
#define OBJ_STAGE_NOW 0x30u
#define OBJ_CLUBS 0x3eu
#define OBJ_YEAR 0x40u
#define OBJ_ORDER 0xa3u
#define OBJ_MATCHES 0xa7u               /* s16: matches of a club, the size of a row's position array */
#define OBJ_DATES 0xa9u                 /* s16: the days of the round table */
#define OBJ_TABLE 0xb1u
#define OBJ_TEMPLATE 0xbau              /* the round table, 0x41 bytes a day */
#define OBJ_FIXED 0xeau                 /* the fixed list */
#define ROW_SIZE 0x3bu
#define ROW_POSITIONS 9u
#define ROW_PLAYED 0x11u
#define DATE_SIZE 0x41u
#define DATE_TYPE 0xbu                  /* 3: a TV day (0x683e7a) */
#define FIXED_SIZE 0x10u
#define FIX_HOME_ID 0xcu                /* a fixture's club ids (0x6839b2, 0x6839c7) */
#define FIX_AWAY_ID 0x10u
#define MARK1 0x60                      /* the last byte of a row's positions: phase 1 of this file */
#define MARK 0x70                       /* the last byte of a row's positions: MARK + the section (phase 2) */
#define NO2 0x78                        /* NO2 + the section: no phase 2 (no days for it), the table ends after phase 1 */
#define CACHE 8

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

int season_subgroups_on(void)
{
    static int off = -1;
    if (off < 0) off = getenv("RECOMP_SUBGROUPS") && !strcmp(getenv("RECOMP_SUBGROUPS"), "off");
    return !off && season_playoffs_on() && season_rules_count();
}

static int on(void) { return season_subgroups_on(); }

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

static uint32_t hint;                   /* season_subgroups_owner_hint */

void season_subgroups_owner_hint(uint32_t league) { hint = league; }

/* The league object of a group: the object of its record id in the competition table (a League_Stage of a tier holds
 * the tier's record, 0x857496), or 0. At a new game the constructors run before the table is filled: then a league
 * other than a League_Stage is its own owner, and a League_Stage of the record of the league that its builder named
 * (season_subgroups_owner_hint; League_Stage::League_Stage 0x68b100 keeps no parent). */
static uint32_t owner_of(uint32_t obj)
{
    uint32_t rec = readable(obj) ? rd32(g_mem, obj + OBJ_RECORD) : 0, table = rd32(g_mem, COMP_OBJECTS);
    int32_t slots = (int32_t)rd32(g_mem, COMP_SLOTS);
    if (!readable(rec)) return 0;
    int32_t id = (int32_t)rd32(g_mem, rec);
    uint32_t o = readable(table) && id >= 0 && id < slots ? rd32(g_mem, table + 4u * (uint32_t)id) : 0;
    if (readable(o) && rd32(g_mem, o + OBJ_RECORD) == rec) return o;
    if (readable(hint) && rd32(g_mem, hint + OBJ_RECORD) == rec) return hint;
    return rd32(g_mem, obj) != VT_LEAGUE_STAGE ? obj : 0;
}

/* The row of a group in the season it plays, or NULL. */
static const SeasonSubgroups *row_of(uint32_t obj)
{
    if (!on()) return NULL;
    uint32_t owner = owner_of(obj);
    if (!owner || (int16_t)rd16(g_mem, obj + OBJ_YEAR) != (int16_t)rd16(g_mem, owner + OBJ_YEAR)) return NULL;
    const char *file = season_change_file(owner);
    if (!file || !strcmp(file, "?")) return NULL;
    int n = (int16_t)rd16(g_mem, obj + OBJ_CLUBS);
    if (n < 4 || n > SUBGROUPS_CLUBS_MAX) return NULL;
    int season = season_playoffs_season_now(owner, file);
    /* Spain's subgroups play only with its five groups and play-off (one condition for the tests' switches). */
    if (!strcmp(file, "spa_second_b") && !season_spa_po_s14(season)) return NULL;
    return season_subgroups_find(file, season);
}

static uint32_t row_at(uint32_t obj, int i) { return rd32(g_mem, obj + OBJ_TABLE) + (uint32_t)i * ROW_SIZE; }

/* ---- The subgroups and sections of a group ---- */

typedef struct {
    uint32_t obj;
    int year, n, made1, made, no2;      /* made1: phase 1 is this file's (each row marked); made: the sections are
                                         * known; no2: with no phase 2 */
    int logged;                         /* the order line of the table was written (once after a fill) */
    uint32_t club[SUBGROUPS_CLUBS_MAX];
    int sub[SUBGROUPS_CLUBS_MAX], sec[SUBGROUPS_CLUBS_MAX];
} Group;

static Group cache[CACHE];
static int cache_next;

void season_subgroups_reset(void)
{
    memset(cache, 0, sizeof cache);
    cache_next = 0;
}

/* The last byte of a row's positions, or -1 when the array is not there. */
static int mark_at(uint32_t obj, uint32_t row)
{
    int len = (int16_t)rd16(g_mem, obj + OBJ_MATCHES);
    uint32_t at = rd32(g_mem, row + ROW_POSITIONS);
    return len >= 1 && readable(at) ? g_mem[at + (uint32_t)(len - 1)] : -1;
}

/* Fills g from the object: the clubs, their subgroups (the deal compare, then the id) and, when every row holds the
 * mark, their sections. Calls the game (the compare): not from inside a sort. */
static int fill(uint32_t obj, Group *g)
{
    memset(g, 0, sizeof *g);
    int n = (int16_t)rd16(g_mem, obj + OBJ_CLUBS);
    if (n < 4 || n > SUBGROUPS_CLUBS_MAX || !readable(rd32(g_mem, obj + OBJ_TABLE))) return 0;
    uint32_t pair = season_sizes_game_malloc(8);
    if (!pair) return 0;
    int order[SUBGROUPS_CLUBS_MAX];
    for (int i = 0; i < n && !rt_unwinding; i++) {
        g->club[i] = rd32(g_mem, row_at(obj, i));
        if (!readable(g->club[i])) {
            season_sizes_game_free(pair);
            return 0;
        }
        /* Insertion by the compare, then the club id (+0). */
        int j = i;
        for (; j > 0 && !rt_unwinding; j--) {
            uint32_t a = g->club[order[j - 1]], b = g->club[i];
            wr32(g_mem, pair, a);
            wr32(g_mem, pair + 4, b);
            uint32_t args[2] = {pair, pair + 4};
            int c = (int)call_cdecl(F_BY_LATITUDE, 2, args);
            if (!c) c = rd32(g_mem, a) < rd32(g_mem, b) ? -1 : 1;
            if (c <= 0) break;
            order[j] = order[j - 1];
        }
        order[j] = i;
    }
    season_sizes_game_free(pair);
    if (rt_unwinding) return 0;
    int size[2];
    season_subgroups_sizes(n, size);
    for (int k = 0; k < n; k++) {
        int s = season_spa_groups_sub(g->club[order[k]]);
        g->sub[order[k]] = s >= 0 && size[s] > 0 ? s : -1;
        if (g->sub[order[k]] >= 0) size[s]--;
    }
    for (int k = 0; k < n; k++) {
        if (g->sub[order[k]] >= 0) continue;
        g->sub[order[k]] = size[0] > 0 ? 0 : 1;
        size[g->sub[order[k]]]--;
    }
    int marked = 0, one = 0;
    for (int i = 0; i < n; i++) {
        int m = mark_at(obj, row_at(obj, i));
        g->sec[i] = m >= MARK && m < MARK + SUBGROUPS_SECTIONS_MAX ? m - MARK
                  : m >= NO2 && m < NO2 + SUBGROUPS_SECTIONS_MAX ? m - NO2 : -1;
        marked += g->sec[i] >= 0;
        g->no2 += m >= NO2 && m < NO2 + SUBGROUPS_SECTIONS_MAX;
        one += m == MARK1 || g->sec[i] >= 0;
    }
    g->made = marked == n;
    g->no2 = g->made && g->no2 == n;
    g->made1 = one == n;
    g->obj = obj;
    g->n = n;
    g->year = (int16_t)rd16(g_mem, obj + OBJ_YEAR);
    return 1;
}

static Group *cached(uint32_t obj)
{
    for (int k = 0; k < CACHE; k++)
        if (cache[k].obj == obj && cache[k].year == (int16_t)rd16(g_mem, obj + OBJ_YEAR) &&
            cache[k].n == (int16_t)rd16(g_mem, obj + OBJ_CLUBS))
            return &cache[k];
    return NULL;
}

/* The group's state, made again when the cache does not hold it (or holds another season, or a club it lacks). */
static Group *group_of(uint32_t obj, int fresh)
{
    Group *g = cached(obj);
    if (g && !fresh) return g;
    if (!g) {
        g = &cache[cache_next];
        cache_next = (cache_next + 1) % CACHE;
    }
    if (!fill(obj, g)) {
        g->obj = 0;
        return NULL;
    }
    return g;
}

static int index_of(const Group *g, uint32_t club)
{
    for (int i = 0; i < g->n; i++)
        if (g->club[i] == club) return i;
    return -1;
}

/* Each club's own matches: phase 1, and phase 2 once its section is known. */
static int target(const SeasonSubgroups *s, const Group *g, int i)
{
    int size[2], other = 0;
    season_subgroups_sizes(g->n, size);
    int m = s->meetings1 * (size[g->sub[i]] - 1);
    if (!g->made || g->no2) return m;
    for (int j = 0; j < g->n; j++) other += g->sec[j] == g->sec[i] && g->sub[j] != g->sub[i];
    return m + s->meetings2 * other;
}

/* The rounds of phase 2 for the group's subgroup sizes (by place, before any table exists). */
static int rounds2(const SeasonSubgroups *s, int n)
{
    int size[2], most = 0;
    season_subgroups_sizes(n, size);
    for (int k = 0; k < s->sections; k++) {
        int c[2] = {0, 0};
        for (int g = 0; g < 2; g++)
            for (int p = 0; p < size[g]; p++) c[g] += season_subgroups_section(s, p, size[g]) == k;
        int r = (c[0] > c[1] ? c[0] : c[1]) * s->meetings2;
        if (r > most) most = r;
    }
    return most;
}

/* ---- The table order ---- */

static void order_fn_body(void)
{
    uint32_t a = rt_arg(0), b = rt_arg(1);
    const Group *g = cached(rd32(g_mem, SORTED_LEAGUE));
    int r = 0;
    if (g && readable(a) && readable(b)) {
        int x = index_of(g, rd32(g_mem, a)), y = index_of(g, rd32(g_mem, b));
        if (x >= 0 && y >= 0) r = g->made ? g->sec[x] - g->sec[y] : g->sub[x] - g->sub[y];
    }
    rt_ret_cdecl((uint32_t)r);
}

static uint32_t order_addr;

static uint32_t order_fn(void)
{
    if (!order_addr) order_addr = rt_host_fn("subgroups_order", order_fn_body);
    return order_addr;
}

int season_subgroups_sort_order(uint32_t obj)
{
    return order_addr && readable(obj) && rd32(g_mem, obj + OBJ_ORDER) == order_addr;
}

/* Sets or clears the order of a league or League_Stage: set for a group of a subgroups season (its cache filled),
 * cleared for any other that holds it (the tier object's next season). */
static void set_order(uint32_t obj)
{
    if (!readable(obj)) return;
    if (row_of(obj)) {
        const Group *g = group_of(obj, 1);
        if (g && g->made1) wr32(g_mem, obj + OBJ_ORDER, order_fn());
    } else if (season_subgroups_sort_order(obj)) {
        wr32(g_mem, obj + OBJ_ORDER, 0);
    }
}

void season_subgroups_loaded(uint32_t league)
{
    if (!readable(league)) return;
    set_order(league);
    uint32_t arr = rd32(g_mem, league + OBJ_STAGES);
    int now = (int32_t)rd32(g_mem, league + OBJ_STAGE_NOW);
    for (int i = 0; readable(arr) && i <= now && i < 16 && !rt_unwinding; i++) {
        uint32_t st = rd32(g_mem, arr + 4u * (uint32_t)i);
        if (!readable(st) || g_mem[st + 0x43] != 2 || rd32(g_mem, st + OBJ_RECORD) != rd32(g_mem, league + OBJ_RECORD))
            continue;
        hint = league;                          /* the competition table may not hold the league yet at a load */
        set_order(st);
        hint = 0;
    }
}

/* ---- The fixtures ---- */

static int list_on;

int season_subgroups_drop_fixture(uint32_t fixture)
{
    return list_on && readable(fixture) && rd32(g_mem, fixture + FIX_HOME_ID) == rd32(g_mem, fixture + FIX_AWAY_ID);
}

void season_subgroups_fixtures_end(void) { list_on = 0; }

/* A fixed list of `dates` match days: the plan's round k on day day[k], byes elsewhere (one club twice). */
static uint32_t make_list(uint32_t obj, const Group *g, const SubgroupsPlan *p, const int *day, int dates)
{
    int per = g->n / 2;
    uint32_t sz[1] = {4u + FIXED_SIZE * (uint32_t)(dates * per)};
    uint32_t block = call_cdecl(F_NEW, 1, sz);
    if (rt_unwinding || !readable(block)) return 0;
    memset(g_mem + block, 0, sz[0]);
    wr32(g_mem, block, (uint32_t)(dates * per));
    uint32_t list = block + 4, bye = rd32(g_mem, g->club[0]);
    for (int d = 0; d < dates; d++)
        for (int k = 0; k < per; k++) {
            uint32_t e = list + FIXED_SIZE * (uint32_t)(d * per + k);
            wr16(g_mem, e + 2, rd16(g_mem, obj + OBJ_YEAR));
            wr32(g_mem, e + 8, bye);
            wr32(g_mem, e + 0xc, bye);
        }
    for (int r = 0; r < p->rounds; r++)
        for (int k = 0; k < p->count[r] && k < per; k++) {
            uint32_t e = list + FIXED_SIZE * (uint32_t)(day[r] * per + k);
            wr32(g_mem, e + 8, rd32(g_mem, g->club[p->home[r][k]]));
            wr32(g_mem, e + 0xc, rd32(g_mem, g->club[p->away[r][k]]));
        }
    return list;
}

uint32_t season_subgroups_fixtures(uint32_t league)
{
    const SeasonSubgroups *s = row_of(league);
    if (!s) {
        if (season_subgroups_sort_order(league)) wr32(g_mem, league + OBJ_ORDER, 0);   /* a later season */
        return 0;
    }
    Group *g = group_of(league, 1);
    if (!g || rt_unwinding) return 0;
    static SubgroupsPlan p;
    int r1 = season_subgroups_plan1(g->n, g->sub, s->meetings1, &p), r2 = rounds2(s, g->n), size[2];
    int dates = (int16_t)rd16(g_mem, league + OBJ_DATES), day1[SUBGROUPS_ROUNDS_MAX], day2[SUBGROUPS_ROUNDS_MAX];
    season_subgroups_sizes(g->n, size);
    /* The state byte is the last of each row's positions: no club may play as many matches (most: the larger
     * subgroup's phase 1 and r2). */
    int most = s->meetings1 * (size[0] - 1) + r2;
    if (!r1 || r2 > SUBGROUPS_ROUNDS_MAX || !readable(rd32(g_mem, league + OBJ_TEMPLATE)) ||
        !season_subgroups_days(dates, r1, r2, day1, day2) || (int16_t)rd16(g_mem, league + OBJ_MATCHES) <= most) {
        fprintf(stderr, "recomp: subgroups: %s %d: %d days for %d and %d rounds (or no room for the state): one table\n",
                season_change_file(owner_of(league)), (int16_t)rd16(g_mem, league + OBJ_YEAR), dates, r1, r2);
        return 0;
    }
    uint32_t list = make_list(league, g, &p, day1, dates);
    if (!list) return 0;
    /* The state: phase 1 is this file's (a group whose class made its fixtures, a save of an earlier build, plays as
     * it is). */
    for (int i = 0; i < g->n; i++) {
        uint32_t at = rd32(g_mem, row_at(league, i) + ROW_POSITIONS);
        if (readable(at)) g_mem[at + (uint32_t)((int16_t)rd16(g_mem, league + OBJ_MATCHES) - 1)] = MARK1;
    }
    g->made1 = 1;
    wr32(g_mem, league + OBJ_ORDER, order_fn());
    list_on = 1;
    {
        int size[2];
        season_subgroups_sizes(g->n, size);
        fprintf(stderr, "recomp: subgroups: %s %d (%.40s): phase 1, subgroups of %d and %d, %d match days of %d\n",
                season_change_file(owner_of(league)), (int16_t)rd16(g_mem, league + OBJ_YEAR),
                win_str(rd32(g_mem, league + OBJ_RECORD) + 4), size[0], size[1], r1, dates);
    }
    return list;
}

static void log_order(uint32_t obj, Group *g);

/* The fixtures of phase 2: create_fixtures once more with the list on the last rr days of a copy of the round table.
 * The call also runs League::draw_team_order 0x686a70 (0x683703), which reorders the table rows and seeds the random
 * numbers (0x686b34), as at the start of every season; the table is sorted again after it. 1 when the list was played. */
static int fixtures2(uint32_t obj, const Group *g, const int *sec, const SubgroupsPlan *p, int r1, int rr,
                     const char *file, int year)
{
    int dates = (int16_t)rd16(g_mem, obj + OBJ_DATES), day1[SUBGROUPS_ROUNDS_MAX], day2[SUBGROUPS_ROUNDS_MAX];
    uint32_t tmpl = rd32(g_mem, obj + OBJ_TEMPLATE);
    if (!readable(tmpl) || !season_subgroups_days(dates, r1, rr, day1, day2)) {
        fprintf(stderr, "recomp: subgroups: %s %d: no days for phase 2 (%d days, round table %s)\n", file, year, dates,
                readable(tmpl) ? "kept" : "lost");
        return 0;
    }
    /* A copy of the round table: no TV moves on the days of phase 1, and phase 2 from tomorrow at the earliest. */
    uint32_t copy = season_sizes_game_malloc((uint32_t)dates * DATE_SIZE);
    if (!copy) return 0;
    memcpy(g_mem + copy, g_mem + tmpl, (size_t)dates * DATE_SIZE);
    for (int d = 0; d < day2[0]; d++)
        if (g_mem[copy + (uint32_t)d * DATE_SIZE + DATE_TYPE] == 3) g_mem[copy + (uint32_t)d * DATE_SIZE + DATE_TYPE] = 0;
    /* +0 s16 the day of the year, +2 s16 the year after the edition's (create_fixtures adds +0x40, 0x683a00..0x683a04). */
    int today = (int16_t)rd16(g_mem, TODAY), this_year = (int16_t)rd16(g_mem, TODAY + 2u);
    uint32_t f = copy + (uint32_t)day2[0] * DATE_SIZE, l = copy + (uint32_t)(dates - 1) * DATE_SIZE;
    int first = (int16_t)rd16(g_mem, f), first_year = year + (int16_t)rd16(g_mem, f + 2);
    int last = (int16_t)rd16(g_mem, l), last_year = year + (int16_t)rd16(g_mem, l + 2);
    int shift = first_year == this_year && last_year == this_year && first <= today ? today + 1 - first : 0;
    if (first_year < this_year || (shift > 0 && last + shift >= 365)) {
        fprintf(stderr, "recomp: subgroups: %s %d: the days of phase 2 are past (day %d of %d, today %d of %d)\n", file,
                year, first, first_year, today, this_year);
        season_sizes_game_free(copy);
        return 0;
    }
    for (int d = day2[0]; shift > 0 && d < dates; d++) {
        uint32_t e = copy + (uint32_t)d * DATE_SIZE;
        wr16(g_mem, e, (uint16_t)((int16_t)rd16(g_mem, e) + shift));
    }
    if (shift > 0)
        fprintf(stderr, "recomp: subgroups: %s %d: phase 2 made on day %d, after its first day %d: its days move on %d\n",
                file, year, today, first, shift);
    Group tmp = *g;
    for (int i = 0; i < g->n; i++) tmp.sec[i] = sec[i];
    uint32_t list = make_list(obj, &tmp, p, day2, dates);
    if (!list) {
        season_sizes_game_free(copy);
        return 0;
    }
    wr32(g_mem, obj + OBJ_TEMPLATE, copy);
    wr32(g_mem, obj + OBJ_FIXED, list);
    list_on = 1;
    call_this(F_CREATE_FIXTURES, obj, 0, NULL);
    list_on = 0;
    wr32(g_mem, obj + OBJ_TEMPLATE, tmpl);      /* before any return: the copy is freed below */
    if (rt_unwinding) return 0;
    season_sizes_game_free(copy);
    /* draw_team_order left the rows in its own order: make_phase2 sorts the table once the state holds the sections. */
    if (rd32(g_mem, obj + OBJ_FIXED) == list) {
        fprintf(stderr, "recomp: subgroups: %s %d: the list of phase 2 was not played\n", file, year);
        return 0;
    }
    return 1;
}

/* Phase 2 of a group once every club has played its phase 1. */
static void make_phase2(uint32_t obj, const SeasonSubgroups *s, Group *g)
{
    const char *file = season_change_file(owner_of(obj));
    int year = (int16_t)rd16(g_mem, obj + OBJ_YEAR);
    /* The places: the table sorted with the order of phase 1 (each subgroup together, by points). */
    uint32_t club[SUBGROUPS_CLUBS_MAX];
    int n = season_po_order(obj, club, SUBGROUPS_CLUBS_MAX);
    if (rt_unwinding) return;
    int place[2] = {0, 0}, sec[SUBGROUPS_CLUBS_MAX], size[2];
    season_subgroups_sizes(g->n, size);
    for (int i = 0; i < g->n; i++) sec[i] = -1;
    for (int k = 0; k < n; k++) {
        int i = index_of(g, club[k]);
        if (i < 0) break;
        sec[i] = season_subgroups_section(s, place[g->sub[i]]++, size[g->sub[i]]);
    }
    for (int i = 0; i < g->n; i++)
        if (sec[i] < 0) {
            fprintf(stderr, "recomp: subgroups: %s %d: FAULT: club %d has no place after phase 1\n", file, year, i);
            return;
        }
    static SubgroupsPlan p, p1;
    int r1 = season_subgroups_plan1(g->n, g->sub, s->meetings1, &p1);
    int r2 = season_subgroups_plan2(g->n, g->sub, sec, s->meetings2, &p);
    int rr = rounds2(s, g->n);                  /* the days that phase 1 left (season_subgroups_fixtures) */
    int made = r2 > 0 && r2 <= rr && fixtures2(obj, g, sec, &p, r1, rr, file, year);
    if (rt_unwinding) return;
    /* The state: each row's last position byte. With no phase 2 (no days left, or the list not played) the sections
     * stand on phase 1 alone and the table ends there (NO2), so the season still closes; the log line says FAULT, as
     * a real season always has the days. */
    for (int i = 0; i < g->n; i++) {
        uint32_t row = row_at(obj, i), at = rd32(g_mem, row + ROW_POSITIONS);
        int k = index_of(g, rd32(g_mem, row)), len = (int16_t)rd16(g_mem, obj + OBJ_MATCHES);
        if (k >= 0 && readable(at) && len >= 1) g_mem[at + (uint32_t)(len - 1)] = (uint8_t)((made ? MARK : NO2) + sec[k]);
    }
    group_of(obj, 1);
    uint32_t z[1] = {0};
    call_this(F_SORT_TABLE, obj, 1, z);         /* the order of the sections, now that the state holds them */
    if (rt_unwinding) return;
    Group *now = cached(obj);
    if (now) log_order(obj, now);
    int cnt[SUBGROUPS_SECTIONS_MAX] = {0};
    for (int i = 0; i < g->n; i++) cnt[sec[i]]++;
    fprintf(stderr, "recomp: subgroups: %s %d (%.40s): phase 2 %s on day %d, sections", file, year,
            win_str(rd32(g_mem, obj + OBJ_RECORD) + 4), made ? "made" : "FAULT: not made, the table ends after phase 1",
            (int16_t)rd16(g_mem, TODAY));
    for (int k = 0; k < s->sections; k++) fprintf(stderr, "%s%d", k ? "+" : " ", cnt[k]);
    fprintf(stderr, ", %d match days\n", made ? r2 : 0);
}

/* One line of the sections of the rows in table order ("0001..."), once a fill: after phase 2 is made, and on the first
 * day after a load. tests/seasons/spa_playoffs_run.py reads that each section stays together across a save. */
static void log_order(uint32_t obj, Group *g)
{
    if (g->logged || !g->made) return;
    g->logged = 1;
    char line[SUBGROUPS_CLUBS_MAX + 1];
    int k = 0;
    for (int i = 0; i < g->n; i++) {
        int x = index_of(g, rd32(g_mem, row_at(obj, i)));
        line[k++] = x >= 0 ? (char)('0' + g->sec[x]) : '?';
    }
    line[k] = 0;
    fprintf(stderr, "recomp: subgroups: %s %d: table order by section %s\n", season_change_file(owner_of(obj)),
            (int16_t)rd16(g_mem, obj + OBJ_YEAR), line);
}

static void update_one(uint32_t league)
{
    const SeasonSubgroups *s = row_of(league);
    if (!s) return;
    Group *g = group_of(league, 0);
    if (!g || rt_unwinding || !g->made1) return;
    if (rd32(g_mem, league + OBJ_ORDER) != order_fn()) wr32(g_mem, league + OBJ_ORDER, order_fn());
    if (g->made) {
        log_order(league, g);
        return;
    }
    for (int i = 0; i < g->n; i++) {
        uint32_t row = row_at(league, i);
        int k = index_of(g, rd32(g_mem, row));
        if (k < 0) {
            g = group_of(league, 1);        /* a table that changed (a load): the clubs again */
            return;
        }
        if ((int8_t)g_mem[row + ROW_PLAYED] < target(s, g, k)) return;
    }
    make_phase2(league, s, g);
}

/* A league and its League_Stages (+0x43 2, the League save's type, 0x68992f..0x6899b5) of its own record: the groups of
 * a tier are its stages, and their day is the league's (League::update_for_date runs each stage's, 0x6848ee..0x6848f8). */
void season_subgroups_update(uint32_t league)
{
    if (!on() || !readable(league)) return;
    update_one(league);
    uint32_t arr = rd32(g_mem, league + OBJ_STAGES);
    int now = (int32_t)rd32(g_mem, league + OBJ_STAGE_NOW);
    for (int i = 0; readable(arr) && i <= now && i < 16 && !rt_unwinding; i++) {
        uint32_t st = rd32(g_mem, arr + 4u * (uint32_t)i);
        if (readable(st) && g_mem[st + 0x43] == 2 && owner_of(st) == league) update_one(st);
    }
}

uint32_t season_subgroups_played_target(uint32_t obj, uint32_t original)
{
    const SeasonSubgroups *s = row_of(obj);
    if (!s) return original;
    const Group *g = cached(obj);
    if (!g || !g->made) return original;
    for (int i = 0; i < g->n; i++) {
        uint32_t row = row_at(obj, i);
        int k = index_of(g, rd32(g_mem, row));
        if (k < 0 || (int8_t)g_mem[row + ROW_PLAYED] < target(s, g, k)) return original;
    }
    return 0;
}

int season_subgroups_live(uint32_t group)
{
    if (!row_of(group)) return 0;
    const Group *g = group_of(group, 0);
    return g && g->made1;
}

int season_subgroups_sections(uint32_t group, int *section, int max)
{
    if (!row_of(group)) return 0;
    const Group *g = group_of(group, 0);
    int n = (int16_t)rd16(g_mem, group + OBJ_CLUBS);
    if (!g || !g->made || n > max) return 0;
    for (int i = 0; i < n; i++) {
        int k = index_of(g, rd32(g_mem, row_at(group, i)));
        if (k < 0) return 0;
        section[i] = g->sec[k];
    }
    return 1;
}

int season_subgroups_section_of(uint32_t group, uint32_t club)
{
    if (!row_of(group)) return -1;
    const Group *g = group_of(group, 0);
    int k = g ? index_of(g, club) : -1;
    return k >= 0 && g->made ? g->sec[k] : -1;
}

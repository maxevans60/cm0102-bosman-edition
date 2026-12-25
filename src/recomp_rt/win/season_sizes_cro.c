/* The Croatian second tier at 18 clubs and the Greek divisions at a new game (0.7.2 league sizes, slice 11, D22; spec
 * the research notes). */
#include "win.h"
#include "../rt_host.h"
#include "season.h"
#include "season_sizes.h"
#include "season_cro_gre_places.h"
#include "season_cro_po.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define COMP_CLUBS 0x3eu           /* s16: the rows of the table */
#define ARRAY_SLOTS 16             /* the stack array of the original (esp+0x1c..esp+0x5c) */
#define TIEBREAK_MAX 32            /* more than the largest cap of the class (league_sizes.py GROWN cro_a2a 18) */
#define REGROUP_MAX 64             /* North at its cap 18 and South at its class count 16 is 34 */
#define LEAGUES 0x00adadfcu        /* the league objects by division index (0x5150f0) */
#define CRO_A1 0x009cf8a4u         /* the division index of the First Division */
#define KEY_LOWER 0x009cf764u      /* the division index of A Lower Division (season_clubs.c) */
#define COMPS 0x00ae23d0u          /* the division records, 0x6b bytes each (0x5151b2..0x5151d2) */
#define COMP_SIZE 0x6bu
#define SOUTH_ROWS 16              /* CroA2b's table (0x516de2) */
#define COMP_YEAR 0x40u
#define COMP_TABLE 0xb1u           /* the table: 0x3b bytes a row, the club at +0 */
#define ROW_SIZE 0x3bu
#define ROW_POS 0x39u              /* s8: the place in the table, from 1 */
#define CRO_A2A 0x009cf8a8u        /* the division index of the North */
#define CRO_A2B 0x009cf8acu        /* the division index of the South */
#define KEY_GRE_LOWER 0x009cf874u  /* the division index of the Greek Lower Division (0x5eb1e0) */
#define PLACES_UP 0xbeu            /* s8: the promotion places (0x515e33) */
#define PLACES_DOWN 0xc1u          /* s8: the relegation places (0x515e45) */

static uint32_t list;              /* the list in the game's memory, made at the first table of more than 16 */
static uint32_t regroup;           /* the list of the regroup, made at the first regroup of a season game */
static int regroup_found;          /* the clubs that the regroup found */
static int regroup_north;          /* the North's clubs of this regroup, 0 for the original's 16 */
static int regroup_south;          /* the South's clubs of this regroup */
static int regroup_by_results;     /* 1: one group, the order by results */

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

static int uses_list(uint32_t obj)
{
    if (!season_sizes_on() || !readable(obj)) return 0;
    int rows = (int16_t)rd16(g_mem, obj + COMP_CLUBS);
    if (rows <= ARRAY_SLOTS || rows > TIEBREAK_MAX) return 0;
    if (!list) list = rt_alloc_zero(TIEBREAK_MAX * 4u);
    return list != 0;
}

uint32_t rt_cro_tiebreak_slot(uint32_t obj, uint32_t array, uint32_t index)
{
    int i = (int16_t)(index & 0xffffu);
    if (uses_list(obj) && i >= 0 && i < TIEBREAK_MAX) return list + (uint32_t)i * 4u;
    return array + index * 4u;
}

uint32_t rt_cro_tiebreak_list(uint32_t obj, uint32_t array)
{
    return uses_list(obj) ? list : array;
}

/* 1 when the regroup of a season game uses the runtime list (made once). */
static int regroup_on(void)
{
    if (!season_sizes_on()) return 0;
    if (!regroup) regroup = rt_alloc_zero(REGROUP_MAX * 4u);
    return regroup != 0;
}

uint32_t rt_cro_regroup_max(uint32_t original)
{
    return regroup_on() ? REGROUP_MAX : original;
}

uint32_t rt_cro_regroup_slot(uint32_t array, uint32_t index)
{
    int i = (int16_t)(index & 0xffffu);
    if (regroup_on() && i >= 0 && i < REGROUP_MAX) return regroup + (uint32_t)i * 4u;
    return array + index * 4u;
}

/* The season of the rules: the edition of the First Division plus offset (0: the season that ends, 1: the one that
 * the regroup prepares), or the start season's with changing rules off. */
static int rules_year(int offset)
{
    if (!season_changing_rules()) return season_start_year();
    uint32_t leagues = rd32(g_mem, LEAGUES), a1 = readable(leagues) ? rd32(g_mem, leagues + rd32(g_mem, CRO_A1) * 4u) : 0;
    return readable(a1) ? (int16_t)rd16(g_mem, a1 + COMP_YEAR) + offset : season_start_year();
}

/* 1 when the second tier of a season is one group: the South row is not held (2006/07 on). */
static int one_group(int year)
{
    if (!season_changing_rules()) year = season_start_year();
    return season_sizes_clubs("cro_a2b", year) < 2 && season_sizes_clubs("cro_a2a", year) >= 2;
}

static uint32_t league_at(uint32_t key)
{
    uint32_t leagues = rd32(g_mem, LEAGUES);
    if (!readable(leagues)) return 0;
    uint32_t obj = rd32(g_mem, leagues + rd32(g_mem, key) * 4u);
    return readable(obj) ? obj : 0;
}

/* The rank of a club in the last table of a league (from 1), or 0 when the table does not hold it. */
static int place_in(uint32_t obj, uint32_t club)
{
    uint32_t t = obj ? rd32(g_mem, obj + COMP_TABLE) : 0;
    int n = obj ? (int16_t)rd16(g_mem, obj + COMP_CLUBS) : 0;
    if (!readable(t)) return 0;
    for (int r = 0; r < n && r < REGROUP_MAX; r++)
        if (rd32(g_mem, t + (uint32_t)r * ROW_SIZE) == club) return r + 1;
    return 0;
}

#define KEY_NEW 300                /* a club that 0x514ed0 brought up from the lower divisions */

/* The order of the found clubs by results. */
static int merit(uint32_t club, uint32_t a1, uint32_t north, uint32_t south, int one)
{
    int p;
    if ((p = place_in(a1, club)) > 0) return p;
    if ((p = place_in(north, club)) > 0) return 100 + p;
    if ((p = place_in(south, club)) > 0) return (one ? 200 : 100) + p;
    return KEY_NEW;
}

static void sort_by_results(int found, int one, int north_count)
{
    uint32_t a1 = league_at(CRO_A1), north = league_at(CRO_A2A), south = league_at(CRO_A2B);
    int key[REGROUP_MAX];
    for (int i = 0; i < found; i++) {
        uint32_t club = rd32(g_mem, regroup + (uint32_t)i * 4u);
        int k = merit(club, a1, north, south, one), j = i;
        while (j > 0 && key[j - 1] > k) {          /* stable: the club table's order within a key */
            key[j] = key[j - 1];
            wr32(g_mem, regroup + (uint32_t)j * 4u, rd32(g_mem, regroup + (uint32_t)(j - 1) * 4u));
            j--;
        }
        key[j] = k;
        wr32(g_mem, regroup + (uint32_t)j * 4u, club);
    }
    if (!one) return;
    /* One group: the new clubs go just after the North, at the head of the South's part. */
    uint32_t moved[REGROUP_MAX];
    int nm = 0, at = north_count;
    for (int i = north_count; i < found; i++)
        if (key[i] == KEY_NEW) moved[nm++] = rd32(g_mem, regroup + (uint32_t)i * 4u);
    for (int i = found - 1, w = found - 1; i >= north_count; i--)
        if (key[i] != KEY_NEW) wr32(g_mem, regroup + (uint32_t)w-- * 4u, rd32(g_mem, regroup + (uint32_t)i * 4u));
    for (int i = 0; i < nm; i++) wr32(g_mem, regroup + (uint32_t)(at + i) * 4u, moved[i]);
}

/* The counts of a regroup of found clubs. */
static void plan(int found)
{
    regroup_north = regroup_south = regroup_by_results = 0;
    int year = rules_year(1), north = season_sizes_clubs("cro_a2a", year), south = season_sizes_clubs("cro_a2b", year);
    if (north < 2) return;
    if (south < 2) {
        south = 0;                  /* not held: no club (open item 255) */
        regroup_by_results = 1;
    }
    if (north > found) north = found;
    if (south > found - north) south = found - north;
    regroup_north = north;
    regroup_south = south;
    if (getenv("RECOMP_SIZE_LOG"))
        fprintf(stderr, "recomp: league sizes: cro_a2a regroup %d: %d clubs, %d North, %d South, %d to A Lower "
                        "Division, %s\n", year, found, north, south, found - north - south,
                regroup_by_results ? "by results" : "by latitude");
}

/* The array for the sort, with the clubs found (0x515219), and for the walk, count -1 (0x51522d). */
uint32_t rt_cro_regroup_list(uint32_t array, uint32_t count)
{
    if (!regroup_on()) return array;
    if ((int32_t)count >= 0) {
        regroup_found = (int32_t)count;
        plan(regroup_found);
        /* By results always; with two groups the original's sort by latitude then orders the clubs kept (the first
         * North + South, rt_cro_regroup_sort_count), and those after them go to A Lower Division. */
        if (regroup_north > 0) sort_by_results(regroup_found, regroup_by_results, regroup_north);
    }
    return regroup;
}

/* The count of the original's sort by latitude (0x51521d): none with one group (the order is by results), the clubs
 * kept with two groups (North + South, the first of the order by results), all without a row. */
uint32_t rt_cro_regroup_sort_count(uint32_t count)
{
    if (!regroup_on() || regroup_north <= 0) return count;
    return regroup_by_results ? 0u : (uint32_t)(regroup_north + regroup_south);
}

uint32_t rt_cro_regroup_north(uint32_t original)
{
    return regroup_on() && regroup_north > 0 ? (uint32_t)regroup_north : original;
}

uint32_t rt_cro_regroup_end(uint32_t original)
{
    return regroup_on() ? (uint32_t)regroup_found : original;
}

/* The division of the club at a place of the walk (0x51523a, place [esp+0x10]): the North or South that the original
 * chose (ebx), or A Lower Division for a place after North + South. */
uint32_t rt_cro_regroup_target(uint32_t chosen, uint32_t place)
{
    if (!regroup_on() || regroup_north <= 0 || (int32_t)place < regroup_north + regroup_south) return chosen;
    int32_t key = (int32_t)rd32(g_mem, KEY_LOWER);
    uint32_t comps = rd32(g_mem, COMPS);
    return key >= 0 && readable(comps) ? comps + (uint32_t)key * COMP_SIZE : chosen;
}

/* 1 when the South waits. */
uint32_t rt_cro_south_idle(void)
{
    uint32_t south = season_sizes_on() ? league_at(CRO_A2B) : 0;
    return south && ((int16_t)rd16(g_mem, south + COMP_YEAR) >= 2998 || (int16_t)rd16(g_mem, south + COMP_CLUBS) == 0);
}

/* 1 for the South with a table of no row: a new game in a season of one group (season_sizes_cro_new_game). */
uint32_t rt_cro_south_empty(uint32_t obj)
{
    if (!season_sizes_on() || !readable(obj) || (int16_t)rd16(g_mem, obj + COMP_CLUBS) != 0) return 0;
    uint32_t rec = rd32(g_mem, obj + 4u);
    int32_t key = (int32_t)rd32(g_mem, CRO_A2B);
    uint32_t comps = rd32(g_mem, COMPS);
    return key >= 0 && readable(comps) && rec == comps + (uint32_t)key * COMP_SIZE;
}

/* The exchange of the South with the First Division at 0x515180 (1: the original's call): none after a season of one
 * group, when the South was not held (it waited, or played the start season of a new game). */
uint32_t rt_cro_south_swap(void)
{
    if (!season_sizes_on()) return 1;
    int year = rules_year(0);
    if (!one_group(year)) return 1;
    if (getenv("RECOMP_SIZE_LOG"))
        fprintf(stderr, "recomp: league sizes: cro_a2b %d: not held, no exchange with the First Division\n", year);
    return 0;
}

/* The before hook of a season start (season_divisions.c divisions_before): in a season of one group the South is not
 * held. */
int season_sizes_cro_south_before(uint32_t comp, int season)
{
    if (!season_sizes_on() || !comp || comp != league_at(CRO_A2B) || !one_group(season)) return 0;
    wr16(g_mem, comp + COMP_YEAR, 2998u);
    if (getenv("RECOMP_SIZE_LOG"))
        fprintf(stderr, "recomp: league sizes: cro_a2b %d: not held, the South waits\n", season);
    return 1;
}

/* A new game in a season of one group. */
#define CLUBS 0x00ae23b4u          /* the club table, 0x245 bytes a club */
#define CLUB_COUNT 0x00ae235cu
#define CLUB_SIZE 0x245u
#define CLUB_DIVISION 0x57u        /* club_comp pointer */

void season_sizes_cro_new_game(int start)
{
    if (!season_sizes_on() || !one_group(start)) return;
    uint32_t clubs = rd32(g_mem, CLUBS), comps = rd32(g_mem, COMPS);
    int count = (int)rd32(g_mem, CLUB_COUNT), key = (int32_t)rd32(g_mem, CRO_A2B), lower = (int32_t)rd32(g_mem, KEY_LOWER);
    if (!readable(clubs) || !readable(comps) || key < 0 || lower < 0) return;
    uint32_t south = comps + (uint32_t)key * COMP_SIZE, to = comps + (uint32_t)lower * COMP_SIZE;
    int moved = 0;
    for (int i = 0; i < count; i++) {
        uint32_t club = clubs + (uint32_t)i * CLUB_SIZE;
        if (rd32(g_mem, club + CLUB_DIVISION) != south) continue;
        wr32(g_mem, club + CLUB_DIVISION, to);
        moved++;
    }
    if (getenv("RECOMP_SIZE_LOG"))
        fprintf(stderr, "recomp: league sizes: cro_a2b %d: not held, the South's %d clubs start in A Lower Division\n",
                start, moved);
}

/* League. */
void o_00682e10(void);
RT_WRAP(00682e10, league_pay_prize_money)
{
    if (rt_cro_south_empty(cpu.ecx)) {
        rt_ret_stdcall(cpu.eax, 0);
        return;
    }
    o_00682e10();
}

/* After a load. */
void season_sizes_cro_loaded(void)
{
    uint32_t south = season_sizes_on() ? league_at(CRO_A2B) : 0;
    if (!south || !rt_cro_south_empty(south) || rd32(g_mem, south + COMP_TABLE)) return;
    uint32_t table = season_sizes_game_malloc(SOUTH_ROWS * ROW_SIZE);
    if (!table) return;
    for (uint32_t i = 0; i < SOUTH_ROWS * ROW_SIZE; i++) g_mem[table + i] = 0;
    wr32(g_mem, south + COMP_TABLE, table);
    /* Always logged (once per load), so a test of a loaded game shows that the table came back. */
    fprintf(stderr, "recomp: league sizes: cro_a2b %d: no club, the load gives it back its table of no row\n",
            (int16_t)rd16(g_mem, south + COMP_YEAR));
}

/* 1 for the First Division of a game whose Croatian leagues stalled before this fix. */
int season_sizes_cro_behind(uint32_t comp, int year)
{
    uint32_t a1 = season_sizes_on() && readable(comp) ? league_at(CRO_A1) : 0, south = a1 ? league_at(CRO_A2B) : 0;
    if (!a1 || comp != a1 || !south || !rd32(g_mem, south + COMP_TABLE) || !one_group(year)) return 0;
    return (int16_t)rd16(g_mem, a1 + COMP_YEAR) < year;
}

/* 1 for the South in a season of one group: the size engine gives it a table of no row (rt_league_clubs). */
int season_sizes_cro_empty(uint32_t obj, const char *file, int season)
{
    return season_sizes_on() && file && !strcmp(file, "cro_a2b") && one_group(season) && readable(obj);
}

/* The places of the Druga HNL and the Greek second tier from their rows, with changing rules on (open items 281 and
 * 282; the rules are in season_cro_gre_places.c). */
void season_sizes_cro_rules(uint32_t obj, const char *file)
{
    if (!season_sizes_on() || !season_changing_rules() || !readable(obj) || !file) return;
    int up = (int8_t)g_mem[obj + PLACES_UP], down = (int8_t)g_mem[obj + PLACES_DOWN];
    int new_up = season_cro_gre_up(file, one_group(season_sizes_row_season(obj, file)),
                                   season_sizes_row_up(obj, file), up);
    int new_down = season_cro_gre_down(file, season_sizes_row_down(obj, file), down);
    if (new_up == up && new_down == down) {
        season_cro_po_rules(obj);
        return;
    }
    g_mem[obj + PLACES_UP] = (uint8_t)new_up;
    g_mem[obj + PLACES_DOWN] = (uint8_t)new_down;
    season_cro_po_rules(obj);                    /* 0.7.4 slice 14: the play-offs of the two groups (season_cro_po.c) */
    if (getenv("RECOMP_SIZE_LOG"))
        fprintf(stderr, "recomp: league sizes: %s %d: %d up and %d down from the row, the class gave %d and %d\n", file,
                (int16_t)rd16(g_mem, obj + COMP_YEAR), new_up, new_down, up, down);
}

/* The record of the Greek Lower Division [0x9cf874], the pool of GrePrm's exchange 0x5eb120 (0x5eb1e0), or 0. */
uint32_t season_sizes_gre_lower_record(void)
{
    int32_t id = (int32_t)rd32(g_mem, KEY_GRE_LOWER);
    uint32_t comps = rd32(g_mem, COMPS);
    return id >= 0 && readable(comps) ? comps + (uint32_t)id * COMP_SIZE : 0;
}

/* 1 for the Greek Lower Division: the small Greek clubs wait there, not in A Lower Division, so the size step takes
 * the clubs of a larger second tier from it (open item 282: 16 clubs in 2006/07 and 2012/13). */
int season_sizes_gre_lower(uint32_t record)
{
    return record && record == season_sizes_gre_lower_record();
}

/* The count that fix_division_club_count 0x839920 gives a Greek division at a new game. */
uint32_t rt_gre_fix_count(uint32_t original, uint32_t second)
{
    const char *file = second ? "gre_second" : "gre_prm";
    int n = season_sizes_clubs(file, season_start_year());
    if (n < 2) return original;
    if (getenv("RECOMP_SIZE_LOG"))
        fprintf(stderr, "recomp: league sizes: %s %d: the new game fixes the division at %d clubs (the original %u)\n",
                file, season_start_year(), n, original);
    return (uint32_t)n;
}

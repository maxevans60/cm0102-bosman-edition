/* The CONCACAF Gold Cup and the Finalissima (0.6.0 slice 28 part b, Q368). Research and evidence:
 * docs/research/2026-10-18-gold-cup-class.md ("class doc" below) and 2026-10-18-nations-league.md (the
 * decisions of part b).
 *
 * The Gold Cup. One object of the class copa_america (goldcup.cpp: ctor 0x5e0660, size 0xf6, vtable 0x96b400)
 * on a new record "CONCACAF Gold Cup" (season_comps.h, `like`), in the international entry 1 as the Copa
 * America (0x830e4a). Nearly every Copa America fact of the class is a direct call or an inline instruction
 * (class doc 1), so this file and small blocks in slice 27's files test the object by its record
 * (season_gold_cup_of: [this + 4], written at 0x5e06b9 before every site of the ctor):
 *   - the years: the sites 0x5e06fb (ctor) and 0x5e1590 (start_new_season) call rt_copa_first_year and
 *     rt_copa_next_year below, which give the Gold Cup its own cycle and pass the Copa America to slice 27;
 *   - the dates: the stage builder wraps of season_intl.c move every date of the builder by the days between the
 *     class's first group day (6 July, 0x5e09a5) and the edition's first day (season_gold_cup_date_shift);
 *   - the entrants and the groups: slice 27's wrap of 0x5e1cd0 calls season_gold_cup_entrants for the Gold Cup;
 *   - 16 teams from 2019: slice 27's code of the Copa America of 16 (season_intl_copa.c, copa16) takes the Gold
 *     Cup of 16 with the bracket of the 2024 Copa America (A1-B2, B1-A2, C1-D2, D1-C2; decision);
 *   - a finals competition (squads of 23, no fixture clash): the wrap of 0x76d940 below;
 *   - an international competition (fixture type 1, the FIFA ranking): the wrap of 0x669ae0 in season_nl.c.
 * A vtable copy with no slot changed names the object in the rules report (season_comps_class) and keeps it
 * out of slice 27's vtable tests of the Copa America. The Gold Cups of 2002 and 2003 play 4 groups of 3 (0.7.4 slice
 * 28b: the group sizes of rt_intl_copa_group_size with the four groups of season_intl_copa.c).
 *
 * The Finalissima. One object of the class Eur_Super_Cup (ctor 0x57a100, size 0xb2, vtable 0x969f80) on a new
 * record "Finalissima", for its one edition of 1 June 2022 (int-continental-224; 2026 cancelled). The picker
 * 0x57a500 (a direct call from the ctor at 0x57a18e and from start_new_season at 0x57a780) takes the winners of
 * the Euro (key 0x9cf7a4) and the Copa America (key 0x9cf7a8) for it, and the round table 0x57a3c0 (vtable +0x3c,
 * called by the ctor at 0x57a1d6 through the class's vtable) gives 1 June, 90 minutes then penalties (rule flags
 * 0x1) and the ground of the first team (venue flags 0; decision: the class has no neutral ground of a nation
 * by record). Its start_new_season (slot 2 of the copy) never makes another edition.
 *
 * Every function here acts only in a season game (season_comps_on) and on these two objects. */
#include "win.h"
#include "season_english.h"
#include "season.h"
#include "season_change.h"
#include "season_comps.h"
#include "season_nat_qual.h"
#include "season_nl.h"
#include "season_shape.h"
#include "season_intl.h"
#include "season_uefa_days.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ENTRY 1                         /* create_other_int_comps 0x830ac0 */

#define COPA_CTOR 0x005e0660u           /* thiscall (year, record), ret 8 */
#define COPA_SIZE 0xf6u                 /* operator new at 0x830ddb */
#define COPA_VTABLE 0x0096b400u
#define COPA_SLOTS 45                   /* League classes (sweep-europe 2.2) */
#define COPA_FIRST_DAY 6                /* the first group day of the class: 6 July (0x5e09a5) */
#define COPA_FIRST_MONTH 7

#define SUPER_CTOR 0x0057a100u          /* Eur_Super_Cup, thiscall (year, record), ret 8 */
#define SUPER_SIZE 0xb2u                /* 0x831584 */
#define SUPER_VTABLE 0x00969f80u
#define SUPER_SLOTS 40                  /* Cup classes */
#define FINALISSIMA_YEAR 2022

#define GAME_NEW 0x00944cf1u            /* operator new, cdecl (size) */
#define GAME_MALLOC 0x00944e46u         /* malloc, cdecl (size) */
#define GAME_FREE 0x009452cau           /* free, cdecl (block) */
#define FIND_HOSTS 0x005fa730u          /* HostCountry::find_hosts, thiscall (key, year, &host1, &host2, 1) */

/* The host table (season_intl.c): HostCountry at [0xb5e134], +0 the rows of 0x22 bytes, +4 the count (word). A
 * row: +0 the key id (here the record id), +4 the year (word), +6 three host pairs (nation ids, -1 none), +0x1e
 * the choice (0xfd fixed), +0x1f the decision day, +0x21 the move cycle. */
#define HOSTS 0xb5e134u
#define ROW_SIZE 0x22u
#define ROW_YEAR 0x4u
#define ROW_PAIRS 0x6u
#define ROW_CHOICE 0x1eu
#define ROW_DAY 0x1fu
#define ROW_CYCLE 0x21u
#define CHOICE_FIXED 0xfdu
#define NATION_NAME 0x4u
#define NATION_STADIUM 0x80u            /* the national stadium (0x85c730) */
#define GAME_QSORT 0x00945333u          /* qsort, cdecl (base, count, size, compare) */
#define CLUB_COMPARE 0x004b07d0u        /* compare of club pointers (0x5e20f5) */
#define NATIONAL_TEAM 0x0053b3d0u       /* cdecl (nation record) */
#define LATEST_PLACED 0x004afd80u       /* comp_util_get_latest_placed_club, cdecl (record, place) (0x57a5a8) */
#define CUP_FIRST_DATE 0x00521e60u      /* cdecl (rec, round, day, month0, yoff, weekday, year) (0x57a484) */
#define CUP_LAST_DATE 0x00521eb0u       /* cdecl (rec, round, day, month0, yoff, weekday, flag, year, venue) */

#define NATIONS 0xae23a8u               /* nation records, 0x122 bytes */
#define NATION_COUNT 0xae2350u
#define NATION_SIZE 0x122u
#define NATION_CONTINENT 0x71u
#define NATION_REPUTATION 0x8eu
#define CONTINENT_EUROPE 0x9cfa10u
#define CONTINENT_NORTH_AMERICA 0x9cfa14u
#define CONTINENT_SOUTH_AMERICA 0x9cfa1cu
#define RECORDS 0xae23d0u               /* competition records, 0x6b bytes */
#define RECORD_SIZE 0x6bu
#define KEY_EURO 0x9cf7a4u
#define KEY_COPA 0x9cf7a8u

#define F_RECORD 0x4u
#define F_YEAR 0x40u
#define F_TEAMS_OF 0xeeu                /* copa_america: team pointers (0x5e1cda) */
#define F_TEAM_COUNT 0xf2u              /* copa_america: dword (0x5e1cde) */
#define F_CUP_TEAMS 0xa7u               /* Cup: entries of 6 bytes (0x57a51e) */
#define F_CUP_TEAM_COUNT 0x3eu          /* Cup: word (0x57a50c) */

static int logging(void)
{
    static int on = -1;
    if (on < 0) {
        const char *v = getenv("RECOMP_SEASON_NL_LOG");
        on = v ? atoi(v) : 0;
    }
    return on;
}

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

static uint32_t call_cdecl(uint32_t fn, int nargs, const uint32_t *args)
{
    Cpu saved = cpu;
    uint32_t r = rt_callback(fn, nargs, args);
    if (!rt_unwinding) cpu = saved;
    return r;
}

static uint32_t call_this(uint32_t fn, uint32_t self, int nargs, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, nargs, args);
    if (!rt_unwinding) cpu = saved;
    return r;
}

static uint32_t game_malloc(uint32_t size)
{
    uint32_t a[1] = {size};
    uint32_t p = call_cdecl(GAME_MALLOC, 1, a);
    if (readable(p)) memset(g_mem + p, 0, size);
    return readable(p) ? p : 0;
}

static int year_of(uint32_t self) { return (int16_t)rd16(g_mem, self + F_YEAR); }

static int nation_count(void) { return (int)rd32(g_mem, NATION_COUNT); }
static uint32_t nation_at(int id) { return rd32(g_mem, NATIONS) + (uint32_t)id * NATION_SIZE; }

static int in_continent(uint32_t nation, uint32_t key)
{
    uint32_t c = rd32(g_mem, nation + NATION_CONTINENT);
    return readable(c) && rd32(g_mem, c) == rd32(g_mem, key);
}

/* The national team of a nation when its club names the nation (a season database can give an empty row:
 * season_nl_nation_team), else 0. */
static uint32_t team_of(int id) { return season_nl_nation_team(id); }

static int has_team(const uint32_t *teams, int n, uint32_t club)
{
    for (int k = 0; k < n; k++)
        if (teams[k] == club) return 1;
    return 0;
}

/* The national team of the continent with the highest reputation (nation +0x8e) that is not in teams, or 0. */
static uint32_t strongest(uint32_t continent, const uint32_t *teams, int n)
{
    uint32_t best = 0;
    int best_rep = -100000;
    for (int id = 0; id < nation_count(); id++) {
        uint32_t nation = nation_at(id);
        int rep = (int16_t)rd16(g_mem, nation + NATION_REPUTATION);
        if (rep <= best_rep || !in_continent(nation, continent) || !season_nl_nation_can_play(id)) continue;
        uint32_t club = team_of(id);
        if (rt_unwinding) return 0;
        if (!club || has_team(teams, n, club)) continue;
        best = club;
        best_rep = rep;
    }
    return best;
}

/* ---- The Gold Cup ---- */

extern const SeasonCompDef season_gold_cup_comp, season_finalissima_comp;

static uint32_t making_rec;             /* the record of an object whose ctor runs now (not yet in its entry) */

static uint32_t gold_record(void)
{
    uint32_t o = season_comps_object(&season_gold_cup_comp);
    return o ? rd32(g_mem, o + F_RECORD) : making_rec;
}

int season_gold_cup_of(uint32_t self)
{
    if (!season_comps_on() || !readable(self)) return 0;
    uint32_t rec = gold_record();
    return rec && rd32(g_mem, self + F_RECORD) == rec;
}

/* F422 (issue 241): a save of 0.8.1 or 0.8.2 whose Gold Cup group A changed size kept the old matches of each team.
 * Group A is the League object itself; League::load 0x687b10 reads +0xa7 from the save (0x687e94) after the League
 * ctor 0x682200 set it to -1 (0x682263), and League::check_complete 0x689ad0 works it out only while it is -1
 * (0x689b1d..0x689b36), as (+0x3e clubs - 1) x +0x3c meetings. Such a save (the 2023 group A of 3 teams with the count
 * 3 of 2021's 4) never ended the group, so the Gold Cup stayed in 2023. F383 resets the count only when a new
 * edition's template runs. On load, a count made for another club count goes back to -1, so check_complete works it
 * out for the group as it stands. A save of 0.8.3 (F383) never holds such a count, so its game stays the same. */
#define GC_MEETINGS 0x3cu               /* s16 */
#define GC_CLUBS 0x3eu                  /* s16 */
#define GC_TEAM_MATCHES 0xa7u           /* s16, -1 until check_complete works it out */
void season_gold_cup_loaded(uint32_t obj)
{
    if (!season_gold_cup_of(obj)) return;
    int m = (int16_t)rd16(g_mem, obj + GC_TEAM_MATCHES), meet = (int16_t)rd16(g_mem, obj + GC_MEETINGS);
    int n = (int16_t)rd16(g_mem, obj + GC_CLUBS);
    if (!season_gold_cup_matches_stale(m, meet, n)) return;
    wr16(g_mem, obj + GC_TEAM_MATCHES, 0xffffu);
    if (logging())
        fprintf(stderr, "recomp: gold cup %d: group A of %d teams had %d matches each from another size; worked out again\n",
                (int16_t)rd16(g_mem, obj + F_YEAR), n, m);
}

/* Q32 (0.6.2 slice 5): the nations that hosted the Gold Cup in the table, each once in the order of their first
 * edition (the United States, Canada, Costa Rica, Jamaica), those that `alive` passes (NULL: all). The host of
 * rotation step k (from 0), and the count in *n. */
static const char *gold_rotation(int k, int (*alive)(const char *), int *n)
{
    static char names[16][64];
    int m = 0;
    for (int i = 0; i < season_nl_gold_cup_count && m < 16; i++)
        for (const char *p = season_nl_gold_cups[i].hosts; *p && m < 16;) {
            size_t len = strcspn(p, ";");
            char one[64];
            snprintf(one, sizeof one, "%.*s", (int)len, p);
            int seen = 0;
            for (int j = 0; j < m && !seen; j++) seen = !strcmp(names[j], one);
            if (!seen && (!alive || alive(one))) snprintf(names[m++], sizeof names[0], "%s", one);
            p += len;
            if (*p == ';') p++;
        }
    *n = m;
    return m && k >= 0 ? names[k % m] : NULL;
}

static int host_alive(const char *name);

/* The Gold Cup of a year in this game (season_intl_gold_edition, moved there for open item 55): with changing rules
 * on, the table's edition; after the table's last edition the last one again every two years (Q248), its host the
 * next of the rotation (Q32). With changing rules off, the first edition from the start season on, again every two
 * years (Q232). NULL for a year with no edition. */
static const SeasonNlGoldCup *gold_edition(int year)
{
    static SeasonNlGoldCup repeat;
    const SeasonNlGoldCup *g = season_intl_gold_edition(year);
    if (!g || !season_changing_rules() || (g >= season_nl_gold_cups && g < season_nl_gold_cups + season_nl_gold_cup_count))
        return g;
    int base = 0;
    for (int i = 0; i < season_nl_gold_cup_count; i++)
        if (season_nl_gold_cups[i].year < year) base = season_nl_gold_cups[i].year;
    repeat = *g;
    int n;
    const char *host = gold_rotation((year - base) / 2 - 1, host_alive, &n);
    if (host) repeat.hosts = host;
    return &repeat;
}

int season_gold_cup_busy(int y, int doy) { return season_comps_on() && gold_record() && season_intl_gold_busy(y, doy); }

/* The first Gold Cup after season s's start (in the year s + 1 or later), 0 with none. */
static int gold_first_after(int s)
{
    for (int y = s + 1; y <= s + 40; y++)
        if (gold_edition(y)) return y;
    return 0;
}

int season_gold_cup_teams(uint32_t self)
{
    const SeasonNlGoldCup *g = season_gold_cup_of(self) ? gold_edition(year_of(self)) : NULL;
    return g ? g->teams : 0;
}

/* Sites 0x5e06fb (ctor, after the year is rounded to an odd year) and 0x5e1590 (start_new_season, `add word
 * [esi + 0x40], 2`) of the class (seasons.py). The Copa America keeps slice 27's rules (class index 3). */
uint32_t rt_copa_first_year(uint32_t self, uint32_t year)
{
    if (season_gold_cup_of(self)) return year & 0xffffu;   /* the year that make gives the ctor */
    return rt_intl_first_year(3u, year);
}

uint32_t rt_copa_next_year(uint32_t self, uint32_t year, uint32_t step)
{
    if (!season_gold_cup_of(self)) return rt_intl_next_year(3u, year, step);
    int y = (int16_t)(year & 0xffffu), next = y + 2;
    for (int k = y + 1; k <= y + 40; k++)
        if (gold_edition(k)) {
            next = k;
            break;
        }
    if (logging()) fprintf(stderr, "recomp: season gold cup: next edition %d after %d\n", next, y);
    return (uint32_t)next;
}

/* The day of the year from 0, in plain C: the stage builder calls this while its date shift is set, so it must
 * not call Date::Date 0x549f70, which that shift moves. */
static int day_of_year(int day, int month, int year)
{
    static const int before[12] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};
    int leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
    return before[month - 1] + (month > 2 && leap) + day - 1;
}

/* The days between the class's first group day and the edition's first day, for the stage builder and the
 * template of the class (season_intl.c). Returns 1 for the Gold Cup object. */
int season_gold_cup_date_shift(uint32_t self, int *shift)
{
    if (!season_gold_cup_of(self)) return 0;
    const SeasonNlGoldCup *g = gold_edition(year_of(self));
    if (!g) {
        *shift = 0;
        return 1;
    }
    int y = year_of(self);
    int from = day_of_year(COPA_FIRST_DAY, COPA_FIRST_MONTH, y);
    int to = day_of_year(g->start.day, g->start.month, y);
    *shift = to - from;
    return 1;
}

int season_gold_cup_groups(uint32_t self)
{
    int y = season_gold_cup_of(self) ? year_of(self) : 0;
    return season_gold_cup_teams(self) == 16 || y == 2002 || y == 2003 ? 4 : 3;
}

/* The editions with a third place match: the rows of the table that say so (2002, 2003 and 2015). */
int season_gold_cup_third(uint32_t self)
{
    int y = season_gold_cup_of(self) ? year_of(self) : 0;
    return y == 2002 || y == 2003 || y == 2015;
}

/* 0.7.4 slices 28b and 28c (C33): the groups of each edition, with the guests, by their names in nation.dat ("/" another
 * name): the group tables of the page of each edition (W <year> CONCACAF Gold Cup, its group pages from 2011). "*": a place
 * of the qualifying (season_nat_qual.c), in the order of its ties or places: the number after the star, from 0. 2021 with
 * Guatemala, which took the place of Curacao. */
static const struct { int year; const char *groups; } editions[] = {
    {2002, "Mexico;El Salvador;Guatemala|United States;South Korea;Cuba|Costa Rica;Martinique;Trinidad & Tobago|"
           "Canada;Haiti;Ecuador"},
    {2003, "Mexico;Brazil;*0Honduras|Colombia;Jamaica;Guatemala|United States;El Salvador;*1Martinique|"
           "Costa Rica;Canada;Cuba"},
    {2005, "Honduras;Panama;Colombia;Trinidad & Tobago|United States;Costa Rica;Canada;Cuba|"
           "Mexico;South Africa;Jamaica;Guatemala"},
    {2007, "Canada;Costa Rica;Guadeloupe;Haiti|United States;Guatemala;El Salvador;Trinidad & Tobago|"
           "Honduras;Mexico;Panama;Cuba"},
    {2009, "Canada;Costa Rica;Jamaica;El Salvador|United States;Honduras;Haiti;Grenada|Mexico;Guadeloupe;Panama;Nicaragua"},
    {2011, "Mexico;Costa Rica;El Salvador;Cuba|Jamaica;Honduras;Guatemala;Grenada|Panama;United States;Canada;Guadeloupe"},
    {2013, "Mexico;Panama;Martinique;Canada|Honduras;Trinidad & Tobago;El Salvador;Haiti|"
           "United States;Costa Rica;Cuba;Belize"},
    {2015, "United States;Haiti;Panama;*0Honduras|Costa Rica;Jamaica;El Salvador;Canada|"
           "Mexico;Trinidad & Tobago;Guatemala;Cuba"},
    {2017, "Honduras;Costa Rica;Canada;French Guiana|United States;Panama;Martinique;*0Nicaragua|"
           "Mexico;Jamaica;El Salvador;Curaçao/Netherlands Antilles"},
    {2019, "Mexico;Canada;Martinique;Cuba|Costa Rica;Haiti;Bermuda;Nicaragua|"
           "Honduras;Jamaica;El Salvador;Curaçao/Netherlands Antilles|United States;Panama;Trinidad & Tobago;Guyana"},
    {2021, "Mexico;El Salvador;Guatemala;*2Trinidad & Tobago|United States;Canada;Martinique;*0Haiti|"
           "Costa Rica;Jamaica;Surinam/Suriname;*1Guadeloupe|Honduras;Panama;Grenada;Qatar"},
    {2023, "United States;Jamaica;Trinidad & Tobago;*2St Kitts & Nevis|Mexico;Haiti;Honduras;Qatar|"
           "Costa Rica;Panama;El Salvador;*1Martinique|Canada;Guatemala;Cuba;*0Guadeloupe"},
    {2025, "Mexico;*0Costa Rica;*5Surinam/Suriname;Dominican Republic|Canada;*2Honduras;El Salvador;"
           "Curaçao/Netherlands Antilles|Panama;*1Jamaica;*3Guatemala;*6Guadeloupe|"
           "United States;Haiti;*4Trinidad & Tobago;Saudi Arabia"},
};

static int add_nation(uint32_t *teams, int n, int want, int id)
{
    uint32_t club = id >= 0 && n < want && season_nl_nation_can_play(id) ? team_of(id) : 0;
    if (rt_unwinding || !club || has_team(teams, n, club)) return n;
    teams[n] = club;
    return n + 1;
}

/* The teams of the qualifying. real 1 (the real groups): the place of one that they hold as a direct team (Guatemala in
 * 2021) goes to a loser of the last round, in the order of the ties. The count. */
static int qualifiers(int year, int real, uint32_t *out, int max)
{
    uint32_t losers[16];
    int n = season_nat_qual_winners(1, year, out, max);
    int m = n && real && !rt_unwinding ? season_nat_qual_losers(1, year, losers, 16) : 0;
    const char *groups = NULL;
    for (size_t i = 0; i < sizeof editions / sizeof editions[0]; i++)
        if (real && editions[i].year == year) groups = editions[i].groups;
    for (int k = 0, l = 0; groups && k < n && !rt_unwinding; k++) {
        if (!out[k]) continue;
        const char *name = season_english_field(rd32(g_mem, out[k] + 0x53u), NATION_NAME), *at = strstr(groups, name);
        while (l < m && at && out[k] && (at == groups || at[-1] == ';' || at[-1] == '|')) {     /* a direct place, no star */
            out[k] = losers[l++];
            name = season_english_field(rd32(g_mem, out[k] + 0x53u), NATION_NAME), at = strstr(groups, name);
        }
    }
    return rt_unwinding ? 0 : n;
}

static int by_reputation(const void *a, const void *b)
{
    uint32_t x = *(const uint32_t *)a, y = *(const uint32_t *)b;
    return (int)(int16_t)rd16(g_mem, y + 0x80u) - (int)(int16_t)rd16(g_mem, x + 0x80u);
}

static int gold_random(int n, void *ctx)
{
    (void)ctx;
    if (rt_unwinding) return -1;
    uint32_t a[1] = {(uint32_t)n};
    int k = n > 1 ? (int)call_cdecl(0x90cfc0u, 1, a) : 0;
    return rt_unwinding ? -1 : k < 0 || k >= n ? 0 : k;
}

/* The results of the Nations League edition that gives the places of a Gold Cup. */
static int results_of(int year, SeasonNlRow *rows, int winners[4], int *nw)
{
    int edition = year == 2021 ? 2019 : year - 1;
    *nw = 0;
    int m = year >= 2021 && season_changing_rules() ? season_nl_concacaf_results(edition, rows, winners, nw) : 0;
    /* After the table an autumn can hold no edition (item 209): the one before gives the places. */
    if (!m && year > 2027 && season_changing_rules() && !rt_unwinding) m = season_nl_concacaf_results(edition - 1, rows, winners, nw);
    return m;
}

/* The direct places: the quarter-final winners, or the first two of each group of League A, and the winners of League B. */
static int direct_of(const SeasonNlRow *rows, int m, const int winners[4], int nw, uint32_t *teams, int max)
{
    int n = 0;
    for (int i = 0; i < nw && !rt_unwinding; i++) n = add_nation(teams, n, max, winners[i]);
    for (int i = 0; i < m && !rt_unwinding; i++)
        if ((rows[i].league == 0 && !nw && rows[i].group > 0 && rows[i].pos <= 2) || (rows[i].league == 1 && rows[i].pos == 1))
            n = add_nation(teams, n, max, rows[i].nation);
    return rt_unwinding ? 0 : n;
}

int season_gold_cup_direct(int year, uint32_t *out, int max)
{
    SeasonNlRow rows[NL_MAX_NATIONS];
    uint32_t teams[16] = {0};
    int winners[4], nw, m = results_of(year, rows, winners, &nw);
    if (rt_unwinding || m < 16 || (year >= 2025 && nw < 4)) return 0;
    int n = direct_of(rows, m, winners, nw, teams, max < 15 ? max : 15);
    for (int i = 0; i < n; i++) out[i] = teams[i];
    return n;
}

/* From 2021 the Nations League gives the places (the pages of the editions and of their qualifying): 2019-20 and
 * 2022-23 the first two of each group of League A and the winners of League B, 2024-25 and 2026-27 the winners of the
 * League A quarter-finals and of League B. The guest: Qatar (2021, 2023), Saudi Arabia (2025, 2027). The other places go to
 * the qualifying; when the game did not play it (a save of 0.7.3) to the best of its teams by the ranking of the Nations
 * League. Then the draw: pots by strength, the first of each group in order (the seeds were named before the draws of 2021
 * to 2025); in 2021 and 2023 the guest and the qualified teams in the last pot, from 2025 the guest only (W 2021, 2023 and
 * 2025 CONCACAF Gold Cup, "Draw"). Fills list[place * groups + group]. Returns the teams, or 0 when the object does not
 * hold the results of that edition. */
static int from_nations_league(int year, int want, int groups, uint32_t *list)
{
    SeasonNlRow rows[NL_MAX_NATIONS];
    uint32_t teams[16] = {0}, won[16] = {0};
    uint32_t kept[16];
    int winners[4], nw = 0, n = 0, m = results_of(year, rows, winners, &nw), held = 0;
    if (rt_unwinding || year < 2021 || !season_changing_rules()) return 0;
    int q = qualifiers(year, 0, won, 16);
    /* The teams that the qualifying's object kept (the Nations League can have drawn its next edition by now). */
    if (!rt_unwinding) held = season_nat_qual_direct(year, kept, 16);
    if (rt_unwinding) return 0;
    for (int i = 0; i < held && n < want - 1; i++)
        if (kept[i] && !has_team(teams, n, kept[i])) teams[n++] = kept[i];
    if (!n) {
        if (m < want) return 0;
        n = direct_of(rows, m, winners, nw, teams, want - 1);
    }
    if (rt_unwinding) return 0;
    int direct = n;
    for (int i = 0; i < q && n < want - 1; i++)
        if (won[i] && !has_team(teams, n, won[i])) teams[n++] = won[i];
    for (int pass = 0; !q && pass < 3 && !rt_unwinding; pass++)     /* not played: A, B seconds, C winners */
        for (int i = 0; i < m && !rt_unwinding; i++)
            if (pass == 0 ? rows[i].league == 0 && rows[i].pos <= 4 : rows[i].league == pass && rows[i].pos == 3 - pass)
                n = add_nation(teams, n, want - 1, rows[i].nation);
    if (rt_unwinding) return 0;
    qsort(teams, (size_t)(year < 2025 ? direct : n), sizeof teams[0], by_reputation);
    n = add_nation(teams, n, want, season_nl_nation_by_name(year <= 2023 ? "Qatar" : "Saudi Arabia"));
    int at[16], filled[4] = {0};
    if (rt_unwinding || !season_gold_pots(n, groups, gold_random, NULL, at) || rt_unwinding) return 0;
    for (int i = 0; i < n; i++) list[filled[at[i]]++ * groups + at[i]] = teams[i];
    if (logging())
        fprintf(stderr, "recomp: season gold cup %d: %d teams from the Nations League, %d of them qualified\n", year, n, q);
    return n;
}

/* The real groups of an edition into list[place * groups + group]: the teams, 0 with no row. */
static int real_groups(int year, int groups, uint32_t *list)
{
    const char *p = NULL;
    for (size_t i = 0; i < sizeof editions / sizeof editions[0]; i++)
        if (editions[i].year == year) p = editions[i].groups;
    int rows = 1;
    for (const char *c = p; c && *c; c++) rows += *c == '|';
    if (!p || rows != groups) return 0;                 /* changing rules off can repeat another shape (L2) */
    uint32_t won[16] = {0}, have[16];
    int q = season_changing_rules() ? qualifiers(year, 1, won, 16) : 0, n = 0;
    for (int g = 0, place = 0; p && *p && g < groups && !rt_unwinding;) {
        size_t len = strcspn(p, ";|");
        char name[64];
        snprintf(name, sizeof name, "%.*s", (int)len, p);
        uint32_t t = 0;
        int star = name[0] == '*' ? name[1] - '0' : -1, id = season_nl_nation_by_name(name + (star >= 0 ? 2 : 0));
        if (star >= 0 && q) t = star < q ? won[star] : 0;
        else if (id >= 0 && season_nl_nation_can_play(id)) t = team_of(id);
        if (rt_unwinding) return 0;
        if (t && has_team(have, n, t)) t = 0;
        if (t) list[place++ * groups + g] = t, have[n++] = t;
        else fprintf(stderr, "recomp: season gold cup %d: the data cannot field %s, its place stays empty (L28)\n", year, name);
        p += len;
        if (*p == '|') g++, place = 0;
        if (*p) p++;
    }
    return rt_unwinding ? 0 : n;
}

/* The entrants of the Gold Cup (in slice 27's wrap of 0x5e1cd0): from the Nations League, else the real groups of the
 * edition. Group g of G takes the places g, g + G, ... of +0xee (class doc 4). A team that the data cannot field leaves
 * the last place of its group empty (L28, logged): rt_intl_copa_group_size counts the teams. An edition with no list
 * (after 2025, with no results) takes the CONCACAF teams with the highest reputation, as up to 0.7.3. A group has two
 * teams or more: League's table sort 0x6827d0 divides by a sum over the rows (0x682ebf..0x682edf), which is 0 for a table
 * with no row. Returns 1, or 0 when too few nations. */
static void gold_log_hosts(uint32_t self);

static int in_group(const uint32_t *list, int want, int groups, int g)
{
    int n = 0;
    for (int k = g; k < want; k += groups) n += list[k] != 0;
    return n;
}

uint32_t season_gold_cup_entrants(uint32_t self)
{
    int want = season_gold_cup_teams(self), year = year_of(self), groups = season_gold_cup_groups(self);
    if (want <= 0) want = 12;
    uint32_t place[16] = {0};
    int n = from_nations_league(year, want, groups, place);
    if (!n && !rt_unwinding) n = real_groups(year, groups, place);
    if (rt_unwinding) return 0;
    for (; !n && n < want;) {
        uint32_t teams[16] = {0};
        while (n < want) {
            uint32_t club = strongest(CONTINENT_NORTH_AMERICA, teams, n);
            if (rt_unwinding) return 0;
            if (!club) break;
            teams[n++] = club;
        }
        memcpy(place, teams, sizeof place);
        break;
    }
    for (int g = 0; g < groups; g++)                                /* never a group of fewer than two */
        while (in_group(place, want, groups, g) < 2) {
            int from = 0, k;
            for (int h = 1; h < groups; h++)
                if (in_group(place, want, groups, h) > in_group(place, want, groups, from)) from = h;
            k = in_group(place, want, groups, from);
            if (k < 3) break;
            place[in_group(place, want, groups, g) * groups + g] = place[(k - 1) * groups + from];
            place[(k - 1) * groups + from] = 0;
        }
    uint32_t list = game_malloc(4u * (uint32_t)want);
    if (rt_unwinding || !list) return 0;
    for (int k = 0; k < want; k++) wr32(g_mem, list + 4u * (uint32_t)k, place[k]);
    wr32(g_mem, self + F_TEAMS_OF, list);
    wr32(g_mem, self + F_TEAM_COUNT, (uint32_t)want);
    fprintf(stderr, "recomp: season gold cup %d: %d teams:", year, n);
    for (int g = 0; g < groups; g++)
        for (int k = g; k < want; k += groups)
            if (place[k]) fprintf(stderr, " %c %.50s;", 'A' + g, win_str(place[k] + 4u));
    fputc('\n', stderr);
    gold_log_hosts(self);
    if (rt_unwinding) return 0;
    /* The form for the format-row check (C33): the rows are in the season of the year or of the year before. b: the
     * bracket of the edition, not a draw. */
    char form[160], qual[96];
    season_nat_qual_form(1, year, qual, sizeof qual);
    if (rt_unwinding) return 0;
    snprintf(form, sizeof form, "%sG%dx%d|K4x1b|K2x1|K1x1%s", qual, groups, want / groups, season_gold_cup_third(self) ? "&K1x1" : "");
    season_shape_form(self, year - 1, form);
    season_shape_form(self, year, form);
    /* Two teams a group; with three groups three, for the two best thirds (0x5e18a0). */
    if (n < (groups == 4 ? 8 : 9)) {
        fprintf(stderr, "recomp: season gold cup %d: only %d teams of %d\n", year, n, want);
        return 0;
    }
    return 1;
}

/* 0.7.4 slice 28c: the draw (+0xb6 day of the year, +0xb8 year offset; the class's 20 March moved with the dates,
 * 0x5e136b and 0x5e137f) comes the day after the last match of the qualifying, when that is later. add_fixture 0x5aa680
 * calls up the squads of a fixture that is less than two weeks away (0x5aab15). */
void season_gold_cup_draw_day(uint32_t self)
{
    if (!season_gold_cup_of(self)) return;
    int year = year_of(self), y, m, d;
    long last = season_nat_qual_last_day(1, year), now = season_abs_day(year + (int16_t)rd16(g_mem, self + 0xb8u), 1, 1) +
                                                        (int16_t)rd16(g_mem, self + 0xb6u);
    if (!last || last + 1 <= now) return;
    season_from_abs_day(last + 1, &y, &m, &d);
    wr16(g_mem, self + 0xb6u, (uint16_t)day_of_year(d, m, y));
    wr16(g_mem, self + 0xb8u, (uint16_t)(y - year));
    if (logging()) fprintf(stderr, "recomp: season gold cup %d: the draw is on %d.%d.%d, after the qualifying\n", year, d, m, y);
}

/* F483: the draw of the finals follows the qualifying tie when a clash moves a leg past its planned day. The draw day above
 * is the day after the table's last qualifying day, but add_fixture 0x5aa680 may move the second leg (the Gold Cup
 * qualifier of 2017: Haiti's World Cup qualifier fell on day 86, the planned day of the second leg), so the draw took the
 * real teams and the form had no qualifying part. The qualifier's daily update (season_nat_qual.c) calls this while its
 * last tie is undecided: a draw due tomorrow waits one more day, as long as the qualifying is at most 14 days late. */
void season_gold_cup_hold_draw(long today, long planned_last)
{
    uint32_t o = season_comps_object(&season_gold_cup_comp);
    if (!o || !season_changing_rules() || today > planned_last + 14) return;
    int year = year_of(o), y, m, d;
    long now = season_abs_day(year + (int16_t)rd16(g_mem, o + 0xb8u), 1, 1) + (int16_t)rd16(g_mem, o + 0xb6u);
    if (now != today + 1) return;
    season_from_abs_day(today + 2, &y, &m, &d);
    wr16(g_mem, o + 0xb6u, (uint16_t)day_of_year(d, m, y));
    wr16(g_mem, o + 0xb8u, (uint16_t)(y - year));
    if (logging()) fprintf(stderr, "recomp: season gold cup %d: the draw waits for the qualifying tie, now on %d.%d.%d\n", year, d, m + 1, y);
}

/* The quarter-finals and semi-finals of 2017 and from 2025 on have no extra time (W 2017 CONCACAF Gold Cup knockout stage, W 2025
 * CONCACAF Gold Cup), the other editions have (the rule flags 0x103 of the class: 1 penalties, 2 extra time). */
int season_gold_cup_pens(uint32_t self)
{
    int y = season_gold_cup_of(self) ? year_of(self) : 0;
    return y == 2017 || y >= 2025;
}

static int nation_by_name(const char *name)
{
    for (int id = 0; id < nation_count(); id++)
        if (!strcmp(season_english_field(nation_at(id), NATION_NAME), name)) return id;
    return -1;
}

/* Where the Gold Cup's matches are played. The class's rounds take venue flags 1, 4 and 0x80 (0x5e0c7d, 0x5e0d50,
 * 0x5e0e11, 0x5e0eb5); the venue code asks HostCountry::find_hosts 0x5fa730 with the fixture's record id and year
 * (0x85c5ff..0x85c61c) and plays at the host's stadium (nation +0x80, 0x85c730), else it takes the record's nation
 * (+0x5d, 0x85c709). The Gold Cup record has no host row, so it gets one per edition from its first edition: the
 * first two hosts of the table (the United States in every edition; Canada, Costa Rica as the second), choice
 * fixed, no move, as slice 27 writes the rows of the Copa America (season_intl.c row_write). The rows are in the
 * save with the rest of the host table. After the table (0.6.2 slice 5, open item 12; up to 0.6.1 the rows stopped
 * at 2031): one row for each host of the rotation (Q32), each moving on by all of them, as the original's
 * daily_update moves a row on 1 January once past (0x5faafa), so a row holds for every later edition. A load
 * adds the rows that a save of 0.6.1 or before lacks. Changing rules off keeps the rows of 0.6.1 (to 2031). */
static int host_alive(const char *name)
{
    int id = nation_by_name(name);
    return id >= 0 && readable(rd32(g_mem, nation_at(id) + 0x71u));
}

static void gold_host_rows(uint32_t rec, int from)
{
    uint32_t hc = rd32(g_mem, HOSTS), key = rd32(g_mem, rec);
    if (!readable(hc)) return;
    uint32_t rows = rd32(g_mem, hc);
    int count = (int16_t)rd16(g_mem, hc + 4u);
    if (!readable(rows) || count <= 0 || count > 1000) return;
    struct { int year, cycle; const char *hosts; char rot[64]; } plan[40];
    int n = 0, last = season_nl_gold_cup_count ? season_nl_gold_cups[season_nl_gold_cup_count - 1].year : 0;
    int rn = 0;
    if (season_changing_rules()) {
        for (int y = from; y <= last && n < 40; y++)
            if (gold_edition(y)) plan[n].year = y, plan[n].cycle = 0, plan[n++].hosts = gold_edition(y)->hosts;
        gold_rotation(0, host_alive, &rn);
        for (int k = 0; k < rn && n < 40; k++) {
            int y = last + 2 * (k + 1);
            while (y < from) y += 2 * rn;
            snprintf(plan[n].rot, sizeof plan[n].rot, "%s", gold_rotation(k, host_alive, &rn));
            plan[n].hosts = plan[n].rot;
            plan[n].year = y, plan[n++].cycle = 2 * rn <= 127 ? 2 * rn : 0;
        }
    } else {                                    /* as up to 0.6.1: changing rules off keeps the start's rules */
        for (int y = from; y <= 2031 && n < 40; y++)
            if (gold_edition(y)) plan[n].year = y, plan[n].cycle = 0, plan[n++].hosts = gold_edition(y)->hosts;
    }
    int years[40], m0 = 0;
    for (int k = 0; k < n; k++) {
        int have = 0;
        for (int i = 0; i < count; i++)
            have |= rd32(g_mem, rows + (uint32_t)i * ROW_SIZE) == key &&
                    (int16_t)rd16(g_mem, rows + (uint32_t)i * ROW_SIZE + ROW_YEAR) == plan[k].year;
        if (!have) years[m0++] = k;
    }
    if (!m0) return;
    uint32_t now = game_malloc((uint32_t)(count + m0) * ROW_SIZE);
    if (rt_unwinding || !now) return;
    memcpy(g_mem + now, g_mem + rows, (size_t)count * ROW_SIZE);
    uint32_t fa[1] = {rows};
    call_cdecl(GAME_FREE, 1, fa);
    if (rt_unwinding) return;
    for (int k = 0; k < m0; k++) {
        int y = plan[years[k]].year;
        const SeasonNlGoldCup *g = gold_edition(y);
        uint32_t row = now + (uint32_t)(count + k) * ROW_SIZE;
        int ids[2] = {-1, -1}, m = 0;
        char host[64];
        for (const char *p = plan[years[k]].hosts; p && *p && m < 2;) {
            size_t len = strcspn(p, ";");
            snprintf(host, sizeof host, "%.*s", (int)len, p);
            int id = nation_by_name(host);
            if (id >= 0) ids[m++] = id;
            p += len;
            if (*p == ';') p++;
        }
        wr32(g_mem, row, key);
        wr16(g_mem, row + ROW_YEAR, (uint32_t)y);
        for (int j = 0; j < 6; j++) wr32(g_mem, row + ROW_PAIRS + 4u * (uint32_t)j, 0xffffffffu);
        wr32(g_mem, row + ROW_PAIRS, (uint32_t)ids[0]);
        wr32(g_mem, row + ROW_PAIRS + 4u, (uint32_t)ids[1]);
        wr8(g_mem, row + ROW_CHOICE, CHOICE_FIXED);
        wr16(g_mem, row + ROW_DAY, (uint32_t)day_of_year(g ? g->start.day : 1, g ? g->start.month : 7, y));
        wr8(g_mem, row + ROW_CYCLE, (uint8_t)plan[years[k]].cycle);
    }
    wr32(g_mem, hc, now);
    wr16(g_mem, hc + 4u, (uint32_t)(count + m0));
}

/* Test log: the hosts that find_hosts gives the Gold Cup of the object's year, and their stadiums. */
static void gold_log_hosts(uint32_t self)
{
    if (!logging()) return;
    uint32_t hc = rd32(g_mem, HOSTS), out = game_malloc(8);
    if (rt_unwinding || !out || !readable(hc)) return;
    wr32(g_mem, out, 0xffffffffu);
    wr32(g_mem, out + 4u, 0xffffffffu);
    uint32_t fa[5] = {rd32(g_mem, rd32(g_mem, self + F_RECORD)), (uint32_t)year_of(self), out, out + 4u, 1};
    int count = (int8_t)call_this(FIND_HOSTS, hc, 5, fa);
    if (rt_unwinding) return;
    fprintf(stderr, "recomp: season gold cup %d hosts:", year_of(self));
    for (int h = 0; h < count && h < 2; h++) {
        int id = (int32_t)rd32(g_mem, out + 4u * (uint32_t)h);
        if (id < 0 || id >= nation_count()) continue;
        uint32_t st = rd32(g_mem, nation_at(id) + NATION_STADIUM);
        fprintf(stderr, " %.30s (stadium %.40s);", win_str(nation_at(id) + NATION_NAME), readable(st) ? win_str(st + 4u) : "none");
    }
    fputc('\n', stderr);
    uint32_t fr[1] = {out};
    call_cdecl(GAME_FREE, 1, fr);
}

static uint32_t gold_make(const SeasonCompDef *d, uint32_t rec, int year, int loading)
{
    int y = loading ? year : gold_first_after(year);
    if (!y) return 0;
    uint32_t v = season_comps_vtable(d, COPA_VTABLE, COPA_SLOTS);
    uint32_t na[1] = {COPA_SIZE};
    uint32_t obj = v ? call_cdecl(GAME_NEW, 1, na) : 0;
    if (rt_unwinding || !readable(obj)) return 0;
    making_rec = rec;
    uint32_t ca[2] = {(uint32_t)y, rec};
    obj = call_this(COPA_CTOR, obj, 2, ca);
    making_rec = 0;
    if (rt_unwinding || !readable(obj)) return 0;
    wr32(g_mem, obj, v);
    gold_host_rows(rec, y);                     /* a load adds only the rows that the save lacks */
    if (rt_unwinding) return 0;
    if (logging()) {
        const SeasonNlGoldCup *g = gold_edition(year_of(obj));
        fprintf(stderr, "recomp: season gold cup: %d (%d teams)%s\n", year_of(obj), g ? g->teams : 0,
                loading ? " from the save" : "");
    }
    return obj;
}

/* Part b (Q368): the CONCACAF Gold Cup on a new record with the continent, nation and colour ids of the CONCACAF
 * World Cup qualifying record. Level 17 (inference: below the Euro and the World Cup, 20). `early`: the table
 * gives the Gold Cups of July (2005, 2009, 2013, 2015, 2017, 2021) to the season that starts that summer, after
 * their first match; so the object is made a season before. */
const SeasonCompDef season_gold_cup_comp = {"CONCACAF Gold Cup", "new_concacaf_gold_cup", "CONCACAF Gold Cup", ENTRY, gold_make,
                                            "World Cup CONCACAF Qualifying Section", "Gold Cup", 17, 1};

void o_0076d940(void);

/* national_teams_is_finals_comp, stdcall (record), ret 4 (0x76d940..0x76d99e): 1 for the records of the finals
 * (squads of 23, 0x76d480; no clash of fixtures, 0x5aaae6). The Gold Cup is a finals competition as the Copa
 * America. */
RT_WRAP(0076d940, gold_cup_finals)
{
    uint32_t rec = rd32(g_mem, cpu.esp + 4u);
    if (rec && season_comps_on() && rec == gold_record()) {
        rt_ret_stdcall(1, 1);
        return;
    }
    o_0076d940();
}

/* ---- The Finalissima ---- */

static uint32_t finalissima_record(void)
{
    uint32_t o = season_comps_object(&season_finalissima_comp);
    return o ? rd32(g_mem, o + F_RECORD) : making_rec;
}

static int is_finalissima(uint32_t self)
{
    if (!season_comps_on() || !readable(self)) return 0;
    uint32_t rec = finalissima_record();
    return rec && rd32(g_mem, self + F_RECORD) == rec;
}

/* 1 for a record of the objects of this file (the wrap of 0x669ae0 in season_nl.c). */
int season_gold_cup_record(uint32_t rec)
{
    if (!rec) return 0;
    uint32_t g = season_comps_record_of(&season_gold_cup_comp), f = season_comps_record_of(&season_finalissima_comp);
    return g == rec || f == rec || making_rec == rec || season_nat_qual_record(rec);
}

/* The winner (place 0) of the latest edition of the competition of a key id (0x57a58e..0x57a5a8), else the
 * strongest national team of the continent (a season database can hold no such history). */
static uint32_t winner(uint32_t key, uint32_t continent, uint32_t other)
{
    uint32_t rec = rd32(g_mem, RECORDS) + rd32(g_mem, key) * RECORD_SIZE;
    uint32_t a[2] = {rec, 0};
    uint32_t club = call_cdecl(LATEST_PLACED, 2, a);
    if (rt_unwinding) return 0;
    if (season_nl_nation_of_club(club) >= 0 && club != other) return club;
    uint32_t have[1] = {other};
    club = strongest(continent, have, other ? 1 : 0);
    if (logging()) fprintf(stderr, "recomp: season finalissima: no winner in the history, %.50s takes the place\n",
                           club ? win_str(club + 4u) : "none");
    return club;
}

void o_0057a500(void);

/* Eur_Super_Cup picker, thiscall (), returns 0 or -1 (0x57a500..0x57a58d): two entries of 6 bytes at +0xa7
 * (club, seed, fate), +0x3e = 2. The Finalissima: the Euro winner, then the Copa America winner. */
RT_WRAP(0057a500, finalissima_teams)
{
    uint32_t self = cpu.ecx, two[2] = {0, 0};
    if (season_nat_qual_base(self, two)) {          /* slice 28c: a qualifying of national teams */
        if (rt_unwinding) return;
        uint32_t pair = game_malloc(0xc);
        if (rt_unwinding) return;
        wr16(g_mem, self + F_CUP_TEAM_COUNT, 2);
        wr32(g_mem, self + F_CUP_TEAMS, pair);
        if (pair) wr32(g_mem, pair, two[0]), wr32(g_mem, pair + 6u, two[1]);
        rt_ret_stdcall(pair && two[0] && two[1] ? 0u : 0xffffffffu, 0);
        return;
    }
    if (!is_finalissima(self)) {
        o_0057a500();
        return;
    }
    wr16(g_mem, self + F_CUP_TEAM_COUNT, 2);
    uint32_t list = game_malloc(0xc);
    if (rt_unwinding) return;
    wr32(g_mem, self + F_CUP_TEAMS, list);
    uint32_t euro = winner(KEY_EURO, CONTINENT_EUROPE, 0);
    if (rt_unwinding) return;
    uint32_t copa = winner(KEY_COPA, CONTINENT_SOUTH_AMERICA, euro);
    if (rt_unwinding) return;
    if (list) {
        wr32(g_mem, list, euro);
        wr32(g_mem, list + 6u, copa);
    }
    if (logging())
        fprintf(stderr, "recomp: season finalissima %d: %.50s v %.50s\n", year_of(self), euro ? win_str(euro + 4u) : "none",
                copa ? win_str(copa + 4u) : "none");
    rt_ret_stdcall(list && euro && copa ? 0u : 0xffffffffu, 0);
}

/* Eur_Super_Cup round table (vtable +0x3c), thiscall (stage as a byte, short *rounds, short *code, int
 * *is_league), ret 0x10. Called first by the wrap of 0x57a3c0 in season_uefa_super_cup.c (slice 23), with the
 * original. The original makes one round of 0x68 bytes: draw 4 July (0x57a484), match 24 August with venue
 * flags 0x8000 (0x57a4a2), rule flags 0x83 (0x57a4be). The Finalissima: draw 1 May, match 1 June of +0x40, rule
 * flags 0x1 (penalties after 90 minutes: bit 0x2 is extra time, bit 0x80 the golden goal; sweep-international
 * section 7), venue flags 0. Returns 1 when it handled the call (the Finalissima), else 0 with nothing done. */
int season_finalissima_round_table(void (*original)(void))
{
    uint32_t self = cpu.ecx;
    if (!is_finalissima(self)) return 0;
    original();
    if (rt_unwinding) return 1;
    uint32_t rec = cpu.eax;
    if (!readable(rec)) return 1;
    Cpu after = cpu;
    int year = year_of(self);
    uint32_t f[7] = {rec, 0, 1, 4, 0, 0xffffffffu, (uint32_t)year};
    call_cdecl(CUP_FIRST_DATE, 7, f);
    if (rt_unwinding) return 1;
    /* 1 June 2022 is a Wednesday: flag 2 as the original's midweek round (0x57a492). */
    uint32_t l[9] = {rec, 0, 1, 5, 0, 0xffffffffu, 2, (uint32_t)year, 0};
    call_cdecl(CUP_LAST_DATE, 9, l);
    if (rt_unwinding) return 1;
    wr16(g_mem, rec + 0xdu, 0x1);
    cpu = after;
    return 1;
}

/* vtable +0x8 of the copy: the hooks of the season change and no new edition (the class's start_new_season
 * 0x57a750 steps the year and picks again at 0x57a780). */
static void finalissima_start(void)
{
    uint32_t self = cpu.ecx;
    season_change_start(self, 0);
    if (rt_unwinding) return;
    season_change_start(self, 1);
    if (rt_unwinding) return;
    rt_ret_stdcall(0, 0);
}

static uint32_t finalissima_make(const SeasonCompDef *d, uint32_t rec, int year, int loading)
{
    /* Decision: one edition, 1 June 2022, in both modes: the table holds no later edition (2026 cancelled). */
    if (!loading && year + 1 != FINALISSIMA_YEAR) return 0;
    uint32_t v = season_comps_vtable(d, SUPER_VTABLE, SUPER_SLOTS);
    if (!v) return 0;
    season_comps_set_slot(v, 2, "finalissima_start", finalissima_start);
    uint32_t na[1] = {SUPER_SIZE};
    uint32_t obj = call_cdecl(GAME_NEW, 1, na);
    if (rt_unwinding || !readable(obj)) return 0;
    making_rec = rec;
    uint32_t ca[2] = {loading ? (uint32_t)year : (uint32_t)FINALISSIMA_YEAR, rec};
    obj = call_this(SUPER_CTOR, obj, 2, ca);
    making_rec = 0;
    if (rt_unwinding || !readable(obj)) return 0;
    wr32(g_mem, obj, v);
    /* O322 (A4): the competition kind +0x42 of a match of national sides. The class's ctor writes 2, the kind of
     * a club cup (0x57a167), and the Cup load reads the saved byte back (0x51fc00). PlayerStats::record_match
     * 0x7c0d70 gives a match of kind 4 the national team stats (category 5, 0x7c0f26..0x7c0f2f) and of kind 2
     * the club cup stats (category 4, 0x7c0f34..0x7c0f38), and Club_Records::update_records_for_match 0x444930
     * asks a national side's players for category 5 (0x445f7b..0x445f96), with the box "club_records.cpp 794"
     * (0x44602d) when a player has none. With kind 2 a Finalissima player with no earlier national match had
     * none. Kind 4 is the byte of the other national competitions (copa_america 0x5e06bc, WorldCup 0x92bfab).
     * Written after the ctor, so a new object and a loaded one both have it. */
    wr8(g_mem, obj + 0x42u, 4);
    return obj;
}

/* 1 for the Finalissima object (season_nl_stats.c test log). */
int season_finalissima_object(uint32_t obj)
{
    return is_finalissima(obj);
}

/* Part b (Q368): the Finalissima on a new record with the ids of the Confederations Cup record (a competition of
 * two confederations). Level 18 (inference, as the UEFA Cup). */
const SeasonCompDef season_finalissima_comp = {"Finalissima", "new_finalissima", "Finalissima", ENTRY, finalissima_make,
                                               "Confederations Cup", "Finalissima", 18};

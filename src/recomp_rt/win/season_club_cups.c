/* New club cups of slice 26 (0.6.0, part 26c): the Copa Sudamericana, the Recopa Sudamericana, the Suruga Bank
 * Championship, the FIFA Intercontinental Cup and the AFC Champions League Two, through the new competitions
 * module (season_comps.h). Research: docs/research/2026-10-19-club-cups.md.
 *
 * Each is an object of the World_Club_Cup class (constructor 0x92b4b0, thiscall (year, record), ret 8, size 0xb2,
 * vtable 0x971250, Cup base 0x518640), the class of the Intercontinental Cup: a plain Cup, which plays any club
 * count and lets clubs enter in a later round (map_fixture_tree 0x519265..0x519504). Its constructor and its
 * start_new_season 0x92bda0 call the club picker 0x92b8b0 (0x92b53e, 0x92be50) and the round table, vtable +0x3c
 * 0x92b770 (0x92b586, and slot 35 0x858e70 at a season start). The wraps of both test the object's record (+4):
 * for a def's record they give the def's clubs and rounds, for every other object the original's. So the
 * original's Intercontinental Cup (record "Intercontinental Cup") is unchanged.
 *
 * The rounds: a knockout of the table's club count, with byes into the second round when the count is not a power
 * of two, one or two legs as the table's format says, on the days of the table's format text. The Intercontinental
 * Cup is the table's stepladder of four single matches. The clubs:
 *   - Copa Sudamericana: on each CONMEBOL seeding (assign_libertadores_places 0x4c6430, 10 January and the new game),
 *     the best clubs of each South American nation below the Libertadores places get the record's id in club
 *     +0x1db, as the Libertadores places do (0x4c66bc..0x4c66fc). Argentina and Brazil take the places of the
 *     table's row, the other nations share the rest. The picker takes the marked clubs.
 *   - Recopa: the Libertadores and the Sudamericana winners of the year before; Suruga Bank: the J.League Cup and
 *     the Sudamericana winners of the year before; Intercontinental Cup: the winners of the year of the OFC, AFC,
 *     CAF, CONMEBOL, CONCACAF and UEFA club competitions. Read from the history rows by record and year.
 *   - AFC Champions League Two: Asian clubs of the top reputations.
 * A club that the history or the marks cannot give comes from WorldClubChamp::pick_entrant 0x92ae60 (a continent's
 * clubs of the top reputations, formats doc 5.2). The picker runs again on the day before the first draw (a vtable
 * copy with its own update_for_date, slot 5), when the winners and the marks of the year are known.
 *
 * Years: the Sudamericana, the Recopa and the Suruga Bank match play one edition a calendar year; the object's
 * +0x40 is that year. The edition takes the dates of the row part (separated by "||") whose first date lies in that
 * year, from the row of that season or the one before, so the two editions of 2016/17 come from the dates. The
 * Intercontinental Cup and ACL Two play one edition a season. A year with no edition: the before hook sets +0x40
 * to the year of the next edition - 1 (start_new_season adds 1, 0x92be3e), or skips for a cup that never returns
 * (season_comps.h, the shared rule). After the last edition of the table, a cup whose last row is not "not held"
 * plays every year in the format and on the days of that edition (0.6.2 slice 9a, season_club_editions.h). Never in
 * the base game (season_comps_on). */
#include "win.h"
#include "season_english.h"
#include "season.h"
#include "season_afc_clubs.h"
#include "season_change.h"
#include "season_club_editions.h"
#include "season_con_champ.h"
#include "season_ofc_champ.h"
#include "season_nat_qual.h"
#include "season_liber_guest.h"
#include "season_names.h"
#include "season_comps.h"
#include "season_rules.h"
#include "season_club_chain_game.h"
#include "season_shape.h"
#include "season_uefa_days.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define YEAR_AT 0x40u                   /* s16 */
#define RECORD_AT 4u                    /* the record of the object */
#define CLUB_COUNT_AT 0x3eu             /* s16: the Cup's club count (0x92b8c2) */
#define CLUB_LIST_AT 0xa7u              /* 6 bytes a club: pointer, seed, fate (Cup_Stage doc, formats doc 3.1) */
#define ROUNDS_AT 0xa3u                 /* the Cup's round table */
#define ROUND_COUNT_AT 0x3cu            /* s16 */
#define ROUND_SIZE 0x68u
#define CUP_VTABLE 0x971250u            /* World_Club_Cup */
#define CUP_SIZE 0xb2u
#define COMP_RECORDS 0xae23d0u
#define RECORD_SIZE 0x6bu
#define HISTORY 0xae23d4u               /* rows of 0x1a: +4 record, +8 year, +0xa winner, +0xe runner-up */
#define HISTORY_COUNT 0xae237cu
#define HISTORY_ROW 0x1au
#define CLUBS 0xae23b4u                 /* the club table, 0x245 bytes a club */
#define CLUB_TABLE_COUNT 0xae235cu
#define CLUB_ROW 0x245u
#define CLUB_CONTINENTAL 0x1dbu         /* the record id of the club's continental cup, -1 none (0x4c6377) */
#define CLUB_ROUND 0x1dfu               /* byte: its entry round (0x4c66ef) */
#define GAME_DAY 0xae2c90u              /* s16 day of the year from 0, s16 year */
#define NEVER 2999

/* Key ids (sweep-europe 1.1, research doc): the record id of each competition. */
#define KEY_LIBERTADORES 0x9cf63cu
#define KEY_CHAMPIONS_LEAGUE 0x9cf6e8u
#define KEY_CONCACAF 0x9cf72cu
#define KEY_ASIA 0x9cf64cu
#define KEY_OCEANIA 0x9cf7ccu
#define KEY_JAPAN_CUP 0x9cf664u
#define KEY_MEXICO 0x9cf3d0u            /* a nation in the CONMEBOL seeding rows (0x4c614c) */
#define KEY_ARGENTINA 0x9cf218u
#define KEY_BRAZIL 0x9cf260u
/* The continents of pick_entrants (0x92a9e3..0x92ab5a). */
#define CONT_AFRICA 0x9cfa08u
#define CONT_ASIA 0x9cfa0cu
#define CONT_EUROPE 0x9cfa10u
#define CONT_NORTH_AMERICA 0x9cfa14u
#define CONT_OCEANIA 0x9cfa18u
#define CONT_SOUTH_AMERICA 0x9cfa1cu

#define NATIONS_BASE 0xae23a8u          /* nation records of 0x122 bytes, by id (0x40bc46..0x40bc54) */
#define MAX_CLUBS CHAIN_CLUBS
#define LIBER_QUAL (&cups[CUP_COUNT - 1])

typedef struct ClubCup ClubCup;
struct ClubCup {
    const SeasonCompDef *def;
    int calendar;                       /* 1: one edition a calendar year; 0: one a season */
    int skip_first_clause;              /* 1: the dates start after the first ";" (ACL Two: its qualifying) */
    int (*pick)(const ClubCup *k, uint32_t obj, int year, uint32_t *out, int n);
};

static uint32_t make_cup(const SeasonCompDef *d, uint32_t rec, int year, int loading);
static void chain_shape(const ClubCup *k, uint32_t obj, const SeasonChain *c);
static void liber_qual_results(uint32_t obj);
static int pick_sudamericana(const ClubCup *k, uint32_t obj, int year, uint32_t *out, int n);
static int pick_recopa(const ClubCup *k, uint32_t obj, int year, uint32_t *out, int n);
static int pick_suruga(const ClubCup *k, uint32_t obj, int year, uint32_t *out, int n);
static int pick_intercontinental(const ClubCup *k, uint32_t obj, int year, uint32_t *out, int n);
static int pick_acl_two(const ClubCup *k, uint32_t obj, int year, uint32_t *out, int n);
static int pick_liber_qual(const ClubCup *k, uint32_t obj, int year, uint32_t *out, int n);
static int liber_qual_held(const SeasonCompDef *d, int season);

/* The defs (season_comps.c lists them). Entries: 2 the world (20 June, always made), 5 South America (10 January),
 * 6 Asia (28 August). */
const SeasonCompDef season_cup_sudamericana = {"sudamericana", "new_sudamericana", "South American CONMEBOL Cup", 5,
                                               make_cup, NULL, NULL, 0};
const SeasonCompDef season_cup_recopa = {"recopa", "new_recopa", "South American Recopa", 5, make_cup, NULL, NULL, 0};
const SeasonCompDef season_cup_suruga_bank = {"suruga_bank", "new_suruga_bank", "Suruga Bank Championship", 2,
                                              make_cup, "Intercontinental Cup", "Suruga Bank Championship", 10};
const SeasonCompDef season_cup_intercontinental = {"fifa_intercontinental_cup", "new_fifa_intercontinental_cup",
                                                   "FIFA Intercontinental Cup", 2, make_cup,
                                                   "FIFA Club World Championship", "FIFA Intercontinental Cup", 20};
const SeasonCompDef season_cup_acl_two = {"acl_two", "new_acl_two", "AFC Champions League Two", 6, make_cup,
                                          "Asian Club Championship", "ACL Two", 10, 1};
/* 0.7.4 slice 27 (C26): the qualifying of the Copa Libertadores. It has no rows of its own (comp NULL would end the
 * module's table look-ups): `held` gives its seasons. */
const SeasonCompDef season_cup_liber_qual = {"libertadores_qualifying", "new_liber_qual",
                                             "Copa Libertadores Qualifying", 5, make_cup,
                                             "South American CONMEBOL Cup", "Libertadores Qualifying", 10, 0,
                                             liber_qual_held};

static const ClubCup cups[] = {
    {&season_cup_sudamericana, 1, 0, pick_sudamericana},
    {&season_cup_recopa, 1, 0, pick_recopa},
    {&season_cup_suruga_bank, 1, 0, pick_suruga},
    {&season_cup_intercontinental, 0, 0, pick_intercontinental},
    {&season_cup_acl_two, 0, 1, pick_acl_two},
    {&season_cup_liber_qual, 1, 0, pick_liber_qual},
};
#define CUP_COUNT ((int)(sizeof cups / sizeof cups[0]))

/* The cup whose record the object holds, or NULL (every object of the original). */
static const ClubCup *cup_of_object(uint32_t obj)
{
    if (!season_comps_on() || !obj) return NULL;
    uint32_t rec = rd32(g_mem, obj + RECORD_AT);
    for (int i = 0; i < CUP_COUNT; i++) {
        uint32_t o = season_comps_object(cups[i].def);
        if (o == obj) return &cups[i];
        if (rec && rec == season_comps_record(cups[i].def->record)) return &cups[i];
    }
    return NULL;
}

/* ---- Calls into the game ---- */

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

static uint32_t game_new(uint32_t size)
{
    uint32_t a[1] = {size};
    uint32_t p = call_cdecl(0x944e46u, 1, a);
    if (!rt_unwinding && p) memset(g_mem + p, 0, size);
    return rt_unwinding ? 0 : p;
}

static void game_free(uint32_t p)
{
    uint32_t a[1] = {p};
    if (p) call_cdecl(0x9452cau, 1, a);
}

static uint32_t record_of_key(uint32_t key)
{
    int32_t id = (int32_t)rd32(g_mem, key);
    uint32_t base = rd32(g_mem, COMP_RECORDS);
    return id >= 0 && base ? base + (uint32_t)id * RECORD_SIZE : 0;
}

/* ---- The edition of a year (season_club_editions.c: the table, and the after-table rule of slice 9a) ---- */

#define is_leap season_club_is_leap
#define day_of_year season_club_day_of_year

typedef SeasonClubEdition Edition;

static const SeasonRule *row_of(const char *comp, int s)
{
    const SeasonRule *best = NULL;
    for (int i = 0; i < season_rules_count(); i++) {
        const SeasonRule *r = season_rules_row(i);
        if (strcmp(r->comp, comp) || r->season > s) continue;
        if (!best || r->season > best->season) best = r;
    }
    return best;
}

static SeasonClubCup rule_of(const ClubCup *k) { return (SeasonClubCup){k->def->comp, k->calendar, k->skip_first_clause}; }

/* The edition of year y in the game: with changing rules off the start season's edition, moved to year y (Q232). */
static int edition(const ClubCup *k, int y, Edition *e)
{
    SeasonClubCup r = rule_of(k);
    if (season_changing_rules()) return season_club_edition(&r, y, e);
    int s = season_start_year();
    for (int base = s; base <= s + 1; base++)
        if (season_club_edition(&r, base, e)) {
            season_club_edition_move(e, y - base);
            return 1;
        }
    return 0;
}

/* ---- The rounds ---- */

static int in_original;                 /* 1 while original_table calls the original (the wrap passes it on) */

static uint32_t original_table(uint32_t obj)
{
    static uint32_t out;
    if (!out) out = win_static_alloc(12);
    uint32_t a[4] = {0xffffffffu, out, out + 4, out + 8};
    in_original = 1;
    uint32_t t = call_this(0x92b770u, obj, 4, a);              /* the original's one round, 0x92b857..0x92b886 */
    in_original = 0;
    return rt_unwinding ? 0 : t;
}

typedef SeasonClubRound Round;

/* The round table of the edition for an object with n clubs (the picker ran first), from the original's round as
 * the template. Returns it (the game's heap) and the round count, or 0. */
static uint32_t round_table(const ClubCup *k, uint32_t obj, int *rounds)
{
    int year = (int16_t)rd16(g_mem, obj + YEAR_AT), n = (int16_t)rd16(g_mem, obj + CLUB_COUNT_AT);
    Edition e = {0};
    const SeasonChain *c = season_chain_for(obj, k->def->file);
    if ((!c && !edition(k, year, &e)) || n < 2) return 0;
    Round r[8];
    int count;
    if (c) {
        /* 0.7.4 slice 27: the stages of the chain play (season_club_chain_game.c). The cup's own table is one round
         * of the list on the first day of the chain, which it never plays. */
        int m, d;
        season_from_abs_day(season_chain_first_day(k->def->file, year), &e.year, &m, &d);
        r[0] = (Round){10, n & ~1, n / 2, n & ~1, 0, 1, day_of_year(d, m, e.year)};
        count = 1;
    } else {
        count = season_club_plan_rounds(k->def->comp, &e, n, r);
    }
    if (!count) return 0;
    uint32_t tmpl = original_table(obj);
    if (!tmpl) return 0;
    uint32_t table = game_new((uint32_t)count * ROUND_SIZE);
    if (!table) { game_free(tmpl); return 0; }
    int base = year;                                            /* the year offsets count from +0x40 */
    for (int i = 0; i < count; i++) {
        uint32_t t = table + (uint32_t)i * ROUND_SIZE;
        memcpy(g_mem + t, g_mem + tmpl, ROUND_SIZE);
        int match = r[i].match;
        int draw = i == 0 ? match - 7 : r[i - 1].match + (r[i - 1].legs == 2 ? 7 : 0) + 1;
        if (draw > match - 1) draw = match - 1;
        int y = e.year, len = 365 + is_leap(e.year);
        int dy = draw, my = match, dyear = y, myear = y;
        if (dy < 0) { dyear--; dy += 365 + is_leap(dyear); }
        if (dy >= len) { dy -= len; dyear++; }
        if (my >= len) { my -= len; myear++; }
        wr16(g_mem, t + 0x00, (uint16_t)dy);
        g_mem[t + 0x02] = (uint8_t)(dyear - base);
        wr16(g_mem, t + 0x03, (uint16_t)my);
        g_mem[t + 0x05] = (uint8_t)(myear - base);
        wr16(g_mem, t + 0x07, (uint32_t)r[i].id);
        wr16(g_mem, t + 0x09, (uint32_t)i);
        wr16(g_mem, t + 0x18, (uint32_t)r[i].teams);
        wr16(g_mem, t + 0x1a, (uint32_t)r[i].ties);
        wr16(g_mem, t + 0x1c, (uint32_t)r[i].fresh);
        wr16(g_mem, t + 0x1e, (uint32_t)r[i].first);
        if (r[i].legs == 2) {                                   /* as the Libertadores, 0x4c343e..0x4c346a */
            int first, second;                                  /* the Recopa's own rule (issue 193, R1 R2) */
            season_club_two_legs(k->def->comp, e.year, &first, &second);
            wr16(g_mem, t + 0x0d, (uint32_t)first);
            wr16(g_mem, t + 0x0f, (uint32_t)second);
            g_mem[t + 0x21] = 2;
            g_mem[t + 0x22] = (uint8_t)season_club_second_leg(&e, &r[i], count);
        } else {
            wr16(g_mem, t + 0x0d, 3);                           /* extra time, penalties (0x92b857..0x92b886) */
            g_mem[t + 0x21] = 1;
        }
    }
    game_free(tmpl);
    if (rt_unwinding) return 0;
    *rounds = count;
    fprintf(stderr, "recomp: club cup %s %d: %d clubs, %d rounds, legs %d, final legs %d, days %d.%d to %d.%d\n",
            k->def->file, year, n, count, e.legs, e.final_legs, e.first, e.year, e.last, e.last_year);
    return table;
}

/* ---- Clubs ---- */

/* The club at `place` (0 winner, 1 runner-up) of the latest history row of record rec with a year from lo to y, or
 * 0 (the last one when the year is held twice, open item 17). */
static uint32_t history_club(uint32_t rec, int lo, int y, int place)
{
    uint32_t rows = rd32(g_mem, HISTORY), best = 0;
    int32_t count = (int32_t)rd32(g_mem, HISTORY_COUNT);
    int best_year = -1;
    for (int32_t i = 0; rec && rows && i < count; i++) {
        uint32_t row = rows + (uint32_t)i * HISTORY_ROW;
        int year = (int16_t)rd16(g_mem, row + 8);
        if (rd32(g_mem, row + 4) != rec || year > y || year < lo || year < best_year) continue;
        best = rd32(g_mem, row + 0xa + 4u * (uint32_t)place);
        best_year = year;
    }
    return best;
}

static int listed(const uint32_t *out, int n, uint32_t club)
{
    for (int i = 0; i < n; i++)
        if (out[i] == club) return 1;
    return 0;
}

/* A club drawn as WorldClubChamp::pick_entrant 0x92ae60 draws one for a competition that does not run: the clubs of
 * the continent of reputation 5000 or more, the floor 1500 lower each pass until 6 or more (0x92afb1..0x92b033, at
 * most 2000), then comp_util_sort_and_shuffle_top_clubs 0x4afbd0 (list, count, min(count, 4)): sorted by
 * reputation (0x4b07d0), random swaps among the top three times that (utils_random 0x90cfc0). The first club not
 * yet picked (0x92b065..0x92b093). 0 when there is none. The original has no nation filter: `nation` (not 0) is
 * ours, so that a national cup's place goes to a club of its nation. */
static uint32_t drawn_club(uint32_t continent_key, uint32_t nation, const uint32_t *out, int n)
{
    uint32_t clubs = rd32(g_mem, CLUBS), want = rd32(g_mem, continent_key);
    int32_t count = (int32_t)rd32(g_mem, CLUB_TABLE_COUNT) - 2 * (int32_t)rd32(g_mem, 0xae2350u);
    uint32_t list = game_new(2000u * 4u);
    if (!list) return 0;
    int found = 0;
    for (int floor = 5000; floor > -2000 && found < 6; floor -= 1500) {
        found = 0;
        for (int32_t i = 0; clubs && i < count && found < 2000; i++) {
            uint32_t c = clubs + (uint32_t)i * CLUB_ROW, nat = rd32(g_mem, c + 0x53);
            uint32_t cont = nat ? rd32(g_mem, nat + 0x71) : 0;
            if (!cont || rd32(g_mem, cont) != want || (nation && nat != nation)) continue;
            if ((int16_t)rd16(g_mem, c + 0x80) >= floor) wr32(g_mem, list + 4u * (uint32_t)found++, c);
        }
    }
    uint32_t club = 0;
    if (found) {
        uint32_t a[3] = {list, (uint32_t)found, (uint32_t)(found < 4 ? found : 4)};
        call_cdecl(0x4afbd0u, 3, a);
        for (int i = 0; !rt_unwinding && i < found && !club; i++) {
            uint32_t c = rd32(g_mem, list + 4u * (uint32_t)i);
            if (!listed(out, n, c)) club = c;
        }
    }
    if (rt_unwinding) return 0;
    game_free(list);
    return club;
}

/* The winner (else the runner-up) of record rec in the latest year from lo to y; when rec has no row in those years
 * (the competition does not run: its nation or continent is not selected) a drawn club of the nation of rec, else
 * of the continent. Faults 5, 22 and 50: the latest row up to y, with no lower year, gave the data's last winners
 * (the Copa CONMEBOL of 1999, an old J.League Cup, the Libertadores of 2002) every year. */
static int add_winner_of_year(uint32_t *out, int n, uint32_t rec, int lo, int y, uint32_t continent, const char *cup,
                              int edition)
{
    uint32_t c = history_club(rec, lo, y, 0), guest = 0;
    int liber = rec && rec == record_of_key(KEY_LIBERTADORES);
    if (liber && season_liber_guest(c)) guest = c, c = 0;      /* item 219: season_liber_guest.c */
    if (!c || listed(out, n, c)) c = history_club(rec, lo, y, 1);
    if (liber && season_liber_guest(c)) c = 0;
    uint32_t nation = rec ? rd32(g_mem, rec + 0x5d) : 0;
    if (!c || listed(out, n, c)) c = nation ? drawn_club(continent, nation, out, n) : 0;
    if (rt_unwinding) return n;
    if (!c || listed(out, n, c)) c = drawn_club(continent, 0, out, n);
    if (rt_unwinding) return n;
    if (!c || listed(out, n, c)) c = season_comps_top_club(continent, out, n);
    if (c && !listed(out, n, c)) out[n++] = c;
    if (guest) season_liber_guest_log(cup, edition, guest, n && out[n - 1] == c ? c : 0);
    return n;
}

/* The Libertadores and the Copa Sudamericana winners of the year before: the Recopa of February Y has the winners of
 * the finals of Y - 1 (2025: Botafogo and Racing Club, the finals of November 2024). */
static int pick_recopa(const ClubCup *k, uint32_t obj, int year, uint32_t *out, int n)
{
    (void)k;
    (void)obj;
    int m = 0;
    m = add_winner_of_year(out, m, record_of_key(KEY_LIBERTADORES), year - 1, year - 1, CONT_SOUTH_AMERICA,
                           "Recopa Sudamericana", year);
    if (rt_unwinding) return m;
    if (m < n)
        m = add_winner_of_year(out, m, season_comps_record(cups[0].def->record), year - 1, year - 1,
                               CONT_SOUTH_AMERICA, "Recopa Sudamericana", year);
    return m;
}

/* The J.League Cup and the Copa Sudamericana winners of the year before: the edition of August Y has the winners
 * of the finals of autumn Y - 1 (2008: Gamba Osaka, the J.League Cup of November 2007, and Arsenal de Sarandi, the
 * Sudamericana of December 2007). */
static int pick_suruga(const ClubCup *k, uint32_t obj, int year, uint32_t *out, int n)
{
    (void)k;
    (void)obj;
    int m = 0;
    m = add_winner_of_year(out, m, record_of_key(KEY_JAPAN_CUP), year - 1, year - 1, CONT_ASIA, "Suruga Bank", year);
    if (rt_unwinding) return m;
    if (m < n) m = add_winner_of_year(out, m, season_comps_record(cups[0].def->record), year - 1, year - 1,
                                                CONT_SOUTH_AMERICA, "Suruga Bank", year);
    return m;
}

/* OFC, AFC, CAF, CONMEBOL, CONCACAF, UEFA: the club list order of plan_rounds. The champions of the edition's season
 * Y: the winner of Y, or the reigning winner of Y - 1 when the edition of Y ends after the pick (the Libertadores
 * final of November, the CONCACAF Champions Cup of the original's weeks from 28 September). The original has no
 * African club competition: a club drawn from Africa's top reputations, as for a competition that does not run. */
static int pick_intercontinental(const ClubCup *k, uint32_t obj, int year, uint32_t *out, int n)
{
    (void)k;
    (void)obj;
    static const struct { uint32_t key, continent; } from[6] = {
        {KEY_OCEANIA, CONT_OCEANIA}, {KEY_ASIA, CONT_ASIA}, {0, CONT_AFRICA},
        {KEY_LIBERTADORES, CONT_SOUTH_AMERICA}, {KEY_CONCACAF, CONT_NORTH_AMERICA}, {KEY_CHAMPIONS_LEAGUE, CONT_EUROPE}};
    int m = 0;
    for (int i = 0; i < 6 && m < n; i++) {
        int before = m;
        m = add_winner_of_year(out, m, from[i].key ? record_of_key(from[i].key) : 0, year - 1, year, from[i].continent,
                              "FIFA Intercontinental Cup", year);
        if (rt_unwinding || m == before) return m;             /* keep the order: stop at a gap */
    }
    return m;
}

/* ---- 0.7.4 slice 27: the club lists of the chains (season_club_chain.h) ---- */

static int is_acl(uint32_t obj) { return obj && !strcmp(season_change_file(obj), "asia_club_champ"); }

static uint32_t nation_of_key(uint32_t key);
static uint32_t next_league_club(uint32_t nation, const uint32_t *skip, int n);

static uint32_t club_nation(uint32_t club) { return club ? rd32(g_mem, club + 0x53) : 0; }

static uint32_t acl_object(void)
{
    uint32_t objects = rd32(g_mem, 0xadadfcu);
    int32_t id = (int32_t)rd32(g_mem, KEY_ASIA);
    return objects && id >= 0 ? rd32(g_mem, objects + 4u * (uint32_t)id) : 0;
}

/* The clubs of the AFC Champions League's list, at most max into out. */
static int acl_clubs(uint32_t *out, int max)
{
    uint32_t acl = acl_object(), list = acl ? rd32(g_mem, acl + CLUB_LIST_AT) : 0;
    int n = 0, count = list ? (int16_t)rd16(g_mem, acl + CLUB_COUNT_AT) : 0;
    for (int i = 0; i < count && n < max; i++)
        if (rd32(g_mem, list + 6u * (uint32_t)i)) out[n++] = rd32(g_mem, list + 6u * (uint32_t)i);
    return n;
}

/* ---- 0.7.4 slice i1 (C24, C25): the clubs of the AFC club cups by nation and place (season_afc_clubs.h) ----
 *
 * The form of the edition (season_club_chain_rows.c) gives the places of each nation in each entry round. The clubs:
 *   - Japan, South Korea and Australia, when their league plays in the game and the game has played the season that
 *     gives the places: the clubs in the order of the league, the winner of the national cup in his place;
 *   - every other nation, and these three before that: the clubs of the real edition by name. After the table and for
 *     a place that its row does not have, the clubs of the nation's last rows;
 *   - a club that is in the edition already (the holder): the nation's next club by its league place;
 *   - a club that the database lacks (L28, logged): once every named club has its place, the nation's next club by its
 *     league place, else by reputation (F370); with no free club of the nation the place stays empty.
 * From 2023/24 the holder of the Champions League (from 2026/27 also that of ACL Two) has a place of its nation: the
 * pages of 2023-24 to 2027-28. */
#define KEY_J_LEAGUE 0x9cf65cu
#define KEY_EMPEROR_CUP 0x9cf660u
#define KEY_K_LEAGUE 0x9cfa00u
#define KEY_KOREAN_FA_CUP 0x9cfa04u
#define KEY_AUSTRALIAN_LEAGUE 0x9cf89cu

static int game_year(void) { return (int16_t)rd16(g_mem, GAME_DAY + 2); }

/* The league (and the cup) of a nation that can play in the game: 0 for the other nations. */
static uint32_t afc_league(const char *code, uint32_t *cup)
{
    *cup = !strcmp(code, "JPN") ? KEY_EMPEROR_CUP : !strcmp(code, "KOR") ? KEY_KOREAN_FA_CUP : 0;
    return !strcmp(code, "JPN") ? KEY_J_LEAGUE : !strcmp(code, "KOR") ? KEY_K_LEAGUE
         : !strcmp(code, "AUS") ? KEY_AUSTRALIAN_LEAGUE : 0;
}

/* 1 when the game has played the season of the nation's league that gives the places of the object's edition. Japan and
 * South Korea play a calendar year: the edition that is picked in the year after the start has a season of the game. */
static int afc_played(const char *code, int year)
{
    uint32_t cup, key = afc_league(code, &cup), objects = rd32(g_mem, 0xadadfcu);
    int32_t id = key ? (int32_t)rd32(g_mem, key) : -1;
    int start = season_start_year();
    if (id < 0 || !objects || !rd32(g_mem, objects + 4u * (uint32_t)id)) return 0;
    if (!strcmp(code, "AUS")) return year > start;
    return game_year() > start && history_club(record_of_key(key), start, 9999, 0) != 0;
}

/* The club of the database with the names of a club of the table (the highest reputation), or 0. */
static uint32_t afc_named(uint32_t nation, const char *code, const char *club)
{
    uint32_t clubs = rd32(g_mem, CLUBS), best = 0;
    int32_t count = (int32_t)rd32(g_mem, CLUB_TABLE_COUNT) - 2 * (int32_t)rd32(g_mem, 0xae2350u);
    /* The "Melbourne City" of the data before 2009 is another club: the club of the A-League was founded in 2009. */
    if (club && season_start_year() < 2009 && !strncmp(club, "Melbourne City", 14)) return 0;
    for (int32_t i = 0; clubs && nation && club && i < count; i++) {
        uint32_t c = clubs + (uint32_t)i * CLUB_ROW;
        if (rd32(g_mem, c + 0x53) != nation) continue;
        if (!season_afc_match(code, club, season_english_field(c, 4), season_english_field(c, 0x38))) continue;
        if (!best || (int16_t)rd16(g_mem, c + 0x80) > (int16_t)rd16(g_mem, best + 0x80)) best = c;
    }
    return best;
}

/* The club of place `place` of a nation, or 0; *text the real club of the place. */
static uint32_t afc_club(char cup, const char *code, int y, int year, int place, const uint32_t *used, int un,
                         const char **text)
{
    uint32_t nation = season_chain_nation(code), cup_key, c = 0;
    *text = NULL;
    if (!nation) return 0;
    afc_league(code, &cup_key);
    if (afc_played(code, year)) {
        if (cup_key && place == season_afc_cup_place(cup, code, y)) {
            int now = game_year();
            c = history_club(record_of_key(cup_key), now - 1, now, 0);
            if (c && (club_nation(c) != nation || listed(used, un, c))) c = 0;
        }
        return c ? c : next_league_club(nation, used, un);
    }
    *text = season_afc_club(cup, code, y, place);
    if (*text) {
        c = afc_named(nation, code, *text);
        return c && listed(used, un, c) ? next_league_club(nation, used, un) : c;
    }
    for (int last = season_afc_last_year(cup, code, y); last; last = season_afc_last_year(cup, code, last - 1))
        for (int i = 0; (*text = season_afc_club(cup, code, last, i)) != NULL; i++) {
            c = afc_named(nation, code, *text);
            if (c && !listed(used, un, c)) return c;
        }
    return 0;
}

/* The winner of an edition that the game has played, for its place of the next one: the code of its nation in *code. */
static uint32_t afc_holder(uint32_t rec, const SeasonChain *c, const char **code)
{
    uint32_t club = rec ? history_club(rec, season_start_year(), 9999, 0) : 0;
    for (int ph = 0; club && ph < c->phases; ph++)
        for (int i = 0; i < c->step[ph][0].srcs; i++) {
            const ChainSrc *x = &c->step[ph][0].src[i];
            if (x->kind == 'n' && season_chain_nation(x->nation) == club_nation(club)) {
                *code = x->nation;
                return club;
            }
        }
    return 0;
}

/* F370: the next club of a nation by its code for season_chain_fill_gaps. */
static uint32_t afc_next_club(const char *code, const uint32_t *used, int un, void *ctx)
{
    (void)ctx;
    return season_club_next_of_nation(season_chain_nation(code), used, un);
}

int season_chain_fill_afc(uint32_t obj, const SeasonChain *c, int y, uint32_t holder, uint32_t *out, int n)
{
    char cup = !strcmp(c->file, "new_acl_two") ? 'B' : 'A';
    int year = (int16_t)rd16(g_mem, obj + YEAR_AT), un = 0, filled = 0, sn = 0;
    uint32_t used[3 * CHAIN_CLUBS];
    const char *champion_code = "", *second_code = "";
    uint32_t champion = cup == 'A' && y >= 2023 ? afc_holder(record_of_key(KEY_ASIA), c, &champion_code) : 0;
    uint32_t second = cup == 'A' && y >= 2026 ? afc_holder(season_comps_record(cups[4].def->record), c, &second_code) : 0;
    struct { const char *code; int places, main; } seen[2 * CHAIN_SRC];
    memset(out, 0, sizeof out[0] * (size_t)n);
    if (cup == 'B') un = acl_clubs(used, CHAIN_CLUBS);          /* not the clubs of the Champions League */
    if (holder) used[un++] = holder;
    for (int ph = c->phases - 1; ph >= 0; ph--)                 /* the last phase first: the first places of a nation */
        for (int k = c->steps[ph] - 1; k >= 0; k--) {
            const ChainStep *s = &c->step[ph][k];
            int at = season_chain_list_at(c, ph, k);
            for (int i = 0; i < s->srcs; i++) {
                const ChainSrc *x = &s->src[i];
                int q = 0;
                if (x->kind != 'n') continue;
                while (q < sn && strcmp(seen[q].code, x->nation)) q++;
                if (q == sn) {
                    if (sn >= 2 * CHAIN_SRC) return filled;
                    seen[sn].code = x->nation, seen[sn].main = 0, seen[sn++].places = 0;
                }
                for (int j = 0; j < x->count && at < n; j++, at++) {
                    const char *text;
                    int last = j == x->count - 1, qual = s->kind == 'K';
                    uint32_t club = 0;
                    /* The last direct place (2023: the play-off place) of the holder's nation; of ACL Two's winner the last
                     * place of the qualifying. */
                    if (champion && last && qual == (y == 2023) && !strcmp(x->nation, champion_code) && !listed(used, un, champion))
                        club = champion;
                    else if (second && last && qual && !strcmp(x->nation, second_code) && !listed(used, un, second))
                        club = second;
                    if (club) text = NULL, seen[q].places++;
                    else club = afc_club(cup, x->nation, y, year, seen[q].places++, used, un, &text);
                    if (rt_unwinding) return filled;
                    if (club && un < 3 * CHAIN_CLUBS) {
                        out[at] = used[un++] = club;
                        filled++;
                        continue;
                    }
                    fprintf(stderr, "recomp: club chain: %s %d: place of %s open, %.*s is not in the database (L28)\n", c->file,
                            year, x->nation, text ? (int)strcspn(text, ";|") : 4, text ? text : "club");
                }
            }
        }
    /* F370: an open place takes the nation's next club once every named club has its place. Before, it stayed empty,
     * and a knockout stage of an older database lacked clubs (ACL Two 2026 in a game of the 2016 database: 9 of 31). */
    int at[2 * CHAIN_CLUBS], places;
    const char *code[2 * CHAIN_CLUBS];
    places = season_chain_nation_places(c, n, at, code, 2 * CHAIN_CLUBS);
    for (int k = 0; k < places; k++) {
        if (out[at[k]]) continue;
        uint32_t *slot = &out[at[k]];
        if (season_chain_fill_gaps(out, &at[k], &code[k], 1, afc_next_club, NULL, used, &un, 3 * CHAIN_CLUBS)) {
            filled++;
            fprintf(stderr, "recomp: club chain: %s %d: place %d of %s: %.50s, the nation's next club (F370)\n", c->file,
                    year, at[k], code[k], win_str(*slot + 4));
        }
    }
    return filled;
}

static int pick_acl_two(const ClubCup *k, uint32_t obj, int year, uint32_t *out, int n)
{
    const SeasonChain *c = season_chain(k->def->file, season_rule_year(year));
    if (c) {
        season_chain_fill_afc(obj, c, season_rule_year(year), 0, out, n);
        return n;
    }
    int m = 0;
    while (m < n) {
        uint32_t c2 = season_comps_top_club(CONT_ASIA, out, m);
        if (!c2) break;
        out[m++] = c2;
    }
    return m;
}

/* A South American club of the highest reputation that is not in out[0..m) and plays in neither the Libertadores,
 * its qualifying nor the Sudamericana (club +0x1db), or 0. */
static uint32_t free_top_club(const uint32_t *out, int m)
{
    uint32_t skip[4 * CHAIN_CLUBS];
    int n = m < 2 * CHAIN_CLUBS ? m : 2 * CHAIN_CLUBS;
    memcpy(skip, out, sizeof skip[0] * (size_t)n);
    uint32_t rec = season_comps_record(cups[0].def->record), qrec = season_comps_record_of(LIBER_QUAL->def);
    uint32_t lib = rd32(g_mem, KEY_LIBERTADORES), sud = rec ? rd32(g_mem, rec) : 0xfffffffeu;
    uint32_t qual = qrec ? rd32(g_mem, qrec) : 0xfffffffeu;
    while (n < 4 * CHAIN_CLUBS) {
        uint32_t c = season_comps_top_club(CONT_SOUTH_AMERICA, skip, n);
        if (!c) return 0;
        uint32_t mark = rd32(g_mem, c + CLUB_CONTINENTAL);
        if (mark != lib && mark != sud && mark != qual) return c;
        skip[n++] = c;
    }
    return 0;
}

/* 1 when club a comes before b in the league order of a nation (next_league_club below). */
static int league_before(uint32_t a, uint32_t b)
{
    uint32_t da = rd32(g_mem, a + 0x5b), db = rd32(g_mem, b + 0x5b);
    int la = da ? (int16_t)rd16(g_mem, da + 0x69) : -1, lb = db ? (int16_t)rd16(g_mem, db + 0x69) : -1;
    if (la != lb) return la > lb;
    int pa = g_mem[a + 0x5f] ? g_mem[a + 0x5f] : 999, pb = g_mem[b + 0x5f] ? g_mem[b + 0x5f] : 999;
    return pa < pb;
}

/* The club of the highest reputation of a nation that is not in skip[0..n), or 0. In a nation whose leagues are in the game
 * (+0x11c) a club with a division (+0x57) comes first. */
static uint32_t nation_club(uint32_t nation, const uint32_t *skip, int n)
{
    uint32_t clubs = rd32(g_mem, CLUBS), best = 0;
    int32_t count = (int32_t)rd32(g_mem, CLUB_TABLE_COUNT) - 2 * (int32_t)rd32(g_mem, 0xae2350u);
    int best_in = 0;
    for (int32_t i = 0; clubs && nation && i < count; i++) {
        uint32_t c = clubs + (uint32_t)i * CLUB_ROW;
        if (rd32(g_mem, c + 0x53) != nation || listed(skip, n, c)) continue;
        int in = !g_mem[nation + 0x11cu] || rd32(g_mem, c + 0x57u);
        if (in < best_in) continue;
        if (!best || in > best_in || (int16_t)rd16(g_mem, c + 0x80) > (int16_t)rd16(g_mem, best + 0x80)) best = c, best_in = in;
    }
    return best;
}

/* S11: the club may take a place of record id: it has no place in the Libertadores, its qualifying or the Sudamericana. A
 * mark of another value is not a place: the seeding resets only the clubs that 0x4c6333 to 0x4c6374 collect. */
static int free_mark(uint32_t club, uint32_t id)
{
    uint32_t rec = season_comps_record(cups[0].def->record), qrec = season_comps_record_of(LIBER_QUAL->def);
    return season_chain_mark_free(rd32(g_mem, club + CLUB_CONTINENTAL), id, rd32(g_mem, KEY_LIBERTADORES),
                                  rec ? rd32(g_mem, rec) : 0xfffffffeu, qrec ? rd32(g_mem, qrec) : 0xfffffffeu);
}

/* The next club of a nation in the league order that plays in no other continental cup (the mark +0x1db). */
static uint32_t next_free_club(uint32_t nation, uint32_t id, const uint32_t *used, int un)
{
    uint32_t skip[4 * CHAIN_CLUBS];
    int n = un;
    memcpy(skip, used, sizeof skip[0] * (size_t)un);
    while (n < 4 * CHAIN_CLUBS) {
        uint32_t c = next_league_club(nation, skip, n);
        if (!c) c = nation_club(nation, skip, n);               /* no league of it in the game */
        if (!c) return 0;
        if (free_mark(c, id)) return c;
        skip[n++] = c;
    }
    return 0;
}

/* The club list of a chain by nations: the clubs with mark `id` (club +0x1db), for a nation with no marked club left
 * its next clubs of the league order. The last phase takes the best clubs of a nation. */
static int pick_nations(const SeasonChain *c, uint32_t id, uint32_t holder, uint32_t *out, int n)
{
    uint32_t pool[2 * CHAIN_CLUBS], clubs = rd32(g_mem, CLUBS), used[2 * CHAIN_CLUBS];
    int32_t count = (int32_t)rd32(g_mem, CLUB_TABLE_COUNT);
    int pn = 0, un = 0;
    memset(out, 0, sizeof out[0] * (size_t)n);
    if (holder) used[un++] = holder;
    for (int32_t i = 0; clubs && i < count && pn < 2 * CHAIN_CLUBS; i++) {
        uint32_t club = clubs + (uint32_t)i * CLUB_ROW;
        if (rd32(g_mem, club + CLUB_CONTINENTAL) == id && club != holder) pool[pn++] = club;
    }
    for (int pass = 0; pass < 2; pass++)                    /* named nations first, then the clubs left (f) */
        for (int ph = c->phases - 1; ph >= 0; ph--)
            for (int k = c->steps[ph] - 1; k >= 0; k--) {
                const ChainStep *s = &c->step[ph][k];
                int at = season_chain_list_at(c, ph, k), end = at + s->fresh;
                for (int i = 0; i < s->srcs; i++) {
                    const ChainSrc *x = &s->src[i];
                    if (x->kind != 'n') continue;
                    uint32_t nation = season_chain_nation(x->nation);
                    for (int j = 0; j < x->count && at < end && at < n; j++, at++) {
                        if (pass || !nation) continue;
                        uint32_t best = 0;
                        for (int p = 0; p < pn; p++)
                            if (club_nation(pool[p]) == nation && !listed(used, un, pool[p]) &&
                                (!best || league_before(pool[p], best)))
                                best = pool[p];
                        if (!best) best = next_free_club(nation, id, used, un);
                        if (best && un < 2 * CHAIN_CLUBS) out[at] = used[un++] = best;
                    }
                }
                if (pass)
                    for (int p = 0; p < pn && at < end && at < n; p++)
                        if (!listed(used, un, pool[p])) out[at++] = used[un++] = pool[p];
            }
    return n;
}

static int pick_liber_qual(const ClubCup *k, uint32_t obj, int year, uint32_t *out, int n)
{
    uint32_t rec = rd32(g_mem, obj + RECORD_AT);
    const SeasonChain *c = season_chain(k->def->file, season_rule_year(year));
    return c ? pick_nations(c, rd32(g_mem, rec), 0, out, n) : 0;
}

/* The qualifying is played from the Pre-Libertadores of 2002 on; a game with changing rules off plays it when its
 * start season has one of the editions from 2005 on. */
static int liber_qual_held(const SeasonCompDef *d, int season)
{
    (void)d;
    return season >= (season_changing_rules() ? 2002 : 2005);
}

/* The clubs with the Sudamericana's mark (club +0x1db = its record id), in club table order. */
/* The holders of the first edition of a game, for the databases whose history has no row of the Sudamericana (the
 * winner of the year before, the pages of the editions of 2004 to 2015): the club of the nation with the highest
 * reputation whose long or short name starts with the text ("?" any letter). */
static uint32_t holder_by_name(int year)
{
    static const struct { int year; const char *nation, *name[2]; } holders[] = {
        {2005, "ARG", {"Boca Juniors", "Boca"}}, {2006, "ARG", {"Boca Juniors", "Boca"}},
        {2008, "ARG", {"Arsenal de Sarand", "Arsenal"}}, {2009, "BRA", {"Sport Club Internacional", "Internacional"}},
        {2010, "ECU", {"Liga Deportiva Universitaria de Quito", "LDU"}}, {2011, "ARG", {"Independiente", "Independiente"}},
        {2012, "CHI", {"Universidad de Chile", "U. de Chile"}}, {2013, "BRA", {"S?o Paulo", "S?o Paulo"}},
        {2014, "ARG", {"Lan?s", "Lan?s"}}, {2015, "ARG", {"River Plate", "River"}},
        {2016, "COL", {"Independiente Santa F", "Santa F"}}};
    for (size_t h = 0; h < sizeof holders / sizeof holders[0]; h++) {
        if (holders[h].year != year) continue;
        uint32_t nation = season_chain_nation(holders[h].nation), clubs = rd32(g_mem, CLUBS), best = 0;
        int32_t count = (int32_t)rd32(g_mem, CLUB_TABLE_COUNT) - 2 * (int32_t)rd32(g_mem, 0xae2350u);
        for (int32_t i = 0; clubs && nation && i < count; i++) {
            uint32_t c = clubs + (uint32_t)i * CLUB_ROW;
            int hit = 0;
            if (rd32(g_mem, c + 0x53) != nation) continue;
            for (int k = 0; k < 2; k++)
                for (int at = 4; at <= 0x38; at += 0x34) {      /* long name +4, short name +0x38 */
                    const char *n = win_str(c + (uint32_t)at), *p = holders[h].name[k];
                    while (*p && *n && (*p == '?' || *p == *n)) p++, n++;
                    hit |= !*p;
                }
            if (hit && (!best || (int16_t)rd16(g_mem, c + 0x80) > (int16_t)rd16(g_mem, best + 0x80))) best = c;
        }
        return best;
    }
    return 0;
}

static uint32_t chain_holder(uint32_t rec, int year)
{
    uint32_t c = rec ? history_club(rec, year - 1, year - 1, 0) : 0;
    return c ? c : holder_by_name(year);
}

static int pick_sudamericana(const ClubCup *k, uint32_t obj, int year, uint32_t *out, int n)
{
    uint32_t rec = season_comps_record(k->def->record), clubs = rd32(g_mem, CLUBS);
    int32_t count = (int32_t)rd32(g_mem, CLUB_TABLE_COUNT);
    const SeasonChain *c = season_chain(k->def->file, season_rule_year(year));
    if (c && rec) return pick_nations(c, rd32(g_mem, rec), chain_holder(rd32(g_mem, obj + RECORD_AT), year), out, n);
    int m = 0;
    for (int32_t i = 0; rec && clubs && i < count && m < n; i++) {
        uint32_t c2 = clubs + (uint32_t)i * CLUB_ROW;
        if (rd32(g_mem, c2 + CLUB_CONTINENTAL) == rd32(g_mem, rec)) out[m++] = c2;
    }
    while (m < n) {                                             /* no marks yet (before the first seeding) */
        uint32_t c2 = season_comps_top_club(CONT_SOUTH_AMERICA, out, m);
        if (!c2) break;
        out[m++] = c2;
    }
    return m;
}

/* The club count of the edition of the object's year (the table), or 2. */
static int club_count(const ClubCup *k, int year)
{
    Edition e;
    const SeasonChain *c = season_comps_on() ? season_chain(k->def->file, season_rule_year(year)) : NULL;
    int n = c ? season_chain_list(c) : edition(k, year, &e) ? e.clubs : 2;
    return n < 2 ? 2 : n > MAX_CLUBS ? MAX_CLUBS : n;
}

/* The places of the Copa Libertadores, its qualifying and the Sudamericana for tests/seasons/conmebol_places_check.py, only
 * with RECOMP_RULES_REPORT (season_shape_on): the place's nation ("any": a place of no nation, "none": a club that a net
 * took), the club and its nation. */
static void place_log(const char *cup, int year, uint32_t nation, const char *other, uint32_t club)
{
    if (!season_shape_on()) return;
    uint32_t of = club_nation(club);
    fprintf(stderr, "recomp: conmebol place: %s %d [%.50s] %.50s [%.50s]\n", cup, year, nation ? win_str(nation + 4) : other,
            club ? win_str(club + 4) : "empty", of ? win_str(of + 4) : "-");
    /* A club outside the leagues of a nation that is in the game (+0x11c) has no place by them. */
    if (nation && of == nation && g_mem[nation + 0x11cu] && !rd32(g_mem, club + 0x57u))
        fprintf(stderr, "recomp: conmebol no division: %s %d %.50s\n", cup, year, win_str(club + 4));
}

/* The nation record of a nation id. */
static uint32_t nation_by_id(uint32_t id)
{
    uint32_t base = rd32(g_mem, NATIONS_BASE);
    return base && (int32_t)id >= 0 ? base + id * 0x122u : 0;
}

/* The places of a chain's list that its nations give. */
static void list_log(const ClubCup *k, int year, const uint32_t *out, int n)
{
    const SeasonChain *c = season_chain(k->def->file, season_rule_year(year));
    if (!c || (k != &cups[0] && k != LIBER_QUAL)) return;
    for (int ph = 0; ph < c->phases; ph++)
        for (int q = 0; q < c->steps[ph]; q++) {
            int at = season_chain_list_at(c, ph, q);
            for (int i = 0; i < c->step[ph][q].srcs; i++) {
                const ChainSrc *x = &c->step[ph][q].src[i];
                for (int j = 0; x->kind == 'n' && j < x->count && at < n; j++, at++)
                    place_log(k->def->file, year, season_chain_nation(x->nation), x->nation, out[at]);
            }
        }
}

/* Fills the object's club list: a new list of n clubs at a new pick, the same n at a repick. */
static int fill_clubs(const ClubCup *k, uint32_t obj, int again)
{
    int year = (int16_t)rd16(g_mem, obj + YEAR_AT);
    int n = again ? (int16_t)rd16(g_mem, obj + CLUB_COUNT_AT) : club_count(k, year);
    if (n < 2 || n > MAX_CLUBS) return 0;
    uint32_t out[MAX_CLUBS] = {0};
    int m = k->pick(k, obj, year, out, n);
    if (rt_unwinding) return 0;
    /* A place of a chain's list with no club of its nation stays empty (L28): never a club of another nation (S11). */
    for (int i = 0; i < m && season_chain(k->def->file, season_rule_year(year)); i++)
        if (!out[i])
            fprintf(stderr, "recomp: club cup %s %d: place %d stays empty (no club of its nation, L28)\n", k->def->file, year, i);
    /* Net (guard review row A27): the pickers give the edition's count from the clubs of the data, in every tested
     * database (club_cups_check.py 2002-on, 2010-on, 2016-on, 2024-on: no short pick). Only a database with fewer
     * clubs of a continent than the edition needs can reach the fill below, which takes the clubs of the highest
     * reputation of South America, then Europe; the log names such a pick. */
    if (m < n)
        fprintf(stderr, "recomp: club cup %s %d: the pick gave %d of %d clubs, the net fills the rest\n",
                k->def->file, year, m, n);
    for (uint32_t cont = CONT_SOUTH_AMERICA; m < n;) {         /* never fewer clubs than the tree holds */
        uint32_t c = season_comps_top_club(cont, out, m);
        if (!c) { if (cont == CONT_EUROPE) break; cont = CONT_EUROPE; continue; }
        out[m++] = c;
    }
    if (m < n) return 0;
    uint32_t list = again ? rd32(g_mem, obj + CLUB_LIST_AT) : game_new(6u * (uint32_t)n);
    if (!list) return 0;
    for (int i = 0; i < n; i++) {
        uint32_t e = list + 6u * (uint32_t)i;
        wr32(g_mem, e, out[i]);
        if (!again) g_mem[e + 4] = 0, g_mem[e + 5] = 0;        /* as 0x92bd66..0x92bd92 */
    }
    if (!again) {
        wr16(g_mem, obj + CLUB_COUNT_AT, (uint16_t)n);
        wr32(g_mem, obj + CLUB_LIST_AT, list);
    }
    list_log(k, year, out, n);
    fprintf(stderr, "recomp: club cup %s %d: %s %d clubs\n", k->def->file, year, again ? "picked again" : "picked", n);
    return 1;
}

/* ---- Wraps ---- */

void o_0092b8b0(void);
void o_0092b770(void);

/* Item 219 (season_liber_guest.c): in the original's Intercontinental Cup ([0xadadfc] entry [0x9cf6e4]),
 * pick_qualifiers puts place 0 of the latest Libertadores row into place 1 of the club list (0x92bba4, 0x92bc8f).
 * When that club is a guest, place 1 of the row takes it if it is a CONMEBOL club and not the UEFA side, else the
 * South American club of the highest reputation. */
static void liber_guest_qualifier(uint32_t obj)
{
    uint32_t objects = rd32(g_mem, 0xadadfcu);
    int32_t id = (int32_t)rd32(g_mem, 0x9cf6e4u);
    if (!season_liber_rule_on() || !objects || id < 0 || rd32(g_mem, objects + 4u * (uint32_t)id) != obj) return;
    uint32_t list = rd32(g_mem, obj + CLUB_LIST_AT), rec = record_of_key(KEY_LIBERTADORES);
    if (!list || (int16_t)rd16(g_mem, obj + CLUB_COUNT_AT) < 2 || (int16_t)rd16(g_mem, obj + YEAR_AT) >= NEVER)
        return;                                                 /* no edition: the cup waits (season_kind_club_world.c) */
    uint32_t guest = rd32(g_mem, list + 6u), uefa = rd32(g_mem, list);
    if (!season_liber_guest(guest) || guest != season_liber_latest(rec, 0)) return;
    uint32_t c = season_liber_latest(rec, 1);
    if (!season_liber_conmebol(c) || c == uefa) c = season_comps_top_club(CONT_SOUTH_AMERICA, &uefa, 1);
    if (c) wr32(g_mem, list + 6u, c);
    season_liber_guest_log("Intercontinental Cup", (int16_t)rd16(g_mem, obj + YEAR_AT), guest, c);
}

/* World_Club_Cup::pick_clubs (this), returns >= 0 on success (0x92b543). */
RT_WRAP(0092b8b0, world_club_cup_pick)
{
    const ClubCup *k = cup_of_object(cpu.ecx);
    if (!k) {
        uint32_t obj = cpu.ecx;
        o_0092b8b0();
        if (!rt_unwinding) liber_guest_qualifier(obj);
        return;
    }
    uint32_t obj = cpu.ecx;
    int ok = fill_clubs(k, obj, 0);
    if (rt_unwinding) return;
    rt_ret_cdecl(ok ? 1u : 0xffffffffu);
}

/* The note of the format-row check, in the season of the rules row. The Libertadores qualifying has no rows: its note
 * is the Libertadores' of the edition. The row of 2016/17 holds two editions of the Sudamericana: both forms. */
static void chain_note(const ClubCup *k, uint32_t obj, const char *form)
{
    int y = season_rule_year((int16_t)rd16(g_mem, obj + YEAR_AT));
    if (k == LIBER_QUAL) {
        uint32_t objects = rd32(g_mem, 0xadadfcu);
        int32_t id = (int32_t)rd32(g_mem, KEY_LIBERTADORES);
        uint32_t lib = objects && id >= 0 ? rd32(g_mem, objects + 4u * (uint32_t)id) : 0;
        if (lib) season_shape_form(lib, y == 2002 ? 2002 : y - 1, form);
    } else {
        /* The season of the row: ACL Two its own year; the Sudamericana of 2002 to 2016 (July to December) its year,
         * from 2017 (February on) the year before. Rows with an unknown text (2027/28) too. */
        int season = k == &cups[0] && y >= 2017 ? y - 1 : y;
        char both[2 * CHAIN_FORM_MAX], old[CHAIN_FORM_MAX];
        const char *first = k == &cups[0] && y == 2017 ? season_shape_form_of(obj, 2016) : "";
        snprintf(old, sizeof old, "%.*s", (int)strcspn(first, ";"), first);     /* a second set-up of 2017 keeps it */
        first = old;
        snprintf(both, sizeof both, "%s%s%s", first, *first ? ";" : "", form);
        season_shape_form(obj, season, both);
    }
}

static void chain_shape(const ClubCup *k, uint32_t obj, const SeasonChain *c)
{
    char form[CHAIN_FORM_MAX];
    if (!c) return;
    season_chain_form(c, form, sizeof form);
    chain_note(k, obj, form);
}

void season_chain_note(uint32_t cup, const char *text)
{
    const ClubCup *k = cup_of_object(cup);
    if (k) chain_note(k, cup, text);
    else season_shape_form(cup, season_chain_year(cup), text);
}

/* World_Club_Cup::create_schedule (char stage, short *rounds, short *code, int *is_league), ret 0x10. */
RT_WRAP(0092b770, world_club_cup_schedule)
{
    const ClubCup *k = in_original ? NULL : cup_of_object(cpu.ecx);
    if (!k) { o_0092b770(); return; }
    uint32_t obj = cpu.ecx, rounds_at = rt_arg(1), code_at = rt_arg(2), league_at = rt_arg(3);
    int rounds = 0;
    uint32_t table = round_table(k, obj, &rounds);
    if (rt_unwinding) return;
    if (!table) {                                               /* the original's one round */
        o_0092b770();
        return;
    }
    wr16(g_mem, rounds_at, (uint16_t)rounds);
    wr16(g_mem, code_at, 0);
    if (league_at) wr32(g_mem, league_at, 0);
    /* 0.7.4 slice 27: a set-up of the season's rounds (stage -1 with the cup's own count, Cup::set_up_rounds 0x4c15f0)
     * gives the stages of the chain; the format-row check notes its form. */
    if ((rt_arg(0) & 0xffu) == 0xffu && rounds_at == obj + ROUND_COUNT_AT) {
        Cpu saved = cpu;
        const SeasonChain *c = season_chain_for(obj, k->def->file);
        season_chain_set_up(obj, c, 0);
        if (rt_unwinding) return;
        chain_shape(k, obj, c);
        cpu = saved;
    }
    rt_ret_stdcall(table, 4);
}

/* ---- 0.7.4 slice 27: the chains ---- */

/* Starts the next edition of a cup on its own day, 25 days before its first match: the AFC Champions League and ACL
 * Two, whose entry starts on 28 August (season_change_late_start). */
#define CHAIN_START_BEFORE 25

static int chain_next_year(uint32_t obj, const char *file)
{
    int y = (int16_t)rd16(g_mem, obj + YEAR_AT) + 1;
    if (!season_chain_on()) return 0;
    if (!season_changing_rules()) return season_chain(file, season_start_year()) ? y : 0;
    for (int i = 0; i < 3; i++)
        if (season_chain(file, y + i)) return y + i;
    return 0;
}

void season_chain_start(uint32_t obj, const char *file)
{
    int next = chain_next_year(obj, file);
    if (!next || season_chain_today() < season_chain_first_day(file, next) - CHAIN_START_BEFORE) return;
    int was = (int16_t)rd16(g_mem, obj + YEAR_AT);
    if (season_change_late_start(obj))
        fprintf(stderr, "recomp: club chain: %s starts its edition of %d after %d\n", file, (int16_t)rd16(g_mem, obj + YEAR_AT),
                was);
}

/* 1 when the pass must not start the next edition yet. */
int season_chain_waits(uint32_t obj, const char *file)
{
    int next = chain_next_year(obj, file);
    return next && season_chain_today() < season_chain_first_day(file, next) - CHAIN_START_BEFORE;
}

/* The Libertadores qualifying is over: its winners get the Libertadores mark (club +0x1db, which collect_entrants
 * 0x4c3f40 reads on the day of the group draw), its losers none. */
static void liber_qual_results(uint32_t obj)
{
    const SeasonChain *c = season_chain_playing(obj, LIBER_QUAL->def->file);
    uint32_t last = season_chain_last(obj, c), win[CHAIN_CLUBS], lib = rd32(g_mem, KEY_LIBERTADORES);
    uint32_t mark = rd32(g_mem, rd32(g_mem, obj + RECORD_AT));
    if (!last || c->step[c->phases - 1][0].kind != 'K') return;
    if (!season_chain_decided(obj, c, c->phases - 1)) return;
    int n = season_chain_through(obj, c, c->phases - 1, 1, win, CHAIN_CLUBS), moved = 0;     /* 0: no club (L28) */
    for (int i = 0; i < n; i++)
        if (win[i] && rd32(g_mem, win[i] + CLUB_CONTINENTAL) != lib) {
            wr32(g_mem, win[i] + CLUB_CONTINENTAL, lib);
            g_mem[win[i] + CLUB_ROUND] = 2;
            moved++;
            fprintf(stderr, "recomp: libertadores qualifying %d: %.50s enters the groups\n", (int16_t)rd16(g_mem, obj + YEAR_AT),
                    win_str(win[i] + 4));
        }
    if (!moved) return;
    uint32_t clubs = rd32(g_mem, CLUBS);
    int32_t count = (int32_t)rd32(g_mem, CLUB_TABLE_COUNT);
    for (int32_t i = 0; clubs && i < count; i++) {
        uint32_t club = clubs + (uint32_t)i * CLUB_ROW;
        if (rd32(g_mem, club + CLUB_CONTINENTAL) == mark) wr32(g_mem, club + CLUB_CONTINENTAL, 0xffffffffu);
    }
}

/* The third places of the Libertadores groups. Conmebol_Liber (League base, vtable 0x968bf4): group A is the object
 * itself, groups B to H are the League_Stage objects in stage slots 0 to 6 (+0xc), the knockout is slot 7
 * (create_group_stage 0x4c3b10, create_knockout_stage 0x4c3d10). Its groups are complete once +0x30 is 7
 * (advance_stage 0x4c3a80 calls 0x4c3d10 at 7, 0x4c3aff) and the knockout exists (slot 7, 0x4c3e9e).
 * League::get_table_row 0x6826d0 (thiscall (index), ret 4) gives row i of a table, the club at +0; the tables are in
 * order, as create_knockout_stage reads places 0 and 1 of each (0x4c3ddd..0x4c3e23). */
static int liber_thirds(uint32_t cup, uint32_t *out, int max)
{
    uint32_t objects = rd32(g_mem, 0xadadfcu);
    int32_t id = (int32_t)rd32(g_mem, KEY_LIBERTADORES);
    uint32_t lib = objects && id >= 0 ? rd32(g_mem, objects + 4u * (uint32_t)id) : 0;
    if (!lib || (int16_t)rd16(g_mem, lib + YEAR_AT) != (int16_t)rd16(g_mem, cup + YEAR_AT) ||
        (int32_t)rd32(g_mem, lib + 0x30) < 7 || !rd32(g_mem, lib + 0xc) || !rd32(g_mem, rd32(g_mem, lib + 0xc) + 0x1c))
        return 0;
    int m = 0;
    double score[8];
    for (int grp = 0; grp < 8 && m < max; grp++) {
        uint32_t league = grp == 0 ? lib : rd32(g_mem, rd32(g_mem, lib + 0xc) + 4u * (uint32_t)(grp - 1));
        if (!league || (int16_t)rd16(g_mem, league + CLUB_COUNT_AT) < 3) continue;
        uint32_t a[1] = {2};
        uint32_t row = call_this(0x6826d0u, league, 1, a);
        if (rt_unwinding) return 0;
        if (!row || !rd32(g_mem, row)) continue;
        out[m] = rd32(g_mem, row);
        score[m++] = season_chain_row_score(league, row);
    }
    for (int i = 1; i < m; i++)                                 /* the best first (seeds 17 to 24 from 2023) */
        for (int j = i; j > 0 && score[j] > score[j - 1]; j--) {
            uint32_t c = out[j];
            double s = score[j];
            out[j] = out[j - 1], out[j - 1] = c;
            score[j] = score[j - 1], score[j - 1] = s;
        }
    return m;
}

int season_chain_outside(uint32_t cup, char kind, uint32_t *out, int max)
{
    int year = (int16_t)rd16(g_mem, cup + YEAR_AT), n = 0;
    if (kind == 'H' && max > 0) {
        uint32_t rec = rd32(g_mem, cup + RECORD_AT);
        /* The Sudamericana: the winner of the year before. The AFC Champions League: the last winner. */
        uint32_t c = is_acl(cup) ? history_club(rec, 0, 9999, 0) : chain_holder(rec, year);
        if (c) out[n++] = c;
    } else if (kind == 'X') {
        n = liber_thirds(cup, out, max);
    } else if (kind == 'Q') {
        uint32_t q = season_comps_object(LIBER_QUAL->def);
        const SeasonChain *c = q ? season_chain_playing(q, LIBER_QUAL->def->file) : NULL;
        uint32_t lost[CHAIN_CLUBS];
        if (!c || (int16_t)rd16(g_mem, q + YEAR_AT) != year) return 0;
        /* All 4 of the last stage, or the best two of them (2017 to 2020). */
        int m = season_chain_losers_ranked(q, c, c->phases - 1, lost, CHAIN_CLUBS);
        for (; n < max && n < m; n++) out[n] = lost[n];
    } else if (kind == 'A') {
        uint32_t acl = acl_object();
        const SeasonChain *c = acl ? season_chain_playing(acl, "asia_club_champ") : NULL;
        /* The losers of every qualifying phase (2024: the preliminary stage and the play-off round). */
        if (c && (int16_t)rd16(g_mem, acl + YEAR_AT) == year)
            for (int ph = 0; ph < c->phases && c->step[ph][0].kind == 'K'; ph++)
                n += season_chain_result(acl, c, ph, 0, out + n, max - n);
    }
    for (int i = 0; i < n; i++)
        fprintf(stderr, "recomp: club chain: %s %d: %.50s joins (source %c)\n", season_change_file(cup), year,
                win_str(out[i] + 4), kind);
    return n;
}

uint32_t season_chain_spare(uint32_t cup, char zone, const uint32_t *skip, int n)
{
    const ClubCup *k = cup_of_object(cup);
    /* 0.7.4 slice 28b (L28): no other club takes a place of the CONCACAF and Oceania cups. */
    (void)zone;
    (void)skip;
    (void)n;
    (void)k;
    return 0;                                               /* slice i1: nor of the AFC and CONMEBOL cups (S11) */
}

/* Slots of the vtable copy: advance_stage (10), honours (12), staff records (17), fate text (18). The classes' own
 * read the cup's one round table; a cup that plays no chain keeps them. */
static void cup_advance(void)
{
    const ClubCup *k = cup_of_object(cpu.ecx);
    const SeasonChain *c = k ? season_chain_playing(cpu.ecx, k->def->file) : NULL;
    if (!c) {
        rt_jump(0x5a8f60u);
        return;
    }
    season_chain_advance(cpu.ecx, c);
    if (!rt_unwinding) rt_ret_cdecl(0);
}

static void cup_honours(void)
{
    const ClubCup *k = cup_of_object(cpu.ecx);
    const SeasonChain *c = k ? season_chain_playing(cpu.ecx, k->def->file) : NULL;
    uint32_t last = c ? season_chain_last(cpu.ecx, c) : 0;
    /* A chain that stopped (a draw that failed) and one that ends with a group or several ties (the Libertadores qualifying) has no winner. */
    int stopped = k && !c && season_chain_for(cpu.ecx, k->def->file) && (int32_t)rd32(g_mem, cpu.ecx + 0x2c) > 0;
    if (stopped || (c && (!last || c->step[c->phases - 1][0].kind != 'K' || c->step[c->phases - 1][0].all != 1))) {
        rt_ret_cdecl(0);
        return;
    }
    if (!last) {
        rt_jump(0x519a90u);
        return;
    }
    cpu.ecx = last;
    rt_jump(rd32(g_mem, rd32(g_mem, last) + 0x30));
}

/* The Cup's own (0x519890) does its work for a cup with no stages (0x5198a3): the records of the winner (fate 1,
 * 0x86a800) and the runner-up. Every step of a chain is a Cup_Stage of one round whose winners have fate 1, so only the
 * final counts (argument 3, the stage, as 0x40c5b0 reads it). */
int season_chain_staff_records(uint32_t self, const SeasonChain *c)
{
    uint32_t count = rd32(g_mem, self + 0x2c), a[6];
    const ChainStep *last = &c->step[c->phases - 1][0];
    if ((int8_t)(rt_arg(2) & 0xffu) != last->stage || last->kind != 'K' || last->all != 1) {
        rt_ret_stdcall(0, 6);
        return 1;
    }
    for (int i = 0; i < 6; i++) a[i] = rt_arg(i);
    Cpu saved = cpu;
    wr32(g_mem, self + 0x2c, 0);
    uint32_t r = call_this(0x519890u, self, 6, a);
    if (rt_unwinding) return 1;
    wr32(g_mem, self + 0x2c, count);
    cpu = saved;
    rt_ret_stdcall(r, 6);
    return 1;
}

static void cup_staff_records(void)
{
    const ClubCup *k = cup_of_object(cpu.ecx);
    const SeasonChain *c = k ? season_chain_playing(cpu.ecx, k->def->file) : NULL;
    if (c && season_chain_staff_records(cpu.ecx, c)) return;
    rt_jump(0x519890u);
}

static void cup_fate_text(void)
{
    const ClubCup *k = cup_of_object(cpu.ecx);
    if (k && season_chain_playing(cpu.ecx, k->def->file)) {
        rt_jump(0x48c6d0u);
        return;
    }
    rt_jump(rd32(g_mem, CUP_VTABLE + 0x48u));
}

/* update_for_date of the vtable copy (slot 5, Cup::update_for_date 0x51f890, thiscall (Date *today, int), ret 8):
 * on the day before the first draw the picker runs again, then the Cup's own update. */
static void cup_update(void)
{
    uint32_t obj = cpu.ecx, today = rt_arg(0);
    const ClubCup *k = cup_of_object(obj);
    uint32_t table = rd32(g_mem, obj + ROUNDS_AT);
    if (k) {
        Cpu saved = cpu;
        if (k == &cups[4]) season_chain_start(obj, k->def->file);
        if (k == LIBER_QUAL && !rt_unwinding) liber_qual_results(obj);
        if (rt_unwinding) return;
        cpu = saved;
        table = rd32(g_mem, obj + ROUNDS_AT);
    }
    if (k && table && (int16_t)rd16(g_mem, obj + ROUND_COUNT_AT) > 0) {
        int year = (int16_t)rd16(g_mem, obj + YEAR_AT);
        int draw = (int16_t)rd16(g_mem, table) - 1, dyear = year + (int8_t)g_mem[table + 2];
        if (draw < 0) { dyear--; draw += 365 + is_leap(dyear); }
        /* A chain draws its first phase up to 10 days before its first match (season_chain_advance): its clubs are
         * picked again on the day 12 days before. */
        if (season_chain_playing(obj, k->def->file)) {
            int m, d;
            season_from_abs_day(season_chain_first_day(k->def->file, year) - 12, &dyear, &m, &d);
            draw = day_of_year(d, m, dyear);
        }
        if ((int16_t)rd16(g_mem, today) == draw && (int16_t)rd16(g_mem, today + 2) == dyear) {
            Cpu saved = cpu;
            fill_clubs(k, obj, 1);
            if (rt_unwinding) return;
            cpu = saved;
        }
    }
    rt_jump(0x51f890u);
}

/* ---- The object ---- */


static uint32_t make_cup(const SeasonCompDef *d, uint32_t rec, int year, int loading)
{
    uint32_t size[1] = {CUP_SIZE};
    uint32_t obj = call_cdecl(0x944cf1u, 1, size);
    if (rt_unwinding || !obj) return 0;
    /* 0.7.4 slice 27: the first edition whose chain starts after the game does (an edition under way at the start is
     * not played). The object is made on the run to the start date, so the day counts from 1 July. */
    if (!loading && season_chain_is_file(d->file)) {
        long today = season_chain_today(), start = season_abs_day(season_start_year(), 7, 1);
        if (season_change_is_creating() && today < start) today = start;
        int y = season_changing_rules() ? year : season_start_year();
        for (int i = 0; i < 4; i++) {
            const SeasonChain *c = season_chain(d->file, season_changing_rules() ? year + i : y);
            if (!c || season_chain_abs(&c->step[0][0].day[0], year + i) < today - (d->entry == 6 ? 60 : 0)) continue;
            year += i;
            break;
        }
    }
    uint32_t args[2] = {(uint32_t)year, rec};
    call_this(0x92b4b0u, obj, 2, args);                         /* it picks and builds its rounds (wraps above) */
    if (rt_unwinding) return 0;
    uint32_t vt = season_comps_vtable(d, CUP_VTABLE, 40);
    if (vt) {
        season_comps_set_slot(vt, 5, "club_cup_update", cup_update);
        season_comps_set_slot(vt, 10, "club_cup_advance", cup_advance);
        season_comps_set_slot(vt, 12, "club_cup_honours", cup_honours);
        season_comps_set_slot(vt, 17, "club_cup_staff_records", cup_staff_records);
        season_comps_set_slot(vt, 18, "club_cup_fate_text", cup_fate_text);
        wr32(g_mem, obj, vt);
    }
    return obj;
}

/* ---- The Sudamericana places: the CONMEBOL seeding ---- */

void o_004c6430(void);

/* Conmebol_Seeding::assign_libertadores_places (this, list, count), ret 8. After the original, while the sorted list
 * of the seeding lives (it is freed at 0x4c6267), the Sudamericana places: the first clubs of each nation that hold
 * no place (pick_club_by_position 0x4c6730 (list, count, nation id, 1, 1, 0), ret 0x18, as 0x4c66cc..0x4c66d7). The
 * seeding rows: 10 bytes at the object, +0 the nation id, count +0x6e (0x4c6154). */
/* The places of a nation in the "places:" list of a row's text ("places: ARG 6+1, BRA 7+1": 6), or -1. The code
 * may stand earlier in the text with another meaning ("all but ARG and BRA"). */
static int row_places(const char *t, const char *code)
{
    /* "ARG 5 (holder Boca Juniors included)" (the Libertadores of 2002, 2004 and 2006) is "4+1" in the words of the other
     * rows: the nation's own places are one fewer. */
    const char *list = t ? strstr(t, "places:") : NULL;
    const char *p = list ? strstr(list, code) : NULL;
    size_t n = strlen(code);
    if (!p || p[n] != ' ' || p[n + 1] < '0' || p[n + 1] > '9') return -1;
    int places = atoi(p + n + 1);
    while (*p && *p != ',' && *p != ';' && *p != '(') p++;
    const char *in = strncmp(p, "(holder", 7) ? NULL : strstr(p, "included");
    return places - (in && in < p + strcspn(p, ")"));
}

/* ---- Step L1: the Libertadores places by nation (docs/research/2026-10-19-club-cups.md section 6) ---- */

#define SEEDING_ROWS 0x6eu              /* byte: the count of 10-byte rows (0x4c6154) */
#define LIBERTADORES_PLACES 31          /* the original's sum: 4 + 4 + 1 + 1 + 7 x 3 (0x4c60f4..0x4c6176) */
#define LIBERTADORES_CLUBS 32           /* collect_entrants 0x4c3f40 takes exactly 32 (0x4c3f51, box at 0x4c3fe2) */

static int is_key(uint32_t id, uint32_t key) { return id == rd32(g_mem, key); }

/* The row of the Libertadores edition of calendar year y: it starts in January or February y, so in season y - 1
 * (the season of its first match, Q276); with changing rules off the start season's row (Q232). */
static const SeasonRule *libertadores_row(int y)
{
    /* The latest row with a "places:" text (every table row has one; after the table the last row's, slice 9a). */
    return season_club_places_row("libertadores", season_changing_rules() ? y - 1 : season_start_year());
}

/* 0.7.4 slice 27 (C26): the qualifying of the edition of year y: its clubs, and the places of the groups that it
 * gives (the rest of 32 enters the groups directly). 0 when the edition has none or the game has no object for it. */
static int liber_qual(int y, int *places)
{
    *places = 0;
    if (!season_comps_object(LIBER_QUAL->def) || season_rule_year(y) < 2005) return 0;
    const SeasonChain *c = season_chain(LIBER_QUAL->def->file, season_rule_year(y));
    if (!c) return 0;
    *places = c->step[c->phases - 1][0].all;
    return season_chain_list(c);
}

/* Before the original: byte +8 of each seeding row (read at 0x4c66b7) from the row's places ("ARG 6+1, BRA 7+1":
 * the "+1" is the holder, which the original places first, 0x4c6458). With a qualifying, the bytes hold the clubs
 * that enter the groups: from 2005 to 2016 Argentina and Brazil have one club in it, every other nation (Mexico
 * too) one of three, and the holder's nation a second one (the holder takes a group place of its nation); from 2017 Argentina one, Brazil two and every other nation two of four (the pages of the
 * editions). Before: Mexico 1 place, the other nations share the rest of 31 in row order. Mexico left after 2015/16.
 * The edition of 2003: Mexico and Venezuela have the two places of the Pre-Libertadores only. */
static int liber_pre(int y);

/* The nation id of the holder of the Libertadores (the latest row of its history, as the original reads it), or
 * 0xffffffff. */
static uint32_t liber_holder_nation(void)
{
    uint32_t c = history_club(record_of_key(KEY_LIBERTADORES), 0, 9999, 0), nation = c ? rd32(g_mem, c + 0x53) : 0;
    return nation ? rd32(g_mem, nation) : 0xffffffffu;
}

static void libertadores_places(uint32_t seeding, int y)
{
    const SeasonRule *r = libertadores_row(y);
    if (!r) return;
    int arg = row_places(r->format_text, "ARG"), bra = row_places(r->format_text, "BRA"), given = 0;
    if (arg < 0 || bra < 0) return;
    int qual = liber_qual(y, &given), pre = liber_pre(y), late = season_rule_year(y) >= 2017;
    int rows = (int8_t)g_mem[seeding + SEEDING_ROWS], others = 0, mexico = r->season <= 2015;
    uint32_t ven = season_chain_nation("VEN"), held = qual && !late ? liber_holder_nation() : 0xffffffffu;
    for (int i = 0; i < rows && i < 11; i++) {
        uint32_t id = rd32(g_mem, seeding + 10u * (uint32_t)i);
        if (pre && ven && id == rd32(g_mem, ven)) continue;
        if (!is_key(id, KEY_MEXICO) && !is_key(id, KEY_ARGENTINA) && !is_key(id, KEY_BRAZIL)) others++;
    }
    if (pre) mexico = 0;
    int rest = LIBERTADORES_PLACES - arg - bra - mexico - (pre ? 2 : 0), k = 0;
    for (int i = 0; i < rows && i < 11; i++) {
        uint32_t id = rd32(g_mem, seeding + 10u * (uint32_t)i);
        int places;
        if (is_key(id, KEY_ARGENTINA)) places = qual ? arg - 1 : arg;
        else if (is_key(id, KEY_BRAZIL)) places = qual ? bra - (late ? 2 : 1) : bra;
        else if (is_key(id, KEY_MEXICO)) places = qual && mexico ? 2 : mexico;
        else if (pre && ven && id == rd32(g_mem, ven)) places = 0;
        else if (qual) places = 2;
        else places = others ? rest / others + (k++ < rest % others) : 0;
        if (id == held) places--;                               /* the holder has one of the nation's group places */
        g_mem[seeding + 10u * (uint32_t)i + 8] = (uint8_t)(places < 0 ? 0 : places);
    }
}

static int marked_count(uint32_t id)
{
    uint32_t clubs = rd32(g_mem, CLUBS);
    int32_t count = (int32_t)rd32(g_mem, CLUB_TABLE_COUNT);
    int n = 0;
    for (int32_t i = 0; clubs && i < count; i++)
        if (rd32(g_mem, clubs + (uint32_t)i * CLUB_ROW + CLUB_CONTINENTAL) == id) n++;
    return n;
}

/* The clubs of the Pre-Libertadores of the year before (the edition of 2003) that enter the groups: the first two of
 * its group. 1 when the edition has one that was played. */
static int liber_pre(int y)
{
    uint32_t q = season_comps_object(LIBER_QUAL->def);
    if (y != 2003 || !q || !season_changing_rules() || (int16_t)rd16(g_mem, q + YEAR_AT) != y - 1) return 0;
    const SeasonChain *c = season_chain_playing(q, LIBER_QUAL->def->file);
    return c && season_chain_last(q, c) ? 1 : 0;
}

/* S11: the next club of a nation (its id) that has no place, when the seeding's own list has none left: the clubs of the
 * nation in the database come before a club of another nation. */
static uint32_t unmarked_club(uint32_t nation_id, uint32_t id)
{
    uint32_t nation = nation_by_id(nation_id);
    uint32_t skip[4 * CHAIN_CLUBS];
    int n = 0;
    while (nation && n < 4 * CHAIN_CLUBS) {
        uint32_t c = next_league_club(nation, skip, n);
        if (!c) c = nation_club(nation, skip, n);
        if (!c) return 0;
        if (free_mark(c, 0xffffffffu) && rd32(g_mem, c + CLUB_CONTINENTAL) != id) return c;
        skip[n++] = c;
    }
    return 0;
}

/* Marks the next clubs of a nation that hold no place, at most n, with the record id. */
static int mark_next(uint32_t seeding, uint32_t list, uint32_t count, uint32_t nation, int n, uint32_t id)
{
    int m = 0;
    for (int i = 0; i < n; i++) {
        uint32_t a[6] = {list, count, nation, 1, 1, 0};
        uint32_t club = call_this(0x4c6730u, seeding, 6, a);
        if (rt_unwinding) return m;
        if (!club || (int32_t)rd32(g_mem, club + CLUB_CONTINENTAL) != -1) club = season_rules_count() ? unmarked_club(nation, id) : 0;    /* S11 */
        if (!club) return m;
        wr32(g_mem, club + CLUB_CONTINENTAL, id);
        g_mem[club + CLUB_ROUND] = 2;                           /* as the nation places, 0x4c66ef */
        m++;
    }
    return m;
}

/* The marked clubs of a nation, without the holders (their places are no nation's). */
static int marked_of(uint32_t id, uint32_t nation_id, const uint32_t *holders, int hn)
{
    uint32_t clubs = rd32(g_mem, CLUBS), nation = nation_by_id(nation_id);
    int32_t count = (int32_t)rd32(g_mem, CLUB_TABLE_COUNT);
    int n = 0;
    for (int32_t i = 0; clubs && i < count; i++) {
        uint32_t c = clubs + (uint32_t)i * CLUB_ROW;
        if (rd32(g_mem, c + CLUB_CONTINENTAL) == id && club_nation(c) == nation && !listed(holders, hn, c)) n++;
    }
    return n;
}

/* The clubs whose place is no nation's: the holder, from 2017 the Sudamericana holder (*holders 2), in 2003 the clubs of
 * the Pre-Libertadores. out holds at most 4; 0 for a club that is not known. */
static int liber_special(int y, int qual, uint32_t *out, int *holders)
{
    int n = 0;
    out[n++] = history_club(record_of_key(KEY_LIBERTADORES), 0, 9999, 0);
    if (qual && season_rule_year(y) >= 2017) out[n++] = history_club(season_comps_record(cups[0].def->record), y - 1, y - 1, 0);
    *holders = n;
    if (liber_pre(y)) {
        uint32_t q = season_comps_object(LIBER_QUAL->def);
        const SeasonChain *c = season_chain_playing(q, LIBER_QUAL->def->file);
        for (int p = 0; p < 2 && !rt_unwinding; p++) out[n++] = season_chain_table_club(q, &c->step[0][0], 0, p);
    }
    return n;
}

/* The log of the Libertadores places after the seeding: each nation's places (byte +8 of its row), with "empty" for one
 * that no club of the nation took, and a club beyond its nation's places as a place that a net filled ("none"). `spare` is
 * the count of places that have no nation (no holder in the history); they and the special clubs' go by "any". */
static void liber_log(uint32_t seeding, int y, uint32_t id, const int *places, const uint32_t *special, int sn, int spare)
{
    uint32_t clubs = rd32(g_mem, CLUBS);
    int32_t count = (int32_t)rd32(g_mem, CLUB_TABLE_COUNT);
    int rows = (int8_t)g_mem[seeding + SEEDING_ROWS], left[11];
    if (!season_shape_on()) return;
    memcpy(left, places, sizeof left);
    for (int32_t k = 0; clubs && k < count; k++) {
        uint32_t c = clubs + (uint32_t)k * CLUB_ROW;
        if (rd32(g_mem, c + CLUB_CONTINENTAL) != id) continue;
        int at = -1;
        for (int i = 0; i < rows && i < 11; i++)
            if (nation_by_id(rd32(g_mem, seeding + 10u * (uint32_t)i)) == club_nation(c)) at = i;
        if (listed(special, sn, c)) place_log("libertadores", y, 0, "any", c);
        else if (at >= 0 && left[at] > 0) left[at]--, place_log("libertadores", y, club_nation(c), "any", c);
        else place_log("libertadores", y, 0, spare-- > 0 ? "any" : "none", c);
    }
    for (int i = 0; i < rows && i < 11; i++)
        for (; left[i] > 0; left[i]--)
            place_log("libertadores", y, nation_by_id(rd32(g_mem, seeding + 10u * (uint32_t)i)), "any", 0);
}

/* The last of the nation's marked clubs without the clubs of keep, or 0: in the order of the seeding's list (12-byte entries,
 * +0 the club, sorted with 0x905ce0; the original takes a nation's clubs from its first entry on, 0x4c6778..0x4c67c7). A
 * club that is not in the list took its place after those that are. The list and not the clubs' divisions: the seeding
 * clears those of a nation whose byte +0x11c is 0 (0x4c63ca..0x4c63db). */
static uint32_t last_of(uint32_t list, uint32_t count, uint32_t id, uint32_t nation, const uint32_t *keep, int kn)
{
    uint32_t clubs = rd32(g_mem, CLUBS), last = 0;
    int32_t total = (int32_t)rd32(g_mem, CLUB_TABLE_COUNT), far = -1;
    for (int32_t i = 0; clubs && i < total; i++) {
        uint32_t c = clubs + (uint32_t)i * CLUB_ROW;
        if (rd32(g_mem, c + CLUB_CONTINENTAL) != id || club_nation(c) != nation || listed(keep, kn, c)) continue;
        int32_t at = 0, n = (int16_t)count;
        while (at < n && rd32(g_mem, list + 12u * (uint32_t)at) != c) at++;
        if (at > far) far = at, last = c;
    }
    return last;
}

/* The next clubs of the nations in row order, one each, until `want` clubs hold a mark. */
static void top_up(uint32_t seeding, uint32_t list, uint32_t count, uint32_t id, int want)
{
    int n = marked_count(id), rows = (int8_t)g_mem[seeding + SEEDING_ROWS];
    for (int pass = 0; n < want && pass < 8; pass++)
        for (int i = 0; i < rows && i < 11 && n < want; i++) {
            uint32_t nation = rd32(g_mem, seeding + 10u * (uint32_t)i);
            if (is_key(nation, KEY_MEXICO)) continue;
            n += mark_next(seeding, list, count, nation, 1, id);
            if (rt_unwinding) return;
        }
}

/* The records of Brazil's own places, whose winners and runners-up the original takes first (0x4c650d, 0x4c662b). */
#define KEY_BRAZIL_PLACES_1 0x9cf9e8u
#define KEY_BRAZIL_PLACES_2 0x9cf9ecu

/* After the original: exactly 32 places less the places of the qualifying, then the clubs of the qualifying. Each nation's
 * places (byte +8 of its seeding row) are filled from its own clubs: the original leaves a place free when 0x4c6730 gives
 * no club or one with a mark (0x4c66de, 0x4c66e7), and a holder can have taken one of them. A place that has no nation (no
 * holder in the history, no club in a place of the Pre-Libertadores) goes by the seeding rows. With no rules table the bytes are the original's, and the free places go
 * by the rows, as in 0.7.3. */
static void libertadores_top_up(uint32_t seeding, uint32_t list, uint32_t count, int y)
{
    uint32_t id = rd32(g_mem, KEY_LIBERTADORES), special[6];
    int given = 0, qual = liber_qual(y, &given), rows = (int8_t)g_mem[seeding + SEEDING_ROWS];
    int want = LIBERTADORES_CLUBS - given, spare = 0, holders, places[11] = {0}, table = season_rules_count() > 0;
    int sn = liber_special(y, qual, special, &holders);
    if (rt_unwinding) return;
    for (int i = 1; i < sn; i++) {
        if (!special[i] || (int32_t)rd32(g_mem, special[i] + CLUB_CONTINENTAL) != -1) continue;
        wr32(g_mem, special[i] + CLUB_CONTINENTAL, id);
        g_mem[special[i] + CLUB_ROUND] = 2;
        if (i >= holders) fprintf(stderr, "recomp: libertadores %d: %.50s enters from the Pre-Libertadores\n", y, win_str(special[i] + 4));
    }
    for (int i = 0; i < rows && i < 11; i++) {
        uint32_t nation = rd32(g_mem, seeding + 10u * (uint32_t)i);
        places[i] = (int8_t)g_mem[seeding + 10u * (uint32_t)i + 8];
        /* One club that is both holders: its second place goes to the next club of its nation. */
        if (holders == 2 && special[0] && special[0] == special[1] && nation_by_id(nation) == club_nation(special[0])) places[i]++;
        int open = places[i] - marked_of(id, nation, special, sn);
        if (table && open > 0) mark_next(seeding, list, count, nation, open, id);
        if (rt_unwinding) return;
    }
    if (!table) {
        top_up(seeding, list, count, id, want);
    } else {
        for (int i = 0; i < sn; i++) spare += !special[i] || rd32(g_mem, special[i] + CLUB_CONTINENTAL) != id;
        int n = marked_count(id);
        if (n < want) top_up(seeding, list, count, id, n + spare < want ? n + spare : want);
    }
    if (rt_unwinding) return;
    /* Never more than 32 in all (collect_entrants takes the first 32 of the club table): a nation that is over its count
     * gives its last place up. The special clubs and the winners of Brazil's own records keep their places. */
    special[sn] = history_club(record_of_key(KEY_BRAZIL_PLACES_1), 0, 9999, 0);
    special[sn + 1] = history_club(record_of_key(KEY_BRAZIL_PLACES_2), 0, 9999, 0);
    for (int n = marked_count(id); qual && n > want; n--) {
        int at = -1, most = 0;
        for (int i = 0; i < rows && i < 11; i++) {
            int over = marked_of(id, rd32(g_mem, seeding + 10u * (uint32_t)i), special, sn) - places[i];
            if (over > most) most = over, at = i;
        }
        uint32_t last = at < 0 ? 0 : last_of(list, count, id, nation_by_id(rd32(g_mem, seeding + 10u * (uint32_t)at)), special, sn + 2);
        if (!last) {
            fprintf(stderr, "recomp: libertadores %d: %d clubs for %d places, no nation is over its count\n", y, n, want);
            break;
        }
        wr32(g_mem, last + CLUB_CONTINENTAL, 0xffffffffu);
        fprintf(stderr, "recomp: libertadores %d: %.50s gives its place up (one too many)\n", y, win_str(last + 4));
    }
    if (rt_unwinding) return;
    if (qual) {
        uint32_t rec = season_comps_record_of(LIBER_QUAL->def), qid = rec ? rd32(g_mem, rec) : 0;
        uint32_t held = liber_holder_nation();
        for (int i = 0; rec && i < rows && i < 11; i++) {
            uint32_t nation = rd32(g_mem, seeding + 10u * (uint32_t)i);
            int n = season_rule_year(y) < 2017 ? 1 + (nation == held) : is_key(nation, KEY_MEXICO) ? 0 : is_key(nation, KEY_ARGENTINA) ? 1 : 2;
            mark_next(seeding, list, count, nation, n, qid);
            if (rt_unwinding) return;
            for (int m = marked_of(qid, nation, NULL, 0); season_shape_on() && m < n; m++)
                place_log(LIBER_QUAL->def->file, y, nation_by_id(nation), "any", 0);
        }
        if (season_shape_on()) {
            uint32_t clubs = rd32(g_mem, CLUBS);
            for (int32_t i = 0, total = (int32_t)rd32(g_mem, CLUB_TABLE_COUNT); rec && clubs && i < total; i++) {
                uint32_t c = clubs + (uint32_t)i * CLUB_ROW;
                if (rd32(g_mem, c + CLUB_CONTINENTAL) == qid) place_log(LIBER_QUAL->def->file, y, club_nation(c), "any", c);
            }
        }
        if (rt_unwinding) return;
        fprintf(stderr, "recomp: libertadores qualifying %d: %d clubs marked for %d places\n", y, marked_count(qid), given);
    }
    liber_log(seeding, y, id, places, special, sn, spare);
    fprintf(stderr, "recomp: libertadores places: %d clubs\n", marked_count(id));
}

/* The new clubs of a nation (its id) in a chain, by the nation codes of its steps. */
static int chain_places(const SeasonChain *c, uint32_t id)
{
    int n = 0;
    for (int ph = 0; ph < c->phases; ph++)
        for (int s = 0; s < c->steps[ph]; s++)
            for (int i = 0; i < c->step[ph][s].srcs; i++) {
                const ChainSrc *x = &c->step[ph][s].src[i];
                uint32_t nation = x->kind == 'n' ? season_chain_nation(x->nation) : 0;
                if (nation && rd32(g_mem, nation) == id) n += x->count;
            }
    return n;
}

/* The qualifying of this year that was made before the seeding (the first edition of a game: its list is picked again 12
 * days before its first match, on 10 January 2019 before the seeding of that day) takes the clubs that the seeding marked.
 * Not once it can have drawn its first phase (10 days before its first match, season_chain_advance). */
static void liber_qual_again(int y)
{
    uint32_t q = season_comps_object(LIBER_QUAL->def);
    if (!q || (int16_t)rd16(g_mem, q + YEAR_AT) != y || !season_chain_playing(q, LIBER_QUAL->def->file)) return;
    int yy, m, d;
    season_from_abs_day(season_chain_first_day(LIBER_QUAL->def->file, y) - 11, &yy, &m, &d);
    if (yy != y || (int16_t)rd16(g_mem, GAME_DAY) > day_of_year(d, m, yy)) return;
    fill_clubs(LIBER_QUAL, q, 1);
}

RT_WRAP(004c6430, assign_libertadores_places)
{
    uint32_t seeding = cpu.ecx, list = rt_arg(0), count = rt_arg(1);
    int y = (int16_t)rd16(g_mem, GAME_DAY + 2);
    if (season_comps_on()) libertadores_places(seeding, y);
    o_004c6430();
    if (rt_unwinding || !season_comps_on()) return;
    {
        Cpu saved = cpu;
        libertadores_top_up(seeding, list, count, y);
        if (rt_unwinding) return;
        liber_qual_again(y);
        if (rt_unwinding) return;
        cpu = saved;
    }
    const ClubCup *k = &cups[0];
    Edition e;
    uint32_t rec = season_comps_record(k->def->record);
    if (!rec || !edition(k, y, &e)) return;
    Cpu saved = cpu;
    /* The latest row with a "places:" text: the row of year y in the table, after it the last row's (slice 9a). */
    const SeasonRule *r = season_club_places_row(k->def->comp, season_changing_rules() ? y : season_start_year());
    int arg = r ? row_places(r->format_text, "ARG") : -1, bra = r ? row_places(r->format_text, "BRA") : -1;
    int rows = (int8_t)g_mem[seeding + 0x6e], others = 0;
    for (int i = 0; i < rows && i < 11; i++) {
        uint32_t id = rd32(g_mem, seeding + 10u * (uint32_t)i);
        if (id != rd32(g_mem, KEY_MEXICO) && id != rd32(g_mem, KEY_ARGENTINA) && id != rd32(g_mem, KEY_BRAZIL)) others++;
    }
    int rest = e.clubs - (arg > 0 ? arg : 0) - (bra > 0 ? bra : 0);
    const SeasonChain *chain = season_chain(k->def->file, season_rule_year(y));
    int marked = 0;
    for (int round = 0; marked < e.clubs && round < 16; round++)
        for (int i = 0; i < rows && i < 11 && marked < e.clubs; i++) {
            uint32_t id = rd32(g_mem, seeding + 10u * (uint32_t)i);
            int places;
            if (id == rd32(g_mem, KEY_MEXICO)) continue;
            if (id == rd32(g_mem, KEY_ARGENTINA)) places = arg >= 0 ? arg : 4;
            else if (id == rd32(g_mem, KEY_BRAZIL)) places = bra >= 0 ? bra : 4;
            else places = others ? (rest + others - 1) / others : 0;
            if (chain) places = chain_places(chain, id);        /* 0.7.4 slice 27: the nation's places of the form */
            if (round >= places) continue;
            uint32_t a[6] = {list, count, id, 1, 1, 0};
            uint32_t club = call_this(0x4c6730u, seeding, 6, a);
            if (rt_unwinding) return;
            if (!club || (int32_t)rd32(g_mem, club + CLUB_CONTINENTAL) != -1) club = unmarked_club(id, rd32(g_mem, rec));
            if (!club) continue;
            wr32(g_mem, club + CLUB_CONTINENTAL, rd32(g_mem, rec));
            g_mem[club + CLUB_ROUND] = 1;
            marked++;
        }
    cpu = saved;
    fprintf(stderr, "recomp: club cup new_sudamericana %d: %d clubs marked (ARG %d, BRA %d)\n", y, marked, arg, bra);
}

/* ---- The CONCACAF Champions Cup's club count (part 26c; research: the shared notes, counts research section 3) ----
 *
 * Con_Champ (constructor 0x4c0c40, vtable 0x968aa0, Cup base) plays 8 clubs in 3 one-match rounds (round table
 * 0x4c0f00, stage -1 only: 0x4c0f0a; draw 1 August, matches 28 September, 1 and 4 October). The table gives 16
 * (2001/02, 2002/03, 2017/18 to 2022/23), 8 (2003/04 to 2007/08), 24 (2008/09 to 2016/17) and 27 (2023/24 on).
 * The count goes to the constructor's club list and +0x3e (seasons.py sites 0x4c0cc2, 0x4c0cc4), to the picker's
 * +0x3e (0x4c11af) and, for a later edition, to +0x3e before start_new_season, which makes the list of +0x3e clubs
 * (0x4c14de..0x4c14f5) and the round table and tree again (slot 35). The round table wrap gives a knockout with
 * the byes in the first round (plan_rounds). The picker wrap keeps the original's 8 clubs (Mexico, the MLS and US
 * Open Cup winners, Central America, the Caribbean, 0x4c1203..0x4c136b) at the end of the list, where the byes
 * enter, and fills the first places with the North American clubs of the highest reputation. Decisions (club-cups
 * doc): one match a round, 3 days apart, in the original's weeks; 15 clubs (2021/22) play as 16; the group
 * seasons play as a knockout of the same count. */

#define CON_CHAMP_VTABLE 0x968aa0u
#define CON_CHAMP_ORIGINAL 8

static int concacaf_count(int year)
{
    if (!season_comps_on()) return 0;
    int s = season_changing_rules() ? year : season_start_year();
    for (int y = s; y >= SEASON_RULE_FIRST; y--) {               /* after the last known count it stays (Q248) */
        const SeasonRule *r = row_of("concacaf_champions", y);
        if (!r) return 0;
        if (r->season != y) { y = r->season + 1; continue; }
        if (r->clubs >= 2) {
            int n = r->clubs == 15 ? 16 : r->clubs;
            return n < CON_CHAMP_ORIGINAL ? CON_CHAMP_ORIGINAL : n > MAX_CLUBS ? MAX_CLUBS : n;
        }
    }
    return 0;
}

/* The clubs of North and South America in the game (the picker's sources): the count never asks for more, so the
 * picker never leaves an empty place (review 1, item 2). The walk of season_comps_top_club. */
static int americas_clubs(void)
{
    uint32_t clubs = rd32(g_mem, CLUBS), na = rd32(g_mem, CONT_NORTH_AMERICA), sa = rd32(g_mem, CONT_SOUTH_AMERICA);
    int32_t count = (int32_t)rd32(g_mem, CLUB_TABLE_COUNT) - 2 * (int32_t)rd32(g_mem, 0xae2350u);
    int n = 0;
    for (int32_t i = 0; clubs && i < count; i++) {
        uint32_t nation = rd32(g_mem, clubs + (uint32_t)i * CLUB_ROW + 0x53);
        uint32_t cont = nation ? rd32(g_mem, nation + 0x71) : 0;
        if (cont && (rd32(g_mem, cont) == na || rd32(g_mem, cont) == sa)) n++;
    }
    return n;
}

uint32_t rt_concacaf_clubs(uint32_t year, uint32_t original)
{
    int n = season_con_champ_clubs((int16_t)year);          /* 0.7.4 slice 28: the list of the year's chain */
    if (n) return (uint32_t)n;
    n = concacaf_count((int16_t)year);
    if (n > CON_CHAMP_ORIGINAL) {
        int have = americas_clubs();
        if (n > have) n = have > CON_CHAMP_ORIGINAL ? have : CON_CHAMP_ORIGINAL;
    }
    return n ? (uint32_t)n : original;
}

static int is_con_champ(uint32_t obj) { return obj && rd32(g_mem, obj) == CON_CHAMP_VTABLE; }

void o_004c11a0(void);
void o_004c0f00(void);

/* Con_Champ::pick_clubs (this), returns 1 (0x4c1433). The original writes club list slots 0 to 7. */
RT_WRAP(004c11a0, con_champ_pick)
{
    uint32_t obj = cpu.ecx;
    o_004c11a0();
    if (rt_unwinding || !is_con_champ(obj)) return;
    if (season_con_champ_pick(obj)) return;
    int n = (int16_t)rd16(g_mem, obj + CLUB_COUNT_AT);
    uint32_t list = rd32(g_mem, obj + CLUB_LIST_AT);
    /* An original place stays empty when its list of ConChamp::select_qualified_clubs is shorter than its share
     * (Mexico 2, the regional groups of nation +0x75 = 7 and 6, 3 and 1, the MLS 1; 0x4c12be..0x4c1309) or the MLS
     * record has no placed club (0x4afd80, 0x4c13a6). Place 1 is the newest winner of the US Open Cup (key 0x9cf728):
     * four databases of 2010/11 and 2011/12 hold no US Open Cup row (a 2010 start in gate run 8), and the history
     * fill gives them the researched rows (season_history.h, plan.tsv gap rows). The log names a place that still
     * finds no club, and the fill below gives it one (guard review row A27). */
    for (int i = 0; list && i < CON_CHAMP_ORIGINAL; i++)
        if (!rd32(g_mem, list + 6u * (uint32_t)i))
            fprintf(stderr, "recomp: concacaf champions %d: the original's place %d has no club, the net fills it\n",
                    (int16_t)rd16(g_mem, obj + YEAR_AT), i);
    if (n <= CON_CHAMP_ORIGINAL || n > MAX_CLUBS || !list || !concacaf_count((int16_t)rd16(g_mem, obj + YEAR_AT)))
        return;
    uint32_t out[MAX_CLUBS] = {0};
    for (int i = 0; i < CON_CHAMP_ORIGINAL; i++) out[n - CON_CHAMP_ORIGINAL + i] = rd32(g_mem, list + 6u * (uint32_t)i);
    /* Every empty place (the added ones, and an original place that found no club) gets the next club of North,
     * then South America, then Europe: never a null club (review 1, item 2; the count is capped above). */
    int filled = 0;
    for (int i = 0; i < n; i++) {
        if (out[i]) continue;
        uint32_t skip[MAX_CLUBS];
        int k = 0;
        for (int j = 0; j < n; j++) if (out[j]) skip[k++] = out[j];
        uint32_t c = season_comps_top_club(CONT_NORTH_AMERICA, skip, k);
        if (!c) c = season_comps_top_club(CONT_SOUTH_AMERICA, skip, k);
        if (!c) c = season_comps_top_club(CONT_EUROPE, skip, k);
        if (c) out[i] = c, filled++;
    }
    for (int i = 0; i < n; i++) {
        uint32_t e = list + 6u * (uint32_t)i;
        wr32(g_mem, e, out[i]);
        g_mem[e + 4] = 0;
        g_mem[e + 5] = 0;
    }
    fprintf(stderr, "recomp: concacaf champions %d: %d clubs (%d added)\n", (int16_t)rd16(g_mem, obj + YEAR_AT), n,
            filled);
}

/* Con_Champ::create_round_table (char stage, short *rounds, short *code, int *is_league), ret 0x10: stage -1. */
RT_WRAP(004c0f00, con_champ_rounds)
{
    uint32_t obj = cpu.ecx, rounds_at = rt_arg(1);
    int stage = (int8_t)(rt_arg(0) & 0xffu);
    int n = is_con_champ(obj) ? (int16_t)rd16(g_mem, obj + CLUB_COUNT_AT) : 0;
    o_004c0f00();
    uint32_t tmpl = cpu.eax;
    if (rt_unwinding || season_con_champ_rounds(obj, stage, rounds_at)) return;
    if (rt_unwinding || stage != -1 || n <= CON_CHAMP_ORIGINAL || n > MAX_CLUBS || !tmpl ||
        !concacaf_count((int16_t)rd16(g_mem, obj + YEAR_AT)))
        return;
    Cpu saved = cpu;
    /* The knockout of n clubs (one leg a round): plan_rounds gives teams, ties and byes. */
    Edition e = {0, 60, 0, 0, n, 1, 1};
    Round r[8];
    int count = season_club_plan_knockout(&e, n, r);
    uint32_t table = game_new((uint32_t)count * ROUND_SIZE);
    if (rt_unwinding || !table) return;
    int first = (int16_t)rd16(g_mem, tmpl + 0x03), draw0 = (int16_t)rd16(g_mem, tmpl + 0x00);
    for (int i = 0; i < count; i++) {
        uint32_t t = table + (uint32_t)i * ROUND_SIZE;
        int src = i == count - 1 ? 2 : i == count - 2 ? 1 : 0;   /* the original's final, semi-final, first round */
        memcpy(g_mem + t, g_mem + tmpl + (uint32_t)src * ROUND_SIZE, ROUND_SIZE);
        int match = first + 3 * i;
        wr16(g_mem, t + 0x00, (uint16_t)(i == 0 ? draw0 : match - 2));
        wr16(g_mem, t + 0x03, (uint16_t)match);
        wr16(g_mem, t + 0x07, (uint32_t)r[i].id);
        wr16(g_mem, t + 0x09, (uint32_t)i);
        wr16(g_mem, t + 0x18, (uint32_t)r[i].teams);
        wr16(g_mem, t + 0x1a, (uint32_t)r[i].ties);
        wr16(g_mem, t + 0x1c, (uint32_t)r[i].fresh);
        wr16(g_mem, t + 0x1e, (uint32_t)r[i].first);
    }
    game_free(tmpl);
    if (rt_unwinding) return;
    cpu = saved;
    wr16(g_mem, rounds_at, (uint16_t)count);
    cpu.eax = table;
    fprintf(stderr, "recomp: concacaf champions %d: %d clubs, %d rounds\n", (int16_t)rd16(g_mem, obj + YEAR_AT), n,
            count);
}

/* ---- Step A1: the AFC places of Japan, South Korea and Australia (part 26c) ----
 *
 * The Asian Club Championship's picker `select_qualified_clubs` 0x40b950 (thiscall, returns 1 at 0x40bea7) fills
 * 32 entrants at +0xb2 (West 0 to 15, East 16 to 31) with one club a nation: the holder (slot 0 or 16), the
 * champions of Japan (record [0x9cf65c]) and South Korea ([0x9cfa00]) when selected, then one club of each Asian
 * nation (0x40bc08..0x40be90). The table gives Japan, South Korea and, from 2006/07 (slice 27 moves Australia to
 * the AFC), Australia more places ("places: JPN 4, KOR 4, AUS 2"; the "+ 1 play-off" places are not counted).
 * After the original, the next clubs of these nations by league order (division level +0x69 of club +0x5b, high
 * first, then the league position club +0x5f, as the CONMEBOL seeding reads them, 0x4c63a9..0x4c63bd) take the
 * East places of other nations, from the last East place back. Slots 0 and 16 (the holder) stay. The format of the
 * competition stays the original's (Form A, the groups first, is not built: club-cups doc). */

#define AFC_ENTRANTS 0xb2u              /* Club *[32] */
#define NATIONS_TABLE 0xae23a8u         /* nation records of 0x122 bytes, by id (0x40bc46..0x40bc54) */
#define NATION_SIZE 0x122u
#define KEY_JAPAN 0x9cf36cu
#define KEY_KOREA 0x9cf484u
#define KEY_AUSTRALIA 0x9cf224u

static uint32_t nation_of_key(uint32_t key)
{
    int32_t id = (int32_t)rd32(g_mem, key);
    uint32_t base = rd32(g_mem, NATIONS_TABLE);
    return id >= 0 && base ? base + (uint32_t)id * NATION_SIZE : 0;
}

/* The final places of a league that is over and has not changed its season yet. League::record_season_honours 0x684640
 * clears the last division (+0x5b) of its clubs when the league ends (0x684670..0x6846ab), and record_final_positions
 * (+0xa4, 0x68aa30) writes it again only at the league's season change. A seeding between the two finds the clubs with no
 * last division, below every club that left the league system with one: Brazil's leagues end in December and change after
 * 10 January, the day of the CONMEBOL seeding, and the K League ends in autumn and changes after the AFC picker. */
static void closed_places(const uint32_t *keys, int n)
{
    if (!season_game_changes()) return;
    uint32_t objects = rd32(g_mem, 0xadadfcu);                  /* the competition object of each record id */
    for (int i = 0; objects && i < n; i++) {
        int32_t id = (int32_t)rd32(g_mem, keys[i]);
        uint32_t obj = id >= 0 ? rd32(g_mem, objects + 4u * (uint32_t)id) : 0;
        int ends = obj ? (int16_t)rd16(g_mem, obj + YEAR_AT) : 0, year = (int16_t)rd16(g_mem, GAME_DAY + 2);
        /* This year's season only in the autumn (an AFC edition that begins in January is picked in December): a season
         * that has changed and not begun is never over, whatever check_complete says of a table with no match. */
        if (!obj || ends > year || (ends == year && (int16_t)rd16(g_mem, GAME_DAY) < 270)) continue;
        uint32_t args[2] = {1, 1};                              /* check_complete, vtable +0x10 */
        uint32_t over = call_this(rd32(g_mem, rd32(g_mem, obj) + 0x10u), obj, 2, args);
        if (rt_unwinding) return;
        if (!(over & 0xff)) continue;
        call_this(rd32(g_mem, rd32(g_mem, obj) + 0xa4u), obj, 0, NULL);
        if (rt_unwinding) return;
        fprintf(stderr, "recomp: the final places of %.50s %d come before the continental places\n",
                win_str(rd32(g_mem, obj + 4u) + 4), (int16_t)rd16(g_mem, obj + YEAR_AT));
    }
}

/* Conmebol_Seeding::collect 0x4c6280 (thiscall (list out) ret 4) reads +0x5b, its level and +0x5f (0x4c63a0..0x4c63bd). */
void o_004c6280(void);
RT_WRAP(004c6280, conmebol_collect)
{
    static const uint32_t brazil[2] = {KEY_BRAZIL_PLACES_2, 0x9cf9e0u};       /* Série A, Série B */
    Cpu saved = cpu;
    closed_places(brazil, 2);
    if (rt_unwinding) return;
    cpu = saved;
    o_004c6280();
}

/* The club of nation that is not in skip[0..n) and comes first in the league order, or 0. */
static uint32_t next_league_club(uint32_t nation, const uint32_t *skip, int n)
{
    uint32_t clubs = rd32(g_mem, CLUBS), best = 0;
    int32_t count = (int32_t)rd32(g_mem, CLUB_TABLE_COUNT) - 2 * (int32_t)rd32(g_mem, 0xae2350u);
    int best_level = -100000, best_pos = 1000;
    for (int32_t i = 0; clubs && nation && i < count; i++) {
        uint32_t c = clubs + (uint32_t)i * CLUB_ROW, div = rd32(g_mem, c + 0x5b);
        if (rd32(g_mem, c + 0x53) != nation || !div) continue;
        int level = (int16_t)rd16(g_mem, div + 0x69), pos = g_mem[c + 0x5f] ? g_mem[c + 0x5f] : 999;
        if (level < best_level || (level == best_level && pos >= best_pos)) continue;
        if (listed(skip, n, c)) continue;
        best = c, best_level = level, best_pos = pos;
    }
    return best;
}

uint32_t season_club_next_of_nation(uint32_t nation, const uint32_t *skip, int n)
{
    uint32_t c = next_league_club(nation, skip, n);
    return c ? c : nation_club(nation, skip, n);
}

void o_0040b950(void);

RT_WRAP(0040b950, asia_club_champ_entrants)
{
    uint32_t obj = cpu.ecx;
    static const uint32_t asia[2] = {KEY_J_LEAGUE, KEY_K_LEAGUE};
    Cpu saved = cpu;
    closed_places(asia, 2);
    if (rt_unwinding) return;
    cpu = saved;
    o_0040b950();
    if (rt_unwinding || !season_comps_on()) return;
    uint32_t list = rd32(g_mem, obj + AFC_ENTRANTS);
    int year = (int16_t)rd16(g_mem, obj + YEAR_AT);
    const SeasonRule *r = row_of("asian_champions", season_changing_rules() ? year : season_start_year());
    if (!list || !r || !r->format_text) return;
    static const struct { const char *code; uint32_t key; } nat[3] = {
        {"JPN", KEY_JAPAN}, {"KOR", KEY_KOREA}, {"AUS", KEY_AUSTRALIA}};
    uint32_t picked[32];
    for (int i = 0; i < 32; i++) picked[i] = rd32(g_mem, list + 4u * (uint32_t)i);
    int added[3] = {0, 0, 0}, slot = 31;
    for (int k = 0; k < 3; k++) {
        int want = row_places(r->format_text, nat[k].code);
        uint32_t nation = nation_of_key(nat[k].key);
        if (want <= 0 || !nation) continue;
        int have = 0;
        for (int i = 0; i < 32; i++)
            if (picked[i] && rd32(g_mem, picked[i] + 0x53) == nation) have++;
        while (have < want) {
            /* the last East place of a club of another nation (not the holder slot 16) */
            while (slot > 16) {
                uint32_t c = picked[slot], cn = c ? rd32(g_mem, c + 0x53) : 0;
                int ours = 0;
                for (int j = 0; j < 3; j++) ours |= cn && cn == nation_of_key(nat[j].key);
                if (!ours) break;
                slot--;
            }
            if (slot <= 16) break;
            uint32_t c = next_league_club(nation, picked, 32);
            if (!c) break;
            picked[slot--] = c;
            have++;
            added[k]++;
        }
    }
    for (int i = 16; i < 32; i++) wr32(g_mem, list + 4u * (uint32_t)i, picked[i]);
    fprintf(stderr, "recomp: asian champions %d: places added JPN %d, KOR %d, AUS %d\n", year, added[0], added[1],
            added[2]);
}

/* ---- The OFC Champions League without Australian clubs (open item 48, slice 9a) ----
 *
 * OceaniaClubChamp::select_qualified_clubs 0x798220 (thiscall, returns 1 at 0x79861b / 0x79863d) fills 8 entrants at
 * +0xee (count 8 at +0xf2, 0x798233): the newest champion of the Australian league (history key 0x9cf89c through
 * 0x4afd80 at 0x7982ea, no continent test) in slot 0 or 4 (0x798480..0x7984b2), and clubs of Oceania by the nation's
 * continent (0x798324..0x798338). The 2006 edition (row 2005/06) is picked on its start date in August 2005
 * (update_for_date 0x797b40 calls it at 0x797c11), before Australia moves to the AFC on 1 January 2006
 * (season_intl.c), and the champion's place stays after the move. The table gives "places: AUS 0" from 2005/06:
 * after the original, each Australian entrant gives its place to the Oceania club of another nation with the
 * highest reputation that is not an entrant. With changing rules off the start season's row (Q232). */

#define OFC_ENTRANTS 0xeeu              /* Club *[8] */
#define OFC_ENTRANT_COUNT 8

void o_00798220(void);

RT_WRAP(00798220, oceania_club_champ_entrants)
{
    uint32_t obj = cpu.ecx;
    o_00798220();
    if (rt_unwinding || !season_comps_on()) return;
    uint32_t list = rd32(g_mem, obj + OFC_ENTRANTS), australia = nation_of_key(KEY_AUSTRALIA);
    int year = (int16_t)rd16(g_mem, obj + YEAR_AT);
    const SeasonRule *r = season_club_places_row("oceania_champions", season_changing_rules() ? year : season_start_year());
    if (!list || !australia || !r || row_places(r->format_text, "AUS") != 0) return;
    uint32_t picked[OFC_ENTRANT_COUNT], clubs = rd32(g_mem, CLUBS), oceania = rd32(g_mem, CONT_OCEANIA);
    int32_t count = (int32_t)rd32(g_mem, CLUB_TABLE_COUNT) - 2 * (int32_t)rd32(g_mem, 0xae2350u);
    for (int i = 0; i < OFC_ENTRANT_COUNT; i++) picked[i] = rd32(g_mem, list + 4u * (uint32_t)i);
    int replaced = 0;
    for (int i = 0; i < OFC_ENTRANT_COUNT; i++) {
        if (!picked[i] || rd32(g_mem, picked[i] + 0x53) != australia) continue;
        uint32_t best = 0;
        int best_rep = -100000;
        for (int32_t j = 0; clubs && j < count; j++) {           /* the walk of season_comps_top_club */
            uint32_t c = clubs + (uint32_t)j * CLUB_ROW, nation = rd32(g_mem, c + 0x53);
            uint32_t cont = nation ? rd32(g_mem, nation + 0x71) : 0;
            int rep = (int16_t)rd16(g_mem, c + 0x80);
            if (!cont || rd32(g_mem, cont) != oceania || nation == australia || rep <= best_rep) continue;
            if (!listed(picked, OFC_ENTRANT_COUNT, c)) best = c, best_rep = rep;
        }
        if (!best) continue;                                    /* no other Oceania club: the place stays */
        picked[i] = best;
        wr32(g_mem, list + 4u * (uint32_t)i, best);
        replaced++;
    }
    if (replaced) fprintf(stderr, "recomp: oceania champions %d: %d Australian clubs replaced (places: AUS 0)\n", year, replaced);
}

/* ---- Years with no edition (the shared rule of season_comps.h) ---- */

static void cups_before(const SeasonChange *c)
{
    if (is_con_champ(c->comp) && c->started) {                  /* the next edition's club count, see above */
        int year = (int16_t)rd16(g_mem, c->comp + YEAR_AT);
        uint32_t list = rd32(g_mem, c->comp + CLUB_LIST_AT);    /* test log: the winner of the edition (fate 1) */
        for (int i = 0; list && concacaf_count(year) && i < (int16_t)rd16(g_mem, c->comp + CLUB_COUNT_AT) &&
                        i < MAX_CLUBS; i++) {
            uint32_t club = rd32(g_mem, list + 6u * (uint32_t)i);
            if (club && g_mem[list + 6u * (uint32_t)i + 5] == 1)
                fprintf(stderr, "recomp: concacaf champions %d: winner %.50s\n", year, win_str(club + 4));
        }
        if (!c->start && season_chain_on() && season_chain_waits(c->comp, "con_champ")) {
            season_change_skip();                               /* 0.7.4 slice 28: it starts on its own day */
            return;
        }
        int n = (int)rt_concacaf_clubs((uint32_t)(year + 1), 0);
        if (n) wr16(g_mem, c->comp + CLUB_COUNT_AT, (uint16_t)n);
    }
    if (season_chain_on() && season_ofc_champ_is(c->comp) && c->started && !c->start &&
        season_chain_waits(c->comp, "oceania_club_champ")) {
        season_change_skip();                                   /* 0.7.4 slice 28: it starts on its own day */
        return;
    }
    const ClubCup *k = cup_of_object(c->comp);
    if (season_comps_on() && is_acl(c->comp) && c->started && season_chain_playing(c->comp, "asia_club_champ")) {
        uint32_t won = season_chain_last(c->comp, season_chain_playing(c->comp, "asia_club_champ"));
        uint32_t clubs = won ? rd32(g_mem, won + CLUB_LIST_AT) : 0;
        for (uint32_t i = 0; clubs && i < 2; i++)               /* test log: the winner of the edition that ends */
            if (g_mem[clubs + 6u * i + 5] == 1)
                fprintf(stderr, "recomp: asian champions %d: winner %.50s\n", (int16_t)rd16(g_mem, c->comp + YEAR_AT),
                        win_str(rd32(g_mem, clubs + 6u * i) + 4));
    }
    if (season_chain_on() && is_acl(c->comp) && c->started && !c->start && season_chain_waits(c->comp, "asia_club_champ")) {
        season_change_skip();                                   /* 0.7.4 slice 27: it starts on its own day */
        return;
    }
    if (!k || !c->started) return;
    if (k == &cups[4] && !c->start && season_chain_waits(c->comp, k->def->file)) {
        season_change_skip();
        return;
    }
    int next = (int16_t)rd16(g_mem, c->comp + YEAR_AT) + 1;     /* start_new_season adds 1 (0x92be3e) */
    /* Test log: the winner of the edition that ends (fate 1 in the club list, Cup slot 12 0x519aca reads it). */
    /* 0.7.4 slice 27: the last stage of a chain holds the clubs of the final and their fates (a Cup_Stage, the same
     * club list +0xa7 and count +0x3e). */
    uint32_t last = season_chain_last(c->comp, season_chain_playing(c->comp, k->def->file)), from_obj = last ? last : c->comp;
    uint32_t list = rd32(g_mem, from_obj + CLUB_LIST_AT);
    for (int i = 0; list && i < (int16_t)rd16(g_mem, from_obj + CLUB_COUNT_AT) && i < MAX_CLUBS; i++) {
        uint32_t club = rd32(g_mem, list + 6u * (uint32_t)i);
        if (club && g_mem[list + 6u * (uint32_t)i + 5] == 1)
            fprintf(stderr, "recomp: club cup %s %d: winner %.50s\n", k->def->file, next - 1, win_str(club + 4));
    }
    /* The next edition from the year after: after the table every year for a cup that continues (Q2), none ever for
     * one that ended (the Suruga Bank Championship, Q7). Up to 0.6.1 the search stopped at 2101 (fault 7). With
     * changing rules off the start season's edition plays every year, or none ever (Q232). Never an edition of a
     * year before the game year: the update day of each entry lies in the year of the edition that starts
     * (10 January, 20 June, 28 August), so in a game this changes nothing; a save of 0.6.0 or 0.6.1 whose cup
     * stopped after 2027 starts again with the edition of the game year. */
    Edition e;
    SeasonClubCup r = rule_of(k);
    int now = (int16_t)rd16(g_mem, GAME_DAY + 2), from = next < now ? now : next;
    int y = season_changing_rules() ? season_club_next_edition(&r, from) : edition(k, from, &e) ? from : 0;
    if (k == LIBER_QUAL) {                                      /* no rows of its own: the next chain */
        y = 0;
        for (int i = 0; i < 4 && !y; i++)
            if (season_chain(k->def->file, season_changing_rules() ? from + i : season_start_year())) y = from + i;
    }
    if (!y) {
        season_change_skip();                                   /* it never comes back */
        fprintf(stderr, "recomp: club cup %s: no edition after %d\n", k->def->file, from - 1);
        return;
    }
    if (y != next) {
        wr16(g_mem, c->comp + YEAR_AT, (uint16_t)(y - 1));
        fprintf(stderr, "recomp: club cup %s waits for %d\n", k->def->file, y);
    }
}

const SeasonRuleKind season_kind_club_cups = {"club_cups", NULL, NULL, NULL, NULL, cups_before, NULL};

/* ---- 0.7.4 slice 27 (C26): the days of the Copa Libertadores ----
 *
 * ConmebolLiber::create_schedule 0x4c31c0 (thiscall (char stage, short *rounds, short *code, int *is_league), ret 0x10,
 * vtable +0x3c): stages below 7 the six group days (0x68a160 calls, 0x4c3261..0x4c3334), stage 7 the knockout (4 rounds
 * of 0x68 bytes, 0x4c3407..0x4c366f). set_up_rules 0x4c3890 gives the day of the group draw +0xb6 (15 January,
 * 0x4c38e1..0x4c392a), on which the class takes its clubs (collect_entrants 0x4c3f40). From 2005 on the pages' days
 * (season_liber_rows): the groups come after the qualifying. The day of the draw: three days after the qualifying's
 * last leg, or four days before the first group day when it has none. */
void o_004c31c0(void);
void o_004c3890(void);
void o_004c3f40(void);

static int liber_days(uint32_t lib, ChainDay group[6], ChainDay ko[4][2], int *y)
{
    *y = (int16_t)rd16(g_mem, lib + YEAR_AT);
    if (!season_rules_count()) return 0;                    /* no rules table: the original's days, as in 0.7.3 */
    return season_comps_on() && season_liber_dates(season_rule_year(*y), group, ko);
}

RT_WRAP(004c31c0, liber_schedule)
{
    uint32_t lib = cpu.ecx;
    int stage = (int8_t)(rt_arg(0) & 0xffu), y;
    ChainDay group[6], ko[4][2];
    o_004c31c0();
    uint32_t t = cpu.eax;
    if (rt_unwinding || !t || stage > 7 || !liber_days(lib, group, ko, &y)) return;
    Cpu saved = cpu;
    if (stage < 7) {
        for (uint32_t i = 0; i < 6; i++) {
            uint32_t a[9] = {t, i, (uint32_t)group[i].day, (uint32_t)group[i].month - 1, 0, 0xffffffffu, 2, (uint32_t)y, 0};
            call_cdecl(0x68a160u, 9, a);
            if (rt_unwinding) return;
        }
        cpu = saved;
        return;
    }
    long before = season_chain_abs(&group[5], y);
    for (uint32_t r = 0; r < 4; r++) {
        uint32_t rec = t + r * ROUND_SIZE;
        long first = season_chain_abs(&ko[r][0], y), second = ko[r][1].day ? season_chain_abs(&ko[r][1], y) : first;
        long draw = before + 2 < first - 1 ? before + 2 : first - 1;
        int yy, m, d;
        season_from_abs_day(draw, &yy, &m, &d);
        uint32_t a[7] = {t, r, (uint32_t)d, (uint32_t)m - 1, 0, 0xffffffffu, (uint32_t)y};
        call_cdecl(0x521e60u, 7, a);
        season_from_abs_day(first, &yy, &m, &d);
        uint32_t b[9] = {t, r, (uint32_t)d, (uint32_t)m - 1, 0, 0xffffffffu, 2, (uint32_t)y, ko[r][1].day ? 0u : 4u};
        if (!rt_unwinding) call_cdecl(0x521eb0u, 9, b);
        if (rt_unwinding) return;
        if (ko[r][1].day) {
            g_mem[rec + 0x22] = (uint8_t)(second - first);
        } else {                                                /* a final of one match at a neutral ground (from 2019) */
            wr16(g_mem, rec + 0x0d, 3);
            wr16(g_mem, rec + 0x0f, 0);
            g_mem[rec + 0x21] = 1;
            g_mem[rec + 0x22] = 0;
        }
        before = second;
    }
    cpu = saved;
}

RT_WRAP(004c3890, liber_rules)
{
    uint32_t lib = cpu.ecx;
    o_004c3890();
    ChainDay group[6], ko[4][2];
    int y;
    if (rt_unwinding || !liber_days(lib, group, ko, &y)) return;
    const SeasonChain *c = season_chain(LIBER_QUAL->def->file, season_rule_year(y));
    long draw = season_chain_abs(&group[0], y) - 4;
    if (c) {
        const ChainStep *s = &c->step[c->phases - 1][0];
        long q = season_chain_abs(&s->day[s->days - 1], y) + 3;
        if (q > draw || draw - q > 20) draw = q;
    }
    int yy, m, d;
    season_from_abs_day(draw, &yy, &m, &d);
    wr16(g_mem, lib + 0xb6u, (uint16_t)day_of_year(d, m, yy));
}

/* collect_entrants, thiscall () returns 1: exactly 32 clubs hold the mark (box at 0x4c3fe2). A qualifying that is not over
 * on this day leaves places, and so does one with empty ties (L28): its clubs that are still in take them, then its losers,
 * from the last round that gives none of them to the Sudamericana. A club that plays in no cup enters only when the
 * qualifying has no club left. The line of a club that takes a nation's direct place, and that of a club of no cup, is
 * "none": conmebol_places_check.py fails on it. */
RT_WRAP(004c3f40, liber_entrants)
{
    uint32_t q = season_comps_on() ? season_comps_object(LIBER_QUAL->def) : 0;
    if (season_comps_on() && (q || season_rules_count())) {
        uint32_t id = rd32(g_mem, KEY_LIBERTADORES), rec = q ? season_comps_record_of(LIBER_QUAL->def) : 0;
        uint32_t qid = rec ? rd32(g_mem, rec) : 0xfffffffeu;
        uint32_t clubs = rd32(g_mem, CLUBS), win[CHAIN_CLUBS], lost[4 * CHAIN_CLUBS];
        int32_t count = (int32_t)rd32(g_mem, CLUB_TABLE_COUNT);
        int n = marked_count(id), y = game_year(), given = 0, through = 0, out = 0, from_qual = 0;
        const SeasonChain *c = q && (int16_t)rd16(g_mem, q + YEAR_AT) == y ? season_chain_playing(q, LIBER_QUAL->def->file) : NULL;
        if (n < LIBERTADORES_CLUBS) {
            fprintf(stderr, "recomp: libertadores: %d clubs hold a place on the day of the draw\n", n);
            liber_qual(y, &given);
            if (c && c->step[c->phases - 1][0].kind == 'K') through = season_chain_through(q, c, c->phases - 1, 1, win, CHAIN_CLUBS);
            for (int i = 0; i < through; i++) from_qual += win[i] && rd32(g_mem, win[i] + CLUB_CONTINENTAL) == id;
            /* The losers, the last round first; from 2017 those of the last stage play in the Sudamericana. */
            for (int ph = !c ? -1 : season_rule_year(y) >= 2017 && c->phases > 1 ? c->phases - 2 : c->phases - 1; ph >= 0; ph--)
                if (c->step[ph][0].kind == 'K' && out <= 3 * CHAIN_CLUBS)
                    out += season_chain_through(q, c, ph, 0, lost + out, CHAIN_CLUBS);
            if (rt_unwinding) return;
        }
        int direct = LIBERTADORES_CLUBS - given - (n - from_qual);      /* the nations' places that no club took */
        for (int32_t i = 0; rec && clubs && i < count && n < LIBERTADORES_CLUBS; i++) {
            uint32_t club = clubs + (uint32_t)i * CLUB_ROW;
            if (rd32(g_mem, club + CLUB_CONTINENTAL) != qid || listed(lost, out, club)) continue;
            wr32(g_mem, club + CLUB_CONTINENTAL, id), n++;
            place_log("libertadores", y, 0, n > LIBERTADORES_CLUBS - direct ? "none" : "any", club);
        }
        for (int i = 0; i < out && n < LIBERTADORES_CLUBS; i++) {
            uint32_t mark = lost[i] ? rd32(g_mem, lost[i] + CLUB_CONTINENTAL) : 0;
            if (mark != 0xffffffffu && mark != qid) continue;
            wr32(g_mem, lost[i] + CLUB_CONTINENTAL, id), n++;
            place_log("libertadores", y, 0, n > LIBERTADORES_CLUBS - direct ? "none" : "any", lost[i]);
        }
        while (n < LIBERTADORES_CLUBS) {
            uint32_t club = free_top_club(NULL, 0);
            if (!club) break;
            wr32(g_mem, club + CLUB_CONTINENTAL, id), n++;
            place_log("libertadores", y, 0, "none", club);
        }
    }
    o_004c3f40();
}

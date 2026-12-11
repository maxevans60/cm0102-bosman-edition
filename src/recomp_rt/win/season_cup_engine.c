/* The cup engine by season (0.7.4 slice 5, L8, issue 142; spec docs/specs/2026-12-01-release-0.7.4-spec.md, slice 5;
 * the row format and the call: docs/research/2026-12-01-format-shapes.md, "The cup engine").
 *
 * An engine row of the cup table (season_cups.h, tools/seasons/cup_formats/<nation>.tsv) gives the knockout of a
 * season: its rounds, the type of each round and the new clubs of each round. The engine builds that knockout on the
 * class's own round table (the template: dates, prize money, venues, draw rules), so a cup with no engine row keeps
 * its class form, and a season with an engine row plays the real rounds. Two kinds of class:
 *
 * - A Cup class (BelFaCup). The kind of slice 21 wraps create_round_table (season_kind_cups.c, stage 0xff from
 *   Cup::set_up_rounds 0x4c15f0). With an engine row the wrap calls season_cup_engine_table: the class's table goes
 *   and the engine's table of the row's rounds takes its place (the count at count_ptr, the cup's +0x3c). The class
 *   keeps its entrant count: BelFaCup::collect_entrants 0x41d8d0 fills 112 places, so the row's clubs must sum to
 *   the class's (the sum of +0x1c of its table), else the row is not applied (a log line). Before
 *   Cup::map_fixture_tree 0x518790 (its wrap in season_uefa_qual.c) the clubs of the list (+0xa7, 6 bytes a club,
 *   +0x3e of them) go in order of strength, the weakest first, because map_fixture_tree puts list places +0x1e to
 *   +0x1e + +0x1c - 1 of each round into that round's ties (0x519279..0x5194f9): the strong clubs enter late.
 *
 * - A League class with a group stage (ItaCup, HolCup: League_Stage groups, then a Cup_Stage knockout of
 *   create_schedule's table). Read in the original, 3.9.68:
 *     ItaCup::ItaCup 0x63e900 and ItaCup::start_new_season 0x63f3e0 call select_entrants 0x63faf0 (48 places at
 *     +0xee, count +0xf2), set_up_rules 0x63f350, create_first_group_table 0x63f250 (the object's own group of 4,
 *     +0x3e = 4, table +0xb1 of 0xec bytes), League::create_fixtures 0x6835c0, League::sort_table 0x6827d0 and
 *     create_group_stage 0x63f640 for stages 0 to 6 (it sets +0x30 to the stage). advance_stage 0x63f5b0 makes the
 *     knockout when +0x30 reaches 7: create_knockout_stage 0x63f870 builds a Cup_Stage (0x522e00) of the 8 group
 *     winners and 16 more clubs on create_schedule stage 7 (5 rounds, 0x63ec50) into stage slot 7 (+0xc)[7].
 *     HolCup draws its groups in HolCup::update_for_date 0x5f4020 (the first update of the year +0x40, +0x45 0):
 *     select_entrants 0x5f4820 (86 places), create_group_table 0x5f3d70, create_fixtures, sort_table and
 *     create_group_stage 0x5f4220 for stages 0 to 0x12; the knockout goes into slot 0x13 (create_knockout_stage
 *     0x5f4480, create_schedule stage 0x13, 6 rounds, 0x5f36e0). Their stage arrays have +0x2c slots: 8 (0x63e982)
 *     and 0x14 (0x5f34d8).
 *     League::update_for_date 0x6847c0 updates the stages 0 to +0x30 (vtable +0x14 of each) and, once the object's own
 *     table is complete (League::check_complete 0x689ad0 sets +0xdd) and every stage up to +0x30 is complete, calls
 *     advance_stage (vtable +0x28) while +0x30 < +0x2c - 1, else the season end: the honours (vtable +0x30; ItaCup's
 *     0x637750 is the record_season_honours of stage slot 7) and +0x4c.
 *   In a season with an engine row the knockout is the whole cup. When the class would make its own group
 *   (create_first_group_table, create_group_table), the engine makes the knockout instead: a Cup_Stage of the row's
 *   clubs on the engine's table, built from create_schedule's knockout table, with the arguments of
 *   create_knockout_stage (0x63f9fc..0x63fa10, 0x5f4735..0x5f4755) and the list map of Cup::map_fixture_tree, as stage
 *   0. It goes into stage slot 0 and the class's knockout slot (7, 0x13), so the class code that reads that slot (the
 *   honours 0x637750, the staff records 0x63ffc8) finds it, and the class's functions with a stage argument read
 *   stage 0 as the knockout (stage_as_knockout). +0x2c is 1 and +0x30 is 0: the update plays the one
 *   stage and ends the season after it, and a group stage is never made (the create_group_stage wraps return 1, the
 *   object's own group has no club, and League::create_fixtures makes no fixture for it, season_uefa_league.c). A
 *   table with no club is complete at once (check_complete compares the played count of each row, 0x689b47..
 *   0x689b58), as the class's own group is complete before its other groups in the original.
 *   The clubs: the field of the season ("The field" below, L33), or for a cup with no field the class's list (+0xee, +0xf2 places), less its weakest when the row has fewer, and more clubs of
 *   the nation when it has more, the highest division first, second teams left out. A short squad plays: the
 *   original's own rule is VIRTUAL_STAFF::fill_fixture_squads 0x90d2f0, which tops both clubs of a fixture up with
 *   virtual players (top_up_club_squad 0x90dae0, called at 0x90d3bd and 0x90d3f4) BEFORE it counts 15 players
 *   (0x90d43a..0x90d469); the top-up makes up to 20 players for a club of no player (0x90df2b, 0x90df68, at most 25,
 *   0x90ddbc). It gives none to a club with no nation (0x90db33) or of two fixed ids (0x90db40, 0x90db54), and a club
 *   with no nation is never taken here (nation_id). The class's own lists hold such clubs: HolCup's 86 in a database
 *   with 44 to 48 Dutch squads of 15. With too few clubs the first round is smaller (season_cup_engine_fit). The dates are the class's knockout dates; each extra round goes into a gap
 *   before the quarter-finals, or when that does not fit, every extra round before the class's first round
 *   (season_cup_engine_when, slice 23).
 *   A save: League::save_to_temp_file 0x6891c0 writes +0x2c, +0x30 and the stages 0 to +0x30 with their kind, and
 *   League::load_from_temp_file 0x687b10 makes the stage array of +0x2c slots (0x688e53) and the Cup_Stage of slot 0
 *   (kind 1, Cup_Stage::Cup_Stage 0x5230e0). The constructor loads (0x63e961, 0x5f34b7), so after it the engine gives
 *   a loaded knockout season its array of the class's slots with the knockout in its slot again. The destructor
 *   (0x63ebd3) and start_new_season (0x63f42f) delete the stages 0 to +0x30 only, so the copy in the class's slot is
 *   deleted once. A group season after a knockout season gets +0x2c back before its groups.
 *
 * The base game (2001/02, changing rules off) and RECOMP_SEASON_CODE=off get none of it (Q152, Q342): the table has no
 * row before 2002 and every entry tests season_code_on(). RECOMP_CUPS=off turns it off (the test switch of slice 21). */
#include "win.h"
#include "season_english.h"
#include "../rt_host.h"
#include "season.h"
#include "season_change.h"
#include "season_cups.h"
#include "season_rules.h"
#include "season_shape.h"
#include "season_cup_engine.h"
#include "season_cup_fields.h"
#include "season_clubs.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define COMP_STAGES 0xcu            /* Comp ** */
#define COMP_STAGE_COUNT 0x2cu      /* s32 */
#define COMP_STAGE_NOW 0x30u        /* s32 */
#define COMP_YEAR 0x40u             /* s16 */
#define COMP_RECORD 0x4u
#define LEAGUE_CLUBS 0x3eu          /* s16 clubs of the object's own table */
#define LEAGUE_TABLE 0xb1u          /* the object's own table, 0x3b bytes a row */
#define CUP_ROUNDS 0xa3u          /* a Cup: its round table */
#define CUP_LIST 0xeeu              /* ItaCup and HolCup: the entrants (club pointers) */
#define CUP_LIST_COUNT 0xf2u        /* s32 */
#define CUP_TEAMS 0x3eu             /* a Cup: s16 clubs of the list */
#define CUP_TEAM_LIST 0xa7u         /* a Cup: 6 bytes a club */
#define CUP_ROUND_COUNT 0x3cu
#define ROUND_SIZE 0x68u
#define CUP_STAGE_VTABLE 0x00969468u
#define VT_CREATE_SCHEDULE 0x3cu    /* create_round_table / create_schedule (stage, short *count, short *first, out) */

#define CLUBS 0xae23b4u
#define CLUB_COUNT 0xae235cu
#define CLUB_COUNT_LESS 0xae2350u   /* the clubs are [0xae235c] - 2 * [0xae2350] */
#define CLUB_SIZE 0x245u
#define CLUB_NATION 0x53u
#define CLUB_DIVISION 0x57u
#define CLUB_REPUTATION 0x80u
#define CLUB_NAME 0x4u
#define CLUB_SHORT 0x38u
#define CLUB_LAST_DIVISION 0x5bu
#define CLUB_LAST_POSITION 0x5fu    /* s8, its last league place (League::record_final_positions 0x68aa30) */
#define RECORD_NAME 0x4u
#define RECORD_LEVEL 0x69u
#define RECORD_NATION 0x5du
#define NO_LEVEL (-1000)
#define MAX_CLUBS 512

#define F_MALLOC 0x00944e46u
#define F_FREE 0x009452cau
#define F_NEW 0x00944cf1u
#define F_CUP_STAGE 0x00522e00u     /* Cup_Stage::Cup_Stage, thiscall, 15 arguments */

typedef SeasonLeagueCup LeagueCup;

static const LeagueCup league_cups[] = {
    {"ita_cup", 0x0096c318u, 7, 8, 0xec},           /* ItaCup: slot 7 (0x63fa28), +0x2c 8 (0x63e982), 0x63f25f */
    {"hol_cup", 0x0096b7b8u, 0x13, 0x14, 0xec},     /* HolCup: slot 0x13 (0x5f476d), +0x2c 0x14 (0x5f34d8), 0x5f3d79 */
    /* 0.7.4 slice 23. ItaCCup (vtable 0x96c264 at 0x63cc87): its own group of 5 (malloc 0x127 at 0x63d5e9), the
     * groups 0 to 14 (create_group_stage 0x63d9e0 at 0x63d935..0x63d93e), the knockout in slot 0xf (advance_stage
     * 0x63d9cc, create_knockout_stage 0x63dc10), +0x2c 0x10 (0x63ccc2). GreCup (vtable 0x96b4b4 at 0x5e88e7): its
     * own group of 4 (malloc 0xec at 0x5e9269, create_table 0x5e9260), the knockout in slot 0xa (advance_stage
     * 0x5e963c, create_knockout_stage 0x5e9850), +0x2c 0xb (0x5e8922). Both keep their entrants at +0xee, +0xf2
     * (0x63d682, 0x5e930e) as ItaCup, and their create_knockout_stage makes the Cup_Stage with the arguments of
     * ItaCup's (0x63def9..0x63df1d, 0x5e999b..0x5e99bf). */
    {"ita_c_cup", 0x0096c264u, 0xf, 0x10, 0x127},
    {"gre_cup", 0x0096b4b4u, 0xa, 0xb, 0xec},
    /* 0.7.4 slice 24. WelLgeCup (vtable 0x971034 at 0x925ed5): its own group of 3 (malloc 0xb1 at 0x926709), the
     * groups 0 to 4 (create_group_stage 0x926b00 at 0x926a55), the knockout in slot 5 (advance_stage 0x926aec,
     * 0x926f42), +0x2c 6. KorLeagueCup (vtable 0x96ce84 at 0x66c17e): its own group of 5 (malloc 0x127 at 0x66c779),
     * one more group (0x66cb60 at 0x66c11d), the knockout in slot 1 (0x66cb4f, 0x66ce61), +0x2c 2 (0x66bf82). Both
     * keep their entrants at +0xee, +0xf2 (0x927346, 0x66d1f6: load_extra_data reads the count; save_extra_data is
     * GreCup's 0x5e9fb0), and both make the Cup_Stage with ItaCup's arguments (0x926f0a, 0x66ce29). */
    {"wel_lge_cup", 0x00971034u, 5, 6, 0xb1},
    {"kor_league_cup", 0x0096ce84u, 1, 2, 0x127},
};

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
    if (rt_unwinding || !readable(p)) return 0;
    memset(g_mem + p, 0, size);
    return p;
}

static void game_free(uint32_t p)
{
    uint32_t a[1] = {p};
    if (readable(p) && !rt_unwinding) call_cdecl(F_FREE, 1, a);
}

static int engine_on(void)
{
    const char *v = getenv("RECOMP_CUPS");
    return season_code_on() && !(v && !strcmp(v, "off"));
}

/* The season whose row a cup takes: its year (+0x40) with changing rules on, the start year with them off. */
static int cup_season(uint32_t cup) { return season_rule_year((int16_t)rd16(g_mem, cup + COMP_YEAR)); }

const SeasonCupRow *season_cup_engine_lookup(const char *file, int season)
{
    const SeasonCupRow *row = season_cups_row(file, season);
    return season_cup_engine_row(row) && !season_rules_count() ? NULL : row;
}

static const SeasonCupRow *engine_row_of(uint32_t cup)
{
    if (!engine_on() || !readable(cup)) return NULL;
    const SeasonCupRow *row = season_cup_engine_lookup(season_change_file(cup), cup_season(cup));
    return season_cup_engine_row(row) ? row : NULL;
}

/* ---- Clubs ---- */

static int level_of(uint32_t club)
{
    uint32_t d = rd32(g_mem, club + CLUB_DIVISION);
    return readable(d) ? (int16_t)rd16(g_mem, d + RECORD_LEVEL) : NO_LEVEL;
}

static int nation_id(uint32_t club)
{
    uint32_t n = rd32(g_mem, club + CLUB_NATION);
    return readable(n) ? (int32_t)rd32(g_mem, n) : -1;
}

/* 1 for a club that the top-up gives no virtual player to (top_up_club_squad 0x90dae0: club id [0x9d00a8] at 0x90db40,
 * [0x9d00a4] at 0x90db54). With a short squad of its own it would field fewer than 11 (match_eng.cpp 612 and 652,
 * 0x6b89be), as season_records.c sets no_check in fill_fixture_squads. */
static int never_topped_up(uint32_t club)
{
    uint32_t id = rd32(g_mem, club);
    return id == rd32(g_mem, 0x9d00a8u) || id == rd32(g_mem, 0x9d00a4u);
}

/* A second team or a side of a reserve division ("Reserve" of the databases): not an entrant to add. */
static int second_team(uint32_t club)
{
    uint32_t d = rd32(g_mem, club + CLUB_DIVISION);
    return (season_clubs_reserve_name(season_english_field(club, CLUB_NAME)) && strcmp(season_english_field(club, CLUB_NAME), "Willem II")) ||
           (readable(d) && !strncmp(season_english_name(d), "Reserve", 7));
}

/* The nation whose football a club belongs to: the nation of its division (the division record's nation, +0x5d), or its
 * own with no division. Cardiff City and the other Welsh clubs of the English leagues are no entrants of the Welsh League
 * Cup; a club of another nation in the divisions (FC Andorra in Spain, Monaco in France) is one of the cup (0.7.4 slice
 * 24). */
static uint32_t football_nation(uint32_t club)
{
    uint32_t d = rd32(g_mem, club + CLUB_DIVISION), n = readable(d) ? rd32(g_mem, d + RECORD_NATION) : 0;
    return readable(n) ? n : rd32(g_mem, club + CLUB_NATION);
}

/* Below 0 when club a is weaker than b: the lower division level (record +0x69; no division lowest), then the lower
 * reputation (+0x80). */
static int strength_cmp(uint32_t a, uint32_t b)
{
    int la = level_of(a), lb = level_of(b);
    if (la != lb) return la < lb ? -1 : 1;
    int ra = (int16_t)rd16(g_mem, a + CLUB_REPUTATION), rb = (int16_t)rd16(g_mem, b + CLUB_REPUTATION);
    return ra < rb ? -1 : ra > rb;
}

/* Insertion sort (stable, a list of at most MAX_CLUBS): the weakest first, or the strongest first. */
static void sort_clubs(uint32_t *c, int n, int strongest_first)
{
    for (int i = 1; i < n; i++)
        for (int k = i; k > 0; k--) {
            int d = strength_cmp(c[k - 1], c[k]);
            if (strongest_first ? d >= 0 : d <= 0) break;
            uint32_t t = c[k];
            c[k] = c[k - 1], c[k - 1] = t;
        }
}

/* The clubs of the class's list (+0xee, +0xf2 places). */
static int gather(uint32_t self, uint32_t *out)
{
    uint32_t list = rd32(g_mem, self + CUP_LIST);
    int count = (int32_t)rd32(g_mem, self + CUP_LIST_COUNT), n = 0;
    for (int i = 0; readable(list) && i < count && i < MAX_CLUBS && n < MAX_CLUBS; i++) {
        uint32_t club = rd32(g_mem, list + 4u * (uint32_t)i);
        int dup = 0;
        for (int k = 0; k < n && !dup; k++) dup = out[k] == club;
        if (readable(club) && !dup) out[n++] = club;
    }
    return n;
}

/* The nation of the football of most clubs of the list: the first club may be a foreign one. */
static uint32_t most_nation(const uint32_t *out, int n)
{
    int votes = 0;
    uint32_t nation = 0;
    for (int i = 0; i < n; i++) {
        int same = 0;
        uint32_t f = football_nation(out[i]);
        for (int j = 0; j < n; j++) same += football_nation(out[j]) == f;
        if (same > votes) votes = same, nation = f;
    }
    return nation;
}

/* A club of the nation's football that the top-up can fill. A club with no nation of its own gets no virtual player
 * (0x90db33). */
static int can_play(uint32_t club, uint32_t nation)
{
    return football_nation(club) == nation && !never_topped_up(club) && nation_id(club) >= 0;
}

/* A club that can enter as a club of the nation. */
static int can_enter(uint32_t club, uint32_t nation) { return can_play(club, nation) && !second_team(club); }

/* ---- The field (L33) ----
 *
 * A cup of the field table (season_cup_fields.h) takes no list of the class: first every club of the divisions that
 * really enter, then the clubs that the page of the edition names and the game holds, then, for the places still
 * missing, the other clubs of the nation, the divisions nearest to the real entry level first (near), else the
 * strongest. A second team enters only when the page names it (the Russian Cup to 2013/14). out[] holds the list of the class (its nation) and gets at most `want` clubs, the strongest first: the
 * divisions that enter in their order (the levels of a database can be wrong: the Russian divisions of 2022), then the
 * others by strength. Returns the clubs, 0 for a cup
 * with no row (the caller fills as before). */
#define FIELD_POOL 2048

int season_cup_engine_field(uint32_t cup, uint32_t *out, int n, int want)
{
    const char *file = season_change_file(cup);
    const SeasonCupField *f = season_cup_field(file, cup_season(cup));
    const SeasonCupFieldNames *names = season_cup_field_named(file, cup_season(cup));
    uint32_t nation = f ? most_nation(out, n) : 0, table = rd32(g_mem, CLUBS);
    if (!readable(nation) || !readable(table)) return 0;
    static SeasonCupFieldPick pool[FIELD_POOL];
    int total = (int)rd32(g_mem, CLUB_COUNT) - 2 * (int)rd32(g_mem, CLUB_COUNT_LESS), m = 0, got[4] = {0};
    for (int k = 0; k < total && k < 200000 && m < FIELD_POOL; k++) {
        uint32_t c = table + CLUB_SIZE * (uint32_t)k;
        if (!can_play(c, nation)) continue;
        int real = season_cup_field_names_club(names, season_english_field(c, CLUB_NAME));
        if (!real && (second_team(c) || season_cup_field_second(season_english_field(c, CLUB_NAME)) ||
                      season_cup_field_second(season_english_field(c, CLUB_SHORT))))
            continue;
        uint32_t d = rd32(g_mem, c + CLUB_DIVISION);
        const char *div = readable(d) ? season_change_data_name(d) : NULL;
        SeasonCupFieldPick p = {c, season_cup_field_division(f->full, div), season_cup_field_division(f->near, div),
                                real, level_of(c), (int16_t)rd16(g_mem, c + CLUB_REPUTATION), 0, 0};
        pool[m++] = p;
    }
    m = season_cup_field_pick(pool, m, want < MAX_CLUBS ? want : MAX_CLUBS);
    for (int i = 0; i < m; i++) out[i] = pool[i].club, got[pool[i].group]++;
    char what[120];
    snprintf(what, sizeof what, "the field: %d clubs of %d, %d of the divisions that enter, %d named, %d filled", m, want,
             got[0], got[1], got[2] + got[3]);
    season_cup_engine_log(cup, what);
    return m;
}

int season_cup_engine_field_fit(uint32_t cup, uint32_t *out, int n, int total)
{
    return total < n ? season_cup_engine_field(cup, out, n, total) : n;
}

int season_cup_engine_has_field(uint32_t cup) { return season_cup_field(season_change_file(cup), cup_season(cup)) != NULL; }

/* The list the strongest first turned round: the weakest first, as the engine's lists stand. */
void season_cup_engine_turn(uint32_t *clubs, int n)
{
    for (int i = 0; i < n / 2; i++) {
        uint32_t t = clubs[i];
        clubs[i] = clubs[n - 1 - i], clubs[n - 1 - i] = t;
    }
}

/* The clubs to add for want of clubs stay at or below the strongest division of the list: the Scottish Challenge Cup
 * holds no Premiership club, so it gets none (0.7.4 slice 24). A list with a top division club takes any. */
int season_cup_engine_more(uint32_t *out, int n, int want)
{
    if (n >= want || n == 0) return n;
    int most = NO_LEVEL;
    uint32_t nation = most_nation(out, n);
    if (!readable(nation)) return n;
    for (int i = 0; i < n; i++)
        if (football_nation(out[i]) == nation && level_of(out[i]) > most) most = level_of(out[i]);
    uint32_t table = rd32(g_mem, CLUBS);
    int clubs = (int)rd32(g_mem, CLUB_COUNT) - 2 * (int)rd32(g_mem, CLUB_COUNT_LESS);
    while (n < want && n < MAX_CLUBS && readable(table)) {
        uint32_t best = 0;
        for (int k = 0; k < clubs && k < 200000; k++) {
            uint32_t c = table + CLUB_SIZE * (uint32_t)k;
            if (!can_enter(c, nation) || level_of(c) > most) continue;
            int in = 0;
            for (int j = 0; j < n && !in; j++) in = out[j] == c;
            if (!in && (!best || strength_cmp(c, best) > 0)) best = c;
        }
        if (!best) break;
        out[n++] = best;
    }
    return n;
}

/* ---- The table ---- */

static int when_of(uint32_t rec, uint32_t day_at, int year)
{
    return season_cup_day_serial(year + (int8_t)g_mem[rec + day_at + 2], (int16_t)rd16(g_mem, rec + day_at));
}

static void set_when(uint32_t rec, uint32_t day_at, int serial, int year)
{
    int y = 0, d = 0;
    season_cup_day_split(serial, &y, &d);
    wr16(g_mem, rec + day_at, (uint16_t)d);
    g_mem[rec + day_at + 2] = (uint8_t)(int8_t)(y - year);
}

/* The engine's table of the row (entry: the row's, or the fitted layout) from the class table tmpl of c rounds, in a
 * new block of the game's heap; 0 when the rounds do not fit the class's dates. */
static uint32_t build_table(uint32_t tmpl, int c, const SeasonCupRow *row, const int16_t *entry, int year)
{
    int rounds = row->rounds;
    if (c < 1 || c > SEASON_CUP_ENGINE_MAX || !readable(tmpl) || !readable(tmpl + (uint32_t)c * ROUND_SIZE)) return 0;
    SeasonCupWhen tw[SEASON_CUP_ENGINE_MAX], w[SEASON_CUP_ENGINE_MAX];
    int span[SEASON_CUP_ENGINE_MAX];
    for (int k = 0; k < c; k++) {
        uint32_t rec = tmpl + (uint32_t)k * ROUND_SIZE;
        tw[k].draw = when_of(rec, 0, year);
        tw[k].match = when_of(rec, 3, year);
        tw[k].last = tw[k].match + (g_mem[rec + 0x21] == 2 ? g_mem[rec + 0x22] : 0);
    }
    uint32_t t = game_malloc((uint32_t)rounds * ROUND_SIZE);
    if (!t) return 0;
    for (int r = 0; r < rounds; r++) {
        uint32_t at = t + (uint32_t)r * ROUND_SIZE;
        memcpy(g_mem + at, g_mem + tmpl + (uint32_t)season_cup_engine_source(rounds, c, r) * ROUND_SIZE, ROUND_SIZE);
        SeasonCupRound x = {(uint16_t)rd16(g_mem, at + 0x0d), (uint16_t)rd16(g_mem, at + 0x0f), g_mem[at + 0x20],
                            g_mem[at + 0x21], g_mem[at + 0x22]};
        season_cups_apply(row->types[r], &x);
        /* No fixed bracket (0x200): the ties of each round are drawn (map_fixture_tree 0x518dc6, draw 0x51c5e4). */
        wr16(g_mem, at + 0x0d, (uint16_t)(x.first & ~0x200u));
        wr16(g_mem, at + 0x0f, x.deciding);
        g_mem[at + 0x20] = x.replays;
        g_mem[at + 0x21] = x.legs;
        g_mem[at + 0x22] = x.days;
        span[r] = x.legs == 2 ? x.days : 0;
    }
    if (row->dates ? season_cup_row_dates(row, year, &tw[c - 1], w, span) != rounds
                   : !season_cup_engine_when(tw, c, rounds, span, w)) {
        game_free(t);
        return 0;
    }
    int first = 0;
    for (int r = 0; r < rounds; r++) {
        uint32_t at = t + (uint32_t)r * ROUND_SIZE;
        int teams = season_cup_engine_teams(entry, rounds, r), fresh = entry[r] > 0 ? entry[r] : 0, code = season_cup_engine_code(rounds, r);
        wr16(g_mem, at + 0x07, (uint16_t)code);
        wr16(g_mem, at + 0x09, (uint16_t)r);
        g_mem[at + 0x17] = (uint8_t)(code >= 120 ? 6 : 4);     /* 4 before the quarter-finals, 6 from them */
        wr16(g_mem, at + 0x18, (uint16_t)teams);
        wr16(g_mem, at + 0x1a, (uint16_t)(teams / 2));
        wr16(g_mem, at + 0x1c, (uint16_t)fresh);
        wr16(g_mem, at + 0x1e, (uint16_t)first);
        set_when(at, 0, w[r].draw, year);
        set_when(at, 3, w[r].match, year);
        if (row->dates && g_mem[at + 0x21] == 2 && span[r]) g_mem[at + 0x22] = (uint8_t)span[r];
        first += fresh;
    }
    return t;
}

static void log_line(uint32_t cup, const char *what)
{
    int y = (int16_t)rd16(g_mem, cup + COMP_YEAR);
    fprintf(stderr, "recomp: cup engine: %s %d/%02d: %s\n", season_change_file(cup), y, (y + 1) % 100, what);
}

/* ---- Shared with the phases (season_cup_engine.h) ---- */

int season_cup_engine_template;

int season_cup_engine_readable(uint32_t p) { return readable(p); }
int season_cup_engine_on(void) { return engine_on(); }
const SeasonCupRow *season_cup_engine_row_of(uint32_t cup) { return engine_row_of(cup); }
uint32_t season_cup_engine_call(uint32_t fn, uint32_t self, int nargs, const uint32_t *args)
{
    return self ? call_this(fn, self, nargs, args) : call_cdecl(fn, nargs, args);
}
uint32_t season_cup_engine_malloc(uint32_t size) { return game_malloc(size); }
void season_cup_engine_free(uint32_t p) { game_free(p); }
int season_cup_engine_strength(uint32_t a, uint32_t b) { return strength_cmp(a, b); }
void season_cup_engine_sort(uint32_t *clubs, int n, int strongest_first) { sort_clubs(clubs, n, strongest_first); }
void season_cup_engine_log(uint32_t cup, const char *what) { log_line(cup, what); }
int season_cup_engine_when_of(uint32_t rec, uint32_t day_at, int year) { return when_of(rec, day_at, year); }
void season_cup_engine_set_when(uint32_t rec, uint32_t day_at, int serial, int year)
{
    set_when(rec, day_at, serial, year);
}

/* The place of a club in the last season of the division it plays in now. A club that went up or down since holds the
 * place of its old division (0x68aa30 writes +0x5b, the division, and +0x5f, the place, before it moves): 127, as for
 * a club with no place. */
static int last_place(uint32_t club)
{
    int p = (int8_t)g_mem[club + CLUB_LAST_POSITION];
    return p < 1 || rd32(g_mem, club + CLUB_LAST_DIVISION) != rd32(g_mem, club + CLUB_DIVISION) ? 127 : p;
}

/* 1 for a club that the page names and whose real club is not in the list under another name. */
static int named_free(const SeasonCupFieldNames *names, uint32_t club, const uint32_t *list, int n)
{
    int x = season_cup_field_names_club(names, season_english_field(club, CLUB_NAME));
    for (int i = 0; i < n && x; i++)
        if (season_cup_field_names_club(names, season_english_field(list[i], CLUB_NAME)) == x) return 0;
    return x != 0;
}

/* The clubs of an entrant rule (season_cup_engine_who) for a nation, the strongest word first; 0 when a word finds too
 * few clubs. The last word N@L+ takes the clubs that the page of the edition names first (L33). The ranks are the levels (record +0x69) of the divisions that hold clubs of the nation. */
static int who_clubs(uint32_t cup, uint32_t some_club, const char *who, uint32_t *out)
{
    int want[SEASON_CUP_WHO_MAX], at[SEASON_CUP_WHO_MAX], plus[SEASON_CUP_WHO_MAX];
    int words = season_cup_engine_who(who, want, at, plus), n = 0, nation = nation_id(some_club);
    const SeasonCupFieldNames *names = season_cup_field_named(season_change_file(cup), cup_season(cup));
    uint32_t table = rd32(g_mem, CLUBS);
    int clubs = (int)rd32(g_mem, CLUB_COUNT) - 2 * (int)rd32(g_mem, CLUB_COUNT_LESS);
    if (nation < 0 || !readable(table)) return 0;
    for (int w = 0; w < words; w++) {
        int level = 32767;                              /* the level of rank at[w] */
        for (int rank = 0; rank < at[w]; rank++) {
            int next = NO_LEVEL;
            for (int k = 0; k < clubs && k < 200000; k++) {
                uint32_t c = table + CLUB_SIZE * (uint32_t)k;
                if (nation_id(c) == nation && level_of(c) < level && level_of(c) > next) next = level_of(c);
            }
            if (next == NO_LEVEL) return 0;
            level = next;
        }
        for (int i = 0; i < want[w] && n < MAX_CLUBS; i++) {
            uint32_t best = 0;
            for (int k = 0; k < clubs && k < 200000; k++) {
                uint32_t c = table + CLUB_SIZE * (uint32_t)k;
                if (nation_id(c) != nation || (plus[w] ? level_of(c) > level : level_of(c) != level)) continue;
                int in = 0;
                for (int j = 0; j < n && !in; j++) in = out[j] == c;
                if (in || second_team(c) || never_topped_up(c)) continue;
                int pc = last_place(c), pb = best ? last_place(best) : 127;
                if (plus[w] && best) {
                    int nc = named_free(names, c, out, n), nb = named_free(names, best, out, n);
                    if (nc != nb) {
                        if (nc) best = c;
                        continue;
                    }
                }
                if (!best || (!plus[w] && pc != pb ? pc < pb : strength_cmp(c, best) > 0)) best = c;
            }
            if (!best) return plus[w] ? n : 0;          /* a last word of fewer clubs: a smaller first round */
            out[n++] = best;
        }
    }
    return n;
}

/* The entrant list of a Cup class follows a knockout row (0.7.4 slice 23, X17 and C12): the class's clubs and, when
 * the row holds more, the nation's other clubs with a squad; the strongest `want` of them. With fewer the first round
 * is smaller (season_cup_engine_fit). The class has made its list before (collect_entrants before set_up_rounds in
 * start_new_season, TurCup 0x8fce60 and 0x8fce9d, and in the constructor, 0x8fc43a and 0x8fc489). Writes the list
 * (6 bytes a club, the club and +4 1 as TurCup::collect_entrants 0x8fccf1 writes it) and layout[]; returns the clubs,
 * or 0 (the row is not applied). */
static int follow_row(uint32_t cup, const SeasonCupRow *row, int16_t *layout)
{
    uint32_t clubs[MAX_CLUBS], list = rd32(g_mem, cup + CUP_TEAM_LIST);
    int count = (int16_t)rd16(g_mem, cup + CUP_TEAMS), n = 0, want = season_cup_engine_clubs(row->entry, row->rounds);
    for (int i = 0; readable(list) && i < count && i < MAX_CLUBS; i++) {
        uint32_t club = rd32(g_mem, list + 6u * (uint32_t)i);
        int dup = 0;
        for (int k = 0; k < n && !dup; k++) dup = clubs[k] == club;
        if (readable(club) && !dup) clubs[n++] = club;
    }
    uint32_t rule[MAX_CLUBS];
    int named = n && row->who ? who_clubs(cup, clubs[0], row->who, rule) : 0;
    if (n && row->who && !named)
        log_line(cup, "the entrant rule finds too few clubs, the strongest clubs enter");
    if (named) {
        n = named;
        memcpy(clubs, rule, (size_t)n * sizeof clubs[0]);
    }
    int field = named ? 0 : season_cup_engine_field(cup, clubs, n, want);
    if (field) n = field;
    if (!named && !field && n == want && n == count) {
        for (int r = 0; r < SEASON_CUP_ENGINE_MAX; r++) layout[r] = row->entry[r];
        return n;                                       /* the class's list is the row's: as slice 5 */
    }
    if (!named && !field) n = season_cup_engine_more(clubs, n, want);
    if (rt_unwinding) return 0;
    int total = season_cup_engine_fit(row->entry, row->rounds, n, layout);
    if (!total) return 0;
    if (field) season_cup_engine_field_fit(cup, clubs, n, total);
    if (named || field) {                               /* the strongest first: turned round */
        season_cup_engine_turn(clubs, total);
    } else {
        sort_clubs(clubs, n, 1);
        sort_clubs(clubs, total, 0);
    }
    uint32_t mine = game_malloc(6u * (uint32_t)total);
    if (!mine) return 0;
    for (int i = 0; i < total; i++) {
        wr32(g_mem, mine + 6u * (uint32_t)i, clubs[i]);
        g_mem[mine + 6u * (uint32_t)i + 4] = 1;
    }
    game_free(list);
    if (rt_unwinding) return 0;
    wr32(g_mem, cup + CUP_TEAM_LIST, mine);
    wr16(g_mem, cup + CUP_TEAMS, (uint16_t)total);
    return total;
}

/* ---- A Cup class ---- */

int season_cup_engine_table(uint32_t cup, uint32_t count_ptr, const SeasonCupRow *row)
{
    if (!engine_on() || !season_cup_engine_row(row) || !readable(count_ptr) || season_cup_engine_template) return 0;
    if (season_cup_engine_groups_row(row)) return season_cup_phases_table(cup, count_ptr, row);  /* slice 23 */
    uint32_t tmpl = cpu.eax;
    int c = (int16_t)rd16(g_mem, count_ptr), want = season_cup_engine_clubs(row->entry, row->rounds), n = 0;
    int setup = count_ptr == cup + CUP_ROUND_COUNT;
    char what[160];
    if (c < 1 || c > SEASON_CUP_ENGINE_MAX || !readable(tmpl)) return 0;
    int16_t layout[SEASON_CUP_ENGINE_MAX];
    if (setup) {
        n = follow_row(cup, row, layout);
        if (rt_unwinding) return 0;
    } else {
        /* A read of the dates: the list of the season is made, the first round as it holds it. */
        n = season_cup_engine_fit(row->entry, row->rounds, (int16_t)rd16(g_mem, cup + CUP_TEAMS), layout);
    }
    if (!n) {
        if (setup) {
            snprintf(what, sizeof what, "not applied: too few clubs for the row of %d", want);
            log_line(cup, what);
        }
        return 0;
    }
    int year = (int16_t)rd16(g_mem, cup + COMP_YEAR);
    uint32_t t = build_table(tmpl, c, row, layout, year);
    if (rt_unwinding) return 0;
    if (!t) {
        snprintf(what, sizeof what, "not applied: %d rounds do not fit the class's dates", row->rounds);
        log_line(cup, what);
        return 0;
    }
    game_free(tmpl);
    if (rt_unwinding) return 0;
    cpu.eax = t;
    wr16(g_mem, count_ptr, (uint16_t)row->rounds);
    season_shape_cup(cup, year, row->rounds, 0);
    /* One line for the cup's own table (Cup::set_up_rounds 0x4c15f0 passes +0x3c), none for a read of the dates
     * (Comp::build_match_date_list 0x48d500 passes its own count). */
    if (setup) {
        int len = snprintf(what, sizeof what, "%d rounds, %d clubs%s, ties", row->rounds, n,
                           n == want ? "" : " (the row's first round smaller for want of clubs)");
        for (int r = 0; r < row->rounds && len < (int)sizeof what; r++)
            len += snprintf(what + len, sizeof what - (size_t)len, " %d",
                            season_cup_engine_teams(layout, row->rounds, r) / 2);
        log_line(cup, what);
    }
    return 1;
}

void season_cup_engine_order(uint32_t cup)
{
    if (!readable(cup) || rd32(g_mem, cup) == CUP_STAGE_VTABLE) return;
    const SeasonCupRow *row = engine_row_of(cup);
    /* A row with groups (season_cup_phases.c), an entrant rule or a field (follow_row) wrote its list in order. */
    if (!row || season_cup_engine_groups_row(row) || row->who || season_cup_engine_has_field(cup) || (int16_t)rd16(g_mem, cup + CUP_ROUND_COUNT) != row->rounds) return;
    uint32_t list = rd32(g_mem, cup + CUP_TEAM_LIST), t = rd32(g_mem, cup + CUP_ROUNDS);
    int n = (int16_t)rd16(g_mem, cup + CUP_TEAMS), places = 0;
    for (int r = 0; readable(t) && r < row->rounds; r++) places += (int16_t)rd16(g_mem, t + (uint32_t)r * ROUND_SIZE + 0x1c);
    if (!readable(list) || n != places || n > MAX_CLUBS) return;
    uint8_t entry[6];
    for (int i = 1; i < n; i++)                         /* stable: the class's order among equal clubs stays */
        for (int k = i; k > 0; k--) {
            uint32_t a = list + 6u * (uint32_t)(k - 1), b = a + 6u;
            uint32_t ca = rd32(g_mem, a), cb = rd32(g_mem, b);
            if (!readable(ca) || !readable(cb) || strength_cmp(ca, cb) <= 0) break;
            memcpy(entry, g_mem + a, 6);
            memcpy(g_mem + a, g_mem + b, 6);
            memcpy(g_mem + b, entry, 6);
        }
}

/* ---- The draw of a round within two regions or between two halves (0.7.4 slice 24) ----
 *
 * Cup::randomize_round_teams 0x51e220 has shuffled the sides of the round (a tie: +0 and +2 the places of the list, +0xe
 * and +0x10 the rounds and +0xa and +0xc the ties that they come from, 0x51e366..0x51e415; the source tie: +0x12 the
 * round, +6 the tie and +8 its side, 1 for the first side, 0x51e784..0x51e7d1, 0 for the second, 0x51e6a8..0x51e6ed).
 * The same sides go back into the ties in another order: the clubs of the northern section first, each section in the
 * order of the shuffle, so a tie holds two clubs of one section (one tie of both when the sections are odd). A club keeps
 * its section: of a knockout the half by latitude of the clubs that enter in its round (the places +0x1e on, +0x1c of
 * them), of a cup of season_cup_groups.c the half of the groups. In the round of two halves of strength, tie t gets a club
 * of the weaker half of the list and one of the stronger, the weaker at home or by the place in the shuffle (pair 2). */
typedef struct {
    int16_t place, round, tie;
    uint32_t club;
} Side;

static void write_sides(uint32_t cup, uint32_t ties, int round, const Side *e, int n)
{
    uint32_t all = rd32(g_mem, cup + 0xadu);
    for (int i = 0; i < n; i++) {
        int t = i / 2, s = i % 2;
        uint32_t tie = ties + 0x35u * (uint32_t)t;
        wr16(g_mem, tie + 2u * (uint32_t)s, (uint16_t)e[i].place);
        wr16(g_mem, tie + 0xeu + 2u * (uint32_t)s, (uint16_t)e[i].round);
        wr16(g_mem, tie + 0xau + 2u * (uint32_t)s, (uint16_t)e[i].tie);
        if (e[i].round < 0) continue;
        uint32_t from = rd32(g_mem, all + 4u * (uint32_t)e[i].round) + 0x35u * (uint32_t)e[i].tie;
        wr16(g_mem, from + 0x12u, (uint16_t)round);
        wr16(g_mem, from + 6u, (uint16_t)t);
        wr16(g_mem, from + 8u, s ? 0 : 1);
    }
}

/* The section of the club at a place of the list (recs: the rounds): 1 north, 0 south. The northernmost of the clubs that
 * enter in a round make the north up to half of the round with its winners, an even number, so no tie crosses. */
static int north_section(uint32_t recs, int rounds, uint32_t list, int count, int place)
{
    int won = 0;                                        /* the winners of the north from the round before */
    for (int r = 0; r < rounds; r++) {
        uint32_t rec = recs + ROUND_SIZE * (uint32_t)r;
        int first = (int16_t)rd16(g_mem, rec + 0x1eu), n = (int16_t)rd16(g_mem, rec + 0x1cu);
        int half = (int16_t)rd16(g_mem, rec + 0x18u) / 2, north = half - half % 2 - won;
        if (n < 0) n = 0;
        if (north < 0) north = 0;
        if (north > n) north = n;
        won = (won + north) / 2;
        if (place < first || place >= first + n || first + n > count || n > MAX_CLUBS) continue;
        uint32_t clubs[MAX_CLUBS], club = rd32(g_mem, list + 6u * (uint32_t)place);
        for (int i = 0; i < n; i++) clubs[i] = rd32(g_mem, list + 6u * (uint32_t)(first + i));
        season_cup_north_first(clubs, n, north);
        for (int i = 0; i < north; i++)
            if (clubs[i] == club) return 1;
        return 0;
    }
    return 0;
}

void season_cup_engine_drawn(uint32_t cup, int round)
{
    if (!engine_on() || !readable(cup) || round < 0) return;
    /* The parent of a Cup_Stage: the object of its record. */
    uint32_t parent = cup, rec = rd32(g_mem, cup + COMP_RECORD), objs = rd32(g_mem, 0xadadfcu);
    int stage = rd32(g_mem, cup) == CUP_STAGE_VTABLE, id = readable(rec) ? (int32_t)rd32(g_mem, rec) : -1;
    if (stage) {
        if (id < 0 || id >= (int32_t)rd32(g_mem, 0xadadf8u) || !readable(objs)) return;
        parent = rd32(g_mem, objs + 4u * (uint32_t)id);
        if (!readable(parent)) return;
    }
    const SeasonCupRow *row = engine_row_of(parent);
    int plain = row && !season_cup_engine_groups_row(row);
    int regional = (plain && round < row->regions) || (stage && season_cup_groups_regional(parent, cup, round));
    int paired = !regional && stage && round == 0 && row && !plain && season_cup_phases_paired(parent, (int8_t)g_mem[cup + 0x44]);
    int bracket = !regional && !paired && stage && round == 0 && row && !plain &&
                  season_cup_phases_bracket(parent, (int8_t)g_mem[cup + 0x44]);
    int away = stage && season_cup_groups_guests_away(parent, cup);
    if (!regional && !paired && !bracket && !away) return;
    uint32_t recs = rd32(g_mem, cup + CUP_ROUNDS), all = rd32(g_mem, cup + 0xadu), list = rd32(g_mem, cup + CUP_TEAM_LIST);
    if (!readable(recs) || !readable(all) || !readable(list) || round >= (int16_t)rd16(g_mem, cup + CUP_ROUND_COUNT)) return;
    uint32_t ties = rd32(g_mem, all + 4u * (uint32_t)round);
    int n = 2 * (int16_t)rd16(g_mem, recs + ROUND_SIZE * (uint32_t)round + 0x1au), count = (int16_t)rd16(g_mem, cup + CUP_TEAMS);
    static Side e[MAX_CLUBS];
    if (!readable(ties) || n < (away || bracket ? 2 : 4) || n > MAX_CLUBS) return;
    for (int i = 0; i < n; i++) {
        uint32_t tie = ties + 0x35u * (uint32_t)(i / 2);
        int s = i % 2;
        e[i].place = (int16_t)rd16(g_mem, tie + 2u * (uint32_t)s);
        e[i].round = (int16_t)rd16(g_mem, tie + 0xeu + 2u * (uint32_t)s);
        e[i].tie = (int16_t)rd16(g_mem, tie + 0xau + 2u * (uint32_t)s);
        e[i].club = e[i].place >= 0 && e[i].place < count ? rd32(g_mem, list + 6u * (uint32_t)e[i].place) : 0;
        if (!readable(e[i].club)) {
            log_line(parent, "a round with a winner to come: an open draw");
            return;
        }
    }
    Side out[MAX_CLUBS];
    if (regional) {
        int m = 0, rounds = (int16_t)rd16(g_mem, cup + CUP_ROUND_COUNT), north[MAX_CLUBS];
        for (int i = 0; i < n; i++)
            north[i] = plain ? north_section(recs, rounds, list, count, e[i].place) : season_cup_groups_section(parent, e[i].club) == 0;
        for (int want = 1; want >= 0; want--)
            for (int i = 0; i < n; i++)
                if (north[i] == want) out[m++] = e[i];
    } else if (bracket) {
        /* 0.8.3 (X29): the ties of the list (season_cup_phases.c, bracket_clubs): place t at home to place n / 2 + t. */
        int m = 0;
        for (int t = 0; t < n / 2; t++)
            for (int s = 0; s < 2; s++)
                for (int i = 0; i < n; i++)
                    if (e[i].place == t + s * (n / 2)) out[m++] = e[i];
        if (m != n) return;
    } else if (away) {                                  /* a second team at home to a first team changes sides */
        for (int i = 0; i < n; i += 2) {
            int swap = season_clubs_reserve_name(season_english_field(e[i].club, CLUB_NAME)) &&
                       !season_clubs_reserve_name(season_english_field(e[i + 1].club, CLUB_NAME));
            out[i] = e[i + swap], out[i + 1] = e[i + 1 - swap];
        }
    } else {
        int half = n / 2, weak = 0, strong = 0;
        for (int i = 0; i < n; i++) {
            int below = 0;
            for (int k = 0; k < n; k++) below += e[k].place < e[i].place;
            if (below < half) out[2 * weak++] = e[i];
            else out[2 * strong++ + 1] = e[i];
        }
        if (weak != half) return;
        for (int t = 0; paired == 2 && t < half; t++)   /* the home side by chance: the shuffle's side of the weaker club */
            for (int i = 1; i < n; i += 2)
                if (e[i].place == out[2 * t].place) {
                    Side s = out[2 * t];
                    out[2 * t] = out[2 * t + 1], out[2 * t + 1] = s;
                    break;
                }
    }
    write_sides(cup, ties, round, out, n);
    char what[80];
    snprintf(what, sizeof what, "round %d drawn %s", round + 1, regional ? "within the regions" : bracket ? "as the bracket's ties" : away ? "with the guests away" : "between two halves");
    log_line(parent, what);
}

/* ---- The League classes: the Coppa Italia, the KNVB Cup, the Coppa Italia Serie C and the Greek Cup ---- */

static const LeagueCup *league_cup(uint32_t obj)
{
    if (!readable(obj)) return NULL;
    uint32_t vt = rd32(g_mem, obj);
    for (size_t i = 0; i < sizeof league_cups / sizeof league_cups[0]; i++)
        if (league_cups[i].vtable == vt) return &league_cups[i];
    return NULL;
}

const SeasonLeagueCup *season_cup_engine_league(uint32_t obj) { return league_cup(obj); }

/* The object plays the engine's knockout this season (+0x2c is 1 only then, or in a season of one title table, which is
 * a season of phases). */
static int ko_layout(uint32_t obj)
{
    return league_cup(obj) && (int32_t)rd32(g_mem, obj + COMP_STAGE_COUNT) == 1 && !season_cup_phases_owns(obj);
}

/* The object plays a season of the engine: its knockout (slice 5) or its phases (slice 23). */
static int engine_layout(uint32_t obj) { return ko_layout(obj) || (league_cup(obj) && season_cup_phases_owns(obj)); }

/* The rules report (season_report.c): the clubs of a League cup in a season of the engine, or -1. Such a season keeps
 * no club in the object's own group (+0x3e is 0, build_ko and season_cup_phases_league_start), so +0x3e says nothing
 * of the cup. A knockout season: the clubs of stage 0, the Cup_Stage of build_ko (Cup_Stage::Cup_Stage 0x522e00
 * keeps its club count at +0x3e, 0x522f25..0x522f38). A season of phases: the row's list in the class's list count
 * (+0xf2, season_cup_phases.c). Found in the expected files of 6 December 2026: the Greek Cup showed 0 clubs. */
int season_cup_engine_report_clubs(uint32_t obj)
{
    if (!engine_layout(obj)) return -1;
    if (!ko_layout(obj)) return (int32_t)rd32(g_mem, obj + CUP_LIST_COUNT);
    uint32_t stages = rd32(g_mem, obj + COMP_STAGES);
    uint32_t ko = readable(stages) ? rd32(g_mem, stages) : 0;
    return readable(ko) ? (int16_t)rd16(g_mem, ko + LEAGUE_CLUBS) : -1;
}

int season_cup_engine_no_fixtures(uint32_t league)
{
    return engine_layout(league) && (int16_t)rd16(g_mem, league + LEAGUE_CLUBS) == 0;
}

static int build_ko(uint32_t self, const LeagueCup *k)
{
    const SeasonCupRow *row = engine_row_of(self);
    if (!row) return 0;
    if (season_cup_engine_groups_row(row)) return season_cup_phases_league_start(self, k);     /* slice 23 */
    int rounds = row->rounds, want = season_cup_engine_clubs(row->entry, rounds), year = (int16_t)rd16(g_mem, self + COMP_YEAR);
    char what[200];
    uint32_t clubs[MAX_CLUBS];
    int n = gather(self, clubs), field = season_cup_engine_field(self, clubs, n, want);
    n = field ? field : season_cup_engine_more(clubs, n, want);
    if (rt_unwinding) return 0;
    int16_t layout[SEASON_CUP_ENGINE_MAX];
    int total = season_cup_engine_fit(row->entry, rounds, n, layout);
    if (!total) {
        snprintf(what, sizeof what, "not applied: %d clubs for %d, the class's groups play", n, want);
        log_line(self, what);
        return 0;
    }
    if (!field) sort_clubs(clubs, n, 1);
    else season_cup_engine_field_fit(self, clubs, n, total);
    n = total;                                          /* the strongest `total` clubs */
    if (field) season_cup_engine_turn(clubs, n);        /* the weakest first: they play the first round */
    else sort_clubs(clubs, n, 0);
    /* The class's knockout table (create_schedule of the knockout stage; its wrap in season_kind_cups.c leaves an
     * engine season's table as the class makes it). */
    uint32_t cnt = game_malloc(8);
    if (!cnt) return 0;
    uint32_t a4[4] = {(uint32_t)k->ko_slot, cnt, cnt + 4, 0};
    uint32_t tmpl = call_this(rd32(g_mem, rd32(g_mem, self) + VT_CREATE_SCHEDULE), self, 4, a4);
    if (rt_unwinding) return 0;
    int c = (int16_t)rd16(g_mem, cnt), first_id = (int16_t)rd16(g_mem, cnt + 4);
    uint32_t t = build_table(tmpl, c, row, layout, year);
    game_free(tmpl);
    game_free(cnt);
    if (rt_unwinding) return 0;
    if (!t) {
        snprintf(what, sizeof what, "not applied: %d rounds do not fit the class's %d knockout dates, the groups play",
                 rounds, c);
        log_line(self, what);
        return 0;
    }
    uint32_t list = game_malloc(4u * (uint32_t)n), table = game_malloc(k->table_size);
    uint32_t sz[1] = {0xb2};                            /* operator new(0xb2) as 0x63f9b3 */
    uint32_t obj = list && table ? call_cdecl(F_NEW, 1, sz) : 0;
    if (rt_unwinding) return 0;
    if (!readable(obj)) {
        game_free(list);
        game_free(table);
        game_free(t);
        log_line(self, "not applied: no memory, the class's groups play");
        return 0;
    }
    for (int i = 0; i < n; i++) wr32(g_mem, list + 4u * (uint32_t)i, clubs[i]);
    /* The arguments of create_knockout_stage (0x63f9fc..0x63fa10): parent, clubs, list, rounds, record, round table,
     * year, stage, 1, first id, 0x14, 0 (Cup::map_fixture_tree, which reads +0x1c and +0x1e), 0, 0, no pots. The
     * stage is 0, the slot it plays in: its fixtures carry it (+0x42), and League::add_result 0x685d30 sends a result
     * to stage [+0x42] only while +0x42 <= +0x30 (0x685ddb..0x685de3, else the box of league.cpp 3214), as do
     * 0x49dba4, 0x49e612 and 0x66397c. The class's stage functions read stage 0 as the knockout (stage_as_knockout). */
    uint32_t args[15] = {self, (uint32_t)n, list, (uint32_t)rounds, rd32(g_mem, self + COMP_RECORD), t, (uint32_t)year,
                         0, 1, (uint32_t)first_id, 0x14, 0, 0, 0, 0};
    call_this(F_CUP_STAGE, obj, 15, args);
    if (rt_unwinding) return 0;
    game_free(list);
    game_free(t);
    if (rt_unwinding) return 0;
    /* The object's own group: no club, an empty table (as create_first_group_table's malloc(0xec)). */
    wr16(g_mem, self + LEAGUE_CLUBS, 0);
    wr32(g_mem, self + LEAGUE_TABLE, table);
    uint32_t stages = rd32(g_mem, self + COMP_STAGES);
    wr32(g_mem, stages, obj);
    wr32(g_mem, stages + 4u * (uint32_t)k->ko_slot, obj);
    wr32(g_mem, self + COMP_STAGE_COUNT, 1);
    wr32(g_mem, self + COMP_STAGE_NOW, 0);
    /* A first round made smaller for want of clubs keeps the real rounds and the rounds in which the strong clubs
     * enter: the clubs that are missing are amateur clubs of divisions that the game does not hold (the Dutch data
     * of 2025 hold 88 clubs with a squad for a real cup of 110; docs/research/2026-12-02-cup-engine-rows.md). */
    season_shape_cup(self, year, rounds, 0);
    int len = snprintf(what, sizeof what, "a knockout of %d rounds, %d clubs (the row: %d)%s, ties", rounds, n, want,
                       n == want ? "" : ", the first round smaller for want of clubs");
    for (int r = 0; r < rounds && len < (int)sizeof what; r++)
        len += snprintf(what + len, sizeof what - (size_t)len, " %d", season_cup_engine_teams(layout, rounds, r) / 2);
    log_line(self, what);
    return 1;
}


/* A season of the class after an engine season: the class's stage count again; the copy of last season's knockout in
 * the class's slot is gone (start_new_season deleted it as slot 0, 0x63f42f). A season of phases (slice 23) leaves an
 * array of CUP_ENGINE_STAGE_SLOTS slots, more than the class's.
 * Issue 242: the array must hold the class's slots before the count says so. A load between the season start and the
 * draw (+0x30 -1, after_constructor) keeps the array that League::load_from_temp_file makes, of the saved +0x2c
 * slots (0x688e53): 1 after a knockout season, 4 in the player's game. The class's groups (create_group_stage 0x5f4220 for stages 0 to
 * 0x12, which writes (+0xc)[stage] at 0x5f43d1) and build_ko (the class's knockout slot 0x13) then wrote past its end,
 * into the next block of the heap: in the player's game the stage count +0x2c of the Johan Cruyff Shield, which its
 * next load read as a count of 0x75458b70 stages ("heap full" at 0x520c8a, Cup::load_from_disk). */
static void groups_again(uint32_t self, const LeagueCup *k)
{
    if ((int32_t)rd32(g_mem, self + COMP_STAGE_COUNT) == k->slots) return;
    int was_ko = ko_layout(self);
    uint32_t stages = rd32(g_mem, self + COMP_STAGES), want = 4u * (uint32_t)k->slots;
    if (readable(stages) && rt_is_block(stages) && rt_block_size(stages) < want) {
        uint32_t old = rt_block_size(stages), grown = game_malloc(want);
        if (rt_unwinding) return;
        if (!grown) return;                     /* no room: the count stays at the slots that the array has */
        memcpy(g_mem + grown, g_mem + stages, old);
        wr32(g_mem, self + COMP_STAGES, grown);
        game_free(stages);
        if (rt_unwinding) return;
        stages = grown;
        char what[80];
        snprintf(what, sizeof what, "the stage array grows from %u to %d slots", old / 4u, k->slots);
        log_line(self, what);
    }
    wr32(g_mem, self + COMP_STAGE_COUNT, (uint32_t)k->slots);
    if (was_ko && readable(stages)) wr32(g_mem, stages + 4u * (uint32_t)k->ko_slot, 0);
}

/* The object's own group (thiscall, no arguments, 1 or 0): in an engine season the knockout or the phases instead. */
static int first_group(void)
{
    uint32_t self = cpu.ecx;
    const LeagueCup *k = league_cup(self);
    if (!k || !readable(rd32(g_mem, self + COMP_STAGES))) return 0;
    /* An object that waits for ever (season_kind_cup_breaks.c) plays no season. */
    if ((int16_t)rd16(g_mem, self + COMP_YEAR) >= SEASON_CUPS_NEVER) return 0;
    groups_again(self, k);
    Cpu saved = cpu;
    int built = build_ko(self, k);
    if (rt_unwinding) return 1;
    cpu = saved;
    if (!built) return 0;
    rt_ret_stdcall(1, 0);
    return 1;
}

void o_0063f250(void);
RT_WRAP(0063f250, engine_ita_first_group)
{
    if (first_group() || rt_unwinding) return;
    o_0063f250();
}

void o_005f3d70(void);
RT_WRAP(005f3d70, engine_hol_first_group)
{
    if (first_group() || rt_unwinding) return;
    o_005f3d70();
}

/* ItaCCup::init_first_group 0x63d5e0 and GreCup::create_table 0x5e9260 (the own group, thiscall, 1 or 0; called by
 * the constructor at 0x63cd85 and 0x5e89e5 and by start_new_season at 0x63d84d and 0x5e94bd). */
void o_0063d5e0(void);
RT_WRAP(0063d5e0, engine_ita_c_first_group)
{
    if (first_group() || rt_unwinding) return;
    o_0063d5e0();
}

void o_005e9260(void);
RT_WRAP(005e9260, engine_gre_first_group)
{
    if (first_group() || rt_unwinding) return;
    o_005e9260();
}

/* 0.7.4 slice 24: the own group of WelLgeCup 0x926700 (called at 0x925fd5 and 0x92696d) and KorLeagueCup 0x66c770 (at
 * 0x66c045 and in start_new_season 0x66c900), thiscall, 1 or 0. */
void o_00926700(void);
RT_WRAP(00926700, engine_wel_first_group)
{
    if (first_group() || rt_unwinding) return;
    o_00926700();
}

void o_0066c770(void);
RT_WRAP(0066c770, engine_kor_first_group)
{
    if (first_group() || rt_unwinding) return;
    o_0066c770();
}

/* create_group_stage (thiscall, stage; 1 or 0): no group of the class in an engine season. */
static int no_class_group(void)
{
    if (!engine_layout(cpu.ecx)) return 0;
    rt_ret_stdcall(1, 1);
    return 1;
}

void o_0063f640(void);
RT_WRAP(0063f640, engine_ita_group_stage)
{
    if (!no_class_group()) o_0063f640();
}

void o_005f4220(void);
RT_WRAP(005f4220, engine_hol_group_stage)
{
    if (!no_class_group()) o_005f4220();
}

void o_0063d9e0(void);
RT_WRAP(0063d9e0, engine_ita_c_group_stage)
{
    if (!no_class_group()) o_0063d9e0();
}

void o_005e9650(void);
RT_WRAP(005e9650, engine_gre_group_stage)
{
    if (!no_class_group()) o_005e9650();
}

void o_00926b00(void);
RT_WRAP(00926b00, engine_wel_group_stage)
{
    if (!no_class_group()) o_00926b00();
}

void o_0066cb60(void);
RT_WRAP(0066cb60, engine_kor_group_stage)
{
    if (!no_class_group()) o_0066cb60();
}

/* advance_stage (vtable +0x28, thiscall () ret 0; ItaCCup 0x63d950, GreCup 0x5e95c0): in a season of phases the next
 * phase (season_cup_phases.c); League::update_for_date calls it while +0x30 < +0x2c - 1 once every stage up to +0x30
 * is complete. */
void o_0063d950(void);
RT_WRAP(0063d950, engine_ita_c_advance)
{
    if (season_cup_phases_advance(cpu.ecx)) {
        if (!rt_unwinding) rt_ret_cdecl(cpu.eax);
        return;
    }
    o_0063d950();
}

void o_005e95c0(void);
RT_WRAP(005e95c0, engine_gre_advance)
{
    if (season_cup_phases_advance(cpu.ecx)) {
        if (!rt_unwinding) rt_ret_cdecl(cpu.eax);
        return;
    }
    o_005e95c0();
}

void o_00926a70(void);
RT_WRAP(00926a70, engine_wel_advance)
{
    if (season_cup_phases_advance(cpu.ecx)) {
        if (!rt_unwinding) rt_ret_cdecl(cpu.eax);
        return;
    }
    o_00926a70();
}

void o_0066cad0(void);
RT_WRAP(0066cad0, engine_kor_advance)
{
    if (season_cup_phases_advance(cpu.ecx)) {
        if (!rt_unwinding) rt_ret_cdecl(cpu.eax);
        return;
    }
    o_0066cad0();
}

/* Comp::build_match_date_list 0x48d500 (the Schedule tab, scout duty) asks create_schedule (vtable +0x3c) for each
 * stage from -1 to +0x2c - 1 (0x48d5b0..0x48d9cb) and reads a table of match days (*out not 0) or of rounds (*out 0,
 * 0x48d5d3), skipping a count of 0 (0x48d5e3). In the engine's knockout season +0x2c is 1, so it asks -1 (the own
 * group's match days) and 0, for which the class gives a group table (stage below 7, 0x63ec5a). Here stage -1 gives no
 * match day, and stage 0 a copy of the knockout's rounds (the stage's +0xa3, +0x3c rounds). set_up_rules (0x63f38b,
 * 0x5f3eb6) asks -1 with the count at +0xa9 before the season's groups or knockout are made, so it keeps its table.
 * In a season of phases (slice 23) a stage that is a knockout gives its rounds and a group stage none (its match days
 * are the League_Stage's own). */
static uint32_t knockout_rounds(uint32_t ko, uint32_t count_ptr, uint32_t first_ptr, uint32_t out_ptr, uint32_t was)
{
    int n = (int16_t)rd16(g_mem, ko + CUP_ROUND_COUNT);
    uint32_t from = rd32(g_mem, ko + CUP_ROUNDS);
    if (n < 1 || n > SEASON_CUP_ENGINE_MAX || !readable(from)) return 0;
    uint32_t t = game_malloc((uint32_t)n * ROUND_SIZE);
    if (!t || rt_unwinding) return 0;
    memcpy(g_mem + t, g_mem + from, (size_t)n * ROUND_SIZE);
    game_free(was);
    if (rt_unwinding) return 0;
    cpu.eax = t;
    wr16(g_mem, count_ptr, (uint16_t)n);
    if (readable(first_ptr)) wr16(g_mem, first_ptr, 0);
    if (readable(out_ptr)) wr32(g_mem, out_ptr, 0);
    return t;
}

void season_cup_engine_schedule(uint32_t self, uint32_t stage, uint32_t count_ptr, uint32_t first_ptr,
                                uint32_t out_ptr)
{
    if (season_cup_engine_template || !readable(count_ptr) || count_ptr == self + 0xa9u) return;
    /* HolCup between its season start and its draw: start_new_season deleted the knockout of slot 0 and set +0x30 to
     * -1 (0x5f3f75..0x5f3f95), and a load in that gap leaves slot 0 unset (0x688e53). No stage to read then. */
    if (!engine_layout(self) || (int32_t)rd32(g_mem, self + COMP_STAGE_NOW) < 0) return;
    uint32_t stages = rd32(g_mem, self + COMP_STAGES);
    int s = stage == 0xffu ? -1 : (int)stage;
    if (s < 0 || (ko_layout(self) && s != 0) || s >= (int32_t)rd32(g_mem, self + COMP_STAGE_COUNT)) {
        if (s < 0) wr16(g_mem, count_ptr, 0);
        return;
    }
    uint32_t st = readable(stages) ? rd32(g_mem, stages + 4u * (uint32_t)s) : 0;
    if (!readable(st) || (!ko_layout(self) && season_cup_phases_stage_kind(self, s) != 'K')) {
        wr16(g_mem, count_ptr, 0);                      /* a group stage, or a stage not made yet: no round */
        return;
    }
    knockout_rounds(st, count_ptr, first_ptr, out_ptr, cpu.eax);
}

/* ItaCCup::create_schedule 0x63cf90 and GreCup::create_schedule 0x5e8bf0 (vtable +0x3c; thiscall: stage, short
 * *count, short *first, int *out; ret 0x10): a stage of 0xf or more gives the knockout table (0x63cf9a), of 0xa
 * GreCup's (0x5e8bf0). In a season of phases the stages after the class's slots are the engine's: a read of the dates
 * of such a stage is answered here and not by the class. */
static int schedule_wrap(uint32_t self, const LeagueCup *k)
{
    uint32_t stage = rt_arg(0) & 0xffu, count = rt_arg(1), first = rt_arg(2), out = rt_arg(3);
    if (season_cup_engine_template || !k || !readable(count) || count == self + 0xa9u || stage == 0xffu ||
        (int)stage < k->slots || !season_cup_phases_owns(self))
        return 0;
    wr16(g_mem, count, 0);
    cpu.eax = 0;
    season_cup_engine_schedule(self, stage, count, first, out);
    if (rt_unwinding) return 1;
    rt_ret_stdcall(cpu.eax, 4);
    return 1;
}

/* ItaCCup::create_schedule 0x63cf90, in the wrap of season_ita_c_playoff.c (the Serie C era). 1 when the engine answered
 * the call (the return is done). */
int season_cup_engine_ita_c_schedule(void (*original)(void))
{
    uint32_t self = cpu.ecx, stage = rt_arg(0) & 0xffu, count = rt_arg(1), first = rt_arg(2), out = rt_arg(3);
    if (schedule_wrap(self, league_cup(self)) || rt_unwinding) return 1;
    original();
    if (!rt_unwinding) season_cup_engine_schedule(self, stage, count, first, out);
    return 0;
}

void o_005e8bf0(void);
RT_WRAP(005e8bf0, engine_gre_schedule)
{
    uint32_t self = cpu.ecx, stage = rt_arg(0) & 0xffu, count = rt_arg(1), first = rt_arg(2), out = rt_arg(3);
    if (schedule_wrap(self, league_cup(self)) || rt_unwinding) return;
    o_005e8bf0();
    if (!rt_unwinding) season_cup_engine_schedule(self, stage, count, first, out);
}

/* WelLgeCup 0x9261e0 (a stage of 5 or more the knockout, 0x9261f1) and KorLeagueCup 0x66c240 (1 or more, 0x66c251). */
void o_009261e0(void);
RT_WRAP(009261e0, engine_wel_schedule)
{
    uint32_t self = cpu.ecx, stage = rt_arg(0) & 0xffu, count = rt_arg(1), first = rt_arg(2), out = rt_arg(3);
    if (schedule_wrap(self, league_cup(self)) || rt_unwinding) return;
    o_009261e0();
    if (!rt_unwinding) season_cup_engine_schedule(self, stage, count, first, out);
}

void o_0066c240(void);
RT_WRAP(0066c240, engine_kor_schedule)
{
    uint32_t self = cpu.ecx, stage = rt_arg(0) & 0xffu, count = rt_arg(1), first = rt_arg(2), out = rt_arg(3);
    if (schedule_wrap(self, league_cup(self)) || rt_unwinding) return;
    o_0066c240();
    if (!rt_unwinding) season_cup_engine_schedule(self, stage, count, first, out);
}

/* The class's functions with a stage argument tell a group (below the knockout slot) from the knockout: the fate news
 * (ItaCup 0x63f130, HolCup 0x5f3c50, ItaCCup 0x63d4c0, GreCup 0x5e9140; stage at [esp+0xc], 0x63f134, 0x63d4c4,
 * 0x5e9144), the staff records (0x63ff00, 0x5f4d40, 0x63e270, 0x5e9ca0; 0x63ff05, 0x63e275, 0x5e9ca5) and the club
 * progress (0x640480, 0x5f5390, 0x63e7f0, 0x5ea2d0; [esp+0xc] after one push, 0x64048e, 0x63e7fe, 0x5ea2de). In the
 * engine's knockout season the knockout plays as stage 0, so these read stage 0 as the knockout slot. In a season of
 * phases a knockout stage reads as the knockout slot and a group stage as a group (a slot below the knockout's: the
 * class uses the group's number only to compare it, 0x63d4c4). arg: the stack slot of the stage. Returns the stage. */
static int stage_as_knockout(int arg)
{
    const LeagueCup *k = league_cup(cpu.ecx);
    uint32_t at = cpu.esp + 4u + 4u * (uint32_t)arg;
    int s = (int8_t)g_mem[at];
    if (!k) return s;
    if (ko_layout(cpu.ecx) && s == 0) g_mem[at] = (uint8_t)k->ko_slot;
    else if (s >= 0 && season_cup_phases_owns(cpu.ecx)) {
        int kind = season_cup_phases_stage_kind(cpu.ecx, s);
        if (kind == 'K') g_mem[at] = (uint8_t)k->ko_slot;
        else if (kind == 'G' && s >= k->ko_slot) g_mem[at] = (uint8_t)(k->ko_slot - 1);
    }
    return s;
}

/* The staff records of a knockout read the round table of the knockout slot (+0xc)[ko_slot] (ItaCup 0x63ffc8,
 * ItaCCup 0x63e338, GreCup 0x5e9d68: the code of the next round, +0x6f of the fixture's round). In a season of
 * phases the slot holds the knockout stage of the call while the original runs. */
static uint32_t alias_slot(int s, uint32_t *old)
{
    const LeagueCup *k = league_cup(cpu.ecx);
    *old = 0;
    if (!k || s < 0 || ko_layout(cpu.ecx) || season_cup_phases_stage_kind(cpu.ecx, s) != 'K') return 0;
    uint32_t arr = rd32(g_mem, cpu.ecx + COMP_STAGES);
    if (!readable(arr)) return 0;
    *old = rd32(g_mem, arr + 4u * (uint32_t)k->ko_slot);
    wr32(g_mem, arr + 4u * (uint32_t)k->ko_slot, rd32(g_mem, arr + 4u * (uint32_t)s));
    return arr + 4u * (uint32_t)k->ko_slot;
}

void o_0063f130(void);
RT_WRAP(0063f130, engine_ita_fate_news)
{
    stage_as_knockout(2);
    o_0063f130();
}

void o_005f3c50(void);
RT_WRAP(005f3c50, engine_hol_fate_news)
{
    stage_as_knockout(2);
    o_005f3c50();
}

void o_0063d4c0(void);
RT_WRAP(0063d4c0, engine_ita_c_fate_news)
{
    stage_as_knockout(2);
    o_0063d4c0();
}

void o_005e9140(void);
RT_WRAP(005e9140, engine_gre_fate_news)
{
    stage_as_knockout(2);
    o_005e9140();
}

void o_009265e0(void);                 /* WelLgeCup: the stage at [esp+0xc], 0x9265e0 */
RT_WRAP(009265e0, engine_wel_fate_news)
{
    stage_as_knockout(2);
    o_009265e0();
}

void o_0066c650(void);                 /* KorLeagueCup: 0x66c650 */
RT_WRAP(0066c650, engine_kor_fate_news)
{
    stage_as_knockout(2);
    o_0066c650();
}

static void staff_records(void (*original)(void))
{
    uint32_t old = 0, at = alias_slot(stage_as_knockout(2), &old);
    original();
    if (at) wr32(g_mem, at, old);                       /* the slot's own stage back, unwinding too */
}

void o_0063ff00(void);
RT_WRAP(0063ff00, engine_ita_staff_records) { staff_records(o_0063ff00); }

void o_005f4d40(void);
RT_WRAP(005f4d40, engine_hol_staff_records) { staff_records(o_005f4d40); }

void o_0063e270(void);
RT_WRAP(0063e270, engine_ita_c_staff_records) { staff_records(o_0063e270); }

void o_005e9ca0(void);
RT_WRAP(005e9ca0, engine_gre_staff_records) { staff_records(o_005e9ca0); }

void o_009271e0(void);                 /* [esp+0xc] at 0x9271e0; the next round's code from slot 5, 0x9272a8 */
RT_WRAP(009271e0, engine_wel_staff_records) { staff_records(o_009271e0); }

void o_0066d090(void);                 /* [esp+0xc] at 0x66d090; slot 1, 0x66d15b */
RT_WRAP(0066d090, engine_kor_staff_records) { staff_records(o_0066d090); }

void o_00640480(void);
RT_WRAP(00640480, engine_ita_club_progress)
{
    stage_as_knockout(1);
    o_00640480();
}

void o_005f5390(void);
RT_WRAP(005f5390, engine_hol_club_progress)
{
    stage_as_knockout(1);
    o_005f5390();
}

void o_0063e7f0(void);
RT_WRAP(0063e7f0, engine_ita_c_club_progress)
{
    stage_as_knockout(1);
    o_0063e7f0();
}

void o_005ea2d0(void);
RT_WRAP(005ea2d0, engine_gre_club_progress)
{
    stage_as_knockout(1);
    o_005ea2d0();
}

void o_00927760(void);                 /* [esp+0xc] after one push, 0x92776e */
RT_WRAP(00927760, engine_wel_club_progress)
{
    stage_as_knockout(1);
    o_00927760();
}

void o_0066d650(void);                 /* 0x66d65e */
RT_WRAP(0066d650, engine_kor_club_progress)
{
    stage_as_knockout(1);
    o_0066d650();
}

/* record_season_honours (vtable +0x30; ItaCCup 0x63d770, GreCup 0x5e93e0: a jump to slot +0x30 of the stage in the
 * knockout slot, 0x63d773, 0x5e93e3; League::update_for_date calls it at the season's end with no argument). In a
 * season of phases the knockout slot holds the final's stage while it runs. A season of phases whose phase could not
 * be built (season_cup_phases.c, phases_failed) played no final, so no honours. */
static void honours(void (*original)(void))
{
    const LeagueCup *k = league_cup(cpu.ecx);
    uint32_t final = k ? season_cup_phases_final(cpu.ecx) : 0, arr = rd32(g_mem, cpu.ecx + COMP_STAGES), old = 0;
    /* The phases built the season (the object's own group has no club, as in season_cup_phases_league_start; the
     * class's own form fills it) but no final: a phase was not built. The knockout slot may hold any stage then (a
     * group, a knockout of an early phase, nothing). */
    if (k && !final && engine_on() && season_cup_engine_groups_row(engine_row_of(cpu.ecx)) &&
        (int16_t)rd16(g_mem, cpu.ecx + LEAGUE_CLUBS) == 0) {
        log_line(cpu.ecx, "no final this season: no honours");
        rt_ret_cdecl(cpu.eax);
        return;
    }
    uint32_t at = final && readable(arr) ? arr + 4u * (uint32_t)k->ko_slot : 0;
    if (at) {
        old = rd32(g_mem, at);
        wr32(g_mem, at, final);
    }
    original();
    if (at) wr32(g_mem, at, old);                       /* the slot's own stage back, unwinding too */
}

void o_0063d770(void);
RT_WRAP(0063d770, engine_ita_c_honours) { honours(o_0063d770); }

void o_00926890(void);                 /* slot 5, 0x926893 */
RT_WRAP(00926890, engine_wel_honours) { honours(o_00926890); }

/* KorLeagueCup's is the shared 0x595160 (a jump to slot +0x30 of stage 1; its wrap is in season_cup_groups.c). */
int season_cup_engine_kor_honours(void (*original)(void))
{
    const LeagueCup *k = league_cup(cpu.ecx);
    if (!k) return 0;
    honours(original);
    return 1;
}
/* The Greek Cup's honours 0x5e93e0, in the wrap of season_bra_third.c (other classes use the function too). */
void season_cup_engine_gre_honours(void (*original)(void)) { honours(original); }

/* GreCup::set_fixture_substitutes 0x5ea3d0 (thiscall, fixture; ret 4; its wrap is in season_kind_subs.c): the
 * substitutes of a fixture of the knockout (fixture +0x30 is 0xa: +0x4d low byte 0x77, 0x5ea3d4..0x5ea3e8) and of a
 * group (0x37, 0x5ea3ef..0x5ea3fc). In an engine season the stage of the fixture tells the two, as
 * stage_as_knockout: 1 a knockout, 0 a group, -1 not an engine season (the original's test stands). After the
 * original, the wrap writes the word of the stage's kind (the original's 0x77 or 0x37). */
int season_cup_engine_ko_fixture(uint32_t comp, uint32_t fixture)
{
    if (!engine_on() || !readable(fixture) || !league_cup(comp)) return -1;
    int s = (int16_t)rd16(g_mem, fixture + 0x30);
    if (ko_layout(comp)) return s == 0;
    if (!season_cup_phases_owns(comp)) return -1;
    int kind = season_cup_phases_stage_kind(comp, s);
    return kind ? kind == 'K' : -1;
}

/* After the constructor (thiscall: year, record; ret 8), which loads a saved object: a knockout season's array of one
 * slot (load_from_temp_file 0x688e53) gets the class's slots, with the knockout in slot 0 and in the class's slot; a
 * season of phases gets CUP_ENGINE_STAGE_SLOTS slots. */
static void after_constructor(uint32_t self)
{
    if (!engine_on()) return;
    const LeagueCup *k = league_cup(self);
    if (!k) return;
    uint32_t eax = cpu.eax;
    if (season_cup_phases_owns(self) && (int32_t)rd32(g_mem, self + COMP_STAGE_NOW) >= 0) {
        season_cup_phases_after_load(self);
        if (rt_unwinding) return;
    } else {
        /* +0x30 is -1 between HolCup's season start (0x5f3f95) and its draw (0x5f4034): a save then holds no stage,
         * and the array of one slot that the load makes is not cleared (0x688e53), so there is no knockout to put
         * back. */
        if (!ko_layout(self) || (int32_t)rd32(g_mem, self + COMP_STAGE_NOW) < 0) return;
        uint32_t old = rd32(g_mem, self + COMP_STAGES), ko = readable(old) ? rd32(g_mem, old) : 0;
        if (!readable(ko)) return;
        uint32_t big = game_malloc(4u * (uint32_t)k->slots);
        if (!big || rt_unwinding) return;
        wr32(g_mem, big, ko);
        wr32(g_mem, big + 4u * (uint32_t)k->ko_slot, ko);
        wr32(g_mem, self + COMP_STAGES, big);
        game_free(old);
        if (rt_unwinding) return;
    }
    /* The load makes no own table for a League of no club (+0x3e 0 at 0x6889e2: +0xb1 = 0 at 0x688e06), and
     * League::update_for_date 0x6847c0 then only updates the stages (its +0xb1 read at 0x684837): the season would
     * never end after a load (run save3 of tests/seasons/cup_engine_run.py, the 2026/27 editions never started). The
     * empty own table again, as build_ko makes it. */
    if (!readable(rd32(g_mem, self + LEAGUE_TABLE))) {
        uint32_t table = game_malloc(k->table_size);
        if (rt_unwinding) return;
        if (table) wr32(g_mem, self + LEAGUE_TABLE, table);
    }
    cpu.eax = eax;
}

void o_0063e900(void);
RT_WRAP(0063e900, engine_ita_constructor)
{
    uint32_t self = cpu.ecx;
    o_0063e900();
    if (!rt_unwinding) after_constructor(self);
}

void o_005f3450(void);
RT_WRAP(005f3450, engine_hol_constructor)
{
    uint32_t self = cpu.ecx;
    o_005f3450();
    if (!rt_unwinding) after_constructor(self);
}

/* ItaCCup's constructor 0x63cc40 has its wrap in season_kind_cup_breaks.c, which calls this after it. */
void season_cup_engine_after_constructor(uint32_t self)
{
    if (!rt_unwinding) after_constructor(self);
}

void o_005e88a0(void);
RT_WRAP(005e88a0, engine_gre_constructor)
{
    uint32_t self = cpu.ecx;
    o_005e88a0();
    if (!rt_unwinding) after_constructor(self);
}

/* The UEFA Nations League in the game (0.6.0 slice 28, season_nl.h). Research and evidence:
 * docs/research/2026-10-18-nations-league.md (the design), 2026-10-18-nations-league-class.md (the class
 * euro_champ_qual, named "class doc" below) and 2026-10-18-national-team-comps.md ("nations doc").
 *
 * The object. One object of the class euro_champ_qual (constructor 0x57ce10, size 0x102, vtable 0x96a0d4) holds
 * every league of an edition: the League object is group A1 and stage[0..G-2] are the other groups, in the
 * order of the leagues (class doc 10, "One object or four"). The quarter-finals, the play-offs, the finals of four and
 * the late ties are the stages after them (held_groups below). It takes the
 * record "Asian Cup Qualifying" (record 444 in the 3.9.68 data), the one nation competition record that no
 * code of the original reads and that has no history (nations doc 5.5), through the shared module
 * season_comps.h, in league table entry 1 (create_other_int_comps 0x830ac0, update day 15 August).
 *
 * The class runs its own daily update (0x57fd60): on its draw day it calls collect_entrants 0x57f600, the draw
 * 0x57dab0, the table of group one 0x57e7e0, the fixtures, the group stages 0x57ed10 (eight, `cmp edi, 8` at
 * 0x57ff34) and the runners-up stage 0x57f920. These are direct calls (class doc 0, point 3), so the wraps
 * below test the object: for the Nations League the entrants and the runners-up do nothing, the draw writes the
 * groups of the edition into the draw grid +0xf7, the group sizes come from that draw, and the site at 0x57ff34
 * makes G - 1 group stages. A vtable copy changes start_new_season (slot 2), update_for_date (slot 5),
 * advance_stage (slot 10, the finals), the history (slot 12) and the round template (slot 15), and takes the
 * League base functions for the slots that feed the European Championship (slots 14, 17, 18, 23, 26, 28, 29,
 * 30 and 37, class doc 10).
 *
 * The leagues of each nation. The first edition of a game takes the real leagues and groups of the edition
 * (season_nl_tiers). A later edition takes the leagues from the results of the one before (season_nl_rules.c):
 * start_new_season keeps the tables of the edition that ended, so the save holds them until the draw of the
 * next edition, which reads them, then clears them with the original start_new_season 0x57eb20. The save needs
 * no new field.
 *
 * Every function here acts only in a season game (season_comps_on) and on the Nations League object. */
#include "win.h"
#include "season_english.h"
#include "season.h"
#include "season_change.h"
#include "season_club_chain_game.h"
#include "season_comps.h"
#include "season_intl.h"
#include "season_nl.h"
#include "season_shape.h"
#include "season_wcq26.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define RECORD_NAME "Asian Cup Qualifying"
#define ENTRY 1                         /* create_other_int_comps 0x830ac0 (nations doc 6) */
#define QUAL_CTOR 0x0057ce10u           /* thiscall (year, record), ret 8 */
#define QUAL_SIZE 0x102u                /* operator new at 0x830d15 */
#define QUAL_VTABLE 0x0096a0d4u
#define LEAGUE_VTABLE 0x0096d020u       /* League (written at 0x68227e) */
#define VTABLE_SLOTS 45
#define QUAL_SET_UP_RULES 0x0057e8f0u   /* thiscall (), returns 1: rules, draw date, template (slot 35) */
#define QUAL_START 0x0057eb20u          /* start_new_season, thiscall () */
#define QUAL_UPDATE 0x0057fd60u         /* update_for_date, thiscall (today, full), ret 8 */
#define LEAGUE_FATE_TEXT 0x0048c6d0u    /* Comp::build_fate_news_text, slot 18 of the League, ret 0x28 */
#define GROUP_NEWS 0x004b4590u          /* comp_util_write_group_qualify_news, cdecl, 6 arguments */

#define GAME_NEW 0x00944cf1u            /* operator new, cdecl (size) */
#define GAME_MALLOC 0x00944e46u         /* malloc, cdecl (size) */
#define GAME_FREE 0x009452cau           /* free, cdecl (block) */
#define GAME_RANDOM 0x0090cfc0u         /* random, cdecl (n): 0 to n - 1 */
#define DATE_NEW 0x00549f70u            /* Date::Date, thiscall (day, month0, year, weekday or 0xffff), ret 0x10 */
#define NATIONAL_TEAM 0x0053b3d0u       /* cdecl (nation record) */
#define TABLE_SORT 0x006827d0u          /* League table sort, thiscall (0) */
#define CUP_STAGE_NEW 0x00522e00u       /* Cup_Stage ctor, thiscall, 15 arguments */
#define CUP_START 0x0051c800u           /* Cup::set_up_round, thiscall (0) */
#define ROUND_DATE 0x0068a160u          /* league_round_set_date, cdecl (rounds, i, day, month0, yoff, weekday,
                                           flag, year, 0) */
#define ROUND_MATCH 0x0068a1c0u         /* league_round_set_match_slot, cdecl (rounds, i, 0, -1, -1, -1, 0) */
#define CUP_FIRST_DATE 0x00521e60u      /* cup_set_round_draw_date, cdecl (rec, round, day, month0, yoff, weekday, year) */
#define CUP_LAST_DATE 0x00521eb0u       /* cup_set_round_match_date, cdecl (rec, round, day, month0, yoff, weekday,
                                           time, year, venue) */
#define CUP_SLOT 0x00521f10u            /* cdecl (rec, round, slot, weekday, time, 3, flag) */
#define LEAGUE_RESULT 0x00686940u       /* League slot 17, thiscall (team, status, stage, &code, fixture, arg), ret 0x18 */
#define COMP_TABLE 0x00adadfcu          /* competition objects by record id (0x5196d3) */
#define WC_EUROPE_KEY 0x9cf780u         /* key id of the World Cup European section (season_wcq26.c) */
#define F_CUP_ROWS 0xa7u                /* Cup: 6 bytes a team in the order of the list, +5 status (0x522f30..) */
#define CUP_TIES 64                     /* a bound for the rows of a Cup_Stage */
#define QUAL_CLEAR 0x0090fbe0u          /* the class's slot 12: clear_competition_for_comp_clubs, thiscall () */

#define NATIONS 0xae23a8u               /* nation records, 0x122 bytes */
#define NATION_COUNT 0xae2350u
#define NATION_SIZE 0x122u
#define NATION_NAME 0x4u
#define NATION_CONTINENT 0x71u
#define NATION_REPUTATION 0x8eu
#define CONTINENT_EUROPE 0x9cfa10u
#define CLUBS 0xae23b4u                 /* club records, 0x245 bytes (0x53b4c2..0x53b4e0) */
#define CLUB_COUNT 0xae235cu
#define CLUB_SIZE 0x245u
#define CLUB_NATION 0x53u
#define GAME_YEAR 0xae2c92u
#define EURO_QUAL_KEY 0x9cf784u          /* key id of "European Championship Qualifying" (0x606e24) */
#define COMP_RECORDS 0xae23d0u          /* comp records, 0x6b bytes */
#define COMP_RECORD_COUNT 0xae2378u     /* s32: club, nation and friendly records (new-comp-records doc 1.3) */
#define COMP_RECORD_SIZE 0x6bu
#define REC_SHORT 0x38u
#define REC_SHORT_ROOM 0x1bu
#define REC_CONTINENT 0x59u
#define REC_COLOURS_END 0x69u           /* +0x59 continent, +0x5d nation, +0x61 and +0x65 colours */
#define REC_NATION 0x5du

/* Object fields (class doc 2 and 3). */
#define F_RECORD 0x4u
#define F_STAGES 0xcu
#define F_STAGE_COUNT 0x2cu
#define F_STAGE 0x30u                   /* current stage */
#define F_YEAR 0x40u
#define F_DRAWN 0x45u                   /* 1 after the draw (0x57fe1d) */
#define F_FINISHED 0xddu                /* 1 once the League object's own table is done (0x689c06) */
#define F_TABLE 0xb1u                   /* League table: rows of 0x3b bytes (0x57e7f7..0x57e803) */
#define F_TEAMS 0x3eu
#define F_DRAW_DAY 0xb6u                /* word: day of the year of the draw (0x57e98f) */
#define F_DRAW_YEAR 0xb8u               /* word: its year offset from +0x40 (0x57e9aa) */
#define F_TEMPLATE 0xbau                /* round template (0x57e9b8) */
#define F_GRID 0xf7u                    /* the draw grid: 6 dwords a group (0x57edbe..0x57eddb) */
#define F_LAST_GROUP 0xffu              /* byte: index of the last group stage (0x57cea2) */
#define F_RUNNERS_UP 0x100u             /* byte (0x57cea9) */
#define F_PLAYOFF 0x101u                /* byte (0x57ceb0) */
#define ROW_SIZE 0x3bu
#define ROW_POINTS 0x19u                /* word: points of the overall table (comparator 0x683466) */
#define ROUND_SIZE 0x68u                /* cup round record */
#define LEAGUE_ROUND 0x41u              /* league round record (0x68a160) */

#define MAX_GROUPS 20
#define GROUP_ROOM 6                    /* draw grid places a group (0x57dabb) */

/* ---- Helpers ---- */

static int logging(void)
{
    static int on = -1;
    if (on < 0) {
        const char *v = getenv("RECOMP_SEASON_NL_LOG");
        on = v && *v == '1';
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

static uint32_t vcall(uint32_t self, uint32_t slot, int nargs, const uint32_t *args)
{
    return call_this(rd32(g_mem, rd32(g_mem, self) + slot), self, nargs, args);
}

static uint32_t game_malloc(uint32_t size)
{
    uint32_t a[1] = {size};
    uint32_t p = call_cdecl(GAME_MALLOC, 1, a);
    if (readable(p)) memset(g_mem + p, 0, size);
    return readable(p) ? p : 0;
}

static void game_free(uint32_t p)
{
    uint32_t a[1] = {p};
    if (p) call_cdecl(GAME_FREE, 1, a);
}

static int random_below(int n)
{
    if (n <= 1) return 0;
    uint32_t a[1] = {(uint32_t)n};
    int r = (int16_t)call_cdecl(GAME_RANDOM, 1, a);
    return r < 0 || r >= n ? 0 : r;
}

static int year_of(uint32_t comp) { return (int16_t)rd16(g_mem, comp + F_YEAR); }

/* The day of the year of a date (Date::Date 0x549f70 with weekday 0xffff: no move, 0x54a0f2): +0 of the Date.
 * The game compares dates by year (+2) and day of the year (+0), as update_for_date does (0x57fdcf..0x57fdf0). */
int season_nl_day_of_year(int day, int month1, int year)
{
    uint32_t d = game_malloc(8);
    if (!d || rt_unwinding) return 0;
    uint32_t a[4] = {(uint32_t)day, (uint32_t)(month1 - 1), (uint32_t)year, 0xffffu};
    call_this(DATE_NEW, d, 4, a);
    int doy = rt_unwinding ? 0 : (int16_t)rd16(g_mem, d);
    game_free(d);
    return doy;
}

/* ---- Nations ---- */

static int nation_count(void) { return (int)rd32(g_mem, NATION_COUNT); }
static uint32_t nation_at(int id) { return rd32(g_mem, NATIONS) + (uint32_t)id * NATION_SIZE; }

static int european(int id)
{
    uint32_t cont = rd32(g_mem, nation_at(id) + NATION_CONTINENT);
    return readable(cont) && rd32(g_mem, cont) == rd32(g_mem, CONTINENT_EUROPE);
}

int season_nl_nation_of_club(uint32_t club)
{
    if (!readable(club)) return -1;
    uint32_t n = rd32(g_mem, club + CLUB_NATION), base = rd32(g_mem, NATIONS);
    if (!readable(n) || n < base || (n - base) % NATION_SIZE) return -1;
    int id = (int)((n - base) / NATION_SIZE);
    return id < nation_count() ? id : -1;
}

/* 1 when the nation has a continent (nation +0x71). The data keeps nations with no continent (-1 or -2), such as
 * Martinique, Guadeloupe, Bonaire, French Guiana, Sint Maarten and Netherlands Antilles in the October 2022
 * database; NationalTeams gives them no squad sizes (0x775520 reads 0 for each kind), so the top-up 0x90dae0 gives
 * their national team no players and init_match 0x6b7f20 stops at match_eng.cpp 612 or 652 (fewer than 11 at
 * 0x6b89be): Martinique in its first CONCACAF Nations League match of 2023/24 in a 2022 start. The field is a
 * pointer after the load's id pass and an id before it (the draw at game creation). The first form of this test
 * took NULL for continent id 0, so after the pass the nations with no continent still played: Bonaire, French
 * Guiana, Guadeloupe, Martinique and Saint-Martin in the 2019-20 CONCACAF Nations League (gate (a) run 7, 2018
 * start, where the national fill gave them squad sizes). */
int season_nl_nation_can_play(int id)
{
    if (id < 0 || id >= nation_count()) return 0;
    uint32_t c = rd32(g_mem, nation_at(id) + NATION_CONTINENT);
    if (readable(c)) return 1;
    /* After the id pass a continent id below 0 is NULL (0x5315a0), so NULL is no continent; before it the field is
     * the id, and 0 is a continent. The pass has run when any nation holds a pointer there. */
    for (int k = 0; k < nation_count(); k++)
        if (readable(rd32(g_mem, nation_at(k) + NATION_CONTINENT))) return 0;
    return (int32_t)c >= 0;
}

/* The national team of a nation: national_team 0x53b3d0 gives the club of the nation's row, which in some
 * season databases is an empty club with no nation (docs/research/2026-10-18-international.md, "Finals that
 * start before their qualifying ends"). Then the national team rows (from clubs - 2 * nations, 0x53b4c2) are
 * searched for the club whose nation is this one. 0 when none. */
uint32_t season_nl_nation_team(int id)
{
    uint32_t a[1] = {nation_at(id)};
    uint32_t c = call_cdecl(NATIONAL_TEAM, 1, a);
    if (rt_unwinding) return 0;
    if (season_nl_nation_of_club(c) == id) return c;
    int clubs = (int)rd32(g_mem, CLUB_COUNT), nations = nation_count();
    uint32_t base = rd32(g_mem, CLUBS);
    for (int i = clubs - 2 * nations; i >= 0 && i < clubs - nations; i++) {
        uint32_t club = base + (uint32_t)i * CLUB_SIZE;
        if (season_nl_nation_of_club(club) == id) return club;
    }
    return 0;
}

/* A name of the table ("Czech Republic/Czechia") against a name of the data. The table is UTF-8, the data
 * Windows-1252 (season_change_latin1). */
static int name_matches(const char *names, const char *data)
{
    char buf[128];
    snprintf(buf, sizeof buf, "%s", names);
    season_change_latin1(buf);
    char *p = buf;
    while (p && *p) {
        char *slash = strchr(p, '/');
        if (slash) *slash = 0;
        if (!strcmp(p, data)) return 1;
        p = slash ? slash + 1 : NULL;
    }
    return 0;
}

/* The nation of a table name "Old/New": the latest name first. A database can hold the old record and a record
 * with the new name (December 2025: nation 66 "FYR of Macedonia", with no clubs and no players, and nation 229
 * "North Macedonia"), and a first match by id took the old record: its national team had no squad, and the first
 * 2026-27 match stopped at virtual_staff.cpp 195 (VIRTUAL_STAFF::fill_fixture_squads 0x90d2f0, box at 0x90d4c1:
 * fewer than 15 filled squad slots of +0xd7 after the virtual players). A database with the old name only (and
 * slice 27's rename, season_intl.c) still finds it by the earlier name. */
static int nation_by_name(const char *names)
{
    char buf[128], *alt[8];
    int n = 0;
    snprintf(buf, sizeof buf, "%s", names);
    season_change_latin1(buf);
    for (char *p = buf; p && *p && n < 8;) {
        char *slash = strchr(p, '/');
        if (slash) *slash = 0;
        alt[n++] = p;
        p = slash ? slash + 1 : NULL;
    }
    /* A nation that can play first: the season databases from 2013 keep the dissolved Netherlands Antilles (no
     * continent) beside Curaçao, so "Curaçao/Netherlands Antilles" takes Curaçao there and the Antilles only in
     * the data that has no Curaçao. */
    int any = -1;
    for (int k = n - 1; k >= 0; k--)
        for (int id = 0; id < nation_count(); id++)
            if (!strcmp(alt[k], season_english_field(nation_at(id), NATION_NAME))) {
                if (season_nl_nation_can_play(id)) return id;
                if (any < 0) any = id;
            }
    return any;
}

int season_nl_nation_by_name(const char *names) { return nation_by_name(names); }

/* ---- Editions ---- */

/* One object per confederation: the UEFA Nations League and the CONCACAF Nations League (part b). Each holds its
 * own edition after the table (`repeat`). */
typedef struct {
    const char *confed;
    const SeasonCompDef *def;
    SeasonNlEdition repeat;     /* an edition after the table, or with changing rules off */
    uint32_t log_state;         /* test log: the state of the edition last written */
} NlConf;

extern const SeasonCompDef season_nl_comp, season_nl_concacaf_comp;
static NlConf confs[] = {{"UEFA", &season_nl_comp, {0}, 0xffffffffu}, {"CONCACAF", &season_nl_concacaf_comp, {0}, 0xffffffffu}};
#define CONFS ((int)(sizeof confs / sizeof confs[0]))

static NlConf *conf_of_def(const SeasonCompDef *d)
{
    for (int i = 0; i < CONFS; i++)
        if (confs[i].def == d) return &confs[i];
    return NULL;
}

static const SeasonNlEdition *table_edition(const NlConf *c, int year)
{
    for (int i = 0; i < season_nl_edition_count; i++)
        if (!strcmp(season_nl_editions[i].confed, c->confed) && season_nl_editions[i].year == year)
            return &season_nl_editions[i];
    return NULL;
}

/* The last edition of the table, or NULL. */
static const SeasonNlEdition *last_edition(const NlConf *c)
{
    const SeasonNlEdition *last = NULL;
    for (int i = 0; i < season_nl_edition_count; i++)
        if (!strcmp(season_nl_editions[i].confed, c->confed)) last = &season_nl_editions[i];
    return last;
}

/* 1 when a World Cup is played in year y: the table's World Cup years (season_intl_table.c, the year the class
 * holds is the finals year), then its last step (decision A). Reads only the table, so it changes no state. */
static int wc_year(int y)
{
    int last = 0, prev = 0;
    for (int i = 0; i < season_intl_edition_count; i++) {
        const SeasonIntlEdition *e = &season_intl_editions[i];
        if (strcmp(e->file, "world_cup")) continue;
        if (e->year == y) return 1;
        prev = last, last = e->year;
    }
    int step = last - prev;
    return last && prev && step > 0 && y > last && (y - last) % step == 0;
}

/* The edition of a year in this game. With changing rules on, the table's edition; after the table's last
 * edition the last one again: every two years for UEFA (Q248: the rules stay), in the years that the CONCACAF World
 * Cup qualifying leaves free for CONCACAF (item 209, season_nl_held_after). With changing rules off, the edition of
 * the start season, again every two years (Q232). NULL for a year with no edition. */
static const SeasonNlEdition *edition(NlConf *c, int year)
{
    const SeasonNlEdition *base = NULL;
    if (season_changing_rules()) {
        const SeasonNlEdition *e = table_edition(c, year);
        if (e) return e;
        for (int i = 0; i < season_nl_edition_count; i++)
            if (!strcmp(season_nl_editions[i].confed, c->confed) && season_nl_editions[i].year < year)
                base = &season_nl_editions[i];
    } else {
        base = season_nl_first(c->confed, season_start_year());
        if (!base) base = last_edition(c);      /* open item 61: a start after the table takes its last row (Q248) */
        if (base && base->year == year) return base;
        if (base && base->year > year) base = NULL;
    }
    if (!base) return NULL;
    /* After the table with changing rules on, an edition of the item 209 year rule; a held object of a year on
     * the old two-year step (a save of round AG or before) plays its edition out (held_year below moves a
     * waiting one). */
    if (season_changing_rules() ? !season_nl_held_after(c->confed, base->year, year, wc_year) && (year - base->year) % 2
                                : (year - base->year) % 2)
        return NULL;
    c->repeat = *base;
    c->repeat.season = base->season + (year - base->year);
    c->repeat.year = year;
    /* Item 209: the draw of an edition after the table is far enough ahead of its first window that the friendlies
     * of that window are arranged around it (season_nl_draw_of). The 2026-27 draw (23 July) lay 9 weeks before
     * its first matchday: copied to the 2027 and 2031 editions, the friendlies of the North American rows of
     * 7 September and 9 October (0x5ca4f0, offset 1) came first, and 35 matches of the 2031 league phase in a
     * replay (run-logs/0.6.2-s209/rep-fix) moved off the FIFA days. */
    const SeasonNlEdition *d = season_changing_rules() && year > base->year ? season_nl_draw_of(c->confed, year,
                                                                                                  wc_year) : NULL;
    if (d) c->repeat.draw = d->draw;
    return &c->repeat;
}

/* Item 209: 1 for a year that holds an edition of this game (edition() also takes a year of the old step, for
 * an edition that a save already plays). */
static int held_year(const NlConf *c, int year)
{
    const SeasonNlEdition *last = last_edition(c);
    if (!season_changing_rules() || !last || year <= last->year) return 1;
    return season_nl_held_after(c->confed, last->year, year, wc_year);
}

/* The first edition of a new game for season s: the table's first edition from s on, else (open item 61: a start
 * after the table, for example a date jump to 2098) the first edition of `edition` whose league phase starts in
 * season s or later. Up to 0.6.1 such a game had no Nations League: season_nl_first gives NULL after the table. */
static const SeasonNlEdition *first_edition(NlConf *c, int s)
{
    const SeasonNlEdition *e = season_nl_first(c->confed, s);
    if (e) return e;
    for (int y = s - 2; y <= s + 4; y++) {
        e = held_year(c, y) ? edition(c, y) : NULL;
        if (e && e->season >= s) return e;
    }
    return NULL;
}

static int next_year(const NlConf *c, int year)
{
    if (season_changing_rules()) {
        for (int i = 0; i < season_nl_edition_count; i++)
            if (!strcmp(season_nl_editions[i].confed, c->confed) && season_nl_editions[i].year > year)
                return season_nl_editions[i].year;
        const SeasonNlEdition *last = last_edition(c);
        int y = last ? season_nl_next_after(c->confed, last->year, year, wc_year) : 0;
        if (y) return y;
    }
    return year + 2;
}

/* The name of an edition in the test log: "2018-19" for UEFA (tests/seasons/season_nl_run.py reads it),
 * "CONCACAF-2019-20" for CONCACAF. */
static const char *label(const SeasonNlEdition *e)
{
    static char buf[2][40];
    static int k;
    if (!strcmp(e->confed, "UEFA")) return e->edition;
    k ^= 1;
    snprintf(buf[k], sizeof buf[k], "%s-%s", e->confed, e->edition);
    return buf[k];
}

static int group_count(const SeasonNlEdition *e)
{
    int g = 0;
    for (int l = 0; l < e->leagues; l++) g += e->groups[l];
    return g > MAX_GROUPS ? MAX_GROUPS : g;
}

/* The league of draw group g (0 = A1, the League object). */
static int group_league(const SeasonNlEdition *e, int g)
{
    for (int l = 0; l < e->leagues; l++) {
        if (g < e->groups[l]) return l;
        g -= e->groups[l];
    }
    return e->leagues - 1;
}

static int first_group(const SeasonNlEdition *e, int league)
{
    int g = 0;
    for (int l = 0; l < league && l < e->leagues; l++) g += e->groups[l];
    return g;
}

/* ---- The object ---- */

/* The confederation of a Nations League object in a season game, else NULL. */
static NlConf *conf_of(uint32_t self)
{
    if (!self || !season_comps_on()) return NULL;
    for (int i = 0; i < CONFS; i++)
        if (season_comps_object(confs[i].def) == self) return &confs[i];
    return NULL;
}

static int is_nl(uint32_t self) { return conf_of(self) != NULL; }

static uint32_t stage_at(uint32_t self, int i)
{
    uint32_t stages = rd32(g_mem, self + F_STAGES);
    int n = (int32_t)rd32(g_mem, self + F_STAGE_COUNT);
    if (i == -1) return self;
    if (!readable(stages) || i < 0 || i >= n) return 0;
    return rd32(g_mem, stages + 4u * (uint32_t)i);
}

/* The stages of an edition (0.7.4 slice 29, item C31). Group 1 is the League object and stage[0..G-2] are the others
 * (G groups). Then, in an edition with quarter-finals, stage[G-1] holds them and stage[G] the play-offs of the same
 * days; in a CONCACAF edition from 2023-24 (C32) stage[G-1] holds the quarter-finals alone. The finals of four come
 * next, and after them, for UEFA from LATE_MONTH of the year after the finals, the late ties. The stage count +0x2c is
 * G (an edition with no stage between, and an edition that a build of 0.7.3 or older drew), G + 1 (CONCACAF with
 * quarter-finals) or G + 2 (UEFA), and one more once the late ties are made. So the count and the confederation give
 * the layout, and the save needs no new field (League::save writes the count and the stages 0 to +0x30, each of which
 * must exist: 0x689912..0x689925). +0xff is G - 2: make_stages writes it, and a load takes G from the types of the
 * stages (held_groups_at_load). */
static int held_groups(uint32_t self) { return (int8_t)rd8(g_mem, self + F_LAST_GROUP) + 2; }
static int stage_count(uint32_t self) { return (int32_t)rd32(g_mem, self + F_STAGE_COUNT); }
/* 1 for a CONCACAF object with a slot for its quarter-finals. */
static int has_qf(uint32_t self) { return conf_of(self) == &confs[1] && stage_count(self) - held_groups(self) == 1; }
/* The stages between the groups and the finals. */
static int march_stages(uint32_t self) { return has_qf(self) ? 1 : stage_count(self) - held_groups(self) >= 2 ? 2 : 0; }
static int finals_stage(uint32_t self) { return held_groups(self) - 1 + march_stages(self); }
static int late_stage(uint32_t self) { return stage_count(self) > finals_stage(self) + 1 ? finals_stage(self) + 1 : -1; }

/* An edition that the object holds with the groups of a save of 0.7.3 (4 + 4 + 3): its own groups and moves. */
static void old_layout(uint32_t self, SeasonNlEdition *e)
{
    if (!e->byes || has_qf(self) || stage_count(self) != 11) return;
    e->groups[0] = 4, e->byes = 0, e->down_last[0] = 1;
}

static void set_stage_bytes(uint32_t self, int groups, int qf)
{
    wr8(g_mem, self + F_LAST_GROUP, (uint32_t)(groups - 2));
    wr8(g_mem, self + F_RUNNERS_UP, (uint32_t)(groups - 1));
    wr8(g_mem, self + F_PLAYOFF, (uint32_t)(groups - 1 + qf));
}

/* The stage type byte +0x43 that the save tells apart: 2 a League_Stage, 1 a Cup_Stage (0x68992c..0x6899b5). */
#define F_STAGE_TYPE 0x43u
#define STAGE_LEAGUE 2

/* After a load: the leading League_Stages are the groups after the first. An object that has drawn no edition yet has
 * no stage; its draw writes the bytes (make_stages). */
static void held_groups_at_load(uint32_t self, int concacaf)
{
    int last = (int32_t)rd32(g_mem, self + F_STAGE), g = 0, count = stage_count(self);
    while (g <= last && readable(stage_at(self, g)) && rd8(g_mem, stage_at(self, g) + F_STAGE_TYPE) == STAGE_LEAGUE) g++;
    if (g > 0) set_stage_bytes(self, g + 1, concacaf && count == g + 2);
    else if (count >= 2 && count <= MAX_GROUPS) set_stage_bytes(self, count, 0);
}

/* The stage count of a new edition before its late ties. */
static int edition_stages(const SeasonNlEdition *e) { return group_count(e) + (e->qf ? 2 : 0) + (e->byes > 0); }

/* A new stage array of `count` slots for an edition of `groups` groups. The class's start_new_season keeps the
 * array (class doc 7) and the League load makes it from the saved count +0x2c (0x688e11, 0x688e53). */
static void make_stages(uint32_t self, int groups, int count)
{
    if (stage_count(self) != count) {
        uint32_t stages = game_malloc(4u * (uint32_t)count);
        if (rt_unwinding || !stages) return;
        game_free(rd32(g_mem, self + F_STAGES));
        if (rt_unwinding) return;
        wr32(g_mem, self + F_STAGES, stages);
        wr32(g_mem, self + F_STAGE_COUNT, (uint32_t)count);
    } else {
        /* start_new_season deleted the stages (0x57eb58..0x57eb6e) but keeps their addresses in the array. */
        uint32_t stages = rd32(g_mem, self + F_STAGES);
        if (readable(stages)) memset(g_mem + stages, 0, 4u * (size_t)count);
    }
    set_stage_bytes(self, groups, count == groups + 1);
}

/* The draw day of the edition at +0x40 into +0xb6 and +0xb8. A draw day that has passed becomes tomorrow
 * (the 2018-19 draw of 24 January 2018 lies before a game that starts in July 2018). */
static void set_draw_day(uint32_t self, const SeasonNlEdition *e)
{
    int year = year_of(self);
    int y = year + e->draw.year, doy = season_nl_day_of_year(e->draw.day, e->draw.month, y);
    if (rt_unwinding) return;
    int ty = (int16_t)rd16(g_mem, 0xae2c90u + 2u), td = (int16_t)rd16(g_mem, 0xae2c90u);
    if (y < ty || (y == ty && doy <= td)) {
        y = ty;
        doy = td + 1;
        if (doy > season_nl_day_of_year(31, 12, ty)) {
            y++;
            doy = 0;
        }
    }
    wr16(g_mem, self + F_DRAW_DAY, (uint32_t)doy);
    wr16(g_mem, self + F_DRAW_YEAR, (uint32_t)(y - year));
}

/* The rules, the draw day and the template of group one for the edition at +0x40: set_up_rules 0x57e8f0 (its
 * template comes through vtable +0x3c, so from round_template below), then the draw day of the table. */
static void set_up(uint32_t self, const SeasonNlEdition *e)
{
    game_free(rd32(g_mem, self + F_TEMPLATE));
    wr32(g_mem, self + F_TEMPLATE, 0);
    if (rt_unwinding) return;
    call_this(QUAL_SET_UP_RULES, self, 0, NULL);
    if (rt_unwinding) return;
    set_draw_day(self, e);
}

/* ---- The draw ---- */

/* The groups of the next draw, made on the draw day before the class's update runs. */
static int draw_groups_n;
static uint32_t draw_team[MAX_GROUPS][GROUP_ROOM];
static int draw_size[MAX_GROUPS];

typedef struct {
    int nation, league, group, rep, pos;
} Entrant;

static int by_rep(const void *a, const void *b)
{
    const Entrant *x = a, *y = b;
    if (x->rep != y->rep) return y->rep - x->rep;
    return x->nation - y->nation;
}

/* C32: the groups of League A of CONCACAF from 2023-24. The real groups and pots of the table, in pot order. Else the
 * `byes` nations of the highest reputation are not drawn, and the others go to the groups by pots of two. */
static void draw_league_a(const SeasonNlEdition *e, Entrant *mine, int k)
{
    int real = k > 0, groups = e->groups[0];
    for (int i = 0; i < k; i++) real &= mine[i].group == 0 || (mine[i].group <= groups && mine[i].pos > 0);
    int drawn = 0;
    for (int i = 0; i < k; i++) drawn += mine[i].group > 0;
    if (real && drawn >= 4 * groups) {
        for (int pos = 1; pos <= GROUP_ROOM; pos++)
            for (int i = 0; i < k; i++) {
                int g = mine[i].group - 1;
                if (g < 0 || mine[i].pos != pos || draw_size[g] >= GROUP_ROOM) continue;
                draw_team[g][draw_size[g]++] = season_nl_nation_team(mine[i].nation);
                if (rt_unwinding) return;
            }
        return;
    }
    for (int i = 0; i < k; i++) mine[i].rep = (int16_t)rd16(g_mem, nation_at(mine[i].nation) + NATION_REPUTATION);
    qsort(mine, (size_t)k, sizeof mine[0], by_rep);
    for (int i = e->byes; i < k; i += groups) {
        int first = random_below(groups);
        if (rt_unwinding) return;
        for (int j = 0; j < groups && i + j < k; j++) {
            int g = (first + j) % groups;
            if (draw_size[g] < GROUP_ROOM) draw_team[g][draw_size[g]++] = season_nl_nation_team(mine[i + j].nation);
            if (rt_unwinding) return;
        }
    }
}

/* The draw that is being made (update_for_date), for season_nl_fixtures and the template of a League A group. */
static SeasonNlEdition draw_held;
static const SeasonNlEdition *draw_edition;

static int drawn_group(uint32_t club)
{
    for (int g = 0; draw_edition && draw_edition->byes && g < draw_edition->groups[0]; g++)
        for (int i = 0; i < draw_size[g]; i++)
            if (draw_team[g][i] == club) return g;
    return -1;
}

/* C32 (season_nl.h): the list of 16-byte entries at League +0xea (season_uefa_league.c). The rows of a new table are in
 * the order of the draw. */
uint32_t season_nl_fixtures(uint32_t league)
{
    if (!draw_edition || !draw_edition->byes || !readable(league)) return 0;
    uint32_t table = rd32(g_mem, league + F_TABLE);
    int n = (int16_t)rd16(g_mem, league + F_TEAMS), each = 0;
    int g = readable(table) ? drawn_group(rd32(g_mem, table)) : -1;
    int8_t home[NL_SWISS_DAYS][3], away[NL_SWISS_DAYS][3];
    if (g < 0 || draw_size[g] != n) return 0;
    int days = season_nl_swiss(n, &each, home, away);
    if (!days || (int16_t)rd16(g_mem, league + 0xa9u) != days) return 0;
    uint32_t a[1] = {4u + 16u * (uint32_t)(days * each)};
    uint32_t block = call_cdecl(GAME_NEW, 1, a);
    if (rt_unwinding || !readable(block)) return 0;
    memset(g_mem + block, 0, a[0]);
    wr32(g_mem, block, (uint32_t)(days * each));
    for (int d = 0; d < days; d++)
        for (int i = 0; i < each; i++) {
            uint32_t at = block + 4u + 16u * (uint32_t)(d * each + i);
            wr16(g_mem, at + 2u, rd16(g_mem, league + F_YEAR));
            wr32(g_mem, at + 8u, rd32(g_mem, draw_team[g][home[d][i]]));
            wr32(g_mem, at + 0xcu, rd32(g_mem, draw_team[g][away[d][i]]));
        }
    wr16(g_mem, league + 0xa7u, 4);                     /* the matches of a nation (check_complete 0x689b47) */
    if (logging()) fprintf(stderr, "recomp: season nl: %s group A%d: %d nations, %d days of %d matches\n",
                           draw_edition->edition, g + 1, n, days, each);
    return block + 4u;
}

/* Fills the groups of league l with its nations: the real groups of the table where they are known, else by
 * pots of the reputation (nation +0x8e), one nation of each pot a group, at random. */
static void draw_league(const SeasonNlEdition *e, int l, Entrant *list, int n)
{
    int groups = e->groups[l], g0 = first_group(e, l);
    if (groups <= 0) return;
    Entrant mine[NL_MAX_NATIONS];
    int k = 0;
    for (int i = 0; i < n; i++)
        if (list[i].league == l && k < NL_MAX_NATIONS) mine[k++] = list[i];
    if (l == 0 && e->byes) {
        draw_league_a(e, mine, k);
        return;
    }
    int known = k > 0, per[MAX_GROUPS] = {0};
    for (int i = 0; i < k; i++) {
        if (mine[i].group < 1 || mine[i].group > groups) known = 0;
        else per[mine[i].group - 1]++;
    }
    /* A real group that keeps fewer than two nations of the data (CONCACAF members that the game lacks, such as
     * Bonaire or Sint Maarten) cannot play: the league is drawn by pots instead. */
    for (int g = 0; known && g < groups; g++)
        if (per[g] < 2) known = 0;
    if (known) {
        for (int i = 0; i < k; i++) {
            int g = g0 + mine[i].group - 1;
            if (draw_size[g] < GROUP_ROOM) draw_team[g][draw_size[g]++] = season_nl_nation_team(mine[i].nation);
            if (rt_unwinding) return;
        }
        return;
    }
    for (int i = 0; i < k; i++) mine[i].rep = (int16_t)rd16(g_mem, nation_at(mine[i].nation) + NATION_REPUTATION);
    qsort(mine, (size_t)k, sizeof mine[0], by_rep);
    for (int pot = 0; pot * groups < k; pot++) {
        int order[MAX_GROUPS];
        for (int g = 0; g < groups; g++) order[g] = g;
        for (int g = groups - 1; g > 0; g--) {
            int r = random_below(g + 1);
            if (rt_unwinding) return;
            int t = order[g];
            order[g] = order[r];
            order[r] = t;
        }
        for (int j = 0; j < groups && pot * groups + j < k; j++) {
            int g = g0 + order[j];
            if (draw_size[g] < GROUP_ROOM) draw_team[g][draw_size[g]++] = season_nl_nation_team(mine[pot * groups + j].nation);
            if (rt_unwinding) return;
        }
    }
}

/* The real leagues of an edition, for the nations that the data holds. Returns the count. */
static int real_entrants(const SeasonNlEdition *e, Entrant *out)
{
    int n = 0;
    for (int i = 0; i < season_nl_tier_count && n < NL_MAX_NATIONS; i++) {
        const SeasonNlTier *t = &season_nl_tiers[i];
        if (strcmp(t->confed, e->confed) || strcmp(t->edition, e->edition) || t->out) continue;
        int id = nation_by_name(t->nation);
        if (id < 0) {
            if (logging()) fprintf(stderr, "recomp: season nl: %s %s: no nation %s in the data\n", e->confed,
                                   e->edition, t->nation);
            continue;
        }
        if (!season_nl_nation_can_play(id)) {
            if (logging()) fprintf(stderr, "recomp: season nl: %s %s: %s has no continent in the data\n", e->confed,
                                   e->edition, t->nation);
            continue;
        }
        out[n++] = (Entrant){id, t->league, t->group, 0, t->pos};
    }
    return n;
}

/* 1 when the real leagues of the edition leave out a nation (Russia from 2022-23: the table holds it with out
 * set, and later editions do not list it). An edition with no real leagues leaves out none. */
static int left_out(const SeasonNlEdition *e, int nation)
{
    int any = 0;
    for (int i = 0; i < season_nl_tier_count; i++) {
        const SeasonNlTier *t = &season_nl_tiers[i];
        if (strcmp(t->confed, e->confed) || strcmp(t->edition, e->edition)) continue;
        any = 1;
        if (name_matches(t->nation, season_english_field(nation_at(nation), NATION_NAME))) return t->out;
    }
    return any;
}

/* C32: the nations of the table's leagues of the edition that no row holds, the highest reputation first (the four
 * that enter the quarter-finals: every other nation that can play is in a group). */
static int bye_nations(const SeasonNlRow *rows, int n, const SeasonNlEdition *e, int out[4])
{
    int m = 0;
    for (int i = 0; i < season_nl_tier_count; i++) {
        const SeasonNlTier *t = &season_nl_tiers[i];
        if (strcmp(t->confed, e->confed) || strcmp(t->edition, e->edition) || t->out) continue;
        int id = nation_by_name(t->nation), held = !season_nl_nation_can_play(id);
        for (int j = 0; j < n && !held; j++) held = rows[j].nation == id;
        for (int j = 0; j < m && !held; j++) held = out[j] == id;
        if (held) continue;
        int rep = (int16_t)rd16(g_mem, nation_at(id) + NATION_REPUTATION), at = m < 4 ? m : 4;
        for (; at > 0 && rep > (int16_t)rd16(g_mem, nation_at(out[at - 1]) + NATION_REPUTATION); at--)
            if (at < 4) out[at] = out[at - 1];
        if (at < 4) out[at] = id;
        if (m < 4) m++;
    }
    return m < e->byes ? m : e->byes;
}

/* The team and status of row i of a Cup_Stage: 1 the winner and 2 the loser of a tie of the last round (Cup::
 * process_fixture 0x51af95..0x51afac). The rows keep the order of the list that made the stage, so rows 2k and 2k + 1
 * are the two sides of tie k. */
static uint32_t cup_team(uint32_t cup, int i, int *status)
{
    uint32_t rows = readable(cup) ? rd32(g_mem, cup + F_CUP_ROWS) : 0;
    int n = readable(cup) ? (int16_t)rd16(g_mem, cup + F_TEAMS) : 0;
    if (!readable(rows) || i < 0 || i >= n || i >= CUP_TIES) return 0;
    if (status) *status = rd8(g_mem, rows + (uint32_t)i * 6u + 5u);
    return rd32(g_mem, rows + (uint32_t)i * 6u);
}

/* The winner (won 1) or the loser (won 0) of tie k of a stage of one round, 0 while it is not decided. */
static uint32_t tie_side(uint32_t cup, int k, int won)
{
    for (int i = 2 * k; i < 2 * k + 2; i++) {
        int s = 0;
        uint32_t team = cup_team(cup, i, &s);
        if (team && s == (won ? 1 : 2)) return team;
    }
    return 0;
}

static void read_ties(uint32_t cup, SeasonNlRow *rows, int n)
{
    for (int k = 0; readable(cup) && k < NL_MAX_TIES; k++) {
        int w = season_nl_nation_of_club(tie_side(cup, k, 1)), l = season_nl_nation_of_club(tie_side(cup, k, 0));
        if (w >= 0 && l >= 0) season_nl_tie_result(rows, n, w, l);
    }
}

/* The results of the edition that the object holds (the group tables), one row a nation. */
static int read_results(uint32_t self, const SeasonNlEdition *old, SeasonNlRow *rows)
{
    int n = 0, groups = held_groups(self);
    /* Group g is the League object (g 0) or stage[g - 1]. */
    for (int g = 0; g < groups && g < MAX_GROUPS; g++) {
        uint32_t st = stage_at(self, g - 1);
        if (!readable(st)) continue;
        uint32_t a[1] = {0};
        call_this(TABLE_SORT, st, 1, a);
        if (rt_unwinding) return n;
        int teams = (int16_t)rd16(g_mem, st + F_TEAMS);
        uint32_t table = rd32(g_mem, st + F_TABLE);
        if (!readable(table) || teams <= 0 || teams > GROUP_ROOM) continue;
        for (int r = 0; r < teams && n < NL_MAX_NATIONS; r++) {
            uint32_t row = table + (uint32_t)r * ROW_SIZE;
            int nation = season_nl_nation_of_club(rd32(g_mem, row));
            if (nation < 0) continue;
            rows[n++] = (SeasonNlRow){nation, group_league(old, g), g - first_group(old, group_league(old, g)) + 1,
                                      r + 1, rd8(g_mem, row + 0x11u), (int16_t)rd16(g_mem, row + ROW_POINTS), 0, 0,
                                      0, 0};
        }
    }
    /* C32: the nations of the edition that no group holds entered the quarter-finals: the first places of League A. */
    int byes[4], m = has_qf(self) ? bye_nations(rows, n, old, byes) : 0;
    for (int i = 0; i < m && n < NL_MAX_NATIONS; i++) rows[n++] = (SeasonNlRow){byes[i], 0, 0, 1, 0, 100 - i, 0, 0, 0, 0};
    /* C31: the ties between leagues that the edition has played. */
    int at = (int32_t)rd32(g_mem, self + F_STAGE);       /* a slot after +0x30 is not written yet */
    read_ties(march_stages(self) == 2 && at >= groups ? stage_at(self, groups) : 0, rows, n);
    read_ties(late_stage(self) >= 0 ? stage_at(self, late_stage(self)) : 0, rows, n);
    return n;
}

int season_nl_held_results(int year, SeasonNlRow *rows)
{
    NlConf *c = &confs[0];
    uint32_t self = season_comps_object(c->def), st0 = self ? stage_at(self, 0) : 0;
    if (!self || !readable(st0) || !rd32(g_mem, self + F_DRAWN) || year_of(st0) != year) return 0;
    const SeasonNlEdition *e = edition(c, year);
    if (!e) return 0;
    SeasonNlEdition old = *e;
    int n = read_results(self, &old, rows);
    if (rt_unwinding) return 0;
    season_nl_rank(rows, n);
    return n;
}

/* The entrants of the edition e: the leagues from the results of the edition that the object holds, or the
 * real leagues of e when the object holds none. */
static int entrants(uint32_t self, const SeasonNlEdition *e, Entrant *out)
{
    uint32_t st0 = stage_at(self, 0);
    NlConf *c = conf_of(self);
    const SeasonNlEdition *old = c && readable(st0) && rd32(g_mem, self + F_DRAWN) ? edition(c, year_of(st0)) : NULL;
    SeasonNlEdition from;
    if (old) {
        from = *old;                                    /* edition() may give the static `repeat` */
        old_layout(self, &from);
    }
    SeasonNlRow rows[NL_MAX_NATIONS];
    int n = old ? read_results(self, &from, rows) : 0;
    if (rt_unwinding) return 0;
    if (n < 4) return real_entrants(e, out);
    /* A nation of the real leagues that did not play the edition before (a nation new in the data, or one that
     * a load of an older save gives a continent: Martinique and Guadeloupe in a 0.6 save of 2035). It joins the
     * rows with no place (pos 0), so the fill puts it where room is left (season_nl_next_leagues). Open item 183:
     * it was added to its real league after the fill, which gave League A 17 nations in four groups; the group of
     * five had more rounds than the six match dates (round_template), its later rounds had day 0 and the edition
     * never ended. */
    Entrant real[NL_MAX_NATIONS];
    int m = real_entrants(e, real), played = n;
    for (int j = 0; j < m && n < NL_MAX_NATIONS; j++) {
        int have = 0;
        for (int i = 0; i < played; i++) have |= rows[i].nation == real[j].nation;
        if (!have) rows[n++] = (SeasonNlRow){real[j].nation, real[j].league, 0, 0, 0, 0, 0, 0, 0, 0};
    }
    int next[NL_MAX_NATIONS], k = 0;
    if (!season_nl_next_leagues(&from, e, rows, n, next)) return real_entrants(e, out);
    for (int i = 0; i < n; i++) {
        if (left_out(e, rows[i].nation) || !season_nl_nation_can_play(rows[i].nation)) continue;
        out[k++] = (Entrant){rows[i].nation, next[i], 0, 0, 0};
        if (logging() && rows[i].pos <= 0)
            fprintf(stderr, "recomp: season nl: %s: %s joins in league %c (its table league %c)\n", label(e),
                    win_str(nation_at(rows[i].nation) + NATION_NAME), 'A' + next[i], 'A' + rows[i].league);
        else if (logging() && next[i] != rows[i].league)
            fprintf(stderr, strcmp(e->confed, "UEFA") ? "recomp: season nl: %s: %s moves from league %c to %c\n"
                                                      : "recomp: season nl: %s%s goes from league %c to %c\n",
                    strcmp(e->confed, "UEFA") ? e->confed : "", win_str(nation_at(rows[i].nation) + NATION_NAME),
                    'A' + rows[i].league, 'A' + next[i]);
    }
    return k;
}

/* Every group needs two nations: a group of one club has no matches, and League_Stage::load_from_file 0x68b720
 * stops at the box "league_stage.cpp 533" when it reads the 0 bytes of its results (0x68c88d..0x68c898). A league
 * can hold fewer nations than two a group when the data lacks nations of the table (the non-FIFA members of
 * CONCACAF, and more of them in an old database: a 2001 start in 2022-23 had a League C group of one). A short
 * group takes the last nation (the lowest pot) of the largest group of its league that holds more than two, else
 * of the nearest league (above first). The nation then plays that edition in the group's league; the next
 * edition's leagues come from these groups (read_results). */
static void balance_groups(const SeasonNlEdition *e)
{
    for (int pass = 0; pass < MAX_GROUPS * GROUP_ROOM; pass++) {
        int g = 0;
        while (g < draw_groups_n && draw_size[g] >= 2) g++;
        if (g == draw_groups_n) return;
        int l = group_league(e, g), donor = -1;
        for (int dist = 0; donor < 0 && dist < e->leagues; dist++)
            for (int side = 0; side < 2 && donor < 0; side++) {
                int want = side ? l + dist : l - dist;
                if ((dist == 0 && side) || want < 0 || want >= e->leagues) continue;
                int best = 2;
                for (int d = 0; d < draw_groups_n; d++)
                    if (d != g && group_league(e, d) == want && draw_size[d] > best) best = draw_size[d], donor = d;
            }
        if (donor < 0) return;
        draw_team[g][draw_size[g]++] = draw_team[donor][--draw_size[donor]];
        if (logging())
            fprintf(stderr, "recomp: season nl: %s: a nation of group %d moves to group %d (fewer than two nations)\n",
                    label(e), donor + 1, g + 1);
    }
}

static void prepare_draw(uint32_t self, const SeasonNlEdition *e)
{
    memset(draw_team, 0, sizeof draw_team);
    memset(draw_size, 0, sizeof draw_size);
    draw_groups_n = group_count(e);
    Entrant list[NL_MAX_NATIONS];
    int n = entrants(self, e, list);
    for (int l = 0; l < e->leagues && !rt_unwinding; l++) draw_league(e, l, list, n);
    if (rt_unwinding) return;
    for (int g = 0; g < draw_groups_n; g++) {
        int k = 0;
        for (int i = 0; i < draw_size[g]; i++)
            if (draw_team[g][i]) draw_team[g][k++] = draw_team[g][i];
        draw_size[g] = k;
    }
    balance_groups(e);
    for (int g = 0; g < draw_groups_n; g++)
        if (draw_size[g] < 2)
            fprintf(stderr, "recomp: season nl: %s group %d holds %d nations\n", label(e), g + 1, draw_size[g]);
    if (logging())
        for (int g = 0; g < draw_groups_n; g++) {
            int l = group_league(e, g);
            fprintf(stderr, "recomp: season nl: %s draw league %c group %d:", label(e), 'A' + l,
                    g - first_group(e, l) + 1);
            for (int i = 0; i < draw_size[g]; i++)
                fprintf(stderr, " %s;", win_str(nation_at(season_nl_nation_of_club(draw_team[g][i])) + NATION_NAME));
            fputc('\n', stderr);
        }
}

/* ---- The round templates (vtable +0x3c) ---- */

/* The ties of the two-leg stage that is being made (make_cup), for its template. */
static int draw_ties_n;

void season_nl_league_round(uint32_t rec, int i, SeasonNlDate d, int year)
{
    /* The weekday of the date itself, so the date does not move; flag 1 for a weekend and 2 for a midweek
     * round, as the class's own rounds (Saturday 1, Wednesday 2: 0x57d22b..0x57d261). */
    int weekday = season_nl_weekday(d.day, d.month, year + d.year), flag = weekday >= 5 ? 1 : 2;
    uint32_t a[9] = {rec, (uint32_t)i, (uint32_t)d.day, (uint32_t)(d.month - 1), (uint32_t)d.year,
                     (uint32_t)weekday, (uint32_t)flag, (uint32_t)year, 0};
    call_cdecl(ROUND_DATE, 9, a);
    if (rt_unwinding) return;
    uint32_t b[7] = {rec, (uint32_t)i, 0, 0xffffffffu, 0xffffffffu, 0xffffffffu, 0};
    call_cdecl(ROUND_MATCH, 7, b);
}

static const SeasonNlDate no_date = {0, 0, 0};

static void cup_round(uint32_t rec, int round, SeasonNlDate draw, SeasonNlDate d, int year, int teams, int value,
                      uint32_t flags, int gap)
{
    /* gap: the days to the second leg (C32), 0 for one match. */
    /* A cup round record keeps the day of the year and a year offset from the stage's year (+0x00 and +0x02 for
     * the draw, +0x03 and +0x05 for the match: 0x521ea6, 0x521ea9, 0x521ef6, 0x521efe), so the year argument is
     * the edition year and the offset is the day's (the class's play-off passes +0x40 and 1, 0x57d494..0x57d4b6).
     * The draw on its day, or with none on the first day of the month of the match, weekday -1 (no move). */
    if (!draw.month) draw = (SeasonNlDate){1, d.month, d.year};
    uint32_t f[7] = {rec, (uint32_t)round, (uint32_t)draw.day, (uint32_t)(draw.month - 1), (uint32_t)draw.year,
                     0xffffffffu, (uint32_t)year};
    call_cdecl(CUP_FIRST_DATE, 7, f);
    if (rt_unwinding) return;
    uint32_t l[9] = {rec, (uint32_t)round, (uint32_t)d.day, (uint32_t)(d.month - 1), (uint32_t)d.year, 0xffffffffu, 1,
                     (uint32_t)year, 0};
    call_cdecl(CUP_LAST_DATE, 9, l);
    if (rt_unwinding) return;
    uint32_t r = rec + (uint32_t)round * ROUND_SIZE;
    wr16(g_mem, r + 7u, (uint32_t)value);
    wr16(g_mem, r + 9u, (uint32_t)round);
    wr16(g_mem, r + 0xbu, 0);
    wr16(g_mem, r + 0xdu, flags);
    wr8(g_mem, r + 0x17u, 0xa);
    wr16(g_mem, r + 0x18u, (uint32_t)teams);
    wr16(g_mem, r + 0x1au, (uint32_t)teams / 2u);
    wr16(g_mem, r + 0x1cu, round == 0 ? (uint32_t)teams : 0u);
    wr16(g_mem, r + 0xfu, gap ? flags & 7u : 0);
    if (gap) {                          /* two legs, as season_club_chain_game.c draw_knockout */
        wr16(g_mem, r + 0xdu, 0x200u | (flags & 4u));
        wr16(g_mem, r + 0x11u, flags & 7u);
    }
    wr16(g_mem, r + 0x1eu, 0);
    wr8(g_mem, r + 0x20u, 0);
    wr8(g_mem, r + 0x21u, gap ? 2 : 1);
    wr8(g_mem, r + 0x22u, (uint32_t)gap);
    wr32(g_mem, r + 0x5cu, 0);
    wr32(g_mem, r + 0x60u, 0);
    wr32(g_mem, r + 0x64u, 0);
}

/* A round of two-leg ties (C31), as the two-leg play-off of season_nl_euro.c (tie_round, the class's own 0x57d4bf..
 * 0x57d530): +0x21 2, +0x22 the days to the second leg, +0x0d 0x200 keeps the pairs of the list, +0x0f 7 for extra
 * time and penalties in the second leg and no away goals (bit 0x4, docs/research/2026-10-17-cup-round-record.md 2).
 * The pages of the editions give this rule: the away goals rule is not applied, also in March 2022. */
static void tie_round(uint32_t rec, SeasonNlDate draw, SeasonNlDate d, int gap, int year, int teams, int value)
{
    cup_round(rec, 0, draw, d, year, teams, value, 0x200u, 0);
    if (rt_unwinding) return;
    wr16(g_mem, rec + 0xfu, 7u);
    wr8(g_mem, rec + 0x21u, 2);
    wr8(g_mem, rec + 0x22u, (uint32_t)gap);
}

/* The draws of the two-leg stages. The March ties: 22 November (https://en.wikipedia.org/wiki/
 * 2024–25_UEFA_Nations_League_promotion/relegation_play-offs, "held on 22 November 2024"; 2026-27 the same, an
 * inference). The late ties: the first day of the month in which they are made (LATE_MONTH), so that their fixtures
 * exist 12 weeks before the matches, when the friendlies of March are arranged (0x5cbb00). */
#define LATE_MONTH 12
static const SeasonNlDate march_draw = {22, 11, 0};

/* vtable +0x3c, thiscall (stage as a byte, short *rounds, short *code, int *is_league), ret 0x10 (the class's
 * own 0x57d190). A group (stage up to +0xff): six rounds on the matchdays of the edition, home and away (+0x3c
 * = 2); a group of three rests one team each round (create_fixtures rounds the count up, 0x6835e9, class doc
 * 3). The finals: semi-finals and final, one match each with extra time and penalties (flags 3; 0x100
 * and 0x200 as the Euro's rounds: the match-day list and the fixed bracket, sweep-international section 7). */
static void round_template(void)
{
    uint32_t self = cpu.ecx, sp = cpu.esp;
    int stage = (int8_t)rd8(g_mem, sp + 4u);
    uint32_t out_rounds = rd32(g_mem, sp + 8u), out_code = rd32(g_mem, sp + 0xcu), out_league = rd32(g_mem, sp + 0x10u);
    NlConf *c = conf_of(self);
    const SeasonNlEdition *e = c ? edition(c, year_of(self)) : NULL;
    uint32_t rec = 0;
    int year = year_of(self);
    if (e && stage <= (int8_t)rd8(g_mem, self + F_LAST_GROUP)) {
        if (readable(out_league)) wr32(g_mem, out_league, 1);
        /* C32: a League A group of the draw that is being made has 4 match days (5 with 5 nations: the fifth 3 days
         * after the fourth). A group of 3 or 2 plays twice against each nation on the 6 days. */
        int8_t h[NL_SWISS_DAYS][3], v[NL_SWISS_DAYS][3];
        int each, g = stage + 1, rounds = 6;
        int swiss = e->byes && draw_edition && draw_edition->byes && g < e->groups[0] ? season_nl_swiss(draw_size[g], &each, h, v) : 0;
        if (swiss) rounds = swiss;
        if (readable(out_rounds)) wr16(g_mem, out_rounds, (uint32_t)rounds);
        if (readable(out_code)) wr16(g_mem, out_code, (uint32_t)(0x3e9 + stage));
        rec = game_malloc((uint32_t)rounds * LEAGUE_ROUND);
        for (int i = 0; rec && i < rounds && !rt_unwinding; i++) {
            SeasonNlDate d = e->md[i];
            if (swiss == 5 && i == 4) d = e->md[3], d.day += 3;
            season_nl_league_round(rec, i, d, year);
        }
    } else if (e && e->byes && has_qf(self) && stage == (int8_t)rd8(g_mem, self + F_RUNNERS_UP)) {
        if (readable(out_league)) wr32(g_mem, out_league, 0);
        if (readable(out_rounds)) wr16(g_mem, out_rounds, 1);
        if (readable(out_code)) wr16(g_mem, out_code, 0);
        rec = game_malloc(ROUND_SIZE);
        /* Away goals, then extra time and penalties (the pages of the three editions). */
        if (rec && !rt_unwinding)
            cup_round(rec, 0, no_date, e->qf_days[0], year, 8, 0x78, 0x203, e->qf_days[1].day - e->qf_days[0].day);
    } else if (e && stage == finals_stage(self)) {
        int concacaf = e->byes && has_qf(self);         /* C32: its third place match has a day of its own */
        int third = concacaf ? 1 + e->third_extra : e->third, rounds = third ? 3 : 2;
        if (readable(out_league)) wr32(g_mem, out_league, 0);
        if (readable(out_rounds)) wr16(g_mem, out_rounds, (uint32_t)rounds);
        if (readable(out_code)) wr16(g_mem, out_code, 0);
        rec = game_malloc((uint32_t)rounds * ROUND_SIZE);
        if (rec && !rt_unwinding) cup_round(rec, 0, no_date, e->sf, year, 4, 0x82, 0x303, 0);
        if (rec && !rt_unwinding) cup_round(rec, 1, no_date, e->final, year, 2, 0x96, 0x203, 0);
        /* The third place match is the last record, of round id 0x8c, as in the Africa Cup of Nations (0x4018f3..
         * 0x401994): the fixture tree leaves it out of the links (0x524580, 0x524bb8) and process_fixture gives its
         * sides the places 3 and 4 (0x51af63..0x51af8e). Extra time in 2019, penalties only from 2021. */
        if (rec && rounds == 3 && !rt_unwinding)
            cup_round(rec, 2, no_date, concacaf ? e->third_day : e->final, year, 2, 0x8c, third == 2 ? 0x203u : 0x201u, 0);
        if (rec && concacaf && !rt_unwinding) {         /* its draw: the day after the semi-finals, as the Copa's (0x5e0ea4) */
            uint32_t f[7] = {rec, 2, (uint32_t)e->sf.day + 1u, (uint32_t)(e->sf.month - 1), (uint32_t)e->sf.year,
                             0xffffffffu, (uint32_t)year};
            call_cdecl(CUP_FIRST_DATE, 7, f);
        }
    } else if (e && stage > (int8_t)rd8(g_mem, self + F_LAST_GROUP) && draw_ties_n > 0) {
        /* The quarter-finals, the play-offs or the late ties: one round of two-leg ties (round id 0x78 or 0xa0). */
        int late = stage == late_stage(self), qf = !late && stage == held_groups(self) - 1;
        if (readable(out_league)) wr32(g_mem, out_league, 0);
        if (readable(out_rounds)) wr16(g_mem, out_rounds, 1);
        if (readable(out_code)) wr16(g_mem, out_code, 0);
        rec = game_malloc(ROUND_SIZE);
        if (rec && !rt_unwinding)
            tie_round(rec, late ? (SeasonNlDate){1, LATE_MONTH, e->late1.year - 1} : march_draw,
                      late ? e->late1 : e->march1, late ? e->late_gap : e->march_gap, year, 2 * draw_ties_n,
                      qf ? 0x78 : 0xa0);
    } else {
        if (readable(out_rounds)) wr16(g_mem, out_rounds, 0);
    }
    if (rt_unwinding) return;
    rt_ret_stdcall(rec, 4);
}


/* ---- The vtable slots ---- */

/* A Cup_Stage of `n` teams in stage slot `idx` of the object, with the template of the slot (round_template), in the
 * pairs of the list. Returns 1 when it was made. */
static int make_cup(uint32_t self, int idx, const uint32_t *list, int n)
{
    uint32_t teams = game_malloc(4u * (uint32_t)n), out = game_malloc(8), cup = 0;
    if (rt_unwinding || !teams || !out) return 0;
    for (int k = 0; k < n; k++) wr32(g_mem, teams + 4u * (uint32_t)k, list[k]);
    uint32_t xa[4] = {(uint32_t)idx, out, out + 4u, 0};
    uint32_t tmpl = vcall(self, 0x3cu, 4, xa);
    if (rt_unwinding) return 0;
    uint32_t na[1] = {0xb2};
    cup = tmpl ? call_cdecl(GAME_NEW, 1, na) : 0;
    if (rt_unwinding) return 0;
    if (readable(cup)) {
        uint32_t ca[15] = {self, (uint32_t)n, teams, (uint32_t)(int16_t)rd16(g_mem, out), rd32(g_mem, self + F_RECORD), tmpl,
                           (uint32_t)year_of(self), (uint32_t)idx, 4, (uint32_t)(int16_t)rd16(g_mem, out + 4u), 0x14, 1, 0,
                           0, 0};
        cup = call_this(CUP_STAGE_NEW, cup, 15, ca);
        if (rt_unwinding) return 0;
    } else {
        cup = 0;
    }
    game_free(teams);
    game_free(tmpl);
    game_free(out);
    if (rt_unwinding) return 0;
    if (!cup) return 0;
    wr32(g_mem, rd32(g_mem, self + F_STAGES) + 4u * (uint32_t)idx, cup);
    uint32_t z[1] = {0};
    call_this(CUP_START, cup, 1, z);
    return !rt_unwinding;
}

/* A stage of two-leg ties (C31). `what` is its name in the test log and in the form note. */
static int make_ties(uint32_t self, const SeasonNlEdition *e, int idx, const SeasonNlTie *ties, int n, const char *what)
{
    uint32_t list[2 * NL_MAX_TIES];
    for (int k = 0; k < n; k++) {
        list[2 * k] = season_nl_nation_team(ties[k].first);
        if (rt_unwinding) return 0;
        list[2 * k + 1] = season_nl_nation_team(ties[k].second);
        if (rt_unwinding || !list[2 * k] || !list[2 * k + 1]) return 0;
    }
    draw_ties_n = n;
    int made = make_cup(self, idx, list, 2 * n);
    draw_ties_n = 0;
    for (int k = 0; made && logging() && k < n; k++)
        fprintf(stderr, "recomp: season nl: %s %s: %s v %s\n", label(e), what,
                win_str(nation_at(ties[k].first) + NATION_NAME), win_str(nation_at(ties[k].second) + NATION_NAME));
    return made;
}

/* The rule of a two-leg stage as its round record holds it (+0xa3): the legs, then "e" extra time, "p" penalties and
 * "n" no away goals. */
static const char *rule_text(uint32_t cup)
{
    static char out[16];
    uint32_t r = readable(cup) ? rd32(g_mem, cup + 0xa3u) : 0;
    if (!readable(r)) return "none";
    uint32_t f = rd16(g_mem, r + 0xfu);
    snprintf(out, sizeof out, "%d%s%s%s", rd8(g_mem, r + 0x21u), f & 2u ? "e" : "", f & 1u ? "p" : "", f & 4u ? "n" : "");
    return out;
}

/* 1 when the team is in the European play-offs of March of `year`: the play-off stage (+0x101) of the Euro qualifying
 * or of the World Cup's European section whose campaign ends then (both hold the year of the finals - 2 at +0x40:
 * season_nl_euro.c, season_nl_wc.c). */
static int in_european_playoff(uint32_t team, int year)
{
    static const uint32_t keys[2] = {EURO_QUAL_KEY, WC_EUROPE_KEY};
    uint32_t table = rd32(g_mem, COMP_TABLE);
    for (int i = 0; i < 2 && readable(table); i++) {
        uint32_t comp = rd32(g_mem, table + 4u * rd32(g_mem, keys[i]));
        if (!readable(comp) || year_of(comp) != year - 2) continue;
        int po = (int8_t)rd8(g_mem, comp + F_PLAYOFF);
        uint32_t cup = po >= 0 && (int32_t)rd32(g_mem, comp + F_STAGE) >= po ? stage_at(comp, po) : 0;
        if (!readable(cup) || rd8(g_mem, cup + F_STAGE_TYPE) == STAGE_LEAGUE) continue;
        for (int k = 0; k < (int16_t)rd16(g_mem, cup + F_TEAMS) && k < CUP_TIES; k++)
            if (cup_team(cup, k, NULL) == team) return 1;
    }
    return 0;
}

/* The late ties of the edition (C31: the play-outs of March 2022 and 2024, the C/D play-offs of March 2026), made on
 * the first update day from 1 December before them, once the finals are over. 1 while the edition is not over for
 * them: they are to come, or they are made now or in play. 0 when the edition has none, when they cannot be made any
 * more, or when they are cancelled: a side of them plays the European play-offs of the same days (the rule of the
 * pages of the three editions; then the lowest of League C go down, or nobody moves in 2026).
 * Until then the object is complete (its finals are the last stage of +0x2c), so the winner is known in June
 * (0x6849e8..0x684a9e). Then the array gets one more slot. +0x4c keeps the end news from coming twice (0x6849e8). */
static int late_wait(uint32_t self)
{
    NlConf *c = conf_of(self);
    int year = year_of(self), gone = late_stage(self) >= 0, late = finals_stage(self) + 1;
    const SeasonNlEdition *now = c ? edition(c, year) : NULL;
    if (!now || !now->late1.month) return 0;
    SeasonNlEdition e = *now;
    if (gone) {                                          /* made: over when it is complete (its byte +0xb1) */
        uint32_t cup = stage_at(self, late_stage(self));
        return readable(cup) && !rd8(g_mem, cup + 0xb1u);
    }
    if ((int32_t)rd32(g_mem, self + F_STAGE) != finals_stage(self)) return 0;
    int ty = (int16_t)rd16(g_mem, 0xae2c90u + 2u), td = (int16_t)rd16(g_mem, 0xae2c90u);
    int ly = year + e.late1.year, leg = season_nl_day_of_year(e.late1.day, e.late1.month, ly);
    if (rt_unwinding) return 1;
    int due = season_nl_day_of_year(1, LATE_MONTH, ly - 1);
    if (rt_unwinding) return 1;
    if (ty < ly - 1 || (ty == ly - 1 && td < due)) return 1;
    if (ty > ly || (ty == ly && td > leg - 14)) return 0;
    SeasonNlRow rows[NL_MAX_NATIONS];
    SeasonNlTie ties[NL_MAX_TIES];
    int n = read_results(self, &e, rows);
    if (rt_unwinding) return 1;
    season_nl_rank(rows, n);
    int k = season_nl_ties(&e, rows, n, NL_STAGE_LATE, random_below, ties);
    if (rt_unwinding) return 1;
    for (int i = 0; i < k; i++)
        for (int s = 0; s < 2; s++) {
            uint32_t team = season_nl_nation_team(s ? ties[i].second : ties[i].first);
            if (rt_unwinding) return 1;
            if (!in_european_playoff(team, ly)) continue;
            fprintf(stderr, "recomp: season nl: %s: the ties of March %d are cancelled, %s plays the European play-offs\n",
                    label(&e), ly, win_str(nation_at(s ? ties[i].second : ties[i].first) + NATION_NAME));
            season_shape_form(self, ly - 1, "late:cancelled");
            return 0;
        }
    if (k <= 0) return 0;
    int count = stage_count(self);
    uint32_t old = rd32(g_mem, self + F_STAGES), stages = game_malloc(4u * (uint32_t)(count + 1));
    if (rt_unwinding || !stages || !readable(old)) return 0;
    memcpy(g_mem + stages, g_mem + old, 4u * (size_t)count);
    wr32(g_mem, self + F_STAGES, stages);
    wr32(g_mem, self + F_STAGE_COUNT, (uint32_t)(count + 1));
    game_free(old);
    if (rt_unwinding) return 1;
    if (!make_ties(self, &e, late, ties, k, "late ties")) {
        if (!rt_unwinding) wr32(g_mem, self + F_STAGE_COUNT, (uint32_t)count);
        return 0;
    }
    wr32(g_mem, self + F_STAGE, (uint32_t)late);
    char form[160], text[120];
    season_nl_ties_text(rows, n, ties, k, text, sizeof text);
    snprintf(form, sizeof form, "late:%s:%s", text, rule_text(stage_at(self, late)));
    season_shape_form(self, ly - 1, form);
    return 1;
}

/* The move to the next edition once the edition that the object holds is complete: its year and draw day.
 * The tables stay (the next draw reads them). The object then waits: its update does nothing before the draw
 * day (0x57fddf). A second call before the draw changes nothing. */
static void next_edition(uint32_t self)
{
    uint32_t st0 = stage_at(self, 0);
    int year = year_of(self);
    NlConf *c = conf_of(self);
    if (!c || !rd32(g_mem, self + F_DRAWN) || !readable(st0) || year_of(st0) != year) return;
    if (late_wait(self) || rt_unwinding) return;
    int next = next_year(c, year);
    const SeasonNlEdition *e = edition(c, next);
    if (!e) return;
    wr16(g_mem, self + F_YEAR, (uint32_t)next);
    set_draw_day(self, e);
    if (logging())
        fprintf(stderr, "recomp: season nl: the %s %d edition ends; the next is %s (%d), draw day %d of %d\n",
                c->confed, year, label(e), next, (int16_t)rd16(g_mem, self + F_DRAW_DAY), next + (int16_t)rd16(g_mem, self + F_DRAW_YEAR));
}

/* vtable +0x8, thiscall (): the season pass calls it on the update day of entry 1 (15 August) for a complete
 * competition whose vtable +0x2c gives 0 (0x5d5cab..0x5d5d1c; the copy takes the League base 0x48ce70 there,
 * the class's 0x57eb10 gives 1). Entry 1 changes its season only every second year (year step 2 at
 * 0x830fb6), so the update below also moves the object on the day after its finals end. */
static void start_new_season(void)
{
    uint32_t self = cpu.ecx;
    /* The hooks of the season change around it, as the wraps of every start_new_season do (season_starts.c):
     * the slot is a runtime function, so no wrap runs for it. The comps kind names the new season there. */
    int skip = season_change_start(self, 0);
    if (rt_unwinding) return;
    if (!skip && is_nl(self)) next_edition(self);
    if (rt_unwinding) return;
    season_change_start(self, 1);
    if (rt_unwinding) return;
    rt_ret_stdcall(0, 0);
}

static int group_done(uint32_t stage);
static void early_quarter_finals(uint32_t self, const SeasonNlEdition *e);

/* vtable +0x14, thiscall (Date *today, int full), ret 8. On the draw day of a new edition: the leagues from the
 * tables of the edition that ended, then the original start_new_season 0x57eb20 (it frees the tables and
 * stages, keeps the year, which is the game year, and calls set_up_rules), the stage array of the edition, and
 * the groups for the class's draw. Then the class's update 0x57fd60. */
static void update_for_date(void)
{
    uint32_t self = cpu.ecx, sp = cpu.esp, today = rd32(g_mem, sp + 4u), full = rd32(g_mem, sp + 8u);
    NlConf *conf = conf_of(self);
    draw_edition = NULL;
    if (conf && readable(today)) {
        int year = year_of(self);
        int day = (int16_t)rd16(g_mem, today), ty = (int16_t)rd16(g_mem, today + 2u);
        uint32_t held0 = stage_at(self, 0);
        if (!held_year(conf, year) && !(rd32(g_mem, self + F_DRAWN) && readable(held0) && year_of(held0) == year)) {
            /* Item 209: an object of a save that waits for a draw in a year with no edition now (2028 or 2032 for
             * CONCACAF) moves to the year after its last edition (stage one keeps that edition's year) that
             * holds one: after 2030-31 the 2031 edition, whose draw day becomes tomorrow if it has passed. */
            const SeasonNlEdition *last = last_edition(conf);
            int played = rd32(g_mem, self + F_DRAWN) && readable(held0) ? year_of(held0) : 0;
            int next = next_year(conf, last && played >= last->year && played < year ? played : year - 1);
            const SeasonNlEdition *n = edition(conf, next);
            /* Not an edition whose first matchday has passed (a save from September 2031 waits for 2034). */
            int found = 0;
            for (int k = 0; k < 8 && n && !rt_unwinding; k++) {
                int my = next + n->md[0].year, md = season_nl_day_of_year(n->md[0].day, n->md[0].month, my);
                if (my > ty || (my == ty && md > day)) {
                    found = 1;
                    break;
                }
                next = next_year(conf, next);
                n = edition(conf, next);
            }
            if (rt_unwinding) return;
            if (found) {
                wr16(g_mem, self + F_YEAR, (uint32_t)next);
                set_draw_day(self, n);
                if (logging())
                    fprintf(stderr, "recomp: season nl: the %s %d edition is not held; the next is %d, draw day %d of %d\n",
                            conf->confed, year, next, (int16_t)rd16(g_mem, self + F_DRAW_DAY),
                            next + (int16_t)rd16(g_mem, self + F_DRAW_YEAR));
                year = next;
            }
        }
        const SeasonNlEdition *e = edition(conf, year);
        int dday = (int16_t)rd16(g_mem, self + F_DRAW_DAY), dy = year + (int16_t)rd16(g_mem, self + F_DRAW_YEAR);
        if (e && full && day == dday && ty == dy) {
            SeasonNlEdition cur = *e;
            uint32_t st0 = stage_at(self, 0);
            int old = rd32(g_mem, self + F_DRAWN) && readable(st0) && year_of(st0) != year;
            if (old || !rd32(g_mem, self + F_DRAWN)) prepare_draw(self, &cur);
            if (rt_unwinding) return;
            if (old) {
                /* The year stays: the class steps it only while it lies before the game year (0x57eba3). */
                int16_t game_year = (int16_t)rd16(g_mem, GAME_YEAR);
                if (game_year > year) wr16(g_mem, GAME_YEAR, (uint32_t)year);
                game_free(rd32(g_mem, self + F_TEMPLATE));
                wr32(g_mem, self + F_TEMPLATE, 0);
                if (!rt_unwinding) call_this(QUAL_START, self, 0, NULL);
                if (game_year > year) wr16(g_mem, GAME_YEAR, (uint32_t)game_year);
                if (rt_unwinding) return;
                wr16(g_mem, self + F_YEAR, (uint32_t)year);
            }
            if (!rd32(g_mem, self + F_DRAWN)) {
                wr32(g_mem, self + F_FINISHED, 0);     /* else check_complete gives 1 at once (0x689b15) */
                draw_held = cur;
                draw_edition = &draw_held;
                make_stages(self, group_count(&cur), edition_stages(&cur));
                if (rt_unwinding) return;
                game_free(rd32(g_mem, self + F_TEMPLATE));
                wr32(g_mem, self + F_TEMPLATE, 0);
                if (rt_unwinding) return;
                call_this(QUAL_SET_UP_RULES, self, 0, NULL);
                if (rt_unwinding) return;
                wr16(g_mem, self + F_DRAW_DAY, (uint32_t)day);
                wr16(g_mem, self + F_DRAW_YEAR, (uint32_t)(ty - year));
                if (logging())
                    fprintf(stderr, "recomp: season nl: draw of %s (%d groups)\n", label(&cur), draw_groups_n);
            }
        }
    }
    uint32_t a[2] = {today, full};
    uint32_t r = call_this(QUAL_UPDATE, self, 2, a);
    draw_edition = NULL;
    if (rt_unwinding) return;
    const SeasonNlEdition *now = conf ? edition(conf, year_of(self)) : NULL;
    if (now && now->byes && readable(stage_at(self, 0)) && year_of(stage_at(self, 0)) == year_of(self))
        early_quarter_finals(self, now);
    if (rt_unwinding) return;
    /* All stages complete, the finals too: Comp::all_stages_complete (vtable +0xc, 0x48ce10) calls
     * check_complete (1, 1), which tests every stage up to +0x30 (0x689bb6..0x689be8). The flag +0xdd alone
     * is set when the League object's own table is done (0x689bea). */
    if (is_nl(self) && rd32(g_mem, self + F_FINISHED) && (int32_t)rd32(g_mem, self + F_STAGE) == stage_count(self) - 1 &&
        (vcall(self, 0xcu, 0, NULL) & 0xffu))
        next_edition(self);
    if (rt_unwinding) return;
    if (conf == &confs[0] && logging() && readable(today)) {
        season_nl_euro_log_slots((int16_t)rd16(g_mem, today), (int16_t)rd16(g_mem, today + 2u));
        if (rt_unwinding) return;
    }
    if (conf && logging() && readable(today)) {
        /* Test log: the state of the edition when it changes (stage, +0xdd of 0x689c06, the finals' complete
         * byte +0xb1 that Cup::check_complete 0x521e00 tests). */
        int fin = finals_stage(self);
        uint32_t cup = (int32_t)rd32(g_mem, self + F_STAGE) >= fin ? stage_at(self, fin) : 0;
        uint32_t state = (rd32(g_mem, self + F_STAGE) & 0xff) | (rd32(g_mem, self + F_FINISHED) ? 0x100u : 0) |
                         (readable(cup) && rd8(g_mem, cup + 0xb1u) ? 0x200u : 0) | (readable(cup) ? 0x400u : 0);
        if (state != conf->log_state)
            fprintf(stderr, "recomp: season nl: %s day %d of %d: stage %d, finished %d, finals %s%s\n", conf->confed,
                    (int16_t)rd16(g_mem, today), (int16_t)rd16(g_mem, today + 2u), (int)(state & 0xff),
                    !!(state & 0x100), readable(cup) ? "made" : "none", (state & 0x200) ? " and finished" : "");
        conf->log_state = state;
    }
    rt_ret_stdcall(r, 2);
}

/* C32: the quarter-finals of League A of CONCACAF: the fourth and the third of the four nations with byes against the
 * best and the other group winner, the second and the first against the best and the other runner-up; the nation with
 * the bye at home in the second leg (the pages of the three editions: the choice was theirs, three of four took it). */
static void quarter_finals(uint32_t self, const SeasonNlEdition *e)
{
    uint32_t club[4] = {0}, list[8];                    /* best winner, other winner, best second, other second */
    double score[4] = {0};
    for (int g = 0; g < 2 && g < e->groups[0]; g++) {
        uint32_t st = stage_at(self, g - 1), z[1] = {0};
        if (!readable(st)) return;
        call_this(TABLE_SORT, st, 1, z);
        if (rt_unwinding) return;
        uint32_t table = rd32(g_mem, st + F_TABLE);
        for (int p = 0; readable(table) && p < 2 && p < (int16_t)rd16(g_mem, st + F_TEAMS); p++) {
            uint32_t row = table + (uint32_t)p * ROW_SIZE;
            double sc = season_chain_row_score(st, row);
            int at = 2 * p + (g == 1 && sc <= score[2 * p]);
            if (g == 1 && at == 2 * p) club[2 * p + 1] = club[2 * p];
            club[at] = rd32(g_mem, row), score[at] = sc;
        }
    }
    SeasonNlRow rows[NL_MAX_NATIONS];
    SeasonNlEdition old = *e;
    int n = read_results(self, &old, rows), byes[4], m = 0;
    if (rt_unwinding) return;
    for (int i = 0; i < n; i++)
        if (rows[i].group == 0 && m < 4) byes[m++] = rows[i].nation;
    if (m < 4 || !club[0] || !club[1] || !club[2] || !club[3]) {
        fprintf(stderr, "recomp: season nl: %s: no quarter-finals, %d nations with byes\n", label(e), m);
        return;
    }
    for (int k = 0; k < 4; k++) {
        list[2 * k] = club[k];
        list[2 * k + 1] = season_nl_nation_team(byes[3 - k]);
        if (rt_unwinding) return;
        if (logging())
            fprintf(stderr, "recomp: season nl: %s quarter-final %d: %s v %s\n", label(e), k + 1,
                    win_str(nation_at(season_nl_nation_of_club(club[k])) + NATION_NAME),
                    win_str(nation_at(byes[3 - k]) + NATION_NAME));
    }
    int slot = held_groups(self) - 1, made = make_cup(self, slot, list, 8);
    if (made && !rt_unwinding) wr32(g_mem, self + F_STAGE, (uint32_t)slot);
}

/* C32: the winners of the quarter-finals by their record in them (season_chain_record_cmp): 1 v 4 and 2 v 3. */
static int qf_winners(uint32_t self, uint32_t w[4])
{
    uint32_t stage = stage_at(self, held_groups(self) - 1), list = readable(stage) ? rd32(g_mem, stage + 0xa7u) : 0;
    uint32_t ties = readable(stage) ? rd32(g_mem, stage + 0xadu) : 0, round = readable(ties) ? rd32(g_mem, ties) : 0;
    ChainRecord rec[4];
    int n = 0;
    for (int t = 0; readable(list) && readable(round) && t < 4; t++) {
        /* The club list (6 bytes, the fate at +5, 1 a winner) and the ties, as season_club_chain_game.c. */
        uint32_t first = rd32(g_mem, list + 12u * (uint32_t)t), second = rd32(g_mem, list + 12u * (uint32_t)t + 6u);
        int won1 = g_mem[list + 12u * (uint32_t)t + 5] == 1, won2 = g_mem[list + 12u * (uint32_t)t + 11] == 1;
        if (won1 == won2) return 0;
        uint32_t tie = round + 0x35u * (uint32_t)t;
        int a1 = (int8_t)g_mem[tie + 0x14], b1 = (int8_t)g_mem[tie + 0x15];
        int b2 = (int8_t)g_mem[tie + 0x1e], a2 = (int8_t)g_mem[tie + 0x1f];
        ChainRecord r = {0, 0, 0, 0};
        season_chain_record_add(&r, won1 ? a1 : b1, won1 ? b1 : a1, !won1);
        season_chain_record_add(&r, won1 ? a2 : b2, won1 ? b2 : a2, won1);
        int at = n++;
        for (; at > 0 && season_chain_record_cmp(&r, &rec[at - 1]) > 0; at--) rec[at] = rec[at - 1], w[at] = w[at - 1];
        rec[at] = r, w[at] = won1 ? first : second;
    }
    return n == 4;
}

int season_nl_concacaf_results(int year, SeasonNlRow *rows, int winners[4], int *n_winners)
{
    NlConf *c = &confs[1];
    uint32_t self = season_comps_object(c->def), st0 = self ? stage_at(self, 0) : 0, w[4];
    *n_winners = 0;
    if (!self || !readable(st0) || !rd32(g_mem, self + F_DRAWN) || year_of(st0) != year) return 0;
    const SeasonNlEdition *e = edition(c, year);
    if (!e) return 0;
    SeasonNlEdition old = *e;
    old_layout(self, &old);
    for (int g = 0; g < held_groups(self); g++)
        if (!group_done(stage_at(self, g - 1))) return 0;       /* the league phase is not over */
    int n = read_results(self, &old, rows);
    if (rt_unwinding) return 0;
    season_nl_rank(rows, n);
    if (has_qf(self) && (int32_t)rd32(g_mem, self + F_STAGE) >= held_groups(self) - 1 && qf_winners(self, w))
        for (int i = 0; i < 4; i++) winners[(*n_winners)++] = season_nl_nation_of_club(w[i]);
    return n;
}

/* 1 when every row of a group's table has its matches (check_complete 0x689b47..0x689b64). */
static int group_done(uint32_t stage)
{
    uint32_t table = readable(stage) ? rd32(g_mem, stage + F_TABLE) : 0;
    int teams = readable(table) ? (int16_t)rd16(g_mem, stage + F_TEAMS) : 0, want = readable(table) ? (int16_t)rd16(g_mem, stage + 0xa7u) : 0;
    for (int r = 0; r < teams; r++)
        if ((int8_t)rd8(g_mem, table + (uint32_t)r * ROW_SIZE + 0x11u) < want) return 0;
    return teams > 0 && want > 0;
}

/* The quarter-finals play in the November window, before the last match days of Leagues B and C, and League calls
 * advance_stage only when every stage up to +0x30 is complete (0x6849aa..0x6849e0). So they are made on the day after
 * the League A groups end, in their slot after the groups: +0x30 then covers the groups of B and C and them, and
 * advance_stage makes the finals when all are complete. */
static void early_quarter_finals(uint32_t self, const SeasonNlEdition *e)
{
    if (!has_qf(self) || !e->byes || !rd32(g_mem, self + F_DRAWN) ||
        (int32_t)rd32(g_mem, self + F_STAGE) != held_groups(self) - 2)
        return;
    for (int g = 0; g < e->groups[0]; g++)
        if (!group_done(stage_at(self, g - 1))) return;
    SeasonNlEdition held = *e;
    quarter_finals(self, &held);
}

/* The form note of an edition (season_shape.h): what the object built in the season of its league phase. */
static void note_form(uint32_t self, const SeasonNlEdition *e, const char *march)
{
    char form[220];
    snprintf(form, sizeof form, "%s%s%s%s", march, *march ? "|" : "", "sf2|f1",
             !e->third ? "" : e->third == 2 ? "+third:ep" : "+third:p");
    season_shape_form(self, e->year, form);
}

/* The ties of a stage of one round as the list that made it holds them (cup_team). */
static int stage_ties(uint32_t cup, SeasonNlTie *out)
{
    int n = readable(cup) ? (int16_t)rd16(g_mem, cup + F_TEAMS) / 2 : 0;
    if (n > NL_MAX_TIES) n = NL_MAX_TIES;
    for (int k = 0; k < n; k++)
        out[k] = (SeasonNlTie){season_nl_nation_of_club(cup_team(cup, 2 * k, NULL)), season_nl_nation_of_club(cup_team(cup, 2 * k + 1, NULL))};
    return n;
}

/* The form of the March stages as the object holds them, for note_form in June (also after a load). */
static void march_form(uint32_t self, const SeasonNlEdition *e, char *out, size_t room)
{
    SeasonNlRow rows[NL_MAX_NATIONS];
    SeasonNlTie qf[NL_MAX_TIES], po[NL_MAX_TIES];
    char text[2][100];
    int g = held_groups(self), n = read_results(self, e, rows);
    if (rt_unwinding) return;
    season_nl_rank(rows, n);
    season_nl_ties_text(rows, n, qf, stage_ties(stage_at(self, g - 1), qf), text[0], sizeof text[0]);
    season_nl_ties_text(rows, n, po, stage_ties(stage_at(self, g), po), text[1], sizeof text[1]);
    int at = snprintf(out, room, "qf:%s:%s|po:", text[0], rule_text(stage_at(self, g - 1)));
    if (at < (int)room) snprintf(out + at, room - (size_t)at, "%s:%s", text[1], rule_text(stage_at(self, g)));
}

/* The March stages (C31): the quarter-finals and the play-offs, made together when every group is complete. */
static int make_march(uint32_t self, const SeasonNlEdition *e)
{
    SeasonNlRow rows[NL_MAX_NATIONS];
    SeasonNlTie qf[NL_MAX_TIES], po[NL_MAX_TIES];
    int n = read_results(self, e, rows), g = held_groups(self);
    if (rt_unwinding) return 0;
    season_nl_rank(rows, n);
    int k = season_nl_ties(e, rows, n, NL_STAGE_QF, random_below, qf);
    if (rt_unwinding) return 0;
    int m = season_nl_ties(e, rows, n, NL_STAGE_MARCH, random_below, po);
    if (rt_unwinding) return 0;
    if (k != 4 || m <= 0) {
        fprintf(stderr, "recomp: season nl: %s: %d quarter-finals and %d play-offs cannot be made\n", label(e), k, m);
        return 0;
    }
    if (!make_ties(self, e, g - 1, qf, k, "quarter-final") || !make_ties(self, e, g, po, m, "play-off")) return 0;
    wr32(g_mem, self + F_STAGE, (uint32_t)g);
    return 1;
}

/* The finals of four: A1 v A4 and A2 v A3 for CONCACAF (item C32, slice 28); for UEFA an open draw, as the pages of
 * the finals of 2021, 2023 and 2025 give it (the pairs of the list at random). */
static void make_finals(uint32_t self, const SeasonNlEdition *e, const uint32_t w[4])
{
    uint32_t bracket[4] = {w[0], w[3], w[1], w[2]};
    if (!strcmp(e->confed, "UEFA"))
        for (int i = 3; i > 0; i--) {
            int k = random_below(i + 1);
            if (rt_unwinding) return;
            uint32_t x = bracket[i];
            bracket[i] = bracket[k];
            bracket[k] = x;
        }
    int idx = finals_stage(self);
    int made = make_cup(self, idx, bracket, 4);
    if (rt_unwinding) return;
    if (made) wr32(g_mem, self + F_STAGE, (uint32_t)idx);
    uint32_t cup = made ? stage_at(self, idx) : 0;
    if (made && has_qf(self)) {         /* the form for the format-row check: League A as it was built (C32) */
        uint32_t qs = stage_at(self, idx - 1), qr = readable(qs) ? rd32(g_mem, qs + 0xa3u) : 0, fr = rd32(g_mem, cup + 0xa3u);
        char form[80];
        snprintf(form, sizeof form, "G%dm%d|K%dx%d%s|K2x1|K1x1%s", e->groups[0], (int16_t)rd16(g_mem, self + 0xa7u),
                 (int16_t)rd16(g_mem, qs + F_TEAMS) / 2, readable(qr) ? rd8(g_mem, qr + 0x21u) : 0,
                 readable(qr) && (rd16(g_mem, qr + 0xdu) & 4u) ? "" : "a",
                 (int16_t)rd16(g_mem, cup + 0x3cu) < 3 || !readable(fr) ? "" :
                 rd16(g_mem, fr + 2u * ROUND_SIZE + 0xdu) & 2u ? "&K1x1e" : "&K1x1");
        season_shape_form(self, e->season, form);
    } else if (made && !strcmp(e->confed, "UEFA")) {
        char march[160] = "";
        if (march_stages(self)) march_form(self, e, march, sizeof march);
        if (rt_unwinding) return;
        note_form(self, e, march);
    }
    if (logging() && readable(cup)) {
        /* Test log: the round records as the stage holds them (+0xa3, count +0x3c; class doc 12.1). */
        uint32_t rr = rd32(g_mem, cup + 0xa3u);
        int nr = (int16_t)rd16(g_mem, cup + 0x3cu);
        for (int k = 0; readable(rr) && k < nr && k < 4; k++) {
            uint32_t r = rr + (uint32_t)k * ROUND_SIZE;
            fprintf(stderr, "recomp: season nl: finals round %d: draw day %d +%d, match day %d +%d, id 0x%x, flags 0x%x, "
                    "teams %d, ties %d, entrants %d, legs %d\n", k, (int16_t)rd16(g_mem, r), (int8_t)rd8(g_mem, r + 2u),
                    (int16_t)rd16(g_mem, r + 3u), (int8_t)rd8(g_mem, r + 5u), rd16(g_mem, r + 7u), rd16(g_mem, r + 0xdu),
                    (int16_t)rd16(g_mem, r + 0x18u), (int16_t)rd16(g_mem, r + 0x1au), (int16_t)rd16(g_mem, r + 0x1cu),
                    rd8(g_mem, r + 0x21u));
        }
        fprintf(stderr, "recomp: season nl: finals stage: rounds %d, year %d, complete %d\n", nr,
                (int16_t)rd16(g_mem, cup + 0x40u), rd8(g_mem, cup + 0xb1u));
    }
    if (logging()) {
        fprintf(stderr, "recomp: season nl: %s finals:", label(e));
        for (int k = 0; k < 4; k++)
            fprintf(stderr, " %s;", bracket[k] ? win_str(nation_at(season_nl_nation_of_club(bracket[k])) + NATION_NAME) : "none");
        fputc('\n', stderr);
    }
}

/* vtable +0x28, thiscall (), called when every stage up to +0x30 is complete and +0x30 is not the last one
 * (0x6849aa..0x6849e0). After the groups: the March stages of an edition that has them, else the finals of the group
 * winners of League A. After the March stages: the finals of the quarter-final winners. The late ties come from the
 * update (late_wait). */
static void advance_stage(void)
{
    uint32_t self = cpu.ecx;
    int groups = held_groups(self), cur = (int32_t)rd32(g_mem, self + F_STAGE);
    NlConf *c = conf_of(self);
    const SeasonNlEdition *now = c ? edition(c, year_of(self)) : NULL;
    SeasonNlEdition e;                                  /* edition() may give the static `repeat` */
    if (now) {
        e = *now;
        old_layout(self, &e);
    }
    if (now && has_qf(self) && e.byes && cur < groups - 1) {
        /* The quarter-finals could not be made (fewer than four nations with byes): the edition goes on with no slot for
         * them, and the first two of each group play the finals. */
        wr32(g_mem, self + F_STAGE_COUNT, (uint32_t)groups);
        set_stage_bytes(self, groups, 0);
        cur = groups - 2;
    }
    if (now && groups >= 2 && e.groups[0] >= 2 && cur < finals_stage(self)) {
        uint32_t w[4] = {0};
        if (has_qf(self) && e.byes) {
            if (qf_winners(self, w)) make_finals(self, &e, w);
            else fprintf(stderr, "recomp: season nl: %s: the quarter-finals give no four winners\n", label(&e));
        } else if (march_stages(self) == 2 && cur < groups) {
            make_march(self, &e);
        } else if (march_stages(self) == 2) {
            for (int k = 0; k < 4; k++) w[k] = tie_side(stage_at(self, groups - 1), k, 1);
            if (w[0] && w[1] && w[2] && w[3]) make_finals(self, &e, w);
        } else {
            int a_groups = e.groups[0] < 4 ? e.groups[0] : 4;
            for (int g = 0; g < a_groups; g++) {
                uint32_t st = stage_at(self, g - 1), z[1] = {0};
                if (!readable(st)) continue;
                call_this(TABLE_SORT, st, 1, z);
                if (rt_unwinding) return;
                uint32_t table = rd32(g_mem, st + F_TABLE);
                if (readable(table)) w[g] = rd32(g_mem, table);
                if (readable(table) && e.byes && g < 2 && (int16_t)rd16(g_mem, st + F_TEAMS) > 1)
                    w[2 + g] = rd32(g_mem, table + ROW_SIZE);       /* A1 v B2, B1 v A2 */
            }
            make_finals(self, &e, w);
        }
        if (rt_unwinding) return;
    }
    rt_ret_stdcall(0, 0);
}

/* vtable +0x44, thiscall (team, status, stage as a byte, &code, fixture, arg), ret 0x18, from Cup::
 * add_team_result_news 0x519690 (0x51970c): the League base 0x686940 for the groups and the finals, as before. A
 * result of the two-leg stages (C31) is no title and no fate of the competition: -1 gives no news item and no record
 * (0x519711..0x519716). */
static void stage_result(void)
{
    uint32_t self = cpu.ecx, args[6];
    for (int i = 0; i < 6; i++) args[i] = rt_arg(i);
    int stage = (int8_t)args[2];
    uint32_t r = 0xffffffffu;
    if (!is_nl(self) || stage <= (int8_t)rd8(g_mem, self + F_LAST_GROUP) || stage == finals_stage(self))
        r = call_this(LEAGUE_RESULT, self, 6, args);
    if (rt_unwinding) return;
    rt_ret_stdcall(r, 6);
}

/* vtable +0x30, thiscall () (the class's 0x90fbe0 takes no argument, ret at 0x90fbef): the history of the edition (the winner, runner-up and third), from the finals:
 * the Cup version takes the clubs with fates 1, 2 and 3 of its club list and writes them with 0x4afce0
 * (docs/research/2026-10-18-club-world-formats.md, slot 12 0x519a90). The Euro forwards to its knockout stage
 * the same way (0x40f590). With no finals, no history. */
static void history(void)
{
    uint32_t self = cpu.ecx;
    int fin = finals_stage(self);
    uint32_t cup = is_nl(self) && (int32_t)rd32(g_mem, self + F_STAGE) >= fin ? stage_at(self, fin) : 0;
    if (readable(cup)) {
        vcall(cup, 0x30u, 0, NULL);
        if (rt_unwinding) return;
    }
    call_this(QUAL_CLEAR, self, 0, NULL);       /* the class's own slot 12 (0x90fbe0, nation teams) */
    if (rt_unwinding) return;
    rt_ret_stdcall(0, 0);
}

/* vtable +0x48, build_fate_news_text, thiscall (10 arguments), ret 0x28. Slot 18 takes the League base 0x48c6d0, which
 * knows the fates 0, 1, 2, 3 and 5 and writes "ERROR: No league fate yet" for any other (0x48ca7d). The League's
 * announce_team_status 0x686670 posts the item of a group (type 12, 0x686720) with fates 6, 7 and 0xfe and no fixture.
 * These go to comp_util_write_group_qualify_news 0x4b4590 (team, group name code, competition record, fate, full,
 * text), which the class's own slot 0x57d700 calls for fates 7 and 0xfe (0x57d73b). */
static void fate_text(void)
{
    uint32_t self = cpu.ecx, args[10];
    int fate = (int8_t)rt_arg(1);
    for (int i = 0; i < 10; i++) args[i] = rt_arg(i);
    if (!args[4] && (fate == 6 || fate == 7 || fate == -2)) {
        static int logged;
        uint32_t group[6] = {args[0], args[3] & 0xffffu, rd32(g_mem, self + 4u), (uint32_t)fate, args[8], args[9]};
        if (!logged++) fprintf(stderr, "recomp: nations league: group news of fate %d, code %u\n", fate, group[1]);
        call_cdecl(GROUP_NEWS, 6, group);
    } else {
        call_this(LEAGUE_FATE_TEXT, self, 10, args);
    }
    if (rt_unwinding) return;
    rt_ret_stdcall(0, 10);
}

static uint32_t build_vtable(const SeasonCompDef *d)
{
    uint32_t v = season_comps_vtable(d, QUAL_VTABLE, VTABLE_SLOTS);
    if (!v) return 0;
    /* The League base functions where the class feeds the European Championship (class doc 10), and slot 11
     * (0x48ce70 returns 0, so the season pass may start the object; the class's 0x57eb10 returns 1). */
    static const int base_slots[] = {11, 14, 17, 18, 23, 26, 28, 29, 30, 37};
    for (size_t i = 0; i < sizeof base_slots / sizeof base_slots[0]; i++)
        wr32(g_mem, v + 4u * (uint32_t)base_slots[i], rd32(g_mem, LEAGUE_VTABLE + 4u * (uint32_t)base_slots[i]));
    season_comps_set_slot(v, 2, "nl_start_new_season", start_new_season);
    season_comps_set_slot(v, 5, "nl_update_for_date", update_for_date);
    season_comps_set_slot(v, 10, "nl_advance_stage", advance_stage);
    season_comps_set_slot(v, 12, "nl_history", history);
    season_comps_set_slot(v, 15, "nl_round_template", round_template);
    season_comps_set_slot(v, 17, "nl_stage_result", stage_result);
    season_comps_set_slot(v, 18, "nl_fate_text", fate_text);
    return v;
}

/* The make function of the def (season_comps.h). New: the constructor with the edition year (an even year, so
 * the constructor's year, rounded to the Euro cycle from year - 1, is not below it and the 2002 history of
 * 0x57d01a does not run), then the vtable copy, the year, the stage array and the rules of the edition. Load:
 * the constructor reads the object from its file (0x57cf21); the stage bytes follow the saved stage count. */
/* 1 while nl_make runs the Euro qualifying constructor: its epilogue (0x57d03b) calls rt_euroq_rules while the
 * object still has the class's vtable, so the loaded places +0xbe and +0xbf of a Nations League would take the
 * Euro qualifying's (load sweep). */
static int in_ctor;
int season_nl_in_ctor(void) { return in_ctor; }

/* 0.6.2 slice 8, open items 4 and 21: the record "Asian Cup Qualifying" keeps its short name "Asian Cup Quals"
 * (+0x38, the name of the history screen) and its continent Asia (+0x59) after the rename of its long name, so the
 * history screen showed European winners of the "Asian Cup Quals". The record takes the short name of the
 * competition and the continent and colours (+0x59, +0x61, +0x65) of the record "European Championship
 * Qualifying" (key id 0x9cf784: its name check at 0x606e24 names EUROPEAN_CHAMPIONSHIP_QUALIFYING, 0x9d7a68). The
 * copy holds whatever the fields hold, ids before the id pass or pointers after it, as the two records are in the
 * same state. The nation (+0x5d, -2 for both) and the level (+0x69: 12; the officials code compares it at 0x79d447)
 * stay. The type of its fixtures does not change: 0x48dd70 asks the list 0x669ae0 before 0x669470, and the wrap
 * nl_international below holds the Nations League. The game's decisions do change, as intended: the match day
 * code plays the matches of a continental competition on the full engine when its continent (+0x59) holds a
 * loaded nation (0x6b66b6..0x6b66ce mark the continents, 0x6b6919..0x6b692d test the record's), so on continent
 * Asia the Nations League of a European game had quick results, and now it plays as the Euro qualifying does.
 * Other readers of +0x59 (inference from a search, not each read): the human interest flags 0x6b634b, the entrant
 * test 0x48dba5 and the key nation entry 0x669597. The make function runs at the first edition and at every load,
 * so a save of 0.6.0 or 0.6.1 gets the record at load, and its next save keeps it (the record is in
 * nation_comp.dat of the save). Only the Nations League uses the record (nations doc 5.5), so no other
 * competition changes. */

static void nl_record_to_europe(const SeasonCompDef *d, uint32_t rec, int loading)
{
    uint32_t base = rd32(g_mem, COMP_RECORDS), key = rd32(g_mem, EURO_QUAL_KEY);
    uint32_t count = rd32(g_mem, COMP_RECORD_COUNT);
    if (!readable(rec) || !readable(base) || key >= count || count > 100000u) return;
    uint32_t euro = base + key * COMP_RECORD_SIZE;
    if (euro == rec) return;
    int changed = memcmp(g_mem + rec + REC_SHORT, d->comp, strlen(d->comp) + 1) != 0;
    for (uint32_t f = REC_CONTINENT; f < REC_COLOURS_END; f += 4) {
        if (f == REC_NATION) continue;
        if (rd32(g_mem, rec + f) != rd32(g_mem, euro + f)) changed = 1;
        wr32(g_mem, rec + f, rd32(g_mem, euro + f));
    }
    memset(g_mem + rec + REC_SHORT, 0, REC_SHORT_ROOM);
    snprintf((char *)g_mem + rec + REC_SHORT, REC_SHORT_ROOM, "%s", d->comp);
    if (changed)
        fprintf(stderr, "recomp: season nl: record %d takes the short name %s and the continent of record %d%s\n",
                (int)rd32(g_mem, rec), d->comp, (int)rd32(g_mem, euro), loading ? " (repaired at load)" : "");
}

/* A history row of the Nations League written before its first edition (the lists of season_history.c, issue 145):
 * the record takes the short name, continent and colours of the Nations League at once, as nl_make does at the first
 * edition. Without it the history screen and the record show a European winner under the free Asian record. */
void season_nl_history_record(uint32_t rec)
{
    if (rec && rec == season_comps_record(season_nl_comp.record)) nl_record_to_europe(&season_nl_comp, rec, 0);
}

static uint32_t nl_make(const SeasonCompDef *d, uint32_t rec, int year, int loading)
{
    NlConf *c = conf_of_def(d);
    const SeasonNlEdition *first = loading || !c ? NULL : first_edition(c, year);
    if (!c || (!loading && !first)) return 0;
    SeasonNlEdition copy = first ? *first : (SeasonNlEdition){0};
    const SeasonNlEdition *e = first ? &copy : NULL;    /* first can be c->repeat, which edition() writes again */
    uint32_t v = build_vtable(d);
    uint32_t na[1] = {QUAL_SIZE};
    uint32_t obj = v ? call_cdecl(GAME_NEW, 1, na) : 0;
    if (rt_unwinding || !readable(obj)) return 0;
    uint32_t ca[2] = {loading ? (uint32_t)year : (uint32_t)e->year, rec};
    in_ctor = 1;
    obj = call_this(QUAL_CTOR, obj, 2, ca);
    in_ctor = 0;
    if (rt_unwinding || !readable(obj)) return 0;
    wr32(g_mem, obj, v);
    if (c == &confs[0]) nl_record_to_europe(d, rec, loading);  /* the CONCACAF def has its own record (`like`) */
    if (loading) {
        held_groups_at_load(obj, c == &confs[1]);
        return obj;
    }
    wr16(g_mem, obj + F_YEAR, (uint32_t)e->year);
    make_stages(obj, group_count(e), edition_stages(e));
    if (rt_unwinding) return 0;
    set_up(obj, e);
    if (rt_unwinding) return 0;
    if (logging())
        fprintf(stderr, "recomp: season nl: %s (%d groups), draw day %d of %d\n", label(e), group_count(e),
                (int16_t)rd16(g_mem, obj + F_DRAW_DAY), e->year + (int16_t)rd16(g_mem, obj + F_DRAW_YEAR));
    return obj;
}

/* Open item 61: the rule of a season for the comps module (season_comps.h, `held`). The rules table ends with a
 * row "not_held" for 2027 (no edition known after 2026-27), and after the last row its rule stays (Q248), so a
 * game that started from 2027 on got no Nations League: the module made no object and, for CONCACAF, no
 * record. After the last table edition the last cycle continues (decision A): for UEFA an edition's league phase
 * is in every second season and its finals in the season after, so every season holds one; CONCACAF has seasons
 * with none (item 209), where the object waits for its next draw. A game that started
 * earlier keeps its object and is not changed (the module makes an object once). Inside the table: the table. */
static int nl_held(const SeasonCompDef *d, int s)
{
    NlConf *c = conf_of_def(d);
    const SeasonNlEdition *last = c ? last_edition(c) : NULL;
    if (last && s > last->season) return 1;
    return season_comps_held(d->comp, s);
}

const SeasonCompDef season_nl_comp = {"UEFA Nations League", "new_uefa_nations_league", RECORD_NAME, ENTRY, nl_make,
                                      NULL, NULL, 0, 0, nl_held};

/* Part b (Q368): the CONCACAF Nations League on a new record (season_comps.h, `like`): the continent, nation and
 * colour ids of the CONCACAF World Cup qualifying record. Level 14 (inference: below the qualifying of a finals,
 * which the officials code compares at 0x79d447; the World Cup has 20). */
const SeasonCompDef season_nl_concacaf_comp = {"CONCACAF Nations League", "new_concacaf_nations_league",
                                               "CONCACAF Nations League", ENTRY, nl_make,
                                               "World Cup CONCACAF Qualifying Section", "CONCACAF Nations League", 14,
                                               0, nl_held};

/* ---- Wraps of the class's direct calls (class doc 2) ---- */

void o_0057f600(void);
void o_0057dab0(void);
void o_0057d9d0(void);
void o_0057f920(void);
void o_0057fa10(void);
void o_00669ae0(void);

/* collect_entrants, thiscall (), returns 1: the Nations League takes its nations at the draw. */
RT_WRAP(0057f600, nl_collect_entrants)
{
    if (!is_nl(cpu.ecx)) {
        uint32_t self = cpu.ecx;
        o_0057f600();
        if (!rt_unwinding) {
            uint32_t eax = cpu.eax;
            season_wcq26_log_pool(self, "euro qualifying (original)");      /* O188 test log */
            cpu.eax = eax;
        }
        return;
    }
    rt_ret_stdcall(1, 0);
}

/* draw_groups, thiscall (): the groups of prepare_draw into the draw grid +0xf7, six places a group. */
RT_WRAP(0057dab0, nl_draw_groups)
{
    uint32_t self = cpu.ecx;
    if (!is_nl(self)) {
        o_0057dab0();
        return;
    }
    uint32_t grid = game_malloc((uint32_t)(draw_groups_n > 0 ? draw_groups_n : 1) * GROUP_ROOM * 4u);
    if (rt_unwinding) return;
    for (int g = 0; grid && g < draw_groups_n; g++)
        for (int i = 0; i < draw_size[g]; i++)
            wr32(g_mem, grid + 4u * (uint32_t)(g * GROUP_ROOM + i), draw_team[g][i]);
    wr32(g_mem, self + F_GRID, grid);
    rt_ret_stdcall(0, 0);
}

/* get_group_team_count, thiscall (group index as a byte, from -1), ret 4, returns a short. */
RT_WRAP(0057d9d0, nl_group_size)
{
    uint32_t self = cpu.ecx;
    if (!is_nl(self)) {
        o_0057d9d0();
        return;
    }
    int g = (int8_t)rd8(g_mem, cpu.esp + 4u) + 1;
    rt_ret_stdcall(g >= 0 && g < draw_groups_n ? (uint32_t)draw_size[g] : 0u, 1);
}

/* create_runners_up_stage, thiscall (): none. The current stage is the last group (the original's sets
 * +0x30 = +0x100 at 0x57f9eb), so the League update calls advance_stage when every group is complete. */
RT_WRAP(0057f920, nl_runners_up)
{
    uint32_t self = cpu.ecx;
    if (!is_nl(self)) {
        o_0057f920();
        return;
    }
    wr32(g_mem, self + F_STAGE, (uint32_t)(held_groups(self) - 2));
    rt_ret_stdcall(0, 0);
}

/* update_runners_up_table, thiscall (): none. */
RT_WRAP(0057fa10, nl_runners_up_table)
{
    if (!is_nl(cpu.ecx)) {
        o_0057fa10();
        return;
    }
    rt_ret_stdcall(0, 0);
}

/* The group stages of the draw: `cmp edi, 8` at 0x57ff34 (seasons.py) makes stage[0..7]. */
uint32_t rt_nl_group_stages(uint32_t self, uint32_t original)
{
    return is_nl(self) ? (uint32_t)(held_groups(self) - 1) : original;
}

int season_nl_international(uint32_t rec)
{
    if (!rec) return 0;
    for (int i = 0; i < CONFS; i++) {
        if (rec == season_comps_record_of(confs[i].def)) return 1;     /* also at a load (open item 91) */
    }
    return season_gold_cup_record(rec);
}

/* 0x669ae0, cdecl (record), returns 1 for the records of the list of international competitions (nations doc
 * 2.1): their fixtures are of type 1, so the squads are called up, the players are released, the friendlies
 * keep off them and the FIFA ranking counts them as the Euro qualifiers do (nations doc 1, point 4). */
RT_WRAP(00669ae0, nl_international)
{
    uint32_t rec = rd32(g_mem, cpu.esp + 4u);
    if (season_comps_on() && rec && season_nl_international(rec)) {
        rt_ret_cdecl(1);
        return;
    }
    o_00669ae0();
}

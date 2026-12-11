/* The Campeonato Brasileiro Série C at its real size and stages (0.7.4 slice 21b, item S16, issue 191). The forms by
 * season are season_bra_third_plan.c, the ties and groups season_bra_stage.c.
 *
 * The class. BraNatThird 0x42d2c0 (size 0xf2, vtable 0x967f00) plays a fixed form: set_up_rules 0x42de50 (2 meetings,
 * places {2, 0, 0, 2} at +0xbe, flags +0xd9 8: the top rows of a group get status 6, 0x6851dd..0x6851ff, the last ones
 * 3), create_table 0x42dc90 (a pool +0xee of 56 clubs of the division, shuffled, the first 7 in the own table),
 * create_group_stage 0x42ee80 for groups 0 to 6 (the constructor 0x42d4c1..0x42d4dd, start_new_season 0x42e0c2..
 * 0x42e0d0), set_predicted_positions 0x42f0a0 (the pool of 56), advance_stage 0x42e380 (stages 7 to 10). The pool is
 * freed after the groups (0x42d4e6..0x42d500, 0x42e0d9..0x42e0ec). League::update_for_date 0x6847c0 calls advance_stage
 * when the own table and every stage up to +0x30 are complete and +0x30 < +0x2c - 1 (0x6849aa..0x6849e3), and ends the
 * season with vtable +0x30 when +0x30 is the last (0x684a8b): 0x5e93e0, the honours of stage 10.
 *
 * Here, in a season game with the league sizes on, the division plays the form of its rules row. Phase 1: the own table
 * is the first group (or the one table), the others are League_Stages 0 to groups - 2, all made by the first call of
 * create_group_stage. +0x30 is then groups - 2 (-1 with one table). Each advance builds the next phase (its stages take
 * the next slots), and the last one settles the champion. +0x2c is +0x30 + 2 while an advance is to come, +0x30 + 1 from
 * the settle, so the season ends the next day. The clubs that go up keep status 0 (the champion 5) in their row of phase
 * 1, as the class does with its semi-finalists (0x42ebac..0x42ec16), and the clubs that go down the 3 of their table, so
 * the save holds the result.
 *
 * The season change. BraNatFirst::start_new_season 0x42a640 calls the chain 0x42ae90 (0x42a653), the cup entrants
 * 0x42b760, the refresh 0x42b520 (0x42a662) and the state exchange 0x42b130, then frees its table, where the size step of
 * Série A and B runs. The chain reads stage slots 0 to 6 with no test (0x42aee3..0x42af90) and calls
 * league_promote_and_relegate 0x689c80 for each group. The wrap calls it once, with one table of every club of the
 * division in the order of the season. The refresh gives the 16 best Brazilian clubs with no division the third division
 * and sends the rows of status 3 to none. The wrap sends the rows of status 3 out as the original does (0x42b6ba..
 * 0x42b72b) and brings the division to the count of its next row: the worst placed clubs leave, or the best Brazilian
 * clubs with no division join (the Série D of real life is outside the game, L5).
 *
 * A season that the class built (a save of an older build) is told by its 11 stages and its table of 7, and plays the
 * class's form to its end; the refresh then brings the count to the next row. The base game and
 * RECOMP_LEAGUE_SIZES=off never act here. */
#include "win.h"
#include "season_english.h"
#include "../rt_host.h"
#include "season.h"
#include "season_bra_stage.h"
#include "season_bra_states.h"
#include "season_bra_third.h"
#include "season_change.h"
#include "season_clubs.h"
#include "season_league.h"
#include "season_po_shapes.h"
#include "season_rules.h"
#include "season_shape.h"
#include "season_sizes.h"
#include "season_template.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void season_cup_engine_gre_honours(void (*original)(void));   /* season_cup_engine.c */

#define FILE_C "bra_nat_third"

#define COMP_RECORD 4u
#define COMP_STATS 8u
#define COMP_STAGES 0xcu
#define COMP_STAGE_COUNT 0x2cu
#define COMP_STAGE_NOW 0x30u
#define COMP_NAME_ID 0x3au
#define COMP_MEETINGS 0x3cu
#define COMP_CLUBS 0x3eu
#define COMP_YEAR 0x40u
#define STAGE_TYPE 0x43u            /* 1 Cup_Stage, 2 League_Stage */
#define COMP_MATCHES 0xa7u
#define COMP_DATES 0xa9u
#define COMP_TABLE 0xb1u
#define COMP_TEMPLATE 0xbau
#define PLACES 0xbeu                /* 4 bytes: top, play-off, relegation play-off, down */
#define RULE_FLAGS 0xd9u
#define POOL 0xeeu
#define ROW_SIZE 0x3bu
#define ROW_STATUS 0x37u
#define ROW_PLACE 0x39u
#define STATUS_UP 0
#define STATUS_DOWN 3
#define STATUS_CHAMPION 5
#define DATE_SIZE 0x41u

#define CLUBS 0xae23b4u
#define CLUB_COUNT 0xae235cu
#define NATION_COUNT 0xae2350u
#define CLUB_SIZE 0x245u
#define CLUB_NATION 0x53u
#define CLUB_DIVISION 0x57u
#define CLUB_STATE_RECORD 0x60u
#define CLUB_STADIUM 0x69u
#define CLUB_REPUTATION 0x80u
#define CLUB_MANAGER 0xcfu
#define STADIUM_CITY 0x38u
#define COMP_OBJECTS 0xadadfcu
#define KEY_A 0x9cf9ecu
#define KEY_B 0x9cf9e0u
#define KEY_C 0x9cf9acu
#define KEY_BRAZIL 0x9cf260u        /* compared with the nation's id (0x42b5ec..0x42b5f4) */
#define GAME_DATE 0x00ae2c90u

#define F_ADD_ROW 0x00687430u       /* thiscall (row, club, 0, 0) */
#define F_NEW 0x00944cf1u
#define F_LEAGUE_STAGE 0x0068b100u
#define F_SORT_TABLE 0x006827d0u
#define F_PROMOTE 0x00689c80u       /* thiscall (upper, lower, expire, pairs, up, down) */
#define F_SET_POSITION 0x004a2540u  /* Comp_Stats, thiscall (club, position) */
#define F_FIND_ENTRY 0x004a4850u    /* Comp_Stats, thiscall (club) */
#define F_CAN_MANAGE 0x00544820u    /* cdecl (club) */
#define F_IS_HUMAN 0x00600a50u      /* cdecl (club, 1, 1, 0, 0) */
#define F_REMOVE_MANAGER 0x0069b790u    /* thiscall (club, 1, 7, 0) on [0xb67a44] */
#define F_ADD_VACANCY 0x0069ba50u   /* thiscall (club, 0) on [0xb67a44] */
#define MANAGERS 0xb67a44u
#define F_RELEGATION 0x004cd030u    /* thiscall (club, record) on [0xae1050] */
#define CONTRACTS 0xae1050u
#define F_CHAMPIONS_RECORD 0x00868c50u
#define F_PROMOTION_RECORD 0x00869480u
#define STAFF_RECORDS 0x00dd7f00u
#define F_LEAGUE_HONOURS 0x00684640u
#define F_FATE_TEXT 0x0048c6d0u     /* Comp::build_fate_news_text, the same arguments */

#define MAX_CLUBS 128
#define SPARE_DAYS 5
#define TIE_DAYS 8                  /* the advance, the draw on day 1, the legs on days 3 and 7 */
#define LEG_DAYS 4
#define NAME_GROUP 0x7e00           /* the ids of the group names of 16 and 28 groups */
#define NAME_GROUP_A 0x41f          /* "Group A" to "Group H" (create_schedule 0x42d661) */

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

static const char *name_of(uint32_t club) { return readable(club) ? season_english_field(club, 4) : "?"; }
static uint32_t stage_at(uint32_t self, int i) { return season_po_stage_at(self, i); }
static int stage_now(uint32_t self) { return (int32_t)rd32(g_mem, self + COMP_STAGE_NOW); }
static int clubs_of(uint32_t league) { return (int16_t)rd16(g_mem, league + COMP_CLUBS); }

static uint32_t object_of(uint32_t key)
{
    uint32_t table = rd32(g_mem, COMP_OBJECTS);
    int32_t id = (int32_t)rd32(g_mem, key);
    uint32_t o = readable(table) && id >= 0 ? rd32(g_mem, table + 4u * (uint32_t)id) : 0;
    return readable(o) ? o : 0;
}

/* ---- The form ---- */

/* The form of the row that the object plays, with no look at what it has built. */
static const BraThirdForm *row_form(uint32_t self)
{
    if (!season_sizes_on() || !readable(self)) return NULL;
    int s = season_sizes_row_season(self, FILE_C);
    return s < 0 ? NULL : season_bra_third_form(s);
}

/* Fewer clubs than the form can hold (a database with few Brazilian clubs): one table, the first go up. */
static const BraThirdForm PLAIN = {0, 0, 1, 1, 0, {0, 0}, 0, {{0}}};

static int division_clubs(uint32_t rec, uint32_t *out, int max)
{
    uint32_t table = rd32(g_mem, CLUBS);
    int count = (int)rd32(g_mem, CLUB_COUNT) - 2 * (int)rd32(g_mem, NATION_COUNT), n = 0;
    for (int i = 0; readable(table) && i < count && n < max; i++) {
        uint32_t c = table + (uint32_t)i * CLUB_SIZE;
        if (rd32(g_mem, c + CLUB_DIVISION) == rec) out[n++] = c;
    }
    return n;
}

/* The form that n clubs play. */
static const BraThirdForm *form_for(const BraThirdForm *f, int season, int n)
{
    int size[BRA_THIRD_GROUPS_MAX];
    if (!f) return NULL;
    if (f->groups == 1) return n >= f->through ? f : &PLAIN;
    return season_bra_third_sizes(f, season, n, size) ? f : &PLAIN;
}

/* 1 for the class's form of a season made by an older build (11 stages from the constructor 0x42d330, a table of 7). */
static int class_built(uint32_t self)
{
    return clubs_of(self) == 7 && (int32_t)rd32(g_mem, self + COMP_STAGE_COUNT) == 11;
}

/* The form of a season that is made here, or NULL. */
static const BraThirdForm *form_of(uint32_t self)
{
    const BraThirdForm *f = row_form(self);
    if (!f || class_built(self) || !readable(rd32(g_mem, self + COMP_TABLE))) return NULL;
    /* The plain table: no stage, and a table that is no group of the form. */
    if (f->groups > 1 && stage_now(self) < 0) return &PLAIN;
    if (f->groups == 1 && clubs_of(self) < f->through) return &PLAIN;
    return f;
}

static int own_stage(const BraThirdForm *f, int i) { return i < f->groups - 1; }

/* The last stage slot of phase p (0: the first phase). */
static int last_slot(const BraThirdForm *f, int p)
{
    int last = f->groups - 2;
    for (int i = 0; i < p; i++) last += f->phase[i].kind == BRA_PH_TIES ? 1 : f->phase[i].count;
    return last;
}

static int phase_count(const BraThirdForm *f)
{
    int n = 0;
    while (n < BRA_THIRD_PHASES && f->phase[n].kind) n++;
    return n;
}

/* The group k (0 on) of the first phase. */
static uint32_t group_at(uint32_t self, int k) { return k ? stage_at(self, k - 1) : self; }

/* The group g of phase p (p 0: the first phase; else a phase of groups). */
static uint32_t phase_group(uint32_t self, const BraThirdForm *f, int p, int g)
{
    return p ? stage_at(self, last_slot(f, p - 1) + 1 + g) : group_at(self, g);
}

static int phase_groups(const BraThirdForm *f, int p) { return p ? f->phase[p - 1].count : f->groups; }

/* ---- The clubs of a new season ---- */

/* The regions of Brazil from the north to the south, for the regional groups of real life. */
static int state_rank(const char *code)
{
    static const char *const order[] = {"AC", "RO", "RR", "AM", "AP", "PA", "TO", "MA", "PI", "CE", "RN", "PB", "PE", "AL",
                                        "SE", "BA", "DF", "GO", "MT", "MS", "ES", "MG", "RJ", "SP", "PR", "SC", "RS"};
    for (int i = 0; i < (int)(sizeof order / sizeof order[0]); i++)
        if (!strcmp(order[i], code)) return i;
    return 16;                          /* no known state: the middle */
}

static int club_rank(uint32_t club)
{
    char name[64], city[64] = "", code[3];
    uint32_t stadium = rd32(g_mem, club + CLUB_STADIUM);
    snprintf(name, sizeof name, "%.51s", season_english_field(club, 4));
    if (readable(stadium) && readable(rd32(g_mem, stadium + STADIUM_CITY)))
        snprintf(city, sizeof city, "%.51s", season_english_field(rd32(g_mem, stadium + STADIUM_CITY), 4));
    return season_bra_state_from(name, city, code) ? state_rank(code) : 16;
}

static void sort_by_region(uint32_t *c, int n)
{
    int rank[MAX_CLUBS];
    for (int i = 0; i < n; i++) {
        uint32_t club = c[i];
        int r = club_rank(club), j = i;
        for (; j > 0 && rank[j - 1] > r; j--) c[j] = c[j - 1], rank[j] = rank[j - 1];
        c[j] = club;
        rank[j] = r;
    }
}

/* The rules report (season_report.c): the clubs of the first phase of a season made here, or -1. The own table is only
 * the first group (+0x3e), so a 2002 start showed 4 clubs for a Série C of 61. BraNatThird's vtable 0x967f00 is set by
 * its constructor 0x42d2c0 at 0x42d307. */
int season_bra_third_report_clubs(uint32_t obj)
{
    if (!readable(obj) || rd32(g_mem, obj) != 0x00967f00u) return -1;
    const BraThirdForm *f = form_of(obj);
    if (!f || f == &PLAIN || f->groups <= 1) return -1;
    int n = 0;
    for (int k = 0; k < f->groups; k++) {
        uint32_t g = group_at(obj, k);
        if (!readable(g)) return -1;
        n += clubs_of(g);
    }
    return n;
}

int season_bra_third_clubs(int season)
{
    if (!season_sizes_on()) return -1;
    const SeasonRule *r = season_league_edition_row(FILE_C, season);
    return r && r->clubs >= 16 && r->clubs <= MAX_CLUBS ? r->clubs : -1;
}

static int rounds_of(int n, int meetings) { return meetings * (n + (n & 1) - 1); }

/* The rounds of the later phases, for the dates that the first phase leaves free. */
static int later_dates(const BraThirdForm *f)
{
    int d = 0;
    for (int p = 0; p < phase_count(f); p++)
        d += f->phase[p].kind == BRA_PH_TIES ? 2 : rounds_of(f->phase[p].size, 2);
    return d;
}

/* ---- set_up_rules, create_table, the groups ---- */

void o_0042de50(void);
RT_WRAP(0042de50, bra_third_rules)
{
    uint32_t self = cpu.ecx;
    o_0042de50();
    if (rt_unwinding) return;
    const BraThirdForm *row = row_form(self);
    uint32_t c[MAX_CLUBS], rec = rd32(g_mem, self + COMP_RECORD);
    int season = row ? season_sizes_row_season(self, FILE_C) : 0, size[BRA_THIRD_GROUPS_MAX];
    int n = row && readable(rec) && stage_now(self) < 0 ? division_clubs(rec, c, MAX_CLUBS) : 0;
    if (n < 2) {
        if (row && stage_now(self) < 0 && season_bra_room(self, 11)) wr32(g_mem, self + COMP_STAGE_COUNT, 11);
        return;
    }
    const BraThirdForm *f = form_for(row, season, n);
    size[0] = n;
    if (f->groups > 1) season_bra_third_sizes(f, season, n, size);
    int rounds = rounds_of(size[0], f->meetings), most = rounds;
    for (int k = 1; k < f->groups; k++)
        if (rounds_of(size[k], f->meetings) > most) most = rounds_of(size[k], f->meetings);
    /* The class's 14 dates from August to early October, and the rest of the season to December: 12 more dates for the
     * later phases (Sundays and Wednesdays). More rounds take the earlier weeks (season_sizes_bra_earlier). */
    int extra = later_dates(f) - 12, total = most + (extra > 0 ? extra : 0);
    uint32_t old = rd32(g_mem, self + COMP_TEMPLATE), tmpl = 0;
    int have = (int16_t)rd16(g_mem, self + COMP_DATES);
    if (total <= have && readable(old)) {
        tmpl = season_sizes_game_malloc((uint32_t)most * DATE_SIZE);
        if (tmpl) memcpy(g_mem + tmpl, g_mem + old, (size_t)most * DATE_SIZE);
    } else {
        tmpl = season_sizes_build_template(self, FILE_C, old, have, total, SEASON_TEMPLATE_SHUFFLED);
    }
    if (rt_unwinding) return;
    int32_t stages = last_slot(f, phase_count(f)) + 2;
    if (!tmpl || !season_bra_room(self, stages)) {
        if (!rt_unwinding)
            fprintf(stderr, "recomp: serie c %d: no dates or no memory for %d rounds, the class's form stays\n",
                    (int16_t)rd16(g_mem, self + COMP_YEAR), total);
        if (!rt_unwinding && season_bra_room(self, 11)) wr32(g_mem, self + COMP_STAGE_COUNT, 11);
        return;
    }
    uint32_t keep = cpu.eax;
    season_sizes_game_free(old);
    if (rt_unwinding) return;
    cpu.eax = keep;
    wr32(g_mem, self + COMP_TEMPLATE, tmpl);
    wr16(g_mem, self + COMP_DATES, (uint16_t)rounds);       /* the own table's; the block holds those of every group */
    wr16(g_mem, self + COMP_MEETINGS, (uint16_t)f->meetings);
    wr16(g_mem, self + COMP_MATCHES, 0xffffu);
    wr16(g_mem, self + COMP_NAME_ID, (uint16_t)(f->groups == 1 ? 0 : f->groups > 8 ? NAME_GROUP : NAME_GROUP_A));
    g_mem[self + PLACES] = (uint8_t)f->through;
    g_mem[self + PLACES + 1] = g_mem[self + PLACES + 2] = 0;
    g_mem[self + PLACES + 3] = (uint8_t)f->down[0];
    wr32(g_mem, self + COMP_STAGE_COUNT, (uint32_t)(f->groups - 2 + 2));
    char text[128];
    season_bra_third_text(f, text, sizeof text);
    season_shape_form(self, season, f == &PLAIN ? "plain" : text);
    fprintf(stderr, "recomp: serie c %d: %d clubs, form %s\n", (int16_t)rd16(g_mem, self + COMP_YEAR), n,
            f == &PLAIN ? "plain (too few clubs for the real form)" : text);
}

/* The form that set_up_rules has chosen, while the table is not made: the count of groups is in +0x2c. */
static const BraThirdForm *new_form(uint32_t self, int *season)
{
    const BraThirdForm *f = row_form(self);
    if (!f || (int32_t)rd32(g_mem, self + COMP_STAGE_COUNT) == 11) return NULL;      /* set_up_rules left the class's */
    *season = season_sizes_row_season(self, FILE_C);
    if (f->groups == 1) {
        uint32_t c[MAX_CLUBS];
        return form_for(f, *season, division_clubs(rd32(g_mem, self + COMP_RECORD), c, MAX_CLUBS));
    }
    return (int32_t)rd32(g_mem, self + COMP_STAGE_COUNT) == f->groups ? f : &PLAIN;
}

void o_0042dc90(void);
RT_WRAP(0042dc90, bra_third_table)
{
    uint32_t self = cpu.ecx, c[MAX_CLUBS];
    int season, size[BRA_THIRD_GROUPS_MAX];
    const BraThirdForm *f = new_form(self, &season);
    int n = f ? division_clubs(rd32(g_mem, self + COMP_RECORD), c, MAX_CLUBS) : 0;
    if (n < 2) {
        o_0042dc90();
        return;
    }
    size[0] = n;
    if (f->groups > 1 && !season_bra_third_sizes(f, season, n, size)) {
        rt_ret_stdcall(0, 0);           /* the count of set_up_rules changed: the class's own assert follows */
        return;
    }
    sort_by_region(c, n);
    uint32_t old = rd32(g_mem, self + POOL);
    if (readable(old)) season_sizes_game_free(old);
    uint32_t pool = rt_unwinding ? 0 : season_sizes_game_malloc(4u * (uint32_t)n);
    uint32_t table = pool ? season_sizes_game_malloc((uint32_t)size[0] * ROW_SIZE) : 0;
    if (rt_unwinding) return;
    wr32(g_mem, self + POOL, pool);
    if (!table) {
        rt_ret_stdcall(0, 0);
        return;
    }
    for (int i = 0; i < n; i++) wr32(g_mem, pool + 4u * (uint32_t)i, c[i]);
    wr16(g_mem, self + COMP_CLUBS, (uint16_t)size[0]);
    wr32(g_mem, self + COMP_TABLE, table);
    for (int i = 0; i < size[0]; i++) {
        uint32_t a[4] = {(uint32_t)i, c[i], 0, 0};
        call_this(F_ADD_ROW, self, 4, a);
        if (rt_unwinding) return;
    }
    rt_ret_stdcall(1, 0);
}

/* The groups after the own table: League_Stages 0 to groups - 2 (the arguments of 0x42ef84..0x42efe3). */
static void build_groups(uint32_t self, const BraThirdForm *f, int season)
{
    int size[BRA_THIRD_GROUPS_MAX], n = 0, at;
    uint32_t pool = rd32(g_mem, self + POOL), tmpl = rd32(g_mem, self + COMP_TEMPLATE), c[MAX_CLUBS];
    n = division_clubs(rd32(g_mem, self + COMP_RECORD), c, MAX_CLUBS);
    if (f->groups < 2 || !readable(pool) || !readable(tmpl) || !season_bra_third_sizes(f, season, n, size)) return;
    at = size[0];
    for (int k = 1; k < f->groups; k++) {
        uint32_t list = season_sizes_game_malloc(4u * (uint32_t)size[k]);
        uint32_t places = list ? season_sizes_game_malloc(4) : 0, sz[1] = {0xee};
        uint32_t stage = places ? call_cdecl(F_NEW, 1, sz) : 0;
        if (rt_unwinding) return;
        if (readable(stage)) {
            for (int i = 0; i < size[k]; i++) wr32(g_mem, list + 4u * (uint32_t)i, rd32(g_mem, pool + 4u * (uint32_t)(at + i)));
            g_mem[places] = (uint8_t)f->through;
            g_mem[places + 1] = g_mem[places + 2] = 0;
            g_mem[places + 3] = (uint8_t)f->down[1];
            uint32_t a[22] = {self, (uint32_t)size[k], list, (uint32_t)f->meetings, rd32(g_mem, self + COMP_RECORD), tmpl,
                              (uint32_t)rounds_of(size[k], f->meetings), g_mem[self + 0xc2u], g_mem[self + 0xc3u],
                              g_mem[self + 0xc4u], self + 0xc5u, places, (uint32_t)rd16(g_mem, self + COMP_YEAR),
                              (uint32_t)(k - 1), (uint32_t)((f->groups > 8 ? NAME_GROUP : NAME_GROUP_A) + k),
                              g_mem[self + 0x51u], 1, 0, rd16(g_mem, self + RULE_FLAGS), 0xffffffffu, 0, 2};
            stage = call_this(F_LEAGUE_STAGE, stage, 22, a);
        }
        season_sizes_game_free(list);
        season_sizes_game_free(places);
        if (rt_unwinding) return;
        if (!readable(stage)) {
            fprintf(stderr, "recomp: serie c: group %d was not made\n", k + 1);
            return;
        }
        uint32_t z[1] = {0};
        call_this(F_SORT_TABLE, stage, 1, z);
        if (rt_unwinding) return;
        wr32(g_mem, rd32(g_mem, self + COMP_STAGES) + 4u * (uint32_t)(k - 1), stage);
        wr32(g_mem, self + COMP_STAGE_NOW, (uint32_t)(k - 1));
        at += size[k];
    }
}

void o_0042ee80(void);
RT_WRAP(0042ee80, bra_third_group)
{
    uint32_t self = cpu.ecx;
    int g = (int8_t)(rt_arg(0) & 0xff), season = 0;
    const BraThirdForm *f = class_built(self) ? NULL : row_form(self);
    if (!f) {
        o_0042ee80();
        return;
    }
    if (g == 0) {
        f = new_form(self, &season);
        if (f) build_groups(self, f, season);
        if (rt_unwinding) return;
    }
    rt_ret_stdcall(0, 1);
}

static void swap_up(uint32_t *c, int n, int (*before)(uint32_t, uint32_t))
{
    for (int i = 1; i < n; i++)
        for (int j = i; j > 0 && before(c[j], c[j - 1]); j--) {
            uint32_t x = c[j];
            c[j] = c[j - 1];
            c[j - 1] = x;
        }
}

static int better_rep(uint32_t a, uint32_t b)
{
    int ra = (int16_t)rd16(g_mem, a + CLUB_REPUTATION), rb = (int16_t)rd16(g_mem, b + CLUB_REPUTATION);
    return ra != rb ? ra > rb : a < b;
}

/* The predicted positions: the clubs by reputation (the class sorts its pool of 56 and shares the places in bands). */
void o_0042f0a0(void);
RT_WRAP(0042f0a0, bra_third_predicted)
{
    uint32_t self = cpu.ecx, pool = rd32(g_mem, self + POOL), stats = rd32(g_mem, self + COMP_STATS), c[MAX_CLUBS];
    if (!row_form(self) || class_built(self) || !readable(pool) || !readable(stats)) {
        o_0042f0a0();
        return;
    }
    int n = division_clubs(rd32(g_mem, self + COMP_RECORD), c, MAX_CLUBS);
    swap_up(c, n, better_rep);
    for (int i = 0; i < n; i++) {
        uint32_t a[2] = {c[i], (uint32_t)(i + 1)};
        call_this(F_SET_POSITION, stats, 2, a);
        if (rt_unwinding) return;
    }
    rt_ret_stdcall(0, 0);
}

/* ---- The results ---- */

/* The points of a club in the season: its tables, and its ties from the last results of the competition statistics
 * (Comp_Stats entry +0xf: the last five home matches, +0x14 away, newest first; 3 a win, 2 and 1 a draw, -3 a defeat:
 * 0x7e56d0). Every tie is one match at home and one away. */
static int campaign(uint32_t self, uint32_t club)
{
    int points = season_po_points(self, club), ties = 0;
    for (int i = 0; i <= stage_now(self); i++) {
        uint32_t s = stage_at(self, i);
        if (!s) continue;
        if (g_mem[s + STAGE_TYPE] != 1) {
            points += season_po_points(s, club);
            continue;
        }
        uint32_t e = rd32(g_mem, s + 0xa7u);
        for (int k = 0; readable(e) && k < clubs_of(s) && k < BRA_TIE_CLUBS_MAX; k++)
            if (rd32(g_mem, e + 6u * (uint32_t)k) == club) {
                ties++;
                break;
            }
    }
    uint32_t a[1] = {club}, stats = rd32(g_mem, self + COMP_STATS);
    uint32_t entry = ties && readable(stats) ? call_this(F_FIND_ENTRY, stats, 1, a) : 0;
    if (rt_unwinding || !readable(entry)) return points;
    for (int k = 0; k < ties && k < 5; k++)
        for (int side = 0; side < 2; side++) {
            int v = (int8_t)g_mem[entry + (side ? 0x14u : 0xfu) + (uint32_t)k];
            points += v == 3 ? 3 : v == 1 || v == 2 ? 1 : 0;
        }
    return points;
}

/* The place of a club in its first-phase group (0 first), or 99. */
static int group_place(uint32_t self, const BraThirdForm *f, uint32_t club)
{
    for (int g = 0; g < f->groups; g++) {
        uint32_t s = group_at(self, g), c[MAX_CLUBS];
        if (!s || season_po_row_of(s, club) < 0) continue;
        int n = season_po_order(s, c, MAX_CLUBS);
        if (rt_unwinding) return 99;
        for (int i = 0; i < n; i++)
            if (c[i] == club) return i;
    }
    return 99;
}

/* 1 when a had the better campaign. */
static int better(uint32_t self, const BraThirdForm *f, uint32_t a, uint32_t b)
{
    int pa = campaign(self, a), pb = rt_unwinding ? 0 : campaign(self, b);
    if (rt_unwinding || pa != pb) return pa > pb;
    int ga = group_place(self, f, a), gb = group_place(self, f, b);
    return ga != gb ? ga < gb : better_rep(a, b);
}

/* The clubs of the places of the groups of phase p (group * 8 + place - 1). Returns 1. */
static int places_clubs(uint32_t self, const BraThirdForm *f, int p, const int *place, int n, uint32_t *out)
{
    for (int i = 0; i < n; i++) {
        uint32_t s = phase_group(self, f, p, place[i] / 8), c[MAX_CLUBS];
        int k = s ? season_po_order(s, c, MAX_CLUBS) : 0;
        if (rt_unwinding || place[i] % 8 >= k) return 0;
        out[i] = c[place[i] % 8];
    }
    return 1;
}

static int tie_winners(uint32_t self, const BraThirdForm *f, int p, const uint32_t *pairs, int n, uint32_t *win);

/* The clubs of the ties of phase p (p from 1): the pairs of the bracket, the side of the second leg not set. The lucky
 * loser is the best of the phase before, and is right only while that phase is the last one played. */
static int tie_clubs(uint32_t self, const BraThirdForm *f, int p, uint32_t *out)
{
    const BraThirdPhase *ph = &f->phase[p - 1];
    int n = ph->count * 2;
    if (p == 1 || f->phase[p - 2].kind == BRA_PH_GROUPS) {
        int place[64];
        if (p == 1) return season_bra_third_ties(f, ph, place) == n && places_clubs(self, f, 0, place, n, out);
        for (int i = 0; i < n; i++) place[i] = i * 8;       /* the winners of the two groups */
        return phase_groups(f, p - 1) == n && places_clubs(self, f, p - 1, place, n, out);
    }
    uint32_t pairs[64], win[32];
    int before = f->phase[p - 2].count;
    if (!tie_clubs(self, f, p - 1, pairs) || !tie_winners(self, f, p - 1, pairs, before, win)) return 0;
    for (int i = 0; i < before; i++) out[i] = win[i];
    if (!ph->lucky) return before == n;
    uint32_t best = 0;
    for (int i = 0; i < before; i++) {
        uint32_t lost = pairs[2 * i] == win[i] ? pairs[2 * i + 1] : pairs[2 * i];
        if (!best || better(self, f, lost, best)) best = lost;
        if (rt_unwinding) return 0;
    }
    out[before] = best;
    return before + 1 == n;
}

/* The winners of the ties of phase p in the order of its pairs. */
static int tie_winners(uint32_t self, const BraThirdForm *f, int p, const uint32_t *pairs, int n, uint32_t *win)
{
    uint32_t got[64];
    int k = season_bra_tie_winners(stage_at(self, last_slot(f, p)), got, 64);
    if (k != n) return 0;
    for (int i = 0; i < n; i++) {
        win[i] = 0;
        for (int j = 0; j < k; j++)
            if (got[j] == pairs[2 * i] || got[j] == pairs[2 * i + 1]) win[i] = got[j];
        if (!win[i]) return 0;
    }
    return 1;
}

/* Every club of phase p that plays on (or, after the last phase, the champion first). Returns the count. */
static int phase_winners(uint32_t self, const BraThirdForm *f, int p, uint32_t *out)
{
    const BraThirdPhase *ph = p ? &f->phase[p - 1] : NULL;
    if (ph && ph->kind == BRA_PH_TIES) return season_bra_tie_winners(stage_at(self, last_slot(f, p)), out, 64);
    int n = 0, take = !ph ? f->through : p < phase_count(f) ? (f->phase[p].kind == BRA_PH_TIES ? 1 : 2) : 1;
    for (int g = 0; g < phase_groups(f, p); g++) {
        uint32_t s = phase_group(self, f, p, g), c[MAX_CLUBS];
        int k = s ? season_po_order(s, c, MAX_CLUBS) : 0;
        if (rt_unwinding) return 0;
        for (int i = 0; i < take && i < k; i++) out[n++] = c[i];
    }
    return n;
}

static int set_status(uint32_t self, const BraThirdForm *f, uint32_t club, int status)
{
    for (int g = 0; g < f->groups; g++) {
        uint32_t s = group_at(self, g);
        int at = s ? season_po_row_of(s, club) : -1;
        if (at < 0) continue;
        g_mem[rd32(g_mem, s + COMP_TABLE) + (uint32_t)at * ROW_SIZE + ROW_STATUS] = (uint8_t)status;
        return 1;
    }
    return 0;
}

static int row_status(uint32_t self, const BraThirdForm *f, uint32_t club)
{
    for (int g = 0; g < f->groups; g++) {
        uint32_t s = group_at(self, g);
        int at = s ? season_po_row_of(s, club) : -1;
        if (at >= 0) return g_mem[rd32(g_mem, s + COMP_TABLE) + (uint32_t)at * ROW_SIZE + ROW_STATUS];
    }
    return 0xff;
}

/* A club goes up: status 0 in its first-phase row and the promotion record (0x42eb7a..0x42eb8e). */
static void goes_up(uint32_t self, const BraThirdForm *f, uint32_t club)
{
    if (!readable(club) || !set_status(self, f, club, STATUS_UP)) return;
    uint32_t a[3] = {club, rd32(g_mem, self + COMP_RECORD), 0x32};
    call_this(F_PROMOTION_RECORD, rd32(g_mem, STAFF_RECORDS), 3, a);
    if (!rt_unwinding)
        fprintf(stderr, "recomp: serie c %d: %.40s go up\n", (int16_t)rd16(g_mem, self + COMP_YEAR), name_of(club));
}

/* The champion: the title record (0x42ec2f..0x42ec3e) and status 5 when it goes up too. */
static void champion(uint32_t self, const BraThirdForm *f, uint32_t club)
{
    if (!readable(club)) return;
    uint32_t a[2] = {club, rd32(g_mem, self + COMP_RECORD)};
    call_this(F_CHAMPIONS_RECORD, rd32(g_mem, STAFF_RECORDS), 2, a);
    if (rt_unwinding) return;
    if (row_status(self, f, club) == STATUS_UP) set_status(self, f, club, STATUS_CHAMPION);
    fprintf(stderr, "recomp: serie c %d: champion %.40s\n", (int16_t)rd16(g_mem, self + COMP_YEAR), name_of(club));
}

/* The clubs of the season, the best first: the last phase that a club reached, then its points there (a phase of
 * groups) or in the season. The champion of the last stage is first. */
static int season_order(uint32_t self, const BraThirdForm *f, uint32_t *out)
{
    int n = 0;
    int64_t key[MAX_CLUBS];
    for (int g = 0; g < f->groups; g++) {
        uint32_t s = group_at(self, g), c[MAX_CLUBS];
        int k = s ? season_po_order(s, c, MAX_CLUBS) : 0;
        if (rt_unwinding) return 0;
        for (int i = 0; i < k && n < MAX_CLUBS; i++) {
            int depth = 0, points = season_po_points(s, c[i]), place = i, slot = -1, up = row_status(self, f, c[i]);
            for (int j = f->groups - 1; j <= stage_now(self); j++) {
                uint32_t t = stage_at(self, j);
                int in = t && season_po_row_of(t, c[i]) >= 0;
                if (t && g_mem[t + STAGE_TYPE] == 1) {
                    uint32_t e = rd32(g_mem, t + 0xa7u);
                    in = 0;
                    for (int x = 0; readable(e) && x < clubs_of(t) && x < BRA_TIE_CLUBS_MAX; x++)
                        in |= rd32(g_mem, e + 6u * (uint32_t)x) == c[i];
                }
                if (in) slot = j;
            }
            for (int p = 1; p <= phase_count(f); p++)
                if (slot > last_slot(f, p - 1)) depth = p;
            if (depth && f->phase[depth - 1].kind == BRA_PH_GROUPS) {
                uint32_t o[MAX_CLUBS], t = stage_at(self, slot);
                int m = season_po_order(t, o, MAX_CLUBS);
                for (int x = 0; x < m; x++)
                    if (o[x] == c[i]) place = x;
                points = season_po_points(t, c[i]);
            } else if (depth) {
                points = campaign(self, c[i]);
            }
            if (rt_unwinding) return 0;
            int64_t v = (int64_t)(up == STATUS_CHAMPION) * 100000000 + (int64_t)(up == STATUS_UP) * 50000000 +
                        (int64_t)depth * 1000000 + (int64_t)points * 1000 - place * 10;
            int j = n++;
            for (; j > 0 && key[j - 1] < v; j--) key[j] = key[j - 1], out[j] = out[j - 1];
            key[j] = v;
            out[j] = c[i];
        }
    }
    return n;
}

static int ups_of(const BraThirdForm *f, int season)
{
    int n = 0;
    for (int p = 0; p < phase_count(f); p++) n += f->phase[p].up * f->phase[p].count;
    if (n) return n;
    const SeasonRule *r = season_rules_row_of(FILE_C, season);
    return r && r->up > 0 ? r->up : 2;
}

static void close_season(uint32_t self)
{
    wr32(g_mem, self + COMP_STAGE_COUNT, (uint32_t)(stage_now(self) + 1));
}

/* A phase cannot be played (no time, a club or a stage missing), or the plain table: the order of the season decides. */
static void order_decides(uint32_t self, const BraThirdForm *f, const char *why)
{
    uint32_t c[MAX_CLUBS];
    int season = season_sizes_row_season(self, FILE_C), n = season_order(self, f, c), ups = ups_of(f, season), have = 0;
    if (rt_unwinding) return;
    fprintf(stderr, "recomp: serie c %d: %s; the order of the season decides\n", (int16_t)rd16(g_mem, self + COMP_YEAR),
            why);
    season_shape_form(self, season, "undecided");
    for (int i = 0; i < n; i++) have += row_status(self, f, c[i]) == STATUS_UP;
    for (int i = 0; i < n && have < ups; i++)
        if (row_status(self, f, c[i]) != STATUS_UP) {
            goes_up(self, f, c[i]);
            if (rt_unwinding) return;
            have++;
        }
    if (n) champion(self, f, c[0]);
    if (!rt_unwinding) close_season(self);
}

/* The days that phases p on need. */
static int days_needed(uint32_t self, const BraThirdForm *f, int p)
{
    int d = 0;
    for (; p <= phase_count(f); p++) {
        int g = f->phase[p - 1].kind == BRA_PH_TIES ? TIE_DAYS : season_bra_group_days(self, f->phase[p - 1].size, 2) + 1;
        if (g <= 0) return -1;
        d += g;
    }
    return d + SPARE_DAYS;
}

static void log_stage(uint32_t self, const BraThirdPhase *ph, const uint32_t *c, int n)
{
    fprintf(stderr, "recomp: serie c %d: %s of %d clubs, day %d:", (int16_t)rd16(g_mem, self + COMP_YEAR),
            ph->kind == BRA_PH_TIES ? "ties" : "group", n, (int16_t)rd16(g_mem, GAME_DATE));
    for (int i = 0; i < n; i++)
        fprintf(stderr, "%s %.40s", !i ? "" : ph->kind == BRA_PH_TIES && i % 2 ? " v" : ",", name_of(c[i]));
    fputc('\n', stderr);
}

/* Builds phase p (from 1). */
static void build_phase(uint32_t self, const BraThirdForm *f, int p)
{
    const BraThirdPhase *ph = &f->phase[p - 1];
    int first = last_slot(f, p - 1) + 1, left = season_po_days_to_change(self), need = days_needed(self, f, p);
    uint32_t c[64];
    if (need < 0 || left < need) {
        order_decides(self, f, "no time for the next phase");
        return;
    }
    if (!season_bra_room(self, last_slot(f, p) + 2)) {
        if (!rt_unwinding) order_decides(self, f, "no memory");
        return;
    }
    if (ph->kind == BRA_PH_TIES) {
        int n = ph->count * 2;      /* round ids: second, third, ... round, then the quarter-finals on */
        int ids = n == 8 ? BRA_ROUND_QF : n == 4 ? BRA_ROUND_SF : n == 2 ? BRA_ROUND_FINAL : 10 * (p + 1);
        if (!tie_clubs(self, f, p, c)) {
            if (!rt_unwinding) order_decides(self, f, "a tie has no club");
            return;
        }
        /* The better campaign has the second leg at home. Straight after the groups the pairs hold it already: the
         * better place in the group. */
        for (int i = 0; i < ph->count && p > 1; i++) {
            int swap = better(self, f, c[2 * i], c[2 * i + 1]);
            if (rt_unwinding) return;
            if (swap) {
                uint32_t x = c[2 * i];
                c[2 * i] = c[2 * i + 1];
                c[2 * i + 1] = x;
            }
        }
        if (!season_bra_ties(self, first, c, n, ids, BRA_LEVEL_FLAGS | (f->away ? 1 : 5), 1, 3, LEG_DAYS)) {
            if (!rt_unwinding) order_decides(self, f, "the ties were not made");
            return;
        }
        log_stage(self, ph, c, n);
    } else {
        int place[64], n = 0, before = p - 1;
        if (ph->pair == BRA_PAIR_ALL && before && f->phase[before - 1].kind == BRA_PH_TIES) {
            n = season_bra_tie_winners(stage_at(self, last_slot(f, before)), c, 64);
        } else {
            n = season_bra_third_groups(ph, phase_groups(f, before), place);
            if (n != ph->count * ph->size || !places_clubs(self, f, before, place, n, c)) n = 0;
        }
        if (rt_unwinding) return;
        if (n != ph->count * ph->size) {
            order_decides(self, f, "a group has no club");
            return;
        }
        for (int g = 0; g < ph->count; g++) {
            if (!season_bra_group(self, first + g, c + g * ph->size, ph->size, 2)) {
                if (!rt_unwinding) order_decides(self, f, "a group was not made");
                return;
            }
            log_stage(self, ph, c + g * ph->size, ph->size);
        }
    }
    wr32(g_mem, self + COMP_STAGE_COUNT, (uint32_t)(stage_now(self) + 2));
}

/* The phase that has ended: its promotions, then the next phase or the champion. */
static void advance(uint32_t self, const BraThirdForm *f)
{
    int p = 0, count = phase_count(f);
    while (p < count && last_slot(f, p) < stage_now(self)) p++;
    if (f == &PLAIN) {
        order_decides(self, f, "one table");
        return;
    }
    if (p && f->phase[p - 1].up) {
        const BraThirdPhase *ph = &f->phase[p - 1];
        uint32_t c[64];
        if (ph->kind == BRA_PH_TIES) {
            int n = season_bra_tie_winners(stage_at(self, last_slot(f, p)), c, 64);
            for (int i = 0; i < n && !rt_unwinding; i++) goes_up(self, f, c[i]);
        } else {
            for (int g = 0; g < ph->count && !rt_unwinding; g++) {
                int n = season_po_order(phase_group(self, f, p, g), c, 64);
                for (int i = 0; i < ph->up && i < n && !rt_unwinding; i++) goes_up(self, f, c[i]);
            }
        }
        if (rt_unwinding) return;
    }
    if (p < count) {
        build_phase(self, f, p + 1);
        return;
    }
    uint32_t c[64];
    int n = phase_winners(self, f, p, c);
    if (rt_unwinding) return;
    if (n < 1) {
        order_decides(self, f, "the last phase has no winner");
        return;
    }
    champion(self, f, c[0]);
    if (!rt_unwinding) close_season(self);
}

void o_0042e380(void);
RT_WRAP(0042e380, bra_third_advance)
{
    const BraThirdForm *f = form_of(cpu.ecx);
    if (!f) {
        o_0042e380();
        return;
    }
    advance(cpu.ecx, f);
    if (!rt_unwinding) rt_ret_stdcall(0, 0);
}

/* The result handler (thiscall: club, code, stage, 3 more; ret 0x18) and the news (club index, code, stage, 7 more; ret
 * 0x28): a first-phase group as the class's own groups (stage under 7, 0x42eb08 and 0x42ec75), the later phases nothing
 * (the advance settles them). */
void o_0042eb00(void);
RT_WRAP(0042eb00, bra_third_result)
{
    const BraThirdForm *f = form_of(cpu.ecx);
    int stage = (int8_t)(rt_arg(2) & 0xff);
    if (f && stage >= 0 && !own_stage(f, stage)) {
        rt_ret_stdcall(0xffffffffu, 6);     /* no news item, as the class's own code for a result it drops (0x42ec4a) */
        return;
    }
    if (f && stage >= 0) wr32(g_mem, cpu.esp + 4 + 4 * 2, 0);
    o_0042eb00();
}

void o_0042ec60(void);
RT_WRAP(0042ec60, bra_third_news)
{
    const BraThirdForm *f = form_of(cpu.ecx);
    int stage = (int8_t)(rt_arg(2) & 0xff);
    if (f && stage >= 0 && !own_stage(f, stage)) {
        rt_jump(F_FATE_TEXT);               /* the base text, as the class (0x42ed6d) */
        return;
    }
    if (f && stage >= 0) wr32(g_mem, cpu.esp + 4 + 4 * 2, 0);
    o_0042ec60();
}

/* The progress codes (club, stage, 3 codes; ret 0x14) to the bytes +0x73, +0x74 and +0x75 of the club's statistics entry
 * (the argument order of 0x42e1a0..0x42e1aa): the place p of one of k groups is place k (p - 1) + 1, as the class's table
 * 0x42e2f8 (8 groups: 1, 9, 17); ties of n clubs give n / 4 + 1 to a winner and n / 2 + 1 to a loser (0x42e1fd, 16: 5
 * and 9). */
void o_0042e100(void);
RT_WRAP(0042e100, bra_third_progress)
{
    uint32_t self = cpu.ecx;
    const BraThirdForm *f = form_of(self);
    if (!f) {
        o_0042e100();
        return;
    }
    uint32_t a[1] = {rt_arg(0)}, stats = rd32(g_mem, self + COMP_STATS);
    int stage = (int8_t)(rt_arg(1) & 0xff), v[3] = {(int)(rt_arg(2) & 0xff), (int)(rt_arg(3) & 0xff),
                                                    (int)(rt_arg(4) & 0xff)};
    uint32_t entry = readable(stats) ? call_this(F_FIND_ENTRY, stats, 1, a) : 0;
    if (rt_unwinding) return;
    uint32_t s = stage >= 0 ? stage_at(self, stage) : self;
    if (readable(entry) && s) {
        int k = f->groups, ties = 0;
        if (stage >= 0 && !own_stage(f, stage)) {
            ties = g_mem[s + STAGE_TYPE] == 1 ? clubs_of(s) : 0;
            for (int p = 1; p <= phase_count(f); p++)
                if (stage > last_slot(f, p - 1)) k = phase_groups(f, p);
        }
        for (int i = 0; i < 3; i++) {
            int x = ties ? (v[i] == 1 ? (ties >= 4 ? ties / 4 + 1 : 1) : ties / 2 + 1) : v[i] > 0 && v[i] < 40
                         ? k * (v[i] - 1) + 1 : v[i];
            g_mem[entry + 0x73u + (uint32_t)i] = (uint8_t)(x > 254 ? 254 : x);
        }
    }
    rt_ret_stdcall(0, 5);
}

/* The honours: the last stage in place of stage 10. Other classes use 0x5e93e0 too and keep it. */
void o_005e93e0(void);
RT_WRAP(005e93e0, bra_third_honours)
{
    uint32_t self = cpu.ecx;
    const char *file = readable(self) ? season_change_file(self) : NULL;
    const BraThirdForm *f = file && !strcmp(file, FILE_C) ? form_of(self) : NULL;
    if (!f) {
        season_cup_engine_gre_honours(o_005e93e0);      /* 0.7.4 slice 23: the Greek Cup of an engine season, else the original */
        return;
    }
    int now = stage_now(self);
    uint32_t last = now > f->groups - 2 ? stage_at(self, now) : 0;
    if (last && g_mem[last + STAGE_TYPE] == 1) {
        cpu.ecx = last;
        rt_jump(rd32(g_mem, rd32(g_mem, last) + 0x30));
        return;
    }
    /* A final group: record_season_honours reads rows 0 and 1 of the table +0xb1 (0x68465b..0x68465d). */
    uint32_t c[MAX_CLUBS], rows[128], from = last ? last : self;
    int n = season_po_order(from, c, MAX_CLUBS);
    if (rt_unwinding) return;
    uint32_t table = rd32(g_mem, self + COMP_TABLE);
    uint16_t count = rd16(g_mem, self + COMP_CLUBS);
    wr32(g_mem, self + COMP_TABLE, rd32(g_mem, from + COMP_TABLE));
    wr16(g_mem, self + COMP_CLUBS, rd16(g_mem, from + COMP_CLUBS));
    int saved = n >= 2 ? season_po_rows_swap(self, c[0], c[1], rows, 128) : 0;
    if (rt_unwinding) return;
    call_this(F_LEAGUE_HONOURS, self, 0, NULL);
    if (rt_unwinding) return;
    if (saved) season_po_rows_restore(self, rows, saved);
    wr32(g_mem, self + COMP_TABLE, table);
    wr16(g_mem, self + COMP_CLUBS, count);
    rt_ret_stdcall(0, 0);
}

/* ---- The season change ---- */

static void record_positions(uint32_t league)
{
    if (readable(league)) call_this(rd32(g_mem, rd32(g_mem, league) + 0xa4u), league, 0, NULL);
}

static void promote(uint32_t self, uint32_t upper, uint32_t lower)
{
    uint32_t a[6] = {upper, lower, 1, 1, 0xffffffffu, 0xffffffffu};     /* as 0x42afa3..0x42afbb */
    call_this(F_PROMOTE, self, 6, a);
}

void o_0042ae90(void);
RT_WRAP(0042ae90, bra_chain)
{
    uint32_t self = cpu.ecx, b = object_of(KEY_B), third = object_of(KEY_C), c[MAX_CLUBS];
    const BraThirdForm *f = third ? form_of(third) : NULL;
    if (!f || !b) {
        o_0042ae90();
        return;
    }
    record_positions(object_of(KEY_A));
    if (!rt_unwinding) record_positions(b);
    for (int g = 0; g < f->groups && !rt_unwinding; g++) record_positions(group_at(third, g));
    if (!rt_unwinding) promote(self, object_of(KEY_A), b);
    int n = rt_unwinding ? 0 : season_order(third, f, c);
    uint32_t merged = n ? season_sizes_game_malloc((uint32_t)n * ROW_SIZE) : 0;
    if (rt_unwinding) return;
    if (merged) {
        for (int i = 0; i < n; i++) {
            uint32_t row = merged + (uint32_t)i * ROW_SIZE;
            for (int g = 0; g < f->groups; g++) {
                uint32_t s = group_at(third, g);
                int at = s ? season_po_row_of(s, c[i]) : -1;
                if (at >= 0) memcpy(g_mem + row, g_mem + rd32(g_mem, s + COMP_TABLE) + (uint32_t)at * ROW_SIZE, ROW_SIZE);
            }
            g_mem[row + ROW_PLACE] = (uint8_t)(i + 1);
            int st = g_mem[row + ROW_STATUS];
            if (st != STATUS_UP && st != STATUS_CHAMPION && st != STATUS_DOWN) g_mem[row + ROW_STATUS] = 0xff;
        }
        uint32_t table = rd32(g_mem, third + COMP_TABLE);
        uint16_t count = rd16(g_mem, third + COMP_CLUBS);
        wr32(g_mem, third + COMP_TABLE, merged);
        wr16(g_mem, third + COMP_CLUBS, (uint16_t)n);
        promote(self, b, third);
        if (rt_unwinding) return;
        wr32(g_mem, third + COMP_TABLE, table);
        wr16(g_mem, third + COMP_CLUBS, count);
        season_sizes_game_free(merged);
        if (rt_unwinding) return;
    }
    rt_ret_stdcall(0, 1);
}

/* A club leaves the division for no division, as 0x42b6c2..0x42b72b. */
static void leaves(uint32_t third, uint32_t club, const char *why)
{
    uint32_t rec = rd32(g_mem, third + COMP_RECORD), a1[1] = {club}, a5[5] = {club, 1, 1, 0, 0};
    wr32(g_mem, club + CLUB_DIVISION, 0);
    season_sizes_step_bar(club);        /* the size step of this season change does not take it back */
    uint32_t can = call_cdecl(F_CAN_MANAGE, 1, a1);
    if (rt_unwinding) return;
    if (!(can & 0xff)) {
        uint32_t human = call_cdecl(F_IS_HUMAN, 5, a5);
        if (rt_unwinding) return;
        if (human) {
            uint32_t a[4] = {club, 1, 7, 0};
            call_this(F_REMOVE_MANAGER, rd32(g_mem, MANAGERS), 4, a);
            if (rt_unwinding) return;
        }
    }
    uint32_t a[2] = {club, rec};
    call_this(F_RELEGATION, rd32(g_mem, CONTRACTS), 2, a);
    if (!rt_unwinding)
        fprintf(stderr, "recomp: serie c: %.40s leave to no division, %s\n", name_of(club), why);
}

/* Brings the division to want clubs. order: the last season, the best first (norder 0: by reputation); gone: the clubs
 * that went down now. */
static void to_count(uint32_t third, int want, const uint32_t *order, int norder, const uint32_t *gone, int ngone)
{
    uint32_t rec = rd32(g_mem, third + COMP_RECORD), c[MAX_CLUBS];
    int have = division_clubs(rec, c, MAX_CLUBS);
    if (want < 2) return;
    for (int i = norder - 1; i >= 0 && have > want; i--) {
        if (rd32(g_mem, order[i] + CLUB_DIVISION) != rec || season_sizes_is_human(order[i])) continue;
        leaves(third, order[i], "the division takes fewer clubs");
        if (rt_unwinding) return;
        have--;
    }
    swap_up(c, have < MAX_CLUBS && !norder ? have : 0, better_rep);
    for (int i = have - 1; i >= 0 && have > want && !norder; i--) {
        if (season_sizes_is_human(c[i])) continue;
        leaves(third, c[i], "the division takes fewer clubs");
        if (rt_unwinding) return;
        have--;
    }
    uint32_t table = rd32(g_mem, CLUBS);
    int count = (int)rd32(g_mem, CLUB_COUNT) - 2 * (int)rd32(g_mem, NATION_COUNT);
    while (have < want) {
        uint32_t best = 0;
        for (int i = 0; readable(table) && i < count; i++) {
            uint32_t k = table + (uint32_t)i * CLUB_SIZE, nation = rd32(g_mem, k + CLUB_NATION);
            if (!readable(nation) || rd32(g_mem, nation) != rd32(g_mem, KEY_BRAZIL) || rd32(g_mem, k + CLUB_DIVISION) ||
                season_clubs_reserve_name(season_english_field(k, 4)) || (best && !better_rep(k, best)))
                continue;
            int out = 0;
            for (int g = 0; g < ngone; g++) out |= gone[g] == k;
            for (int g = 0; g < norder && !out; g++) out |= order[g] == k;
            if (!out) best = k;
        }
        if (!best) break;
        wr32(g_mem, best + CLUB_DIVISION, rec);
        if (rd32(g_mem, best + CLUB_STATE_RECORD) && !rd32(g_mem, best + CLUB_MANAGER)) {    /* 0x42b663..0x42b67a */
            uint32_t a[2] = {best, 0};
            call_this(F_ADD_VACANCY, rd32(g_mem, MANAGERS), 2, a);
            if (rt_unwinding) return;
        }
        fprintf(stderr, "recomp: serie c: %.40s join the division\n", name_of(best));
        have++;
    }
    if (have != want)
        fprintf(stderr, "recomp: serie c: %d clubs, the row of the next season gives %d\n", have, want);
}

void o_0042b520(void);
RT_WRAP(0042b520, bra_third_refresh)
{
    uint32_t third = object_of(KEY_C), c[MAX_CLUBS], gone[MAX_CLUBS];
    const BraThirdForm *f = third ? form_of(third) : NULL;
    if (!season_sizes_on() || !third || !row_form(third)) {
        o_0042b520();
        return;
    }
    int n = 0, ngone = 0, want = -1;
    uint32_t rec = rd32(g_mem, third + COMP_RECORD);
    if (f) {
        n = season_order(third, f, c);
        if (rt_unwinding) return;
        /* With changing rules off the division keeps its count (Q232). */
        want = season_changing_rules() ? season_bra_third_clubs((int16_t)rd16(g_mem, third + COMP_YEAR) + 1) : n;
        for (int i = n - 1; i >= 0; i--)
            if (row_status(third, f, c[i]) == STATUS_DOWN && rd32(g_mem, c[i] + CLUB_DIVISION) == rec) {
                leaves(third, c[i], "relegated");
                if (rt_unwinding) return;
                gone[ngone++] = c[i];
            }
        to_count(third, want, c, n, gone, ngone);
    } else {
        o_0042b520();
        if (rt_unwinding) return;
        if (season_changing_rules()) {
            want = season_bra_third_clubs((int16_t)rd16(g_mem, third + COMP_YEAR) + 1);
            if (want > 0) to_count(third, want, NULL, 0, NULL, 0);
        }
        return;
    }
    if (!rt_unwinding) rt_ret_stdcall(0, 0);
}

const char *season_bra_third_name(int id)
{
    static char name[16];
    if (id < NAME_GROUP || id >= NAME_GROUP + BRA_THIRD_GROUPS_MAX) return NULL;
    snprintf(name, sizeof name, "Group %d", id - NAME_GROUP + 1);
    return name;
}

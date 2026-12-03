/* The Finnish second tier (Ykkonen, Ykkosliiga from 2024) in one table (0.7.4 slice 16, issue 179, item S01).
 *
 * Real life (rules rows nor-fin-18 to -268), read on 2 December 2026:
 * - one table from 2003: 14 clubs (2003 to 2010), 13 (2011), 10 in three meetings (2012 to 2019, 2024 on), 12 (2020 to
 *   2023);
 * - 2021 to 2023: after 22 matches the top 6 and the bottom 6 "play each other for the third time" (en.wikipedia "2021
 *   Ykkonen", "2022 Ykkonen"), the points carried on. In 2020 the planned series were not played
 *   (docs/research/rules-0.6.0/nor-fin.md), and the row has no split;
 * - the 2nd meets the Veikkausliiga's play-off club over two legs, the Ykkonen club at home first (rsssf.org fin03 to
 *   fin09, en.wikipedia "2019 Veikkausliiga" to "2025 Veikkausliiga"). 2022 and 2023: the 3rd plays the 4th, and the
 *   winner the 2nd, one match at the better place each ("2022 Veikkausliiga", "2023 Veikkausliiga");
 * - 2003 to 2005: the 11th and the 12th play Kakkonen clubs, and from 2024 the 9th plays the Ykkonen 2nd, over two
 *   legs, the lower club at home first (en.wikipedia "2003 Ykkonen" to "2005 Ykkonen", "2024 Ykkosliiga" to "2026
 *   Ykkosliiga"). The game has no table below (L5), so the opponents are clubs of the Second Division groups, picked by
 *   strength with the class's own shuffle (0x4afbd0, as FinFirst 0x594158), in the table's order of the two places;
 * - level ties: away goals ("2005 Ykkonen", "2020 Veikkausliiga"), none in 2025 (fc.tps.fi, the preview of the 2025
 *   play-off), then extra time and penalties ("2004 Ykkonen", "2026 Ykkosliiga"). Rows of tools/seasons/tie_rules.tsv.
 *
 * The original. FinFirst (vtable 0x96a400) has two groups of 10: its own table (North, create_table 0x593a70, the clubs
 * whose +0x60 is the record [0x9cf7ec]) and the League_Stage of stage 0 (South, create_south_group_stage 0x594cd0). The
 * constructor 0x592eb0 loads a game (0x592f05) or calls set_up_rules 0x593b80, create_table, the fixtures 0x6835c0, the
 * sort and 0x594cd0; start_new_season 0x593c20 frees the slots, allocates +0x2c x 4 (0x593c8e..0x593cad), then does the
 * same. FinPrm::start_new_season 0x595d40 calls the chain 0x596110 (0x595d52), refresh_first_division_clubs 0x595f00
 * (0x595d5a) and the deal into groups 0x596050 (0x595d61) first, and FinFirst's start_new_season last (0x595ed1).
 *
 * Here, in a season game with changing rules and the league sizes on, for an edition whose row has one table:
 * - before set_up_rules the division gets the clubs of its row (deal): the surplus by the last season's places goes to
 *   Second Division North, as 0x595fb4; the lack comes from the Second Division groups, as 0x59600e;
 * - set_up_rules: the meetings (+0x3c), the places (+0xbe..+0xc1), the rule flags +0xd9 3 of the Veikkausliiga
 *   (0x595cf3) in place of 8, which gives no champion (the bit 0x1 of 0x684dc0), and FIN_FIRST_MAX_STAGES slots;
 * - the table holds every club of the division, there is no South stage, and the dates are the rounds of the table. In a
 *   split season the plan has 5 rounds more and the table plays the first 22;
 * - advance_stage: the sections (League_Stage with the points and goals carried on), then the relegation ties and the
 *   ladder, then the tie with the Veikkausliiga club once that division is complete (as 0x594014..0x594045);
 * - the statuses of a split season come from the sections (settle), the statuses of the ties from their results;
 * - the slots of the class that know two groups pass to the base's, as FinPrm's vtable 0x96a4c0 has them (+0x30
 *   0x684640, +0x44 0x686940, +0x48 0x48c6d0, +0x5c 0x68a850, +0x68 0x596020).
 * An edition of the class keeps a League_Stage of 10 clubs in stage 0 from its start (0x594cd0), and an edition of one
 * table never has one, so a save of 0.7.3 plays its season to its end in the class's form (plan_now).
 * RECOMP_FIN_FIRST=off (test switch) keeps the two groups. */
#include "win.h"
#include "season.h"
#include "season_change.h"
#include "season_fin_first.h"
#include "season_fin_first_plan.h"
#include "season_fin_second.h"
#include "season_league.h"
#include "season_names.h"
#include "season_po_shapes.h"
#include "season_rules.h"
#include "season_second_teams.h"
#include "season_shape.h"
#include "season_sizes.h"
#include "season_template.h"
#include "season_uefa.h"

#include <stdio.h>
#include <string.h>

#define VT_FIRST 0x0096a400u
#define KEY_FINLAND 0x9cf2fcu
#define KEY_PREMIER 0x9cf7e8u
#define KEY_FIRST 0x9cf7f8u
#define KEY_FIRST_N 0x9cf7ecu
#define KEY_FIRST_S 0x9cf7f0u
#define KEY_SECOND1 0x9cf7fcu           /* the 4 Second Division groups, North first */
#define SECOND_GROUPS 4
#define CLUBS 0xae23b4u
#define CLUB_COUNT 0xae235cu
#define NATION_COUNT 0xae2350u
#define CLUB_LAST_DIVISION 0x5bu
#define CLUB_LAST_PLACE 0x5fu
#define CLUB_ZONE 0x60u
#define COMP_RECORD 4u
#define COMP_NATION 0x5du              /* of a record: 0x88f100 */
#define COMP_MADE 0x45u                 /* of a league: not 0 once it is made (League::check_complete 0x689ad0) */
#define COMP_STAGES 0x0cu
#define COMP_STAGE_COUNT 0x2cu
#define COMP_STAGE_NOW 0x30u
#define COMP_MEETINGS 0x3cu
#define COMP_CLUBS 0x3eu
#define COMP_YEAR 0x40u
#define STAGE_TYPE 0x43u                /* 1 Cup_Stage, 2 League_Stage */
#define COMP_MATCHES 0xa7u          /* s16 of a League: matches per club, -1 to count */
#define CUP_LIST 0xa7u
#define COMP_TABLE 0xb1u
#define UP 0xbeu
#define UP_PLAYOFF 0xbfu
#define DOWN_PLAYOFF 0xc0u
#define DOWN 0xc1u
#define COMP_FLAGS 0xd9u
#define FLAGS_PREMIER 3                 /* FinPrm::set_up_rules 0x595cf3 */
#define ROW_FOR 0x15u                   /* s16: the goals of the whole table, home + away (0x686491..0x6864a5) */
#define ROW_AGAINST 0x17u
#define ROW_HOME_FOR 0x23u
#define ROW_HOME_AGAINST 0x25u
#define STATUS_WON 0xfe                 /* 0x594952, 0x5949f5 */
#define STATUS_PLAYOFF_DOWN 2
#define CLASS_CLUBS 10                  /* 0x593a82 */

#define F_ADD_ROW 0x00687430u           /* thiscall (row, club, 0, 0), 0x593b45 */
#define F_SORT 0x006827d0u
#define F_CHAIN 0x00689c80u
#define F_UP 0x006830b0u
#define F_DOWN 0x006831a0u
#define F_SHUFFLE 0x004afbd0u
#define F_BASE_RESULT 0x00686940u
#define F_BASE_NEWS 0x0048c6d0u
#define F_BASE_PREDICTED 0x0068a850u
#define F_BASE_HONOURS 0x00684640u
#define F_PRM_PROGRESS 0x00596020u
#define F_PROMOTED 0x00869480u          /* thiscall on [HISTORY] (club, record, weight), 0x5949e0 */
#define F_RELEGATED 0x0086a1c0u         /* thiscall on [HISTORY] (club, record), 0x5948e9 */
#define HISTORY 0xdd7f00u
#define ONE_MATCH_DAYS 4
#define TWO_LEG_DAYS 8
#define SPARE_DAYS 7
#define PAST_DAYS 300
#define SECTION_DAYS 41           /* five weekly rounds and the wait for the first (season_po_shapes.c group_dates) */
#define F_TITLE 0x00868c50u             /* thiscall on [HISTORY] (club, record), 0x59487e */
#define WENT_MAX 32

static int plan_of(int year, FinFirstPlan *p, int *season)
{
    static int off = -1;
    if (off < 0) off = st_env_is("RECOMP_FIN_FIRST", "off");
    if (off || !season_game_changes() || !season_changing_rules() || !season_sizes_on()) return 0;
    const SeasonRule *r = season_league_edition_row("fin_first", year);
    if (!r || !season_fin_first_plan(r->clubs, r->up, r->down, r->playoffs_text, r->split_text, p)) return 0;
    if (season) *season = r->season;
    return 1;
}

static int year_of(uint32_t obj)
{
    return season_change_is_creating() ? season_start_year() : (int16_t)rd16(g_mem, obj + COMP_YEAR);
}

static int is_first(uint32_t obj) { return st_readable(obj) && rd32(g_mem, obj) == VT_FIRST; }

/* The plan of the object's edition; 0 also for an edition that the class began (its South stage). */
static int plan_now(uint32_t obj, FinFirstPlan *p)
{
    if (!is_first(obj) || !plan_of(year_of(obj), p, NULL)) return 0;
    uint32_t s = season_po_stage_at(obj, 0);
    return !(s && g_mem[s + STAGE_TYPE] == 2 && (int16_t)rd16(g_mem, s + COMP_CLUBS) == CLASS_CLUBS);
}

int season_fin_first_one_table(uint32_t obj)
{
    FinFirstPlan p;
    return plan_now(obj, &p);
}

static int second_record(uint32_t div)
{
    for (uint32_t k = 0; k < SECOND_GROUPS; k++)
        if (div == st_comp_of(KEY_SECOND1 + 4u * k)) return 1;
    return 0;
}

static int clubs_total(void) { return (int)rd32(g_mem, CLUB_COUNT) - 2 * (int)rd32(g_mem, NATION_COUNT); }

static int reputation(uint32_t c) { return (int16_t)rd16(g_mem, c + ST_CLUB_REPUTATION); }

static uint32_t virt(uint32_t obj, uint32_t slot, int n, const uint32_t *a)
{
    return st_call_this(rd32(g_mem, rd32(g_mem, obj) + slot), obj, n, a);
}

static void move_club(uint32_t fn, uint32_t club, uint32_t record)
{
    if (season_change_is_creating()) {
        wr32(g_mem, club + ST_CLUB_DIVISION, record);
        return;
    }
    uint32_t a[3] = {club, record, 1};
    st_call_this(fn, st_league_of(KEY_PREMIER), 3, a);
}

/* ---- The clubs ---- */

/* The clubs that went down at this season change (refresh): the deal of the same day takes them back last. */
static uint32_t went[WENT_MAX];
static int nwent;

static int just_down(uint32_t club)
{
    for (int i = 0; i < nwent; i++)
        if (went[i] == club) return 1;
    return 0;
}

/* The clubs of the Second Division groups that may come up, the picks first (the class's shuffle in a game that runs, by
 * reputation while the game is made). Gives a block of the game's heap and the count. */
static uint32_t candidates(int want, int *count)
{
    uint32_t table = rd32(g_mem, CLUBS);
    int n = 0, total = clubs_total();
    *count = 0;
    if (!st_readable(table) || total <= 0 || want <= 0) return 0;
    uint32_t list = season_sizes_game_malloc(4u * (uint32_t)total);
    if (!list || rt_unwinding) return 0;
    for (int pass = 0; pass < 2 && n < want; pass++) {
        n = 0;
        for (int i = 0; i < total; i++) {
            uint32_t c = table + (uint32_t)i * ST_CLUB_SIZE;
            if (!second_record(rd32(g_mem, c + ST_CLUB_DIVISION)) || !st_nation_is(c, KEY_FINLAND) ||
                !season_fin_first_allowed(c) || (!pass && just_down(c)))
                continue;
            wr32(g_mem, list + 4u * (uint32_t)n++, c);
        }
    }
    if (season_change_is_creating()) {
        for (int i = 1; i < n; i++) {
            uint32_t c = rd32(g_mem, list + 4u * (uint32_t)i);
            int k = i;
            for (; k > 0 && reputation(rd32(g_mem, list + 4u * (uint32_t)(k - 1))) < reputation(c); k--)
                wr32(g_mem, list + 4u * (uint32_t)k, rd32(g_mem, list + 4u * (uint32_t)(k - 1)));
            wr32(g_mem, list + 4u * (uint32_t)k, c);
        }
    } else if (n >= want) {
        uint32_t a[3] = {list, (uint32_t)n, (uint32_t)want};
        Cpu saved = cpu;
        rt_callback(F_SHUFFLE, 3, a);
        if (rt_unwinding) return 0;
        cpu = saved;
    }
    *count = n;
    return list;
}

/* The place of a club in the last season of the First Division, 0 when it played elsewhere. */
static int last_place(uint32_t c)
{
    uint32_t last = rd32(g_mem, c + CLUB_LAST_DIVISION);
    return !last || last == st_comp_of(KEY_FIRST) || last == st_comp_of(KEY_FIRST_N) || last == st_comp_of(KEY_FIRST_S)
               ? g_mem[c + CLUB_LAST_PLACE] : 0;
}

static int division_clubs(void)
{
    uint32_t table = rd32(g_mem, CLUBS), first = st_comp_of(KEY_FIRST);
    int n = 0;
    for (int i = 0; st_readable(table) && i < clubs_total(); i++)
        n += rd32(g_mem, table + (uint32_t)i * ST_CLUB_SIZE + ST_CLUB_DIVISION) == first;
    return n;
}

static int deal(const FinFirstPlan *p)
{
    uint32_t table = rd32(g_mem, CLUBS), first = st_comp_of(KEY_FIRST);
    int total = clubs_total(), have = division_clubs(), out = 0, in = 0;
    if (!st_readable(table) || !st_readable(first)) return 0;
    for (; have > p->clubs && !rt_unwinding; have--, out++) {
        uint32_t worst = 0;
        for (int i = 0; i < total; i++) {
            uint32_t c = table + (uint32_t)i * ST_CLUB_SIZE;
            if (rd32(g_mem, c + ST_CLUB_DIVISION) != first) continue;
            int w = worst ? last_place(worst) : -1, l = last_place(c);
            if (!worst || l > w || (l == w && reputation(c) < reputation(worst))) worst = c;
        }
        if (!worst) break;
        move_club(F_DOWN, worst, st_comp_of(KEY_SECOND1));
    }
    if (have < p->clubs && !rt_unwinding) {
        int n;
        uint32_t list = candidates(p->clubs - have, &n);
        for (int i = 0; list && i < n && have < p->clubs && !rt_unwinding; i++, have++, in++)
            move_club(F_UP, rd32(g_mem, list + 4u * (uint32_t)i), first);
        if (list && !rt_unwinding) season_sizes_game_free(list);
    }
    nwent = 0;
    if (!rt_unwinding)
        fprintf(stderr, "recomp: fin first: one table of %d clubs (row %d), %d went down, %d came up\n", have, p->clubs, out,
                in);
    return have;
}

/* ---- The rules, the table and the dates ---- */

int season_fin_first_before_rules(uint32_t obj)
{
    FinFirstPlan p;
    if (!is_first(obj) || (int32_t)rd32(g_mem, obj + COMP_STAGE_NOW) != -1 || !plan_of(year_of(obj), &p, NULL)) return 0;
    deal(&p);
    return 1;
}

int season_fin_first_after_rules(uint32_t obj)
{
    FinFirstPlan p;
    int season = 0;
    if (!is_first(obj) || (int32_t)rd32(g_mem, obj + COMP_STAGE_NOW) != -1 || !plan_of(year_of(obj), &p, &season)) return 0;
    uint32_t arr = season_sizes_game_malloc(4u * FIN_FIRST_MAX_STAGES);
    if (!arr || rt_unwinding) return 1;
    memset(g_mem + arr, 0, 4u * FIN_FIRST_MAX_STAGES);
    uint32_t old = rd32(g_mem, obj + COMP_STAGES);
    if (st_readable(old)) season_sizes_game_free(old);      /* no stage exists: the constructor's or 0x593cad's slots */
    if (rt_unwinding) return 1;
    wr32(g_mem, obj + COMP_STAGES, arr);
    wr32(g_mem, obj + COMP_STAGE_COUNT, (uint32_t)season_fin_first_stages(&p));
    wr16(g_mem, obj + COMP_MEETINGS, (uint16_t)p.meetings);
    /* A split season keeps the class's flags: the bit 0x1 would make the leader after 22 matches the champion
     * (0x685118..0x685159). The chain records the title and the moves then. */
    if (!p.split) wr16(g_mem, obj + COMP_FLAGS, FLAGS_PREMIER);
    /* A split season: the sections decide every place (settle), so the table after 22 matches has none. */
    g_mem[obj + UP] = (uint8_t)(p.split ? 0 : p.up);
    g_mem[obj + UP_PLAYOFF] = (uint8_t)(p.split ? 0 : p.ladder ? 3 : p.upper);
    g_mem[obj + DOWN_PLAYOFF] = (uint8_t)(p.split ? 0 : p.down_po);
    g_mem[obj + DOWN] = (uint8_t)(p.split ? 0 : p.down);
    if (p.split) {
        season_shape_structure(obj, season, "split:6+6");
        if (p.upper) season_shape_ladder(obj, season, p.ladder ? 3 : 1);
    }
    return 1;
}

/* FinFirst::create_schedule (stage, &rounds, &name, &flag): the dates of the table. */
void o_005931c0(void);
RT_WRAP(005931c0, fin_first_schedule)
{
    uint32_t self = cpu.ecx, rounds_at = rt_arg(1), name_at = rt_arg(2);
    int stage = (int8_t)(rt_arg(0) & 0xffu);
    FinFirstPlan p;
    if (stage >= 0 || !plan_now(self, &p)) {
        o_005931c0();
        return;
    }
    o_005931c0();
    if (rt_unwinding) return;
    int play = season_fin_first_rounds(&p, division_clubs()), have = (int16_t)rd16(g_mem, rounds_at);
    uint32_t old = cpu.eax;
    uint32_t dates = season_sizes_build_template(self, "fin_first", old, have,
                                                 play + (p.split ? FIN_FIRST_SECTION - 1 : 0), SEASON_TEMPLATE_SHUFFLED);
    if (rt_unwinding) return;
    if (dates) {
        season_sizes_game_free(old);
        if (rt_unwinding) return;
        wr16(g_mem, rounds_at, (uint16_t)play);
    }
    cpu.eax = dates ? dates : old;
    wr16(g_mem, name_at, 0);        /* no stage name, as FinPrm's table */
}

/* FinFirst::create_table: every club of the division. */
void o_00593a70(void);
RT_WRAP(00593a70, fin_first_table)
{
    uint32_t self = cpu.ecx, table = rd32(g_mem, CLUBS), first = st_comp_of(KEY_FIRST);
    FinFirstPlan p;
    if (!plan_now(self, &p)) {
        o_00593a70();
        return;
    }
    int n = division_clubs(), k = 0;
    uint32_t rows = n > 0 ? season_sizes_game_malloc((uint32_t)n * ST_ROW_SIZE) : 0;
    if (rt_unwinding) return;
    if (!rows) {
        rt_ret_stdcall(0, 0);
        return;
    }
    wr16(g_mem, self + COMP_CLUBS, (uint16_t)n);
    wr16(g_mem, self + COMP_MATCHES, 0xffffu);      /* 0x687453 counts it again: the last season had another count */
    wr32(g_mem, self + COMP_TABLE, rows);
    for (int i = 0; i < clubs_total() && k < n && !rt_unwinding; i++) {
        uint32_t c = table + (uint32_t)i * ST_CLUB_SIZE;
        if (rd32(g_mem, c + ST_CLUB_DIVISION) != first) continue;
        wr32(g_mem, c + CLUB_ZONE, 0);              /* no group */
        uint32_t a[4] = {(uint32_t)k++, c, 0, 0};
        st_call_this(F_ADD_ROW, self, 4, a);
    }
    if (!rt_unwinding) rt_ret_stdcall(1, 0);
}

/* FinFirst::create_south_group_stage: none. */
void o_00594cd0(void);
RT_WRAP(00594cd0, fin_first_south)
{
    if (season_fin_first_one_table(cpu.ecx)) rt_ret_stdcall(0, 0);
    else o_00594cd0();
}

void o_00594ff0(void);
RT_WRAP(00594ff0, fin_first_predicted)
{
    if (season_fin_first_one_table(cpu.ecx)) rt_jump(F_BASE_PREDICTED);
    else o_00594ff0();
}


void o_00593e10(void);
RT_WRAP(00593e10, fin_first_progress)
{
    int stage = (int8_t)(rt_arg(1) & 0xff);
    if (!season_fin_first_one_table(cpu.ecx)) o_00593e10();
    else if (stage >= 0) rt_ret_stdcall(0, 5);      /* the sections and the ties change no progress of the table */
    else rt_jump(F_PRM_PROGRESS);
}

/* ---- The order and the statuses ---- */

/* The clubs in the order of their final places. */
static int final_order(uint32_t first, const FinFirstPlan *p, uint32_t club[FIN_FIRST_MAX_CLUBS])
{
    uint32_t a = p->split ? season_po_stage_at(first, 0) : 0, b = p->split ? season_po_stage_at(first, 1) : 0;
    if (!a || !b) return season_po_order(first, club, FIN_FIRST_MAX_CLUBS);
    int n = season_po_order(a, club, FIN_FIRST_MAX_CLUBS);
    return rt_unwinding ? 0 : n + season_po_order(b, club + n, FIN_FIRST_MAX_CLUBS - n);
}

static int barred(uint32_t club) { return season_fin_barred(club, st_comp_of(KEY_PREMIER)); }

static uint32_t row_of(uint32_t league, uint32_t club)
{
    int n, i = season_po_row_of(league, club);
    uint32_t t = st_table_of(league, &n);
    return i >= 0 && t ? t + (uint32_t)i * ST_ROW_SIZE : 0;
}

static void set_status(uint32_t league, uint32_t club, int status)
{
    uint32_t r = row_of(league, club);
    if (r) g_mem[r + ST_ROW_STATUS] = (uint8_t)status;
}

static uint32_t of_status(uint32_t league, int status, int k)
{
    int n;
    uint32_t t = st_table_of(league, &n);
    for (int i = 0; i < n; i++)
        if (g_mem[t + (uint32_t)i * ST_ROW_SIZE + ST_ROW_STATUS] == status && k-- == 0)
            return rd32(g_mem, t + (uint32_t)i * ST_ROW_SIZE);
    return 0;
}

/* The k-th club (from 0) below the direct places that may go up. */
static uint32_t playoff_club(uint32_t first, const FinFirstPlan *p, int k)
{
    uint32_t club[FIN_FIRST_MAX_CLUBS];
    int n = final_order(first, p, club), skip = p->up + k;
    for (int i = 0; i < n && !rt_unwinding; i++)
        if (!barred(club[i]) && skip-- == 0) return club[i];
    return 0;
}

/* The statuses of a decided tie: with a Premier club, with a club from below, or inside the division (none). */
static void tie_statuses(uint32_t first, uint32_t win, uint32_t lose)
{
    uint32_t prm = st_league_of(KEY_PREMIER);
    int fw = row_of(first, win) != 0, fl = row_of(first, lose) != 0;
    if (row_of(prm, lose) && fw) {
        set_status(first, win, ST_UP);
        set_status(prm, lose, ST_DOWN);
    } else if (row_of(prm, win) && fl) {
        set_status(first, lose, STATUS_WON);
        set_status(prm, win, STATUS_WON);
    } else if (fw && !fl) {
        set_status(first, win, STATUS_WON);
    } else if (fl && !fw) {
        set_status(first, lose, ST_DOWN);
    }
}

void season_fin_first_settle(uint32_t first)
{
    FinFirstPlan p;
    uint32_t club[FIN_FIRST_MAX_CLUBS];
    if (!plan_now(first, &p)) return;
    if (p.split) {              /* with no sections (none made) by the table */
        int n = final_order(first, &p, club), up = p.up;
        for (int i = 0; i < n && !rt_unwinding; i++) {
            int st = i >= n - p.down ? ST_DOWN : ST_NONE;
            if (st == ST_NONE && up > 0 && !barred(club[i])) st = up-- == p.up ? ST_TITLE : ST_UP;
            set_status(first, club[i], st);
        }
    }
    for (int s = 0; s <= (int32_t)rd32(g_mem, first + COMP_STAGE_NOW) && s < FIN_FIRST_MAX_STAGES && !rt_unwinding; s++) {
        uint32_t w, l;
        if (season_po_knockout_winners(season_po_stage_at(first, s), &w, &l)) tie_statuses(first, w, l);
    }
}

/* ---- The stages ---- */

static int done(uint32_t league)
{
    uint32_t a[2] = {0, 1};
    return st_readable(league) && (virt(league, 0x10, 2, a) & 0xff) && !rt_unwinding;
}

static void end_stages(uint32_t obj, const char *why)
{
    wr32(g_mem, obj + COMP_STAGE_COUNT, rd32(g_mem, obj + COMP_STAGE_NOW) + 1);
    fprintf(stderr, "recomp: fin first: edition %d: %s\n", (int16_t)rd16(g_mem, obj + COMP_YEAR), why);
}

/* Days to the season change with a week to spare for a match that the game moves (fixture_season_end.c keeps the moves
 * before the update day). The days count to the next year's change once the update day is past: no room then. */
static int has_room(uint32_t league, int days)
{
    int left = season_po_days_to_change(league);
    return left < 0 || (left > days + SPARE_DAYS && left < PAST_DAYS);
}

static int tie(uint32_t obj, int legs, uint32_t home, uint32_t away)
{
    int at = (int32_t)rd32(g_mem, obj + COMP_STAGE_NOW) + 1;
    uint32_t club[2] = {home, away};
    if (!st_readable(home) || !st_readable(away) || at >= FIN_FIRST_MAX_STAGES) return 0;
    if (!has_room(obj, legs == 2 ? TWO_LEG_DAYS : ONE_MATCH_DAYS)) return 0;
    if (!season_po_knockout_make(obj, at, club, 2, 1, legs, SEASON_PO_NAME_PLAYOFF) || rt_unwinding) return 0;
    fprintf(stderr, "recomp: fin first: edition %d stage %d: %.51s v %.51s, %d legs\n", (int16_t)rd16(g_mem, obj + COMP_YEAR),
            at, win_str(home + ST_CLUB_NAME), win_str(away + ST_CLUB_NAME), legs);
    return 1;
}

static void add16(uint32_t at, int v) { wr16(g_mem, at, (uint16_t)((int16_t)rd16(g_mem, at) + v)); }

/* The sections, with the points and the goals of the table. */
static int make_sections(uint32_t obj)
{
    uint32_t club[FIN_FIRST_MAX_CLUBS];
    if (!has_room(obj, SECTION_DAYS) ||
        season_po_order(obj, club, FIN_FIRST_MAX_CLUBS) != 2 * FIN_FIRST_SECTION || rt_unwinding)
        return 0;
    for (int s = 0; s < 2; s++) {
        const uint32_t *mine = club + s * FIN_FIRST_SECTION;
        int start[FIN_FIRST_SECTION], days;
        for (int i = 0; i < FIN_FIRST_SECTION; i++) start[i] = season_po_points(obj, mine[i]);
        uint32_t stage = season_po_group_make_at(obj, s, mine, FIN_FIRST_SECTION, start, 1, SEASON_PO_VENUE_HOME, &days);
        if (!stage || rt_unwinding) return 0;
        for (int i = 0; i < FIN_FIRST_SECTION; i++) {
            uint32_t from = row_of(obj, mine[i]), to = row_of(stage, mine[i]);
            if (!from || !to) continue;
            int f = (int16_t)rd16(g_mem, from + ROW_FOR), g = (int16_t)rd16(g_mem, from + ROW_AGAINST);
            add16(to + ROW_HOME_FOR, f);
            add16(to + ROW_HOME_AGAINST, g);
            add16(to + ROW_FOR, f);
            add16(to + ROW_AGAINST, g);
        }
        uint32_t z[1] = {0};
        st_call_this(F_SORT, stage, 1, z);
        if (rt_unwinding) return 0;
        fprintf(stderr, "recomp: fin first: edition %d: section %d of 6 clubs, %d days\n",
                (int16_t)rd16(g_mem, obj + COMP_YEAR), s + 1, days);
    }
    return 1;
}

/* League::update_for_date 0x6847c0 calls it while +0x30 < +0x2c - 1, once the table and the stages made are complete. The
 * next stage follows from the number of stages made. */
static void advance(uint32_t self, const FinFirstPlan *p)
{
    uint32_t prm = st_league_of(KEY_PREMIER), w = 0, l = 0;
    int made = (int32_t)rd32(g_mem, self + COMP_STAGE_NOW) + 1, at = made - (p->split ? 2 : 0);
    if (p->split && made == 0) {
        if (!make_sections(self) && !rt_unwinding) end_stages(self, "the sections were not made");
        return;
    }
    if (at < p->down_po) {
        int n, want = p->down_po, ok = 1;
        uint32_t list = candidates(want, &n);
        for (int k = 0; ok && k < want && !rt_unwinding; k++)
            ok = list && k < n &&
                 tie(self, 2, rd32(g_mem, list + 4u * (uint32_t)k), of_status(self, STATUS_PLAYOFF_DOWN, k));
        if (rt_unwinding) return;
        if (list) season_sizes_game_free(list);
        if (!ok && !rt_unwinding) end_stages(self, "a relegation tie was not made");
        return;
    }
    at -= p->down_po;
    if (p->ladder && at == 0) {
        if (!tie(self, 1, playoff_club(self, p, 1), playoff_club(self, p, 2)) && !rt_unwinding)
            end_stages(self, "the 3rd v the 4th was not made");
    } else if (p->ladder && at == 1) {
        if ((!season_po_knockout_winners(season_po_stage_at(self, made - 1), &w, &l) ||
             !tie(self, 1, playoff_club(self, p, 0), w)) &&
            !rt_unwinding)
            end_stages(self, "the 2nd's tie was not made");
    } else if (!p->upper) {
        end_stages(self, "no more stages");
    } else if (done(prm)) {                     /* else the next day again, as 0x59402d */
        virt(prm, 0x94, 0, NULL);
        if (rt_unwinding) return;
        uint32_t club = playoff_club(self, p, 0);
        if (p->ladder && season_po_knockout_winners(season_po_stage_at(self, made - 1), &w, &l)) club = w;
        if (!tie(self, 2, club, of_status(prm, STATUS_PLAYOFF_DOWN, 0)) && !rt_unwinding)
            end_stages(self, "the tie with the Veikkausliiga club was not made");
    }
}

void o_00593f90(void);
RT_WRAP(00593f90, fin_first_advance)
{
    uint32_t self = cpu.ecx;
    FinFirstPlan p;
    if (!plan_now(self, &p)) {
        o_00593f90();
        return;
    }
    advance(self, &p);
    if (!rt_unwinding) rt_ret_stdcall(0, 0);
}

/* The class's stage whose news fits a club of a tie: 3 the tie with the Premier club, 2 a relegation tie of a club of the
 * division, 0 for another stage or club. */
static int news_stage(uint32_t self, int stage, uint32_t club)
{
    uint32_t s = stage >= 0 ? season_po_stage_at(self, stage) : 0, prm = st_league_of(KEY_PREMIER);
    uint32_t list = s && g_mem[s + STAGE_TYPE] == 1 ? rd32(g_mem, s + CUP_LIST) : 0;
    if (!st_readable(list)) return 0;
    uint32_t a = rd32(g_mem, list), b = rd32(g_mem, list + 6u);
    if (a != club && b != club) return 0;
    uint32_t other = a == club ? b : a;
    if (row_of(prm, club) || row_of(prm, other)) return 3;
    return row_of(self, club) && !row_of(self, other) ? 2 : 0;
}

/* FinFirst::build_fate_news_text (club index, fate, stage, ...; ret 0x28): the class's words of stages 2 and 3 for the ties
 * (0x594b29, 0x594be9), the base's for the rest. */
void o_00594a10(void);
RT_WRAP(00594a10, fin_first_news)
{
    uint32_t self = cpu.ecx, table = rd32(g_mem, CLUBS);
    int stage = (int8_t)(rt_arg(2) & 0xff), index = (int)rt_arg(0), as = 0;
    if (!season_fin_first_one_table(self)) {
        o_00594a10();
        return;
    }
    if (stage >= 0 && index >= 0 && index < (int)rd32(g_mem, CLUB_COUNT))
        as = news_stage(self, stage, table + (uint32_t)index * ST_CLUB_SIZE);
    if (!as) {
        rt_jump(F_BASE_NEWS);
        return;
    }
    wr32(g_mem, cpu.esp + 4 + 4 * 2, (uint32_t)as);
    o_00594a10();
}

/* FinFirst::update_staff_records_for_status (club, code, stage and 3 more; ret 0x18): the table as the base League; the
 * result of a tie. A section gives no news: its places become statuses at the season change. */
void o_00594810(void);
RT_WRAP(00594810, fin_first_result)
{
    uint32_t self = cpu.ecx, club = rt_arg(0);
    int code = (int)(rt_arg(1) & 0xff), stage = (int8_t)(rt_arg(2) & 0xff);
    if (!season_fin_first_one_table(self)) {
        o_00594810();
        return;
    }
    if (stage < 0) {
        rt_jump(F_BASE_RESULT);
        return;
    }
    uint32_t s = season_po_stage_at(self, stage), list = s && g_mem[s + STAGE_TYPE] == 1 ? rd32(g_mem, s + CUP_LIST) : 0;
    if (st_readable(list) && (code == 1 || code == 2)) {
        uint32_t other = rd32(g_mem, list) == club ? rd32(g_mem, list + 6u) : rd32(g_mem, list);
        uint32_t prm = st_league_of(KEY_PREMIER), history = rd32(g_mem, HISTORY), record = rd32(g_mem, self + COMP_RECORD);
        int mine = row_of(self, club) != 0, theirs = row_of(self, other) != 0, above = row_of(prm, club) != 0;
        int under = row_of(prm, other) != 0;        /* the other club is the Premier's */
        tie_statuses(self, code == 1 ? club : other, code == 1 ? other : club);
        if (st_readable(history) && code == 1 && (under || (!mine && !above))) {
            uint32_t a[3] = {club, mine ? record : st_comp_of(KEY_SECOND1), 0x32};
            st_call_this(F_PROMOTED, history, 3, a);
        } else if (st_readable(history) && code == 2 && (above || (mine && !theirs && !under))) {
            uint32_t a[2] = {club, above ? rd32(g_mem, prm + COMP_RECORD) : record};
            st_call_this(F_RELEGATED, history, 2, a);
        }
    }
    /* The news (0x6866ef): of a tie that decides a place, as the class's ids at 0x594957, 0x5949e9; else none (-1). */
    int as = code == 1 || code == 2 ? news_stage(self, stage, club) : 0;
    uint32_t id = as == 3 ? rd32(g_mem, row_of(st_league_of(KEY_PREMIER), club) ? KEY_PREMIER : KEY_FIRST) : 0;
    if (!rt_unwinding) rt_ret_stdcall(as ? id : 0xffffffffu, 6);
}

/* FinFirst::record_season_honours: the table's first clubs (the top section's in a split
 * season). The function is shared by several classes: its one wrap is in season_cup_groups.c. */
int season_fin_first_honours(uint32_t self)
{
    uint32_t club[FIN_FIRST_MAX_CLUBS], saved[FIN_FIRST_MAX_CLUBS];
    FinFirstPlan p;
    if (!plan_now(self, &p)) return 0;
    int n = p.split ? final_order(self, &p, club) : 0;
    if (rt_unwinding) return 1;
    int k = n > 1 ? season_po_rows_swap(self, club[0], club[1], saved, FIN_FIRST_MAX_CLUBS) : 0;
    st_call_this(F_BASE_HONOURS, self, 0, NULL);
    if (rt_unwinding) return 1;
    if (k) season_po_rows_restore(self, saved, k);
    rt_ret_stdcall(0, 0);
    return 1;
}

/* ---- The season change ---- */

void season_fin_first_chain(uint32_t prm)
{
    uint32_t first = st_league_of(KEY_FIRST), club[FIN_FIRST_MAX_CLUBS];
    FinFirstPlan p;
    virt(prm, 0xa4, 0, NULL);
    if (!rt_unwinding) virt(first, 0xa4, 0, NULL);
    if (rt_unwinding) return;
    if (plan_now(first, &p) && p.split) {
        int n = final_order(first, &p, club);
        for (int i = 0; i < n && !rt_unwinding; i++) g_mem[club[i] + CLUB_LAST_PLACE] = (uint8_t)(i + 1);
        /* The staff records of a split season: the base League gives them from the table of another season (0x686940:
         * champion, promoted, relegated). The ties gave theirs when they were decided. */
        uint32_t history = rd32(g_mem, HISTORY), record = rd32(g_mem, first + COMP_RECORD);
        for (int i = 0; st_readable(history) && i < n && !rt_unwinding; i++) {
            uint32_t r = row_of(first, club[i]), b[3] = {club[i], record, 0x64};
            int st = r ? g_mem[r + ST_ROW_STATUS] : ST_NONE;
            if (st == ST_TITLE) st_call_this(F_TITLE, history, 2, b);
            else if (st == ST_UP && i < p.up) st_call_this(F_PROMOTED, history, 3, b);
            else if (st == ST_DOWN && i >= n - p.down) st_call_this(F_RELEGATED, history, 2, b);
        }
    }
    uint32_t a[6] = {prm, first, 1, 1, 0xffffffffu, 0xffffffffu};      /* as 0x596165..0x59617d */
    if (!rt_unwinding) st_call_this(F_CHAIN, prm, 6, a);
}

void season_fin_first_refresh(void)
{
    uint32_t first = st_league_of(KEY_FIRST), up[FIN_FIRST_MAX_STAGES], record = st_comp_of(KEY_FIRST);
    int n, nu = 0;
    nwent = 0;
    for (int s = 0; s <= (int32_t)rd32(g_mem, first + COMP_STAGE_NOW) && s < FIN_FIRST_MAX_STAGES; s++) {
        uint32_t w, l;
        if (season_po_knockout_winners(season_po_stage_at(first, s), &w, &l) &&
            second_record(rd32(g_mem, w + ST_CLUB_DIVISION)))
            up[nu++] = w;
    }
    uint32_t t = st_table_of(first, &n);
    for (int i = 0; i < n && !rt_unwinding; i++) {
        uint32_t row = t + (uint32_t)i * ST_ROW_SIZE, c = rd32(g_mem, row);
        if (g_mem[row + ST_ROW_STATUS] != ST_DOWN || rd32(g_mem, c + ST_CLUB_DIVISION) != record) continue;
        if (nwent < WENT_MAX) went[nwent++] = c;
        move_club(F_DOWN, c, st_comp_of(KEY_SECOND1));
    }
    for (int i = 0; i < nu && !rt_unwinding; i++) move_club(F_UP, up[i], record);
}

/* ---- The clubs of a new game ---- */

static int group_record(const char *name)
{
    return !strncmp(name, "Finnish First Division North", 52) ? 1 : !strncmp(name, "Finnish First Division South", 52) ? 2 : 0;
}

int season_fin_first_class_size(const char *name, int season)
{
    FinFirstPlan p;
    int g = group_record(name);
    if (!g || !plan_of(season, &p, NULL)) return -1;
    return g == 1 ? p.clubs : 0;        /* FinPrm's constructor joins the two records in the First Division (0x5951fa..) */
}

int season_fin_first_list_on(const char *division, int season)
{
    FinFirstPlan p;
    return season == SEASON_FIRST_YEAR || !group_record(division) || plan_of(season, &p, NULL);
}

uint32_t season_fin_first_leaver(uint32_t db_division, int season)
{
    FinFirstPlan p;
    if ((db_division != st_comp_of(KEY_FIRST_N) && db_division != st_comp_of(KEY_FIRST_S)) || !plan_of(season, &p, NULL))
        return 0;
    return st_comp_of(KEY_SECOND1);
}

/* ---- The Finnish Cup's places ---- */

/* FinCup::collect_entrants 0x592a20 takes 76 clubs (0x592a34): 44 of the clubs of the Second Division groups and
 * [0x9cf7f4] (0x592ae0..0x592b2e), then every First Division club (0x592b90), then Premier clubs to 76 in a later round
 * (+4 1, 0x592c24: first those of last place 5 and below, then the first four), and gives 0 when it is short. With a First
 * Division of 10 to 14 clubs it is short of 6 to 10 places. Here the first 64 places, those of the first round, stay 64:
 * the places that the First Division does not fill go to the clubs of the same lower pool by reputation, then the 12
 * Premier places follow as the class fills them. */
#define CUP_SIZE 76
#define CUP_FIRST_ROUND 64
#define CUP_LOWER 44
#define CUP_ENTRY 6u
#define KEY_POOL5 0x9cf7f4u

static int cup_lower(uint32_t div) { return second_record(div) || div == st_comp_of(KEY_POOL5); }

static int cup_has(uint32_t list, int n, uint32_t club)
{
    for (int i = 0; i < n; i++)
        if (rd32(g_mem, list + CUP_ENTRY * (uint32_t)i) == club) return 1;
    return 0;
}

static int cup_put(uint32_t list, int n, uint32_t club, int later)
{
    uint32_t e = list + CUP_ENTRY * (uint32_t)n;
    wr32(g_mem, e, club);
    g_mem[e + 4] = (uint8_t)later;
    g_mem[e + 5] = 0;
    return n + 1;
}

void o_00592a20(void);
RT_WRAP(00592a20, fin_first_cup)
{
    uint32_t self = cpu.ecx, table = rd32(g_mem, CLUBS);
    o_00592a20();
    if (rt_unwinding || cpu.eax != 0 || !st_readable(table)) return;
    /* By the cup's year: at a new game the league may not be made yet, at a season change the cup's year may not be up. */
    FinFirstPlan p;
    int year = year_of(self);
    if (!plan_of(year, &p, NULL) && !plan_of(year + 1, &p, NULL)) return;
    uint32_t list = rd32(g_mem, self + CUP_LIST), first = st_comp_of(KEY_FIRST), prm = st_comp_of(KEY_PREMIER);
    if (!st_readable(list) || (int16_t)rd16(g_mem, self + COMP_CLUBS) != CUP_SIZE) return;
    int n = CUP_LOWER, total = clubs_total();
    for (int i = 0; i < total && n < CUP_FIRST_ROUND; i++) {
        uint32_t c = table + (uint32_t)i * ST_CLUB_SIZE;
        if (rd32(g_mem, c + ST_CLUB_DIVISION) == first) n = cup_put(list, n, c, 0);
    }
    while (n < CUP_FIRST_ROUND) {
        uint32_t best = 0;
        for (int i = 0; i < total; i++) {
            uint32_t c = table + (uint32_t)i * ST_CLUB_SIZE;
            if (!cup_lower(rd32(g_mem, c + ST_CLUB_DIVISION)) || cup_has(list, n, c)) continue;
            if (!best || reputation(c) > reputation(best)) best = c;
        }
        if (!best) break;
        n = cup_put(list, n, best, 0);
    }
    for (int top = 0; top < 2; top++)
        for (int i = 0; i < total && n < CUP_SIZE; i++) {
            uint32_t c = table + (uint32_t)i * ST_CLUB_SIZE;
            if (rd32(g_mem, c + ST_CLUB_DIVISION) == prm && ((int8_t)g_mem[c + CLUB_LAST_PLACE] <= 4) == top)
                n = cup_put(list, n, c, 1);
        }
    fprintf(stderr, "recomp: fin first: the Finnish Cup has %d of %d clubs\n", n, CUP_SIZE);
    cpu.eax = n == CUP_SIZE;
}

/* ---- Second teams ---- */

/* Before 0x684cd0: a second team takes no place of promotion and no play-off place (season_fin_second.c). */
static void fin_before_status(uint32_t league)
{
    if (season_fin_first_one_table(league)) st_mark(league, barred, "fin first", "the Ykkonen", 0);
}

static const SecondTeamHooks fin_hooks = {fin_before_status, NULL, NULL, NULL};
SEASON_SECOND_HOOKS(fin_hooks)

/* ---- The European play-off of the Veikkausliiga (P31, season_fin_first_plan.h) ---- */

static int fin_europe_form(int season, SeasonEuropeForm *f)
{
    if (!season_changing_rules() || !season_fin_europe_season(season)) return 0;
    uint32_t prm = st_league_of(KEY_PREMIER), record = st_comp_of(KEY_PREMIER), winner = 0, runner_up = 0;
    int cup_row = -1;
    /* Only once a league is made: the rules step asks for the form too, and needs only its brackets and clubs. */
    uint32_t nation = st_readable(prm) && st_readable(record) ? rd32(g_mem, record + COMP_NATION) : 0;
    if (st_readable(nation) && rd32(g_mem, prm + COMP_MADE)) {
        if (season_uefa_cup_final_clubs(nation, &winner, &runner_up) == 1 && !rt_unwinding)
            cup_row = season_po_row_of(prm, winner);
        if (rt_unwinding) return 0;
    }
    season_fin_europe_build(cup_row, f);
    return 1;
}
SEASON_EUROPE_PO("fin_prm", fin_europe_form)

/* The NSL and A-League finals series by season (0.7.4 slice 19, items X04 and P73; rows aus-jap-kor-28 to -50 and
 * -105 to -107 of the rules table). */
#include "win.h"
#include "season_aus_finals.h"
#include "season_finals.h"
#include "season_po_shapes.h"
#include "season_rules.h"
#include "season_shape.h"
#include "season_sizes.h"

#include <stdio.h>
#include <string.h>

#define VT_AUS_NSL 0x00967768u
#define F_CHAMPIONS_RECORD 0x00868c50u  /* Staff_Records::add_league_champions_record, thiscall (club, record) */
#define F_HISTORY 0x004afce0u           /* Comp_Util history record, cdecl (comp, winner, loser, leader, 0) */
#define STAFF_RECORDS 0x00dd7f00u
#define COMP_RECORD 4u
#define COMP_STAGES 0xcu
#define COMP_STAGE_COUNT 0x2cu
#define COMP_STAGE_LAST 0x30u
#define COMP_YEAR 0x40u
#define COMP_TABLE 0xb1u
#define CLASS_STAGES 2                  /* the finals series and the grand final (AusNsl::AusNsl) */
#define TABLE_MAX 64
#define STAGE_LEAGUE 0xff

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

static const char *club_name(uint32_t club) { return readable(club) ? win_str(club + 4) : "?"; }

static uint32_t call_this(uint32_t fn, uint32_t self, int nargs, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, nargs, args);
    if (!rt_unwinding) cpu = saved;
    return r;
}

/* The plan of the row of a season; a row of unknown texts plays on the rules of the row before. */
static int plan_of(int season, FinPlan *p)
{
    for (int s = season, k = 0; s > 0 && k < 8; s--, k++) {
        const SeasonRule *r = season_rules_row_of("aus_nsl", s);
        if (!r || !r->playoffs_text) return 0;
        if (!strncmp(r->playoffs_text, "unknown", 7)) continue;
        return fin_plan_aus(r->playoffs_text, season, p);
    }
    return 0;
}

/* The AusNsl of a season whose row has a plan (the size engine on). */
static int plan_season(uint32_t obj, FinPlan *p)
{
    if (!readable(obj) || rd32(g_mem, obj) != VT_AUS_NSL || !season_sizes_on()) return 0;
    int season = season_sizes_row_season(obj, "aus_nsl");
    return season >= 0 && plan_of(season, p);
}

/* ... whose finals series plays here: the stage count of the plan (no plan has the class's 2). no_finals leaves
 * another count. */
static int live(uint32_t obj, FinPlan *p)
{
    if (!readable(obj) || rd32(g_mem, obj) != VT_AUS_NSL) return 0;
    int count = (int32_t)rd32(g_mem, obj + COMP_STAGE_COUNT);
    return count != CLASS_STAGES && plan_season(obj, p) && count == p->n;
}

void season_aus_finals_rules(uint32_t obj)
{
    if (!readable(obj) || rd32(g_mem, obj) != VT_AUS_NSL) return;
    if ((int32_t)rd32(g_mem, obj + COMP_STAGE_LAST) >= 0) return;  /* a stage is live: set_up_rules mid-season */
    int season = season_sizes_row_season(obj, "aus_nsl");
    FinPlan p;
    int count = (int32_t)rd32(g_mem, obj + COMP_STAGE_COUNT);
    if (season < 0 || !plan_of(season, &p)) {
        /* The class's form: a season after a season of a plan gets the class's count back (its array holds more). */
        if (count != CLASS_STAGES) {
            /* An array of a plan holds 4 to 6 slots. */
            uint32_t arr = rd32(g_mem, obj + COMP_STAGES);
            if (!readable(arr) || count < CLASS_STAGES) {
                /* League::load makes the array with malloc 0x944e46 (0x688e53), the class frees +0xc with free
                 * 0x9452ca (AusNsl::~AusNsl 0x4110e0): the same pair here. */
                if (readable(arr)) season_sizes_game_free(arr);
                arr = season_sizes_game_malloc(4u * CLASS_STAGES);
                if (!arr) return;
                wr32(g_mem, obj + COMP_STAGES, arr);
            }
            for (int i = 0; i < CLASS_STAGES; i++) wr32(g_mem, arr + 4u * (uint32_t)i, 0);
            wr32(g_mem, obj + COMP_STAGE_COUNT, CLASS_STAGES);
        }
        if (season >= 0) season_shape_title(obj, season, 6);
        if (season >= 0) season_shape_form(obj, season, "series6+final");
        return;
    }
    uint32_t arr = rd32(g_mem, obj + COMP_STAGES);
    if (!readable(arr) || count < p.n) {
        /* The constructor (0x410f08) and League::load (0x688e53) make the array with malloc 0x944e46; the class frees
         * it with free 0x9452ca (0x411159). */
        uint32_t fresh = season_sizes_game_malloc(4u * (uint32_t)p.n);
        if (!fresh) return;
        if (readable(arr)) season_sizes_game_free(arr);
        arr = fresh;
        wr32(g_mem, obj + COMP_STAGES, arr);
    }
    for (int i = 0; i < p.n; i++) wr32(g_mem, arr + 4u * (uint32_t)i, 0);
    wr32(g_mem, obj + COMP_STAGE_COUNT, (uint32_t)p.n);
    wr32(g_mem, obj + COMP_STAGE_LAST, 0xffffffffu);
    season_shape_title(obj, season, p.clubs);
    season_finals_form(obj, season, &p);
    fprintf(stderr, "recomp: aus finals: row %d (edition %d): a finals series of %d clubs in %d ties\n", season,
            (int16_t)rd16(g_mem, obj + COMP_YEAR), p.clubs, p.n);
}

/* No finals series (no time, or a tie that was not made): the top of the table is the champion. */
static void no_finals(uint32_t obj, const char *why)
{
    uint32_t top[TABLE_MAX];
    season_shape_title(obj, season_sizes_row_season(obj, "aus_nsl"), 0);
    season_finals_form(obj, season_sizes_row_season(obj, "aus_nsl"), NULL);
    int n = season_po_order(obj, top, TABLE_MAX);
    wr32(g_mem, obj + COMP_STAGE_COUNT, (uint32_t)((int32_t)rd32(g_mem, obj + COMP_STAGE_LAST) + 1));
    if (rt_unwinding || !n) return;
    uint32_t a[2] = {top[0], rd32(g_mem, obj + COMP_RECORD)};
    call_this(F_CHAMPIONS_RECORD, rd32(g_mem, STAFF_RECORDS), 2, a);
    fprintf(stderr, "recomp: aus finals: %d: no finals series (%s); %.40s, top of the table, is the champion\n",
            (int16_t)rd16(g_mem, obj + COMP_YEAR), why, club_name(top[0]));
}

/* AusNsl::advance_stage 0x411f70, thiscall, no argument. */
void o_00411f70(void);
RT_WRAP(00411f70, aus_nsl_advance)
{
    uint32_t obj = cpu.ecx;
    FinPlan p;
    if (!live(obj, &p)) {
        o_00411f70();
        return;
    }
    int next = (int32_t)rd32(g_mem, obj + COMP_STAGE_LAST) + 1;
    uint32_t club[TABLE_MAX];
    int n = season_po_order(obj, club, TABLE_MAX), win[FIN_TIES_MAX], lose[FIN_TIES_MAX];
    if (rt_unwinding) return;
    if (next < p.n) {
        if (n < p.clubs) {
            no_finals(obj, "fewer clubs than the finals series");
        } else if (next == 0 && season_po_days_to_change(obj) <= season_finals_days(&p, 0)) {
            no_finals(obj, "no days before the season change");     /* -1: no entry, no update day */
        } else if (!season_finals_results(obj, &p, next, 0, club, n, win, lose)) {
            if (!rt_unwinding) no_finals(obj, "a tie has no result");
        } else if (season_finals_build(obj, &p, next, 0, club, n, win, lose, SEASON_PO_NAME_PLAYOFF,
                                       "aus finals") < 0) {
            if (!rt_unwinding) no_finals(obj, "a tie was not made");
        }
    }
    if (rt_unwinding) return;
    rt_ret_stdcall(0, 0);
}

/* AusNsl::update_staff_records_for_status 0x411980, thiscall (club, code, stage, a4, a5, a6), ret 0x18: only the last
 * tie gives the title (the class gives it to code 1 of any stage after stage 0, 0x4119c2..0x411a22). */
void o_00411980(void);
RT_WRAP(00411980, aus_nsl_result)
{
    FinPlan p;
    int stage = g_mem[cpu.esp + 0xc];
    if (stage == STAGE_LEAGUE || !live(cpu.ecx, &p)) {
        o_00411980();
        return;
    }
    if (stage != p.n - 1) {
        rt_ret_stdcall(0, 6);
        return;
    }
    if ((int8_t)g_mem[cpu.esp + 8] == 1)
        fprintf(stderr, "recomp: aus finals: %d: %.40s win the grand final\n",
                (int16_t)rd16(g_mem, cpu.ecx + COMP_YEAR), club_name(rd32(g_mem, cpu.esp + 4)));
    o_00411980();
}

/* AusNsl::record_season_honours 0x411d90, thiscall, no argument: the winner and the loser of the last tie. */
void o_00411d90(void);
RT_WRAP(00411d90, aus_nsl_honours)
{
    uint32_t obj = cpu.ecx, win = 0, second = 0, top[TABLE_MAX];
    FinPlan p;
    /* The class's form: its grand final in stages[1] (also a game saved by an earlier build in a season of a plan). */
    if (!plan_season(obj, &p) || (int32_t)rd32(g_mem, obj + COMP_STAGE_COUNT) == CLASS_STAGES) {
        o_00411d90();
        return;
    }
    /* The last tie, or (no_finals) the table's top two. */
    if (!live(obj, &p) || !season_finals_final(obj, &p, 0, &win, &second)) {
        int n = season_po_order(obj, top, TABLE_MAX);
        if (rt_unwinding) return;
        win = n > 0 ? top[0] : 0;
        second = n > 1 ? top[1] : 0;
    }
    uint32_t table = rd32(g_mem, obj + COMP_TABLE);
    uint32_t a[5] = {obj, win, second, readable(table) ? rd32(g_mem, table) : 0, 0};
    Cpu saved = cpu;
    rt_callback(F_HISTORY, 5, a);
    if (rt_unwinding) return;
    cpu = saved;
    rt_ret_cdecl(0);
}

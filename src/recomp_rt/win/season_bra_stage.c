/* The stages of the Brazilian leagues after their table (0.7.4 slice 21). See season_bra_stage.h. */
#include "win.h"
#include "../rt_host.h"
#include "season_bra_stage.h"
#include "season_po_plan.h"
#include "season_po_shapes.h"
#include "season_playoffs.h"
#include "season_sizes.h"
#include "season_template.h"

#include <string.h>

#define F_NEW 0x00944cf1u               /* operator new, cdecl (size) */
#define F_LEAGUE_STAGE 0x0068b100u      /* League_Stage::League_Stage, thiscall, 22 arguments (season_po_shapes.c) */
#define F_CUP_STAGE 0x00522e00u         /* Cup_Stage::Cup_Stage, thiscall, 15 arguments */
#define F_SET_UP_ROUND 0x0051c800u      /* Cup::set_up_round, thiscall (round) */
#define F_SORT_TABLE 0x006827d0u
#define GAME_DATE 0x00ae2c90u
#define COMP_RECORD 4u
#define COMP_STAGES 0xcu
#define COMP_STAGE_LAST 0x30u
#define COMP_CLUBS 0x3eu
#define COMP_YEAR 0x40u
#define COMP_DATES 0xa9u
#define COMP_TEMPLATE 0xbau
#define STAGE_TYPE 0x43u                /* 1 Cup_Stage */
#define CUP_ENTRIES 0xa7u               /* 6 bytes a club: +0 the club, +5 the result (1 won its last tie) */
#define CUP_COMPLETE 0xb1u
#define DATE_SIZE 0x41u
#define ROUND_SIZE 0x68u
#define TIME_MIDWEEK 2                  /* season_sizes.c: the time byte of a midweek round */
#define SUNDAY 6
#define WEDNESDAY 2
#define FIRST_DAY 2
#define ROUNDS_MAX 16

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

static uint32_t call_this(uint32_t fn, uint32_t self, int nargs, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, nargs, args);
    if (!rt_unwinding) cpu = saved;
    return r;
}

static uint32_t new_object(uint32_t size)
{
    uint32_t a[1] = {size};
    Cpu saved = cpu;
    uint32_t r = rt_callback(F_NEW, 1, a);
    if (rt_unwinding) return 0;
    cpu = saved;
    return readable(r) ? r : 0;
}

int season_bra_room(uint32_t league, int slots)
{
    uint32_t arr = rd32(g_mem, league + COMP_STAGES);
    uint32_t have = readable(arr) && rt_is_block(arr) ? rt_block_size(arr) : 0;
    if (have >= 4u * (uint32_t)slots) return 1;
    uint32_t grown = season_sizes_game_malloc(4u * (uint32_t)slots);
    if (!grown) return 0;
    memset(g_mem + grown, 0, 4u * (size_t)slots);
    if (have) memcpy(g_mem + grown, g_mem + arr, have);
    wr32(g_mem, league + COMP_STAGES, grown);
    if (have) season_sizes_game_free(arr);
    return !rt_unwinding;
}

static void put_stage(uint32_t league, int index, uint32_t stage)
{
    wr32(g_mem, rd32(g_mem, league + COMP_STAGES) + 4u * (uint32_t)index, stage);
    wr32(g_mem, league + COMP_STAGE_LAST, (uint32_t)index);      /* only now: the save reads stages[0..+0x30] */
}

/* ---- The round of ties ---- */

uint32_t season_bra_ties(uint32_t league, int index, const uint32_t *club, int n, int round_id, int level, int draw_in,
                         int match_in, int leg_days)
{
    if (!readable(league) || n < 2 || n > BRA_TIE_CLUBS_MAX || n % 2 || !readable(rd32(g_mem, league + COMP_STAGES)))
        return 0;
    uint32_t year = (uint32_t)(int16_t)rd16(g_mem, league + COMP_YEAR);
    uint32_t table = season_sizes_game_malloc(ROUND_SIZE);
    if (!table) return 0;
    memset(g_mem + table, 0, ROUND_SIZE);
    /* The record of season_po_knockout_make_at (docs/research/2026-10-17-cup-round-record.md). */
    wr16(g_mem, table + 0x07, (uint16_t)round_id);
    wr16(g_mem, table + 0x0d, 0x200);               /* the fixed bracket: entrant i in tie i / 2, home first */
    wr16(g_mem, table + 0x0f, (uint16_t)(level & BRA_LEVEL_FLAGS ? level & 0xff : level == BRA_LEVEL_BETTER ? 0x804 : 3));
    g_mem[table + 0x17] = 6;
    wr16(g_mem, table + 0x18, (uint16_t)n);
    wr16(g_mem, table + 0x1a, (uint16_t)(n / 2));
    wr16(g_mem, table + 0x1c, (uint16_t)n);
    g_mem[table + 0x21] = 2;
    g_mem[table + 0x22] = (uint8_t)leg_days;
    season_playoffs_round_dates(table, 0, draw_in, match_in, 1, 0, year);
    uint32_t list = rt_unwinding ? 0 : season_sizes_game_malloc(4u * (uint32_t)n);
    uint32_t seeds = list ? season_sizes_game_malloc((uint32_t)n) : 0, stage = seeds ? new_object(0xb2) : 0;
    if (stage && !rt_unwinding) {
        for (int i = 0; i < n; i++) {
            wr32(g_mem, list + 4u * (uint32_t)i, club[i]);
            g_mem[seeds + (uint32_t)i] = (uint8_t)(i + 1);
        }
        uint32_t a[15] = {league, (uint32_t)n, list, 1, rd32(g_mem, league + COMP_RECORD), table, year, (uint32_t)index,
                          1, SEASON_PO_NAME_PLAYOFF, 0x14, 1, 0, 0, seeds};
        stage = call_this(F_CUP_STAGE, stage, 15, a);
    }
    season_sizes_game_free(list);
    season_sizes_game_free(seeds);
    season_sizes_game_free(table);
    if (rt_unwinding || !readable(stage)) return 0;
    wr32(g_mem, rd32(g_mem, league + COMP_STAGES) + 4u * (uint32_t)index, stage);
    uint32_t r0[1] = {0};
    call_this(F_SET_UP_ROUND, stage, 1, r0);
    if (rt_unwinding) return 0;
    put_stage(league, index, stage);
    return stage;
}

int season_bra_tie_winners(uint32_t stage, uint32_t *win, int max)
{
    if (!readable(stage) || g_mem[stage + STAGE_TYPE] != 1 || !g_mem[stage + CUP_COMPLETE]) return 0;
    uint32_t e = rd32(g_mem, stage + CUP_ENTRIES);
    int n = (int16_t)rd16(g_mem, stage + COMP_CLUBS), k = 0;
    for (int i = 0; readable(e) && i < n && i < BRA_TIE_CLUBS_MAX && k < max; i++)
        if (g_mem[e + 6u * (uint32_t)i + 5] == 1) win[k++] = rd32(g_mem, e + 6u * (uint32_t)i);
    return k;
}

/* ---- The group ---- */

/* The record of the class's template that a round copies: its last Sunday, else its last date. */
static uint32_t sunday_record(uint32_t league, int *sunday)
{
    uint32_t tmpl = rd32(g_mem, league + COMP_TEMPLATE);
    int have = (int16_t)rd16(g_mem, league + COMP_DATES), base = (int16_t)rd16(g_mem, league + COMP_YEAR);
    *sunday = 1;
    if (!readable(tmpl) || have < 1 || have > SEASON_TEMPLATE_MAX) return 0;
    for (int i = have - 1; i >= 0; i--) {
        uint32_t t = tmpl + (uint32_t)i * DATE_SIZE;
        int d = (int16_t)rd16(g_mem, t), y = base + (int16_t)rd16(g_mem, t + 2);
        if (d >= 0 && d < season_template_year_days(y) && season_template_weekday(y, d) == SUNDAY) return t;
    }
    *sunday = 0;
    return tmpl + (uint32_t)(have - 1) * DATE_SIZE;
}

/* The days from today of the rounds: Sundays and Wednesdays, the first at least FIRST_DAY days away. */
static void round_days(int rounds, int *day)
{
    int today = (int16_t)rd16(g_mem, GAME_DATE), ty = (int16_t)rd16(g_mem, GAME_DATE + 2), k = 0;
    for (int in = FIRST_DAY; k < rounds; in++) {
        int w = (season_template_weekday(ty, today) + in) % 7;
        if (w == SUNDAY || w == WEDNESDAY) day[k++] = in;
    }
}

int season_bra_group_days(uint32_t league, int n, int meetings)
{
    int rounds = season_po_group_rounds(n, meetings), day[ROUNDS_MAX], s;
    if (rounds < 1 || rounds > ROUNDS_MAX || !sunday_record(league, &s)) return -1;
    round_days(rounds, day);
    return day[rounds - 1];
}

uint32_t season_bra_group(uint32_t league, int index, const uint32_t *club, int n, int meetings)
{
    int rounds = season_po_group_rounds(n, meetings), day[ROUNDS_MAX], sunday;
    if (!readable(league) || n < 2 || n > SEASON_PO_GROUP_MAX || meetings < 1 || meetings > 2 || rounds < 1 ||
        rounds > ROUNDS_MAX || !readable(rd32(g_mem, league + COMP_STAGES)))
        return 0;
    uint32_t from = sunday_record(league, &sunday);
    if (!from) return 0;
    round_days(rounds, day);
    int base = (int16_t)rd16(g_mem, league + COMP_YEAR);
    int today = (int16_t)rd16(g_mem, GAME_DATE), ty = (int16_t)rd16(g_mem, GAME_DATE + 2);
    int now = season_template_day(base, ty - base, today);
    uint32_t tmpl = season_sizes_game_malloc((uint32_t)rounds * DATE_SIZE);
    if (!tmpl) return 0;
    for (int r = 0; r < rounds; r++) {
        uint32_t t = tmpl + (uint32_t)r * DATE_SIZE;
        int y, d;
        memcpy(g_mem + t, g_mem + from, DATE_SIZE);
        season_template_split(base, now + day[r], &y, &d);
        wr16(g_mem, t, (uint16_t)d);
        wr16(g_mem, t + 2, (uint16_t)y);
        if (!sunday || season_template_weekday(base + y, d) != SUNDAY) {
            /* A midweek round, as season_sizes.c writes a new midweek date. */
            g_mem[t + 4] = TIME_MIDWEEK;
            wr32(g_mem, t + 5, 0);
            g_mem[t + 9] = g_mem[t + 0xa] = g_mem[t + 0xb] = 0xff;
        }
    }
    uint32_t list = season_sizes_game_malloc(4u * (uint32_t)n), places = list ? season_sizes_game_malloc(4) : 0;
    uint32_t stage = places ? new_object(0xee) : 0;
    if (stage && !rt_unwinding) {
        for (int k = 0; k < n; k++) wr32(g_mem, list + 4u * (uint32_t)k, club[k]);
        g_mem[places] = 1;
        /* The arguments of season_po_group_make_at. */
        uint32_t a[22] = {league, (uint32_t)n, list, (uint32_t)meetings, rd32(g_mem, league + COMP_RECORD), tmpl,
                          (uint32_t)rounds, g_mem[league + 0xc2u], g_mem[league + 0xc3u], g_mem[league + 0xc4u],
                          league + 0xc5u, places, (uint32_t)base, (uint32_t)index, SEASON_PO_NAME_PLAYOFF, 0x14, 1, 0,
                          0x22, 0xffffffffu, 0, 2};
        stage = call_this(F_LEAGUE_STAGE, stage, 22, a);
    }
    season_sizes_game_free(tmpl);
    season_sizes_game_free(places);
    season_sizes_game_free(list);
    if (rt_unwinding || !readable(stage)) return 0;
    uint32_t z[1] = {0};
    call_this(F_SORT_TABLE, stage, 1, z);
    if (rt_unwinding) return 0;
    put_stage(league, index, stage);
    return stage;
}

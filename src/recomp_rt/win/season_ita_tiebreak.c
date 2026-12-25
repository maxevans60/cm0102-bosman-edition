/* Serie A's tie-break play-off from 2022/23 (0.7.4 slice 9, item P17; season_ita_rules.h ita_serie_a_tiebreak_form).
 * */
#include "win.h"
#include "../rt_host.h"
#include "season.h"
#include "season_change.h"
#include "season_ita_rules.h"
#include "season_shape.h"
#include "season_sizes.h"
#include "season_sizes_ita.h"
#include "season_uefa.h"

#include <stdio.h>
#include <string.h>

#define RET_TIEBREAK 0x00641cc4u        /* the return address of create_schedule's call in 0x641a70 */
#define CALL_ARGS 0x10u                 /* create_schedule's arguments (ret 0x10) */
#define LIST_AT 0x34u                   /* the caller's list of clubs (0x641bcc, 0x641bf2) */
#define COUNT_AT 0x14u                  /* the caller's count of listed clubs (0x641bc4, 0x641c7c) */
#define COMP_TABLE 0xb1u
#define COMP_TIES 0xeeu                 /* s8: the ties (0x641c8a) */
#define COMP_RECORD 4u
#define COMP_YEAR 0x40u
#define COMP_STAGES 0xcu
#define COMP_STAGE_COUNT 0x2cu
#define COMP_STAGE_NOW 0x30u
#define F_NEW 0x00944cf1u
#define F_CUP_STAGE 0x00522e00u         /* Cup_Stage::Cup_Stage, thiscall, 15 arguments */
#define F_SET_UP_ROUND 0x0051c800u      /* Cup::set_up_round, thiscall (round) */
#define ROUND_CLUBS 0x18u
#define ROUND_TIES_AT 0x1au
#define ROUND_NEW 0x1cu
#define ROUND_FIRST 0x0du
#define ROUND_DECIDE 0x0fu
#define ROUND_VENUE 0x13u
#define ROUND_LEGS 0x21u
#define FIRST_RULES 0x0083u             /* golden goal, extra time, penalties (2026-10-17-cup-round-record.md, 2) */

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

/* The relegation ties of a season that has the title tie too (season_ita_tiebreak_schedule to the wrap of 0x641a70, one
 * call). */
static struct {
    uint32_t obj;
    int clubs;
    uint32_t club[6];
} second;

static void round_form(uint32_t table, const ItaTiebreakForm *f)
{
    g_mem[table + ROUND_LEGS] = (uint8_t)f->legs;
    wr16(g_mem, table + ROUND_FIRST, (uint16_t)((rd16(g_mem, table + ROUND_FIRST) & ~FIRST_RULES) | f->first));
    wr16(g_mem, table + ROUND_DECIDE, (uint16_t)f->decide);
    wr32(g_mem, table + ROUND_VENUE, f->venue);
}

void season_ita_tiebreak_schedule(uint32_t obj, int stage, uint32_t count_at)
{
    if (stage != 0 || !season_changing_rules() || season_change_is_creating() || !readable(obj)) return;
    const char *file = season_change_file(obj);
    uint32_t table = cpu.eax, frame = cpu.esp;
    if (!file || strcmp(file, "ita_ser_a") || !readable(table) || !readable(count_at) ||
        (int16_t)rd16(g_mem, count_at) != 1 || rd32(g_mem, frame - CALL_ARGS - 4) != RET_TIEBREAK)
        return;
    int season = season_sizes_row_season(obj, file);
    int listed = (int32_t)rd32(g_mem, frame + COUNT_AT), ties = (int8_t)g_mem[obj + COMP_TIES];
    uint32_t rows = rd32(g_mem, obj + COMP_TABLE);
    if (ties < 1 || listed != 2 * ties || ties > 4 || !readable(rows)) return;
    /* The title tie: the first listed club is the table's first row. */
    int title = rd32(g_mem, frame + LIST_AT) == rd32(g_mem, rows);
    ItaTiebreakForm f;
    if (!ita_serie_a_tiebreak_form(season, title, &f)) return;
    round_form(table, &f);
    if (title && ties > 1 && ita_serie_a_tiebreak_split(season)) {
        /* Two forms in one season: this stage keeps the title tie, and the wrap of 0x641a70 below makes a second
         * stage of the relegation ties. */
        second.obj = obj;
        second.clubs = listed - 2;
        for (int i = 0; i < second.clubs; i++) second.club[i] = rd32(g_mem, frame + LIST_AT + 8u + 4u * (uint32_t)i);
        wr16(g_mem, table + ROUND_CLUBS, 2);
        wr16(g_mem, table + ROUND_TIES_AT, 1);
        wr16(g_mem, table + ROUND_NEW, 2);
        cpu.ebp = 2;
        ties = 1;
    }
    if (f.lower_home_first)
        for (int t = 0; t < ties; t++) {
            uint32_t a = frame + LIST_AT + 8u * (uint32_t)t, hi = rd32(g_mem, a);
            wr32(g_mem, a, rd32(g_mem, a + 4));
            wr32(g_mem, a + 4, hi);
        }
    season_shape_tiebreak(obj, season);
    fprintf(stderr, "recomp: ita tie-break: ita_ser_a %d: %d listed, %d tie%s%s, %s, penalties after 90 minutes\n", season,
            listed, ties, ties > 1 ? "s" : "", title ? " (the title)" : "",
            f.legs == 2 ? "two legs, the club ahead at home second" : f.venue ? "one match, a neutral ground"
                                                                             : "one match at the club ahead");
}

/* ---- The title tie and a relegation tie in one season (2023/24 on) ---- */

static uint32_t call_game(uint32_t fn, uint32_t self, int nargs, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, nargs, args);
    if (!rt_unwinding) cpu = saved;
    return r;
}

/* The second stage. */
static void second_stage(uint32_t obj)
{
    int ties = second.clubs / 2, all = (int8_t)g_mem[obj + COMP_TIES];
    ItaTiebreakForm f;
    int season = season_sizes_row_season(obj, "ita_ser_a");
    if (!ita_serie_a_tiebreak_form(season, 0, &f)) return;
    uint32_t outs = season_sizes_game_malloc(8), list = rt_unwinding ? 0 : season_sizes_game_malloc(4u * (uint32_t)second.clubs);
    uint32_t grown = rt_unwinding ? 0 : season_sizes_game_malloc(8);
    if (rt_unwinding || !outs || !list || !grown) return;
    g_mem[obj + COMP_TIES] = (uint8_t)ties;
    uint32_t sa[4] = {0, outs, outs + 4, 0};
    uint32_t table = call_game(rd32(g_mem, rd32(g_mem, obj) + 0x3c), obj, 4, sa);
    if (rt_unwinding) return;
    g_mem[obj + COMP_TIES] = (uint8_t)all;
    uint32_t sz[1] = {0xb2};
    uint32_t stage = readable(table) && (int16_t)rd16(g_mem, outs) == 1 ? call_game(F_NEW, obj, 1, sz) : 0;
    if (rt_unwinding) return;
    if (readable(stage)) {
        round_form(table, &f);
        for (int t = 0; t < ties; t++) {
            wr32(g_mem, list + 8u * (uint32_t)t, second.club[2 * t + f.lower_home_first]);
            wr32(g_mem, list + 8u * (uint32_t)t + 4u, second.club[2 * t + !f.lower_home_first]);
        }
        uint32_t ca[15] = {obj, (uint32_t)second.clubs, list, 1, rd32(g_mem, obj + COMP_RECORD), table,
                           (uint32_t)(int16_t)rd16(g_mem, obj + COMP_YEAR), 1, 1, rd32(g_mem, outs + 4), 0x14, 0, 0, 0, 0};
        call_game(F_CUP_STAGE, stage, 15, ca);
        if (rt_unwinding) return;
        uint32_t arr = rd32(g_mem, obj + COMP_STAGES);
        wr32(g_mem, grown, rd32(g_mem, arr));
        wr32(g_mem, grown + 4, stage);
        wr32(g_mem, obj + COMP_STAGES, grown);
        season_sizes_game_free(arr);
        if (rt_unwinding) return;
        wr32(g_mem, obj + COMP_STAGE_COUNT, 2);
        wr32(g_mem, obj + COMP_STAGE_NOW, 1);
        uint32_t r0[1] = {0};
        call_game(F_SET_UP_ROUND, stage, 1, r0);
        if (rt_unwinding) return;
        fprintf(stderr, "recomp: ita tie-break: ita_ser_a %d: a second stage of %d relegation tie%s, two legs, the club "
                "ahead at home second\n", season, ties, ties > 1 ? "s" : "");
    } else {
        fprintf(stderr, "recomp: ita tie-break: ita_ser_a %d: no second stage (rounds %d)\n", season,
                (int16_t)rd16(g_mem, outs));
        season_sizes_game_free(grown);
        if (rt_unwinding) return;
    }
    if (readable(table)) season_sizes_game_free(table);
    if (!rt_unwinding) season_sizes_game_free(list);
    if (!rt_unwinding) season_sizes_game_free(outs);
}

/* ItaSerA::create_tiebreak_playoffs, thiscall () ret 0. */
void o_00641a70(void);
RT_WRAP(00641a70, ita_create_tiebreak)
{
    uint32_t obj = cpu.ecx;
    second.obj = 0;
    o_00641a70();
    if (rt_unwinding || second.obj != obj || (int32_t)rd32(g_mem, obj + COMP_STAGE_NOW) != 0) return;
    second.obj = 0;
    uint32_t arr = rd32(g_mem, obj + COMP_STAGES);
    Cpu saved = cpu;
    if (readable(arr) && readable(rd32(g_mem, arr))) second_stage(obj);
    if (!rt_unwinding) cpu = saved;
}

/* ---- From 2026/27: no tie-break of a UEFA club competition finalist (season_ita_rules.h ita_serie_a_final_zone) ---- */

#define KEY_CL 0x9cf6e8u                /* record index of the Champions League (season_uefa.c) */
#define KEY_UC 0x9cf6f0u                /* record index of the UEFA Cup (season_uefa.c) */
#define COMP_OBJECTS 0xadadfcu
#define COMP_SLOTS 0xadadf8u
#define STAGE_TYPE 0x43u                /* 1 a Cup_Stage, 2 a League_Stage (0x5230e0, 0x68b4f0) */
#define CUP_CLUBS 0x3eu
#define CUP_ROUND_COUNT 0x3cu
#define CUP_ROUNDS 0xa3u
#define CUP_LIST 0xa7u                  /* 6 bytes a slot: +0 the club */
#define CUP_TIES 0xadu                  /* one block of ties per round, 0x35 bytes a tie: +0 and +2 the slots */
#define ROUND_SIZE 0x68u
#define ROUND_TIES 0x1au
#define TIE_BUILT 0x34u

static uint32_t key_object(uint32_t key)
{
    int32_t id = (int32_t)rd32(g_mem, key), slots = (int32_t)rd32(g_mem, COMP_SLOTS);
    uint32_t objects = rd32(g_mem, COMP_OBJECTS);
    if (id < 0 || id >= slots || !readable(objects)) return 0;
    uint32_t obj = rd32(g_mem, objects + 4u * (uint32_t)id);
    return readable(obj) ? obj : 0;
}

/* 1 when club is a side of the drawn final (the last round, of one tie) of a knockout stage of obj. */
static int in_final(uint32_t obj, uint32_t club)
{
    int count = (int32_t)rd32(g_mem, obj + COMP_STAGE_COUNT), now = (int32_t)rd32(g_mem, obj + COMP_STAGE_NOW);
    uint32_t arr = rd32(g_mem, obj + COMP_STAGES);
    for (int i = 0; readable(arr) && i <= now && i < count && i < 16; i++) {
        uint32_t st = rd32(g_mem, arr + 4u * (uint32_t)i);
        if (!readable(st) || g_mem[st + STAGE_TYPE] != 1) continue;
        int nr = (int16_t)rd16(g_mem, st + CUP_ROUND_COUNT), clubs = (int16_t)rd16(g_mem, st + CUP_CLUBS);
        uint32_t rounds = rd32(g_mem, st + CUP_ROUNDS), ties = rd32(g_mem, st + CUP_TIES), list = rd32(g_mem, st + CUP_LIST);
        if (nr < 1 || nr > 16 || !readable(rounds) || !readable(ties) || !readable(list)) continue;
        if ((int16_t)rd16(g_mem, rounds + (uint32_t)(nr - 1) * ROUND_SIZE + ROUND_TIES) != 1) continue;
        uint32_t tie = rd32(g_mem, ties + 4u * (uint32_t)(nr - 1));
        if (!readable(tie) || !g_mem[tie + TIE_BUILT]) continue;
        for (int side = 0; side < 2; side++) {
            int slot = (int16_t)rd16(g_mem, tie + 2u * (uint32_t)side);
            if (slot >= 0 && slot < clubs && rd32(g_mem, list + 6u * (uint32_t)slot) == club) return 1;
        }
    }
    return 0;
}

int season_ita_uefa_finalist(uint32_t club)
{
    if (!readable(club)) return 0;
    uint32_t objs[3] = {key_object(KEY_CL), key_object(KEY_UC), season_uefa_ecl_object()};
    for (int i = 0; i < 3; i++)
        if (objs[i] && in_final(objs[i], club)) return 1;
    return 0;
}

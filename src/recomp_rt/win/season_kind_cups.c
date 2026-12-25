/* Rule kind "cups" of the season change (season_change.h): the round formats of the domestic cups by season (0.6.0
 * slice 21, docs/research/2026-10-17-cup-round-record.md). */
#include "win.h"
#include "season.h"
#include "season_change.h"
#include "season_cups.h"
#include "season_cup_engine.h"
#include "season_names.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void season_calendar_move_cup_dates(uint32_t self, uint32_t count_at);      /* season_calendar_move_game.c */

#define CUP_ROUND_COUNT 0x3cu       /* s16 */
#define CUP_YEAR 0x40u              /* s16 season year */
#define CUP_ROUND_TABLE 0xa3u       /* pointer to the rounds */
#define ROUND_SIZE 0x68u
#define ROUND_FIRST 0x0du           /* u16 */
#define ROUND_DECIDING 0x0fu        /* u16 */
#define ROUND_REPLAYS 0x20u
#define ROUND_LEGS 0x21u
#define ROUND_DAYS 0x22u

static int logging(void)
{
    const char *v = getenv("RECOMP_SEASON_CHANGE_LOG");
    return v && *v;
}

/* Test switch: RECOMP_CUPS=off leaves the cups as the original makes them (to find out whether a fault of a run
 * comes from this kind). */
static int cups_off(void)
{
    const char *v = getenv("RECOMP_CUPS");
    return v && !strcmp(v, "off");
}

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

/* Writes the format of the row to a table of n rounds. */
static int apply_row(uint32_t table, int n, const SeasonCupRow *row)
{
    if (n != row->rounds || !readable(table) || !readable(table + (uint32_t)n * ROUND_SIZE)) return -1;
    int changed = 0;
    for (int i = 0; i < n; i++) {
        uint32_t at = table + (uint32_t)i * ROUND_SIZE;
        SeasonCupRound r = {(uint16_t)rd16(g_mem, at + ROUND_FIRST), (uint16_t)rd16(g_mem, at + ROUND_DECIDING),
                            g_mem[at + ROUND_REPLAYS], g_mem[at + ROUND_LEGS], g_mem[at + ROUND_DAYS]};
        if (!season_cups_apply(row->types[i], &r)) continue;
        wr16(g_mem, at + ROUND_FIRST, r.first);
        wr16(g_mem, at + ROUND_DECIDING, r.deciding);
        g_mem[at + ROUND_REPLAYS] = r.replays;
        g_mem[at + ROUND_LEGS] = r.legs;
        g_mem[at + ROUND_DAYS] = r.days;
        changed++;
    }
    return changed;
}

/* The season whose format a cup takes (module comment). */
static int cup_season(uint32_t cup)
{
    return season_rule_year((int16_t)rd16(g_mem, cup + CUP_YEAR));
}

/* After create_round_table of a cup. */
static void table_made_stage(uint32_t self, uint32_t stage, uint32_t count_ptr, uint32_t want)
{
    if (stage != want || !season_code_on() || cups_off() || !readable(count_ptr)) return;
    const char *file = season_change_file(self);
    int season = cup_season(self);
    const SeasonCupRow *row = season_cup_engine_lookup(file, season);
    /* 0.7.4 slice 23: a season with no phases after one with phases (a Cup class) */
    if (want == 0xffu && count_ptr == self + CUP_ROUND_COUNT && !season_cup_engine_groups_row(row)) {
        season_cup_phases_end(self);
        if (rt_unwinding) return;
    }
    if (!row) return;
    /* 0.7.4 slice 5: an engine row holds the whole knockout of the season (season_cup_engine.c). */
    if (season_cup_engine_row(row)) {
        int built = want == 0xffu && season_cup_engine_table(self, count_ptr, row);
        if (logging())
            fprintf(stderr, "recomp: cups: %s (0x%x) season %d, engine row %d: %s\n", file, self, season, row->season,
                    built ? "table built" : want == 0xffu ? "not built" : "the class's knockout table");
        return;
    }
    int changed = apply_row(cpu.eax, (int16_t)rd16(g_mem, count_ptr), row);
    if (logging())
        fprintf(stderr, "recomp: cups: %s (0x%x) season %d, row %d: %s %d\n", file, self, season, row->season,
                changed < 0 ? "not applied, another round count, rounds" : "rounds changed", changed < 0 ? 0 : changed);
}

static void table_made(uint32_t self, uint32_t stage, uint32_t count_ptr)
{
    table_made_stage(self, stage, count_ptr, 0xffu);
}

/* 0.7.4 slice 24: the same for a class whose create_round_table another file wraps (SpaSuper 0x858960, wrapped in
 * season_super_cups.c for the four-club seasons). */
void season_kind_cups_table(uint32_t self, uint32_t stage, uint32_t count_ptr)
{
    table_made(self, stage, count_ptr);
}

/* The news of a row: with changing rules on, the cup that starts the season of a row says so. */
static void cups_after(const SeasonChange *c)
{
    if (!c->started || cups_off()) return;
    const SeasonCupRow *row = season_cup_engine_lookup(c->file, c->season);
    if (!row || row->season != c->season) return;
    /* ItaCup and HolCup are League classes: their knockout stage is made later in the season (slice 21b). */
    int league_cup = !strcmp(c->file, "ita_cup") || !strcmp(c->file, "hol_cup") ||
                     !strcmp(c->file, "wel_lge_cup") || !strcmp(c->file, "kor_league_cup");
    if (league_cup) {
        /* 0.7.4 slice 24: an engine row of the two classes that build at the season start, not applied: no sentence. */
        if (season_cup_engine_row(row) && (!strcmp(c->file, "wel_lge_cup") || !strcmp(c->file, "kor_league_cup")) &&
            (int16_t)rd16(g_mem, c->comp + 0x3eu) != 0)
            return;
    } else if (season_cup_engine_groups_row(row)) {
        if (!season_cup_phases_owns(c->comp)) return;
    } else if ((int16_t)rd16(g_mem, c->comp + CUP_ROUND_COUNT) != row->rounds) return;
    if (*row->sentence) season_change_news("%s", row->sentence);     /* none: the row changes the dates alone */
}

const SeasonRuleKind season_kind_cups = {"cups", NULL, NULL, NULL, NULL, NULL, cups_after};

/* create_round_table of the cup classes that have a row in the cups table (thiscall: this, char stage, short
 * *round_count, short *first_id, int *out; ret 0x10). */
void o_0056f320(void);
RT_WRAP(0056f320, cups_eng_fa_cup)
{
    uint32_t self = cpu.ecx, stage = rt_arg(0) & 0xffu, count = rt_arg(1);
    o_0056f320();
    if (!rt_unwinding) table_made(self, stage, count);
}

void o_0056c570(void);
RT_WRAP(0056c570, cups_eng_cc_cup)
{
    uint32_t self = cpu.ecx, stage = rt_arg(0) & 0xffu, count = rt_arg(1);
    o_0056c570();
    if (!rt_unwinding) table_made(self, stage, count);
    if (!rt_unwinding) season_cup_groups_table(self, stage, count);     /* slice 21c: a group stage */
}

void o_00570ec0(void);
RT_WRAP(00570ec0, cups_eng_fa_trophy)
{
    uint32_t self = cpu.ecx, stage = rt_arg(0) & 0xffu, count = rt_arg(1);
    o_00570ec0();
    if (!rt_unwinding) table_made(self, stage, count);
}

void o_007ed5d0(void);
RT_WRAP(007ed5d0, cups_sco_fa_cup)
{
    uint32_t self = cpu.ecx, stage = rt_arg(0) & 0xffu, count = rt_arg(1);
    o_007ed5d0();
    if (!rt_unwinding) table_made(self, stage, count);
}

void o_0041d310(void);
RT_WRAP(0041d310, cups_bel_fa_cup)
{
    uint32_t self = cpu.ecx, stage = rt_arg(0) & 0xffu, count = rt_arg(1);
    o_0041d310();
    if (!rt_unwinding) table_made(self, stage, count);
}

void o_005ba3f0(void);
RT_WRAP(005ba3f0, cups_fra_cup)
{
    uint32_t self = cpu.ecx, stage = rt_arg(0) & 0xffu, count = rt_arg(1);
    o_005ba3f0();
    if (!rt_unwinding) table_made(self, stage, count);
}

void o_005bcc40(void);
RT_WRAP(005bcc40, cups_fra_lge_cup)
{
    uint32_t self = cpu.ecx, stage = rt_arg(0) & 0xffu, count = rt_arg(1);
    o_005bcc40();
    if (!rt_unwinding) table_made(self, stage, count);
}

void o_0078f2e0(void);
RT_WRAP(0078f2e0, cups_nor_cup)
{
    uint32_t self = cpu.ecx, stage = rt_arg(0) & 0xffu, count = rt_arg(1);
    o_0078f2e0();
    if (!rt_unwinding) table_made(self, stage, count);
}

/* Slice 21b: the Spanish, Turkish and Russian cups (create_round_table, slot +0x3c, stage 0xff from set_up_rounds. */
void o_0084d220(void);
RT_WRAP(0084d220, cups_spa_cup)
{
    uint32_t self = cpu.ecx, stage = rt_arg(0) & 0xffu, count = rt_arg(1);
    o_0084d220();
    if (!rt_unwinding) table_made(self, stage, count);
}

void o_008fc670(void);
RT_WRAP(008fc670, cups_tur_cup)
{
    uint32_t self = cpu.ecx, stage = rt_arg(0) & 0xffu, count = rt_arg(1);
    o_008fc670();
    if (!rt_unwinding) table_made(self, stage, count);
    if (!rt_unwinding) season_cup_groups_table(self, stage, count);     /* slice 21c: a group stage */
}

void o_007e9530(void);
RT_WRAP(007e9530, cups_rus_cup)
{
    uint32_t self = cpu.ecx, stage = rt_arg(0) & 0xffu, count = rt_arg(1);
    o_007e9530();
    if (!rt_unwinding) table_made(self, stage, count);
    if (!rt_unwinding) season_cup_groups_table(self, stage, count);     /* slice 21c: a group stage */
}

/* 0.7.4 slice 23: the Danish Cup, the Emperor's Cup and the J.League Cup (create_round_table, slot +0x3c, stage 0xff
 * from set_up_rounds. */
void o_00550c70(void);
RT_WRAP(00550c70, cups_den_cup)
{
    uint32_t self = cpu.ecx, stage = rt_arg(0) & 0xffu, count = rt_arg(1);
    o_00550c70();
    if (!rt_unwinding) table_made(self, stage, count);
}

void o_00661ff0(void);
RT_WRAP(00661ff0, cups_jap_emp_cup)
{
    uint32_t self = cpu.ecx, stage = rt_arg(0) & 0xffu, count = rt_arg(1);
    o_00661ff0();
    if (!rt_unwinding) table_made(self, stage, count);
}

void o_00665640(void);
RT_WRAP(00665640, cups_jap_j_cup)
{
    uint32_t self = cpu.ecx, stage = rt_arg(0) & 0xffu, count = rt_arg(1);
    o_00665640();
    if (!rt_unwinding) table_made(self, stage, count);
    if (!rt_unwinding) season_calendar_move_cup_dates(self, count);    /* 0.7.4 slice 22: the short season of 2026 */
}

/* 0.7.4 slice 24. */
void o_0078a870(void);
RT_WRAP(0078a870, cups_nir_cup)
{
    uint32_t self = cpu.ecx, stage = rt_arg(0) & 0xffu, count = rt_arg(1);
    o_0078a870();
    if (!rt_unwinding) table_made(self, stage, count);
}

void o_007ca7a0(void);
RT_WRAP(007ca7a0, cups_pol_lge_cup)
{
    uint32_t self = cpu.ecx, stage = rt_arg(0) & 0xffu, count = rt_arg(1);
    o_007ca7a0();
    if (!rt_unwinding) table_made(self, stage, count);
}

void o_00592510(void);
RT_WRAP(00592510, cups_fin_cup)
{
    uint32_t self = cpu.ecx, stage = rt_arg(0) & 0xffu, count = rt_arg(1);
    o_00592510();
    if (!rt_unwinding) table_made(self, stage, count);
}

void o_007ecc40(void);
RT_WRAP(007ecc40, cups_sco_chal_cup)
{
    uint32_t self = cpu.ecx, stage = rt_arg(0) & 0xffu, count = rt_arg(1);
    o_007ecc40();
    if (!rt_unwinding) table_made(self, stage, count);
}

/* 0.8.3 G7 (issue 142): the Cup classes of the R8 cup research (docs/research/r8-083). create_round_table is slot
 * +0x3c of each vtable and returns no table for a stage other than 0xff (the cmp al, 0xff after the prologue). */
void o_007cdc40(void);
RT_WRAP(007cdc40, cups_por_cup)
{
    uint32_t self = cpu.ecx, stage = rt_arg(0) & 0xffu, count = rt_arg(1);
    o_007cdc40();
    if (!rt_unwinding) table_made(self, stage, count);
}

void o_009246e0(void);
RT_WRAP(009246e0, cups_wel_cup)
{
    uint32_t self = cpu.ecx, stage = rt_arg(0) & 0xffu, count = rt_arg(1);
    o_009246e0();
    if (!rt_unwinding) table_made(self, stage, count);
}

void o_0066a720(void);
RT_WRAP(0066a720, cups_kor_fa_cup)
{
    uint32_t self = cpu.ecx, stage = rt_arg(0) & 0xffu, count = rt_arg(1);
    o_0066a720();
    if (!rt_unwinding) table_made(self, stage, count);
}

void o_0090b170(void);
RT_WRAP(0090b170, cups_usa_open_cup)
{
    uint32_t self = cpu.ecx, stage = rt_arg(0) & 0xffu, count = rt_arg(1);
    o_0090b170();
    if (!rt_unwinding) table_made(self, stage, count);
}

void o_007c8040(void);
RT_WRAP(007c8040, cups_pol_cup)
{
    uint32_t self = cpu.ecx, stage = rt_arg(0) & 0xffu, count = rt_arg(1);
    o_007c8040();
    if (!rt_unwinding) table_made(self, stage, count);
}

void o_00427700(void);
RT_WRAP(00427700, cups_bra_cup)
{
    uint32_t self = cpu.ecx, stage = rt_arg(0) & 0xffu, count = rt_arg(1);
    o_00427700();
    if (!rt_unwinding) table_made(self, stage, count);
}

void o_00517740(void);
RT_WRAP(00517740, cups_cro_cup)
{
    uint32_t self = cpu.ecx, stage = rt_arg(0) & 0xffu, count = rt_arg(1);
    o_00517740();
    if (!rt_unwinding) table_made(self, stage, count);
}

void o_0063ec50(void);
RT_WRAP(0063ec50, cups_ita_cup)
{
    uint32_t self = cpu.ecx, stage = rt_arg(0) & 0xffu, count = rt_arg(1), first = rt_arg(2), out = rt_arg(3);
    o_0063ec50();
    if (!rt_unwinding) table_made_stage(self, stage, count, 7u);
    if (!rt_unwinding) season_cup_engine_schedule(self, stage, count, first, out);  /* 0.7.4 slice 5 */
}

void o_005f36e0(void);
RT_WRAP(005f36e0, cups_hol_cup)
{
    uint32_t self = cpu.ecx, stage = rt_arg(0) & 0xffu, count = rt_arg(1), first = rt_arg(2), out = rt_arg(3);
    o_005f36e0();
    if (!rt_unwinding) table_made_stage(self, stage, count, 0x13u);
    if (!rt_unwinding) season_cup_engine_schedule(self, stage, count, first, out);  /* 0.7.4 slice 5 */
}

/* ---- The Russian Cup's new edition after a late final. */
#define RUS_CUP_VTABLE 0x0096f124u
#define COMP_YEAR_AT 0x40u

static int leap(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }

static uint32_t call_vfunc(uint32_t self, uint32_t slot)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(rd32(g_mem, rd32(g_mem, self) + slot), 0, NULL);
    if (!rt_unwinding) cpu = saved;
    return r;
}

void o_007e9ec0(void);
RT_WRAP(007e9ec0, rus_cup_late_final)
{
    uint32_t self = cpu.ecx, date = rt_arg(0), flag = rt_arg(1);
    o_007e9ec0();
    if (rt_unwinding || !flag || !season_game_changes() || !readable(self) || !readable(date)) return;
    if (rd32(g_mem, self) != RUS_CUP_VTABLE) return;
    int day = (int16_t)rd16(g_mem, date), year = (int16_t)rd16(g_mem, date + 2);
    int june1 = 151 + leap(year), first_draw = 173 + leap(year);     /* day of the year from 0: 1 June, 23 June */
    if (day <= june1 || day >= first_draw || (int16_t)rd16(g_mem, self + COMP_YEAR_AT) >= year) return;
    uint32_t eax = cpu.eax;
    if (!(call_vfunc(self, 0xc) & 0xffu) || rt_unwinding) return;
    int before = (int16_t)rd16(g_mem, self + COMP_YEAR_AT);
    call_vfunc(self, 8);
    if (rt_unwinding) return;
    cpu.eax = eax;
    fprintf(stderr, "recomp: cups: rus_cup %d complete after 1 June: edition %d starts on day %d of %d\n", before,
            (int16_t)rd16(g_mem, self + COMP_YEAR_AT), day, year);
}

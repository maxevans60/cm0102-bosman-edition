/* The AFC Champions League in its groups-first form. */
#include "win.h"
#include "season.h"
#include "season_change.h"
#include "season_club_chain_game.h"
#include "season_mls.h"
#include "season_rules.h"
#include "season_club_editions.h"
#include "season_comps.h"
#include "season_uefa_days.h"
#include "season_shape.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FILE_NAME "asia_club_champ"
#define YEAR_AT 0x40u
#define STAGE_NOW 0x30u
#define VTABLE 0x9674d4u
#define TEAMS 0x3eu
#define TEAM_LIST 0xa7u
#define ROUND_COUNT 0x3cu
#define ROUND_SIZE 0x68u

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
    uint32_t p = call_cdecl(0x944e46u, 1, a);
    if (!rt_unwinding && p) memset(g_mem + p, 0, size);
    return rt_unwinding ? 0 : p;
}

static void game_free(uint32_t p)
{
    uint32_t a[1] = {p};
    if (p) call_cdecl(0x9452cau, 1, a);
}

static int is_acl(uint32_t obj) { return readable(obj) && !strcmp(season_change_file(obj), FILE_NAME); }

static int chain_on(void)
{
    return season_code_on() && season_rules_count() && (season_start_year() != SEASON_FIRST_YEAR || season_changing_rules());
}

static const SeasonChain *chain(uint32_t obj) { return is_acl(obj) ? season_chain_for(obj, FILE_NAME) : NULL; }

static const SeasonChain *playing(uint32_t obj) { return is_acl(obj) ? season_chain_playing(obj, FILE_NAME) : NULL; }

static int has_holder(const SeasonChain *c)
{
    for (int ph = 0; ph < c->phases; ph++)
        for (int i = 0; i < c->step[ph][0].srcs; i++)
            if (c->step[ph][0].src[i].kind == 'H') return 1;
    return 0;
}

/* The club list of a chain (season_chain_fill_afc), into list (made when 0). Returns the count, 0 on failure. */
static int team_list(uint32_t obj, const SeasonChain *c, uint32_t list)
{
    uint32_t out[CHAIN_CLUBS], holder = 0;
    int y = season_chain_year(obj), want = season_chain_list(c);
    if (want < 2) return 0;
    if (has_holder(c)) season_chain_outside(obj, 'H', &holder, 1);
    int filled = season_chain_fill_afc(obj, c, y, holder, out, want);
    if (rt_unwinding || !filled) return 0;
    uint32_t to = list ? list : game_malloc(6u * (uint32_t)want);
    if (!to) return 0;
    for (int i = 0; i < want; i++) wr32(g_mem, to + 6u * (uint32_t)i, out[i]);   /* +4 and +5 stay 0 (0x40b620) */
    /* The old list is not freed here: start_new_season frees it before (0x40b700), and build_team_table makes a new
     * one without a free, as the original does. */
    wr32(g_mem, obj + TEAM_LIST, to);
    wr16(g_mem, obj + TEAMS, (uint16_t)want);
    fprintf(stderr, "recomp: asian champions %d: %d places for the chain, %d empty\n",
            (int16_t)rd16(g_mem, obj + YEAR_AT), want, want - filled);
    return want;
}

/* Each day, before Cup::update_for_date of the object (season_uefa_qual.c): the next edition on its own day, and the
 * clubs of an edition that waits for its first phase picked again 12 days before its first match. */
void season_acl_update(uint32_t obj)
{
    if (!readable(obj) || rd32(g_mem, obj) != VTABLE) return;
    const SeasonChain *c = playing(obj);
    if (is_acl(obj) && chain_on()) season_chain_start(obj, FILE_NAME);
    if (rt_unwinding || !c || c != playing(obj) || (int32_t)rd32(g_mem, obj + STAGE_NOW) != -1) return;
    int year = (int16_t)rd16(g_mem, obj + YEAR_AT);
    if (season_chain_today() != season_chain_first_day(FILE_NAME, year) - 12) return;
    if ((int16_t)rd16(g_mem, obj + TEAMS) == season_chain_list(c)) team_list(obj, c, rd32(g_mem, obj + TEAM_LIST));
}

void o_0040b620(void);
void o_0040ae90(void);
void o_0040bec0(void);
void o_0040c070(void);
void o_00401b90(void);
void o_0040c720(void);
void o_0040b460(void);
void o_0040c5b0(void);

/* build_team_table, thiscall () ret 0, returns 1 (or -1 when it cannot allocate). */
RT_WRAP(0040b620, acl_team_table)
{
    uint32_t obj = cpu.ecx;
    const SeasonChain *c = chain(obj);
    if (!c) {
        o_0040b620();
        return;
    }
    Cpu saved = cpu;
    int n = team_list(obj, c, 0);
    if (rt_unwinding) return;
    cpu = saved;
    if (!n) {
        o_0040b620();
        return;
    }
    rt_ret_cdecl(1);
}

/* create_round_table, thiscall (char stage, short *rounds, short *name_id, int *is_league) ret 0x10. */
RT_WRAP(0040ae90, acl_round_table)
{
    uint32_t obj = cpu.ecx, stage = rt_arg(0) & 0xffu, count_ptr = rt_arg(1);
    const SeasonChain *c = stage == 0xffu ? chain(obj) : NULL;
    o_0040ae90();
    if (rt_unwinding || stage != 0xffu || !is_acl(obj)) return;
    int set_up = count_ptr == obj + ROUND_COUNT;
    Cpu saved = cpu;
    if (!c) {
        if (set_up && chain_on()) season_chain_set_up(obj, NULL, 4);        /* the class's stages (0x40ab42) */
        if (!rt_unwinding) cpu = saved;
        return;
    }
    uint32_t tmpl = cpu.eax;
    int y = (int16_t)rd16(g_mem, obj + YEAR_AT), n = (int16_t)rd16(g_mem, obj + TEAMS);
    if (!readable(tmpl) || n < 2) return;
    uint32_t t = game_malloc(ROUND_SIZE);
    if (rt_unwinding || !t) return;
    memcpy(g_mem + t, g_mem + tmpl, ROUND_SIZE);
    int year, month, d;
    season_from_abs_day(season_chain_first_day(FILE_NAME, y), &year, &month, &d);
    int doy = season_club_day_of_year(d, month, year), draw = doy - 7, dyear = year;
    if (draw < 0) dyear--, draw += 365 + season_club_is_leap(dyear);
    wr16(g_mem, t + 0x00, (uint16_t)draw);
    g_mem[t + 0x02] = (uint8_t)(dyear - y);
    wr16(g_mem, t + 0x03, (uint16_t)doy);
    g_mem[t + 0x05] = (uint8_t)(year - y);
    wr16(g_mem, t + 0x07, 10);                          /* "First Round" (season_new_cup_round_code) */
    wr16(g_mem, t + 0x09, 0);
    wr16(g_mem, t + 0x0d, 3);
    wr16(g_mem, t + 0x0f, 0);
    wr16(g_mem, t + 0x18, (uint16_t)(n & ~1));
    wr16(g_mem, t + 0x1a, (uint16_t)(n / 2));
    wr16(g_mem, t + 0x1c, (uint16_t)(n & ~1));
    wr16(g_mem, t + 0x1e, 0);
    g_mem[t + 0x20] = 0;
    g_mem[t + 0x21] = 1;
    g_mem[t + 0x22] = 0;
    game_free(tmpl);
    if (rt_unwinding) return;
    if (readable(count_ptr)) wr16(g_mem, count_ptr, 1);
    if (set_up) {
        char form[CHAIN_FORM_MAX];
        season_chain_set_up(obj, c, 4);
        if (rt_unwinding) return;
        season_chain_form(c, form, sizeof form);
        season_shape_form(obj, season_chain_year(obj), form);
    }
    cpu = saved;
    cpu.eax = t;
}

/* create_second_zone_cup_stage, thiscall () ret 0: not in a group season. */
RT_WRAP(0040bec0, acl_second_zone)
{
    if (playing(cpu.ecx)) {
        rt_ret_cdecl(0);
        return;
    }
    o_0040bec0();
}

/* advance_stage, slot 10, thiscall () ret 0. */
RT_WRAP(0040c070, acl_advance)
{
    const SeasonChain *c = playing(cpu.ecx);
    if (c) {
        season_chain_advance(cpu.ecx, c);
        if (!rt_unwinding) rt_ret_cdecl(0);
        return;
    }
    o_0040c070();
}

/* Slot 12 of AsiaClubChamp and AfricanNations: a jump to slot 12 of stage 3 (honours); in a group season the
 * last stage's. */
RT_WRAP(00401b90, acl_honours)
{
    int mls = season_mls_honours(cpu.ecx);                  /* the MLS of the new form */
    if (rt_unwinding) return;
    if (mls) {
        rt_ret_cdecl(0);
        return;
    }
    const SeasonChain *c = playing(cpu.ecx);
    uint32_t ko = c ? season_chain_last(cpu.ecx, c) : 0;
    uint32_t stages = rd32(g_mem, cpu.ecx + 0xcu), fourth = 0;
    if ((int32_t)rd32(g_mem, cpu.ecx + 0x2cu) == 4 && readable(stages)) fourth = rd32(g_mem, stages + 12u);
    /* The class's last knockout has 4 clubs (0x40c3d0). */
    if (!ko && chain(cpu.ecx) && (!readable(fourth) || (int16_t)rd16(g_mem, fourth + TEAMS) != 4)) {
        rt_ret_cdecl(0);                                    /* a chain that stopped: no winner */
        return;
    }
    if (!ko) {
        o_00401b90();
        return;
    }
    cpu.ecx = ko;
    rt_jump(rd32(g_mem, rd32(g_mem, ko) + 0x30));
}

/* rank_teams, slot 23, thiscall () ret 0: it reads stage 0's team list as a Cup_Stage; not in a group season. */
RT_WRAP(0040c720, acl_rank)
{
    if (playing(cpu.ecx)) {
        rt_ret_cdecl(0);
        return;
    }
    o_0040c720();
}

/* build_fate_news_text, slot 18 (10 arguments, ret 0x28). */
RT_WRAP(0040b460, acl_fate_text)
{
    if (playing(cpu.ecx)) {
        rt_jump(0x0048c6d0u);
        return;
    }
    o_0040b460();
}

/* update_staff_records_for_status, slot 17 (6 arguments, ret 0x18): the Cup's in a group season (it reads the round
 * table +0xa3 at a group round's index otherwise). */
RT_WRAP(0040c5b0, acl_staff_records)
{
    const SeasonChain *c = playing(cpu.ecx);
    if (c && season_chain_staff_records(cpu.ecx, c)) return;
    o_0040c5b0();
}

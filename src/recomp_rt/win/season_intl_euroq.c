/* Euro qualifying places (0.6.0 slice 27): euro_champ_qual (ctor 0x57ce10, vtable 0x96a0d4) gives the real places of
 * the Euro of 24 teams in a season game (season_intl_on()). */
#include "win.h"
#include "season_intl.h"
#include "season_nl.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define QUAL_VTABLE 0x96a0d4u
#define EURO_VTABLE 0x96a020u
#define GROUP_STAGE 0x0057ed10u         /* group stage builder, thiscall (index, teams, 6), ret 0xc */
#define NATION_NAME 0x4u
#define F_MALLOC 0x00944e46u            /* malloc, cdecl (size) */
#define F_FREE 0x009452cau              /* free, cdecl (block) */

enum { ORIGINAL, NINE_GROUPS, TEN_GROUPS };

static int logging(void)
{
    static int on = -1;
    if (on < 0) {
        const char *v = getenv("RECOMP_SEASON_INTL_LOG");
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

/* The format of the qualifying of an object, -1 for none (base game, another class). */
static int format_of(uint32_t self)
{
    if (!season_intl_on() || !readable(self) || rd32(g_mem, self) != QUAL_VTABLE) return -1;
    if (season_intl_old_shape(self)) return ORIGINAL;  /* a campaign of a save of 0.6.1 or older (slice 4b, item 58) */
    int year = (int16_t)rd16(g_mem, self + 0x40u) + 2;
    const SeasonIntlEdition *e = season_intl_edition("euro_champ", year);
    if (!e || e->teams != 24) return ORIGINAL;
    return year == 2016 ? NINE_GROUPS : year > 2016 ? TEN_GROUPS : ORIGINAL;
}

/* set_up_rules 0x57e8f0 (after 0x57e963) and the ctor epilogue (0x57d03b, also after a load): the places and stage
 * indices of the format. */
void rt_euroq_rules(uint32_t self)
{
    int f = format_of(self);
    if (f < 0) return;
    static const uint8_t bytes[3][5] = {{1, 1, 7, 8, 9}, {2, 1, 7, 8, 9}, {2, 0, 8, 0xff, 9}};
    if (!season_nl_in_ctor()) {                 /* a Nations League keeps its own (saved) places */
        wr8(g_mem, self + 0xbeu, bytes[f][0]);
        wr8(g_mem, self + 0xbfu, bytes[f][1]);
    }
    wr8(g_mem, self + 0xffu, bytes[f][2]);
    wr8(g_mem, self + 0x100u, bytes[f][3]);
    wr8(g_mem, self + 0x101u, bytes[f][4]);
}

/* The ctor 0x57ce10 at 0x57d021, when the game year is past the campaign year +0x40: 1 skips the load of the 2002
 * campaign (load_2002_campaign 0x580bd0) for another campaign. */
uint32_t rt_euroq_skip_2002(uint32_t self)
{
    int campaign = (int16_t)rd16(g_mem, self + 0x40u);
    uint32_t skip = season_intl_on() && campaign != 2002;
    if (logging())
        fprintf(stderr, "recomp: season intl: euroq campaign %d: the 2002 load %s\n", campaign,
                skip ? "skipped" : "kept");
    return skip;
}

/* The host count that sizes the play-off (0x57f014: best runners-up, 0x57f115: play-off teams, 0x57d4f3: template).
 * */
uint32_t rt_euroq_hosts(uint32_t self, uint32_t original)
{
    int f = format_of(self);
    return f == NINE_GROUPS || (f >= 0 && (original & 0xffu) == 0) ? 2u : original;
}

/* The place that the ranking takes from each group (0x57fb4f, 1 the runner-up): the third for Euro 2016. */
uint32_t rt_euroq_ranked_place(uint32_t self, uint32_t original)
{
    return format_of(self) == NINE_GROUPS ? 2u : original;
}

/* The direct places of a group that 0x57f920 puts back after the ranking stage (0x57f9e8, 1). */
uint32_t rt_euroq_direct(uint32_t self, uint32_t original)
{
    int f = format_of(self);
    return f == NINE_GROUPS || f == TEN_GROUPS ? 2u : original;
}

/* 1 when the format has no ranking stage (0x57ff50 skips 0x57f920, 0x57ff9c skips 0x57fa10). */
uint32_t rt_euroq_no_ranking(uint32_t self)
{
    return format_of(self) == TEN_GROUPS && (int8_t)rd8(g_mem, self + 0x100u) < 0;
}

/* The size of a group (get_group_team_count 0x57d9d0, its results 5 at 0x57da6e, 0x57da8e and 6 at 0x57da9b). */
uint32_t rt_euroq_group_size(uint32_t self, uint32_t group, uint32_t original)
{
    int f = format_of(self);
    if (f != NINE_GROUPS && f != TEN_GROUPS) return original;
    int n = (int)rd32(g_mem, self + 0xf2u), groups = (int8_t)rd8(g_mem, self + 0xffu) + 2;
    int index = (int8_t)group + 1;
    if (n <= 0 || groups <= 0 || index < 0 || index >= groups) return original;
    int size = n / groups + (index < n % groups);
    return (uint32_t)(size > 6 ? 6 : size);
}

/* 1 when the format has 10 groups: the draw 0x57dab0 sets its group order 0 to 8 and the dealt counts of 9 groups
 * (0x57dae0..0x57db2b), so with 10 groups the order entry 9 and its count are set too (0x57db30). */
uint32_t rt_euroq_ten_groups(uint32_t self)
{
    return format_of(self) == TEN_GROUPS;
}

/* The log of a qualifier added to the Euro (0x57d605 for code 7 of a group stage or of the ranking stage, 0x57d69c
 * for the play-off). euro: the EuroChamp object, stage: the stage index of the result. */
void rt_euroq_log(uint32_t euro, uint32_t club, uint32_t stage, uint32_t playoff)
{
    if (!logging() || !season_intl_on() || !readable(euro) || rd32(g_mem, euro) != EURO_VTABLE || !readable(club))
        return;
    int year = (int16_t)rd16(g_mem, euro + 0x40u);
    uint32_t nation = rd32(g_mem, club + 0x53u);
    const char *name = readable(nation) ? win_str(nation + NATION_NAME) : "?";
    const SeasonIntlEdition *e = season_intl_edition("euro_champ", year);
    const char *kind = "group";
    if (playoff) kind = "play-off";
    else if ((int8_t)stage == 8 && year <= 2016) kind = e && e->teams == 24 ? "best third" : "best runner-up";
    fprintf(stderr, "recomp: season intl: euro qualifier %d: %s (%s)\n", year, name, kind);
}

/* ---- The tenth group ---- */

void o_0057ed10(void);

/* The group stages are built at 0x57ff2e for index 0 to 7 (the loop at 0x57ff34 belongs to slice 28). */
RT_WRAP(0057ed10, euroq_group_stage)
{
    uint32_t self = cpu.ecx, index = rd32(g_mem, cpu.esp + 4u);
    if (format_of(self) != TEN_GROUPS) {
        o_0057ed10();
        return;
    }
    uint32_t stages = rd32(g_mem, self + 0xcu);
    int32_t count = (int32_t)rd32(g_mem, self + 0x2cu);
    if (index == 0u && readable(stages) && count >= 0 && count < 10) {
        /* A campaign after one that ended with no stage after the groups. */
        uint32_t size[1] = {40}, fresh = call_cdecl(F_MALLOC, 1, size);
        if (rt_unwinding) return;
        if (readable(fresh)) {
            memset(g_mem + fresh, 0, 40);
            memcpy(g_mem + fresh, g_mem + stages, 4u * (uint32_t)count);
            wr32(g_mem, self + 0xcu, fresh);
            wr32(g_mem, self + 0x2cu, 10);
            uint32_t old[1] = {stages};
            call_cdecl(F_FREE, 1, old);
            if (rt_unwinding) return;
            stages = fresh;
        }
    }
    if (index == 0u && readable(stages)) {      /* the array is not cleared: stage[8] held a stale pointer */
        wr32(g_mem, stages + 32u, 0);
        wr32(g_mem, stages + 36u, 0);
    }
    if (index == 8u && readable(stages) && rd32(g_mem, stages + 32u)) {
        rt_ret_stdcall(1, 3);
        return;
    }
    uint32_t teams = rd32(g_mem, cpu.esp + 8u), six = rd32(g_mem, cpu.esp + 12u);
    o_0057ed10();
    if (rt_unwinding || index != 7u || !readable(stages) || rd32(g_mem, stages + 32u)) return;
    Cpu after = cpu;
    uint32_t a[3] = {8, teams, six};
    call_this(GROUP_STAGE, self, 3, a);
    if (rt_unwinding) return;
    cpu = after;
}

/* ---- The step after the ten groups ---- */

void o_0057ec60(void);

/* advance_stage 0x57ec60 (vtable 0x96a0d4 +0x28): +0x30 + 1, then create_playoff_stage 0x57ef50 when the new index is
 * +0x100 or +0x101 (0x57ecdb..0x57ecf5). */
RT_WRAP(0057ec60, euroq_advance)
{
    uint32_t self = cpu.ecx;
    int ten = format_of(self) == TEN_GROUPS;
    int last = (int32_t)rd32(g_mem, self + 0x30u) == (int8_t)rd8(g_mem, self + 0xffu);
    uint32_t slots = rd32(g_mem, self + 0xcu);
    if (ten && last && readable(slots) && (int32_t)rd32(g_mem, self + 0x2cu) == 10) wr32(g_mem, slots + 4u * 9u, 0);
    o_0057ec60();
    if (rt_unwinding || !ten || !last) return;
    uint32_t stages = rd32(g_mem, self + 0xcu), next = rd32(g_mem, self + 0x30u);
    if (!readable(stages) || next != 9u || rd32(g_mem, stages + 4u * next)) return;
    wr32(g_mem, self + 0x30u, next - 1u);
    wr32(g_mem, self + 0x2cu, next);
    if (logging())
        fprintf(stderr, "recomp: season intl: euro qualifying %d: no stage after the groups, the qualifying ends\n",
                (int16_t)rd16(g_mem, self + 0x40u) + 2);
}

/* The Swedish Second Division groups take the clubs that the data holds in them (open item 224). */
#include "win.h"
#include "season_english.h"
#include "season_swe_groups.h"

#include <stdio.h>
#include <string.h>

#define CLUBS 0xae23b4u             /* the club table (0x245 bytes a club), clubs then national teams */
#define CLUB_COUNT 0xae235cu
#define NATION_COUNT 0xae2350u      /* the last 2 x nations rows are national teams */
#define CLUB_SIZE 0x245u
#define CLUB_DIVISION 0x57u
#define CLUB_ZONE 0x60u
#define OBJ_DIVISION 0x04u          /* the division record of the class (0x8916f0: in_ECX[1]) */
#define OBJ_CLUBS 0x3eu
#define COMP_NAME 0x04u
#define NATIONS 0x00ae23a8u         /* the nation table, 0x122 bytes a nation */
#define NATION_SIZE 0x122u
#define NATION_SELECTED 0x11cu      /* bit 0x04: the extra division (create_swedish_comps 0x8379f0 at 0x837add) */
#define EXTRA_DIVISION 0x04u
#define KEY_SWEDEN 0x009cf4a8u
#define GROUP_CLUBS 12              /* the class count (0x8921c2) */

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

/* The key of group 0 to 4, in the order of 0x8926c8..0x892704. */
static uint32_t group_key(int group)
{
    static const uint32_t keys[5] = {0x009cf5fcu, 0x009cf604u, 0x009cf600u, 0x009cf608u, 0x009cf5f4u};
    return keys[group >= 0 && group < 4 ? group : 4];
}

void o_00892670(void);
RT_WRAP(00892670, swe_second_group)
{
    uint32_t self = cpu.ecx;
    int group = (int8_t)(rt_arg(0) & 0xffu);
    if (season_swe_groups_skip_stage(self, group)) {   /* issue 106: two groups, only stage 0 exists */
        rt_ret_stdcall(0, 1);
        return;
    }
    uint32_t division = readable(self) ? rd32(g_mem, self + OBJ_DIVISION) : 0;
    uint32_t table = rd32(g_mem, CLUBS);
    int32_t count = (int32_t)rd32(g_mem, CLUB_COUNT) - 2 * (int32_t)rd32(g_mem, NATION_COUNT);
    uint32_t key = rd32(g_mem, group_key(group));
    int held = 0;
    uint32_t zone_at = 0;
    for (int32_t i = 0; division && readable(table) && i < count; i++) {
        uint32_t club = table + (uint32_t)i * CLUB_SIZE, zone = rd32(g_mem, club + CLUB_ZONE);
        if (rd32(g_mem, club + CLUB_DIVISION) != division || !readable(zone) || rd32(g_mem, zone) != key) continue;
        held++;
        zone_at = zone;
    }
    int16_t was = division ? (int16_t)rd16(g_mem, self + OBJ_CLUBS) : 0;
    if (!division || held <= 0 || held >= was) {
        o_00892670();
        return;
    }
    fprintf(stderr, "recomp: swe_second: %s holds %d clubs in the data, the class takes %d: the group takes its %d\n",
            win_str(zone_at + COMP_NAME), held, was, held);
    wr16(g_mem, self + OBJ_CLUBS, (uint16_t)held);
    o_00892670();
    if (!rt_unwinding) wr16(g_mem, self + OBJ_CLUBS, (uint16_t)was);
}

/* A club that the data holds in a Second Division group, with the division where real life had it. */
static const struct { const char *club; uint32_t group_key; const char *division; } REAL_DIVISION[] = {
    {"Katrineholms SK", 0x009cf5fcu, "Swedish Third Division East Svealand"},   /* 3.9.65: 2002 Division 3 */
};

static int sweden_extra(void)
{
    uint32_t nations = rd32(g_mem, NATIONS);
    int32_t id = (int32_t)rd32(g_mem, KEY_SWEDEN);
    if (!readable(nations) || id < 0) return 0;
    return (g_mem[nations + (uint32_t)id * NATION_SIZE + NATION_SELECTED] & EXTRA_DIVISION) != 0;
}

/* The division record of a club, if it is readable and its id is the id that a key holds. */
static int in_division(uint32_t club, uint32_t key)
{
    uint32_t d = rd32(g_mem, club + CLUB_DIVISION);
    return readable(d) && rd32(g_mem, d) == rd32(g_mem, key);
}

void o_0088fb10(void);
RT_WRAP(0088fb10, swe_prm_groups)
{
    uint32_t table = rd32(g_mem, CLUBS);
    int32_t count = (int32_t)rd32(g_mem, CLUB_COUNT) - 2 * (int32_t)rd32(g_mem, NATION_COUNT);
    for (size_t r = 0; readable(table) && sweden_extra() && r < sizeof REAL_DIVISION / sizeof REAL_DIVISION[0]; r++) {
        int held = 0;
        uint32_t club_at = 0, target = 0;
        for (int32_t i = 0; i < count; i++) {
            uint32_t club = table + (uint32_t)i * CLUB_SIZE, d = rd32(g_mem, club + CLUB_DIVISION);
            if (in_division(club, REAL_DIVISION[r].group_key)) {
                held++;
                if (!strcmp(season_english_field(club, 4), REAL_DIVISION[r].club)) club_at = club;
            } else if (!target && readable(d) && !strcmp(season_english_field(d, COMP_NAME), REAL_DIVISION[r].division)) {
                target = d;
            }
        }
        if (held <= GROUP_CLUBS || !club_at || !target) continue;
        fprintf(stderr, "recomp: swe_second: %s plays the %s (real life), the group holds %d clubs, not %d\n",
                REAL_DIVISION[r].club, REAL_DIVISION[r].division, held - 1, held);
        wr32(g_mem, club_at + CLUB_DIVISION, target);
    }
    o_0088fb10();
}

/* Every African nation in CAF World Cup qualifying (item 199 of 0.6.2). */
#include "win.h"
#include "season.h"
#include "season_intl.h"
#include "season_wcq26.h"
#include "season_caf_pool.h"

#include <stdio.h>
#include <stdlib.h>

#define NATION_COUNT 0xae2350u
#define F_YEAR 0x40u
#define F_FIRST 0x3eu
#define F_POOL 0xb2u
#define F_POOL_SIZE 0xb6u
#define F_EXEMPT 0xbau
#define CAP 52                          /* the original's array (0xd0 bytes) and cap (0x34) */
#define GROUPS 5                        /* the original's group count with no exempt nation (0x910a45) */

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

static int wc_year(uint32_t self) { return (int16_t)rd16(g_mem, self + F_YEAR) + 2; }

static int caf_on(uint32_t self)
{
    return readable(self) && season_intl_on() && wc_year(self) >= 2006;
}

static int nations(void)
{
    int n = (int)rd32(g_mem, NATION_COUNT);
    return n > CAP ? n : CAP;
}

/* 0x910896 `cmp ebx, 0x34` (this in esi): the most nations the pool reads. */
uint32_t rt_caf_pool_cap(uint32_t self, uint32_t original)
{
    return caf_on(self) ? (uint32_t)nations() : original;
}

/* 0x9107ed `push 0xd0` (this in esi): the bytes of the pool array. */
uint32_t rt_caf_pool_bytes(uint32_t self, uint32_t original)
{
    uint32_t want = 4u * (uint32_t)nations();
    return caf_on(self) && want > original ? want : original;
}

/* 0x910fec `push 0xd0` in load_extra_data (this in ebx, +0xb6 read at 0x910f9e): the bytes of the pool array. */
uint32_t rt_caf_load_bytes(uint32_t self, uint32_t original)
{
    uint32_t n = rd32(g_mem, self + F_POOL_SIZE);
    return n > original / 4u && n < 4096u ? 4u * n : original;
}

/* 0x9108d8 (this in esi, the count found in ebx), after the formats of slices 27 and 29: the pool size. */
void rt_caf_pool(uint32_t self, uint32_t found)
{
    if (!caf_on(self) || rd8(g_mem, self + F_EXEMPT) != 0u) return;
    uint32_t old = rd32(g_mem, self + F_POOL_SIZE);
    int wcq26 = season_wcq26(self), groups = GROUPS;
    if (wcq26) {
        wr32(g_mem, self + F_POOL_SIZE, found);         /* season_wcq26.c reads its pool there */
        groups = (int)rt_wcq26_africa_groups(self, 0u);
    }
    SeasonCafPlan plan;
    if (!season_caf_plan((int)found, groups, wcq26, &plan)) {
        wr32(g_mem, self + F_POOL_SIZE, old);
        if (logging())
            fprintf(stderr, "recomp: season intl: wc qualifying %d: Africa pool of %u, the shape stays\n",
                    wc_year(self), found);
        return;
    }
    wr32(g_mem, self + F_POOL_SIZE, (uint32_t)plan.entrants);
    if (logging())
        fprintf(stderr, "recomp: season intl: wc qualifying %d: Africa takes %d of %u nations: %d in the first "
                        "round, %d groups of %d\n", wc_year(self), plan.entrants, found, plan.first, groups,
                plan.group_size);
}

/* The old shape's plan from the pool size, or 0 (a World Cup of 48 teams, an exempt nation, changing rules off). */
static int old_plan(uint32_t self, SeasonCafPlan *plan)
{
    if (!caf_on(self) || season_wcq26(self) || rd8(g_mem, self + F_EXEMPT) != 0u) return 0;
    return season_caf_plan((int)rd32(g_mem, self + F_POOL_SIZE), GROUPS, 0, plan);
}

/* 0x910133 (this in esi), 0x90f6f0 and 0x90f6f5 (the template, this in edi): the first-round team count, 50. */
uint32_t rt_caf_first(uint32_t self, uint32_t original)
{
    if (season_wcq26(self)) return rt_wcq26_africa_first(self, original);
    SeasonCafPlan plan;
    return old_plan(self, &plan) ? (uint32_t)plan.first : original;
}

/* 0x910a4e (this in esi, eax 5): the group size of create_group_stages with no exempt nation. */
uint32_t rt_caf_group_size(uint32_t self, uint32_t original)
{
    SeasonCafPlan plan;
    return old_plan(self, &plan) ? (uint32_t)plan.group_size : original;
}

/* 0x911600, 0x911631 and 0x911a64 (this in esi, the stage at [esp + 0x10]): a group position the original's tables do
 * not hold (only 1 to 5, for stages 0 to 4 with no exempt nation). */
uint32_t rt_caf_band(uint32_t self, uint32_t stage, uint32_t position)
{
    SeasonCafPlan plan;
    if (stage < 5u && position == 6u && old_plan(self, &plan) && plan.group_size == 6) return 26u;
    return position;
}

/* The days of the last group rounds and of the play-off (0.6.2 item 211). */
uint32_t rt_caf_round_date(uint32_t self, int site, int which, uint32_t original)
{
    static const uint8_t day[5] = {5, 8, 12, 12, 16}, month0[5] = {8, 9, 9, 10, 10};
    if (site < 7 || site > 11 || !caf_on(self)) return original;
    return which ? month0[site - 7] : day[site - 7];
}

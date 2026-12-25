/* Test switch RECOMP_TEST_MARKET_WEEKLY=1. */
#include "win.h"
#include "../rt.h"
#include "market_weekly_day.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TODAY 0x00ae2c90u        /* Date: day of the year (s16, from 0) +0, year (s16) +2 */
#define SLICE 0x00ae2c88u        /* 0 morning, 1 afternoon, 2 evening (0x5cdc16..0x5cdc32) */

static int switch_on(void)
{
    static int on = -1;
    if (on < 0) {
        const char *v = getenv("RECOMP_TEST_MARKET_WEEKLY");
        on = v && !strcmp(v, "1");
        if (on) fprintf(stderr, "recomp: test switch: the AI transfer market runs on Mondays only\n");
    }
    return on;
}

/* 0x5cdc4e: mov eax, [0x9cd1f8]. */
uint32_t rt_market_bids_flag(uint32_t flag)
{
    if (!switch_on()) return flag;
    int year = (int16_t)rd16(g_mem, TODAY + 2), day = (int16_t)rd16(g_mem, TODAY);
    uint32_t out = market_weekly_flag(1, flag, year, day);
    if (out && g_mem[SLICE] == 0) fprintf(stderr, "recomp: weekly market: day %d of %d\n", day + 1, year);
    return out;
}

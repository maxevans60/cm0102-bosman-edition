/* A weather postponement keeps the match day's place in its fixture list (0.6.2 item 84, tools/recomp/match_day.py).
 * */
#include "win.h"
#include "../rt.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LIST_HEAD 0x2u           /* LLIST: count (word) +0, head +2, tail +6, cursor +0xa; node: data +0, next +6 */
#define LIST_CURSOR 0xau
#define NODE_NEXT 0x6u
#define TODAY 0x00ae2c90u        /* Date: day of the year +0, year +2 */

static uint32_t kept_list, kept_node;

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

/* Test switch RECOMP_MATCH_DAY_PLACE=off (read once): the original's place, so a test can show the fault. */
static int fix_on(void)
{
    static int on = -1;
    if (on < 0) {
        const char *v = getenv("RECOMP_MATCH_DAY_PLACE");
        on = !(v && !strcmp(v, "off"));
    }
    return on;
}

/* 0x6b3d2d, list at the caller's esp + 0x18 (0x6b3ccf). */
void rt_match_day_keep_place(uint32_t list)
{
    kept_list = fix_on() && readable(list) ? list : 0;
    kept_node = kept_list ? rd32(g_mem, list + LIST_CURSOR) : 0;
}

/* 0x6b3d76, after the add of the postponed match's copy. */
void rt_match_day_set_place(uint32_t list)
{
    if (!kept_list || list != kept_list) return;
    kept_list = 0;
    uint32_t now = rd32(g_mem, list + LIST_CURSOR);
    if (now == kept_node) return;
    if (kept_node) {
        uint32_t n = rd32(g_mem, list + LIST_HEAD);
        for (int i = 0; readable(n) && n != kept_node && i < 100000; i++) n = rd32(g_mem, n + NODE_NEXT);
        if (n != kept_node) {
            fprintf(stderr, "recomp: match day: the place in a fixture list after a weather postponement is gone\n");
            return;
        }
    }
    wr32(g_mem, list + LIST_CURSOR, kept_node);
    fprintf(stderr, "recomp: match day: a weather postponement on day %d of %d moved the place in its fixture list, "
                    "set back\n", (int16_t)rd16(g_mem, TODAY), (int16_t)rd16(g_mem, TODAY + 2u));
}

/* Test switch RECOMP_TEST_POSTPONE=<home club id>,<away club id> (tests/seasons/match_day_place_run.py, off by
 * default, read once). */
void o_00923630(void);

RT_WRAP(00923630, weather_check)
{
    static int home = -2, away = -2, done;
    if (home == -2) {
        const char *v = getenv("RECOMP_TEST_POSTPONE");
        home = away = -1;
        if (v && sscanf(v, "%d,%d", &home, &away) == 2)
            fprintf(stderr, "recomp: test: the weather postpones club %d v club %d once\n", home, away);
    }
    uint32_t fix = rt_arg(0);
    if (home >= 0 && !done && rd32(g_mem, cpu.esp) == 0x006b3d25u && readable(fix)) {
        uint32_t h = rd32(g_mem, fix + 0x1cu), a = rd32(g_mem, fix + 0x20u);
        if (readable(h) && readable(a) && (int32_t)rd32(g_mem, h) == home && (int32_t)rd32(g_mem, a) == away) {
            done = 1;
            fprintf(stderr, "recomp: test: the weather postpones club %d v club %d on day %d\n", home, away,
                    (int16_t)rd16(g_mem, TODAY));
            rt_ret_stdcall(5, 1);       /* 5: a result of the original with the postponed bit (0, 5, 9 or 0x12) */
            return;
        }
    }
    o_00923630();
}

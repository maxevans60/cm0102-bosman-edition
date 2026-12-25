/* The history screen of a competition with no stats object (fault F324, tools/recomp/comp_history.py). */
#include "win.h"
#include "../rt.h"
#include "../rt_host.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define COMP_OBJECTS 0x00adadfcu   /* the object of each competition record id */
#define OBJ_STATS 8u               /* Comp_Stats *, 0 for SpaLower and FraLower */
#define SCREENS 0x00b74450u        /* the screen manager */

static int fix_on(void)
{
    const char *off = getenv("RECOMP_BOX_FIXES");
    return !(off && !strcmp(off, "off"));
}

uint32_t rt_comp_history_shown(uint32_t obj)
{
    return !fix_on() || !obj || rd32(g_mem, obj + OBJ_STATS) != 0;
}

static int refused;

void o_00498780(void);

RT_WRAP(00498780, open_comp_history)      /* cdecl (int *record, int keep) */
{
    uint32_t rec = rt_arg(0), table = rd32(g_mem, COMP_OBJECTS);
    uint32_t obj = rec && table ? rd32(g_mem, table + 4u * rd32(g_mem, rec)) : 0;
    if (rt_comp_history_shown(obj)) {
        o_00498780();
        return;
    }
    refused++;
    if (getenv("RECOMP_SCREEN_LOG"))
        fprintf(stderr, "recomp: comp history: %.51s (record %d) has no stats object: no history screen\n",
                win_str(rec + 4u), (int)rd32(g_mem, rec));
    rt_ret_cdecl(0);
}

/* The widgets of a long history (issue 308, fault F547). */
#define DISPLAY_ITEMS 0x12e9a0u    /* Display + this: s16, the widgets in use */
#define ITEMS_MAX 1200             /* 0x4af + 1 */
#define HISTORY_SPARE 100          /* for the arrow menu, the Back bar and a side bar menu with its sub menu */

static int in_list;

int comp_history_list_full(uint32_t display)
{
    return in_list && fix_on() && (int16_t)rd16(g_mem, display + DISPLAY_ITEMS) >= ITEMS_MAX - HISTORY_SPARE;
}

/* The tabs of the history screen, each cdecl (competition, top, bottom). */
void o_004991f0(void);
void o_00499900(void);
void o_00499e10(void);
void o_0049a320(void);
void o_0049a830(void);
void o_0049ad40(void);

RT_WRAP(004991f0, history_winners) { in_list++; o_004991f0(); in_list--; }
RT_WRAP(00499900, history_attendances) { in_list++; o_00499900(); in_list--; }
RT_WRAP(00499e10, history_results) { in_list++; o_00499e10(); in_list--; }
RT_WRAP(0049a320, history_sequences) { in_list++; o_0049a320(); in_list--; }
RT_WRAP(0049a830, history_teams) { in_list++; o_0049a830(); in_list--; }
RT_WRAP(0049ad40, history_players) { in_list++; o_0049ad40(); in_list--; }

/* RECOMP_COMP_HISTORY_TEST: two competition objects in the game's memory, one with a stats object and one without. */
int comp_history_self_test(void)
{
    uint32_t rec = rt_alloc(0x6bu), table = rt_alloc(8u), with = rt_alloc(0x600u), without = rt_alloc(0x600u);
    memset(g_mem + rec, 0, 0x6bu);
    memset(g_mem + with, 0, 0x600u);
    memset(g_mem + without, 0, 0x600u);
    wr32(g_mem, with + OBJ_STATS, rt_alloc(0x600u));
    wr32(g_mem, rec, 1u);                                   /* record id 1: the object without stats */
    wr32(g_mem, table, with);
    wr32(g_mem, table + 4u, without);
    uint32_t old_table = rd32(g_mem, COMP_OBJECTS);
    wr32(g_mem, COMP_OBJECTS, table);
    int fails = 0;
    if (!rt_comp_history_shown(with)) {
        fprintf(stderr, "comp history test: History is left out for a competition with stats\n");
        fails++;
    }
    if (rt_comp_history_shown(without)) {
        fprintf(stderr, "comp history test: History is offered for a competition with no stats\n");
        fails++;
    }
    if (fix_on()) {                         /* the original's opener would push a screen before the game runs */
        uint32_t esp = cpu.esp, args[2] = {rec, 0};
        int before = refused;
        rt_callback(0x00498780u, 2, args);
        if (refused != before + 1 || cpu.esp != esp) {
            fprintf(stderr, "comp history test: the opener did not refuse the competition with no stats\n");
            fails++;
        }
    }
    wr32(g_mem, COMP_OBJECTS, old_table);
    fprintf(stderr, "comp history test: %s\n", fails ? "failed" : "ok");
    return fails ? 1 : 0;
}

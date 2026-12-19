/* The history screen of a competition with no stats object (fault F324, tools/recomp/comp_history.py).
 *
 * A competition object keeps its Comp_Stats at +8. SpaLower::SpaLower 0x851020 and FraLower::FraLower 0x5bd600 make
 * none, so +8 stays 0. The original tests +8 before every stats call of the game (League::update_for_date 0x684a92,
 * 0x684ac1; the league save 0x68931a) and before the stats options of the competition screen (0x49008c, 0x49021b,
 * 0x49037c, 0x49042f), but not before the History option (0x4901b7..0x490212). Every tab of the history screen
 * reads the stats object (0x4a54c0, 0x4a5530, and Comp_Stats::build_season_records_list 0x4ab0c0 from 0x49a628 and
 * four more tabs), so for such a competition the original reads from address 0. The record tab then called
 * FILE_LLIST::get_nodes 0x58f120 with list head 0 and tail 0 of "comp records history.tmp" (0x4ab525..0x4ab539),
 * and the box "file_llist..CPP 554" came.
 *
 * rt_comp_history_shown (at 0x4901d3) leaves the History option out for an object with no stats, as the build
 * does for the stats options. comp_screens_open_history_screen 0x498780 is the one way into the screen (the
 * competition screen's option at 0x496b0e and the screen's own links at 0x49b60b), so it opens no screen for such
 * an object. The fix acts in every game: it changes no data, only which screens open. The test switch
 * RECOMP_BOX_FIXES=off turns it off. The self-test RECOMP_COMP_HISTORY_TEST=1 (ctest comp_history) runs before the
 * game starts. */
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

/* The widgets of a long history (issue 308, fault F547). A screen holds 1200 widgets (Display::add_item 0x55f990,
 * 0x55f9a0), and a later one is dropped without a box. The list of a history tab makes a widget for every column of
 * every season, so about 400 seasons take them all. The build adds the arrow menu 0x49d070 and the Back bar
 * 0x5edcc0 after the list (0x499159, 0x499183), so they were gone, and the menus of the side bar had no room. The
 * list now stops HISTORY_SPARE widgets before the end: the oldest seasons of the longest lists do not show, as
 * before. It draws only, so the game does not change. RECOMP_BOX_FIXES=off turns it off. */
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

/* RECOMP_COMP_HISTORY_TEST: two competition objects in the game's memory, one with a stats object and one without.
 * The option test must show History only for the first, and the opener must refuse the second without a screen.
 * With RECOMP_BOX_FIXES=off the "no stats" check fails (ctest comp_history_kept); the opener check is skipped in that mode. Gives the exit code. */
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

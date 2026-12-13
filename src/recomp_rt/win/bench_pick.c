/* Bench of 15: the test hooks of the assistant's "Pick best team" (tools/recomp/bench_pick.py).
 *
 * RECOMP_BENCH_PICK_LOG=1: each time the squad screen 0x456900 builds its selection strip (0x459aba), log the
 * club's record of the selection store [0xde1d08] as it is: every slot the store has (20, or 26 with the
 * selection layout on), the staff id in each (-1 empty), and the first grey cell of the strip (11 + the
 * named substitutes of the screen's fixture, 20 without one). Read straight from the table (+0x601, records
 * of rt_bench_selection_bytes(), IDs at +2). Only team 0 (the first team, record = the club id, 0x8982b0 at
 * 0x8983e0) is logged.
 *
 * With RECOMP_TEST_BENCH_UI_NAMED=n too (win/bench_ui.c: the squad screen's fixture names n), every fixture of the
 * logged club that the fixture search 0x5acbe0 copies into a result list names n as well (0x5acde9, before the
 * copy): the picker sizes the bench from such a copy (win/picker.c next_fixture), and on start.sav its first
 * fixture is not the one the squad screen shows. Not a player setting. tests/smoke/bench_pick_run.py. */
#include "win.h"

#include <stdio.h>
#include <stdlib.h>

static int log_on = -1;
static uint32_t logged_club = 0xffffffffu;   /* the club id of the last strip logged */

static int test_named(void)
{
    static int named = -1;
    if (named < 0) {
        const char *s = getenv("RECOMP_TEST_BENCH_UI_NAMED");
        named = s && atoi(s) > 9 && atoi(s) <= rt_bench_cap && rt_bench_selection_on ? atoi(s) : 0;
    }
    return named;
}

void rt_bench_pick_fixture(uint32_t fixture)
{
    if (log_on <= 0 || logged_club == 0xffffffffu || !test_named()) return;
    if (rd32(g_mem, fixture + 0xc) != logged_club && rd32(g_mem, fixture + 0x10) != logged_club) return;
    uint32_t word = rd16(g_mem, fixture + 0x4d);
    if ((word & 0xfu) == (uint32_t)test_named()) return;
    wr16(g_mem, fixture + 0x4d, (word & ~0xfu) | (uint32_t)test_named());
    fprintf(stderr, "recomp: bench pick: fixture %#x names %d substitutes\n", fixture, test_named());
}

void rt_bench_pick_log_store(uint32_t club, uint32_t team, uint32_t grey_from)
{
    if (log_on < 0) log_on = getenv("RECOMP_BENCH_PICK_LOG") != NULL;
    if (!log_on || !club || team) return;
    uint32_t store = rd32(g_mem, BENCH_SELECTION_GLOBAL);
    if (!store) return;
    uint32_t index = rd32(g_mem, club), count = rd32(g_mem, store + BENCH_SELECTION_COUNT);
    logged_club = index;
    if (index >= count) return;
    uint32_t record = rd32(g_mem, store + BENCH_SELECTION_TABLE) + index * rt_bench_selection_bytes();
    uint32_t slots = rt_bench_selection_slots(), named = 0;
    char ids[BENCH_EXPANDED_PLAYERS * 12 + 1];
    size_t at = 0;
    for (uint32_t s = 0; s < slots; s++) {
        int32_t id = (int32_t)rd32(g_mem, record + 2 + 4 * s);
        named += id >= 0;
        at += (size_t)snprintf(ids + at, sizeof ids - at, "%s%d", s ? " " : "", id);
    }
    fprintf(stderr, "recomp: bench pick: club %u store slots %u named %u grey from %u ids %s\n", index, slots,
            named, grey_from & 0xffu, ids);
}

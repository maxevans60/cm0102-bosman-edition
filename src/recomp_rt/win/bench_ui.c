/* Bench of 15: the test switch of the bench screens (tools/recomp/bench_ui.py).
 *
 * RECOMP_TEST_BENCH_UI_NAMED=n (10 to the cap of RECOMP_TEST_BENCH_LAYOUT, with the selection layout on): when the club
 * squad screen 0x456900 reads the named substitutes of the club's next fixture (fixture +0x4d low nibble,
 * 0x459aa8), the fixture names n. The tactics screen copies the fixture later (0x8a775d), so it shows the same
 * count. Not a player setting: a fixture of a saved game keeps its stored count otherwise
 * (RECOMP_TEST_FIXTURE_BENCH in season_kind_subs.c sets only new fixtures). tests/smoke/bench_ui_run.py. */
#include "win.h"

#include <stdio.h>
#include <stdlib.h>

static int named = -1;

static int test_named(void)
{
    if (named < 0) {
        const char *s = getenv("RECOMP_TEST_BENCH_UI_NAMED");
        named = s && atoi(s) > 9 && atoi(s) <= rt_bench_cap && rt_bench_selection_on ? atoi(s) : 0;
    }
    return named;
}

uint32_t rt_bench_ui_fixture_named(uint32_t fixture)
{
    test_named();
    uint32_t word = rd16(g_mem, fixture + 0x4d);
    if (named && (word & 0xfu) != (uint32_t)named) {
        word = (word & ~0xfu) | (uint32_t)named;
        wr16(g_mem, fixture + 0x4d, word);
        fprintf(stderr, "recomp: bench ui: fixture %#x names %d substitutes\n", fixture, named);
    }
    return word & 0xffu;
}

/* The label of bench cell slot (11..25) of the squad screen's selection strip, in the game's text buffer
 * 0xde1f64 where 0x459aff wrote "SB<slot - 10>" (tools/recomp/bench_ui.py, 0x459b04). */
void rt_bench_ui_strip_label(uint32_t slot)
{
    snprintf((char *)g_mem + 0xde1f64u, 8, "S%u", slot - 10u);
}

/* The rows of each tactics list built at 0x89cd9b, under the bench test or record log. */
void rt_bench_ui_log_rows(uint32_t screen, uint32_t rows)
{
    static uint32_t last;
    if (screen == last || (!test_named() && !getenv("RECOMP_BENCH_RECORD_LOG"))) return;
    last = screen;
    fprintf(stderr, "recomp: bench ui: tactics rows %u (match %d fixture %u named %u)\n", rows,
            (int32_t)rd32(g_mem, screen + 0x10), rd32(g_mem, screen + 0xde1), rd8(g_mem, screen + 0xddf) & 15u);
}

/* The bench of 15 of a game (rule option bench_size, rules_list.h; docs/specs/2026-12-13-bench-15-spec.md).
 *
 * A game whose bench_size is above 9 runs with the expanded layouts of bench_layout.h: the match engine keeps 28 rows a
 * side (bench_engine.py), the tactics screen 26 players (bench_storage.py) and the selection store 26 slots
 * (bench_selections.py), and a fixture names up to 15 substitutes (season_kind_subs.c). Every other game runs with the
 * original's layouts, and its play and saves are those of a build without this code.
 *
 * season.c calls bench_game_start when a game is made, before create_game 0x828110 runs, and when a save loads, before
 * load_game_data 0x82a9c0 runs: the game's rule options are known then, and the game's selection store does not exist
 * yet (its constructor 0x893dc0 runs at 0x8289a5 and 0x82b91e). It calls bench_game_end when the game is freed
 * (free_game_data 0x82ff40, which frees the selection store at 0x830054 and the match records at 0x83026a) or was not
 * made. A match engine and a tactics screen exist only inside a game, so no object changes its layout while it exists.
 *
 * The native match engine and team selection (native.h) read the original's bank of 20 rows a side, so while the
 * expanded engine layout is on, the native functions of 0x6b0000..0x720000 run their recompiled code
 * (native_hold_bench, native_check.c). The game is the same; its match days are slower.
 *
 * Test switch RECOMP_TEST_BENCH_LAYOUT=engine,screen,selection[,cap=n] (tests/smoke/bench_checks.sh): every game runs
 * with the layouts named and a bench of at most n (9 to 15, default 9), whatever its rule option, so a game with the
 * expanded layouts and 9 substitutes can be compared with a build without this code. Without it, nothing changes. */
#include "win.h"
#include "native.h"
#include "rules.h"
#include "season_subs_rule.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int test_layout = -1;        /* RECOMP_TEST_BENCH_LAYOUT: -1 not read, 0 absent, 1 set */

static void set_layout(int engine, int screen, int selection, int cap)
{
    rt_bench_engine_on = engine;
    rt_bench_screen_on = screen;
    rt_bench_selection_on = selection;
    rt_bench_cap = cap;
    season_subs_bench_max = engine && cap > SEASON_SUBS_MAX ? cap : SEASON_SUBS_MAX;
    native_hold_bench(engine);
}

/* Read once, at the start of the program, before any game exists (main.c). */
void bench_test_layout(void)
{
    const char *v = getenv("RECOMP_TEST_BENCH_LAYOUT");
    test_layout = v != NULL;
    if (!v) return;
    const char *cap = strstr(v, "cap=");
    int n = cap ? atoi(cap + 4) : SEASON_SUBS_MAX;
    set_layout(strstr(v, "engine") != NULL, strstr(v, "screen") != NULL, strstr(v, "selection") != NULL,
               n >= SEASON_SUBS_MAX && n <= BENCH_EXPANDED_PLAYERS - 11 ? n : SEASON_SUBS_MAX);
    fprintf(stderr, "recomp: bench layout: engine %d, screen %d, selection %d, bench cap %d (test switch)\n",
            rt_bench_engine_on, rt_bench_screen_on, rt_bench_selection_on, rt_bench_cap);
}

void bench_game_start(void)
{
    if (test_layout) return;
    int on = rule_value(RULE_BENCH_SIZE) > SEASON_SUBS_MAX;
    if (on == rt_bench_engine_on) return;
    set_layout(on, on, on, on ? BENCH_EXPANDED_PLAYERS - 11 : SEASON_SUBS_MAX);
    if (on) fprintf(stderr, "recomp: bench of 15 on for this game (bench_size %d)\n", rule_value(RULE_BENCH_SIZE));
}

void bench_game_end(void)
{
    if (test_layout || !rt_bench_engine_on) return;
    set_layout(0, 0, 0, SEASON_SUBS_MAX);
}

/* Self test of the counts that a new fixture gets from the rule options bench_size and substitutes_used
 * (season_kind_subs.c), with the CTest substitutions: RECOMP_SUBSTITUTIONS_TEST=1 and RECOMP_SEASON_CODE=off, no game.
 * It runs the original's four setters (Comp 0x48f2d0, AusNsl 0x4124e0, FraCup 0x5bb100, GreCup 0x5ea3d0, the cup final
 * round 10 of GreCup included) and the friendly hook on a competition and a fixture of its own, for every pair of
 * values, and checks the word +0x4d against the original's word and season_subs_word. The rule options are set as a
 * loaded game's (rules_take); the settings file is not read or written. */
#include "win.h"
#include "rules.h"
#include "season_subs_rule.h"

#include <stdio.h>
#include <string.h>

static uint32_t run(uint32_t fn, uint32_t comp, uint32_t fixture, int round)
{
    memset(g_mem + fixture, 0, 128);
    wr16(g_mem, fixture + 0x30, (uint32_t)round);
    wr16(g_mem, fixture + 0x4d, 0xa500);
    Cpu saved = cpu;
    cpu.ecx = comp;
    rt_callback(fn, 1, &fixture);
    cpu = saved;
    return rd16(g_mem, fixture + 0x4d);
}

/* The values of the two rule options: off (0), then 2 to 15 (rules_list.h). */
static const int values[] = {0, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};
enum { VALUES = sizeof values / sizeof *values };

/* The rule options of the game: bench_size and substitutes_used, 0 for off. */
static void set_rules(int bench, int used)
{
    RuleSet set;
    memset(&set, 0, sizeof set);
    set.value[RULE_BENCH_SIZE] = (uint8_t)bench;
    set.value[RULE_SUBSTITUTES_USED] = (uint8_t)used;
    rules_take(&set);
}

void rt_friendly_fixture_subs(uint32_t friendly, uint32_t fixture);

int substitutions_self_test(void)
{
    uint32_t comp = rt_alloc(128), fixture = rt_alloc(128);
    memset(g_mem + comp, 0, 128);
    wr8(g_mem, comp + 0x44, 0xff);  /* no stage: Comp::set_fixture_substitutes packs the competition's own counts */
    wr8(g_mem, comp + 0x49, 5);
    wr8(g_mem, comp + 0x4a, 3);
    const uint32_t setters[] = {0x48f2d0, 0x4124e0, 0x5bb100, 0x5ea3d0};
    const int rounds[] = {0, 10, 150};
    int checks = 0;
    for (unsigned f = 0; f < sizeof setters / sizeof *setters; f++)
        for (unsigned r = 0; r < sizeof rounds / sizeof *rounds; r++) {
            set_rules(0, 0);
            uint32_t original = run(setters[f], comp, fixture, rounds[r]);
            for (int u = 0; u < VALUES; u++)
                for (int b = 0; b < VALUES; b++) {
                    int used = values[u], bench = values[b];
                    set_rules(bench, used);
                    uint32_t want = season_subs_word(original, used, bench);
                    uint32_t got = run(setters[f], comp, fixture, rounds[r]);
                    checks++;
                    /* The competition keeps its own counts: only the fixture's word changes. */
                    if (got != want || rd8(g_mem, comp + 0x49) != 5 || rd8(g_mem, comp + 0x4a) != 3) {
                        fprintf(stderr, "FAIL setter %x round %d used %d bench %d: %x != %x\n", setters[f], rounds[r],
                                used, bench, got, want);
                        return 1;
                    }
                }
        }
    /* A friendly: Friendly::process_friendly_reply 0x5c5f40 writes 0x99 (9 named, 9 used) at 0x5c6272, then the hook
     * of tools/recomp/bench_friendly.py runs. */
    wr32(g_mem, comp, 0x96ae7c);   /* the vtable that Friendly::Friendly 0x5c1f80 stores (0x5c1fee) */
    for (int u = 0; u < VALUES; u++)
        for (int b = 0; b < VALUES; b++) {
            int used = values[u], bench = values[b];
            set_rules(bench, used);
            wr16(g_mem, fixture + 0x4d, 0xa099);
            rt_friendly_fixture_subs(comp, fixture);
            uint32_t want = season_subs_word(0xa099, used, bench), got = rd16(g_mem, fixture + 0x4d);
            checks++;
            if (got != want) {
                fprintf(stderr, "FAIL friendly used %d bench %d: %x != %x\n", used, bench, got, want);
                return 1;
            }
        }
    /* season_subs_word itself: off keeps the word, used is never above the bench, the high byte stays. */
    if (season_subs_word(0xa537, 0, 0) != 0xa537 || season_subs_word(0xa537, 12, 0) != 0xa577 ||
        season_subs_word(0xa537, 0, 15) != 0xa53f || season_subs_word(0xa537, 15, 15) != 0xa5ff ||
        season_subs_word(0xa537, 9, 4) != 0xa544) {
        fprintf(stderr, "FAIL season_subs_word\n");
        return 1;
    }
    checks += 5;
    /* The game's values are the ones the test set: rules_take kept each. */
    set_rules(15, 7);
    if (rule_value(RULE_BENCH_SIZE) != 15 || rule_value(RULE_SUBSTITUTES_USED) != 7) {
        fprintf(stderr, "FAIL rule values %d %d\n", rule_value(RULE_BENCH_SIZE), rule_value(RULE_SUBSTITUTES_USED));
        return 1;
    }
    rules_reset();
    printf("substitutions test: ok, %d fixture checks (four setters, cup finals, friendlies)\n", checks);
    return 0;
}

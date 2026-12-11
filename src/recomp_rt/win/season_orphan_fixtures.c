/* A save that holds fixtures of a cup draw that failed half way (0.8.5, issues 243 and 244).
 *
 * A chain draws the groups of a phase one by one, each with its League_Stage and its fixtures (make_table,
 * season_club_chain_game.c). A group that could not be drawn ended the chain (failed(): the stage count +0x2c back to
 * the current stage +0x30 + 1), and the fixtures of the groups before it stayed in the fixture store. Their stage
 * byte +0x42 is above +0x30, and Cup::process_fixture 0x51a150 shows the box "Cup..cpp 1139" (0x51a261) for such a
 * fixture of a cup (+0x44 == 0xff and +0x42 != -1). From 0.8.5 a failed draw makes no fixture (draw_groups), and the
 * load of a save takes the old ones out: an unplayed fixture of a cup (+0x43 == 1) whose stage is above the current
 * stage and past the stage count, so no stage object can ever hold it. The cup of the failed draw has ended already;
 * it starts again with its next edition.
 *
 * The store is read in place (close_season.c): the year blocks from [0xae2a58] (+0x1130 the year, +0x112c the next),
 * and for day d, slice s and type t the list [[block + (3d + s) * 4] + 4t], whose nodes (+2 the first, +6 the next)
 * hold a fixture. A fixture goes with FIXTURE_MANAGER::remove_fixture 0x5abc30 (thiscall (Fixture *) ret 4, as the
 * original takes one out to move it, 0x685640). It looks up the list of the fixture's year, day, slice and type, takes
 * out the first node whose bytes equal the fixture (0x68d1f0, 1 when found) and frees the node's fixture (0x68d010).
 * So each fixture is passed once, and nothing reads it after a removal. The walk keeps list order, so of two fixtures
 * with equal bytes the one passed is the one freed. */
#include "win.h"
#include "season_orphan_fixtures.h"
#include "../rt.h"

#include <stdio.h>
#include <stdlib.h>

#define FIXTURES 0xae2a58u
#define TYPE_COUNT 0xb64738u            /* s8: the fixture types of a day */
#define COMP_TABLE 0xadadfcu            /* Comp ** by record id */
#define COMP_SLOTS 0xadadf8u
#define F_REMOVE 0x5abc30u
#define MAX_ORPHANS 4096

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

/* The cup of an orphan fixture, or 0 when the fixture is not one. */
static uint32_t orphan_of(uint32_t f)
{
    if ((int8_t)g_mem[f + 0x43u] != -1) return 0;               /* a result */
    int stage = (int8_t)g_mem[f + 0x42u];
    if (stage < 0) return 0;
    uint32_t rec = rd32(g_mem, f + 0x14u);
    if (!readable(rec)) return 0;
    uint32_t id = rd32(g_mem, rec), table = rd32(g_mem, COMP_TABLE);
    if (id >= rd32(g_mem, COMP_SLOTS) || !readable(table)) return 0;
    uint32_t cup = rd32(g_mem, table + 4u * id);
    if (!readable(cup) || g_mem[cup + 0x43u] != 1 || g_mem[cup + 0x44u] != 0xff) return 0;
    return stage > (int32_t)rd32(g_mem, cup + 0x30u) && stage >= (int32_t)rd32(g_mem, cup + 0x2cu) ? cup : 0;
}

int season_orphan_fixtures_repair(void)
{
    uint32_t head = rd32(g_mem, FIXTURES);
    if (!readable(head)) return 0;
    int types = (int8_t)g_mem[TYPE_COUNT];
    if (types < 2 || types > 40) types = 2;
    static uint32_t found[MAX_ORPHANS];
    int n = 0;
    uint32_t block = head;
    for (int b = 0; readable(block) && b < 64; b++) {
        for (int d = 0; d < 366; d++)
            for (int slice = 0; slice < 3; slice++) {
                uint32_t lists = rd32(g_mem, block + 4u * (uint32_t)(3 * d + slice));
                for (int type = 0; readable(lists) && type < types; type++) {
                    uint32_t list = rd32(g_mem, lists + 4u * (uint32_t)type);
                    for (uint32_t node = readable(list) ? rd32(g_mem, list + 2u) : 0, k = 0; readable(node) && k < 4000;
                         node = rd32(g_mem, node + 6u), k++) {
                        uint32_t f = rd32(g_mem, node);
                        if (!readable(f) || !orphan_of(f) || n >= MAX_ORPHANS) continue;
                        int i = 0;
                        while (i < n && found[i] != f) i++;
                        if (i == n) found[n++] = f;             /* once, though two lists hold it */
                    }
                }
            }
        block = rd32(g_mem, block + 0x112cu);
        if (block == head) break;
    }
    Cpu saved = cpu;
    int removed = 0;
    for (int i = 0; i < n && !rt_unwinding; i++) {
        uint32_t f = found[i], cup = orphan_of(f), rec = rd32(g_mem, f + 0x14u);
        if (!cup) continue;
        char line[200];                                         /* the fixture is freed by the removal */
        snprintf(line, sizeof line, "%.50s day %d of %d, stage %d, the cup's stage %d of %d", win_str(rec + 4u),
                 (int16_t)rd16(g_mem, f + 0x2au), (int16_t)rd16(g_mem, f + 0x28u), (int8_t)g_mem[f + 0x42u],
                 (int32_t)rd32(g_mem, cup + 0x30u), (int32_t)rd32(g_mem, cup + 0x2cu));
        cpu.ecx = rd32(g_mem, FIXTURES);
        uint32_t a[1] = {f};
        uint32_t r = rt_callback(F_REMOVE, 1, a);
        if (rt_unwinding) return removed;
        cpu = saved;
        if ((r & 0xffu) != 1) {
            fprintf(stderr, "recomp: orphan fixture not removed: %s\n", line);
            continue;
        }
        fprintf(stderr, "recomp: orphan fixture removed: %s\n", line);
        removed++;
    }
    return removed;
}

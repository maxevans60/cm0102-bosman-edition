/* The name index of a season game (0.7.4 slice 32, issue 202, spec L3). */
#include "win.h"
#include "name_index_rule.h"
#include "season_names.h"

#include <stdio.h>
#include <stdlib.h>

#define INDEX 0xae2338u         /* the name index: 0x24 bytes for each nation */
#define NATION_COUNT 0xae2350u
#define ENTRY 0x24u
#define MAX_NATIONS 1024

void o_00539750(void);

typedef struct {
    const char *what;
    uint32_t table, count;      /* the table pointer and the row count */
    uint32_t row_at, weight_at, count_at;
} Table;

static const Table tables[] = {
    {"first", 0xae23f0u, 0xae2398u, 0x00, 0x0c, 0x18},
    {"second", 0xae23f4u, 0xae239cu, 0x04, 0x10, 0x1c},
    {"common", 0xae23f8u, 0xae23a0u, 0x08, 0x14, 0x20},
};

RT_WRAP(00539750, name_index_build)
{
    o_00539750();
    if (rt_unwinding || !season_game_changes()) return;
    int nations = (int)rd32(g_mem, NATION_COUNT);
    uint32_t index = rd32(g_mem, INDEX);
    if (!index || nations <= 0 || nations > MAX_NATIONS) {
        fprintf(stderr, "recomp: name index: %d nations, the index of the original stays\n", nations);
        return;
    }
    static NameRun best[MAX_NATIONS];
    for (unsigned t = 0; t < sizeof tables / sizeof tables[0]; t++) {
        const Table *tb = &tables[t];
        uint32_t at = rd32(g_mem, tb->table);
        int rows = (int)rd32(g_mem, tb->count);
        if (!at || rows <= 0) continue;
        name_index_runs(g_mem + at, rows, nations, best);
        int fixed = 0;
        for (int n = 0; n < nations; n++) {
            if (best[n].runs < 2) continue;
            uint32_t e = index + (uint32_t)n * ENTRY;
            wr32(g_mem, e + tb->row_at, (uint32_t)best[n].row);
            wr32(g_mem, e + tb->weight_at, (uint32_t)best[n].weight);
            wr32(g_mem, e + tb->count_at, (uint32_t)best[n].count);
            fixed++;
        }
        if (fixed)
            fprintf(stderr, "recomp: name index: %s names, %d nations with rows in two places take their longest "
                    "run\n", tb->what, fixed);
    }
}

/* A fix for the error box "discipline..cpp 1149" of a ban release (tools/recomp/discipline_ban.py). */
#include "win.h"
#include "season.h"
#include "../rt.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STAFF_TABLE 0xae23bcu   /* g_staff_table, 0x6e bytes a row */
#define STAFF_ROW 0x6eu

static int32_t nation_key(uint32_t row, uint32_t field)
{
    uint32_t nation = rd32(g_mem, row + field);
    return nation >= 0x10000u && nation < 0xfff00000u ? (int32_t)rd32(g_mem, nation) : -1;
}

uint32_t rt_discipline_ban_entry(uint32_t discipline, uint32_t staff)
{
    const char *off = getenv("RECOMP_BOX_FIXES");
    if (off && !strcmp(off, "off")) return 1;
    uint32_t index = rd32(g_mem, discipline + 0xcu), row = rd32(g_mem, STAFF_TABLE) + staff * STAFF_ROW;
    int count = (int16_t)rd16(g_mem, discipline + 0x12u);
    for (int i = 0; i < count; i++) {
        uint32_t e = index + 8u * (uint32_t)i;
        if (rd32(g_mem, e) != staff) continue;
        fprintf(stderr, "recomp: discipline: the international ban of staff %u was under nation %d, his nations are "
                        "%d and %d: removed\n", staff, (int32_t)rd32(g_mem, e + 4u), nation_key(row, 0x1au),
                nation_key(row, 0x1eu));
        return e;
    }
    fprintf(stderr, "recomp: discipline: the international ban of staff %u has no nation index entry (nations %d "
                    "and %d)\n", staff, nation_key(row, 0x1au), nation_key(row, 0x1eu));
    return 0;
}

/* RulingBody. */
uint32_t rt_ruling_body_held(uint32_t body, uint32_t staff)
{
    const char *off = getenv("RECOMP_BOX_FIXES");
    if (off && !strcmp(off, "off")) return 0;
    /* A season game only (as season_records.c, 0x90d2f0): the base game keeps the original's box. */
    if (!season_code_on() || (season_start_year() == SEASON_FIRST_YEAR && !season_changing_rules())) return 0;
    fprintf(stderr, "recomp: discipline: staff %u has a held ban of ruling body %d: a new entry\n", staff,
            g_mem[body + 5u]);
    return 1;
}

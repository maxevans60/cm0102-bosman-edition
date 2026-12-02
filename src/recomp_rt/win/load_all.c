/* Load every player (0.8.0 slice 9, GitHub issue 128), the rule option load_all_players. The sites are in
 * tools/recomp/load_all.py, the evidence in docs/research/2026-12-02-load-all-players-0.8.0.md.
 *
 * A new game drops most staff of the nations that are not selected (database_trim_staff_tables 0x524d70). With the
 * option it keeps every row of the database. The trim then adds V blank "virtual" players, 1 % of the kept rows (2 %
 * with a small database size), and shrinks its tables in place by realloc, with an error box when a block moves
 * (0x526073 on). The original always has room, because enough players drop out. With every player kept it needs
 * room for V more rows in the player and preferences tables, and V + 1325 blank staff rows that the extra staff of the
 * clubs did not use: without them the test at 0x525fa2 sets V to more rows than the table has. So the load of the
 * database files, which runs first, makes the rows when the option is on (rule_data_value), and the new game takes the
 * value of that load (rules_new_game).
 *
 * The trim moves the player, non-player and preferences rows forward in place, in staff order (0x525eb7..0x525f76).
 * That is safe only when each staff row points to a row at or after the place it goes to. Some databases break the
 * order (September 2005, October 2003, the Summer ones), and with no row dropped one early link out of order makes
 * later people copies of one row. So with the option the rows come from a copy of each table (rt_load_all_source).
 *
 * A save holds the tables and their counts as they are, so its load needs nothing from here. */
#include "load_all.h"
#include "rules.h"
#include "../rt.h"
#include "../rt_host.h"

#include <string.h>

uint32_t rt_load_all_players(void) { return rule_on(RULE_LOAD_ALL_PLAYERS) ? 1u : 0u; }

uint32_t rt_load_all_rows(uint32_t from_save)
{
    return !from_save && rule_data_value(RULE_LOAD_ALL_PLAYERS) ? LOAD_ALL_ROWS : 0u;
}

uint32_t load_all_reserve_extra(void) { return rt_load_all_rows(0) ? LOAD_ALL_ROWS + LOAD_ALL_SPARE : 0u; }

/* The three tables that the copy loop moves: pointer, count, row size, and the rows allocated after the count. */
static const struct { uint32_t ptr, count, size, spare; } tables[3] = {
    {0xae23c4u, 0xae236cu, 0x46u, LOAD_ALL_SPARE},
    {0xae23c0u, 0xae2368u, 0x44u, 0u},
    {0xae23c8u, 0xae2370u, 0x34u, 0u},
};
static struct { uint32_t copy, base, bytes; } held[3];

uint32_t rt_load_all_source(uint32_t table, uint32_t row)
{
    if (!rt_load_all_players()) return row;
    if (!held[table].copy) {                /* the first row of the table: nothing has moved yet */
        held[table].base = rd32(g_mem, tables[table].ptr);
        held[table].bytes = (rd32(g_mem, tables[table].count) + tables[table].spare) * tables[table].size;
        held[table].copy = rt_alloc(held[table].bytes);
        memcpy(g_mem + held[table].copy, g_mem + held[table].base, held[table].bytes);
    }
    return row - held[table].base < held[table].bytes ? row - held[table].base + held[table].copy : row;
}

void rt_load_all_copied(void)
{
    for (int i = 0; i < 3; i++)
        if (held[i].copy) rt_free(held[i].copy);
    memset(held, 0, sizeof held);
}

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
 * A save holds the tables and their counts as they are, so its load needs nothing from here. */
#include "load_all.h"
#include "rules.h"
#include "../rt.h"

uint32_t rt_load_all_players(void) { return rule_on(RULE_LOAD_ALL_PLAYERS) ? 1u : 0u; }

uint32_t rt_load_all_rows(uint32_t from_save)
{
    return !from_save && rule_data_value(RULE_LOAD_ALL_PLAYERS) ? LOAD_ALL_ROWS : 0u;
}

uint32_t load_all_reserve_extra(void) { return rt_load_all_rows(0) ? LOAD_ALL_ROWS + LOAD_ALL_SPARE : 0u; }

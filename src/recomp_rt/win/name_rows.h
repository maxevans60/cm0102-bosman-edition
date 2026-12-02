/* The reserved name rows of a game with real new players (0.8.0 slice 32, issue 208): name_rows.c. */
#ifndef NAME_ROWS_H
#define NAME_ROWS_H

#include <stdint.h>

/* Around the load of the database files (0x524d50, season_dates.c). Only that load reserves rows, and only with
 * RULE_REAL_PLAYERS on. A save holds its rows in its name tables. */
void name_rows_load_files(int begin);

/* The name rows of a real player, as game addresses for staff +4, +8 and +0xc: the first, second and common name.
 * The names are in the game's character set (CP1252), at most 50 bytes. NULL or "" is an empty name, and it gets
 * the table's own empty row. A name that the table holds keeps its row, else a reserved row takes it. Returns 1.
 * Returns 0 and writes nothing when a name is too long, or when a table has no free row (a game that was made
 * with the rule option off has none). Changes no staff record and makes no random draw. */
int name_rows_write(const char *first, const char *second, const char *common, uint32_t rows[3]);

/* The reserved rows of a table that are free, for the log and the checks: 0 first, 1 second, 2 common names. */
int name_rows_free(int table);

#endif

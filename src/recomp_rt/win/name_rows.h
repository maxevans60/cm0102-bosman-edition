/* The reserved name rows of a game with real new players (0.8.0 slice 32, issue 208): name_rows.c. */
#ifndef NAME_ROWS_H
#define NAME_ROWS_H

#include <stdint.h>

/* Around the load of the database files (0x524d50, season_dates.c). */
void name_rows_load_files(int begin);

/* The name rows of a real player, as game addresses for staff +4, +8 and +0xc: the first, second and common name. */
int name_rows_write(const char *first, const char *second, const char *common, uint32_t rows[3]);

/* The reserved rows of a table that are free, for the log and the checks: 0 first, 1 second, 2 common names. */
int name_rows_free(int table);

#endif

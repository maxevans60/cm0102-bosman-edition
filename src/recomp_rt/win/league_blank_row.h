/* The load repair of a league table with a blank row (league_blank_row.c, F535). */
#ifndef LEAGUE_BLANK_ROW_H
#define LEAGUE_BLANK_ROW_H

/* Puts the one missing club of a division back into the blank row of its table and counts its results again; the
 * count of tables repaired. */
int league_blank_row_repair(void);

#endif

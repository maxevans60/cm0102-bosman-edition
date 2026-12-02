/* The reserved rows of a name table, without game memory (0.8.0 slice 32): the rule for the runtime (name_rows.c)
 * and the test (tests/seasons/test_name_rows.c).
 *
 * A name table in memory: the rows of the data files, the reserved rows, then the 16 rows of the human managers
 * (0x528540). A reserved row has the nation NAME_ROWS_NATION, blank or written. It is below 0, so the name index
 * 0x539750 and name_index_runs pass over the row and no run of a nation changes. No data file holds this value,
 * so the rows are found again in a loaded save with no field of their own. They are written in order. */
#ifndef NAME_ROWS_RULE_H
#define NAME_ROWS_RULE_H

#include "name_index_rule.h"

#define NAME_ROW_ID 0x33u           /* s32: the row number, which the save writes for a staff record */
#define NAME_ROW_TEXT 0x33          /* the bytes of the text with its end */
#define NAME_ROWS_NATION (-3208032)
#define NAME_ROWS_WEIGHT 1          /* as a blank row of the human managers (0x528540) */
#define NAME_ROWS_MANAGERS 16       /* the last rows of a table */

typedef struct { int from, free, end; } NameRows;   /* the reserved rows, and the first one that is not written */

void name_rows_fill(unsigned char *table, int from, int count);    /* makes rows blank and reserved */
NameRows name_rows_find(const unsigned char *table, int rows);     /* rows: all rows of the table */

/* The row for a name: an equal row, else the first free row. -1 for a name that is too long and for a table with no
 * free row. *is_new is 1 for a free row. The first blank row of a table is its empty name (the original takes the
 * first blank common name, 0x53a5b0), so a name never takes that row. */
int name_rows_row(const unsigned char *table, int rows, const char *name, int *is_new);
int name_rows_left(const unsigned char *table, int rows);     /* the names that still fit */
void name_rows_put(unsigned char *table, int row, const char *name);

/* The count of rows that a random pick over the whole table may take: all rows with no reserve, else the rows
 * of the files and the written rows. When the first reserved row is the blank row of the table, the rows of the
 * files only. */
int name_rows_pick_count(const unsigned char *table, int rows);

#endif

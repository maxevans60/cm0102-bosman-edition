/* Do the rows of a .lng file still name the records of the database? (season_lng.c, season_lng_rows.c) */
#ifndef SEASON_LNG_ROWS_H
#define SEASON_LNG_ROWS_H

#include <stdint.h>

/* 1 when two names (51 bytes, cut at the first 0) are the same, byte for byte. */
int lng_same_name(const uint8_t *a, const uint8_t *b);

/* The rows of one section whose record has another name than the English .lng entry of the same row. names[i]. */
int lng_moved_rows(const uint8_t *const *names, int rows, const uint8_t *entries, uint32_t entry, int entry_rows,
                   int *first);

#endif

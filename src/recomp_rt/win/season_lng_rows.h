/* Do the rows of a .lng file still name the records of the database? (season_lng.c, season_lng_rows.c) */
#ifndef SEASON_LNG_ROWS_H
#define SEASON_LNG_ROWS_H

#include <stdint.h>

/* 1 when two names (51 bytes, cut at the first 0) are the same, byte for byte. */
int lng_same_name(const uint8_t *a, const uint8_t *b);

/* The rows of one section whose record has another name than the English .lng entry of the same row.
 * names[i]: the 51-byte name of the record of row i, NULL for a row with no record (it is never read).
 * entries: the section's entries in eng.lng, entry bytes each, entry_rows of them; a row with a record past them
 * counts too. Only the two clubs Fenix of the 3.9.68 data do not count: neighbouring rows
 * that hold each other's name (row i the entry of row i + 1 and row i + 1 the entry of row i) and the names "F\xe9nix"
 * and "F\xeanix". Any other pair of rows that holds each other's name counts. first: the first counted row, -1 for none (may be NULL). */
int lng_moved_rows(const uint8_t *const *names, int rows, const uint8_t *entries, uint32_t entry, int entry_rows,
                   int *first);

#endif

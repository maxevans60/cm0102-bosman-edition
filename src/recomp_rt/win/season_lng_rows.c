/* Do the rows of a .lng file still name the records of the database? (season_lng.c)
 *
 * The game reads a translated name by row: record i gets the names of .lng row i (database_load_language_names
 * 0x5339a0). The counts of the header say nothing of the rows themselves: an editor can delete a club and create
 * one in the same database, and every count stays the same while each later row now holds another club. The
 * records hold the English names of the data at the fit (season_lng.c), so the test is the English name of each
 * row: record i against eng.lng row i, byte for byte.
 *
 * One pattern does not count: the two clubs Fenix of the 3.9.68 data (rows 3980 and 3981, "F\xe9nix" and "F\xeanix"),
 * which the data holds in the other order than eng.lng. The original reads them so, and the base game must take the
 * same path as before (no file written). Two neighbouring rows count as that pattern only when they hold these two
 * names. Any other row that differs counts, also two neighbours that hold each other's name: a club deleted and
 * created again under its own name with one club row after it moves both rows, and the refit must run for it. */
#include "season_lng_rows.h"

#include <stddef.h>

int lng_same_name(const uint8_t *a, const uint8_t *b)
{
    for (int i = 0; i < 51; i++) {
        if (a[i] != b[i]) return 0;
        if (!a[i]) return 1;
    }
    return 1;
}

/* 1 when the name is one of the two Fenix clubs. */
static int fenix_name(const uint8_t *name)
{
    static const uint8_t first[] = {'F', 0xe9, 'n', 'i', 'x', 0}, second[] = {'F', 0xea, 'n', 'i', 'x', 0};
    return lng_same_name(name, first) || lng_same_name(name, second);
}

/* 1 when row i has a record and an entry, and the two hold the same name. */
static int fits(const uint8_t *const *names, int rows, const uint8_t *entries, uint32_t entry, int entry_rows,
                int i, int j)
{
    return i < rows && j < entry_rows && names[i] && lng_same_name(names[i], entries + (size_t)j * entry);
}

int lng_moved_rows(const uint8_t *const *names, int rows, const uint8_t *entries, uint32_t entry, int entry_rows,
                   int *first)
{
    int moved = 0;
    if (first) *first = -1;
    for (int i = 0; i < rows; i++) {
        if (!names[i] || fits(names, rows, entries, entry, entry_rows, i, i)) continue;
        /* The two Fenix rows hold each other's name: neither counts. */
        if (fits(names, rows, entries, entry, entry_rows, i, i + 1) &&
            fits(names, rows, entries, entry, entry_rows, i + 1, i) && fenix_name(names[i]) &&
            fenix_name(names[i + 1])) {
            i++;
            continue;
        }
        if (first && *first < 0) *first = i;
        moved++;
    }
    return moved;
}

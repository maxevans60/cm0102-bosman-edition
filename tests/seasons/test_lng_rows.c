/* The .lng rows against the records (src/recomp_rt/win/season_lng_rows.h, season_lng.c).
 *
 * 1. Names: the same name, an accent (a rename), a case, another name, one name the start of the other, 51 bytes
 *    with no 0, bytes after the 0 are not read.
 * 2. Rows that fit: no row moved, the first row -1.
 * 3. The two Fenix rows of the 3.9.68 data, neighbours that hold each other's name: they do not count, so the
 *    base game writes nothing. Two rows apart, or one of them with another name, they count.
 * 4. A delete and a create with equal counts: a club out at row 2, a new club last. Every row from 2 on moved.
 *    The same with a created club of the deleted club's name, also with one club after the deleted one: the pair
 *    of neighbours that it makes is no Fenix pair, so it counts. A Fenix row crossed with another club counts.
 * 5. A row with no record is never read, so it never moves. A record past the rows of the file moves, also when
 *    the bytes past the file hold its name.
 * 6. A rename at equal counts moves its row only, an accent too ("Malmo FF" to "Malm\xf6 FF"). */
#include "season_lng_rows.h"

#include <stdio.h>
#include <string.h>

#define ENTRY 0x4f
#define ROOM 16

static int fails;

static void expect(int got, int want, const char *what)
{
    if (got == want) return;
    printf("FAIL %s: %d, not %d\n", what, got, want);
    fails++;
}

static void name51(uint8_t *out, const char *s)
{
    memset(out, 0, 51);
    memcpy(out, s, strlen(s) < 51 ? strlen(s) : 51);
}

/* An eng.lng section of ENTRY-byte entries in a buffer of ROOM entries. Each entry gets junk after its name, and
 * every entry of the buffer past the file holds past (a test that reads past the file then sees a name). */
static void file_of(uint8_t *file, const char *const *names, int n, const char *past)
{
    memset(file, 0x55, (size_t)ROOM * ENTRY);
    for (int i = 0; i < ROOM; i++) name51(file + (size_t)i * ENTRY, i < n ? names[i] : past);
}

/* The records give names[0 .. given - 1]; the function sees rows of them (a read past rows sees a real name). */
static int moved_of(const char *const *records, int given, int rows, const uint8_t *file, int file_rows, int *first)
{
    uint8_t store[ROOM][51];
    const uint8_t *names[ROOM] = {0};
    for (int i = 0; i < given; i++) {
        if (records[i]) name51(store[i], records[i]), names[i] = store[i];
        else names[i] = NULL;
    }
    return lng_moved_rows(names, rows, file, ENTRY, file_rows, first);
}

static int moved(const char *const *records, int rows, const uint8_t *file, int file_rows, int *first)
{
    return moved_of(records, rows, rows, file, file_rows, first);
}

int main(void)
{
    uint8_t a[51], b[51];
    /* 1 */
    name51(a, "Arsenal"), name51(b, "Arsenal");
    expect(lng_same_name(a, b), 1, "the same name");
    name51(a, "F\xe9nix"), name51(b, "F\xeanix");
    expect(lng_same_name(a, b), 0, "an accent");
    name51(a, "Fenix"), name51(b, "FENIX");
    expect(lng_same_name(a, b), 0, "a case");
    name51(a, "Grimsby Town"), name51(b, "Grindav\xedk");
    expect(lng_same_name(a, b), 0, "another name");
    name51(a, "Bury"), name51(b, "Bury Town");
    expect(lng_same_name(a, b), 0, "one name the start of the other");
    expect(lng_same_name(b, a), 0, "one name the start of the other, turned");
    memset(a, 'x', 51), memset(b, 'x', 51);
    expect(lng_same_name(a, b), 1, "51 bytes with no 0");
    b[50] = 'y';
    expect(lng_same_name(a, b), 0, "51 bytes with no 0, the last differs");
    name51(a, "Bury"), name51(b, "Bury");
    a[10] = 'p', b[10] = 'q';
    expect(lng_same_name(a, b), 1, "bytes after the 0");

    uint8_t file[ROOM * ENTRY];
    int first;
    /* 2 */
    static const char *const base[] = {"Arsenal", "Bury", "Grimsby Town", "Grindav\xedk", "Hull City", "England"};
    file_of(file, base, 6, "Wales");
    expect(moved(base, 6, file, 6, &first), 0, "rows that fit");
    expect(first, -1, "rows that fit: first");
    /* 3 */
    static const char *const fenix_file[] = {"Arsenal", "F\xeanix", "F\xe9nix", "Hull City", "Leeds"};
    static const char *const fenix_data[] = {"Arsenal", "F\xe9nix", "F\xeanix", "Hull City", "Leeds"};
    file_of(file, fenix_file, 5, "Wales");
    expect(moved(fenix_data, 5, file, 5, &first), 0, "the two Fenix rows of 3.9.68");
    static const char *const fenix_apart[] = {"F\xeanix", "Arsenal", "F\xe9nix", "Hull City", "Leeds"};
    static const char *const fenix_apart_data[] = {"F\xe9nix", "Arsenal", "F\xeanix", "Hull City", "Leeds"};
    file_of(file, fenix_apart, 5, "Wales");
    expect(moved(fenix_apart_data, 5, file, 5, &first), 2, "two rows that hold each other's name, apart");
    static const char *const fenix_half[] = {"Arsenal", "F\xe9nix", "Fenix", "Hull City", "Leeds"};
    file_of(file, fenix_file, 5, "Wales");
    expect(moved(fenix_half, 5, file, 5, &first), 2, "one row of a pair with another name");
    expect(first, 1, "one row of a pair with another name: first");
    static const char *const fenix_last[] = {"Arsenal", "Bury", "Hull City", "Leeds", "F\xe9nix"};
    static const char *const fenix_last_file[] = {"Arsenal", "Bury", "Hull City", "Leeds", "Wales"};
    file_of(file, fenix_last_file, 5, "F\xe9nix");
    expect(moved(fenix_last, 5, file, 5, &first), 1, "the last row with the name past the file");
    /* The last record row, with more rows in the file: a pair with the row past the records is no pair. */
    static const char *const end_file[] = {"Arsenal", "Bury", "Leeds", "Hull City", "Wales"};
    static const char *const end_data[] = {"Arsenal", "Bury", "Leeds", "Wales", "Hull City"};
    file_of(file, end_file, 5, "Wales");
    expect(moved_of(end_data, 5, 4, file, 5, &first), 1, "the last record row and a file row past it");
    /* 4 */
    static const char *const swap[] = {"Arsenal", "Bury", "Grindav\xedk", "Hull City", "Bosman Town", "England"};
    file_of(file, base, 6, "Wales");
    expect(moved(swap, 6, file, 6, &first), 3, "a delete and a create: rows 2, 3 and 4 moved");
    expect(first, 2, "a delete and a create: first");
    static const char *const same[] = {"Arsenal", "Bury", "Grindav\xedk", "Hull City", "Grimsby Town", "England"};
    expect(moved(same, 6, file, 6, &first), 3, "a delete and a create of the same name");
    static const char *const short_shift[] = {"Arsenal", "Bury", "Grimsby Town", "Hull City", "Grindav\xedk",
                                              "England"};
    /* The deleted club had one club after it and comes back under its own name, so the two rows hold each other's
     * name. Only the two Fenix clubs are left out, so these rows count (before: the pair rule hid them). */
    expect(moved(short_shift, 6, file, 6, &first), 2, "a delete and a create of the same name, one club after");
    expect(first, 3, "a delete and a create of the same name, one club after: first");
    /* Two other clubs that hold each other's name are no exception: only the Fenix names are. */
    static const char *const other_file[] = {"Arsenal", "Bury", "Grimsby Town", "Hull City"};
    static const char *const other_data[] = {"Arsenal", "Grimsby Town", "Bury", "Hull City"};
    file_of(file, other_file, 4, "Wales");
    expect(moved(other_data, 4, file, 4, &first), 2, "two other rows that hold each other's name");
    /* A Fenix name crossed with another club is no exception: both rows of the pair must hold a Fenix name. */
    static const char *const mix_file[] = {"Arsenal", "Bury", "F\xeanix", "F\xe9nix"};
    static const char *const mix_data[] = {"Arsenal", "F\xeanix", "Bury", "F\xe9nix"};
    file_of(file, mix_file, 4, "Wales");
    expect(moved(mix_data, 4, file, 4, &first), 2, "a Fenix row crossed with another club");
    expect(first, 1, "a Fenix row crossed with another club: first");
    file_of(file, base, 6, "Wales");        /* the file of the cases below */
    /* 5 */
    static const char *const holes[] = {"Arsenal", NULL, "Grimsby Town", NULL, "Hull City", "England", "Wales"};
    expect(moved(holes, 6, file, 6, &first), 0, "rows with no record");
    expect(moved(holes, 7, file, 6, &first), 1, "a record past the file, its name in the bytes past it");
    expect(first, 6, "a record past the file: first");
    /* 6 */
    static const char *const renamed[] = {"Arsenal", "Bury", "Grimsby", "Grindav\xedk", "Hull City", "England"};
    expect(moved(renamed, 6, file, 6, &first), 1, "a rename");
    expect(first, 2, "a rename: first");
    static const char *const malmo_file[] = {"Arsenal", "Malmo FF", "Hull City"};
    static const char *const malmo_data[] = {"Arsenal", "Malm\xf6 FF", "Hull City"};
    file_of(file, malmo_file, 3, "Wales");
    expect(moved(malmo_data, 3, file, 3, &first), 1, "a rename of an accent");

    if (fails) return 1;
    printf("lng_rows: all passed\n");
    return 0;
}

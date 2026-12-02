/* The reserved name rows (0.8.0 slice 32, src/recomp_rt/win/name_rows_rule.h).
 *
 * 1. A table with no reserve: no free row, a name of the table is found, and the pick count is the row count.
 * 2. Names go into the reserve in order, the next search finds them, and the last row makes the table full.
 * 3. A name of a human manager (the last 16 rows) is never shared, and those rows never change.
 * 4. A table with no blank row of its own: the first reserved row stays the empty name.
 * 5. The name index of every nation is the same before and after.
 * 6. 50 bytes fit, 51 do not. A written row keeps its number, its nation mark and the weight. */
#include "name_rows_rule.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int fails;

static void expect(int got, int want, const char *what)
{
    if (got == want) return;
    printf("FAIL %s: %d, not %d\n", what, got, want);
    fails++;
}

#define FILE_ROWS 6
#define ALL(n) (FILE_ROWS + (n) + NAME_ROWS_MANAGERS)

static unsigned char *make(int blank, int reserve)
{
    static const char *names[FILE_ROWS] = {"Ann", "Bob", "", "Cid", "Dan", "Eve"};
    static const int nations[FILE_ROWS] = {0, 0, -2, 1, -1, 2};
    unsigned char *t = calloc((size_t)ALL(reserve), NAME_ROW_SIZE);
    for (int i = 0; i < ALL(reserve); i++) {
        unsigned char *r = t + (size_t)i * NAME_ROW_SIZE;
        int n = i < FILE_ROWS ? nations[i] : -1;
        memcpy(r + NAME_ROW_ID, &i, sizeof i);
        memcpy(r + NAME_ROW_NATION, &n, sizeof n);
        r[NAME_ROW_WEIGHT] = 1;
        if (i < FILE_ROWS) strcpy((char *)r, *names[i] || blank ? names[i] : "Fay");
    }
    memset(t + FILE_ROWS * NAME_ROW_SIZE, 0xcd, (size_t)reserve * NAME_ROW_SIZE);     /* the block is not cleared */
    name_rows_fill(t, FILE_ROWS, reserve);
    strcpy((char *)t + (size_t)(ALL(reserve) - 1) * NAME_ROW_SIZE, "Manager");
    return t;
}

static int add(unsigned char *t, int rows, const char *name, int want_new)
{
    int is_new, row = name_rows_row(t, rows, name, &is_new);
    expect(is_new, want_new, name);
    if (is_new) name_rows_put(t, row, name);
    return row;
}

static int free_rows(const unsigned char *t, int rows)
{
    return name_rows_left(t, rows);
}

int main(void)
{
    char s50[51], s51[52], text[16];
    memset(s50, 'x', 50), s50[50] = 0;
    memset(s51, 'x', 51), s51[51] = 0;

    unsigned char *t = make(1, 0);
    expect(free_rows(t, ALL(0)), 0, "no reserve: free rows");
    expect(add(t, ALL(0), "Cid", 0), 3, "no reserve: a name of the table");
    expect(add(t, ALL(0), "Zoe", 0), -1, "no reserve: a new name");
    expect(add(t, ALL(0), "", 0), 2, "no reserve: the empty name");
    expect(name_rows_pick_count(t, ALL(0)), ALL(0), "no reserve: pick count");
    free(t);

    for (int n = 1; n <= 40; n++) {
        t = make(1, n);
        unsigned char *before = malloc((size_t)ALL(n) * NAME_ROW_SIZE);
        memcpy(before, t, (size_t)ALL(n) * NAME_ROW_SIZE);
        NameRun a[3], b[3];
        name_index_runs(t, ALL(n), 3, a);
        expect(name_rows_pick_count(t, ALL(n)), FILE_ROWS, "pick count, none written");
        for (int i = 0; i < n; i++) {
            expect(free_rows(t, ALL(n)), n - i, "free rows");
            snprintf(text, sizeof text, "Name %d", i);
            expect(add(t, ALL(n), text, 1), FILE_ROWS + i, "a new name");
            expect(add(t, ALL(n), text, 0), FILE_ROWS + i, "the same name");
            expect(name_rows_pick_count(t, ALL(n)), FILE_ROWS + i + 1, "pick count");
        }
        expect(add(t, ALL(n), "Zoe", 0), -1, "a full table");
        expect(add(t, ALL(n), "Manager", 0), -1, "a manager's name");
        expect(add(t, ALL(n), "", 0), 2, "the empty name");
        name_index_runs(t, ALL(n), 3, b);
        expect(memcmp(a, b, sizeof a), 0, "the name index");
        expect(memcmp(t, before, FILE_ROWS * NAME_ROW_SIZE), 0, "the file rows");
        expect(memcmp(t + (size_t)(FILE_ROWS + n) * NAME_ROW_SIZE, before + (size_t)(FILE_ROWS + n) * NAME_ROW_SIZE,
                      NAME_ROWS_MANAGERS * NAME_ROW_SIZE), 0, "the manager rows");
        for (int i = FILE_ROWS; i < FILE_ROWS + n; i++)
            expect(memcmp(t + (size_t)i * NAME_ROW_SIZE + NAME_ROW_ID, before + (size_t)i * NAME_ROW_SIZE + NAME_ROW_ID,
                          NAME_ROW_SIZE - NAME_ROW_ID), 0, "number, nation and weight");
        free(before);
        free(t);
    }

    t = make(0, 3);
    expect(free_rows(t, ALL(3)), 2, "no blank row in the file: free rows");
    expect(name_rows_pick_count(t, ALL(3)), FILE_ROWS, "no blank row in the file: pick count");
    expect(add(t, ALL(3), "", 0), FILE_ROWS, "no blank row in the file: the empty name");
    expect(add(t, ALL(3), "Zoe", 1), FILE_ROWS + 1, "no blank row in the file: first name");
    expect(free_rows(t, ALL(3)), 1, "no blank row in the file: free rows after one");
    expect(name_rows_pick_count(t, ALL(3)), FILE_ROWS, "no blank row in the file: pick count after one");
    expect(add(t, ALL(3), "Yan", 1), FILE_ROWS + 2, "no blank row in the file: second name");
    expect(free_rows(t, ALL(3)), 0, "no blank row in the file: no free rows");
    expect(name_rows_pick_count(t, ALL(3)), FILE_ROWS, "no blank row in the file: pick count when full");
    expect(add(t, ALL(3), "Xia", 0), -1, "no blank row in the file: full");
    expect(add(t, ALL(3), "", 0), FILE_ROWS, "no blank row in the file: the empty name stays");
    free(t);

    t = make(1, 2);
    expect(add(t, ALL(2), s51, 0), -1, "51 bytes");
    expect(add(t, ALL(2), s50, 1), FILE_ROWS, "50 bytes");
    expect(add(t, ALL(2), s50, 0), FILE_ROWS, "50 bytes again");
    free(t);

    if (!fails) printf("name rows: ok\n");
    return fails != 0;
}

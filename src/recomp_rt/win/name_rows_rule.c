/* The reserved name rows (0.8.0 slice 32), without game memory: name_rows_rule.h. */
#include "name_rows_rule.h"

#include <string.h>

static const unsigned char *row_at(const unsigned char *table, int i) { return table + (size_t)i * NAME_ROW_SIZE; }

static int reserved(const unsigned char *row)
{
    int v;
    memcpy(&v, row + NAME_ROW_NATION, sizeof v);
    return v == NAME_ROWS_NATION;
}

void name_rows_fill(unsigned char *table, int from, int count)
{
    int nation = NAME_ROWS_NATION;
    for (int i = from; i < from + count; i++) {
        unsigned char *r = table + (size_t)i * NAME_ROW_SIZE;
        memset(r, 0, NAME_ROW_SIZE);
        memcpy(r + NAME_ROW_ID, &i, sizeof i);
        memcpy(r + NAME_ROW_NATION, &nation, sizeof nation);
        r[NAME_ROW_WEIGHT] = NAME_ROWS_WEIGHT;
    }
}

NameRows name_rows_find(const unsigned char *table, int rows)
{
    int end = rows > NAME_ROWS_MANAGERS ? rows - NAME_ROWS_MANAGERS : 0;
    int lo = 0, hi = end;                   /* the first reserved row: the reserve is the end of 0..end */
    while (lo < hi) {
        int mid = lo + (hi - lo) / 2;
        if (reserved(row_at(table, mid))) hi = mid;
        else lo = mid + 1;
    }
    NameRows r = {lo, lo, end};
    if (lo == end) return r;
    /* Row `from` stays blank for ever in a table with no other blank row, so the search starts after it. */
    lo++;
    hi = end;
    while (lo < hi) {
        int mid = lo + (hi - lo) / 2;
        if (!row_at(table, mid)[0]) hi = mid;
        else lo = mid + 1;
    }
    r.free = lo == r.from + 1 && !row_at(table, r.from)[0] ? r.from : lo;
    return r;
}

static int empty_row(const unsigned char *table, int end)
{
    for (int i = 0; i < end; i++)
        if (!row_at(table, i)[0]) return i;
    return -1;
}

int name_rows_row(const unsigned char *table, int rows, const char *name, int *is_new)
{
    NameRows r = name_rows_find(table, rows);
    size_t size = strlen(name) + 1;
    *is_new = 0;
    if (size > NAME_ROW_TEXT) return -1;
    int empty = empty_row(table, r.end);
    if (size == 1) return empty;
    for (int i = 0; i < r.free; i++)
        if (!memcmp(row_at(table, i), name, size)) return i;
    int row = r.free == empty ? r.free + 1 : r.free;
    if (row >= r.end) return -1;
    *is_new = 1;
    return row;
}

void name_rows_put(unsigned char *table, int row, const char *name)
{
    unsigned char *r = table + (size_t)row * NAME_ROW_SIZE;
    memset(r, 0, NAME_ROW_TEXT);
    memcpy(r, name, strlen(name));
}

int name_rows_left(const unsigned char *table, int rows)
{
    NameRows r = name_rows_find(table, rows);
    return r.end - r.free - (r.free < r.end && r.free == empty_row(table, r.end));
}

int name_rows_pick_count(const unsigned char *table, int rows)
{
    NameRows r = name_rows_find(table, rows);
    if (r.from == r.end) return rows;
    return row_at(table, r.from)[0] ? r.free : r.from;
}

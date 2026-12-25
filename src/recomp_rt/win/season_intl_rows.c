/* The host fields that the original's fixed host rows leave unset (0.6.2 open item 103). */
#include "season_intl.h"

#include <string.h>

int season_intl_rows_clean(uint8_t *rows, int count)
{
    int changed = 0;
    for (int i = 0; i < count; i++) {
        uint8_t *row = rows + (size_t)i * SEASON_INTL_ROW_SIZE;
        if (row[SEASON_INTL_ROW_CHOICE] != SEASON_INTL_CHOICE_FIXED) continue;
        uint8_t *rest = row + SEASON_INTL_ROW_PAIRS + 2 * 4, none[4 * 4];
        memset(none, 0xff, sizeof none);
        if (!memcmp(rest, none, sizeof none)) continue;
        memcpy(rest, none, sizeof none);
        changed++;
    }
    return changed;
}

/* ---- The table's host at the draw of an edition of 2001/02 (0.6.2 item 181) ---- A 2001 game keeps the original's
 * rows until its first season change. */

static int32_t field(const uint8_t *row, int k)
{
    int32_t v;
    memcpy(&v, row + SEASON_INTL_ROW_PAIRS + 4 * k, 4);
    return v;
}

static void put_field(uint8_t *row, int k, int32_t v) { memcpy(row + SEASON_INTL_ROW_PAIRS + 4 * k, &v, 4); }

/* 1 when the valid hosts of fields from..to of a row are the n hosts of ids, in any order. */
static int same_hosts(const uint8_t *row, int from, int to, const int32_t *ids, int n)
{
    int count = 0;
    for (int k = from; k < to; k++) {
        int32_t v = field(row, k), in = 0;
        if (v < 0) continue;
        for (int j = 0; j < n && !in; j++) in = ids[j] == v;
        if (!in) return 0;
        count++;
    }
    return count == n;
}

static int unset(const uint8_t *row, int from, int to)
{
    for (int k = from; k < to; k++)
        if (field(row, k) != -1) return 0;
    return 1;
}

int season_intl_row_draw_hosts(uint8_t *row, const int32_t *ids, int n)
{
    if (n < 1 || n > 2 || row[SEASON_INTL_ROW_CHOICE] != SEASON_INTL_CHOICE_FIXED || !unset(row, 2, 6) ||
        same_hosts(row, 0, 2, ids, n))
        return 0;
    for (int k = 0; k < 2; k++) put_field(row, 2 + k, k < n ? ids[k] : -1);
    row[SEASON_INTL_ROW_CHOICE] = 1;
    return 1;
}

int season_intl_row_undo_draw_hosts(uint8_t *row, const int32_t *ids, int n)
{
    if (n < 1 || n > 2 || row[SEASON_INTL_ROW_CHOICE] != 1 || !unset(row, 4, 6) || !same_hosts(row, 2, 4, ids, n) ||
        unset(row, 0, 2) || same_hosts(row, 0, 2, ids, n))
        return 0;
    for (int k = 2; k < 4; k++) put_field(row, k, -1);
    row[SEASON_INTL_ROW_CHOICE] = SEASON_INTL_CHOICE_FIXED;
    return 1;
}

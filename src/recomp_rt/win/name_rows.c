/* Name rows for real new players (0.8.0 slice 32, issue 208; docs/research/2026-12-02-name-rows-0.8.0.md).
 *
 * The name of a person is three pointers to rows of the first, second and common name tables (staff +4, +8, +0xc).
 * The original never adds a name: a new player gets rows that are there. The tables get their size at the load of
 * the database 0x528540, in one memory block (the sites 0x52997b, 0x52999e and 0x5299c1, tools/recomp/name_rows.py):
 * the rows of the file, and 16 rows at the end for the human managers. With RULE_REAL_PLAYERS on, a new game
 * reserves blank rows between the two. The save writes whole tables (0x52eb10 to 0x52f062 with 0x550950, 60
 * bytes a row), and its index.dat holds the row counts, so a loaded save gets the same rows. With the option off
 * the tables have their old size and nothing is written.
 *
 * The reserve is enough for the list of slice 31 in a database that holds none of its names (3,756 players: 1,950
 * first, 3,280 second and 482 common names), with room for a longer list. It is fixed when a game is made. */
#include "win.h"
#include "name_rows.h"
#include "name_rows_rule.h"
#include "rules.h"

#include <stdio.h>

#define TABLES 3
static const struct { const char *what; uint32_t table, count; int reserve; } tables[TABLES] = {
    {"first", 0xae23f0u, 0xae2398u, 2560},
    {"second", 0xae23f4u, 0xae239cu, 4096},
    {"common", 0xae23f8u, 0xae23a0u, 1024},
};

static int loading;             /* the load of the database files runs, with the rule option on */
static int sized[TABLES];       /* the rows that this load added to the size of the table */

void name_rows_load_files(int begin)
{
    loading = begin && rule_data_value(RULE_REAL_PLAYERS);
    for (int t = 0; t < TABLES; t++) sized[t] = 0;
}

/* The sizing sites of 0x528540: the rows to add to the count of the file. */
uint32_t rt_name_rows_extra(uint32_t table)
{
    sized[table] = loading ? tables[table].reserve : 0;
    return (uint32_t)sized[table];
}

/* db_files_read_names, cdecl (file, stream flag, table, index entry): called by 0x528540 for the three tables. The rows
 * after those of the file become the reserve (the block is not cleared). The links of 0x5315a0 come later. */
void o_00550860(void);
RT_WRAP(00550860, read_names)
{
    uint32_t at = rd32(g_mem, cpu.esp + 12), entry = rd32(g_mem, cpu.esp + 16);
    int rows = (int)rd32(g_mem, entry + 0x37u);
    o_00550860();
    if (rt_unwinding || !cpu.eax) return;
    for (int t = 0; t < TABLES; t++) {
        if (!sized[t] || at != rd32(g_mem, tables[t].table)) continue;
        name_rows_fill(g_mem + at, rows, sized[t]);
        fprintf(stderr, "recomp: name rows: %d blank %s name rows from row %d\n", sized[t], tables[t].what, rows);
        sized[t] = 0;
    }
}

static unsigned char *table_of(int t, int *rows)
{
    uint32_t at = rd32(g_mem, tables[t].table);
    *rows = (int)rd32(g_mem, tables[t].count);
    return at && *rows > 0 ? g_mem + at : NULL;
}

int name_rows_free(int t)
{
    int rows;
    const unsigned char *table = table_of(t, &rows);
    if (!table) return 0;
    return name_rows_left(table, rows);
}

int name_rows_write(const char *first, const char *second, const char *common, uint32_t out[3])
{
    const char *names[TABLES] = {first ? first : "", second ? second : "", common ? common : ""};
    int row[TABLES], is_new[TABLES], rows;
    for (int t = 0; t < TABLES; t++) {
        const unsigned char *table = table_of(t, &rows);
        row[t] = table ? name_rows_row(table, rows, names[t], &is_new[t]) : -1;
        if (row[t] < 0) {
            fprintf(stderr, "recomp: name rows: no %s name row for \"%s\" (%d free)\n", tables[t].what, names[t],
                    name_rows_free(t));
            return 0;
        }
    }
    for (int t = 0; t < TABLES; t++) {
        unsigned char *table = table_of(t, &rows);
        if (is_new[t]) name_rows_put(table, row[t], names[t]);
        out[t] = rd32(g_mem, tables[t].table) + (uint32_t)row[t] * NAME_ROW_SIZE;
    }
    return 1;
}

/* The picks over a whole table. A random pick for a nation with no names of its own can take any row of the first
 * and second name tables: up to row 32,767 in 0x539b90, 0x53a0e0, 0x539c60 and 0x53a1b0 (rand has 15 bits), any
 * row in the virtual player 0x90e0a0. A table of a custom database can be shorter than that. In the call the
 * counts leave out the blank rows, so a pick gives a name. Nothing else reads the counts in these functions. A
 * table with no reserve keeps its count. */
static uint32_t second_limit;   /* in a pick with a reserve: the count of second names that it may take */

/* 0x539db1: for a nation with no language group 0x539c60 draws with the count of first names and takes the row of
 * the second name table (0x539dd9). With a reserve the draw stays in the rows with a name of both tables. */
uint32_t rt_name_rows_first_limit(uint32_t first)
{
    return second_limit && second_limit < first ? second_limit : first;
}

static void pick(void (*original)(void))
{
    static int inside;      /* the virtual player calls two of the other picks */
    uint32_t old[2];
    if (inside) {
        original();
        return;
    }
    for (int t = 0; t < 2; t++) {
        int rows;
        const unsigned char *table = table_of(t, &rows);
        old[t] = (uint32_t)rows;
        if (!table) continue;
        uint32_t limit = (uint32_t)name_rows_pick_count(table, rows);
        if (limit != old[t]) wr32(g_mem, tables[t].count, limit);
        if (t == 1) second_limit = limit != old[t] ? limit : 0;
    }
    inside = 1;
    original();
    inside = 0;
    second_limit = 0;
    for (int t = 0; t < 2; t++)
        if (rd32(g_mem, tables[t].count) != old[t]) wr32(g_mem, tables[t].count, old[t]);
}

void o_00539b90(void);
void o_0053a0e0(void);
void o_00539c60(void);
void o_0053a1b0(void);
void o_0090e0a0(void);
RT_WRAP(00539b90, pick_first_name_by_weight) { pick(o_00539b90); }
RT_WRAP(0053a0e0, pick_second_name_by_weight) { pick(o_0053a0e0); }
RT_WRAP(00539c60, pick_first_name_for_nation) { pick(o_00539c60); }
RT_WRAP(0053a1b0, pick_second_name_for_nation) { pick(o_0053a1b0); }
RT_WRAP(0090e0a0, create_virtual_player) { pick(o_0090e0a0); }

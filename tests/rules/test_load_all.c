/* Test of load every player (src/recomp_rt/win/load_all.c): the spare rows, and the copy loop of the trim 0x524d70
 * (0x525eb7..0x525f76) with links out of order. */
#include "load_all.h"
#include "rules.h"
#include "../../src/recomp_rt/rt.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures, on, data_on, blocks;
static uint32_t top = 0x1000u;
uint8_t *g_mem;
int rule_on(int id) { return id == RULE_LOAD_ALL_PLAYERS && on; }
int rule_data_value(int id) { return id == RULE_LOAD_ALL_PLAYERS && data_on; }
uint32_t rt_alloc(uint32_t n) { uint32_t a = top; top += n + 16; blocks++; return a; }
void rt_free(uint32_t a) { if (a) blocks--; }

#define CHECK(cond) do { if (!(cond)) { printf("FAIL line %d: %s\n", __LINE__, #cond); failures++; } } while (0)
#define N 200

/* Moves n rows as the loop does and gives the count of wrong rows. link[i] is the row of staff i. */
static int copy(uint32_t table, uint32_t ptr, uint32_t count, uint32_t size, const int *link)
{
    uint32_t base = rt_alloc((N + LOAD_ALL_SPARE) * size);
    blocks--;
    wr32(g_mem, ptr, base);
    wr32(g_mem, count, N);
    for (uint32_t i = 0; i < N; i++) memset(g_mem + base + i * size, (int)i + 1, size);
    for (uint32_t i = 0; i < N; i++) {
        uint32_t from = rt_load_all_source(table, base + (uint32_t)link[i] * size);
        memmove(g_mem + base + i * size, g_mem + from, size);
    }
    int wrong = 0;
    for (uint32_t i = 0; i < N; i++)
        for (uint32_t k = 0; k < size; k++)
            if (g_mem[base + i * size + k] != (uint8_t)(link[i] + 1)) { wrong++; break; }
    CHECK(rt_load_all_source(table, base - 4u) == base - 4u);    /* a row of another place stays */
    rt_load_all_copied();
    return wrong;
}

static int copy_all(const int *link)
{
    return copy(0, 0xae23c4u, 0xae236cu, 0x46u, link) + copy(1, 0xae23c0u, 0xae2368u, 0x44u, link) +
           copy(2, 0xae23c8u, 0xae2370u, 0x34u, link);
}

int main(void)
{
    g_mem = calloc(1, 64u << 20);
    if (!g_mem) return 2;
    /* The spare rows: only with the option, and not at the load of a save. */
    on = 1;
    CHECK(rt_load_all_players() == 1 && rt_load_all_rows(0) == 0 && load_all_reserve_extra() == 0);
    data_on = 1;
    on = 0;
    CHECK(rt_load_all_players() == 0 && rt_load_all_rows(0) == 16384 && rt_load_all_rows(1) == 0);
    CHECK(load_all_reserve_extra() == 16384 + 1325);
    CHECK(185164u + 46000u + 20000u < LOAD_ALL_ROWS * 50u);      /* 2 % of the kept rows of the largest database fit */

    int order[N], shift[N], back[N], twice[N];
    for (int i = 0; i < N; i++) {
        order[i] = i;
        shift[i] = (i + N - 1) % N;          /* the first staff has the last row: each row goes one place on */
        back[i] = N - 1 - i;
        twice[i] = i == 7 ? 6 : i;           /* two staff with one row */
    }
    CHECK(copy_all(order) == 0);
    CHECK(copy_all(shift) == 3 * (N - 1) && blocks == 0);        /* off: the fault of the original, no copy */
    on = 1;
    CHECK(copy_all(order) == 0 && copy_all(shift) == 0 && copy_all(back) == 0 && copy_all(twice) == 0);
    CHECK(blocks == 0);
    free(g_mem);
    printf(failures ? "load_all: %d checks failed\n" : "load_all: all checks passed\n", failures);
    return failures != 0;
}

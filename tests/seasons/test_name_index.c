/* The name index rule (0.7.4 slice 32, issue 202, src/recomp_rt/win/name_index_rule.c): each nation takes the longest
 * run of its rows in a name table, and a nation with all its rows in one run changes nothing. 1. */
#include "name_index_rule.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int fails;

static void expect(int got, int want, const char *what)
{
    if (got != want) {
        printf("FAIL %s: %d, not %d\n", what, got, want);
        fails++;
    }
}

#define NATIONS 6

static unsigned char *make(const int *nations, const int *weights, int rows)
{
    unsigned char *t = calloc(rows ? (size_t)rows : 1, NAME_ROW_SIZE);
    for (int i = 0; i < rows; i++) {
        unsigned char *r = t + (size_t)i * NAME_ROW_SIZE;
        memcpy(r + NAME_ROW_NATION, &nations[i], sizeof nations[i]);
        r[NAME_ROW_WEIGHT] = (unsigned char)(signed char)weights[i];
    }
    return t;
}

static void check_run(const NameRun *b, int n, int row, int count, int weight, int runs, const char *what)
{
    char w[96];
    snprintf(w, sizeof w, "%s: nation %d row", what, n);
    expect(b[n].row, row, w);
    snprintf(w, sizeof w, "%s: nation %d count", what, n);
    expect(b[n].count, count, w);
    snprintf(w, sizeof w, "%s: nation %d weight", what, n);
    expect(b[n].weight, weight, w);
    snprintf(w, sizeof w, "%s: nation %d runs", what, n);
    expect(b[n].runs, runs, w);
}

int main(void)
{
    NameRun b[NATIONS];
    /* 1. sorted, with two rows of no nation first (the reserve rows of the data) */
    {
        int n[] = {-2, -2, 0, 0, 1, 2, 2, 2, 4};
        int w[] = {1, 1, 5, 3, 7, 1, 1, 1, 9};
        unsigned char *t = make(n, w, 9);
        name_index_runs(t, 9, NATIONS, b);
        check_run(b, 0, 2, 2, 8, 1, "sorted");
        check_run(b, 1, 4, 1, 7, 1, "sorted");
        check_run(b, 2, 5, 3, 3, 1, "sorted");
        check_run(b, 3, 0, 0, 0, 0, "sorted");
        check_run(b, 4, 8, 1, 9, 1, "sorted");     /* the last run of the table counts */
        free(t);
    }
    /* 2. Poland-like: 5 rows of nation 1, then nation 2, then single rows of nation 1 at the end */
    {
        int n[] = {0, 1, 1, 1, 1, 1, 2, 2, 3, 1, 4, 1};
        int w[] = {1, 2, 2, 2, 2, 2, 1, 1, 1, 9, 1, 9};
        unsigned char *t = make(n, w, 12);
        name_index_runs(t, 12, NATIONS, b);
        check_run(b, 1, 1, 5, 10, 3, "split");
        check_run(b, 0, 0, 1, 1, 1, "split");
        check_run(b, 4, 10, 1, 1, 1, "split");
        free(t);
    }
    /* 3. rows with no nation inside a run */
    {
        int n[] = {3, 3, -1, 3, -2, NATIONS, 3, 5};
        int w[] = {1, 1, 100, 1, 100, 100, 1, 4};
        unsigned char *t = make(n, w, 8);
        name_index_runs(t, 8, NATIONS, b);
        check_run(b, 3, 0, 4, 4, 1, "no nation");
        check_run(b, 5, 7, 1, 4, 1, "no nation");
        free(t);
    }
    /* 4. a tie goes to the first run */
    {
        int n[] = {2, 2, 4, 2, 2};
        int w[] = {1, 1, 1, 5, 5};
        unsigned char *t = make(n, w, 5);
        name_index_runs(t, 5, NATIONS, b);
        check_run(b, 2, 0, 2, 2, 2, "tie");
        free(t);
    }
    /* 5. negative weights, an empty table */
    {
        int n[] = {1, 1};
        int w[] = {-3, 5};
        unsigned char *t = make(n, w, 2);
        name_index_runs(t, 2, NATIONS, b);
        check_run(b, 1, 0, 2, 2, 1, "signed weight");
        free(t);
        name_index_runs(NULL, 0, NATIONS, b);
        check_run(b, 1, 0, 0, 0, 0, "empty");
    }
    if (fails) {
        printf("name_index_test: %d failures\n", fails);
        return 1;
    }
    printf("name_index_test: ok\n");
    return 0;
}

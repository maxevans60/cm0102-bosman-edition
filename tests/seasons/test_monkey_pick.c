/* The action chooser of the monkey manager (src/recomp_rt/win/monkey_pick.c, speed track H5). */
#include "monkey_pick.h"

#include <stdio.h>

static int fails;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); fails++; } } while (0)

int main(void)
{
    /* The same seed gives the same choices: a box replays. */
    int w[5] = {6, 0, 3, 1, 10};
    uint64_t a = 42, b = 42, c = 43;
    int same = 1, differ = 0;
    for (int i = 0; i < 1000; i++) {
        int x = monkey_choose(&a, w, 5), y = monkey_choose(&b, w, 5), z = monkey_choose(&c, w, 5);
        if (x != y) same = 0;
        if (x != z) differ = 1;
    }
    CHECK(same);
    CHECK(differ);

    /* A weight of 0 is never picked, and the shares follow the weights. */
    int seen[5] = {0};
    uint64_t s = 7;
    for (int i = 0; i < 200000; i++) {
        int k = monkey_choose(&s, w, 5);
        CHECK(k >= 0 && k < 5);
        if (k >= 0 && k < 5) seen[k]++;
    }
    CHECK(seen[1] == 0);
    for (int k = 0; k < 5; k++) {
        double want = 200000.0 * w[k] / 20.0;
        CHECK(seen[k] >= want * 0.95 - 1 && seen[k] <= want * 1.05 + 1);
    }

    /* No weight above 0: no choice. Negative weights count as 0. */
    int none[3] = {0, -4, 0};
    CHECK(monkey_choose(&s, none, 3) == -1);
    CHECK(monkey_choose(&s, none, 0) == -1);
    int one[3] = {0, -1, 5};
    for (int i = 0; i < 100; i++) CHECK(monkey_choose(&s, one, 3) == 2);

    /* monkey_below stays in range, and gives 0 for an empty range. */
    for (int i = 0; i < 10000; i++) {
        int k = monkey_below(&s, 7);
        CHECK(k >= 0 && k < 7);
    }
    CHECK(monkey_below(&s, 0) == 0);

    /* The stream is fixed: a change of the generator changes every logged run, so it must be on purpose. */
    uint64_t f = 1;
    CHECK(monkey_next(&f) == 0x910a2dec89025cc1ull);

    if (fails) return 1;
    printf("monkey_pick: ok\n");
    return 0;
}

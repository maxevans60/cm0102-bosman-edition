/* The halves of the Champions League group draw (fault F525, season_cl_halves.h).
 *
 * run_draw is the original's draw of the halves and the groups as EuropeanCup::draw_phase1_groups 0x585290 reads
 * (0x585528..0x5856c3), with the same random calls in the same order. With guard 0 it is the original. With guard 1
 * the pick and the half of a club come from clh_pick and clh_half. For 100000 random sets of 32 clubs (4 pots of 8, nations of
 * up to 4 clubs, so partners in earlier pots) and the same random numbers, the test checks:
 *   1. a draw that the original finishes comes out the same with the guard (every half, every group);
 *   2. a draw that the original does not finish (a club put in no group: the empty group row) finishes with the guard,
 *      when a draw can be finished at all from the start (clh_go of the empty state);
 *   3. enough sets fail in the original and enough pass, so that the test means something. */
#include "season_cl_halves.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int fails;
#define CHECK(c, ...)                                                                                                  \
    do {                                                                                                               \
        if (!(c)) {                                                                                                    \
            fails++;                                                                                                   \
            if (fails < 20) {                                                                                          \
                printf("FAIL %d: ", __LINE__);                                                                         \
                printf(__VA_ARGS__);                                                                                   \
                printf("\n");                                                                                          \
            }                                                                                                          \
        }                                                                                                              \
    } while (0)

static uint64_t rs;
static uint32_t rnd(uint32_t n)
{
    rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17;
    return n > 0 ? (uint32_t)((rs >> 11) % n) : 0;
}

typedef struct {
    int8_t half[CLH_N];
    int8_t group[CLH_N];     /* the group (0 to 7) of each club, -1 = in no group */
    int placed_all;
    int changed;             /* picks and halves the guard changed */
} Draw;

static void run_draw(const int *partner, uint64_t seed, int guard, Draw *d)
{
    memset(d, 0, sizeof *d);
    memset(d->group, -1, sizeof d->group);
    Clh s;
    memset(&s, 0, sizeof s);
    int used[4][3] = {{0}};
    rs = seed * 2654435761u + 88172645463325252ull;
    clh_new_draw();
    for (int pot = 0; pot < 4; pot++) {
        for (int k = 0; k < 8; k++) {
            int i, again = 0;
            do {
                i = pot * 8 + (int)rnd(8);
                if (guard) {
                    int j = clh_pick(&s, partner, i);
                    d->changed += j != i;
                    i = j;
                }
                again = (int)(s.placed >> i & 1);
            } while (again);
            if (!s.half[i]) {
                int c2 = clh_left(&s, pot, 2), c1 = clh_left(&s, pot, 1);
                int orig = (int)rnd((uint32_t)(c2 + c1)) < c2 ? 2 : 1, half = orig;
                if (guard) half = clh_half(&s, partner, i, orig);
                d->changed += half != orig;
                s.half[i] = (int8_t)half;
            }
            int h = s.half[i];
            int p = partner[i];
            if (p >= 0 && !(s.placed >> p & 1)) {
                if (p / 8 != pot || clh_left(&s, pot, 3 - h) > 0) s.half[p] = (int8_t)(3 - h);
            }
            if (used[pot][h] < 4) {
                d->group[i] = (int8_t)((h == 1 ? 0 : 4) + used[pot][h]);
                used[pot][h]++;
                s.placed |= 1u << i;
            }
        }
    }
    memcpy(d->half, s.half, sizeof d->half);
    d->placed_all = s.placed == 0xffffffffu;
}

/* A set of 32 clubs: the sorted order is random, nations have 1 to 4 clubs (England, Spain, Italy, Germany: 3 or 4). */
static void make_partners(int *partner)
{
    int nat[CLH_N], n = 0, id = 0;
    while (n < CLH_N) {
        int size = id < 4 ? 3 + (int)rnd(2) : 1 + (int)rnd(2);
        for (int k = 0; k < size && n < CLH_N; k++) nat[n++] = id;
        id++;
    }
    for (int i = CLH_N - 1; i > 0; i--) {
        int j = (int)rnd((uint32_t)i + 1), t = nat[i];
        nat[i] = nat[j];
        nat[j] = t;
    }
    for (int i = 0; i < CLH_N; i++) partner[i] = -1;
    for (int i = 0; i < CLH_N; i++)                       /* 0x58544c..0x585496 */
        for (int j = i + 1; partner[i] < 0 && j < CLH_N; j++)
            if (partner[j] < 0 && nat[j] == nat[i]) partner[i] = j, partner[j] = i;
}

int main(void)
{
    long sets = getenv("CLH_SETS") ? atol(getenv("CLH_SETS")) : 100000, old_ok = 0, old_fail = 0, same = 0, fixed = 0, infeasible = 0, changed_ok_draws = 0, no_search = 0;
    for (long s = 1; s <= sets; s++) {
        int partner[CLH_N];
        rs = (uint64_t)s * 0x9e3779b97f4a7c15ull + 1;
        for (int k = 0; k < 8; k++) rnd(2);
        make_partners(partner);
        Draw a, b;
        run_draw(partner, (uint64_t)s, 0, &a);
        run_draw(partner, (uint64_t)s, 1, &b);
        Clh none;
        memset(&none, 0, sizeof none);
        clh_new_draw();
        int feasible = clh_go(&none, partner, 0);
        if (a.placed_all) {
            old_ok++;
            int eq = !memcmp(a.half, b.half, sizeof a.half) && !memcmp(a.group, b.group, sizeof a.group) && b.placed_all;
            CHECK(eq && !b.changed, "set %ld: the original finished the draw and the guard changed it (changed %d)", s, b.changed);
            same += eq;
            changed_ok_draws += b.changed != 0;
        } else {
            old_fail++;
            if (!feasible) {
                infeasible++;
                continue;
            }
            CHECK(b.placed_all, "set %ld: the original fails and the guard does not finish the draw", s);
            fixed += b.placed_all;
            if (!b.placed_all) no_search++;
        }
    }
    printf("sets %ld: the original finished %ld (guard identical %ld, changed %ld), failed %ld (guard finished %ld, no start "
           "possible %ld)\n", sets, old_ok, same, changed_ok_draws, old_fail, fixed, infeasible);
    CHECK(old_fail >= 500, "too few failing sets (%ld): the test does not reach the fault", old_fail);
    CHECK(old_ok >= 1000, "too few finished sets (%ld)", old_ok);
    if (fails) printf("%d checks failed\n", fails);
    else printf("OK\n");
    return fails != 0;
}

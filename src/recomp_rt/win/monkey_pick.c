/* The choices of the monkey manager: see monkey_pick.h. */
#include "monkey_pick.h"

uint64_t monkey_next(uint64_t *state)
{
    uint64_t z = (*state += 0x9e3779b97f4a7c15ull);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;
    return z ^ (z >> 31);
}

int monkey_below(uint64_t *state, int n)
{
    if (n < 1) return 0;
    return (int)(monkey_next(state) % (uint64_t)n);
}

int monkey_choose(uint64_t *state, const int *weights, int n)
{
    long sum = 0;
    for (int i = 0; i < n; i++)
        if (weights[i] > 0) sum += weights[i];
    if (sum <= 0) return -1;
    long r = (long)(monkey_next(state) % (uint64_t)sum);
    for (int i = 0; i < n; i++) {
        if (weights[i] <= 0) continue;
        if (r < weights[i]) return i;
        r -= weights[i];
    }
    return -1;                      /* not reached */
}

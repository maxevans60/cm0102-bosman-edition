/* The choices of the monkey manager (monkey.c): a seeded random stream and a weighted pick. No game memory, so a
 * unit test runs it alone (tests/seasons/test_monkey_pick.c). */
#ifndef MONKEY_PICK_H
#define MONKEY_PICK_H

#include <stdint.h>

/* The next number of the stream (splitmix64). The state is the seed at the start. */
uint64_t monkey_next(uint64_t *state);

/* A number from 0 to n - 1; 0 when n < 1. */
int monkey_below(uint64_t *state, int n);

/* An index from 0 to n - 1, each with a chance of weights[i] in the sum of the weights. A weight of 0 or less is
 * never picked. -1 when no weight is above 0. */
int monkey_choose(uint64_t *state, const int *weights, int n);

#endif

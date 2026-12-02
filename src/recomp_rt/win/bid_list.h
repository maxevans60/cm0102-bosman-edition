/* The amounts of the bid list (0.8.0 slice 30, issue 217), without game memory, so that tests/extras can test
 * them (bid_list.c). */
#ifndef RECOMP_BID_LIST_H
#define RECOMP_BID_LIST_H

#include <stdint.h>

#define BID_ORIGINAL 10
/* The original's ten amounts in pounds (0x8e9823..0x8e988a), for the order. */
static const int32_t bid_original[BID_ORIGINAL] = {0, 100000, 250000, 500000, 1000000, 2500000, 5000000,
                                                   10000000, 15000000, 20000000};
/* The added amounts in pounds, each after the original's item of that index. The + button of the screen also
 * stops at 100,000,000 (0x8e9760, the fee below 0x5f5e100). */
#define BID_EXTRA 10
static const struct { int after; int32_t pounds; } bid_extra[BID_EXTRA] = {
    {3, 750000}, {4, 1500000}, {6, 7500000}, {7, 12500000}, {9, 25000000}, {9, 30000000}, {9, 40000000},
    {9, 50000000}, {9, 75000000}, {9, 100000000}};

/* 1 when an added amount gets an item: it is above the added one before it (0 for none). With inflation two large
 * amounts can both be the cap. */
static inline int bid_shown(uint32_t amount, uint32_t last) { return amount > last; }

/* The place of a popup beside its button when it fits neither below nor above it: the x for a popup of the
 * width w, to the right of the button x1..x2, else to the left; -1 when neither side has room. */
static inline int popup_beside(int x1, int x2, int w, int screen_w)
{
    if (x2 + 3 + w < screen_w) return x2 + 3;
    return x1 - 3 - w >= 0 ? x1 - 3 - w : -1;
}

#endif

/* The halves of the Champions League group draw (fault F525, season_uefa_qual.c cl_group_draw_guard).
 *
 * EuropeanCup::draw_phase1_groups 0x585290 puts 32 clubs in 4 pots of 8 (the sorted table) into 8 groups, pot by pot
 * (0x585528..0x5856c3). It picks a club of the pot at random (0x90cfc0 at 0x585564, again at 0x585583 while the club is
 * put), gives a club with no half a half at random (0x5855b7: below c2 + c1 the half 2, else 1, c2 and c1 the places
 * left of the half 2 and 1, 4 each less the clubs with a half), gives its partner (a club of its nation) the other
 * half, and puts the club in the first free place of its pot in the four groups of its half. A partner of a later pot
 * is forced to the other half with no test of the places (0x585650). When a half of a pot gets 5 clubs, the fifth is
 * put in no group and its group row stays empty (0x585693): the box Database.cpp 13126 in the group draw news
 * (0x5857f4).
 *
 * The original's random choices stay. clh_pick and clh_half change a choice only when the original's choice leaves no
 * way to finish the draw, whatever the later random numbers are (clh_go searches every pick and every half of the
 * rest of the draw, as the code above does them). Then they give another club or the other half that has a way. Pure
 * functions of the halves and partners, so that tests/seasons/test_cl_draw_halves.c can run the draw many times.
 * Nothing here reads the game's memory. */
#ifndef SEASON_CL_HALVES_H
#define SEASON_CL_HALVES_H

#include <stdint.h>
#include <string.h>

#define CLH_N 32   /* clubs of the draw: 4 pots of 8 in the sorted order of the draw */

typedef struct {
    int8_t half[CLH_N];   /* 0 = no half yet, 1 or 2 */
    uint32_t placed;      /* bit i: club i is put in a group */
} Clh;

static inline int clh_count(const int8_t *h, int pot, int half)
{
    int n = 0;
    for (int i = pot * 8; i < pot * 8 + 8; i++) n += h[i] == half;
    return n;
}

/* Places left in a half of a pot (the c1 and c2 of the original). */
static inline int clh_left(const Clh *s, int pot, int half)
{
    return 4 - clh_count(s->half, pot, half);
}

/* 1 when the random number of the half can give this half (0x5855b7..0x5855d1: r < c2 is half 2, else half 1; r below
 * c2 + c1, and 0 when that is not above 0). */
static inline int clh_can_give(int c1, int c2, int half)
{
    int total = c2 + c1;
    if (half == 2) return c2 > 0 && (total > 0 || c2 > 0);
    if (total <= 0) return c2 <= 0;
    return c1 > 0 && total > (c2 > 0 ? c2 : 0);
}

/* Club i of its pot is picked; it takes the half h when it has none. Returns 0 when it cannot be put in a group. */
static inline int clh_apply(Clh *s, const int *partner, int i, int h)
{
    int pot = i / 8;
    if (!s->half[i]) s->half[i] = (int8_t)h;
    int p = partner[i], own = s->half[i];
    if (p >= 0 && !(s->placed >> p & 1)) {
        if (p / 8 != pot) s->half[p] = (int8_t)(3 - own);                      /* 0x585650: no test of the places */
        else if (clh_left(s, pot, 3 - own) > 0) s->half[p] = (int8_t)(3 - own); /* 0x585621..0x58563a */
    }
    int used = 0;
    for (int k = pot * 8; k < pot * 8 + 8; k++) used += (s->placed >> k & 1) && s->half[k] == own;
    if (used >= 4) return 0;
    s->placed |= 1u << i;
    return 1;
}

/* The later pots, without the order of their picks: 1 when their halves can be completed with at most 4 clubs of a half
 * in a pot, the partners of different pots in different halves and a pair of one pot as clh_pairs_ok says. This is
 * wider than the draw (a lucky order is assumed), so a 0 means that the draw cannot end well. */
static inline int clh_pairs_ok(const int8_t *h, const int8_t *start, const int *partner, int from_pot)
{
    for (int i = from_pot * 8; i < CLH_N; i++) {
        int p = partner[i];
        if (p > i && p / 8 == i / 8 && !start[i] && !start[p] && h[i] == h[p] && clh_count(h, i / 8, 3 - h[i]) != 4)
            return 0;
    }
    return 1;
}

static inline int clh_fill(int8_t *h, const int8_t *start, const int *partner, int i, int from_pot)
{
    if (i == CLH_N) return clh_pairs_ok(h, start, partner, from_pot);
    if (h[i]) return clh_fill(h, start, partner, i + 1, from_pot);
    for (int half = 1; half <= 2; half++) {
        int p = partner[i];
        if (p >= 0 && p / 8 != i / 8 && h[p] == half) continue;
        if (clh_count(h, i / 8, half) >= 4) continue;
        h[i] = (int8_t)half;
        if (clh_fill(h, start, partner, i + 1, from_pot)) return 1;
        h[i] = 0;
    }
    return 0;
}

static inline int clh_later(const Clh *s, const int *partner, int from_pot)
{
    int8_t h[CLH_N];
    memcpy(h, s->half, sizeof h);
    for (int p = from_pot; p < 4; p++)
        if (clh_count(h, p, 1) > 4 || clh_count(h, p, 2) > 4) return 0;
    return clh_fill(h, s->half, partner, from_pot * 8, from_pot);
}

/* The failed states of clh_go: a hash of each, so that the search does not walk a state twice. */
#define CLH_MEMO (1 << 18)
static uint64_t clh_memo[CLH_MEMO];
static uint64_t clh_epoch;   /* a new draw: the failed states of the draws before do not count (the partners differ) */

static inline uint64_t clh_hash(const Clh *s)
{
    uint64_t x = 1469598103934665603ull ^ (clh_epoch * 0x9e3779b97f4a7c15ull);
    for (int i = 0; i < CLH_N; i++) x = (x ^ (uint64_t)s->half[i]) * 1099511628211ull;
    x = (x ^ s->placed) * 1099511628211ull;
    x ^= x >> 29;
    return x | 1;
}

/* 1 when the draw can be finished from the state s: the pot of its first club with an unput club is picked on, then
 * the next pots. Every pick and every half the random numbers can give is tried. */
static inline int clh_go(const Clh *s, const int *partner, int depth)
{
    int pot = 0;
    while (pot < 4 && (s->placed >> (pot * 8) & 0xff) == 0xff) pot++;
    if (pot == 4) return 1;
    if (pot > 0 && (s->placed >> (pot * 8) & 0xff) == 0) return clh_later(s, partner, pot);   /* a pot not begun: no order */
    if (!clh_later(s, partner, pot)) return 0;                     /* cheap: no way for the pots to come */
    if (depth > 40) return 0;
    uint64_t key = clh_hash(s);
    for (uint32_t k = (uint32_t)key & (CLH_MEMO - 1), n = 0; n < 16 && clh_memo[k]; k = (k + 1) & (CLH_MEMO - 1), n++)
        if (clh_memo[k] == key) return 0;
    for (int i = pot * 8; i < pot * 8 + 8; i++) {
        if (s->placed >> i & 1) continue;
        int c1 = clh_left(s, pot, 1), c2 = clh_left(s, pot, 2);
        for (int h = 1; h <= 2; h++) {
            if (!s->half[i] && !clh_can_give(c1, c2, h)) continue;
            if (s->half[i] && h == 2) break;          /* a club with a half: one try */
            Clh t = *s;
            if (clh_apply(&t, partner, i, h) && clh_go(&t, partner, depth + 1)) return 1;
        }
    }
    for (uint32_t k = (uint32_t)key & (CLH_MEMO - 1), n = 0; n < 16; k = (k + 1) & (CLH_MEMO - 1), n++)
        if (!clh_memo[k]) {
            clh_memo[k] = key;
            break;
        }
    return 0;
}

static inline void clh_new_draw(void)
{
    clh_epoch++;
}

/* 1 when the draw can be finished after club i is picked and takes the half h (h is ignored when it has a half). */
static inline int clh_ok(const Clh *s, const int *partner, int i, int h)
{
    Clh t = *s;
    return clh_apply(&t, partner, i, h) && clh_go(&t, partner, 0);
}

/* 1 when the draw can be finished after club i is picked, with some half the random number can give. */
static inline int clh_pick_ok(const Clh *s, const int *partner, int i)
{
    int pot = i / 8, c1 = clh_left(s, pot, 1), c2 = clh_left(s, pot, 2);
    for (int h = 1; h <= 2; h++) {
        if (s->half[i] && h == 2) break;                          /* a club with a half: one try */
        if (!s->half[i] && !clh_can_give(c1, c2, h)) continue;
        if (clh_ok(s, partner, i, h)) return 1;
    }
    return 0;
}

/* The club to pick: orig, the club of the original's random number, unless the draw cannot be finished after it.
 * Then the first club of the pot after which it can be finished. A club that is put already is the original's pick
 * again (it picks once more). */
static inline int clh_pick(const Clh *s, const int *partner, int orig)
{
    if (s->placed >> orig & 1 || clh_pick_ok(s, partner, orig)) return orig;
    int pot = orig / 8;
    for (int i = pot * 8; i < pot * 8 + 8; i++)
        if (i != orig && !(s->placed >> i & 1) && clh_pick_ok(s, partner, i)) return i;
    return orig;
}

/* The half for club i (no half yet): orig, the half of the original's random number, unless the draw cannot be
 * finished with it. Then the other half, when the random number can give it and the draw can be finished. */
static inline int clh_half(const Clh *s, const int *partner, int i, int orig)
{
    int pot = i / 8, c1 = clh_left(s, pot, 1), c2 = clh_left(s, pot, 2);
    if (clh_ok(s, partner, i, orig)) return orig;
    int other = 3 - orig;
    return clh_can_give(c1, c2, other) && clh_ok(s, partner, i, other) ? other : orig;
}

#endif

/* Country protection in the UEFA qualifying and play-off rounds (0.7.4 slice 33, issue 68, decision L12). */
#ifndef RECOMP_SEASON_UEFA_PROTECT_H
#define RECOMP_SEASON_UEFA_PROTECT_H

#include <stdint.h>

#define SEASON_PROTECT_MAX_TIES 64
#define SEASON_PROTECT_MAX_NATIONS 16  /* a winner to come of SOURCE_DEPTH 4 rounds: at most 16 clubs */
#define SEASON_PROTECT_TRIES 400

typedef struct {
    int key;                                    /* sides change places only within one key */
    int nations;                                /* 0 for a side of no known club */
    uint32_t nation[SEASON_PROTECT_MAX_NATIONS];  /* a club: its nation; a winner to come: the nations of its tie */
} SeasonProtectSide;

/* A number from 0 to n - 1 (the game's random number function in the game); a negative value stops the repair. */
typedef int (*SeasonProtectRandom)(int n, void *ctx);

/* The key of a side: -1 for a winner to come (slot < 0), else the tier byte tier (0 to 255) in a seeded round and 0
 * in another round; -3 for a club whose tier is not known (tier < 0) in a seeded round. */
int season_protect_key(int seeded, int slot, int tier);

/* 1 when the two sides share a nation (nation 0 is no nation). */
int season_protect_clash(const SeasonProtectSide *a, const SeasonProtectSide *b);

/* The number of ties of the round whose sides clash. side[2 * t] is the home side of tie t, side[2 * t + 1] the away
 * side; from[i] is the index into side of the side at place i. */
int season_protect_clashes(const SeasonProtectSide *side, const int *from, int ties);

/* Repairs the round of ties ties (at most SEASON_PROTECT_MAX_TIES). group[t] is the group of tie t. */
int season_protect_round(const SeasonProtectSide *side, const int *group, int ties, SeasonProtectRandom rnd,
                         void *ctx, int *from, int *moved);

#endif

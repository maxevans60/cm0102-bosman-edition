/* The preliminary round of OFC World Cup qualifying (item 198 of 0.6.2): two-leg ties of the weakest Oceania nations
 * before the 10 group places (season_ofc_first.c). */
#ifndef RECOMP_SEASON_OFC_FIRST_H
#define RECOMP_SEASON_OFC_FIRST_H

#include <stdint.h>

#define OFC_FIRST_MAX_POOL 32           /* Oceania nations a plan holds (a database holds 11 or 12) */

/* The plan of one cycle. pool. */
typedef struct {
    int ties;                           /* W = pool - places, 0 when the pool fits */
    int byes;                           /* places - W: the best, straight into the groups */
    int pair[OFC_FIRST_MAX_POOL][2];    /* tie k: the k-th best and the k-th weakest of the bottom 2W (indices) */
} SeasonOfcFirstPlan;

/* Fills plan for a sorted pool of `pool` nations and `places` group places. */
int season_ofc_first_plan(int pool, int places, SeasonOfcFirstPlan *plan);

/* The days of the round, as days from 1 January 1970, for a section whose groups are drawn on `group_draw`. */
#define OFC_FIRST_LEAD 150
#define OFC_FIRST_MARGIN 30
int season_ofc_first_days(long group_draw, long today, long *draw, long *leg1, long *leg2);

/* The game side (season_ofc_first.c), called from the Oceania wraps of season_wcq26.c: after the pool builder
 * 0x91fa80, and in advance_stage 0x91f0d0 (1 while the ties are live: advance waits). */
int season_ofc_first_waiting(uint32_t self);
void season_ofc_first_pool(uint32_t self);

/* Item 245 (tests only). */
void season_ofc_first_test_fixture(uint32_t cup, uint32_t fixture);

#endif

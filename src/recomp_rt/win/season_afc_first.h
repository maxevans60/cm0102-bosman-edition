/* The first round of AFC World Cup qualifying (item 196 of 0.6.2): a two-leg knockout round of the weakest Asian
 * nations before the 40 group places (season_afc_first.c). */
#ifndef RECOMP_SEASON_AFC_FIRST_H
#define RECOMP_SEASON_AFC_FIRST_H

#include <stdint.h>

#define AFC_FIRST_MAX_POOL 96           /* Asian nations a plan holds (a database holds about 46) */

/* The plan of one cycle. pool. */
typedef struct {
    int ties;                           /* W = pool - places, 0 when the pool fits (at most places) */
    int byes;                           /* places - W: the best, straight into the groups */
    int list[AFC_FIRST_MAX_POOL];       /* the list of the draw: for each place, the index in the sorted pool */
    int pair[AFC_FIRST_MAX_POOL][2];    /* tie k: the k-th best and the k-th weakest of the 2W (indices) */
} SeasonAfcFirstPlan;

/* Fills plan for a sorted pool of `pool` nations and `places` group places. */
int season_afc_first_plan(int pool, int places, SeasonAfcFirstPlan *plan);

/* The days of the round of the campaign of year c. */
#define AFC_FIRST_DRAW_GAP 15
/* free(leg1, leg2, ctx): 1 when no team of the round has another match near the legs; the first window it accepts is
 * taken, and the first window of all when it accepts none. */
typedef int (*SeasonAfcFirstFree)(long leg1, long leg2, void *ctx);
int season_afc_first_days(int c, long today, long groups_draw, SeasonAfcFirstFree free_fn, void *ctx, long *draw,
                          long *leg1, long *leg2);

/* The day from which a campaign of year c makes its round: 1 August of c (after the pool of 25 July). */
long season_afc_first_build_day(int c);

#endif

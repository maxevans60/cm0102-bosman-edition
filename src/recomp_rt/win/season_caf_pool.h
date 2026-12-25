/* Every African nation in CAF World Cup qualifying (item 199 of 0.6.2, season_caf_pool.c). */
#ifndef RECOMP_SEASON_CAF_POOL_H
#define RECOMP_SEASON_CAF_POOL_H

/* The shape of one campaign. entrants: the nations that play (the best of the pool when it is larger than two rounds
 * can take), first: the teams of the two-leg first round (its weakest), group_size: the teams of each group after it.
 * */
typedef struct {
    int entrants;
    int first;
    int group_size;
} SeasonCafPlan;

/* The plan for a pool of `pool` nations. */
int season_caf_plan(int pool, int groups, int wcq26, SeasonCafPlan *plan);

#endif

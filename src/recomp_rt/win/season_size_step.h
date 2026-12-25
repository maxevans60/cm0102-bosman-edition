/* The size step at a season change (0.7.2 league sizes, slice 3, D13 and D18; spec
 * the research notes). */
#ifndef RECOMP_SEASON_SIZE_STEP_H
#define RECOMP_SEASON_SIZE_STEP_H

#define STEP_MAX_ROWS 64
#define STEP_MAX_LOWER 8     /* the Serie C below the Serie B: the division and its 7 groups (0x42afe3..0x42b124) */
#define STEP_NONE (-1)          /* no division */

typedef struct {
    int div;            /* the division (an index of the plan's divisions), or STEP_NONE */
    int nation;         /* any number: the step takes clubs with no division only of the division's nation */
    int rep;            /* reputation: the order of the clubs with no division */
    int up_ok;          /* 0: never moves up by the step (reserve or B side, a second-team bar) */
    int down_ok;        /* 0: never goes down by the step (a club with a human manager) */
    int leave;          /* 1: leaves a division with too many clubs first (a licence refused, gap 37) */
} StepClub;

typedef struct {
    int want;           /* the count of the new row; below 0: the division takes no part */
    int started;        /* 1: the division made its new table already, so the step leaves it */
    int nation;
    int nlower, lower[STEP_MAX_LOWER];      /* the divisions below it in the chain (indexes) */
    int nrows, rows[STEP_MAX_ROWS];         /* its clubs of the last table (club indexes), the best place first */
    int nfeed, feed[STEP_MAX_LOWER];        /* a lowest division: the divisions below it that play as now (gap 37) */
    int short_by;       /* out: the clubs that it lacks after the step (below 0: the clubs over its row) */
} StepDivision;

typedef struct {
    int club, from, to;     /* division indexes, or STEP_NONE */
    int replaces;           /* a club with no division into a feeder: the club whose place it takes, else -1 */
} StepMove;

/* Plans the step: for each division in index order (the top down) the moves that bring it to its row. */
int season_size_step_plan(StepDivision *div, int ndiv, StepClub *club, int nclub, StepMove *out, int max);

/* A division with no chain (season_sizes.c lone_exchange) sends its row's down places to no division, and the step
 * then fills it to want from its nation's clubs with no division (pool: those that may go up). */
int season_size_lone_down(int down, int pool, int have, int want);

/* The clubs that a lone exchange sends to no division (lead decision of 15 November): from the worst place up, down
 * clubs with no human manager (human[k] 0; rows are the best place first). */
int season_size_lone_pick(const int *human, int nrows, int down, int *out, int *kept, int *nkept);

#endif

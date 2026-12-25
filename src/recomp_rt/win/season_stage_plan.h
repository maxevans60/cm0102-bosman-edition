/* The plan of a qualifying stage's match days (items 203 and 204 of 0.6.2, season_stage_plan.c). */
#ifndef RECOMP_SEASON_STAGE_PLAN_H
#define RECOMP_SEASON_STAGE_PLAN_H

#define SEASON_STAGE_MAX 64             /* rounds of a stage that the plan holds (a qualifying stage has up to 18) */
#define SEASON_STAGE_SPAN 1200          /* days from the first to the last candidate day, at most */
#define SEASON_STAGE_GAP 3              /* two rounds lie at least 3 days apart: more than CLASH_DAYS (2) of
                                         * season_friendly_dates.c, so no side
                                         * has two matches within 2 days. */

/* 1 when day z (days from 1 January 1970) is a FIFA day that the stage can use (a FIFA day of the list, or a real
 * South American matchday for that section, and not in the days of a final of the stage's confederation). */
typedef int (*SeasonStageFifa)(long z, void *ctx);

/* The plan of the n rounds of a stage, own[] their days in increasing order (days from 1 January 1970). */
int season_stage_plan(const long own[], int n, long first, long last, long last_fifa, SeasonStageFifa fifa,
                      void *ctx, long out[]);

/* The days round r of plan[]. */
void season_stage_window(const long plan[], int n, int r, long first, long last, long *lo, long *hi);

#endif

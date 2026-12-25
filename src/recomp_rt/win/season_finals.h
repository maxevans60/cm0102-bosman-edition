/* Finals series and title play-offs of a few clubs in the game. */
#ifndef RECOMP_SEASON_FINALS_H
#define RECOMP_SEASON_FINALS_H

#include <stdint.h>

#include "season_finals_plan.h"

/* The days that the ties from `start` on need at least: for each batch 5 days, 4 more when it holds a tie of two legs
 * (the draw the day after the batch, the match on day 4, the second leg on day 8, as season_po_knockout_make). */
int season_finals_days(const FinPlan *p, int start);

/* Notes the form of a plan for the format-row check (season_shape_form, fin_plan_text); NULL: no finals are played. */
void season_finals_form(uint32_t league, int season, const FinPlan *p);

/* The winners and losers (as seeds of club[0..n-1]) of ties 0 to upto - 1, from their stages. */
int season_finals_results(uint32_t league, const FinPlan *p, int upto, int index0, const uint32_t *club, int n,
                          int *win, int *lose);

/* Builds the batch of ties from `start` (fin_batch_end) at stages index0 + t. */
int season_finals_build(uint32_t league, const FinPlan *p, int start, int index0, const uint32_t *club, int n,
                        const int *win, const int *lose, int name, const char *tag);

/* The winner and the loser of the plan's last tie (the final), or 0. */
int season_finals_final(uint32_t league, const FinPlan *p, int index0, uint32_t *win, uint32_t *second);

#endif

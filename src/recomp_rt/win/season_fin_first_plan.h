/* The plans of the Finnish leagues (0.7.4 slice 16): the second tier in one table (S01) and the Veikkausliiga's
 * European play-off (P31). */
#ifndef RECOMP_SEASON_FIN_FIRST_PLAN_H
#define RECOMP_SEASON_FIN_FIRST_PLAN_H

#include "season_europe_po.h"

typedef struct {
    int clubs;          /* the clubs of the row */
    int meetings;       /* the table's meetings: 3 of 10 clubs, else 2 */
    int up, down;       /* the direct places */
    int upper;          /* 1: a tie of two legs with the Veikkausliiga's play-off club */
    int ladder;         /* 1: the 3rd v the 4th, then the winner v the 2nd, one match each, before that tie */
    int down_po;        /* the places above the direct relegation places that play a club of the tier below */
    int split;          /* 1: after the table the top 6 and the bottom 6 play a third meeting */
} FinFirstPlan;

#define FIN_FIRST_MAX_CLUBS 20
#define FIN_FIRST_SECTION 6
#define FIN_FIRST_MAX_STAGES 8

/* 1 and the plan of a rules row with one table, else 0 (the two zones of the real 2002). */
int season_fin_first_plan(int clubs, int up, int down, const char *playoffs, const char *split, FinFirstPlan *out);
/* The stages of an edition: the sections, the relegation ties, the ladder's two ties and the tie above. */
int season_fin_first_stages(const FinFirstPlan *p);
/* The rounds of a table of n clubs. */
int season_fin_first_rounds(const FinFirstPlan *p, int n);

/* The European play-off of the Veikkausliiga (P31). */
int season_fin_europe_season(int season);       /* 1 when the row's season (start year) has the play-off */
void season_fin_europe_build(int cup_row, SeasonEuropeForm *f);     /* cup_row: the cup winner's row from 0, or -1 */

#endif

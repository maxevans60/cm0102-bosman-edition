/* The plans of the Finnish leagues (0.7.4 slice 16): the second tier in one table (S01) and the Veikkausliiga's European
 * play-off (P31). Pure code, so ctest season_fin_first links it alone. The game side is season_fin_first.c. */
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

/* The European play-off of the Veikkausliiga (P31).
 *
 * Real life, read on 2 December 2026:
 * - 2019 (row 2018/19): the 5th to the 8th played, and the winner met the 3rd for the last Europa League place. The cup
 *   winner Ilves was 4th and did not play (en.wikipedia "2019 Veikkausliiga", rsssf.org fin2019). By rule the best
 *   Challenger club joins the 4th to the 6th. No source read gives the matches; the form is that of 2022 (inference).
 * - 2020: cancelled with the split (en.wikipedia "2020 Veikkausliiga"). 2021: en.wikipedia "2021 Veikkausliiga" lists
 *   only the relegation play-offs.
 * - 2022, 2023, 2024 (rows 2021/22 to 2023/24): the best v the 4th best and the 2nd v the 3rd best, then the two winners,
 *   one match each at the better place, then two legs with the club above them, at home second. 2022: the 4th waits and
 *   the 5th to the 8th play (the cup winner KuPS was 2nd). 2023: the 3rd waits, the 4th to the 7th play (the cup winner
 *   Ilves was 8th). 2024: the 4th waits, the 5th to the 8th play (the cup winner KuPS was 1st). Extra time and
 *   penalties (en.wikipedia "2022 Veikkausliiga" to "2024 Veikkausliiga").
 * - 2025 and 2026: none (en.wikipedia "2025 Veikkausliiga", "2026 Veikkausliiga").
 * So the 3rd waits, or the 4th when the cup winner is in the first three, and a cup winner below plays no tie. */
int season_fin_europe_season(int season);       /* 1 when the row's season (start year) has the play-off */
void season_fin_europe_build(int cup_row, SeasonEuropeForm *f);     /* cup_row: the cup winner's row from 0, or -1 */

#endif

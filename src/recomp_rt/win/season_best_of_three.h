/* Best-of-three ties (issue 303, items X31 and P26): the Dutch nacompetitie 2005/06 to 2008/09 and the Eredivisie
 * European play-off 2008/09. */
#ifndef RECOMP_SEASON_BEST_OF_THREE_H
#define RECOMP_SEASON_BEST_OF_THREE_H

#include <stdint.h>

/* The flags of a round of a best-of-three tie: the second leg gets no extra time, no penalties and no away goals
 * (+0x0f), the third match extra time and penalties (+0x11). */
#define SEASON_BEST3_DECIDING 0x0004u
#define SEASON_BEST3_THIRD 0x0003u

/* After two legs. home and away are the second leg's sides: h2:a2 its score, h1:a1 the first leg's score (h1 the
 * first leg's home side, the second leg's away side). */
int season_best_of_three_third(int h2, int a2, int h1, int a1, int *host);

/* The game part (season_ties_best_of_three.c): around the original's two-leg result 0x51f2f0. before returns 1 when
 * it hid the scores, so that the original finds the tie level; after puts them back. */
typedef struct {
    uint32_t tie;
    uint8_t score[4];
} SeasonBestOfThree;
int season_best_of_three_before(uint32_t cup, uint32_t tie, uint32_t fixture, SeasonBestOfThree *saved);
void season_best_of_three_after(const SeasonBestOfThree *saved);

#endif

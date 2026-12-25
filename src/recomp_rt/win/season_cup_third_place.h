/* The third-place tie whose loser comes late (0.6.2 open item 73). */
#ifndef SEASON_CUP_THIRD_PLACE_H
#define SEASON_CUP_THIRD_PLACE_H

#include <stdint.h>

#define THIRD_PLACE_TIES 8

typedef struct {
    uint32_t cup;
    int round, n;                       /* the third-place round, -1 for none; its ties */
    int waiting[THIRD_PLACE_TIES];      /* set up with a club missing, so no fixture */
} ThirdPlaceTies;

void season_cup_third_place_before(uint32_t cup, ThirdPlaceTies *s);
void season_cup_third_place_after(const ThirdPlaceTies *s);

#endif

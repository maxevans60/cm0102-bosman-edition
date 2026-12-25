/* The Turkish Category B in three groups with Summer 2002 (season_tur_groups.c). */
#ifndef RECOMP_SEASON_TUR_GROUPS_H
#define RECOMP_SEASON_TUR_GROUPS_H

#include <stdint.h>

/* The club moves of a new game. */
void season_tur_groups_scan(void);
int season_tur_groups_tagged(uint32_t club);

/* 1 when upper is Category A and lower a group table of the third tier that plays a season's form (0.7.4 slice 17b):
 * the rows move on their own, and the tier's own exchange (0x8fe3a0) brings it to its next count. */
int season_tur_groups_single(uint32_t upper, uint32_t lower);

#endif

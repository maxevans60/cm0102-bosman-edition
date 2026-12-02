/* The Turkish Category B in three groups with Summer 2002 (season_tur_groups.c). */
#ifndef RECOMP_SEASON_TUR_GROUPS_H
#define RECOMP_SEASON_TUR_GROUPS_H

#include <stdint.h>

/* The club moves of a new game (season_clubs.c move_clubs): season_tur_groups_scan finds the three Summer 2002 group
 * rows once, then season_tur_groups_tagged gives 1 when the data's group tag of a club (+0x60) names one of them (the
 * club plays in Category B, so the moves do not keep it in another division). */
void season_tur_groups_scan(void);
int season_tur_groups_tagged(uint32_t club);

/* 1 when upper is Category A and lower a group table of the third tier that plays a season's form (0.7.4 slice 17b): the
 * rows move on their own, and the tier's own exchange (0x8fe3a0) brings it to its next count. In pairs a group's champion
 * could stay down, because each group is a call of its own. */
int season_tur_groups_single(uint32_t upper, uint32_t lower);

#endif

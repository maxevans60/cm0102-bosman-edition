/* Finland: no second team in the Veikkausliiga (open item 118; season_fin_second.c). */
#ifndef RECOMP_SEASON_FIN_SECOND_H
#define RECOMP_SEASON_FIN_SECOND_H

#include <stdint.h>

/* 1 when club (a club record) is a Finnish second team and div (a club_comp record) is the Premier Division
 * (Veikkausliiga): Palloliitto's competition rules § 6.12 bar it there. */
int season_fin_barred(uint32_t club, uint32_t div);

/* 1 when the club may play in the First Division: no second team, or one whose first team plays in the Premier Division
 * or is not found (0.7.4 slice 16 reads it for the clubs that come up). */
int season_fin_first_allowed(uint32_t club);

#endif

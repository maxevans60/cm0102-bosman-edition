/* The close-season fix (issue 225, original-faults group close_season; close_season.c). */
#ifndef RECOMP_CLOSE_SEASON_H
#define RECOMP_CLOSE_SEASON_H
#include <stdint.h>

#define CLOSE_SEASON_GAP 21                     /* days: the most from one match of a chain to the next */
#define CLOSE_SEASON_DAYS 128                   /* index days of the per-day index, two 64-bit words */
#define CLOSE_SEASON_TODAY (CLOSE_SEASON_DAYS - 1 - CLOSE_SEASON_GAP)   /* the index day of today: 106 */

int close_season_in_season(const uint64_t days[2], int k_end, int k_today);

#endif

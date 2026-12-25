/* Level clubs whose head-to-head order is still open (0.6.2 open item 167; season_level_ties.c). */
#ifndef RECOMP_SEASON_LEVEL_TIES_H
#define RECOMP_SEASON_LEVEL_TIES_H

#include <stdint.h>

/* One row of a league table, as League::update_positions_and_status 0x684cd0 reads it: matches played (s8 +0x11)
 * and points (s16 +0x19). */
typedef struct LevelRow {
    int played;
    int points;
} LevelRow;

/* 1 when two clubs that have played all their matches are level on points while a club with matches left can still
 * end on the same points. */
int level_ties_open(const LevelRow *rows, int n, int matches, int win);

/* Before and after League::update_positions_and_status 0x684cd0 (season_second_teams.c). */
uint32_t season_level_ties_before(uint32_t league);
void season_level_ties_after(uint32_t league, uint32_t set);

#endif

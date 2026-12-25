/* The season change of a closed league in the running game (0.7.3 slices 6 and 7, issue 157, decision L7). */
#ifndef RECOMP_SEASON_CLOSED_STEP_H
#define RECOMP_SEASON_CLOSED_STEP_H
#include <stdint.h>

/* Applies the plan of season_closed.h to the division of record rec. */
int season_closed_step(uint32_t rec, const char *league, const char *tag, int season, int edition, int want);

/* 1 when the club at address club is one of the two MLS All-Star sides. */
int season_closed_all_star(uint32_t club);

/* The date template of stage -1 (season_sizes_schedule, from AusNsl::create_schedule 0x4111a0): the clubs of the
 * A-League's new edition. */
void season_closed_rules(uint32_t obj);

#endif

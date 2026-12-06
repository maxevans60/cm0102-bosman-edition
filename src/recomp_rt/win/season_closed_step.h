/* The season change of a closed league in the running game (0.7.3 slices 6 and 7, issue 157, decision L7). */
#ifndef RECOMP_SEASON_CLOSED_STEP_H
#define RECOMP_SEASON_CLOSED_STEP_H
#include <stdint.h>

/* Applies the plan of season_closed.h to the division of record rec. A club that folds goes to no division and keeps
 * its players. A club that joins comes from the division's nation, or from abroad when the table says so
 * (season_closed_abroad): a club of the database, or the record that the data load added (season_records.c). tag names
 * the league in the log. Returns the clubs of the division after the plan. */
int season_closed_step(uint32_t rec, const char *league, const char *tag, int season, int edition, int want);

/* 1 when the club at address club is one of the two MLS All-Star sides: its id (+0) is the club key id [0x9d00a4]
 * (East) or [0x9d00a8] (West), which UsaMlsAllStars::set_up_teams 0x90a540 reads at 0x90a5e1 and 0x90a606 for the
 * two teams. A key with no club holds -1. */
int season_closed_all_star(uint32_t club);

/* The date template of stage -1 (season_sizes_schedule, from AusNsl::create_schedule 0x4111a0): the clubs of the
 * A-League's new edition. */
void season_closed_rules(uint32_t obj);

#endif

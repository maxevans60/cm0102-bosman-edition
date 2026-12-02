/* The Danish 2nd Divisions in their real groups (0.7.4 slice 15b, items S09 and P36). See season_den_groups.c. */
#ifndef RECOMP_SEASON_DEN_GROUPS_H
#define RECOMP_SEASON_DEN_GROUPS_H

#include <stdint.h>

/* 1 when the 2nd Division takes the counts of its rows (changing rules on, the sizes on). */
int season_den2_sized(void);

/* create_schedule and create_table of a season of groups (season_sizes.c): the dates of the season and the bytes of a
 * row's positions (+0xa7, *matches), or 0 for another league or season. */
int season_den2_dates(uint32_t obj, const char *file, int *matches);

/* The wrap of League::create_fixtures 0x6835c0 (season_uefa_league.c): the fixed list of the groups, or 0. */
uint32_t season_den2_fixtures(uint32_t obj);
void season_den2_fixtures_end(void);
int season_den2_drop_fixture(uint32_t fixture);

/* After League::add_result 0x685d30 (season_kor_stages.c): the results that the second stage carries. */
void season_den2_result(uint32_t obj, uint32_t match);

/* League::sort_table's order and League::check_complete's target (season_split.c), and the order after a load. */
int season_den2_sort_order(uint32_t obj);
uint32_t season_den2_played_target(uint32_t obj, uint32_t original);
void season_den2_loaded(uint32_t obj);
void season_den2_reset(void);

/* The hooks of season_den_playoffs.c for the 2nd Division. */
void season_den2_rules(uint32_t obj);
void season_den2_update(uint32_t obj);
int season_den2_live(uint32_t obj);
void season_den2_final_places(uint32_t obj);
int season_den2_holds(uint32_t obj);
int season_den2_unfinished(uint32_t obj);

/* The row of place i (from 0) of the last table, after the final places: the groups' rows are not in the order of the
 * places. i for any other league. */
int season_den2_row_of_place(uint32_t league, int n, int i);

/* 1 when a club that the season sent down sits in A Lower Division: the size step does not take it back. */
int season_den2_just_down(uint32_t club, uint32_t division);

/* season_den_second.c: 1 when the rule of second teams bars the club from the 1st Division in season y. */
int season_den_barred_first(uint32_t club, int y);

#endif

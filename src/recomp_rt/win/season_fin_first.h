/* The Finnish second tier in one table (0.7.4 slice 16, item S01; season_fin_first.c). */
#ifndef RECOMP_SEASON_FIN_FIRST_H
#define RECOMP_SEASON_FIN_FIRST_H

#include <stdint.h>

/* 1 when the object is the Finnish First Division in an edition of one table. */
int season_fin_first_one_table(uint32_t obj);
/* Around FinFirst::set_up_rules (season_sizes_fin.c): the clubs of the division before it, the rules after it. Each
 * gives 1 in an edition of one table. */
int season_fin_first_before_rules(uint32_t obj);
int season_fin_first_after_rules(uint32_t obj);
/* At the season change: the statuses of the sections and the ties, then the chain and the moves to and from the Second
 * Division in place of 0x596110 and 0x595f00 (season_fin_second.c). */
void season_fin_first_settle(uint32_t first);
void season_fin_first_chain(uint32_t prm);
void season_fin_first_refresh(void);
/* In the wrap of 0x595160 (season_cup_groups.c): 1 when it recorded the honours of one table. */
int season_fin_first_honours(uint32_t self);
/* The club moves of a new game (season_clubs.c): the clubs of a group record of the First Division, -1 for any other
 * record; 1 when a club list of the division applies; the division of a club that leaves a group record, or 0. */
int season_fin_first_class_size(const char *name, int season);
int season_fin_first_list_on(const char *division, int season);
uint32_t season_fin_first_leaver(uint32_t db_division, int season);

#endif

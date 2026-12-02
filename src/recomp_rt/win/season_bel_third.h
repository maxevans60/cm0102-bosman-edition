/* The Belgian third tier in its real structure (season_bel_third.c, 0.7.4 slice 13b). */
#ifndef RECOMP_SEASON_BEL_THIRD_H
#define RECOMP_SEASON_BEL_THIRD_H

#include <stdint.h>

/* 1 for a BelThird that plays a structure of its own (2015/16 on), or the round of 2008/09. */
int season_bel_third_own(uint32_t third);
int season_bel_third_holds(uint32_t third);

/* 0 for a BelThird of one division: its stage 0 is no group B. */
int season_bel_third_has_b(uint32_t third);

/* In the wrap of BelThird::update_positions_and_status 0x422f70: 1 when the call is done (no period tables). */
int season_bel_third_status(uint32_t third);

/* In the wrap of BelThird::create_promotion_playoff_stage 0x423880: 1 when the round of 2008/09 was made. */
int season_bel_third_round(uint32_t third);

/* After the day's update of a league: the two groups of the ACFF division. */
void season_bel_third_update(uint32_t obj);

/* Before the promotion chain 0x41ee80: the statuses that the stages decided. And the chain of a season of one division:
 * 1 when it ran. */
void season_bel_third_settle(void);
void season_bel_third_share(void);          /* just before the chain */
int season_bel_third_stays(uint32_t club);  /* 1: the size step does not send it down */
int season_bel_third_chain(uint32_t first);

/* League::record_season_honours 0x684640 and 0x68aa30: the winner of the mini league is the champion. */
int season_bel_third_honours(uint32_t obj, uint32_t *saved, int max);
void season_bel_third_final_places(uint32_t obj);

/* The size step (season_sizes.c): the clubs that the division of rec holds in the edition (-1: not BelThird, or the
 * class's count); 1 for a Fourth Division that feeds it; 0 when the division may not take the club; the division that
 * its surplus goes to (0: none). */
int season_bel_third_want(uint32_t rec, int year);
int season_bel_third_pool(uint32_t division);
int season_bel_third_takes(uint32_t club, uint32_t rec);
uint32_t season_bel_third_below(const char *file);

/* The club moves of a new game: the clubs of Belgian Third Division A or B in a start season, or -1. */
int season_bel_third_class_size(const char *division, int season);

/* The names of the groups VV and ACFF, or NULL. */
const char *season_bel_third_name(int id);

#endif

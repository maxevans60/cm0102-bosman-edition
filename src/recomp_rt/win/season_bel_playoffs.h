/* The Belgian play-offs after the Pro League's groups (season_bel_playoffs.c, issue 150). */
#ifndef RECOMP_SEASON_BEL_PLAYOFFS_H
#define RECOMP_SEASON_BEL_PLAYOFFS_H

#include <stdint.h>

/* After set_up_rules of a league: 1 for the Belgian First Division (season_playoffs_rules leaves it alone). */
int season_bel_po_rules(uint32_t obj);

/* advance_stage of a plain league: 1 when the First Division's stages took the call. */
int season_bel_po_advance(uint32_t obj);

/* After the day's update of a league: the groups of Play-off II with second-division clubs. */
void season_bel_po_update(uint32_t obj);

/* 1 when a result of stage belongs to these play-offs (no news of promotion or relegation). */
int season_bel_po_result(uint32_t obj, int stage);

/* The season change waits: 0 no such league in entry e, 1 complete, 2 not complete (*file gets its file). */
int season_bel_po_unfinished(int e, int year, const char **file);

/* Before the promotion chain: the statuses of the First Division clubs of the final round. */
void season_bel_po_settle(void);

/* After the promotion chain: one line for each First Division club that the final round decided. */
void season_bel_po_moved(void);

/* 1 for a First Division that plays these stages: season_bel_po_unfinished holds its season change. */
int season_bel_po_holds(uint32_t obj);

/* For the second division's own stages (season_bel_second_po.c): 1 in a season game with these play-offs, the two
 * leagues (0 when the game has none), the First Division's record, 1 when its table is complete, the First Division
 * clubs of the final round (the count), and a First Division club that a tie decided (down 1: it leaves). */
int season_bel_po_on(void);
uint32_t season_bel_second_league(void);
uint32_t season_bel_top_league(void);
uint32_t season_bel_top_record(void);
int season_bel_top_table_done(void);
int season_bel_po_top_clubs(uint32_t out[2], uint32_t *loser);
void season_bel_po_decided(uint32_t club, int down);

/* season_bel_second_po.c: the rules step of the two divisions (the top flight's season is its row's), the day's
 * advance_stage of a second division with stages of its own (1 when it took the call), the statuses before the
 * promotion chain, the stage of the 2008/09 group (-1 for none), and First Division B's final. */
void season_bel_top_rules(uint32_t first, int season);
void season_bel_second_rules(uint32_t second);
int season_bel_second_advance(uint32_t second);
void season_bel_second_settle(uint32_t second, uint32_t first);
int season_bel_second_qualify_group(uint32_t second);
uint32_t season_bel_second_final_winner(uint32_t second);
int season_bel_second_final_done(uint32_t second);
int season_bel_second_stage(uint32_t second, int stage);     /* 1 for a stage that this file made */
int season_bel_second_holds(uint32_t second);      /* 1 for a second division with stages of its own */

/* Around BelSecond::create_playoff_group 0x420230: the First Division clubs enter the final round. */
void season_bel_po_entrants_in(uint32_t second);
void season_bel_po_entrants_out(void);

#endif

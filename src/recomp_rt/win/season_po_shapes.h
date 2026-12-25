/* The play-off group and the stage final (0.7.4 slice 4; the shapes group:N, final:N and title:N of
 * the research notes). */
#ifndef RECOMP_SEASON_PO_SHAPES_H
#define RECOMP_SEASON_PO_SHAPES_H

#include <stdint.h>

#define SEASON_PO_NAME_PLAYOFF 0xa0     /* the name of a play-off stage: BelSecond's group 0x41f9a8, England's 0x57316b */
#define SEASON_PO_NAME_FIRST 0x439      /* the first stage of a season of two (JapJ1 0x663d07: 0x439 + half) */
#define SEASON_PO_NAME_SECOND 0x43a
#define SEASON_PO_NAME_CHAMPIONSHIP 0x46b   /* "Championship" (season_arg_stages.c) */
#define SEASON_PO_KNOCKOUT_DAYS 12      /* a knockout of 4 with semi-finals of one match: semi-finals on day 4, final
                                         * legs on days 8 and 12
                                         * (season_po_knockout_days(4, 1, 2)).
                                         * */
#define SEASON_PO_VENUE_HOME 0          /* the venue flags of a round: the home club's ground */
#define SEASON_PO_VENUE_NEUTRAL 4       /* a neutral venue (Stadium::set_fixture_venue 0x85c260; EngFirst's final) */

/* A play-off group of n clubs (at most SEASON_PO_GROUP_MAX, list order) at stage index of the league. */
uint32_t season_po_group_make(uint32_t league, int index, const uint32_t *club, int n, const int *start, int *days);

/* The same with the meetings (1 or 2) and the venue of every round (SEASON_PO_VENUE_HOME or SEASON_PO_VENUE_NEUTRAL). */
uint32_t season_po_group_make_at(uint32_t league, int index, const uint32_t *club, int n, const int *start,
                                 int meetings, int venue, int *days);

/* The clubs of a League_Stage or a league in the order of their places (it sorts the table first). Returns the count. */
int season_po_order(uint32_t stage, uint32_t *club, int max);

/* The table row index of a club in a league, or -1. */
int season_po_row_of(uint32_t league, uint32_t club);

/* The points of a club in a League_Stage or a league (row +0x19), or 0 when it has no row. */
int season_po_points(uint32_t league, uint32_t club);

/* A stage table at index. */
uint32_t season_po_table_make(uint32_t league, int index, int name, int matches);

/* Gives a league match to the stage table at index. */
void season_po_table_add(uint32_t league, uint32_t match, int index);

/* A knockout of n clubs (2 or 4, tree order: club 2i at home to club 2i + 1 in the first round) at stage index. */
uint32_t season_po_knockout_make(uint32_t league, int index, const uint32_t *club, int n, int semi_legs,
                                 int final_legs, int name);

/* The same with the venue of the final (SEASON_PO_VENUE_HOME or SEASON_PO_VENUE_NEUTRAL). */
uint32_t season_po_knockout_make_at(uint32_t league, int index, const uint32_t *club, int n, int semi_legs,
                                    int final_legs, int name, int final_venue);

/* The same with the away goals rule of its rounds of two legs: away_off 1 turns it off (the caller reads the season's
 * tie rule, season_tie_away of season_tie_rules.h); 0, as the two functions above, leaves it on. */
uint32_t season_po_knockout_make_rules(uint32_t league, int index, const uint32_t *club, int n, int semi_legs,
                                       int final_legs, int name, int final_venue, int away_off);

/* The same with the level rule of every round (0.7.4 slice 19b). */
#define SEASON_PO_LEVEL_PENALTIES 0
#define SEASON_PO_LEVEL_HOME 1
#define SEASON_PO_LEVEL_AWAY_HOST 2
#define SEASON_PO_LEVEL_AWAY_OFF 3
uint32_t season_po_knockout_make_level(uint32_t league, int index, const uint32_t *club, int n, int semi_legs,
                                       int final_legs, int name, int final_venue, int level);

/* From the wrap of Cup::decide_tie_winner 0x51f2f0 (season_uefa.c), after the original, with its result in cpu.eax: a
 * tie of a SEASON_PO_LEVEL_AWAY_HOST round. */
int season_po_tie_result(uint32_t fixture);

/* The winner (result 1) and the finalist (result 2) of a complete knockout stage. */
int season_po_knockout_winners(uint32_t stage, uint32_t *win, uint32_t *second);

/* The stage at index of a league (0 to +0x30), or 0. */
uint32_t season_po_stage_at(uint32_t league, int index);

/* 1 when a League_Stage or Cup_Stage is complete (its vtable +0x10, check_complete(0, 1), as 0x6849b3..0x6849be). */
int season_po_stage_done(uint32_t stage);

/* The days to the update day of the league's table entry (its season change), or -1. */
int season_po_days_to_change(uint32_t league);

/* For League. */
int season_po_rows_swap(uint32_t league, uint32_t win, uint32_t second, uint32_t *saved, int max);
void season_po_rows_restore(uint32_t league, const uint32_t *saved, int n);

/* After League::record_final_positions 0x68aa30 (club +0x5f the row index + 1 of each club of the division,
 * 0x68aa6d): the winner takes place 1, the finalist place 2, and the other clubs of the division follow in their
 * table order. */
void season_po_final_places(uint32_t league, uint32_t win, uint32_t second);

#endif

/* The stages of the Brazilian leagues after their table (0.7.4 slice 21, issue 191): a round of two-leg ties and a
 * group, each one stage of the league's stage array. A round of k ties is one Cup_Stage of one round, so every round
 * gets its own home sides (the better club has the second leg) and its own rule of level ties. The shapes of slice 4
 * (season_po_shapes.h) make a knockout of two rounds in one stage, with the home sides of the bracket, and weekly
 * groups. Brazil only (L7: a shape that one nation uses stays in its files). */
#ifndef RECOMP_SEASON_BRA_STAGE_H
#define RECOMP_SEASON_BRA_STAGE_H

#include <stdint.h>

#define BRA_LEVEL_PENALTIES 0       /* extra time and penalties in the second leg */
#define BRA_LEVEL_BETTER 1          /* the home side of the second leg goes through: no extra time, no penalties, no
                                     * away goals (season_ladder.c: +0x0f 0x800 | 0x4, 0x51f64c..0x51f670) */

/* The round ids: the names of the rounds (the class's semi-finals and final, 0x42c96c, 0x42c9eb). */
#define BRA_ROUND_QF 0x78
#define BRA_ROUND_SF 0x82
#define BRA_ROUND_FINAL 0x96

#define BRA_LEVEL_FLAGS 0x100       /* 0x100 | flags: the match flags of the second leg (1 penalties, 4 no away goals) */

#define BRA_TIE_CLUBS_MAX 64

/* A round of ties (2 to 64 clubs, an even count): club[2i] is at home in the first leg to club[2i + 1]. The draw on day
 * draw_in and the first legs on day match_in from today, the second legs leg_days later. The stage sits at index of the
 * league's array (the caller makes the room) and +0x30 counts it. Returns the stage, or 0. */
uint32_t season_bra_ties(uint32_t league, int index, const uint32_t *club, int n, int round_id, int level, int draw_in,
                         int match_in, int leg_days);

/* The winners of a complete round, each once; returns their count (at most max). */
int season_bra_tie_winners(uint32_t stage, uint32_t *win, int max);

/* A group of n clubs (2 to 8, `meetings` 1 or 2) whose rounds are on Sundays and Wednesdays from the first of them at
 * least 2 days away. Returns the stage, or 0. */
uint32_t season_bra_group(uint32_t league, int index, const uint32_t *club, int n, int meetings);

/* The days from today to the last round of such a group, or -1 (no date template). */
int season_bra_group_days(uint32_t league, int n, int meetings);

/* Room for `slots` stages in the league's stage array (the stages made are kept). */
int season_bra_room(uint32_t league, int slots);

#endif

/* Spain: the promotion play-offs of the third tier, Segunda División B and Primera Federación (0.7.4 slice 11, items
 * P19, P20 and P21; season_spa_playoffs.c). Spain's own code: no other nation calls it. */
#ifndef RECOMP_SEASON_SPA_PLAYOFFS_H
#define RECOMP_SEASON_SPA_PLAYOFFS_H

#include <stdint.h>

/* The places of a group of the form with two groups (season_divisions.c group_places) in a season whose play-off this
 * file plays (P21): 1 the group winner, *playoff 4 (2nd to 5th). 0 else (the caller keeps its places). */
int season_spa_po_group_places(int season, int *up, int *playoff);

/* The stage count +0x2c of the form with two groups (season_divisions.c group_build sets 1, the group stage): 1 plus the
 * play-off's stages in a P21 season. */
int season_spa_po_stage_count(uint32_t obj, int season);

/* From the wrap of Cup::decide_tie_winner 0x51f2f0 (season_uefa.c), after the original, with its result in cpu.eax: a
 * two-leg tie of a round of this file's play-off whose rule is extra time, then the higher place (P21),
 * level after extra time (result 4), goes to the second leg's home side, the higher place (+0x3d 8, result 1, as
 * season_ladder_tie_result does for a ladder). 1 when it did. */
int season_spa_po_tie_result(uint32_t fixture);

/* The wrap of League::record_season_honours 0x684640 (season_sizes_arg.c): in a season whose title final (P20, P21 to
 * 2024/25) is complete, its winner and finalist go to rows 0 and 1 of the third tier's table for the call (the club
 * pointers of the rows, whichever group the finalists come from); saved gets the rows, the count is returned (0:
 * nothing done). season_po_rows_restore puts them back. */
int season_spa_po_honours(uint32_t obj, uint32_t *saved, int max);

/* The original reads stage slots 0 to 2 of the third tier as group tables (SpaFirst::resolve_b_team_clashes 0x850970
 * at 0x8509a3..0x8509ca, SpaSecondB::get_club_array 0x8581a0). In the form with two groups slots 1 and 2 hold this
 * file's Cup_Stages in a P21 season: around such a call, hide clears them (saved gets the pointers) and show puts them
 * back. obj: the third tier's object, or 0 for the one of [0x9cf7b8]. */
void season_spa_po_hide(uint32_t obj, uint32_t saved[2]);
void season_spa_po_show(uint32_t obj, const uint32_t saved[2]);

/* From the wrap of the fixture add 0x5aa680 (season_kind_cup_breaks.c), before the original: a one-match tie of the
 * play-off of 2020/21 (S14) or 2021/22 (P21) gets its extra time back (Cup::create_tie_fixtures keeps only the 0x800 of the higher
 * place, 0x51cd87..0x51cdce), or extra time and penalties when both clubs hold the same place in their groups. */
void season_spa_po_fixture(uint32_t fixture);

/* After the set_up_rules of the third tier (season_divisions.c) and after the class's builder of group slot `slot`
 * (0x857210): in the subgroups season (S14) no place of a group moves by itself (+0xbe to +0xc1 0); the play-off and
 * the sections set the statuses. In 2019/20 (row spa-148, no relegation) nobody goes down and no place plays out (+0xc0 and
 * +0xc1 0). */
void season_spa_po_rules(uint32_t obj, int slot);

/* 1 when a stage object is a League_Stage (type +0x43 2), the only kind of the original's group slots. */
int season_spa_po_is_group(uint32_t stage);

/* 1 in a season of the subgroups and the five groups (S14, 2020/21): the rules row and the test switches. */
int season_spa_po_s14(int season);

#endif

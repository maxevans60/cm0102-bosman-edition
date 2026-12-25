/* Spain: the promotion play-offs of the third tier, Segunda División B and Primera Federación (0.7.4 slice 11, items
 * P19, P20 and P21; season_spa_playoffs.c). */
#ifndef RECOMP_SEASON_SPA_PLAYOFFS_H
#define RECOMP_SEASON_SPA_PLAYOFFS_H

#include <stdint.h>

/* The places of a group of the form with two groups (season_divisions.c group_places) in a season whose play-off this
 * file plays (P21): 1 the group winner, *playoff 4 (2nd to 5th). 0 else (the caller keeps its places). */
int season_spa_po_group_places(int season, int *up, int *playoff);

/* The stage count +0x2c of the form with two groups (season_divisions.c group_build sets 1, the group stage): 1 plus
 * the play-off's stages in a P21 season. */
int season_spa_po_stage_count(uint32_t obj, int season);

/* From the wrap of Cup. */
int season_spa_po_tie_result(uint32_t fixture);

/* The wrap of League. */
int season_spa_po_honours(uint32_t obj, uint32_t *saved, int max);

/* The original reads stage slots 0 to 2 of the third tier as group tables (SpaFirst::resolve_b_team_clashes 0x850970
 * at 0x8509a3..0x8509ca, SpaSecondB::get_club_array 0x8581a0). */
void season_spa_po_hide(uint32_t obj, uint32_t saved[2]);
void season_spa_po_show(uint32_t obj, const uint32_t saved[2]);

/* From the wrap of the fixture add 0x5aa680. */
void season_spa_po_fixture(uint32_t fixture);

/* After the set_up_rules of the third tier. */
void season_spa_po_rules(uint32_t obj, int slot);

/* 1 when a stage object is a League_Stage (type +0x43 2), the only kind of the original's group slots. */
int season_spa_po_is_group(uint32_t stage);

/* 1 in a season of the subgroups and the five groups (S14, 2020/21): the rules row and the test switches. */
int season_spa_po_s14(int season);

#endif

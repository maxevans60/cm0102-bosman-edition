/* The Greek play-offs and play-outs (0.7.4 slice 14): season_gre_po.c. */
#ifndef RECOMP_SEASON_GRE_PO_H
#define RECOMP_SEASON_GRE_PO_H

#include <stdint.h>

/* After each set_up_rules of a Greek league (season_playoffs_rules): the stage count and the notes of a season with a
 * form. 1 when the season has one (the plain play-off kinds leave the object). */
int season_gre_po_rules(uint32_t obj);

/* At the end of season_divisions_rules: the places of a Greek league in a season whose two groups of the second tier
 * play a joint form (2013/14, 2014/15, 2021/22). */
void season_gre_po_places(uint32_t obj);

/* advance_stage (the empty function 0x5a8f60): 1 when the object plays a form this season. */
int season_gre_po_advance(uint32_t obj);

/* The result handler 0x686940: 1 when the result is of a stage of a form (the settle reads the complete stages). */
int season_gre_po_result(uint32_t obj, int stage);

/* 1 while the object's form is not settled. */
int season_gre_po_live(uint32_t obj);

/* For season_playoffs_hold: 2 entry e waits for a form, 1 its forms are settled, 0 none. */
int season_gre_po_unfinished(int e, int year, const char **file);

/* After League::record_final_positions 0x68aa30: the order of the European group takes the places 2 to 5. */
void season_gre_po_final_places(uint32_t obj);

/* The first day (from 1 January of base) that the rounds of the groups may not take in an edition whose second stage
 * needs time (season_sizes.c season_sizes_schedule), or 0. */
int season_gre_po_cut(uint32_t obj, const char *file, int base);

#endif

/* The K League of two stages and a championship, 2004 to 2006 (0.7.4 slice 4, item S02), and its championship
 * play-off of the top six, 2007 to 2011 (slice 19, item S03). */
#ifndef RECOMP_SEASON_KOR_STAGES_H
#define RECOMP_SEASON_KOR_STAGES_H

#include <stdint.h>

/* After set_up_rules of a league (season_playoffs_rules calls it first): the stages of a K League season of two stages,
 * or their end. */
void season_kor_stages_rules(uint32_t obj);

/* The wrap of advance_stage 0x5a8f60 (season_uefa_cup.c): 1 when obj is the K League of a stage season and the call
 * is handled (the championship is made, or the season closes without it). */
int season_kor_stages_advance(uint32_t obj);

/* The wrap of the result handler 0x686940 (season_playoffs.c): 1 when a result of a stage of the K League of a stage
 * season is handled here (the caller returns 0). */
int season_kor_stages_result(uint32_t obj, int stage, int code, uint32_t club);

/* The wrap of League::record_season_honours 0x684640 (season_sizes_arg.c): 1 when the championship's winner and
 * finalist took rows 0 and 1 for the call (saved holds the rows, at most max); season_po_rows_restore puts them back.
 * */
int season_kor_stages_honours(uint32_t obj, uint32_t *saved, int max);

/* The wrap of League::record_final_positions 0x68aa30 (season_bel_playoffs.c), after the original: the championship's
 * winner and finalist take places 1 and 2. */
void season_kor_stages_final_places(uint32_t obj);

#endif

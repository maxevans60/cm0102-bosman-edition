/* The promotion play-offs of the Serie C1 groups and of the single Serie C, and the play-out between groups of
 * 2018/19 (0.7.4 slice 10, items P13 to P16). */
#ifndef RECOMP_SEASON_ITA_C_PLAYOFF_H
#define RECOMP_SEASON_ITA_C_PLAYOFF_H

#include <stdint.h>

/* After set_up_rules of a C1 group or group C (season_sizes.c, season_divisions_ita.c): the places of the season's
 * play-off (+0xbe 1, +0xbf the group's clubs in it), no stage yet, and the shape note ladder:N. */
void season_ita_c_rules(uint32_t obj);
/* From the wrap of the class's stage builder (season_divisions_ita.c): 1 when the season plays one of these forms and
 * the stages are built (or the build waits a day); 0: the class's builder runs. */
int season_ita_c_build(uint32_t obj);
/* Before Cup::draw_round (season_playoffs_draw_round): 1 when cup is the play-off stage of a group; its round's ties are
 * written. */
int season_ita_c_draw_round(uint32_t cup, int round);
/* For the wait of a season change (season_playoffs.c entry_playoffs): 1 while a group's final table waits for these
 * stages. */
int season_ita_c_pending(uint32_t obj);

/* At the season change (season_divisions_ita.c choose_promoted): 1 when the season that group A played had a play-off
 * of the three groups, whose winners (status 0) all go up, two in 2018/19 when Serie B grew from 19 to 20. */
int season_ita_c_all_up(uint32_t group_a);

#endif

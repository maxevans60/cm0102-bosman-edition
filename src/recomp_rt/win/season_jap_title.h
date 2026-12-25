/* The J1 championship stage of 2015 and 2016 (0.7.4 slice 19, item S04). See season_jap_title.c. */
#ifndef RECOMP_SEASON_JAP_TITLE_H
#define RECOMP_SEASON_JAP_TITLE_H

#include <stdint.h>

/* 1 for a J1 rules row of the championship stage (aus-jap-kor-203, -204). Host code: reads only the tables. */
int season_jap_title_row(int season);

/* The stage number that the class's result handler and news should see for a stage of the championship stage: the
 * last tie is the class's final (2), a tie before it 3 (no text, no record). */
int season_jap_title_stage(uint32_t obj, int stage);

/* For the wrap of JapJ1::update_staff_records_for_status 0x663db0 (club, code, stage, changed): 1 when handled here,
 * with *ret the handler's return value (a double winner who only qualifies; a tie before the final). */
int season_jap_title_result(uint32_t obj, uint32_t club, int code, int stage, uint32_t changed, uint32_t *ret);

/* For the wrap of JapJ1::record_season_honours 0x664390: 1 when the honours of the championship stage's final were
 * recorded here, 2 when there was no championship stage (the caller takes the League's honours), 0 otherwise. */
int season_jap_title_honours(uint32_t obj);

/* Notes the forms of a season of the championship stage (season_shape_form, fin_plan_j1_forms) at its set-up: the end
 * line of the rules report comes before the stage is drawn. */
void season_jap_title_form(uint32_t obj, int season);

#endif

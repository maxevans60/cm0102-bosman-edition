/* The MLS in a season game (season_mls.c): the original's form with clubs it does not know, and the MLS of real life
 * from 2002 (0.7.2 gap row 7, season_mls_plan.h). */
#ifndef RECOMP_SEASON_MLS_H
#define RECOMP_SEASON_MLS_H

#include <stdint.h>

/* The club count of the division in a season of the new form (its rules row), or -1 when the original's form
 * plays (season_clubs.c class_size). */
int season_mls_division_size(const char *division, int season);

/* From the wrap of slot +0x30, 0x401b90 (season_acl_groups.c): 1 when obj is a UsaMls of the new form; it has given the
 * honours. */
int season_mls_honours(uint32_t obj);

/* The name of stage name id `id` of the MLS object obj in 2027-28 ("Division Series", "Overall"), or NULL. */
const char *season_mls_stage_name(uint32_t obj, int id);

#endif

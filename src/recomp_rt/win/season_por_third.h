/* Portugal's third tier after its series. */
#ifndef RECOMP_SEASON_POR_THIRD_H
#define RECOMP_SEASON_POR_THIRD_H

#include <stdint.h>

/* After the class's zone or group builder of a season (PorSecondB::create_zone_stage 0x7d2870, slot 1): the stage
 * count of the season's second stage. */
void season_por_third_setup(uint32_t obj);

/* advance_stage (the empty function 0x5a8f60): 1 when the object is Portugal's third tier in a season with a second
 * stage (the stage is built, waits, or the season is settled). */
int season_por_third_advance(uint32_t obj);

/* The result handler 0x686940: 1 when the result is of a stage of the second stage (dropped: the settle reads the
 * stages when they are complete). */
int season_por_third_result(uint32_t obj, int stage);

/* After each set_up_rules of the Segunda Liga. */
void season_por_third_upper_rules(uint32_t obj);

/* 1 while the object holds stages of the second stage beyond its base slots. */
int season_por_third_live(uint32_t obj);

/* For season_playoffs_hold. */
int season_por_third_unfinished(int e, int year, const char **file);

#endif

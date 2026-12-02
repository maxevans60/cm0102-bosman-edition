/* The Superliga's play-offs (0.7.4 slice 15, items P28, P34 and P35). See season_den_playoffs.c. */
#ifndef RECOMP_SEASON_DEN_PLAYOFFS_H
#define RECOMP_SEASON_DEN_PLAYOFFS_H

#include <stdint.h>

/* The last rule step of set_up_rules (season_sizes_rules): the stages and the places of the Superliga and the 1st
 * Division of the edition. */
void season_den_rules(uint32_t obj);
/* After League::update_for_date 0x6847c0: makes the ties whose clubs are known. */
void season_den_update(uint32_t obj);
/* The wrap of 0x5a8f60: 1 when obj is the Superliga with play-offs this edition. */
int season_den_advance(uint32_t obj);
/* The wrap of 0x686940: 1 when the result is one of its ties. */
int season_den_result(uint32_t obj, int stage);
/* The wrap of 0x68aa30, after the original: the clubs that go down and up, and the European place of the last tie. */
void season_den_final_places(uint32_t obj);
/* season_playoffs_hold: 0 no such league in entry e, 1 its ties are complete, 2 not (*file gets its file). */
int season_den_unfinished(int e, int year, const char **file);
/* 1 when obj is the Superliga with play-offs and they have begun (season_playoffs.c leaves it out of the net). */
int season_den_holds(uint32_t obj);
/* The relegation places for the rules report: the row's, because the ties decide them (+0xc1 is 0). */
void season_den_report_places(uint32_t obj, int *down);

#endif

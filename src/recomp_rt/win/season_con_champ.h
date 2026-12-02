/* The CONCACAF Champions Cup in its real form of each edition (0.7.4 slice 28): season_con_champ.c. */
#ifndef RECOMP_SEASON_CON_CHAMP_H
#define RECOMP_SEASON_CON_CHAMP_H

#include <stdint.h>

#include "season_club_chain.h"

int season_con_champ_is(uint32_t obj);                              /* the ConChamp object */
const SeasonChain *season_con_champ_playing(uint32_t obj);          /* its chain when it holds the stages, or NULL */
int season_con_champ_clubs(int year);                               /* the club list of the chain of a year, or 0 */
int season_con_champ_pick(uint32_t obj);                            /* after the original's picker; 1 with a chain */
int season_con_champ_rounds(uint32_t obj, int stage, uint32_t count_ptr);
void season_con_champ_update(uint32_t obj);
int season_con_champ_advance(uint32_t obj);
uint32_t season_con_champ_final(uint32_t obj);

/* season_club_cups.c: the club of a nation that is not in skip and comes first in its league, else by reputation. */
uint32_t season_club_next_of_nation(uint32_t nation, const uint32_t *skip, int n);

#endif

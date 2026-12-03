/* The Oceania club competition in its real form of each edition (0.7.4 slice 28): season_ofc_champ.c. */
#ifndef RECOMP_SEASON_OFC_CHAMP_H
#define RECOMP_SEASON_OFC_CHAMP_H

#include <stdint.h>

#include "season_club_chain.h"

int season_ofc_champ_is(uint32_t obj);                  /* the OceaniaClubChamp object (a League, not a Cup) */
/* The club list of the chain for phase `phase` and later; out holds CHAIN_CLUBS. Returns its length. */
int season_ofc_champ_list(uint32_t obj, const SeasonChain *c, int phase, uint32_t *out);
uint32_t season_ofc_champ_final(uint32_t obj);          /* the final's stage, or 0 */
int season_ofc_champ_no_winner(uint32_t obj);           /* 1 for a chain that stopped: no final, and no class knockout */

#endif

/* The Brazilian state championships by their real form, game part (0.7.4 slice 21c; season_bra_champ.c). */
#ifndef RECOMP_SEASON_BRA_CHAMP_H
#define RECOMP_SEASON_BRA_CHAMP_H

#include <stdint.h>

/* At a new game and a load. */
void season_bra_champ_reset(void);
/* create_table of a state object: 1 when the edition plays a form (the wrap has returned). */
int season_bra_champ_create(uint32_t obj);
/* From the wrap of League::create_fixtures 0x6835c0: the fixed list of a table of a form (else 0), and its end. */
uint32_t season_bra_champ_fixtures(uint32_t league);
void season_bra_champ_fixtures_end(void);
/* FIXTURE_MANAGER::add_fixture 0x5aa680: 1 for an entry that is no match. */
int season_bra_champ_drop_fixture(uint32_t fixture);
/* League::check_complete 0x689ad0 (rt_league_played_target): 0 when a table of a form is played. */
uint32_t season_bra_champ_played_target(uint32_t obj, uint32_t original);

#endif

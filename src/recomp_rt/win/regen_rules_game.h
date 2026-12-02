/* The calls of other files into regen_rules.c. */
#ifndef RECOMP_REGEN_RULES_GAME_H
#define RECOMP_REGEN_RULES_GAME_H

#include <stdint.h>

int regen_game_random(int n);              /* the game's generator: 0 to n - 1 */

/* Before 0x7abac0 (youth_pool.c): the pool entry that gives its player data to the new player. */
void regen_new_player(uint32_t pool);

/* The strong nation that gets the new player of this pool entry (RULE_REGEN_STRONG_NATIONS), or -1. nation is the
 * record of the pool's nation. One draw when it moves him. */
int regen_strong_nation(uint32_t pool, uint32_t nation);
/* The nation whose ages he gets during 0x7abac0, 0 for his own. */
void regen_set_age_nation(uint32_t nation);

/* 1 when the entry for PLAYER_REGEN::add_retirement 0x7a8510 stays out (RULE_RETIREMENTS). */
int regen_rules_keeps_playing(uint32_t entry);

#endif

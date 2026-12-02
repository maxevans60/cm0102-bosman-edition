/* The calls of other files into regen_rules.c. */
#ifndef RECOMP_REGEN_RULES_GAME_H
#define RECOMP_REGEN_RULES_GAME_H

#include <stdint.h>

int regen_game_random(int n);              /* the game's generator: 0 to n - 1 */

/* Before 0x7abac0 (youth_pool.c): the pool entry that gives its player data to the new player. */
void regen_new_player(uint32_t pool);

#endif

/* The rule options "More real fitness" and "Handling and reflexes less linked" (0.8.0 slice 29, GitHub issue 216;
 * tools/recomp/fitness_keepers.py has the trace). Off, every hook takes the original's path. */
#include "win.h"
#include "rules.h"
#include "../rt.h"

/* Injury::update_player_fitness 0x62c680 at 0x62c9ab and Injury::init_squad_fitness 0x62a920 at 0x62a9a1: 1 takes
 * the path of a club whose season is on. */
uint32_t rt_fitness_fix(void)
{
    return (uint32_t)rule_on(RULE_FITNESS);
}

/* staff_normalise_player_attributes 0x538bc0 at 0x538e7b and 0x538ec0 at 0x539417: 1 keeps a goalkeeper's Handling
 * and Reflexes apart. */
uint32_t rt_keepers_fix(void)
{
    return (uint32_t)rule_on(RULE_KEEPERS);
}

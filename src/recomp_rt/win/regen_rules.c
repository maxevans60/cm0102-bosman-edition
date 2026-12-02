/* The rule option RULE_REGEN_FIXES (0.8.0 slice 10, issue 129), for PLAYER_REGEN. The addresses and what the original
 * does are in docs/research/2026-12-02-regen-rules-0.8.0.md. The constants of the original that the sites of
 * tools/recomp/regen_rules.py replace come from here, and each is the original's with the option off.
 *
 * 1. Clubs. pick_best_club_for_player 0x7ad0e0 and pick_club_from_nation_list 0x7ad590 give a new player to a club
 *    with fewer than 50 players (0x7ad1bd, 0x7ad6aa). The fix takes 45. With no such club he stays without one.
 * 2. Ages. 0x7abac0 gives 23 to 27 years to a new player of a nation that is not loaded and had fewer than 350
 *    players (0x7abe9a, 0x7abea6). The fix gives him the ages of the other nations (0x7ac3dd).
 * 3. Positioning. The daily staff update 0x5ce2d0 adds 0 or 1 a year to the Positioning (+0x39) of a player over 32
 *    with no limit (0x5d54b9), and to a defender or keeper of 30 to 32 below 15 (0x5d5740). 0x7abac0 takes away
 *    Anticipation and Decisions from the player data that it gives to the new player, but never Positioning, so the
 *    growth of each career stays in the data for the next one. The fix rolls Positioning again, in the spread of
 *    the 2001 data, before 0x7abac0 brings the attributes into line. */
#include "regen_rules.h"
#include "regen_rules_game.h"
#include "rules.h"
#include "win.h"
#include "../rt_host.h"

#define PLAYER_TABLE 0xae23c4u      /* the player data, 0x46 bytes a player */
#define PLAYER_SIZE 0x46u
#define F_RANDOM 0x0090cfc0u        /* utils_random, cdecl (n): 0 to n - 1 */

int regen_game_random(int n)
{
    uint32_t a[1] = {(uint32_t)n};
    Cpu saved = cpu;
    uint32_t k = rt_callback(F_RANDOM, 1, a);
    if (rt_unwinding) return 0;
    cpu = saved;
    return (int)k;
}

uint32_t rt_regen_club_limit(void) { return rule_on(RULE_REGEN_FIXES) ? 45u : 50u; }
uint32_t rt_regen_older_limit(void) { return rule_on(RULE_REGEN_FIXES) ? 0u : 0x15eu; }

static uint32_t pool_player(uint32_t pool) { return rd32(g_mem, PLAYER_TABLE) + rd32(g_mem, pool) * PLAYER_SIZE; }

void regen_new_player(uint32_t pool)
{
    if (!rule_on(RULE_REGEN_FIXES)) return;
    uint32_t p = pool_player(pool);
    int v = regen_positioning((int8_t)g_mem[p + 0xf], (int8_t)g_mem[p + 0x10], (int8_t)g_mem[p + 0x11],
                              (int8_t)g_mem[p + 0x12], regen_game_random);
    if (!rt_unwinding) g_mem[p + 0x39] = (uint8_t)v;
}

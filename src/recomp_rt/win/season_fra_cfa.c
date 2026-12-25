/* The French CFA background league in a season game (fix of "virtual_staff..cpp 195", 2025/26). */
#include "win.h"
#include "season_names.h"

#include <stdio.h>

#define CLUBS 0xae23b4u
#define CLUB_COUNT 0xae235cu
#define NATION_COUNT 0xae2350u
#define CLUB_SIZE 0x245u
#define CLUB_DIVISION 0x57u
#define KEY_A 0x9cf5ccu
#define KEY_B 0x9cf5d0u
#define GROUPS_CLUBS 0x48

uint32_t rt_fra_cfa_lower_cap(uint32_t original)
{
    if (!season_game_changes()) return original;
    uint32_t base = rd32(g_mem, CLUBS);
    int32_t count = (int32_t)rd32(g_mem, CLUB_COUNT) - 2 * (int32_t)rd32(g_mem, NATION_COUNT);
    int32_t a = (int32_t)rd32(g_mem, KEY_A), b = (int32_t)rd32(g_mem, KEY_B);
    int upper = 0;
    for (int32_t i = 0; i < count; i++) {
        uint32_t d = rd32(g_mem, base + (uint32_t)i * CLUB_SIZE + CLUB_DIVISION);
        if (!d) continue;
        int32_t id = (int32_t)rd32(g_mem, d);
        upper += id == a || id == b;
    }
    int cap = GROUPS_CLUBS - upper;
    if (cap < 0) cap = 0;
    static int said;
    if ((uint32_t)cap != original && !said++)
        fprintf(stderr, "recomp: french cfa: %d clubs of the two upper divisions, so up to %d lower clubs (the "
                        "original takes %u)\n", upper, cap, original);
    return (uint32_t)cap;
}

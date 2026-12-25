/* Domestic cups with a fixed number of places that a season's divisions leave short (0.6.0 release test, O260 row A6:
 * the causes of the cup place fills of season_cup_entrants.c, cup by cup). */
#include "win.h"
#include "season.h"
#include "season_names.h"

#include <stdio.h>

#define CUP_TEAMS 0x3eu
#define CUP_TEAM_LIST 0xa7u
#define ENTRY 6u
#define CLUBS 0xae23b4u
#define CLUB_COUNT 0xae235cu
#define CLUB_COUNT_LESS 0xae2350u
#define CLUB_SIZE 0x245u
#define CLUB_DIVISION 0x57u
#define CLUB_REPUTATION 0x80u
#define KEY_LEINSTER_LEAGUE 0x9cf854u
#define KEY_MUNSTER_LEAGUE 0x9cf850u
#define KEY_POL_TOP 0x9cf858u

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

/* Fills the empty places from..to - 1 of cup with the clubs of the division of key not in the list, by reputation;
 * byte4 is the entry's round byte (+4). */
static void top_up(uint32_t cup, uint32_t key, int from, int to, int places, int byte4, const char *name,
                   const char *pool)
{
    if (!season_game_changes() || !readable(cup)) return;
    uint32_t list = rd32(g_mem, cup + CUP_TEAM_LIST), table = rd32(g_mem, CLUBS);
    int32_t div = (int32_t)rd32(g_mem, key);
    if (!readable(list) || !readable(table) || div < 0) return;
    int clubs = (int)rd32(g_mem, CLUB_COUNT) - 2 * (int)rd32(g_mem, CLUB_COUNT_LESS), empty = 0, filled = 0;
    for (int i = from; i < to; i++) {
        uint32_t at = list + ENTRY * (uint32_t)i;
        if (readable(rd32(g_mem, at))) continue;
        empty++;
        uint32_t best = 0;
        for (int k = 0; k < clubs && k < 200000; k++) {
            uint32_t c = table + CLUB_SIZE * (uint32_t)k, d = rd32(g_mem, c + CLUB_DIVISION);
            if (!readable(d) || (int32_t)rd32(g_mem, d) != div) continue;
            int in = 0;
            for (int j = 0; j < places && !in; j++) in = rd32(g_mem, list + ENTRY * (uint32_t)j) == c;
            int better = !best || (int16_t)rd16(g_mem, c + CLUB_REPUTATION) >
                                      (int16_t)rd16(g_mem, best + CLUB_REPUTATION);
            if (!in && better) best = c;
        }
        if (!best) continue;
        wr32(g_mem, at, best);
        if (byte4 >= 0) g_mem[at + 4] = (uint8_t)byte4;
        g_mem[at + 5] = 0;
        filled++;
    }
    if (empty)
        fprintf(stderr, "recomp: cup places: %s %d: %d of %d places empty, %d from %s\n", name,
                (int16_t)rd16(g_mem, cup + 0x40), empty, places, filled, pool);
}

/* The new list of IreLeinsterCup::select_clubs (0x60 bytes, 0x636a98), IreMunsterCup::collect_entrants (0x78,
 * 0x638e4b) and PolCup::collect_entrants (0x138, 0x7c856f), at its store to +0xa7 (0x636aa2, 0x638e55, 0x7c8579). */
uint32_t rt_cup_places_list(uint32_t list, uint32_t bytes)
{
    if (season_game_changes() && readable(list) && readable(list + bytes - 1u))
        for (uint32_t i = 0; i < bytes; i++) g_mem[list + i] = 0;
    return list;
}

void o_00636a80(void);
void o_00638e30(void);

/* IreLeinsterCup::select_clubs, thiscall () ret 0 (constructor and start_new_season 0x636c20). */
RT_WRAP(00636a80, regional_leinster_clubs)
{
    uint32_t cup = cpu.ecx;
    o_00636a80();
    if (rt_unwinding) return;
    uint32_t eax = cpu.eax;
    top_up(cup, KEY_LEINSTER_LEAGUE, 0, 16, 16, -1, "ire_leinster_cup", "its senior league");
    cpu.eax = eax;
}

/* IreMunsterCup::collect_entrants, thiscall () ret 0 (constructor and start_new_season 0x6390d0). */
RT_WRAP(00638e30, regional_munster_clubs)
{
    uint32_t cup = cpu.ecx;
    o_00638e30();
    if (rt_unwinding) return;
    uint32_t eax = cpu.eax;
    top_up(cup, KEY_MUNSTER_LEAGUE, 0, 20, 20, -1, "ire_munster_cup", "its senior league");
    cpu.eax = eax;
}

/* The Polish Cup. */
#define KEY_POL_SECOND 0x9cf85cu
#define KEY_POL_LOWER 0x9cf868u
void o_007c8550(void);

RT_WRAP(007c8550, places_pol_cup)
{
    uint32_t cup = cpu.ecx;
    o_007c8550();
    if (rt_unwinding) return;
    uint32_t eax = cpu.eax;
    int count = readable(cup) ? (int16_t)rd16(g_mem, cup + CUP_TEAMS) : 0;
    if (count > 36) {
        top_up(cup, KEY_POL_TOP, 36, count, count, 1, "pol_cup", "this season's top division");
        top_up(cup, KEY_POL_SECOND, 36, count, count, 1, "pol_cup", "this season's Second Division");
        top_up(cup, KEY_POL_LOWER, 36, count, count, 1, "pol_cup", "the Lower Division");
    }
    cpu.eax = eax;
}

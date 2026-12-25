/* The team list of the European Championship finals with fewer teams than places. */
#include "euro_finals.h"
#include "win.h"
#include "../rt.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SLOT_SIZE 6u
#define TEAMS 0x14u       /* the slots (0x57bda1) */
#define COUNT 0x36u       /* s16, the teams in the list (0x57be7d, 0x57c1bf) */
#define SIZE 0x38u        /* s16, 16 (0x57bd93) */
#define MAX_SLOTS 16
#define NATIONS 0xae23a8u /* the nation table, 0x122 bytes a nation */
#define NATION_ROW 0x122u
#define NATION_COUNT 0xae2350u
#define CLUBS 0xae23b4u   /* the club table, 0x245 bytes a club */
#define CLUB_ROW 0x245u
#define CLUB_COUNT 0xae235cu
#define CLUB_NATION 0x53u /* the nation of a club, a pointer after the load */

/* The key ids of the default list, in the order of 0x57bf2f..0x57c0e3 (slots 2 to 15). */
static const uint32_t default_keys[] = {0x9cf360, 0x9cf2fc, 0x9cf488, 0x9cf45c, 0x9cf444, 0x9cf314, 0x9cf300,
                                        0x9cf510, 0x9cf2e4, 0x9cf2c0, 0x9cf228, 0x9cf2ac, 0x9cf268, 0x9cf408};

/* The national team club of the key nation in key, as set_up_team_list gets it (nation = 0xae23a8 + key * 0x122 at
 * 0x57bf34, then 0x53b3d0: club row id + clubs - 2 * nations at 0x53b4c2), or 0 when it is not in the tables. */
static uint32_t key_national_team(uint32_t key)
{
    int32_t k = (int32_t)rd32(g_mem, key), nations = (int32_t)rd32(g_mem, NATION_COUNT),
            clubs = (int32_t)rd32(g_mem, CLUB_COUNT);
    uint32_t nation_table = rd32(g_mem, NATIONS), club_table = rd32(g_mem, CLUBS);
    if (k < 0 || k >= nations || !nation_table || !club_table) return 0;
    int32_t row = (int32_t)rd32(g_mem, nation_table + (uint32_t)k * NATION_ROW) + clubs - 2 * nations;
    return row >= 0 && row < clubs ? club_table + (uint32_t)row * CLUB_ROW : 0;
}

/* 1 for a club with a nation (club +0x53), the test of a real national team. */
static int has_nation(uint32_t club) { return club && rd32(g_mem, club + CLUB_NATION); }

/* The fill of a short list of the EuroChamp at ec, for the seeding (euro_finals.h). */
void euro_finals_fill_short_list(uint32_t ec)
{
    uint32_t t = rd32(g_mem, ec + TEAMS);
    int count = (int16_t)rd16(g_mem, ec + COUNT), size = (int16_t)rd16(g_mem, ec + SIZE);
    const char *off = getenv("RECOMP_BOX_FIXES");
    if (t && count >= 0 && count < size && size <= MAX_SLOTS && !(off && !strcmp(off, "off"))) {
        uint32_t club[MAX_SLOTS];
        uint8_t flag[MAX_SLOTS];
        int n = 0;
        for (int i = 0; i < count; i++) {
            uint32_t c = rd32(g_mem, t + SLOT_SIZE * (uint32_t)i), dup = !has_nation(c);
            for (int k = 0; k < n; k++) dup |= club[k] == c;
            if (!dup) { club[n] = c; flag[n++] = g_mem[t + SLOT_SIZE * (uint32_t)i + 4]; }
        }
        for (size_t d = 0; d < sizeof default_keys / sizeof *default_keys && n < size; d++) {
            uint32_t c = key_national_team(default_keys[d]), dup = !has_nation(c);
            for (int k = 0; k < n; k++) dup |= club[k] == c;
            if (!dup) { club[n] = c; flag[n++] = 0; }
        }
        if (getenv("RECOMP_SCREEN_LOG"))
            fprintf(stderr, "recomp: European Championship finals with %d of %d teams, now %d\n", count, size, n);
        for (int i = 0; i < n; i++) {
            wr32(g_mem, t + SLOT_SIZE * (uint32_t)i, club[i]);
            g_mem[t + SLOT_SIZE * (uint32_t)i + 4] = flag[i];
        }
        wr16(g_mem, ec + COUNT, (uint16_t)n);
    }
}

/* EuroChamp::seed_teams 0x57c710 is wrapped in season_intl_euro.c (0.6.0 slice 27, euro_seeding), which calls
 * euro_finals_fill_short_list on the 16-team path before the original. */

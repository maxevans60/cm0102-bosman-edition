/* The English club list of Welsh and Irish new players in a season game (open item 262). */
#include "win.h"
#include "real_players.h"
#include "season.h"
#include "season_names.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NATIONS 0xae23a8u           /* the nation table, 0x122 bytes a nation (the nation id is its row) */
#define NATION_COUNT 0xae2350u
#define NATION_SIZE 0x122u
#define NATION_LOADED 0x11cu        /* the league flags of a nation: 0 when not loaded */
#define KEY_WALES 0x9cf510u         /* the nation ids that 0x7ad590 maps to England (0x7ad5b6..0x7ad5d5) */
#define KEY_IRELAND 0x9cf2dcu
#define KEY_NORTHERN_IRELAND 0x9cf3e4u
#define KEY_ENGLAND 0x9cf2e4u
#define GAME_YEAR 0xae2c92u         /* the u16 game year, after the s16 day of the year from 0 */

static uint32_t regen, english;     /* the PLAYER_REGEN; the English list (0 not made, 1 none) */

static int original(void)
{
    static int v = -1;
    if (v < 0) {
        const char *e = getenv("RECOMP_TEST_YOUTH_LIST");
        v = e && !strcmp(e, "original");
    }
    return v;
}

/* The nation record of England when it is loaded, else 0. */
static uint32_t england_loaded(int32_t *row)
{
    *row = (int32_t)rd32(g_mem, KEY_ENGLAND);
    if (*row < 0 || *row >= (int32_t)rd32(g_mem, NATION_COUNT) || !rd32(g_mem, NATIONS)) return 0;
    uint32_t rec = rd32(g_mem, NATIONS) + (uint32_t)*row * NATION_SIZE;
    return g_mem[rec + NATION_LOADED] ? rec : 0;
}

/* 1 when the change acts now: a start after 2001/02, or a 2001 start from the 2002/03 season (day 181 is 1 July). */
static int rule_now(void)
{
    if (season_start_year() != SEASON_FIRST_YEAR) return 1;
    int day = (int16_t)rd16(g_mem, GAME_YEAR - 2u), year = (int16_t)rd16(g_mem, GAME_YEAR);
    return (day >= 181 ? year : year - 1) > SEASON_FIRST_YEAR;
}

void o_007acfc0(void);

/* PLAYER_REGEN::build_nation_club_lists 0x7acfc0, thiscall, no arguments: a new game or load forgets the list. */
RT_WRAP(007acfc0, youth_club_lists)
{
    uint32_t self = cpu.ecx;
    regen = english = 0;
    o_007acfc0();
    if (!rt_unwinding) regen = self;
}

/* The list of every English club with a division, from a second call of 0x7acfc0 with England not loaded. 0 when the
 * change does not act in this game. */
static uint32_t english_list(uint32_t self)
{
    int32_t row;
    uint32_t rec;
    if (!season_game_changes() || original() || !(rec = england_loaded(&row))) return 0;
    uint32_t first = rd32(g_mem, self), flags = g_mem[rec + NATION_LOADED];
    Cpu saved = cpu;
    g_mem[rec + NATION_LOADED] = 0;
    cpu.ecx = self;
    rt_callback(0x7acfc0u, 0, NULL);
    if (!rt_unwinding) cpu = saved;     /* an unwind keeps the esp of the frame it resumes */
    g_mem[rec + NATION_LOADED] = (uint8_t)flags;
    uint32_t second = rd32(g_mem, self);
    wr32(g_mem, self, first);
    if (rt_unwinding || !second || second == first) return 0;
    uint32_t all = rd32(g_mem, second + 4u * (uint32_t)row), own = rd32(g_mem, first + 4u * (uint32_t)row);
    if (!all) return 0;
    fprintf(stderr, "recomp: youth club lists: Welsh and Irish new players take the English list of %d clubs, not %d\n",
            (int16_t)rd16(g_mem, all), own ? (int16_t)rd16(g_mem, own) : 0);
    return all;
}

void o_007ad590(void);

/* PLAYER_REGEN::pick_club_from_nation_list 0x7ad590, thiscall (ret 4), the new player on the stack: his club or 0. */
RT_WRAP(007ad590, youth_english_list)
{
    if (real_players_no_club()) {           /* 0.8.0 slice 33: a real new player gets his club after the call */
        rt_ret_stdcall(0, 1);
        return;
    }
    uint32_t self = cpu.ecx, nation = rd32(g_mem, rt_arg(0) + 0x1a), table = rd32(g_mem, self);
    int32_t row = (int32_t)rd32(g_mem, KEY_ENGLAND);
    uint32_t id = nation ? rd32(g_mem, nation) : 0xffffffffu;
    if (self != regen || english == 1 || !table || row < 0 || original() || !rule_now() ||
        (id != rd32(g_mem, KEY_WALES) && id != rd32(g_mem, KEY_IRELAND) && id != rd32(g_mem, KEY_NORTHERN_IRELAND))) {
        o_007ad590();
        return;
    }
    if (!english) {
        english = english_list(self);
        if (rt_unwinding) return;
        if (!english) english = 1;          /* no change in this game: no second try until the next load */
        if (english == 1) {
            o_007ad590();
            return;
        }
    }
    uint32_t slot = table + 4u * (uint32_t)row, own = rd32(g_mem, slot);
    wr32(g_mem, slot, english);
    o_007ad590();
    wr32(g_mem, slot, own);
}

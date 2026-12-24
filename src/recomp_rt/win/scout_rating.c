/* The last scout rating of a player (0.8.0 slice 21, issue 74; option scout_rating, off).
 *
 * PLAYER_SEARCH::report_on_player 0x7b62a0 (search, player, ...) makes a scout's two ratings of 0 to 5 stars: ability
 * at [esp+0x6d] (0x7b687b..0x7b6929) and potential at [esp+0x6e] (..0x7b69ca). They go into the result entry of the
 * search (+0x29 and +0x2a of 0x2d bytes, the stars of the search screen, 0x819620 and 0x8196e0) and into the report
 * (+0x5c, +0x5d). The entries go when the search is cleared or gets another assignment, and the player's profile
 * never shows them. tools/recomp/scout_rating.py calls rt_scout_rating at 0x7b69d5, where both are made, and the
 * runtime keeps the last one for each human manager (the search's +0 is his staff id, set by 0x7ae570, which takes
 * the last 16 staff records only) and player, in the save part of player_log.h. A rating of no stars is kept only for
 * a report that the manager asked for (flag 1 of the call) or when a rating is there: the original shows it nowhere
 * else. The profile's Born line (0x874ff7, text in the buffer 0xde1f64) gets the rating at its end. */
#include "win.h"
#include "turkish.h"
#include "options.h"
#include "player_log.h"
#include "real_players.h"

#include <stdio.h>
#include <string.h>

#define GAME_DATE 0xae2c90u          /* u16 day of the year, u16 year */
#define TEXT 0xde1f64u
#define TEXT_ROOM 1000u
#define PLAYER_SLOT 0xb77c7au        /* s16: the player slot that has the turn */
#define PLAYER_MANAGER 0xb74c26u     /* per player slot, 0x300 bytes apart: the manager's staff record */

void rt_scout_rating(uint32_t search, uint32_t staff, uint32_t ability, uint32_t potential, uint32_t asked)
{
    if (!options_bool(OPT_SCOUT_RATING) || ability > 5 || potential > 5) return;
    ScoutRating r = {rd32(g_mem, search), rd32(g_mem, staff), rd16(g_mem, GAME_DATE), rd16(g_mem, GAME_DATE + 2),
                     (uint8_t)ability, (uint8_t)potential};
    if (!ability && !potential && asked != 1 && !scout_rating_get(r.manager, r.staff)) return;
    scout_rating_set(&r);
}

/* " Replaces <name>." for a real new player (issue 261). */
static void profile_replaced(uint32_t staff)
{
    const char *name = real_players_replaced(rd32(g_mem, staff));
    char *t = (char *)g_mem + TEXT;
    size_t n = strnlen(t, TEXT_ROOM);
    if (name && n < TEXT_ROOM - 80) snprintf(t + n, 80, " Replaces %s.", name);
}

void rt_profile_born(uint32_t staff)
{
    if (!staff) return;
    profile_replaced(staff);
    if (!options_bool(OPT_SCOUT_RATING)) return;
    uint32_t manager = rd32(g_mem, PLAYER_MANAGER + (uint32_t)(int32_t)(int16_t)rd16(g_mem, PLAYER_SLOT) * 0x300u);
    const ScoutRating *r = manager ? scout_rating_get(rd32(g_mem, manager), rd32(g_mem, staff)) : NULL;
    if (!r) return;
    char *t = (char *)g_mem + TEXT;
    size_t n = strnlen(t, TEXT_ROOM);
    if (n >= TEXT_ROOM - 64) return;
    if (r->potential) snprintf(t + n, 64, " Scouted: %u/5 (potential %u/5).", r->ability, r->potential);
    else snprintf(t + n, 64, " Scouted: %u/5.", r->ability);
}

void o_005fb810(void);

/* HUMAN_MANAGER::reset_human_record, thiscall (staff, 0 the one that has the turn), ret 4: a new human manager (Add
 * Manager 0x820d40, the setup file 0x827110) takes the slot, and the old one's ratings go. The constructor 0x5fb430
 * resets all the slots when a game is made or loaded: there the ratings of the save stay. */
RT_WRAP(005fb810, reset_human_record)
{
    uint32_t ret = rd32(g_mem, cpu.esp), staff = rt_arg(0);
    turkish_new_manager(ret, cpu.esi);
    if (!staff) staff = rd32(g_mem, PLAYER_MANAGER + (uint32_t)(int32_t)(int16_t)rd16(g_mem, PLAYER_SLOT) * 0x300u);
    if (staff && (ret < 0x5fb430u || ret >= 0x5fb690u)) player_log_forget_manager(rd32(g_mem, staff));
    o_005fb810();
}

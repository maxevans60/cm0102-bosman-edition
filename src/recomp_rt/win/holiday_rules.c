/* The holiday rule options of 0.8.7 (issues 211 and 258), all off by default. Research:
 * docs/research/2026-12-15-holiday.md. The return on a set date is in holiday_next.c.
 *
 * Holiday: sell only listed players (RULE_HOLIDAY_SELL_LISTED). Only with the holiday setting "Reject all offers below
 * asking price". A bid for a player of the club on holiday who is not on the transfer list takes the reject at 0x8c8266
 * (original_faults.c, rt_holiday_below_asking). A listed player keeps the rule of the setting: a bid below his asking
 * price is rejected. Listed is the contract bit of staff_is_transfer_listed 0x5444a0 (contract +0x4e bit 0). A player
 * who asked to leave is not listed in this sense.
 *
 * Holiday: assistant keeps squad places (RULE_HOLIDAY_KEEP_SQUAD). On holiday the computer code runs for the club
 * (0x600a50 with ignore_holiday 0). Two routines then move first-team players to the reserves, and the first also
 * moves reserve players up (move_to_first_team 0x4cc0b0 at 0x83e770 and 0x83e80f), which is held back too: the squad assessment
 * 0x83cb40 (CONTRACT_MANAGER::move_to_reserves 0x4cc0f0 at 0x83d3f4, 0x83dc66, 0x83dcbc, 0x83e456, 0x83e60e, 0x83e84a)
 * and the update after a match 0x4ca6d0 (toggle_squad_placement 0x4cbd20 at 0x4cb02b). With the option on, a move
 * to the reserves of a club whose human manager is on holiday does not happen. The assessment goes on, so the buying
 * is as before.
 *
 * Holiday: stop for a national squad (RULE_HOLIDAY_NATIONAL). NationalTeams::select_squad 0x76c120 asks a human to
 * pick (news 0x1e) only when the manager is not on holiday (0x76c58b); on holiday the computer picks. With the option
 * on, a senior pick (slot 0) for a side with a human manager on holiday ends his holiday first (holiday_end,
 * holiday_next.c), so the original asks him. The request comes 14 days before the fixture (0x76b12b). */
#include "win.h"
#include "rules.h"
#include "holiday_rules.h"

#include <stdlib.h>
#include <string.h>

#define HUMANS 0xb63c98u
#define STAFF_RECORDS 0xae23bcu
#define IS_HUMAN_CLUB 0x600a50u    /* cdecl (club, ignore_holiday, quick, manager, any) */
#define CLUB_MANAGER 0x53ca90u     /* cdecl (club) */
#define NATIONAL_TEAM 0x53b3d0u    /* cdecl (nation): the national side */
#define ON_HOLIDAY 0x5fd210u       /* thiscall HUMANS (manager) */
#define IS_LISTED 0x5444a0u        /* cdecl (staff, club) */
#define TOGGLE_RET 0x4cb030u       /* the return of the call at 0x4cb02b in update_after_match */

/* RECOMP_HOLIDAY_LOG=1 (a test aid): one line for each squad move to the reserves of a club on holiday, held back or
 * allowed. With the option off the line needs the club test as well, which changes nothing in the game. */
static int log_on(void)
{
    static int on = -1;
    if (on < 0) {
        const char *v = getenv("RECOMP_HOLIDAY_LOG");
        on = v && !strcmp(v, "1");
    }
    return on;
}

/* 1 when a human manager on holiday runs the club. */
static int club_on_holiday(uint32_t club)
{
    if (!club || !rd32(g_mem, rd32(g_mem, HUMANS) + 0xcu)) return 0;
    Cpu saved = cpu;
    int r = 0;
    uint32_t a[5] = {club, 1u, 1u, 0u, 0u};
    if (!rt_callback(IS_HUMAN_CLUB, 5, a) || rt_unwinding) goto done;
    uint32_t m[1] = {club};
    uint32_t manager = rt_callback(CLUB_MANAGER, 1, m);
    if (rt_unwinding || !manager) goto done;
    uint32_t h[1] = {manager};
    cpu.ecx = rd32(g_mem, HUMANS);
    r = (int)(rt_callback(ON_HOLIDAY, 1, h) & 0xffu) != 0;
done:
    if (rt_unwinding) return 0;
    cpu = saved;
    return r;
}

int holiday_keep_squad(uint32_t club)
{
    int keep = rule_on(RULE_HOLIDAY_KEEP_SQUAD);
    if (!keep && !log_on()) return 0;
    int holiday = club_on_holiday(club);
    if (holiday && log_on())
        fprintf(stderr, "recomp: holiday squad: move to the reserves %s\n", keep ? "held back" : "allowed");
    return keep && holiday;
}

/* 1 when the player (a staff record) is on the transfer list of his club. */
int holiday_player_listed(uint32_t player)
{
    Cpu saved = cpu;
    uint32_t a[2] = {player, rd32(g_mem, player + 0x39u)};
    int r = (int)(rt_callback(IS_LISTED, 2, a) & 0xffu) != 0;
    if (rt_unwinding) return 1;
    cpu = saved;
    return r;
}

int holiday_sell_listed_only(void) { return rule_on(RULE_HOLIDAY_SELL_LISTED); }

int holiday_loan_listed(uint32_t club) { return rule_on(RULE_HOLIDAY_LOAN_LISTED) && club_on_holiday(club); }

void o_004cc0f0(void);

/* CONTRACT_MANAGER::move_to_first_team 0x4cc0b0, thiscall (staff, club), ret 8. The calls of the squad assessment on
 * holiday (0x83e770, 0x83e80f) pair with the moves to the reserves, so they are held back too. The two calls that run
 * only off holiday (0x83d2a5, 0x83d2d7) are not touched. */
void o_004cc0b0(void);
RT_WRAP(004cc0b0, holiday_move_to_first_team)
{
    uint32_t ret = rd32(g_mem, cpu.esp);
    if ((ret == 0x83e775u || ret == 0x83e814u) && holiday_keep_squad(rt_arg(1))) {
        cpu.eax = 0;
        cpu.esp += 4 + 8;
        return;
    }
    if (!rt_unwinding) o_004cc0b0();
}

/* CONTRACT_MANAGER::move_to_reserves 0x4cc0f0, thiscall (staff, club), ret 8. Only the calls of the squad assessment
 * are held back: the new regens (0x7a7098) and the config loans (0x8bf61b) of a club on holiday keep the original. */
RT_WRAP(004cc0f0, holiday_move_to_reserves)
{
    uint32_t ret = rd32(g_mem, cpu.esp);
    int assessment = ret == 0x83d3f9u || ret == 0x83dc6bu || ret == 0x83dcc1u || ret == 0x83e45bu ||
                     ret == 0x83e613u || ret == 0x83e84fu;
    if (assessment && holiday_keep_squad(rt_arg(1))) {
        cpu.eax = 0;
        cpu.esp += 4 + 8;
        return;
    }
    if (!rt_unwinding) o_004cc0f0();
}

/* The call of toggle_squad_placement 0x4cbd20 in update_after_match (return 0x4cb030): 1 when it is held back. */
int holiday_keep_after_match(uint32_t ret, uint32_t club)
{
    return ret == TOGGLE_RET && holiday_keep_squad(club);
}

/* select_squad 0x76c120 (nation, slot): end the holiday of a human national manager before the pick. */
void holiday_national_pick(uint32_t nation, int slot)
{
    if (slot != 0 || !nation) return;
    if (!rule_on(RULE_HOLIDAY_NATIONAL) && !log_on()) return;
    if (!rd32(g_mem, rd32(g_mem, HUMANS) + 0xcu)) return;
    Cpu saved = cpu;
    uint32_t n[1] = {nation};
    uint32_t side = rt_callback(NATIONAL_TEAM, 1, n);
    cpu = saved;
    if (rt_unwinding || !side) return;
    uint32_t manager = rd32(g_mem, side + 0xcfu);
    if (!manager || !club_on_holiday(side)) return;
    if (!rule_on(RULE_HOLIDAY_NATIONAL) || net_session_hosting() || net_session_joined()) {   /* an Away manager stays */
        if (log_on()) fprintf(stderr, "recomp: holiday squad: national pick during a holiday, the assistant picks\n");
        return;
    }
    fprintf(stderr, "recomp: holiday ends: a national squad is due\n");
    holiday_end(manager);
}

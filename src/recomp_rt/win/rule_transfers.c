/* The transfer and contract rule options (0.8.0 slice 26, GitHub issue 213). The sites and what the original does at
 * each are in tools/recomp/rule_transfers.py. With the rule option off every function gives its input or 0. */
#include "win.h"
#include "rules.h"
#include "rule_transfers.h"

#define TODAY 0xae2c90u           /* Date: day of the year (s16, from 0) +0, year (s16) +2 */
#define COMP_CL 0x9cf6e8u         /* g_key_club_comp_uefa_european_champions_league */
#define STAFF_JOINED 0x3eu        /* Date: a transfer sets it, a loan keeps it (0x4d029e, 0x4d0431) */

uint32_t rt_transfer_rule(uint32_t id) { return (uint32_t)rule_on((int)id); }

uint32_t rt_wage_asked(uint32_t type)
{
    return rule_on(RULE_WAGE_ASKED) && (type & 0x3fu) != 1u;
}

uint32_t rt_signing_fee(uint32_t fee)
{
    return rule_on(RULE_HALF_SIGNING_FEES) ? rule_half_fee(fee) : fee;
}

uint32_t rt_hearing_days(uint32_t days) { return rule_on(RULE_SHORT_FA_APPEAL) ? 2u : days; }

/* 0x5833e1: the registration mark of the player for the fixture, 2 when he is registered. */
uint32_t rt_euro_mark(uint32_t staff, uint32_t fixture, uint32_t mark)
{
    if (mark == 2u || !rule_on(RULE_JANUARY_CL)) return mark;
    if (rd32(g_mem, rd32(g_mem, fixture + 0x14u)) != rd32(g_mem, COMP_CL)) return mark;
    return rule_january_signing((int16_t)rd16(g_mem, staff + STAFF_JOINED),
                                (int16_t)rd16(g_mem, staff + STAFF_JOINED + 2u), (int16_t)rd16(g_mem, TODAY + 2u))
               ? 2u
               : mark;
}

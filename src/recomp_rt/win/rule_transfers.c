/* The transfer and contract rule options (0.8.0 slice 26, GitHub issue 213). The sites and what the original does at
 * each are in tools/recomp/rule_transfers.py. With the rule option off every function gives its input or 0. */
#include "win.h"
#include "rules.h"
#include "rule_transfers.h"

#define STAFF_RECORDS 0xae23bcu
#define MUST_ACCEPT 0x8cd240u     /* thiscall transfer manager (offer, 0, 0): a release clause is met */
#define REJECT_BID 0x8bf680u      /* thiscall transfer manager (slot, 0, 0), as at 0x8c826d */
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

/* process_due_offer 0x8c63a0 at 0x8c646e, a new bid for a club whose human manager decides it: 1 when
 * reject_low_bids rejected it. Only a transfer bid (offer +0x1f not 1, the test of 0x8c653b) with money alone (no
 * players in part exchange, offer +4) and a fee (+0x1b) below the asking price (staff +0x52). A bid that meets a
 * release clause is left to the manager. */
uint32_t rt_reject_low_bid(uint32_t manager, uint32_t slot)
{
    if (!rule_on(RULE_REJECT_LOW_BIDS)) return 0;
    uint32_t offer = rd32(g_mem, slot);
    if (!offer || rd8(g_mem, offer + 0x1fu) == 1u || rd32(g_mem, offer + 4u)) return 0;
    uint32_t player = rd32(g_mem, STAFF_RECORDS) + rd32(g_mem, offer + 0xcu) * 0x6eu;
    int32_t ask = (int32_t)rd32(g_mem, player + 0x52u), fee = (int32_t)rd32(g_mem, offer + 0x1bu);
    if (ask <= 0 || fee >= ask) return 0;
    Cpu saved = cpu;
    uint32_t a[3] = {offer, 0u, 0u};
    cpu.ecx = manager;
    uint32_t clause = rt_callback(MUST_ACCEPT, 3, a);
    if (rt_unwinding) return 1;
    if (!clause) {
        uint32_t r[3] = {slot, 0u, 0u};
        cpu.ecx = manager;
        rt_callback(REJECT_BID, 3, r);
        if (rt_unwinding) return 1;
    }
    cpu = saved;
    return !clause;
}

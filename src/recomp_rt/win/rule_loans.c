/* The loan rule options (0.8.0 slice 27, GitHub issue 214). The sites and what the original does at each are in
 * tools/recomp/rule_loans.py. With the rule option off every function gives its input, 0, or does nothing. */
#include "win.h"
#include "rules.h"
#include "rule_transfers.h"

#define STAFF_COUNT 0xae2364u
#define STAFF_ROWS 0xae2d0cu            /* 79-byte rows: +0 main contract, +4 loan contract, -1 for none */
#define CONTRACTS 0xae1050u             /* CONTRACT_MANAGER: [this] is the contract table, 80 bytes each, +4 the club id */
#define TRANSFER_MANAGER 0xde1f54u
#define UPDATE_PERMIT 0x008c7e20u       /* update_work_permit_on_move, thiscall (staff, club), ret 8 */
#define NEEDS_PERMIT 0x008c7560u        /* player_needs_work_permit, thiscall (staff, club, flag), ret 0xc */
#define CUP_CLAUSE 0x1cu                /* of a loan contract */
#define CLUB_OF 0x39u
#define EURO_MARK 0x6du                 /* 1 and 2 registered, 4 to be taken off, 8 and 16 not for this club */

uint32_t rt_loan_rule(uint32_t id) { return (uint32_t)rule_on((int)id); }

uint32_t rt_loan_limit(uint32_t original)
{
    return (uint32_t)rule_loan_limit((int)original, rule_value(RULE_MORE_LOANS));
}

void rt_loan_message(uint32_t text, uint32_t original)
{
    if (rule_on(RULE_MORE_LOANS)) rule_loan_message(win_str(text), (int)original, (int)rt_loan_limit(original));
}

/* 0x88939f: the human's loan offer. */
uint32_t rt_loan_offer_permit(uint32_t needs)
{
    return rule_on(RULE_NON_EU_LOANS) || rule_on(RULE_NO_EU_LOAN_RULE) ? 0 : needs;
}

/* 1 when the staff member is on loan at the club. */
static int on_loan_at(uint32_t staff, uint32_t club)
{
    uint32_t id = rd32(g_mem, staff);
    if (!club || id >= rd32(g_mem, STAFF_COUNT)) return 0;
    int32_t c = (int32_t)rd32(g_mem, rd32(g_mem, STAFF_ROWS) + id * 79u + 4u);
    return c >= 0 && rd32(g_mem, rd32(g_mem, rd32(g_mem, CONTRACTS)) + (uint32_t)c * 80u + 4u) == rd32(g_mem, club);
}

/* The answer of player_needs_work_permit 0x8c7560 for a player of a club, at the match and squad sites. */
uint32_t rt_loan_permit(uint32_t staff, uint32_t club, uint32_t needs)
{
    if (!needs || !rule_on(RULE_NO_EU_LOAN_RULE)) return needs;
    return on_loan_at(staff, club) ? 0 : needs;
}

/* The AI's shortlist entry: bit 0 of +0x24 is a loan. */
uint32_t rt_ai_loan_permit(uint32_t entry_flags) { return (entry_flags & 1u) && rule_on(RULE_NO_EU_LOAN_RULE); }

/* The same at the tests of the entry's type, where the AI also takes a loan that gets its permit at the signing. */
uint32_t rt_ai_loan_type(uint32_t entry_flags)
{
    return (entry_flags & 1u) && (rule_on(RULE_NON_EU_LOANS) || rule_on(RULE_NO_EU_LOAN_RULE));
}

/* 0x85ab9f: the AI registers a player on loan whose loan contract lets him play in the cups. */
uint32_t rt_ai_loan_euro(uint32_t contract)
{
    return rule_on(RULE_LOANS_IN_EUROPE) && g_mem[contract + CUP_CLAUSE] != 0;
}

static uint32_t call_manager(uint32_t fn, int nargs, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = rd32(g_mem, TRANSFER_MANAGER);
    uint32_t r = rt_callback(fn, nargs, args);
    if (!rt_unwinding) cpu = saved;
    return r;
}

/* 0x8c2689: a loan is signed, +0x39 is the loan club. UPDATE_PERMIT deletes the permit of a player who needs none. */
void rt_loan_signed(uint32_t staff)
{
    uint32_t mark = g_mem[staff + EURO_MARK];
    if (rule_on(RULE_LOANS_IN_EUROPE) && (mark == 1u || mark == 4u)) g_mem[staff + EURO_MARK] = mark == 4u ? 0x10u : 0u;
    if (!rule_on(RULE_NON_EU_LOANS) || rule_on(RULE_NO_EU_LOAN_RULE)) return;
    uint32_t args[3] = {staff, rd32(g_mem, staff + CLUB_OF), 0};
    if (!args[1] || !call_manager(NEEDS_PERMIT, 3, args) || rt_unwinding) return;
    call_manager(UPDATE_PERMIT, 2, args);
}

/* 0x4d0b33: a loan ends. The mark that the loan club gave does not count for the player's own club. */
void rt_loan_end_mark(uint32_t staff)
{
    uint32_t mark = g_mem[staff + EURO_MARK];
    if (!rule_on(RULE_LOANS_IN_EUROPE) || !(mark == 1u || mark == 2u || mark == 4u)) return;
    g_mem[staff + EURO_MARK] = mark == 2u ? 8u : 0u;
}

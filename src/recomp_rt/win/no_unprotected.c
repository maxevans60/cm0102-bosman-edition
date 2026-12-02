/* Rule option "No unprotected contracts" (0.8.0 slice 6, GitHub issue 107).
 *
 * STAFF_CONTRACT::check_fifa_protected_period 0x868210 (contract in ecx; club, int *at_boundary, char *years; ret 0xc)
 * is the one test of contract protection. It gives 1 for a protected contract: before the new transfer regulations
 * (0xae233c is not 1, 0x86824d), for a contract signed before their date 0xae2330 (0x86828e..0x8682a1), and for the
 * first 3 years of a contract signed under the age of 28, or the first 2 years (0x8682fe, 0x868342). *at_boundary
 * starts as 0 (0x868246) and is 1 on the day the protection ends. *years is written only when the age is tested.
 *
 * With the option on, every contract of every club is protected: the function gives 1 and *at_boundary 0, as the
 * original does at 0x8682a1. Its callers are the transfer bid (0x8e5d60), the AI's shortlists (0x84b6f0), the new
 * deals of the AI clubs and the news on the day the protection ends (0x4c7ac0), the contract offer (0x4de5d0), the
 * search filter (0x807450) and the screens. The transfer windows, the compensation for young players and the wages
 * of the regulations stay. */
#include "win.h"
#include "rules.h"

void o_00868210(void);

RT_WRAP(00868210, check_fifa_protected_period)
{
    if (!rule_on(RULE_NO_UNPROTECTED)) {
        o_00868210();
        return;
    }
    uint32_t at_boundary = rt_arg(1);
    if (at_boundary) wr32(g_mem, at_boundary, 0);
    rt_ret_stdcall(1, 3);
}

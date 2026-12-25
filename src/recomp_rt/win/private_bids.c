/* Rule option "Hide private bids" (0.8.0 slice 6, GitHub issue 124): the private bids of computer clubs. */
#include "win.h"
#include "rules.h"
#include "../rt.h"

#define FROM_OFFER_NEWS 0x8d147eu   /* the return address of the call in 0x8d1130 */
#define OFFER_SLOT 0x2fcu           /* esp here -> 0x8d1130's first argument: 4 + 5 arguments + 0x2e4 (0x8d114f) */
#define OFFER_BIDDER 8u
#define OFFER_PUBLIC 0x2du
#define HUMANS 3                    /* argument: 3 takes no human manager */

/* A human's club: its manager (+0xcf) is one of the last 16 staff records, as human_manager 0x600a50 tests it. */
static int human_club(uint32_t club)
{
    uint32_t manager = rd32(g_mem, club + 0xcfu);
    return manager && (int32_t)rd32(g_mem, manager) >= (int32_t)rd32(g_mem, 0xae2364u) - 16;
}

uint32_t rt_private_bid_hidden(uint32_t offer)
{
    return rule_on(RULE_HIDE_BIDS) && rd8(g_mem, offer + OFFER_PUBLIC) == 0 &&
           !human_club(rd32(g_mem, 0xae23b4u) + rd32(g_mem, offer + OFFER_BIDDER) * 0x245u);
}

void o_00842180(void);

RT_WRAP(00842180, collect_interested_clubs)
{
    if (rd32(g_mem, cpu.esp) == FROM_OFFER_NEWS && rt_private_bid_hidden(rd32(g_mem, cpu.esp + OFFER_SLOT)))
        wr32(g_mem, cpu.esp + 4 + 4 * HUMANS, 3);
    o_00842180();
}

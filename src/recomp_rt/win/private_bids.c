/* Rule option "Hide private bids" (0.8.0 slice 6, GitHub issue 124): the private bids of computer clubs.
 *
 * A bid is private while the offer's public mark (+0x2d) is 0 (1 public, 2 made public by a human bidder, 0x8ec420).
 * The option hides it when the bidder (+8) is a computer club. The bid of a human is as in the original.
 *
 * News. TRANSFER_MANAGER::collect_offer_news_recipients 0x8d1130 (offer, flags, ...) lists the clubs that get a news
 * item of a transfer or loan offer. With flag 8 it adds the human clubs whose manager has the player on the
 * shortlist: Shortlist_Manager::collect_interested_clubs 0x842180 (player, list, all, humans, no clubs; ret 0x14),
 * called at 0x8d1479, the list read from 0x8d148a. It does not look at the public mark. The news of the press (flags
 * 0x10 and 0x20) does. For a hidden bid that one call leaves the list empty: humans = 3 leaves the loop over the human
 * managers at once (0x8421a0), and the call has no clubs. The other recipients are the original's: the bidder
 * (flag 1), the selling club (2), the player's club, and the other bidders (4), without those whose own offer is over
 * (state +0x2c 2, 3, 4, 0x10 or 0x14, or 0xf with +0x2e from 3 up, 0x8d12f5..0x8d1319). So a human whose bid was
 * rejected, and who has the player on the shortlist, gets no news of a hidden bid. Computer clubs accept bids with
 * public = 0 (0x8c0080 from 0x8c8090 and 0x8c63a0), so a deal can stay private to its end. 0x8c1290 can make the bid
 * of a club of high reputation public: from then on it is news. No random number is drawn in the list code.
 *
 * The under-offer mark. The human's view of 0x8cde70 marks a player on the shortlist for a private bid too (0x8ce050).
 * rt_private_bid_hidden (tools/recomp/private_bids.py) takes a hidden bid out. The computer's view is unchanged. */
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

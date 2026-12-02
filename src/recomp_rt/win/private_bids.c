/* Rule option "Hide private bids" (0.8.0 slice 6, GitHub issue 124).
 *
 * TRANSFER_MANAGER::collect_offer_news_recipients 0x8d1130 (offer, flags, ...) lists the clubs that get a news item
 * of a transfer or loan offer. With flag 8 it adds the human clubs whose manager has the player on the shortlist:
 * Shortlist_Manager::collect_interested_clubs 0x842180 (player, list, all, humans, no clubs; ret 0x14), called
 * at 0x8d1479, the list read from 0x8d148a. It never looks at the offer's public mark (+0x2d: 0 private, 1 public,
 * 2 made public by a human bidder, 0x8ec420), which the news of the press (flags 0x10 and 0x20) does.
 *
 * With the option on and the offer private, that one call leaves the list empty: humans = 3 leaves the loop over the
 * human managers at once (0x8421a0), and the call has no clubs. The player's club, the bidder and
 * the other bidders (flags 1, 2, 4 and the first part of 8) get their news as before. The offers a computer club
 * accepts stay private (0x8c0080 with public = 0 from 0x8c8090 and 0x8c63a0), so a computer club can sign the player
 * without a news item to the human who has him on the shortlist. A bid that becomes public (0x8c1290 does it for a
 * club of high reputation) is news from then on. No random number is drawn in the list code. */
#include "win.h"
#include "rules.h"

#define FROM_OFFER_NEWS 0x8d147eu   /* the return address of the call in 0x8d1130 */
#define OFFER_SLOT 0x2fcu           /* esp here -> 0x8d1130's first argument: 4 + 5 arguments + 0x2e4 (0x8d114f) */
#define OFFER_PUBLIC 0x2du
#define HUMANS 3                    /* argument: 3 takes no human manager */

void o_00842180(void);

RT_WRAP(00842180, collect_interested_clubs)
{
    if (rd32(g_mem, cpu.esp) == FROM_OFFER_NEWS && rule_on(RULE_HIDE_BIDS) &&
        rd8(g_mem, rd32(g_mem, cpu.esp + OFFER_SLOT) + OFFER_PUBLIC) == 0)
        wr32(g_mem, cpu.esp + 4 + 4 * HUMANS, 3);
    o_00842180();
}

/* VIRTUAL_STAFF's viewed slot loses its club when another club signs a player (fault F325).
 * Research: docs/research/2026-12-05-daily-checks.md (squad_virtual).
 *
 * The squad list builder 0x4841d0 calls VIRTUAL_STAFF::fill_viewed_club_squad 0x90d4f0 (this [0xde2f70], call
 * at 0x484215) for each club a screen lists, an AI club too. 0x90d4f0 tops the club up with virtual players (staff
 * ids at or above the count [0xae2364], from count + (slot + 36) * 25, 0x90e760) and keeps it in the slot of the
 * turn's human (+0x18 + slot * 4). The next view frees the slot's previous club (0x90d860, or 0x90e9a0 when a
 * fixture or another slot holds it, 0x90d571..0x90d63d).
 *
 * The cause. 0x90d860 (club) frees the virtual players of the club it gets, and clears the slot of the turn's
 * human whatever club the slot holds (0x90d886). Its callers pass the club that signs a player: a contract
 * (0x4cf720), a loan (0x4d01e0, call at 0x4d03ea) and a transfer (0x8c9720, call at 0x8ca11c). Most signings in a
 * transfer window are between AI clubs. So after the first such signing of the day the slot is empty and the AI
 * club a person viewed keeps its virtual players with no slot. The next view finds the slot empty and does not
 * free it (0x90d571), and gives the next club the same ids. The daily check squad_virtual reported the club
 * every day of the monkey manager's runs (MKS Chojniczanka, 18 July 2016: viewed at 0x48421a, slot cleared by a
 * transfer of another club at 0x8ca11c, run-logs/coverage-monkey/virtual).
 *
 * The human's own club is no exception: the screens list it most, and when he loses or leaves the job its
 * virtual players stayed in what is then an AI club (Accrington Stanley, 20 June 2011, proof/db6390-bin7). A save
 * of a game with such a club showed "Database..cpp 6390" (0x5328aa, resolve_database_indexes 0x5315a0 after
 * save_database 0x52dad0, return 0x53152b; proof/db6390-bin6).
 *
 * The fix: after 0x90d860, the slot gets back the club it held when the freed club was another one. The slot
 * then holds the club whose virtual players it gave, and the next view frees them with the original's own code
 * (0x90d860, or 0x90e9a0 when a fixture holds the club). RECOMP_BOX_FIXES=off turns the fix off (a test switch). */
#include "win.h"
#include "virtual_slot.h"

#include <stdlib.h>
#include <string.h>

void o_0090d860(void);

/* VIRTUAL_STAFF::free_viewed_club, thiscall (Club *club, char), ret 8. */
RT_WRAP(0090d860, virtual_staff_free_viewed)
{
    static int off = -1;
    if (off < 0) {
        const char *e = getenv("RECOMP_BOX_FIXES");
        off = e && !strcmp(e, "off");
    }
    uint32_t at = off ? 0 : virtual_slot_at(g_mem, cpu.ecx);
    uint32_t viewed = at ? rd32(g_mem, at) : 0, freed = rt_arg(0);
    o_0090d860();
    if (!rt_unwinding && virtual_slot_keep(viewed, freed)) wr32(g_mem, at, viewed);
}

/* Rule option "No foreign player limits" (foreign_limits.c): the calls it acts on, without game memory. */
#ifndef RECOMP_FOREIGN_LIMITS_H
#define RECOMP_FOREIGN_LIMITS_H

#include <stdint.h>

/* 1 when the return address of a call of 0x53d980 is in a club limit check: a check whose only use of the answer
 * is to refuse a foreign or non-EU player, or to count those a club holds. The same functions hold no other call. */
static inline int foreign_limit_call(uint32_t ret)
{
    return (ret > 0x8e8560u && ret < 0x8e8a60u)      /* TRANSFER_RULES::can_sign_player, can_make_offer 0x8e8800 */
        || (ret > 0x666d40u && ret < 0x667090u)      /* Japan: can_sign_player, can_make_offer 0x666e20 */
        || (ret > 0x7d3ef0u && ret < 0x7d43c0u)      /* Portugal: can_sign_player, can_make_offer 0x7d4040 */
        || (ret > 0x859780u && ret < 0x859ab0u)      /* Spain: can_sign_player, can_make_offer 0x859850 */
        || ret == 0x8cec80u;                         /* can_club_bid_for_player 0x8ce990: Turkey's lower divisions */
}

/* Issue 239: 1 when the return address of a call of 0x53d980 is in a match squad count, where the person is in the
 * squad of the club whose nation is asked: the team sheet check 0x8cf880 (0x8cf937, 0x8cf955), the computer clubs'
 * squad restriction match_man_apply_squad_restriction 0x6e8910 (0x6e89c8 to 0x6e912b), the player status 0x4849f0
 * (0x484da1, 0x484e17, the "Fgn" status), the squad list 0x4841d0 (0x484272) and the squad figures 0x487840
 * (0x487b74, "Number Of Foreign Players"). */
static inline int foreign_squad_call(uint32_t ret)
{
    return ret == 0x8cf93cu || ret == 0x8cf95au || (ret > 0x6e8910u && ret < 0x6e9452u) || ret == 0x484da6u ||
           ret == 0x484e1cu || ret == 0x484277u || ret == 0x487b79u;
}

/* Issue 239: the MLS clubs of Canada (the databases hold them as clubs of the United States) by club name, with the
 * first MLS season of each (the long or the short name of a database, CF Montreal from 2021): Toronto FC 2007, Vancouver Whitecaps 2011, Montreal Impact (CF Montreal) 2012. Returns 1
 * when the club of this name plays as a Canadian MLS club in calendar year y. The MLS rules: a Canadian player is a
 * domestic player at a Canadian club from 2007 (Toronto FC: players with the right to work in Canada), and from 2011 a
 * US domestic player is one too (MLS, "US players deemed domestic for Canadian teams", 2011 season). A US player is
 * domestic in the game's foreign rule in every year (the club's nation is the United States), the mapping chosen for
 * 2007 to 2010, when Toronto FC had international places only for US players. A Canadian stays foreign at a US club. */
static inline int foreign_mls_canada(const char *name, int y)
{
    static const struct { const char *prefix; int from; } clubs[] = {
        {"Toronto FC", 2007}, {"Vancouver Whitecaps", 2011}, {"Montreal Impact", 2012}, {"Montr\xe9" "al Impact", 2012},
        {"CF Montr", 2012},
        {"Club de Foot Montr", 2012}};
    if (!name) return 0;
    for (unsigned i = 0; i < sizeof clubs / sizeof clubs[0]; i++) {
        const char *a = name, *b = clubs[i].prefix;
        while (*b && *a == *b) a++, b++;
        if (!*b) return y >= clubs[i].from;
    }
    return 0;
}

/* Issue 239 (foreign_limits.c): 1 when person is a Canadian of a Canadian MLS club and nation is that club's nation. */
int foreign_canada_domestic(uint32_t person, uint32_t nation);

#endif

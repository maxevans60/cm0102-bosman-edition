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

#endif

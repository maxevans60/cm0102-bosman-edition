/* Rule option "No work permits" (work_permits.c): the calls that keep the original's answer. */
#ifndef RECOMP_WORK_PERMITS_H
#define RECOMP_WORK_PERMITS_H

#include <stdint.h>

/* The calls of player_needs_work_permit 0x8c7560 that only keep the list of permits (return addresses). The list also
 * gives a player the nationality of the club's nation after five years (update_work_permits 0x8c7330), so it stays. */
static inline int work_permit_list_call(uint32_t ret)
{
    return ret == 0x8c6eefu                          /* init_work_permits 0x8c6e60: the new game */
        || ret == 0x8c7e62u || ret == 0x8c7fa8u      /* update_work_permit_on_move 0x8c7e20 */
        || ret == 0x8bf62fu;                         /* add_config_loan 0x8bf400 */
}

#endif

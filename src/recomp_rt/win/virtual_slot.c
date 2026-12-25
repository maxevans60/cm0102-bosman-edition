/* VIRTUAL_STAFF's viewed slot loses its club when another club signs a player (fault F325). */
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

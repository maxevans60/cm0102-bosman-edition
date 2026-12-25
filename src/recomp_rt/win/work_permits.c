/* Rule option "No work permits" (RULE_NO_WORK_PERMITS, 0.8.0 slice 25, issue 212). */
#include "win.h"
#include "native.h"
#include "rules.h"

/* shortlist_manager_passes_work_permit_check 0x84b180, thiscall (player, -, club), ret 0xc, answer in al. */
void o_0084b180(void);
RT_WRAP(0084b180, shortlist_permit_check)
{
    if (rule_on(RULE_NO_WORK_PERMITS) && rd32(g_mem, rt_arg(0) + 0x1au)) {
        rt_ret_stdcall(1, 3);
        return;
    }
    NATIVE_OR(0084b180);
}

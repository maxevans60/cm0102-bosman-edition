/* Rule option "No work permits" (RULE_NO_WORK_PERMITS, 0.8.0 slice 25, issue 212).
 * Research: docs/research/2026-12-02-work-permits-0.8.0.md.
 *
 * player_needs_work_permit 0x8c7560 answers 0 (the wrap in season_kind_nation.c), so offers, signings, team picks and
 * screens ask for no permit, after Brexit too. The computer clubs' shortlists ask 0x84b180 below. The calls that keep
 * the list of permits get the original's answer (work_permits.h). */
#include "win.h"
#include "native.h"
#include "rules.h"

/* shortlist_manager_passes_work_permit_check 0x84b180, thiscall (player, -, club), ret 0xc, answer in al. It answers 0
 * for a player with no nation (0x84b189) and 1 at 0x84b1e9 when no permit is needed. */
void o_0084b180(void);
RT_WRAP(0084b180, shortlist_permit_check)
{
    if (rule_on(RULE_NO_WORK_PERMITS) && rd32(g_mem, rt_arg(0) + 0x1au)) {
        rt_ret_stdcall(1, 3);
        return;
    }
    NATIVE_OR(0084b180);
}

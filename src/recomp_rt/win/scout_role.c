/* Scout role for every staff member but physios (issue 234; rule option scout_role_offers, off). staff_can_take_job
 * 0x4cb990, stdcall (job, staff), ret 8, says whether a person can hold a job. */
#include "win.h"
#include "rules.h"
#include "scout_role_rule.h"

#define STAFF_NATION_JOB 0x28u
#define STAFF_JOB 0x3du
#define STAFF_NON_PLAYER 0x69u

void o_004cb990(void);

RT_WRAP(004cb990, staff_can_take_job)
{
    uint32_t staff = rt_arg(1);
    if ((rt_arg(0) & 0xffu) == STAFF_JOB_SCOUT && staff && rule_on(RULE_SCOUT_ROLE) &&
        scout_role_allowed((int8_t)g_mem[staff + STAFF_JOB], (int8_t)g_mem[staff + STAFF_NATION_JOB],
                           rd32(g_mem, staff + STAFF_NON_PLAYER) != 0)) {
        rt_ret_stdcall(1, 2);
        return;
    }
    o_004cb990();
}

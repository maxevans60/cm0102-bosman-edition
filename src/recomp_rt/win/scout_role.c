/* Scout role for every staff member but physios (issue 234; rule option scout_role_offers, off).
 *
 * staff_can_take_job 0x4cb990, stdcall (job, staff), ret 8, says whether a person can hold a job. Its case for job 9,
 * scout (0x4cba47..0x4cba6e, through the table at 0x4cbaf4), says yes only to a person with a non-player record
 * (+0x69) who is a scout already (+0x3d of 9). It compares the age +0x18 with 28 at 0x4cba5e, but both branches end in
 * the same job test (0x4cba64 and 0x4cbae2..0x4cb9f3), so the original has no age limit for the role. So the Job
 * Description list of the Offer Contract screen (0x4dd6c0, 0x4dd0f0, 0x4e2280 ask it for each job from 0 to 15) never
 * offers the scout role to anyone who is not a scout. With the option on, every person with a non-player record passes
 * the scout test, except a physio: club job +0x3d or nation job +0x28 of 10 (the physio case 0x4cbabf reads both).
 * The other callers ask about a person's own jobs (contract_manager_get_offer_job 0x4d44e0) or pass no person
 * (0x7ab340 at 0x7ab9f2, the scout case then says no at 0x4cba4d), so they never ask about the scout role of a non-scout. */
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

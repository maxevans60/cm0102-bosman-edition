/* Scout role for assistants and coaches (issue 234; rule option scout_role_offers, off).
 *
 * staff_can_take_job 0x4cb990, stdcall (job, staff), ret 8, says whether a person can hold a job. Its case for job 9,
 * scout (0x4cba47..0x4cba6e, through the table at 0x4cbaf4), says yes only to a person with a non-player record
 * (+0x69) who is 28 or older (+0x18) and is a scout already (+0x3d, 0x4cba64). So the Job Description list of the Offer
 * Contract screen (0x4dd6c0, 0x4dd0f0, 0x4e2280 ask it for each job from 0 to 15) never offers the scout role to an
 * assistant manager (job 6) or a coach (job 8). With the option on, those two jobs pass the scout test as well, with
 * the same age and record tests.
 * The other callers ask about a person's own jobs (contract_manager_get_offer_job 0x4d44e0) or pass no person
 * (0x7ab340 at 0x7ab9f2, the scout case then says no at 0x4cba4d), so they never ask about the scout role of a non-scout. */
#include "win.h"
#include "rules.h"

#define STAFF_AGE 0x18u
#define STAFF_JOB 0x3du
#define STAFF_NON_PLAYER 0x69u
#define JOB_ASSISTANT 6u
#define JOB_COACH 8u
#define JOB_SCOUT 9u
#define SCOUT_AGE 28

void o_004cb990(void);

RT_WRAP(004cb990, staff_can_take_job)
{
    uint32_t staff = rt_arg(1);
    if ((rt_arg(0) & 0xffu) == JOB_SCOUT && staff && rule_on(RULE_SCOUT_ROLE) && rd32(g_mem, staff + STAFF_NON_PLAYER) &&
        (int8_t)g_mem[staff + STAFF_AGE] >= SCOUT_AGE &&
        (g_mem[staff + STAFF_JOB] == JOB_ASSISTANT || g_mem[staff + STAFF_JOB] == JOB_COACH)) {
        rt_ret_stdcall(1, 2);
        return;
    }
    o_004cb990();
}

/* The test of the rule option scout_role_offers (issue 234). See scout_role.c. */
#include "scout_role_rule.h"

int scout_role_allowed(int club_job, int nation_job, int staff_record)
{
    return staff_record && club_job != STAFF_JOB_PHYSIO && nation_job != STAFF_JOB_PHYSIO;
}

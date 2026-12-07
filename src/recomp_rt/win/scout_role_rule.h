/* The test of the rule option scout_role_offers (issue 234, scout_role_rule.c): may this person be offered the scout
 * role. No game memory, so ctest scout_role tests it alone. */
#pragma once

/* Club job +0x3d and nation job +0x28 of a staff row (staff_can_take_job 0x4cb990 reads both). */
enum { STAFF_JOB_SCOUT = 9, STAFF_JOB_PHYSIO = 10 };

/* 1 when the person can take the scout role with the option on: a person with a non-player record (a staff member)
 * who is no physio, at his club or for his nation. */
int scout_role_allowed(int club_job, int nation_job, int staff_record);

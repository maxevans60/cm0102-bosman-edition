/* Test of the rule option scout_role_offers (issue 234, src/recomp_rt/win/scout_role_rule.c): with it on, the Job
 * Description list of the Offer Contract screen has a Scout row for every staff member but a physio.
 * Usage: scout_role_test */
#include "scout_role_rule.h"

#include <stdio.h>

static int failures;
#define CHECK(cond) do { if (!(cond)) { printf("FAIL line %d: %s\n", __LINE__, #cond); failures++; } } while (0)

int main(void)
{
    CHECK(!scout_role_allowed(STAFF_JOB_PHYSIO, 0, 1));          /* a club physio: no Scout row */
    CHECK(!scout_role_allowed(8, STAFF_JOB_PHYSIO, 1));          /* a coach who is his nation's physio */
    CHECK(scout_role_allowed(8, 0, 1));                          /* a coach */
    CHECK(scout_role_allowed(6, 0, 1));                          /* an assistant manager */
    CHECK(scout_role_allowed(2, 0, 1));                          /* a managing director */
    CHECK(scout_role_allowed(13, 0, 1));                         /* a player and staff member */
    CHECK(scout_role_allowed(STAFF_JOB_SCOUT, 0, 1));            /* a scout keeps his row */
    CHECK(scout_role_allowed(0, 0, 1));                          /* a staff member out of work */
    CHECK(!scout_role_allowed(11, 0, 0));                        /* a player without a non-player record */
    printf("scout_role: %s\n", failures ? "FAIL" : "all checks passed");
    return failures ? 1 : 0;
}

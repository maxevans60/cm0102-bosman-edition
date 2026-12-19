/* The pure part of the best-of-three ties (season_best_of_three.h). */
#include <stdio.h>

#include "season_best_of_three.h"
#include "season_ned_playoff_plan.h"

static int failed;
#define CHECK(x) do { if (!(x)) { printf("FAIL line %d: %s\n", __LINE__, #x); failed = 1; } } while (0)

int main(void)
{
    int host = -1;
    /* h2:a2 the second leg, h1:a1 the first leg (its home side is the second leg's away side). */
    CHECK(!season_best_of_three_third(2, 0, 0, 1, &host));      /* two wins */
    CHECK(!season_best_of_three_third(1, 1, 2, 0, &host));      /* a draw and a win */
    CHECK(season_best_of_three_third(3, 0, 1, 0, &host) && host == 0);  /* one each, the better goal difference */
    CHECK(season_best_of_three_third(1, 0, 4, 0, &host) && host == 1);
    CHECK(season_best_of_three_third(2, 1, 1, 0, &host) && host == 1);  /* level, the first leg's home side by default */
    CHECK(season_best_of_three_third(3, 2, 1, 0, &host) && host == 1);  /* away goals: 0 against 2 */
    CHECK(season_best_of_three_third(1, 0, 3, 2, &host) && host == 0);  /* away goals: 2 against 0 */
    CHECK(season_best_of_three_third(1, 1, 0, 0, &host));       /* two draws: a third match */
    CHECK(season_best_of_three_third(0, 0, 2, 2, &host));
    CHECK(ned_po_best_of_three(2005, 0) && ned_po_best_of_three(2005, 2));
    CHECK(!ned_po_best_of_three(2006, 0) && ned_po_best_of_three(2006, 1) && ned_po_best_of_three(2008, 2));
    CHECK(!ned_po_best_of_three(2004, 1) && !ned_po_best_of_three(2009, 1) && !ned_po_best_of_three(2008, 3));
    printf(failed ? "FAIL\n" : "ok\n");
    return failed;
}

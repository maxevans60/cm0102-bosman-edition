/* Test of the pure decisions of the FA's verdict (issue 282, src/recomp_rt/win/fa_verdicts.h).
 *
 * Usage: fa_verdicts_test
 * The checks: an African favourite grades 0 only as a group winner (F513); an Asian team within the direct places of
 * its final group grades 0 as a favourite and 1 otherwise, for places 1 to 4 (F514); the South American bound is 8
 * in the 2026 gate and the original's elsewhere, and the places it counts are 5 (2006), 7 (2026) and 4 (2030 with
 * three hosts) (F511). */
#include "fa_verdicts.h"

#include <stdio.h>

static int failures;

#define CHECK(cond, ...) do { if (!(cond)) { failures++; fprintf(stderr, "FAIL %s:%d: ", __FILE__, __LINE__); \
    fprintf(stderr, __VA_ARGS__); fputc('\n', stderr); } } while (0)

int main(void)
{
    CHECK(fa_africa_favourite_grade(1) == 0, "a favourite that won its group");
    for (int place = 2; place <= 7; place++)
        CHECK(fa_africa_favourite_grade(place) == -1, "a favourite placed %d", place);
    CHECK(fa_africa_favourite_grade(0) == -1, "a favourite with no place");

    /* Asian final-group places 1 to 4 (codes 1, 4, 5, 7 in the game) that are direct count as qualified. */
    CHECK(fa_asia_qualified_grade(1) == 0, "an Asian favourite in the direct places");
    for (int predicted = 2; predicted <= 24; predicted++)
        CHECK(fa_asia_qualified_grade(predicted) == 1, "an Asian team predicted %d in the direct places", predicted);

    CHECK(fa_south_america_bound(0, 6u) == 6u, "outside the gate the original's bound stays");
    CHECK(fa_south_america_bound(1, 6u) == 8u, "the 2026 gate: 6 direct places plus 2");
    CHECK(fa_south_america_places(fa_south_america_bound(0, 6u), 0) == 5, "2006: 4 direct and the play-off place");
    CHECK(fa_south_america_places(fa_south_america_bound(1, 6u), 0) == 7, "2026: 6 direct and the tournament place");
    CHECK(fa_south_america_places(fa_south_america_bound(1, 6u), 3) == 4, "2030: 3 hosts, 3 direct and 1");
    CHECK(fa_south_america_places(6u, 9) == 0, "never below 0");

    if (failures) return 1;
    printf("fa_verdicts: ok\n");
    return 0;
}

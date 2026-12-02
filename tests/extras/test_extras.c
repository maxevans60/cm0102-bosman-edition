/* Test of the bid amounts (src/recomp_rt/win/bid_list.h) and of the marks of the player search (search_mark.h).
 * Usage: extras_test */
#include "bid_list.h"
#include "search_mark.h"

#include <stdio.h>

static int failures;
#define CHECK(cond) do { if (!(cond)) { printf("FAIL line %d: %s\n", __LINE__, #cond); failures++; } } while (0)

int main(void)
{
    /* The whole list rises, has at most 30 items (a popup holds no more) and ends at 100 million. */
    int32_t last = -1;
    int n = 0, used = 0;
    for (int i = 0; i < BID_ORIGINAL; i++) {
        CHECK(bid_original[i] > last);
        last = bid_original[i], n++;
        for (int k = 0; k < BID_EXTRA; k++) {
            if (bid_extra[k].after != i) continue;
            CHECK(bid_extra[k].pounds > last);
            last = bid_extra[k].pounds, n++, used++;
        }
    }
    CHECK(used == BID_EXTRA && n <= 30 && n * 21 < 600 && last == 100000000);
    /* Right of the button, else left, else nowhere. */
    CHECK(popup_beside(300, 400, 120, 800) == 403);
    CHECK(popup_beside(600, 700, 120, 800) == 477);
    CHECK(popup_beside(50, 750, 120, 800) == -1);

    CHECK(search_mark_colour(0xe71c, 0) == 0xe71c);       /* no visible attribute: no mark */
    CHECK(search_mark_colour(0xe71c, 1) == SEARCH_GREY);
    CHECK(search_mark_colour(0xe71c, SEARCH_WEAK) == SEARCH_GREY);
    CHECK(search_mark_colour(0xe71c, SEARCH_WEAK + 1) == 0xe71c);
    CHECK(search_mark_colour(0xe71c, SEARCH_GOOD - 1) == 0xe71c);
    CHECK(search_mark_colour(0xe71c, SEARCH_GOOD) == SEARCH_BRIGHT);
    CHECK(search_mark_colour(0xe71c, 20) == SEARCH_BRIGHT);
    printf(failures ? "%d failures\n" : "ok\n", failures);
    return failures != 0;
}

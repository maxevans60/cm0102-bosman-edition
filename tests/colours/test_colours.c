/* Test of the attribute colour schemes (src/recomp_rt/win/attr_scheme.h) and of the star ranking
 * (star_rank.h). Usage: colours_test */
#include "attr_scheme.h"
#include "star_rank.h"
#include "pick_score.h"

#include <stdio.h>

static int failures;
#define CHECK(cond) do { if (!(cond)) { printf("FAIL line %d: %s\n", __LINE__, #cond); failures++; } } while (0)

int main(void)
{
    /* Off and values outside 1 to 20 have no colour. */
    CHECK(attr_scheme_colour(ATTR_SCHEME_OFF, 10) == 0);
    CHECK(attr_scheme_colour(ATTR_SCHEME_BOSMAN, 0) == 0);
    CHECK(attr_scheme_colour(ATTR_SCHEME_CLASSIC, 21) == 0);
    CHECK(attr_scheme_colour(7, 10) == 0);

    /* Bosman keeps the four bands of 0.2.0 to 0.7.x. */
    CHECK(attr_scheme_colour(ATTR_SCHEME_BOSMAN, 1) == 0xFA8A && attr_scheme_colour(ATTR_SCHEME_BOSMAN, 5) == 0xFA8A);
    CHECK(attr_scheme_colour(ATTR_SCHEME_BOSMAN, 6) == 0xFD84 && attr_scheme_colour(ATTR_SCHEME_BOSMAN, 10) == 0xFD84);
    CHECK(attr_scheme_colour(ATTR_SCHEME_BOSMAN, 11) == 0xA70C && attr_scheme_colour(ATTR_SCHEME_BOSMAN, 15) == 0xA70C);
    CHECK(attr_scheme_colour(ATTR_SCHEME_BOSMAN, 16) == 0x37E6 && attr_scheme_colour(ATTR_SCHEME_BOSMAN, 20) == 0x37E6);
    CHECK(ATTR_RGB565(255, 80, 80) == 0xFA8A);

    /* Classic: 20 is dark red, 1 is grey, every value has a colour, and no two neighbours match. */
    uint32_t top = attr_scheme_colour(ATTR_SCHEME_CLASSIC, 20), bottom = attr_scheme_colour(ATTR_SCHEME_CLASSIC, 1);
    CHECK(((top >> 11) & 31) > 16 && ((top >> 5) & 63) < 4 && (top & 31) < 4);          /* red only */
    CHECK(((bottom >> 11) & 31) == (bottom & 31) && ((bottom >> 5) & 63) / 2 == (int)((bottom >> 11) & 31));   /* grey */
    for (int v = 1; v <= 20; v++) {
        CHECK(attr_scheme_colour(ATTR_SCHEME_CLASSIC, v) != 0);
        if (v > 1) CHECK(attr_scheme_colour(ATTR_SCHEME_CLASSIC, v) != attr_scheme_colour(ATTR_SCHEME_CLASSIC, v - 1));
    }

    /* Star ranking: the three highest ratings, a tie to the lower id, a repeat once, no score never. */
    uint32_t ids[] = {50, 40, 30, 20, 10, 40, 60};
    int rating[] = {14, 17, 17, 12, PICK_UNSCORED, 18, PICK_UNSCORED};
    uint32_t out[STAR_COUNT];
    CHECK(star_rank(ids, rating, 7, out) == 3);
    CHECK(out[0] == 40 && out[1] == 30 && out[2] == 50);         /* 40 counts with his 18 */
    int rating2[] = {17, 17, 17, 17, 17, 17, 17};
    star_rank(ids, rating2, 7, out);
    CHECK(out[0] == 10 && out[1] == 20 && out[2] == 30);
    uint32_t two[] = {5, 6};
    int two_r[] = {PICK_UNSCORED, 9};
    CHECK(star_rank(two, two_r, 2, out) == 1 && out[0] == 6 && out[1] == 0 && out[2] == 0);
    CHECK(star_rank(two, two_r, 0, out) == 0);

    /* A mark keeps how its name is marked (0.8.5, issue 249): the yellow star or the colour of its "*". The key is
     * the display and the widget, so the same widget number of two managers' displays does not mix. */
    StarMarks marks = {.n = 0};
    CHECK(star_marks_add(&marks, 100, 7, 1, STAR_MARK_YELLOW) == 1);
    CHECK(star_marks_add(&marks, 200, 7, 1, 0xffff) == 1);
    CHECK(star_marks_add(&marks, 200, 8, 2, 0) == 1);            /* 0 is a colour, not the yellow star */
    const StarMark *m = star_marks_find(&marks, 100, 7, 1);
    CHECK(m && m->ink == STAR_MARK_YELLOW);
    m = star_marks_find(&marks, 200, 7, 1);
    CHECK(m && m->ink == 0xffff);
    m = star_marks_find(&marks, 200, 8, 2);
    CHECK(m && m->ink == 0);
    CHECK(!star_marks_find(&marks, 200, 8, 1) && !star_marks_find(&marks, 100, 8, 2));
    star_marks_forget(&marks, 200);
    CHECK(!star_marks_find(&marks, 200, 7, 1) && star_marks_find(&marks, 100, 7, 1));

    printf(failures ? "colours: %d failures\n" : "colours: ok\n", failures);
    return failures != 0;
}

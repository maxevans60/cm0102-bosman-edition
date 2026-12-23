/* Test of the key attributes, the fit and the fit colours (src/recomp_rt/win/position_keys.h). Usage: positions_test */
#include "position_keys.h"
#include "pitch_layout.h"

#include <stdio.h>
#include <stdio.h>
#include <string.h>

static int failures;
#define CHECK(cond) do { if (!(cond)) { printf("FAIL line %d: %s\n", __LINE__, #cond); failures++; } } while (0)

/* Ratings in the order of position_keys.h: GK, SW, D, DM, M, AM, F, wing-back, right, left, centre. */
static void ratings(uint8_t r[PK_RATINGS], int gk, int sw, int d, int dm, int m, int am, int f, int wb, int right, int left, int centre)
{
    const int v[PK_RATINGS] = {gk, sw, d, dm, m, am, f, wb, right, left, centre};
    for (int i = 0; i < PK_RATINGS; i++) r[i] = (uint8_t)v[i];
}

int main(void)
{
    uint8_t r[PK_RATINGS];

    /* The colour bands: 15 and more green, 10 to 14 amber, below 10 red. */
    CHECK(pk_fit_colour(20) == 0x37E6 && pk_fit_colour(15) == 0x37E6);
    CHECK(pk_fit_colour(14) == 0xFD84 && pk_fit_colour(10) == 0xFD84);
    CHECK(pk_fit_colour(9) == 0xFA8A && pk_fit_colour(1) == 0xFA8A);

    /* A natural left winger: M and AM on the left. His fit for ML is the lower of M and the left side. */
    ratings(r, 1, 1, 3, 5, 18, 12, 6, 4, 6, 19, 8);
    CHECK(pk_fit(r, 0x10 | 0x80, NULL) == 18);
    CHECK(pk_fit(r, 0x10 | 0x800, NULL) == 6);            /* the right side is 6 */
    CHECK(pk_fit(r, 0x10 | 0x100, NULL) == 8);            /* the centre is 8 */
    uint16_t bit;
    CHECK(pk_fit(r, 0x10 | 0x20 | 0x80, &bit) == 18 && bit == 0x10);   /* M or AM on the left: M gives the fit */
    CHECK(pk_main_role(r) == ROLE_MLR);                    /* M is the highest rating, left above centre */

    /* The first position wins a tie; a side must beat the centre to count as wide. */
    ratings(r, 1, 1, 14, 14, 3, 3, 3, 2, 10, 10, 10);
    CHECK(pk_main_role(r) == ROLE_DC);                     /* D first, no side above the centre */
    ratings(r, 1, 1, 12, 1, 3, 3, 3, 2, 15, 3, 9);
    CHECK(pk_main_role(r) == ROLE_DLR);                    /* a right back */

    /* Wing-back rating counts as a position rating for D or DM with a side (0x6e2f20), not for a centre slot. */
    ratings(r, 1, 1, 5, 1, 1, 1, 1, 17, 18, 2, 5);
    CHECK(pk_fit(r, 0x4 | 0x800, &bit) == 17 && bit == 0x4);
    CHECK(pk_fit(r, 0x4 | 0x200, NULL) == 5);
    CHECK(pk_fit(r, 0x1, NULL) == 1);                      /* a goalkeeper slot: the goalkeeper rating, no side */

    /* A striker whose AM rating ties his F rating gets the forward keys; a wing-back is a wide defender. */
    ratings(r, 1, 1, 2, 2, 8, 15, 15, 2, 9, 9, 9);
    CHECK(pk_main_role(r) == ROLE_FC);
    ratings(r, 1, 1, 15, 2, 8, 3, 15, 2, 9, 9, 9);
    CHECK(pk_main_role(r) == ROLE_DC);                     /* a D and F tie: the first, D */
    ratings(r, 1, 1, 5, 2, 9, 3, 3, 17, 18, 4, 6);
    CHECK(pk_main_role(r) == ROLE_DLR);                    /* wide, the wing-back rating 17 beats M 9 */
    ratings(r, 1, 1, 5, 2, 9, 3, 3, 17, 6, 6, 18);
    CHECK(pk_main_role(r) == ROLE_MC);                     /* not wide: the wing-back rating does not count */

    /* The attribute names of the profile: leading spaces dropped, whole name only. */
    static char names[ATTRIBUTES + 1][100];
    snprintf(names[TACKLING], 100, "Tackling");
    snprintf(names[PACE], 100, "Pace");
    CHECK(pk_attribute_of((const char (*)[100])names, "  Tackling") == TACKLING);
    CHECK(pk_attribute_of((const char (*)[100])names, "Pace") == PACE);
    CHECK(pk_attribute_of((const char (*)[100])names, "  Tack") == 0);
    CHECK(pk_attribute_of((const char (*)[100])names, "  Tackling x") == 0);
    CHECK(pk_attribute_of((const char (*)[100])names, "   ") == 0);

    /* Planning: hide_grey drops national duty and bans, loans and rules, never an injured or fit player. */
    CHECK(pk_plan_listed(0, 1) && pk_plan_listed(1, 1) && !pk_plan_listed(2, 1) && !pk_plan_listed(3, 1));
    CHECK(pk_plan_listed(2, 0) && pk_plan_listed(3, 0) && pk_plan_listed(1, 0));

    /* A goalkeeper, and a player with no rating. */
    ratings(r, 19, 3, 2, 2, 2, 2, 2, 1, 5, 5, 5);
    CHECK(pk_main_role(r) == ROLE_GK);
    ratings(r, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    CHECK(pk_main_role(r) == -1);

    /* The key attributes are the lists of the picker. */
    CHECK(pk_is_key(ROLE_GK, HANDLING) && pk_is_key(ROLE_GK, REFLEXES) && !pk_is_key(ROLE_GK, FINISHING));
    CHECK(pk_is_key(ROLE_FC, FINISHING) && pk_is_key(ROLE_FC, PACE) && !pk_is_key(ROLE_FC, TACKLING));
    CHECK(pk_is_key(ROLE_DC, HEADING) && pk_is_key(ROLE_DLR, CROSSING) && !pk_is_key(ROLE_DC, CROSSING));
    CHECK(!pk_is_key(-1, HANDLING) && !pk_is_key(99, HANDLING) && !pk_is_key(ROLE_MC, 0));
    for (int role = ROLE_GK; role <= ROLE_FC; role++) {
        int n = 0;
        for (int k = 1; k <= ATTRIBUTES; k++) n += pk_is_key(role, k);
        CHECK(n == 5 || n == 6);
    }
    for (int bit_i = 0; bit_i < 7; bit_i++) CHECK(pk_role_of_bit(pk_bits[bit_i], 0) >= ROLE_GK);

    /* The pitch of the profile (option position_fit): who can take a place, its colour and its dot. */
    ratings(r, 1, 1, 1, 1, 20, 1, 1, 1, 1, 1, 20);              /* MC */
    CHECK(pitch_able(r, 0x10 | 0x100) && !pitch_able(r, 0x10 | 0x80) && !pitch_able(r, 0x20 | 0x100));
    ratings(r, 1, 1, 1, 1, 1, 1, 1, 15, 1, 15, 1);              /* a left wing-back */
    CHECK(pitch_able(r, 0x4 | 0x80) && pitch_able(r, 0x8 | 0x80) && !pitch_able(r, 0x10 | 0x80));
    CHECK(!pitch_able(r, 0x4 | 0x800) && !pitch_able(r, 0x1) && !pitch_able(r, 0x2));
    ratings(r, 20, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1);
    CHECK(pitch_able(r, 0x1) && !pitch_able(r, 0x40 | 0x100));
    CHECK(pitch_class(0) == 0 && pitch_class(1) == 1 && pitch_class(10) == 1 && pitch_class(11) == 2);
    CHECK(pitch_class(14) == 2 && pitch_class(15) == 3 && pitch_class(20) == 3);
    for (int i = 0; i < PITCH_SPOTS; i++) {
        int x, y;
        pitch_dot(&pitch_spots[i], 616, 160, 778, 379, &x, &y);
        CHECK(x - 24 >= 616 && x + 24 <= 778 && y > 160 && y + 19 <= 379);    /* the name stays on the pitch */
        for (int j = 0; j < i; j++) {
            int x2, y2;
            pitch_dot(&pitch_spots[j], 616, 160, 778, 379, &x2, &y2);
            CHECK(x != x2 || y != y2);
        }
    }
    int width = 0;
    for (int i = 0; i < 6; i++) width += pitch_weights[i];
    CHECK(width == TABLE_RIGHT - TABLE_LEFT - PITCH_PANEL);

    if (failures) return 1;
    printf("positions: ok\n");
    return 0;
}

/* The zones and lines of the league table colours (issue 230, src/recomp_rt/win/table_places_zones.c). */
#include "table_places.h"

#include <stdio.h>

static int failed;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); failed = 1; } } while (0)

int main(void)
{
    /* A top division of 20 in Europe: 4 Champions League, 1 Europa League, 1 Conference League, 3 down. */
    TablePlaces top = {.clubs = 20, .top = 1, .cl = 4, .el = 1, .ecl = 1, .down = 3, .champion_line = 1};
    CHECK(table_places_zone(&top, 0) == TABLE_ZONE_CL && table_places_zone(&top, 3) == TABLE_ZONE_CL);
    CHECK(table_places_zone(&top, 4) == TABLE_ZONE_EL && table_places_zone(&top, 5) == TABLE_ZONE_ECL);
    CHECK(table_places_zone(&top, 6) == TABLE_ZONE_NONE && table_places_zone(&top, 16) == TABLE_ZONE_NONE);
    CHECK(table_places_zone(&top, 17) == TABLE_ZONE_DOWN && table_places_zone(&top, 19) == TABLE_ZONE_DOWN);
    CHECK(table_places_zone(&top, -1) == TABLE_ZONE_NONE && table_places_zone(&top, 20) == TABLE_ZONE_NONE);
    /* The original draws the champion's line (1) and the relegation line (17); the option adds 4, 5 and 6. */
    CHECK(table_places_original_line(&top, 1) && table_places_original_line(&top, 17));
    CHECK(!table_places_original_line(&top, 4));
    CHECK(table_places_new_line(&top, 4) && table_places_new_line(&top, 5) && table_places_new_line(&top, 6));
    CHECK(!table_places_new_line(&top, 1) && !table_places_new_line(&top, 3) && !table_places_new_line(&top, 17));
    CHECK(!table_places_new_line(&top, 0));
    /* One Champions League place only: its line falls on the champion's line, which the original draws. */
    TablePlaces one = {.clubs = 10, .top = 1, .cl = 1, .el = 2, .champion_line = 1};
    CHECK(!table_places_new_line(&one, 1) && table_places_new_line(&one, 3));
    /* No European places: no zone at the top and no new line. */
    TablePlaces none = {.clubs = 12, .top = 1, .down = 1};
    CHECK(table_places_zone(&none, 0) == TABLE_ZONE_NONE);
    for (int i = 0; i < 12; i++) CHECK(!table_places_new_line(&none, i));
    /* A second division of 24: 2 up, 4 in the play-off, 3 down; no European zone even with places set. */
    TablePlaces second = {.clubs = 24, .top = 0, .cl = 4, .up = 2, .po_up = 4, .down = 3};
    CHECK(table_places_zone(&second, 0) == TABLE_ZONE_UP && table_places_zone(&second, 1) == TABLE_ZONE_UP);
    CHECK(table_places_zone(&second, 2) == TABLE_ZONE_PO_UP && table_places_zone(&second, 5) == TABLE_ZONE_PO_UP);
    CHECK(table_places_zone(&second, 6) == TABLE_ZONE_NONE && table_places_zone(&second, 21) == TABLE_ZONE_DOWN);
    CHECK(table_places_original_line(&second, 2) && table_places_original_line(&second, 6));
    for (int i = 0; i < 24; i++) CHECK(!table_places_new_line(&second, i));
    /* A relegation play-off place above 2 down (Bundesliga 16th). */
    TablePlaces ger = {.clubs = 18, .top = 1, .cl = 4, .el = 2, .po_down = 1, .down = 2};
    CHECK(table_places_zone(&ger, 15) == TABLE_ZONE_PO_DOWN && table_places_zone(&ger, 16) == TABLE_ZONE_DOWN);
    CHECK(table_places_zone(&ger, 14) == TABLE_ZONE_NONE && table_places_original_line(&ger, 15));
    /* A short table where the zones meet: relegation wins. */
    TablePlaces tiny = {.clubs = 4, .top = 1, .cl = 3, .down = 2};
    CHECK(table_places_zone(&tiny, 2) == TABLE_ZONE_DOWN && table_places_zone(&tiny, 1) == TABLE_ZONE_CL);
    puts(failed ? "table_places: FAIL" : "table_places: ok");
    return failed;
}

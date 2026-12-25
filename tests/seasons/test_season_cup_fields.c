/* The fields of the engine's cups (season_cup_fields.c): the look-ups and the order of the tables. */
#include "season_cup_fields.h"

#include <stdio.h>
#include <string.h>

static int failed;
#define CHECK(x, what)                                                                                                 \
    do {                                                                                                               \
        if (!(x)) failed++, printf("FAIL %s\n", what);                                                                 \
    } while (0)

int main(void)
{
    CHECK(!season_cup_field("den_cup", 2005) && !season_cup_field("nir_cup", 2010), "a cup or season with no field");
    const SeasonCupField *f = season_cup_field("den_cup", 2300);
    CHECK(f && f->season == 2006 && season_cup_field_division(f->full, "Danish Premier Division") == 0 &&
              season_cup_field_division(f->full, "Danish Second Division") == 2 &&
              season_cup_field_division(f->full, "Danish") == -1 && season_cup_field_division(f->full, NULL) == -1 &&
              season_cup_field_division(NULL, "Danish Premier Division") == -1,
          "the divisions of the Danish Cup");
    f = season_cup_field("gre_cup", 2020);
    CHECK(f && season_cup_field_division(f->full, "Greek National B Division") < 0, "Greek Cup 2020/21: one division");
    f = season_cup_field("gre_cup", 2021);
    CHECK(f && season_cup_field_division(f->full, "Greek National B Division") == 1, "Greek Cup 2021/22: two divisions");
    const SeasonCupFieldNames *n = season_cup_field_named("den_cup", 2016), *l = season_cup_field_named("den_cup", 2300);
    CHECK(n && n->season == 2016 && l && l->season == 2025, "the edition of a season and of one after the last page");
    CHECK(season_cup_field_names_club(n, "Aarhus Fremad") > 0, "a club that the page names");
    CHECK(!season_cup_field_names_club(n, "No Such Club") && !season_cup_field_names_club(n, NULL) &&
              !season_cup_field_names_club(NULL, "Aarhus Fremad"),
          "a club that no page names");
    for (int i = 0; i < season_cup_field_names_count; i++) {
        const SeasonCupFieldNames *e = &season_cup_field_names[i];
        for (int k = 0; k < e->count; k++)
            if (!season_cup_field_names_club(e, season_cup_field_clubs[e->clubs[k].club].name)) failed++;
        CHECK(season_cup_field(e->file, e->season) != NULL, "an edition with no field row");
    }
    f = season_cup_field("rus_cup", 2010);
    CHECK(f && season_cup_field_division(f->near, "Russian Second Division - West") == 0 &&
              season_cup_field_division(f->near, "Russian Second Division - East") == 0,
          "the zones are one level");
    /* Two clubs of one page have two numbers (audit N). */
    const struct { const char *file; int season; const char *a, *b; int same; } two[] = {
        {"bel_fa_cup", 2012, "KRC Mechelen", "KV Mechelen", 0}, {"bel_fa_cup", 2022, "KRC Gent", "KAA Gent", 0},
        {"rus_cup", 2012, "Volga Nizhniy Novgorod", "Volga Ulyanovsk", 0},
        {"rus_cup", 2012, "Zenith Penza", "Zenith St. Petersburg", 0},
        {"rus_cup", 2012, "Zenit St. Petersburg", "Zenith St. Petersburg", 1},
        {"rus_cup", 2016, "Dinamo Bryansk", "Dinamo Stavropol", 0},
        {"tur_cup", 2019, "Manisa FK", "Manisaspor", 0}, {"tur_cup", 2002, "Antalya Kepezspor", "Antalyaspor", 0},
        {"hol_cup", 2017, "AFC Ajax", "Ajax Amateurs", 0}, {"den_cup", 2009, "AB T\xe5rnby", "T\xe5rnby FF", 0},
        {"rus_cup", 2002, "FK Moscow", "FC Torpedo-ZiL Moscow", 1},
    };
    for (size_t i = 0; i < sizeof two / sizeof two[0]; i++) {
        const SeasonCupFieldNames *e = season_cup_field_named(two[i].file, two[i].season);
        int a = season_cup_field_names_club(e, two[i].a), b = season_cup_field_names_club(e, two[i].b);
        CHECK(a > 0 && b > 0 && (a == b) == two[i].same, two[i].a);
    }
    CHECK(!season_cup_field_names_club(season_cup_field_named("tur_cup", 2020), "Gaziantepspor"),
          "Gaziantepspor is not Gaziantep FK");
    CHECK(season_cup_field_second("Rubin-2 Kazan") && season_cup_field_second("Rotor 2 Volgograd") &&
              season_cup_field_second("Lokomotiv-2") && season_cup_field_second("Rubin Kazan II") &&
              season_cup_field_second("Rodina-M Moscow"),
          "second teams");
    CHECK(!season_cup_field_second("Willem II Tilburg") && !season_cup_field_second("FC Krasnodar-2000") &&
              !season_cup_field_second("Pskov-747") && !season_cup_field_second("SKA-Khabarovsk") &&
              !season_cup_field_second("MSC Meppel") && !season_cup_field_second("Zwaluwen '30") && !season_cup_field_second(NULL),
          "first teams");
    /* 1 and 2: the division that enters (a lower level than the others in the data). 3 to 5: named, 4 and 5 two names
     * of one real club, 6 another name of the real club of 1. 7: the near division. 8, 9: no division of the row.
     * */
    SeasonCupFieldPick c[] = {{9, -1, -1, 0, 9, 10}, {8, -1, -1, 0, 9, 20}, {7, -1, 0, 0, 2, 5}, {6, -1, -1, 4, 8, 99},
                              {5, -1, 0, 3, 2, 8},   {4, -1, 0, 3, 2, 9},   {3, -1, -1, 2, 0, 1}, {2, 0, -1, 0, 1, 7},
                              {1, 0, -1, 4, 1, 8}};
    SeasonCupFieldPick d[9];
    memcpy(d, c, sizeof c);
    int got = season_cup_field_pick(d, 9, 6);
    CHECK(got == 6 && d[0].club == 1 && d[1].club == 2 && d[2].club == 4 && d[3].club == 7 && d[4].club == 8 &&
              d[5].club == 3,
          "the field of six: the division, the named clubs, the near division");
    memcpy(d, c, sizeof c);
    got = season_cup_field_pick(d, 9, 3);
    CHECK(got == 3 && d[0].club == 1 && d[1].club == 2 && d[2].club == 4, "the field of three");
    memcpy(d, c, sizeof c);
    CHECK(season_cup_field_pick(d, 9, 1) == 1 && d[0].club == 1 && season_cup_field_pick(d, 0, 4) == 0, "a field of one, no club");
    printf("%d failed\n", failed);
    return failed != 0;
}

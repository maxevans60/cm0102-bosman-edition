/* Test of Spain's third tier play-offs, the pure part (src/recomp_rt/win/season_spa_po_plan.c) and their rules rows.
 *
 * Usage: season_spa_po_test <rules.tsv made by tools/seasons/make_rules.py>
 * P20 2019/20: one match a tie at neutral grounds, extra time and penalties, no title final, nobody down (en.wikipedia
 * "2020 Segunda División B play-offs", es.wikipedia "Segunda División B de España 2019-20"). P21, every season: level after
 * extra time the better league place, penalties for the same place (es.wikipedia "Anexo:Promoción de ascenso a Segunda
 * División de España 2022" to "2026"). */
#include "season_rules.h"
#include "season_spa_po_plan.h"

#include <stdio.h>
#include <string.h>

static int failures;

#define CHECK(cond, ...) do { if (!(cond)) { failures++; fprintf(stderr, "FAIL %s:%d: ", __FILE__, __LINE__); \
    fprintf(stderr, __VA_ARGS__); fputc('\n', stderr); } } while (0)

static void row(int season, int form, int legs, int title, int level, int no_playout, int stages, const char *text)
{
    const SeasonRule *r = season_rules_row_of("spa_second_b", season);
    SpaPoForm f = season_spa_po_form(r ? r->playoffs_text : NULL);
    char got[32];
    CHECK(r && f.form == form && f.legs == legs && f.title == title && f.level == level && f.no_playout == no_playout,
          "%d: form %d legs %d title %d level %d no play-out %d", season, f.form, f.legs, f.title, f.level, f.no_playout);
    CHECK(season_spa_po_stages(&f) == stages, "%d: %d stages", season, season_spa_po_stages(&f));
    CHECK(!strcmp(season_spa_po_text(&f, got, sizeof got), text), "%d: text %s", season, got);
    CHECK(!r || (r->down == 0) == no_playout, "%d: down %d", season, r ? r->down : -1);
}

int main(int argc, char **argv)
{
    if (argc != 2 || season_rules_load(argv[1]) <= 0) {
        fprintf(stderr, "usage: season_spa_po_test <rules.tsv>\n");
        return 2;
    }
    for (int s = 2004; s <= 2007; s++) row(s, FORM_P19, 2, 0, LEVEL_AWAY, 0, 4, "");
    for (int s = 2008; s <= 2018; s++) row(s, FORM_P20, 2, 2, LEVEL_AWAY, 0, 4, "16.2away.title2");
    row(2019, FORM_P20, 1, 0, LEVEL_AWAY, 1, 3, "16.1npens");
    row(2020, FORM_S14, 1, 0, LEVEL_ET_HIGHER, 0, 2, "");
    row(2021, FORM_P21, 1, 1, LEVEL_ET_HIGHER, 0, 3, "8.1nplace.title1");
    for (int s = 2022; s <= 2024; s++) row(s, FORM_P21, 2, 2, LEVEL_ET_HIGHER, 0, 3, "8.2place.title2");
    for (int s = 2025; s <= 2027; s++) row(s, FORM_P21, 2, 0, LEVEL_ET_HIGHER, 0, 2, "8.2place");
    CHECK(season_spa_po_form(NULL).form == FORM_NONE && season_spa_po_form("none").form == FORM_NONE, "no text");

    /* Two legs: the lower place at home first. One match: the better place is the home club. */
    CHECK(season_spa_po_first(2, 4, 3) && !season_spa_po_first(2, 3, 4) && season_spa_po_first(2, 3, 3), "two legs");
    CHECK(season_spa_po_first(1, 3, 4) && !season_spa_po_first(1, 4, 3) && season_spa_po_first(1, 3, 3), "one match");
    /* One match: extra time, then the better place; the same place: penalties. */
    CHECK(season_spa_po_one_flags(2, 5) == 0x802u && season_spa_po_one_flags(5, 2) == 0x1002u &&
          season_spa_po_one_flags(2, 2) == 0x3u, "one-match flags");
    /* The second leg: 0x2 | 0x4 (extra time, no away goals), with penalties for the same place only. */
    CHECK(season_spa_po_second_flags(0x206u, 2, 3) == 0x206u && season_spa_po_second_flags(0x206u, 2, 2) == 0x207u,
          "second leg flags");
    /* 2019/20, rounds 2 and 3 as played: Castellón (1st, group 3), Atlético Baleares (1st, 1), Barcelona B (2nd, 3),
     * Cultural Leonesa (2nd, 2), Sabadell (3rd, 3), Badajoz (3rd, 4), Cornellà (4th, 3), Peña Deportiva (4th, 1). */
    const int place[8] = {1, 1, 2, 2, 3, 3, 4, 4}, group[8] = {3, 1, 3, 2, 3, 4, 3, 1};
    const int want2[8] = {0, 7, 1, 6, 2, 5, 3, 4}, want3[4] = {0, 3, 1, 2};
    const int place3[4] = {1, 2, 3, 4}, group3[4] = {3, 3, 3, 3};
    int got[8] = {0};
    season_spa_po_pair(8, place, group, got);
    for (int i = 0; i < 8; i++) CHECK(got[i] == want2[i], "round 2, side %d: club %d", i, got[i]);
    season_spa_po_pair(4, place3, group3, got);
    for (int i = 0; i < 4; i++) CHECK(got[i] == want3[i], "round 3, side %d: club %d", i, got[i]);
    if (failures) fprintf(stderr, "season_spa_po: %d failures\n", failures);
    else printf("season_spa_po: all checks passed\n");
    return failures != 0;
}

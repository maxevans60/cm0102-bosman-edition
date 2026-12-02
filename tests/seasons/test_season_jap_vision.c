/* The regions and ties of the Japanese transition season of 2026 (0.7.4 slice 22, season_jap_vision_plan.c). */
#include "season_jap_vision_plan.h"
#include "season_subgroups.h"

#include <stdio.h>
#include <string.h>

static int fails;
#define CHECK(cond, ...) do { if (!(cond)) { fails++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); \
                                             printf("\n"); } } while (0)

/* "J1 100 Year Vision League" (Wikipedia, read 2 December 2026): East, then West. */
static const char *const J1[20] = {
    "Kashima Antlers", "Mito Hollyhock", "Urawa Red Diamonds", "JEF United Chiba", "Kashiwa Reysol", "FC Tokyo",
    "Tokyo Verdy 1969", "Machida Zelvia", "Kawasaki Frontale", "Yokohama F Marinos", "Shimizu S-Pulse",
    "Nagoya Grampus", "Kyoto Purple Sanga", "Gamba Osaka", "Cerezo Osaka", "Vissel Kobe", "Fagiano Okayama",
    "Sanfrecce Hiroshima", "Avispa Fukuoka", "V-Varen Nagasaki"};

int main(void)
{
    const char *name[20];
    unsigned id[20];
    int region[20], east = 0;
    for (int i = 0; i < 20; i++) {
        name[i] = J1[(i * 7) % 20];
        id[i] = (unsigned)i;
    }
    CHECK(jap_vision_regions(20, name, id, region), "20 clubs");
    for (int i = 0; i < 20; i++) CHECK(region[i] == ((i * 7) % 20 < 10 ? JAP_EAST : JAP_WEST), "%s", name[i]);
    CHECK(!jap_vision_regions(19, name, id, region), "an odd count has no regions");
    name[0] = "Unknown Club";
    CHECK(jap_vision_place("Unknown Club") == -1 && jap_vision_regions(20, name, id, region), "a club of no town");
    for (int i = 0; i < 20; i++) east += region[i] == JAP_EAST;
    CHECK(east == 10 && region[0] == JAP_WEST, "two regions of ten");

    static SubgroupsPlan p;
    CHECK(season_subgroups_plan1(20, region, 2, &p) == 18, "18 rounds");
    for (int i = 0; i < 20; i++) CHECK(season_subgroups_matches(&p, i) == 18, "club %d plays 18", i);
    for (int r = 0; r < p.rounds; r++) {
        CHECK(p.count[r] == 10, "round %d has 10 matches", r);
        for (int k = 0; k < p.count[r]; k++) CHECK(region[p.home[r][k]] == region[p.away[r][k]], "a match across regions");
    }

    int t[2];
    CHECK(jap_vision_stage(10, 0) == 9 && jap_vision_rank(10, 9) == 0 && jap_vision_rank(10, 0) == 9, "the final is last");
    jap_vision_tie(10, 0, 2, t);
    CHECK(t[0] == 10 && t[1] == 0, "two legs: the West first at home, the East has the second leg");

    /* J2 and J3 (X22): "J2/J3 100 Year Vision League", Participating clubs, the groups in page order. The names are those
     * of the records (December 2025 database). */
    static const char *const J23[40] = {
        "Vanraure Hachinohe", "Blaublitz Akita", "Vegalta Sendai", "Montedio Yamagata", "Tochigi SC", "Tochigi City",
        "Thespa Gunma", "Yokohama FC", "Shonan Bellmare", "SC Sagamihara",
        "Hokkaido Consadole Sapporo", "Fukushima United", "Iwaki Furukawa FC", "RB Omiya Ardija", "Ventforet Kofu",
        "Matsumoto Yamaga", "Nagano Parceiro", "J\xfa" "bilo Iwata", "Fujieda MYFC", "FC Gifu",
        "Albirex Niigata", "Kataller Toyama", "Zweigen Kanazawa", "FC Osaka", "Nara Club", "Kamatamare Sanuki",
        "Tokushima Vortis", "Ehime FC", "FC Imabari", "Kochi United",
        "MIO Biwako Shiga", "Gainare Tottori", "Renofa Yamaguchi", "Giravanz Kitakyushu", "Sagan Tosu", "Roasso Kumamoto",
        "Oita Trinita", "Tegevajaro Miyazaki", "Kagoshima United", "FC Ryukyu"};
    const char *n40[40];
    unsigned i40[40];
    int group[40];
    for (int i = 0; i < 40; i++) n40[i] = J23[(i * 7) % 40], i40[i] = (unsigned)i;
    CHECK(jap_vision_groups(40, n40, i40, group) == 10, "four groups of ten");
    for (int i = 0; i < 40; i++) CHECK(group[i] == (i * 7) % 40 / 10, "%s", n40[i]);
    for (int i = 0; i < 20; i++) CHECK(jap_vision_real(J1[i]) == 4, "%s is a J1 club", J1[i]);
    n40[0] = "Mito Hollyhock";                  /* for Vanraure Hachinohe, East A */
    n40[3] = "Kyoto Purple Sanga";              /* for Albirex Niigata, West A */
    n40[5] = "Unknown Club";                    /* for Roasso Kumamoto, West B */
    CHECK(jap_vision_groups(40, n40, i40, group) == 10, "three other clubs");
    int size[4] = {0};
    for (int i = 0; i < 40; i++) size[group[i]]++;
    CHECK(size[0] == 10 && size[1] == 10 && size[2] == 10 && size[3] == 10, "ten a group");
    CHECK(group[0] == 0 && group[3] == 2 && group[5] == 3, "the places left, the north-east first");
    CHECK(jap_vision_groups(36, n40, i40, group) == 9, "four groups of nine in a database that lacks clubs");
    CHECK(jap_vision_groups(40, n40, i40, group) == 10, "again");
    CHECK(!jap_vision_groups(38, n40, i40, group), "38 clubs");
    CHECK(jap_vision_groups(40, n40, i40, group) == 10, "again");
    static const char *const OTHER[] = {"Gamba Osaka U-23", "FC Tokyo 23", "FC Gifu II", "Tokushima Vortis High School",
                                        "Hachinohe University", "Akita Cambiare", "Fujieda City Hall FC", "FC Tokushima"};
    for (unsigned i = 0; i < sizeof OTHER / sizeof OTHER[0]; i++) CHECK(jap_vision_real(OTHER[i]) == -1, "%s", OTHER[i]);
    CHECK(jap_vision_slot("Ehime F.C.") == jap_vision_slot("Ehime FC") && jap_vision_slot("Yokohama F.Marinos") == 49, "slots");
    CHECK(jap_vision_real("Kagoshima") == 3 && jap_vision_real("Volca Kagoshima") == -1, "an earlier name is whole");
    CHECK(jap_vision_real("Reilac Shiga") == 3 && jap_vision_real("Tochigi Uva FC") == 0, "other names of two records");
    static JapVisionRounds q;
    CHECK(jap_vision_rounds(40, group, &q) == 18, "18 rounds");
    static int met[40][40];
    for (int r = 0; r < q.rounds; r++) {
        int seen[40] = {0};
        CHECK(q.count[r] == 20, "round %d: %d matches", r, q.count[r]);
        for (int m = 0; m < q.count[r]; m++) {
            int h = q.home[r][m], a = q.away[r][m];
            met[h][a]++;
            CHECK(group[h] == group[a] && !seen[h] && !seen[a], "round %d match %d", r, m);
            seen[h] = seen[a] = 1;
        }
    }
    for (int h = 0; h < 40; h++)
        for (int a = 0; a < 40; a++) CHECK(met[h][a] == (h != a && group[h] == group[a]), "%d at home to %d", h, a);
    int used[40] = {0};                         /* every stage once, the final last */
    for (int r = 0; r < 10; r++)
        for (int s = 0; s < 2; s++) {
            int rank, losers, st = jap_vision_second(10, r, s);
            CHECK(jap_vision_first(r, s) < 20 && st >= 20 && st < 40, "stages of rank %d", r);
            used[jap_vision_first(r, s)]++;
            used[st]++;
            jap_vision_second_of(10, st, &rank, &losers);
            CHECK(rank == r && losers == s, "stage %d", st);
        }
    for (int i = 0; i < 40; i++) CHECK(used[i] == 1, "stage %d", i);
    CHECK(jap_vision_second(10, 0, 0) == 39, "the final is the last stage");
    int a3[3] = {30, 5, 20}, b3[3] = {30, 6, 10}, c3[3] = {29, 9, 40};     /* points, goal difference, goals */
    CHECK(jap_vision_better(a3, b3) && !jap_vision_better(b3, a3) && !jap_vision_better(a3, c3) && !jap_vision_better(a3, a3),
          "the better record");
    char form[64];
    CHECK(!strcmp(jap_vision_form(10, form, sizeof form), "4g10.2m.pk>EAvEB.1a+WAvWB.1a>W.1b+L.1b"), "%s", form);
    if (fails) return 1;
    printf("season_jap_vision: PASS\n");
    return 0;
}

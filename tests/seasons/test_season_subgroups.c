/* Test of the subgroups shape's pure part (0.7.4 slice 11, item S14; src/recomp_rt/win/season_subgroups_plan.c).
 *
 * Usage: season_subgroups_test <rules.tsv made by tools/seasons/make_rules.py>
 * Phase 1: each subgroup a double round robin (every pair of a subgroup twice, home once each, no pair across), no club
 * twice on a match day, every club 2 x (size - 1) matches. Phase 2: in each section each club meets each club of the
 * other subgroup twice (home once each) and no club of its own subgroup. The Segunda B 2020/21 row: groups of 20
 * (10 + 10): 18 match days, then sections of 6, 6 and 8 in 8 match days (6, 6 and 8 matches a club); a group of 21
 * (11 + 10, the real groups II and III): 22 match days, then sections of 6, 7 (4 + 3) and 8 (the 4th to 7th of 11 in the
 * second section). The days of the two phases fit the 38 dates of a group. */
#include "season_subgroups.h"
#include "season_rules.h"
#include "season_spa_groups.h"

#include <stdio.h>
#include <string.h>

static int failures;

#define CHECK(cond, ...) do { if (!(cond)) { failures++; fprintf(stderr, "FAIL %s:%d: ", __FILE__, __LINE__); \
    fprintf(stderr, __VA_ARGS__); fputc('\n', stderr); } } while (0)

/* Each match day plays a club at most once; meet[a][b] counts the matches of a at home to b. */
static void tally(const SubgroupsPlan *p, int n, int meet[SUBGROUPS_CLUBS_MAX][SUBGROUPS_CLUBS_MAX], const char *what)
{
    memset(meet, 0, sizeof(int) * SUBGROUPS_CLUBS_MAX * SUBGROUPS_CLUBS_MAX);
    for (int r = 0; r < p->rounds; r++) {
        int seen[SUBGROUPS_CLUBS_MAX] = {0};
        CHECK(p->count[r] <= n / 2, "%s: day %d has %d matches", what, r, p->count[r]);
        for (int k = 0; k < p->count[r]; k++) {
            int h = p->home[r][k], a = p->away[r][k];
            CHECK(h >= 0 && h < n && a >= 0 && a < n && h != a, "%s: day %d match %d: %d v %d", what, r, k, h, a);
            if (h < 0 || h >= n || a < 0 || a >= n) continue;
            CHECK(!seen[h] && !seen[a], "%s: day %d: a club twice", what, r);
            seen[h] = seen[a] = 1;
            meet[h][a]++;
        }
    }
}

static void phase1(int n, const char *what)
{
    int size[2], sub[SUBGROUPS_CLUBS_MAX], meet[SUBGROUPS_CLUBS_MAX][SUBGROUPS_CLUBS_MAX];
    season_subgroups_sizes(n, size);
    CHECK(size[0] + size[1] == n && size[0] - size[1] >= 0 && size[0] - size[1] <= 1, "%s: sizes %d and %d", what,
          size[0], size[1]);
    for (int i = 0; i < n; i++) sub[i] = i < size[0] ? 0 : 1;
    SubgroupsPlan p;
    int rounds = season_subgroups_plan1(n, sub, 2, &p);
    int want = 2 * (size[0] + (size[0] & 1) - 1);
    CHECK(rounds == want, "%s: %d days, want %d", what, rounds, want);
    tally(&p, n, meet, what);
    for (int a = 0; a < n; a++) {
        for (int b = 0; b < n; b++)
            if (a != b)
                CHECK(meet[a][b] == (sub[a] == sub[b]), "%s: club %d at home to club %d %d times", what, a, b,
                      meet[a][b]);
        CHECK(season_subgroups_matches(&p, a) == 2 * (size[sub[a]] - 1), "%s: club %d plays %d", what, a,
              season_subgroups_matches(&p, a));
    }
}

/* Sections from the places 1-3, 4-6 and 7 on of each subgroup (club i of subgroup g at place i - first of g). */
static void phase2(int n, const SeasonSubgroups *row, int want_rounds, const char *what)
{
    int size[2], sub[SUBGROUPS_CLUBS_MAX], sec[SUBGROUPS_CLUBS_MAX], meet[SUBGROUPS_CLUBS_MAX][SUBGROUPS_CLUBS_MAX];
    season_subgroups_sizes(n, size);
    for (int i = 0; i < n; i++) {
        sub[i] = i < size[0] ? 0 : 1;
        sec[i] = season_subgroups_section(row, sub[i] ? i - size[0] : i, size[sub[i]]);
    }
    SubgroupsPlan p;
    int rounds = season_subgroups_plan2(n, sub, sec, 2, &p);
    CHECK(rounds == want_rounds, "%s: %d days, want %d", what, rounds, want_rounds);
    tally(&p, n, meet, what);
    for (int a = 0; a < n; a++) {
        int other = 0;
        for (int b = 0; b < n; b++) {
            if (a == b) continue;
            int cross = sec[a] == sec[b] && sub[a] != sub[b];
            other += cross;
            CHECK(meet[a][b] == cross, "%s: club %d at home to club %d %d times", what, a, b, meet[a][b]);
        }
        CHECK(season_subgroups_matches(&p, a) == 2 * other, "%s: club %d plays %d, want %d", what, a,
              season_subgroups_matches(&p, a), 2 * other);
    }
}

int main(int argc, char **argv)
{
    if (argc != 2 || season_rules_load(argv[1]) <= 0) {
        fprintf(stderr, "usage: season_subgroups_test <rules.tsv>\n");
        return 2;
    }
    const SeasonSubgroups *s = season_subgroups_find("spa_second_b", 2020);
    CHECK(s && s->meetings1 == 2 && s->meetings2 == 2 && s->sections == 3, "S14: spa_second_b 2020");
    CHECK(!season_subgroups_find("spa_second_b", 2019) && !season_subgroups_find("spa_second_b", 2021) &&
          !season_subgroups_find("spa_second", 2020) && !season_subgroups_find(NULL, 2020), "other rows");
    if (!s) return 1;
    static const int sec[2][11] = {{0, 0, 0, 1, 1, 1, 2, 2, 2, 2}, {0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2}};
    for (int n = 8; n <= 11; n++)
        for (int i = 0; i < n; i++)
            CHECK(season_subgroups_section(s, i, n) == sec[n == 11][i], "place %d of %d: section %d", i + 1, n,
                  season_subgroups_section(s, i, n));

    phase1(20, "phase 1, 20 clubs");
    phase1(21, "phase 1, 21 clubs");
    phase1(16, "phase 1, 16 clubs");
    phase2(20, s, 8, "phase 2, 20 clubs");
    phase2(21, s, 8, "phase 2, 21 clubs");
    phase2(19, s, 8, "phase 2, 19 clubs");
    phase2(16, s, 6, "phase 2, 16 clubs");

    /* A section with clubs of one subgroup only has no plan; bad inputs give none. */
    int sub[6] = {0, 0, 0, 1, 1, 1}, one[6] = {0, 0, 1, 1, 1, 1};
    SubgroupsPlan p;
    CHECK(!season_subgroups_plan2(6, sub, one, 2, &p), "a section of one side");
    CHECK(!season_subgroups_plan1(2, sub, 2, &p) && !season_subgroups_plan1(6, sub, 0, &p), "bad inputs");

    int d1[18], d2[8];
    CHECK(season_subgroups_days(38, 18, 8, d1, d2), "days of 38");
    for (int k = 1; k < 18; k++) CHECK(d1[k] > d1[k - 1], "phase 1 day %d", k);
    CHECK(d1[0] == 0 && d1[17] < d2[0] && d2[0] == 30 && d2[7] == 37, "the phases: %d..%d, %d..%d", d1[0], d1[17],
          d2[0], d2[7]);
    CHECK(!season_subgroups_days(25, 18, 8, d1, d2), "too few dates");
    int e1[22], e2[8];
    CHECK(season_subgroups_days(38, 22, 8, e1, e2) && e1[21] < e2[0] && e2[7] == 37, "22 and 8 days of 38");

    /* The five groups: 20, 21, 21, 20, 20 clubs, subgroups of 10 but 2A and 3A of 11, each name of one club only. */
    int per[SPA_GROUPS][2] = {{0}};
    for (int i = 0; i < SPA_GROUPS_REAL; i++) {
        const SpaRealClub *c = &season_spa_groups_real[i];
        CHECK(c->group >= 0 && c->group < SPA_GROUPS && (c->sub == 0 || c->sub == 1) && c->names && *c->names, "club %d", i);
        per[c->group][c->sub]++;
        char own[256];
        snprintf(own, sizeof own, "%s", c->names);
        for (char *n = strtok(own, "|"); n; n = strtok(NULL, "|"))
            for (int j = 0; j < SPA_GROUPS_REAL; j++) {
                const char *at = j == i ? NULL : strstr(season_spa_groups_real[j].names, n);
                size_t len = strlen(n);
                CHECK(!at || (at != season_spa_groups_real[j].names && at[-1] != '|') || (at[len] && at[len] != '|'),
                      "%s names two clubs", n);
            }
    }
    for (int g = 0; g < SPA_GROUPS; g++)
        CHECK(per[g][0] == (g == 1 || g == 2 ? 11 : 10) && per[g][1] == 10, "group %d: %d and %d", g + 1, per[g][0],
              per[g][1]);

    if (failures) {
        fprintf(stderr, "season_subgroups_test: %d failures\n", failures);
        return 1;
    }
    printf("season_subgroups_test: phases of 16, 20 and 21 clubs: ok\n");
    return 0;
}

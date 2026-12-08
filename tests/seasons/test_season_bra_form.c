/* The calls of the forms of the Brazilian state championships (0.7.4 slice 21d, S17), on forms made here. The rules:
 * season_bra_form.h and docs/research/2026-12-02-brazil-states-rows.md. */
#include "season_bra_form.h"

#include <stdio.h>
#include <string.h>

static int failures, checks;
#define CHECK(x) do { checks++; if (!(x)) { failures++; printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)

/* ---- Fixtures ---- */

static int ceil_div(int a, int b) { return (a + b - 1) / b; }
static int distance(int a, int b) { return a < b ? b - a : a - b; }

/* The faults of a plan against the rules of the header, or 0. The least number of rounds is worked out here from the
 * sizes: one position plays once a round, and a round holds n / 2 matches. */
static int plan_faults(const BraStage *g, int n) {
    static BraPlan p, again;
    int group[BRA_CLUBS_MAX], k = 0, big = 0, small = 99, inside = 0, across = 0, bad = 0;
    for (int i = 0; i < g->groups; i++) {
        inside += g->size[i] * (g->size[i] - 1) / 2;
        for (int j = 0; j < g->size[i]; j++)
            group[k++] = i;
        if (g->size[i] > big)
            big = g->size[i];
        if (g->size[i] < small)
            small = g->size[i];
    }
    across = n * (n - 1) / 2 - inside;
    int in_rounds = big % 2 ? big : big - 1, out_rounds = n - small;
    if (ceil_div(across, n / 2) > out_rounds)
        out_rounds = ceil_div(across, n / 2);
    int rounds = g->in * in_rounds + g->out * out_rounds;
    int got = season_bra_form_plan(g, n, &p);
    if (rounds > BRA_ROUNDS_MAX)
        return got != 0;
    if (got != rounds || p.rounds != rounds)
        return 1;
    season_bra_form_plan(g, n, &again);
    bad |= memcmp(&p, &again, sizeof p) ? 2 : 0;

    static int met[BRA_CLUBS_MAX][BRA_CLUBS_MAX];       /* at home to */
    int plays[BRA_CLUBS_MAX] = {0};
    memset(met, 0, sizeof met);
    for (int r = 0; r < p.rounds; r++) {
        int once[BRA_CLUBS_MAX] = {0};
        if (p.matches[r] < 1 || p.matches[r] > BRA_MATCHES_MAX)
            return 4;
        for (int m = 0; m < p.matches[r]; m++) {
            int a = p.at[r][m][0], b = p.at[r][m][1];
            if (a >= n || b >= n || a == b)
                return 8;
            if (once[a]++ || once[b]++)
                bad |= 16;
            /* inside first, then across */
            if ((group[a] == group[b]) != (r < g->in * in_rounds))
                bad |= 32;
            met[a][b]++;
            plays[a]++;
            plays[b]++;
        }
    }
    for (int a = 0; a < n; a++) {
        if (season_bra_form_plan_matches(&p, a) != plays[a])
            bad |= 64;
        for (int b = 0; b < n; b++) {
            if (a == b)
                continue;
            if (met[a][b] + met[b][a] != (group[a] == group[b] ? g->in : g->out))
                bad |= 128;
            if (distance(met[a][b], met[b][a]) > 1)
                bad |= 256;
        }
    }
    /* each meeting alone: home and away within one, each pair once, and the second the mirror of the first */
    for (int part = 0; part < 2; part++) {
        int len = part ? out_rounds : in_rounds, start = part ? g->in * in_rounds : 0;
        for (int t = 0; t < (part ? g->out : g->in); t++) {
            int home[BRA_CLUBS_MAX] = {0}, away[BRA_CLUBS_MAX] = {0};
            for (int r = start + t * len; r < start + (t + 1) * len; r++)
                for (int m = 0; m < p.matches[r]; m++) {
                    home[p.at[r][m][0]]++;
                    away[p.at[r][m][1]]++;
                    if (!t)
                        continue;
                    int found = 0;
                    for (int q = 0; q < p.matches[r - len]; q++)
                        found += p.at[r - len][q][0] == p.at[r][m][1] && p.at[r - len][q][1] == p.at[r][m][0];
                    if (found != 1)
                        bad |= 512;
                }
            for (int a = 0; a < n; a++) {
                if (distance(home[a], away[a]) > 1)
                    bad |= 1024;
                if (home[a] + away[a] != (part ? n - g->size[group[a]] : g->size[group[a]] - 1))
                    bad |= 2048;
            }
        }
    }
    /* the whole stage too (one meeting inside and one across) */
    for (int a = 0; a < n; a++) {
        int home = 0, away = 0;
        for (int b = 0; b < n; b++)
            home += met[a][b], away += met[b][a];
        if (distance(home, away) > 1)
            bad |= 4096;
    }
    return bad;
}

static BraStage table_of(int groups, const int *size, int in, int out) {
    BraStage g;
    memset(&g, 0, sizeof g);
    g.kind = BRA_TABLE;
    g.groups = (uint8_t)groups;
    for (int i = 0; i < groups && i < BRA_GROUPS_MAX; i++)
        g.size[i] = (uint8_t)size[i];
    g.in = (uint8_t)in;
    g.out = (uint8_t)out;
    return g;
}

static int sets;
static void one_set(int groups, const int *size, int n) {
    for (int in = 0; in <= 4; in++)
        for (int out = 0; out <= (groups > 1 ? 4 : 0); out++) {
            if (!in && !out)
                continue;
            if (in > 2 && out > 2)
                continue;
            BraStage g = table_of(groups, size, in, out);
            int bad = plan_faults(&g, n);
            checks++;
            if (bad) {
                failures++;
                printf("FAIL plan in %d out %d, faults %d:", in, out, bad);
                for (int i = 0; i < groups; i++)
                    printf(" %d", size[i]);
                printf("\n");
            }
        }
    sets++;
}

/* Every set of sizes of 2 up to 24 clubs in 1 to 6 groups, in rising order, and the same in falling order. */
static void all_sets(int *size, int groups, int n, int least) {
    if (groups) {
        one_set(groups, size, n);
        int back[BRA_GROUPS_MAX];
        for (int i = 0; i < groups; i++)
            back[i] = size[groups - 1 - i];
        if (memcmp(back, size, (size_t)groups * sizeof *size))
            one_set(groups, back, n);
    }
    if (groups < BRA_GROUPS_MAX)
        for (int k = least; n + k <= BRA_CLUBS_MAX; k++) {
            size[groups] = k;
            all_sets(size, groups + 1, n + k, k);
        }
}

static void test_fixtures(void) {
    int size[BRA_GROUPS_MAX];
    all_sets(size, 0, 0, 2);
    printf("fixtures: %d sets of sizes\n", sets);
    one_set(3, (int[]){4, 7, 5}, 16);
    one_set(4, (int[]){3, 6, 2, 6}, 17);
    one_set(5, (int[]){6, 2, 3, 6, 4}, 21);

    /* the counts of real forms */
    BraPlan p;
    BraStage g = table_of(1, (int[]){24}, 1, 0);
    CHECK(season_bra_form_plan(&g, 24, &p) == 23 && p.matches[0] == 12 && p.matches[22] == 12);
    g = table_of(1, (int[]){21}, 1, 0);
    CHECK(season_bra_form_plan(&g, 21, &p) == 21 && season_bra_form_plan_matches(&p, 20) == 20);
    g = table_of(2, (int[]){6, 6}, 0, 1);
    CHECK(season_bra_form_plan(&g, 12, &p) == 6 && p.matches[5] == 6);
    g = table_of(4, (int[]){4, 4, 4, 4}, 0, 1);
    CHECK(season_bra_form_plan(&g, 16, &p) == 12 && season_bra_form_plan_matches(&p, 3) == 12);
    g = table_of(2, (int[]){5, 4}, 1, 0);
    CHECK(season_bra_form_plan(&g, 9, &p) == 5);
    CHECK(season_bra_form_plan_matches(&p, 0) == 4 && season_bra_form_plan_matches(&p, 8) == 3);

    /* bad input */
    g = table_of(1, (int[]){24}, 3, 0);                     /* 69 rounds */
    CHECK(season_bra_form_plan(&g, 24, &p) == 0);
    g = table_of(2, (int[]){6, 6}, 1, 0);
    CHECK(season_bra_form_plan(&g, 11, &p) == 0);
    g = table_of(2, (int[]){6, 6}, 0, 0);
    CHECK(season_bra_form_plan(&g, 12, &p) == 0);
    g = table_of(1, (int[]){12}, 0, 1);
    CHECK(season_bra_form_plan(&g, 12, &p) == 0);
    g = table_of(7, (int[]){2, 2, 2, 2, 2, 2}, 1, 0);
    CHECK(season_bra_form_plan(&g, 14, &p) == 0);
    g = table_of(2, (int[]){1, 5}, 1, 0);
    CHECK(season_bra_form_plan(&g, 6, &p) == 0);
    g = table_of(2, (int[]){20, 6}, 1, 0);
    CHECK(season_bra_form_plan(&g, 26, &p) == 0);
    g = table_of(1, (int[]){12}, 5, 0);
    CHECK(season_bra_form_plan(&g, 12, &p) == 0);
    g = table_of(1, (int[]){12}, 1, 0);
    g.kind = BRA_TIES;
    CHECK(season_bra_form_plan(&g, 12, &p) == 0);
}

/* ---- Forms ---- */

static BraRef R(int stage, int what, int a, int b) { return (BraRef){(int8_t)stage, (uint8_t)what, (uint8_t)a, (uint8_t)b}; }

static BraForm form_of(int clubs, int stages) {
    BraForm f;
    memset(&f, 0, sizeof f);
    f.uf = "xx";
    f.clubs = clubs;
    f.stages = stages;
    return f;
}

static BraStage all_table(void) {
    BraStage g;
    memset(&g, 0, sizeof g);
    g.kind = BRA_TABLE;
    g.all = 1;
    g.groups = 1;
    g.in = 1;
    return g;
}

static BraStage ties_of(int n, const BraRef *from, int legs, int pair, int home, int rank) {
    BraStage g;
    memset(&g, 0, sizeof g);
    g.kind = BRA_TIES;
    g.from_count = (uint8_t)n;
    memcpy(g.from, from, (size_t)n * sizeof *from);
    g.legs = (uint8_t)legs;
    g.pair = (uint8_t)pair;
    g.home = (uint8_t)home;
    g.rank = (uint16_t)rank;
    return g;
}

/* A table stage that is complete: its list, its order, and points 20, 18, 16 ... down the order. */
static void played(BraPlayed *p, int n, const int *club, const int *order) {
    memset(p, 0, sizeof *p);
    p->done = 1;
    p->n = n;
    for (int k = 0; k < n; k++) {
        p->club[k] = club ? club[k] : k;
        p->order[k] = order[k];
        p->points[order[k]] = 2 * (10 - k);
    }
}

/* The ties of a stage that is complete: pairs of winner and loser (points 3 and 0). */
static void decided(BraPlayed *p, int ties, const int *pairs) {
    memset(p, 0, sizeof *p);
    p->done = 1;
    p->n = 2 * ties;
    for (int k = 0; k < ties; k++) {
        p->club[2 * k] = p->win[k] = pairs[2 * k];
        p->club[2 * k + 1] = p->lose[k] = pairs[2 * k + 1];
        p->points[p->win[k]] = 3;
    }
}

static void test_overall(void) {
    BraForm f = form_of(6, 3);
    f.stage[0] = f.stage[1] = f.stage[2] = all_table();
    BraSeason s;
    memset(&s, 0, sizeof s);
    int o[BRA_CLUBS_MAX];
    BraPlayed *a = &s.stage[0], *b = &s.stage[1], *c = &s.stage[2];
    a->done = b->done = 1;
    a->n = b->n = 6;
    /* club 3 by points, 1 by wins, 2 by goal difference, 5 by goals, then 0 before 4 by number */
    int pa[] = {5, 5, 5, 6, 5, 5}, wa[] = {1, 2, 1, 0, 1, 1}, da[] = {0, -9, 1, 0, 0, 0}, ga[] = {3, 0, 0, 0, 3, 4};
    memcpy(a->points, pa, sizeof pa);
    memcpy(a->wins, wa, sizeof wa);
    memcpy(a->gd, da, sizeof da);
    memcpy(a->gf, ga, sizeof ga);
    b->points[4] = 4;
    season_bra_form_overall(&f, &s, 1, o);
    CHECK(!memcmp(o, (int[]){3, 1, 2, 5, 0, 4}, 6 * sizeof *o));
    season_bra_form_overall(&f, &s, 0, o);                  /* both stages: 4 is first */
    CHECK(!memcmp(o, (int[]){4, 3, 1, 2, 5, 0}, 6 * sizeof *o));
    season_bra_form_overall(&f, &s, 2, o);
    CHECK(!memcmp(o, (int[]){4, 0, 1, 2, 3, 5}, 6 * sizeof *o));
    /* a stage that is not complete, and a skipped one, do not count */
    c->points[0] = 50;
    season_bra_form_overall(&f, &s, 0, o);
    CHECK(o[0] == 4);
    c->done = 2;
    season_bra_form_overall(&f, &s, 5, o);
    CHECK(o[0] == 3);
    c->done = 1;
    season_bra_form_overall(&f, &s, 5, o);
    CHECK(o[0] == 0);
}

static void test_references(void) {
    /* groups of 3, 4 and 2 clubs of 9, then ties, then a stage that is skipped */
    BraForm f = form_of(9, 4);
    f.stage[0] = all_table();
    f.stage[0].groups = 3;
    f.stage[0].size[0] = 3, f.stage[0].size[1] = 4, f.stage[0].size[2] = 2;
    BraRef pair[] = {R(0, BRA_PLACE, 1, 0), R(0, BRA_PLACE, 2, 0)};
    f.stage[1] = ties_of(2, pair, 1, BRA_PAIR_LISTED, BRA_HOME_BETTER, 0);
    f.stage[2] = f.stage[3] = f.stage[1];
    BraSeason s;
    memset(&s, 0, sizeof s);
#define REF(st, what, a, b) season_bra_form_ref(&f, &s, R(st, what, a, b), NULL, 0)
    CHECK(REF(0, BRA_PLACE, 1, 0) == -1 && REF(0, BRA_GROUP, 0, 1) == -1 && REF(0, BRA_RANKED, 1, 1) == -1);
    CHECK(REF(0, BRA_LAST, 1, 0) == -1 && REF(1, BRA_WIN, 1, 0) == -1 && REF(BRA_ALL, BRA_PLACE, 1, 0) == -1);
    CHECK(REF(BRA_FIELD, BRA_PLACE, 1, 0) == 0 && REF(BRA_FIELD, BRA_PLACE, 9, 0) == 8);
    CHECK(REF(BRA_FIELD, BRA_PLACE, 10, 0) == -1 && REF(BRA_FIELD, BRA_PLACE, 0, 0) == -1);
    int g[BRA_CLUBS_MAX];
    CHECK(season_bra_form_group(&f, &s, 0, 0, g) <= 0);
    /* groups {8,0,3} {1,2,4,5} {6,7}: the list order is not the club order */
    int list[] = {8, 0, 3, 1, 2, 4, 5, 6, 7}, order[] = {4, 3, 7, 1, 8, 5, 0, 6, 2};
    played(&s.stage[0], 9, list, order);
    CHECK(REF(0, BRA_PLACE, 1, 0) == 4 && REF(0, BRA_PLACE, 9, 0) == 2 && REF(0, BRA_PLACE, 10, 0) == -1);
    CHECK(REF(0, BRA_LAST, 1, 0) == 2 && REF(0, BRA_LAST, 2, 0) == 6);
    CHECK(REF(0, BRA_GROUP, 0, 1) == 3 && REF(0, BRA_GROUP, 0, 3) == 0 && REF(0, BRA_GROUP, 0, 4) == -1);
    CHECK(REF(0, BRA_GROUP, 1, 2) == 1 && REF(0, BRA_GROUP, 1, 4) == 2);
    CHECK(REF(0, BRA_GROUP, 2, 1) == 7 && REF(0, BRA_GROUP, 2, 3) == -1 && REF(0, BRA_GROUP, 3, 1) == -1);
    /* placed 2nd: 8, 1, 6: the best is 1. Placed 3rd: 0 and 5 of two groups */
    CHECK(REF(0, BRA_RANKED, 1, 1) == 4 && REF(0, BRA_RANKED, 1, 2) == 3 && REF(0, BRA_RANKED, 1, 3) == 7);
    CHECK(REF(0, BRA_RANKED, 2, 1) == 1 && REF(0, BRA_RANKED, 2, 2) == 8 && REF(0, BRA_RANKED, 2, 3) == 6);
    CHECK(REF(0, BRA_RANKED, 3, 1) == 5 && REF(0, BRA_RANKED, 3, 2) == 0 && REF(0, BRA_RANKED, 3, 3) == -1);
    CHECK(season_bra_form_group(&f, &s, 0, 1, g) == 4 && !memcmp(g, (int[]){4, 1, 5, 2}, 4 * sizeof *g));
    CHECK(season_bra_form_group(&f, &s, 0, 2, g) == 2 && g[0] == 7 && g[1] == 6);
    /* all matches: the order of the points, then a knockout win moves club 3 (18 + 3) past 4 (20) */
    CHECK(REF(BRA_ALL, BRA_PLACE, 1, 0) == 4 && REF(BRA_ALL, BRA_LAST, 1, 0) == 2 && REF(BRA_ALL, BRA_LAST, 2, 0) == 6);
    decided(&s.stage[1], 1, (int[]){3, 4});
    CHECK(REF(1, BRA_WIN, 1, 0) == 3 && REF(1, BRA_LOSE, 1, 0) == 4 && REF(1, BRA_WIN, 2, 0) == -1);
    CHECK(REF(BRA_ALL, BRA_PLACE, 1, 0) == 3 && REF(BRA_ALL, BRA_PLACE, 2, 0) == 4);
    CHECK(season_bra_form_ref(&f, &s, R(BRA_ALL, BRA_NEXT, 0, 0), (int[]){4, 3}, 2) == 7);
    CHECK(season_bra_form_ref(&f, &s, R(BRA_ALL, BRA_NEXT, 0, 0), NULL, 0) == 3);
    /* a skipped stage has no club */
    s.stage[2].done = 2;
    CHECK(REF(2, BRA_WIN, 1, 0) == -1 && REF(2, BRA_LOSE, 1, 0) == -1);

    /* lists: next twice, the same club twice, a reference to a skipped stage */
    int c[BRA_CLUBS_MAX];
    BraRef four[] = {R(0, BRA_PLACE, 2, 0), R(1, BRA_LOSE, 1, 0), R(BRA_ALL, BRA_NEXT, 0, 0), R(BRA_ALL, BRA_NEXT, 0, 0)};
    f.stage[3] = ties_of(4, four, 1, BRA_PAIR_LISTED, BRA_HOME_BETTER, 0);
    CHECK(season_bra_form_clubs(&f, &s, 3, c) == 4 && !memcmp(c, (int[]){3, 4, 7, 1}, 4 * sizeof *c));
    /* the list of stage 3 stays the same after stage 3 is played */
    decided(&s.stage[3], 2, (int[]){1, 3, 7, 4});
    s.stage[3].points[2] = 90;
    CHECK(season_bra_form_clubs(&f, &s, 3, c) == 4 && !memcmp(c, (int[]){3, 4, 7, 1}, 4 * sizeof *c));
    f.stage[3].from[1] = R(1, BRA_WIN, 1, 0);               /* 3 again */
    CHECK(season_bra_form_clubs(&f, &s, 3, c) == -1);
    f.stage[3].from[1] = R(2, BRA_WIN, 1, 0);
    CHECK(season_bra_form_clubs(&f, &s, 3, c) == -1);
    CHECK(season_bra_form_clubs(&f, &s, 0, c) == 9 && c[0] == 0 && c[8] == 8);
#undef REF
    /* exempt clubs: A of @.9-12, B of @.1-8 and the first two of A */
    BraForm e = form_of(12, 2);
    e.stage[0] = e.stage[1] = all_table();
    e.stage[0].all = e.stage[1].all = 0;
    e.stage[0].from_count = 4, e.stage[1].from_count = 10;
    for (int k = 0; k < 4; k++)
        e.stage[0].from[k] = R(BRA_FIELD, BRA_PLACE, 9 + k, 0);
    for (int k = 0; k < 8; k++)
        e.stage[1].from[k] = R(BRA_FIELD, BRA_PLACE, 1 + k, 0);
    e.stage[1].from[8] = R(0, BRA_PLACE, 1, 0), e.stage[1].from[9] = R(0, BRA_PLACE, 2, 0);
    memset(&s, 0, sizeof s);
    CHECK(season_bra_form_clubs(&e, &s, 0, c) == 4 && c[0] == 8 && c[3] == 11);
    CHECK(season_bra_form_clubs(&e, &s, 1, c) == -1);
    played(&s.stage[0], 4, (int[]){8, 9, 10, 11}, (int[]){10, 8, 11, 9});
    CHECK(season_bra_form_clubs(&e, &s, 1, c) == 10 && c[0] == 0 && c[8] == 10 && c[9] == 8);
}

static void test_ties(void) {
    BraForm f = form_of(8, 3);
    f.stage[0] = all_table();
    BraRef from[] = {R(0, BRA_PLACE, 1, 0), R(0, BRA_PLACE, 4, 0), R(0, BRA_PLACE, 3, 0), R(0, BRA_PLACE, 2, 0)};
    BraSeason s;
    memset(&s, 0, sizeof s);
    int h[BRA_TIES_MAX], a[BRA_TIES_MAX], b[BRA_TIES_MAX], lots[] = {0, 1};
    f.stage[1] = ties_of(4, from, 1, BRA_PAIR_LISTED, BRA_HOME_BETTER, 1);
#define TIES() season_bra_form_ties(&f, &s, 1, lots, h, a, b)
#define IS(x, p, q) (x[0] == (p) && x[1] == (q))
    CHECK(TIES() == -1);
    /* the places are the clubs 6, 2, 5, 1 */
    played(&s.stage[0], 8, NULL, (int[]){6, 2, 5, 1, 0, 3, 4, 7});
    /* listed: 6 v 1, 5 v 2 (2 is the better ranked) */
    CHECK(TIES() == 2 && IS(h, 6, 2) && IS(a, 1, 5) && IS(b, 6, 2));
    f.stage[1].legs = 2;                                    /* the better at home in the second leg */
    CHECK(TIES() == 2 && IS(h, 1, 5) && IS(a, 6, 2) && IS(b, 6, 2));
    f.stage[1].home = BRA_HOME_SECOND;                      /* the second named at home in the second leg */
    CHECK(TIES() == 2 && IS(h, 6, 5) && IS(a, 1, 2) && IS(b, 6, 2));
    f.stage[1].home = BRA_HOME_FIRST;
    CHECK(TIES() == 2 && IS(h, 1, 2) && IS(a, 6, 5) && IS(b, 6, 2));
    f.stage[1].legs = 1;
    CHECK(TIES() == 2 && IS(h, 6, 5) && IS(a, 1, 2) && IS(b, 6, 2));
    f.stage[1].home = BRA_HOME_NEUTRAL;
    CHECK(TIES() == 2 && h[0] + a[0] == 7 && h[1] + a[1] == 7 && h[0] != a[0] && IS(b, 6, 2));
    /* a lot: the two bits give the two sides, in one leg and in two */
    f.stage[1].home = BRA_HOME_LOT;
    for (int legs = 1; legs <= 2; legs++) {
        int h0;
        f.stage[1].legs = (uint8_t)legs;
        lots[0] = 0;
        CHECK(TIES() == 2 && h[0] + a[0] == 7 && (h[0] == 6 || h[0] == 1) && IS(b, 6, 2));
        h0 = h[0];
        lots[0] = 1;
        CHECK(TIES() == 2 && h[0] + a[0] == 7 && a[0] == h0);
    }
    /* best: whatever the list order, 6 v 1 and 2 v 5 */
    f.stage[1].pair = BRA_PAIR_BEST;
    f.stage[1].home = BRA_HOME_BETTER;
    f.stage[1].legs = 1;
    CHECK(TIES() == 2 && IS(h, 6, 2) && IS(a, 1, 5) && IS(b, 6, 2));
    f.stage[1].legs = 2;
    CHECK(TIES() == 2 && IS(h, 1, 5) && IS(a, 6, 2) && IS(b, 6, 2));
    /* best with 'first' and 'second': the order of the list (6, 1, 5, 2), not of the pairing */
    f.stage[1].from[2] = R(0, BRA_PLACE, 3, 0), f.stage[1].from[3] = R(0, BRA_PLACE, 2, 0);
    f.stage[1].legs = 1;
    f.stage[1].home = BRA_HOME_FIRST;
    CHECK(TIES() == 2 && IS(h, 6, 5) && IS(a, 1, 2) && IS(b, 6, 2));
    f.stage[1].legs = 2;
    f.stage[1].home = BRA_HOME_SECOND;
    CHECK(TIES() == 2 && IS(h, 6, 5) && IS(a, 1, 2) && IS(b, 6, 2));
    /* rank of one table: its own order counts (bonus, level clubs), also against the points of its matches */
    f.stage[1] = ties_of(4, from, 1, BRA_PAIR_LISTED, BRA_HOME_BETTER, 1);
    s.stage[0].points[1] = 99;
    CHECK(TIES() == 2 && IS(h, 6, 2) && IS(a, 1, 5) && IS(b, 6, 2));
    f.stage[1].rank = 0;                                    /* all matches: 1 has the most points */
    CHECK(TIES() == 2 && IS(h, 1, 2) && IS(a, 6, 5) && IS(b, 1, 2));
    s.stage[0].points[1] = 14;
    /* four ties of the whole table */
    BraRef eight[8];
    for (int k = 0; k < 8; k++)
        eight[k] = R(0, BRA_PLACE, (3 * k) % 8 + 1, 0);
    f.stage[1] = ties_of(8, eight, 1, BRA_PAIR_BEST, BRA_HOME_BETTER, 1);
    CHECK(TIES() == 4 && !memcmp(h, (int[]){6, 2, 5, 1}, 4 * sizeof *h) && !memcmp(a, (int[]){7, 4, 3, 0}, 4 * sizeof *a));

    /* the final: rank * counts the semi-finals, rank A does not. 2 (18) wins 6 points, 6 (20) wins 3 */
    f.stage[1] = ties_of(4, from, 2, BRA_PAIR_LISTED, BRA_HOME_BETTER, 1);
    decided(&s.stage[1], 2, (int[]){6, 1, 2, 5});
    s.stage[1].points[2] = 6;
    BraRef win[] = {R(1, BRA_WIN, 1, 0), R(1, BRA_WIN, 2, 0)};
    f.stage[2] = ties_of(2, win, 2, BRA_PAIR_BEST, BRA_HOME_BETTER, 0);
    CHECK(season_bra_form_ties(&f, &s, 2, NULL, h, a, b) == 1 && b[0] == 2 && a[0] == 2 && h[0] == 6);
    f.stage[2].legs = 1;
    CHECK(season_bra_form_ties(&f, &s, 2, NULL, h, a, b) == 1 && b[0] == 2 && h[0] == 2 && a[0] == 6);
    f.stage[2].rank = 1;
    CHECK(season_bra_form_ties(&f, &s, 2, NULL, h, a, b) == 1 && b[0] == 6 && h[0] == 6);
    f.stage[2].rank = 3;                                    /* A+S */
    CHECK(season_bra_form_ties(&f, &s, 2, NULL, h, a, b) == 1 && b[0] == 2);
    s.stage[1].points[2] = 0;                               /* A+S: 6 (23) before 2 (18) */
    CHECK(season_bra_form_ties(&f, &s, 2, NULL, h, a, b) == 1 && b[0] == 6);
    s.stage[1].points[2] = 6;
    /* rank of the semi-finals alone, whatever the table */
    f.stage[2].rank = 2;
    s.stage[0].points[6] = 90;
    CHECK(season_bra_form_ties(&f, &s, 2, NULL, h, a, b) == 1 && b[0] == 2);
    s.stage[0].points[6] = 20;
    /* the better ranked is the same after the final */
    f.stage[2].rank = 0;
    decided(&s.stage[2], 1, (int[]){6, 2});
    CHECK(season_bra_form_ties(&f, &s, 2, NULL, h, a, b) == 1 && b[0] == 2);
    CHECK(season_bra_form_ties(&f, &s, 0, NULL, h, a, b) == -1);
#undef TIES
#undef IS
}

/* Two turns and a final that is not played when one club won both (the example of the row document). */
static void test_two_turns(void) {
    BraForm f = form_of(10, 3);
    f.stage[0] = f.stage[1] = all_table();
    BraRef from[] = {R(0, BRA_PLACE, 1, 0), R(1, BRA_PLACE, 1, 0)};
    f.stage[2] = ties_of(2, from, 2, BRA_PAIR_BEST, BRA_HOME_BETTER, 0);
    f.stage[2].when = 1;
    f.stage[2].when_a = from[0], f.stage[2].when_b = from[1];
    f.champion[0] = R(2, BRA_WIN, 1, 0), f.champion[1] = R(0, BRA_PLACE, 1, 0);
    f.champions = 2;
    f.down[0] = R(BRA_ALL, BRA_PLACE, 9, 0), f.down[1] = R(BRA_ALL, BRA_PLACE, 10, 0);
    f.downs = 2;
    BraSeason s;
    memset(&s, 0, sizeof s);
    CHECK(season_bra_form_next(&f, &s, -1) == 0);
    CHECK(season_bra_form_when(&f, &s, 0) == 1 && season_bra_form_when(&f, &s, 2) == -1);
    CHECK(season_bra_form_champion(&f, &s) == -1 && season_bra_form_runner_up(&f, &s) == -1);
    int t1[] = {3, 4, 5, 6, 7, 8, 9, 0, 1, 2}, t2[] = {4, 3, 5, 6, 7, 8, 9, 0, 1, 2};
    played(&s.stage[0], 10, NULL, t1);
    CHECK(season_bra_form_next(&f, &s, 0) == 1);
    CHECK(season_bra_form_champion(&f, &s) == -1 && season_bra_form_down(&f, &s, 0) == -1);

    /* two winners: the final is played, its winner is the champion */
    played(&s.stage[1], 10, NULL, t2);
    CHECK(season_bra_form_when(&f, &s, 2) == 1 && season_bra_form_next(&f, &s, 1) == 2 && s.stage[2].done == 0);
    CHECK(season_bra_form_champion(&f, &s) == -1);
    decided(&s.stage[2], 1, (int[]){4, 3});
    CHECK(season_bra_form_next(&f, &s, 2) == 3);
    CHECK(season_bra_form_champion(&f, &s) == 4 && season_bra_form_runner_up(&f, &s) == 3);
    CHECK(season_bra_form_down(&f, &s, 0) == 1 && season_bra_form_down(&f, &s, 1) == 2);
    CHECK(season_bra_form_down(&f, &s, 2) == -1 && season_bra_form_down(&f, &s, -1) == -1);

    /* one winner: the final is skipped, he is the champion and the 2nd of the table the runner-up */
    memset(&s.stage[2], 0, sizeof s.stage[2]);
    played(&s.stage[1], 10, NULL, t1);
    CHECK(season_bra_form_when(&f, &s, 2) == 0 && season_bra_form_next(&f, &s, 1) == 3 && s.stage[2].done == 2);
    CHECK(season_bra_form_champion(&f, &s) == 3 && season_bra_form_runner_up(&f, &s) == 4);
    CHECK(season_bra_form_ref(&f, &s, R(2, BRA_WIN, 1, 0), NULL, 0) == -1);
    CHECK(season_bra_form_down(&f, &s, 1) == 2);
    CHECK(season_bra_form_next(&f, &s, -1) == 3);           /* nothing left to play */
    f.champions = 1;
    CHECK(season_bra_form_champion(&f, &s) == -1 && season_bra_form_runner_up(&f, &s) == -1);

    /* '==': played only when they are the same club. A condition on a skipped stage has no club */
    f.stage[2].when = 2;
    s.stage[2].done = 0;
    CHECK(season_bra_form_when(&f, &s, 2) == 1);
    played(&s.stage[1], 10, NULL, t2);
    CHECK(season_bra_form_when(&f, &s, 2) == 0);
    s.stage[1].done = 2;
    CHECK(season_bra_form_when(&f, &s, 2) == -1);
    CHECK(season_bra_form_next(&f, &s, 1) == 2 && s.stage[2].done == 0);     /* not false, so not skipped */

    /* champions of a table: of all matches, of a group */
    memset(&s, 0, sizeof s);
    f = form_of(10, 2);
    f.stage[0] = f.stage[1] = all_table();
    f.champion[0] = R(BRA_ALL, BRA_PLACE, 1, 0);
    f.champions = 1;
    played(&s.stage[0], 10, NULL, t1);
    CHECK(season_bra_form_champion(&f, &s) == -1);          /* a stage is still to come */
    played(&s.stage[1], 10, NULL, t1);
    CHECK(season_bra_form_champion(&f, &s) == 3 && season_bra_form_runner_up(&f, &s) == 4);
    f.champion[0] = R(1, BRA_PLACE, 1, 0);
    played(&s.stage[1], 10, NULL, t2);
    CHECK(season_bra_form_champion(&f, &s) == 4 && season_bra_form_runner_up(&f, &s) == 3);
    f.stage[1].groups = 2;
    f.stage[1].size[0] = f.stage[1].size[1] = 5;            /* groups 0 to 4 and 5 to 9 */
    f.champion[0] = R(1, BRA_GROUP, 1, 1);
    CHECK(season_bra_form_champion(&f, &s) == 5 && season_bra_form_runner_up(&f, &s) == 6);
    /* down: next and last */
    f.downs = 3;
    f.down[0] = R(1, BRA_LAST, 1, 0), f.down[1] = R(0, BRA_LAST, 2, 0), f.down[2] = R(BRA_ALL, BRA_NEXT, 0, 0);
    CHECK(season_bra_form_down(&f, &s, 0) == 2 && season_bra_form_down(&f, &s, 1) == 1);
    CHECK(season_bra_form_down(&f, &s, 2) == 3);
    f.down[1] = R(BRA_ALL, BRA_NEXT, 0, 0);
    CHECK(season_bra_form_down(&f, &s, 1) == 3 && season_bra_form_down(&f, &s, 2) == 4);
}

static void test_extra(void) {
    BraForm f = form_of(10, 3);
    f.stage[0] = f.stage[1] = f.stage[2] = all_table();
    BraStage *g = &f.stage[2];
    g->all = 0;
    g->from_count = 4;
    for (int k = 0; k < 4; k++)
        g->from[k] = R(0, BRA_PLACE, k + 1, 0);
    BraSeason s;
    memset(&s, 0, sizeof s);
    int t1[] = {3, 4, 5, 6, 7, 8, 9, 0, 1, 2}, t2[] = {4, 2, 5, 6, 7, 8, 9, 0, 1, 3}, x[BRA_CLUBS_MAX + 1];
    played(&s.stage[0], 10, NULL, t1);
    played(&s.stage[1], 10, NULL, t2);
    x[10] = 77;
    season_bra_form_extra(&f, &s, 2, x);
    for (int c = 0; c < 10; c++)
        CHECK(x[c] == 0);
    g->carry = 1;
    season_bra_form_extra(&f, &s, 2, x);
    CHECK(x[3] == 20 && x[4] == 18 && x[5] == 16 && x[6] == 14 && x[7] == 0 && x[2] == 0);
    g->carry = 3;
    season_bra_form_extra(&f, &s, 2, x);
    CHECK(x[3] == 22 && x[4] == 38 && x[2] == 0);
    /* bonus: club 3 (2), club 4 (1), and club 2, which is not in the stage */
    g->bonus_count = 3;
    g->bonus[0].who = R(0, BRA_PLACE, 1, 0), g->bonus[0].points = 2;
    g->bonus[1].who = R(1, BRA_PLACE, 1, 0), g->bonus[1].points = 1;
    g->bonus[2].who = R(1, BRA_PLACE, 2, 0), g->bonus[2].points = 5;
    season_bra_form_extra(&f, &s, 2, x);
    CHECK(x[3] == 24 && x[4] == 39 && x[5] == 32 && x[2] == 0);
    g->carry = 0;
    season_bra_form_extra(&f, &s, 2, x);
    CHECK(x[3] == 2 && x[4] == 1 && x[5] == 0 && x[2] == 0);
    /* the same club twice: both count. A skipped stage carries nothing */
    g->bonus[1].who = g->bonus[0].who;
    season_bra_form_extra(&f, &s, 2, x);
    CHECK(x[3] == 3 && x[4] == 0);
    g->bonus_count = 0;
    g->carry = 3;
    s.stage[1].done = 2;
    season_bra_form_extra(&f, &s, 2, x);
    CHECK(x[3] == 20 && x[4] == 18);
    CHECK(x[10] == 77);
}

/* A round of ties of a later stage plays on Sundays, both legs, at least 3 days after its draw (fix-state-forms: a
 * Wednesday tie of a club in the Copa Libertadores went a week on with each of its rounds, past the season end). */
static void test_tie_days(void) {
    for (int w = 0; w < 7; w++) {
        int in = season_bra_form_tie_in(w);
        CHECK((w + in) % 7 == 6);                       /* the first leg on a Sunday */
        CHECK(in >= BRA_TIE_DRAW_DAYS && in < BRA_TIE_DRAW_DAYS + 7);
        CHECK((w + in + BRA_LEG_DAYS) % 7 == 6);        /* the second leg on a Sunday */
    }
}

/* F122: the Campeonato Carioca 2021 (row bra-479). P (@.12 to @.17), A (@.1 to @.11 and P.1), the semi-finals S of A.1
 * to A.4 and their final F, the Taça Rio T of A.5 to A.8 and its final TF. The real Taça Rio ran alongside the
 * semi-finals and the two finals on the same weekends (final 15 and 22 May 2021); one stage after the other put the final
 * in June, after the season end report. */
static BraForm carioca_2021(void) {
    BraForm f = form_of(17, 6);
    f.stage[0] = all_table();
    f.stage[0].all = 0;
    f.stage[0].from_count = 6;
    for (int k = 0; k < 6; k++)
        f.stage[0].from[k] = R(BRA_FIELD, BRA_PLACE, 12 + k, 0);
    f.stage[1] = all_table();
    f.stage[1].all = 0;
    f.stage[1].from_count = 12;
    for (int k = 0; k < 11; k++)
        f.stage[1].from[k] = R(BRA_FIELD, BRA_PLACE, 1 + k, 0);
    f.stage[1].from[11] = R(0, BRA_PLACE, 1, 0);
    BraRef s[] = {R(1, BRA_PLACE, 1, 0), R(1, BRA_PLACE, 4, 0), R(1, BRA_PLACE, 2, 0), R(1, BRA_PLACE, 3, 0)};
    BraRef t[] = {R(1, BRA_PLACE, 5, 0), R(1, BRA_PLACE, 8, 0), R(1, BRA_PLACE, 6, 0), R(1, BRA_PLACE, 7, 0)};
    BraRef sf[] = {R(2, BRA_WIN, 1, 0), R(2, BRA_WIN, 2, 0)}, tf[] = {R(4, BRA_WIN, 1, 0), R(4, BRA_WIN, 2, 0)};
    f.stage[2] = ties_of(4, s, 2, BRA_PAIR_LISTED, BRA_HOME_BETTER, 2);
    f.stage[3] = ties_of(2, sf, 2, BRA_PAIR_LISTED, BRA_HOME_BETTER, 2);
    f.stage[4] = ties_of(4, t, 2, BRA_PAIR_LISTED, BRA_HOME_BETTER, 2);
    f.stage[5] = ties_of(2, tf, 2, BRA_PAIR_LISTED, BRA_HOME_BETTER, 2);
    f.champion[0] = R(3, BRA_WIN, 1, 0);
    f.champions = 1;
    return f;
}

static void test_waves(void) {
    BraForm f = carioca_2021();
    BraLinks l;
    BraSeason s;
    int w[BRA_STAGES_MAX], n;
    season_bra_form_links(&f, &l);
    CHECK(l.needs[1] == 1 && l.needs[2] == 2 && l.needs[3] == 6 && l.needs[4] == 2 && l.needs[5] == 18);
    CHECK(l.apart[2] == (1 << 4 | 1 << 5) && l.apart[3] == (1 << 4 | 1 << 5));    /* S and F apart from T and TF */
    CHECK(!(l.apart[1] & 0x3e) && !(l.apart[2] >> 3 & 1));
    memset(&s, 0, sizeof s);
    int field[17];
    for (int k = 0; k < 17; k++)
        field[k] = k;
    played(&s.stage[0], 6, field + 11, (int[]){13, 11, 12, 14, 15, 16});
    CHECK(season_bra_form_wave(&f, &l, &s, 0, w) == 1 && w[0] == 1);
    int a[12] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 13};
    played(&s.stage[1], 12, a, a);
    n = season_bra_form_wave(&f, &l, &s, 0, w);
    CHECK(n == 2 && w[0] == 2 && w[1] == 4);                /* the semi-finals and the Taça Rio together */
    CHECK(season_bra_form_wave(&f, &l, &s, 1 << 2, w) == 1 && w[0] == 4);
    decided(&s.stage[2], 2, (int[]){0, 3, 2, 1});
    n = season_bra_form_wave(&f, &l, &s, 1 << 4, w);
    CHECK(n == 1 && w[0] == 3);                             /* the final while the Taça Rio is played */
    decided(&s.stage[4], 2, (int[]){7, 4, 5, 6});
    n = season_bra_form_wave(&f, &l, &s, 0, w);
    CHECK(n == 2 && w[0] == 3 && w[1] == 5);                /* the two finals together */
    decided(&s.stage[3], 1, (int[]){2, 0});
    decided(&s.stage[5], 1, (int[]){7, 5});
    CHECK(season_bra_form_wave(&f, &l, &s, 0, w) == 0 && season_bra_form_champion(&f, &s) == 2);

    /* Stages that can share a club keep the order of the row: a second turn B of every club after the ties of A, and
     * '*' (all matches so far) needs every stage before it */
    f = form_of(8, 4);
    f.stage[0] = f.stage[2] = all_table();
    BraRef g[] = {R(0, BRA_PLACE, 1, 0), R(0, BRA_PLACE, 2, 0)}, h[] = {R(1, BRA_WIN, 1, 0), R(2, BRA_PLACE, 1, 0)};
    f.stage[1] = ties_of(2, g, 1, BRA_PAIR_LISTED, BRA_HOME_BETTER, 1);
    f.stage[3] = ties_of(2, h, 2, BRA_PAIR_LISTED, BRA_HOME_BETTER, 0);
    season_bra_form_links(&f, &l);
    CHECK(l.needs[2] == 0 && l.needs[3] == 7 && !l.apart[1] && !l.apart[2]);
    memset(&s, 0, sizeof s);
    played(&s.stage[0], 8, NULL, field);
    CHECK(season_bra_form_wave(&f, &l, &s, 0, w) == 1 && w[0] == 1);
    decided(&s.stage[1], 1, (int[]){1, 0});
    CHECK(season_bra_form_wave(&f, &l, &s, 0, w) == 1 && w[0] == 2);
    played(&s.stage[2], 8, NULL, field);
    CHECK(season_bra_form_wave(&f, &l, &s, 0, w) == 1 && w[0] == 3);

    /* apart through groups, through the ties of a stage that takes in its clubs by pairs, and of the field */
    f = form_of(16, 5);
    f.stage[0] = all_table();
    f.stage[0].groups = 2;
    f.stage[0].size[0] = f.stage[0].size[1] = 8;
    BraRef c[] = {R(0, BRA_GROUP, 0, 1), R(0, BRA_GROUP, 1, 2), R(0, BRA_GROUP, 1, 1), R(0, BRA_GROUP, 0, 2)};
    BraRef d[] = {R(0, BRA_GROUP, 0, 3), R(0, BRA_GROUP, 1, 4), R(0, BRA_RANKED, 2, 1), R(0, BRA_GROUP, 0, 4)};
    BraRef e[] = {R(1, BRA_LOSE, 1, 0), R(1, BRA_LOSE, 2, 0)}, x[] = {R(1, BRA_WIN, 1, 0), R(BRA_FIELD, BRA_PLACE, 3, 0)};
    f.stage[1] = ties_of(4, c, 1, BRA_PAIR_LISTED, BRA_HOME_BETTER, 1);
    f.stage[2] = ties_of(4, d, 1, BRA_PAIR_LISTED, BRA_HOME_BETTER, 1);
    f.stage[3] = ties_of(2, e, 1, BRA_PAIR_LISTED, BRA_HOME_BETTER, 1);
    f.stage[4] = ties_of(2, x, 1, BRA_PAIR_LISTED, BRA_HOME_BETTER, 1);
    season_bra_form_links(&f, &l);
    CHECK(!(l.apart[1] >> 2 & 1) && !(l.apart[3] >> 2 & 1));  /* A.r2.1 can be A.b2 */
    CHECK(!(l.apart[4] >> 3 & 1) && !(l.apart[4] >> 2 & 1));  /* @.3 can be any club of A */
    f.stage[2].from[2] = R(0, BRA_GROUP, 1, 3);
    season_bra_form_links(&f, &l);
    CHECK(l.apart[1] >> 2 & 1);                             /* places 1 and 2 of the groups, and 3 and 4 */
    CHECK(l.apart[3] >> 2 & 1 && !(l.apart[3] >> 1 & 1));    /* the losers of 1 by their tie */
}

/* Named groups (0.8.3): the keys, the meeting of names and the deal. */
static void test_named(void) {
    char k[64];
    season_bra_form_name_key("Rio Branco FC (AC)", k, sizeof k);
    CHECK(!strcmp(k, "rio branco"));
    season_bra_form_name_key("S\xe3o Raimundo EC", k, sizeof k);
    CHECK(!strcmp(k, "sao raimundo"));
    season_bra_form_name_key("Associa\xe7\xe3o Atl\xe9tica Ponte Preta", k, sizeof k);
    CHECK(!strcmp(k, "ponte preta"));
    CHECK(season_bra_form_name_meets("nacional", "nacional") == 2);
    CHECK(season_bra_form_name_meets("nacional", "nacional fast") == 1);
    CHECK(season_bra_form_name_meets("fast", "nacional fast") == 1);
    CHECK(season_bra_form_name_meets("fast nacional", "nacional fast") == 0);
    CHECK(season_bra_form_name_meets("", "nacional") == 0);

    BraStage s;
    memset(&s, 0, sizeof s);
    s.kind = BRA_TABLE, s.all = 1, s.groups = 2, s.size[0] = 3, s.size[1] = 3;
    char keys[6][64] = {"a1", "nacional fast", "c3", "nacional", "e5", "f6"};
    int g[6];
    season_bra_form_deal(&s, 6, (const char (*)[64])keys, g);        /* no names: a b b a a b, the deal of 0.7.4 */
    CHECK(g[0] == 0 && g[1] == 1 && g[2] == 1 && g[3] == 0 && g[4] == 0 && g[5] == 1);
    s.named = "nacional;f6|a1";
    season_bra_form_deal(&s, 6, (const char (*)[64])keys, g);
    /* the same key first (club 3, not club 1, takes "nacional"), then the others over the free places */
    CHECK(g[3] == 0 && g[5] == 0 && g[0] == 1);
    CHECK(g[1] == 0 && g[2] == 1 && g[4] == 1);
    s.named = "fast|c3;e5;f6;a1";           /* more names than places: group b takes three of them */
    season_bra_form_deal(&s, 6, (const char (*)[64])keys, g);
    CHECK(g[1] == 0 && g[2] == 1 && g[4] == 1 && g[5] == 1 && g[0] == 0 && g[3] == 0);
}

int main(void) {
    test_named();
    test_waves();
    test_tie_days();
    test_overall();
    test_references();
    test_ties();
    test_two_turns();
    test_extra();
    test_fixtures();
    printf("season_bra_form: %d checks, %d failures\n", checks, failures);
    return failures != 0;
}

/* The Serie C promotion play-offs (season_ita_c_plan.h; 0.7.4 slice 10, items P13 to P15). */
#include "season_ita_c_plan.h"

#include <stdio.h>
#include <string.h>

static int fails;

static void check(int got, int want, const char *what)
{
    if (got != want) {
        printf("FAIL %s: %d, want %d\n", what, got, want);
        fails++;
    }
}

/* A table of n clubs whose points fall by 3 a place from top, plus bonus for group g (so group A > B > C at a place). */
static ItaCGroup table(int n, int top, int first_down)
{
    ItaCGroup g;
    memset(&g, 0, sizeof g);
    g.clubs = n, g.first_down = first_down;
    for (int i = 0; i < n; i++) g.points[i] = top - 3 * i, g.gd[i] = 20 - 2 * i, g.gf[i] = 40 - i;
    return g;
}

/* A fixed "draw": always the first club left. */
static int first(int n, void *ctx)
{
    (void)n, (void)ctx;
    return 0;
}

static const char *T2013 = "2nd to 9th: quarter-finals one leg (2v9, 3v8, 4v7, 5v6) with extra time and penalties, then "
                           "semi-finals and final over two legs; winner promoted to Serie B";
static const char *T2014 = "2nd and 3rd of each group + two best 4th: preliminary round one leg, semi-finals and final two legs";
static const char *T2016 = "28 clubs: 2nd to 10th of each group + Coppa Italia Lega Pro winner; three phases";
static const char *T2017 = "28 clubs: 4th-10th in group play-offs, 2nd, 3rd of each group and the Coppa Italia Serie C winner "
                           "straight to the national phase";

/* The sides of round r when every tie of round r - 1 was won by its first side (pair[t][0]) and the new clubs are the
 * round's list slots. */
static int sides(const ItaCPlan *p, int r, const int prev[][2], const ItaCSide *ps, int pk, ItaCSide *s)
{
    int n = 0;
    for (int t = 0; t < pk; t++) s[n].entrant = ps[prev[t][0]].entrant, s[n++].tie = t;
    for (int i = 0; i < p->round[r].add; i++) s[n].entrant = p->round[r].from + i, s[n++].tie = -1;
    return n;
}

int main(void)
{
    ItaCCupClub none = {-1, 0};

    /* Forms by season and text. */
    check(ita_c_form(2012, T2013), ITA_C_NONE, "2012/13: the class's play-off");
    check(ita_c_form(2013, T2013), ITA_C_GROUP8, "2013/14 GROUP8");
    check(ita_c_form(2013, "2nd to 5th"), ITA_C_NONE, "2013/14 with another text");
    check(ita_c_form(2014, T2014), ITA_C_CROSS8, "2014/15 CROSS8");
    check(ita_c_form(2015, T2014), ITA_C_CROSS8, "2015/16 CROSS8");
    check(ita_c_form(2016, T2016), ITA_C_NAT16, "2016/17 NAT16");
    check(ita_c_form(2017, T2017), ITA_C_NAT, "2017/18 NAT");
    check(ita_c_form(2027, T2017), ITA_C_NAT, "2027/28 NAT");

    /* P13: 2013/14, one group of 16: 2nd to 9th. */
    {
        ItaCGroup g = table(16, 70, 17);
        ItaCPlan p;
        check(ita_c_plan(2013, T2013, &g, 1, none, none, &p), 1, "2013 held");
        check(p.n, 8, "2013 clubs");
        check(p.rounds, 3, "2013 rounds");
        check(p.e[0].place * 10 + p.e[7].place, 29, "2013 places 2 and 9");
        check(p.round[0].legs * 10 + p.round[0].level, 10, "2013 quarter-finals one match, penalties");
        check(p.round[1].legs * 10 + p.round[2].legs, 22, "2013 semi-finals and final two legs");
        ItaCSide s[8];
        int pair[4][2], thr[4];
        for (int i = 0; i < 8; i++) s[i].entrant = i, s[i].tie = -1;
        check(ita_c_pairs(&p, 0, s, 8, first, NULL, pair, thr), 4, "2013 r0 ties");
        check(p.e[s[pair[0][0]].entrant].place * 10 + p.e[s[pair[0][1]].entrant].place, 29, "2013 2nd at home v 9th");
        check(p.e[s[pair[3][0]].entrant].place * 10 + p.e[s[pair[3][1]].entrant].place, 56, "2013 5th v 6th");
        ItaCSide s1[4];
        int n1 = sides(&p, 1, pair, s, 4, s1), pair1[2][2];
        check(ita_c_pairs(&p, 1, s1, n1, first, NULL, pair1, thr), 2, "2013 semi-finals");
        /* winners 2, 3, 4, 5: 2v9/5v6 winners meet, the 5th at home first, the 2nd at home second. */
        check(p.e[s1[pair1[0][0]].entrant].place * 10 + p.e[s1[pair1[0][1]].entrant].place, 52, "2013 sf 5th v 2nd");
        check(p.e[s1[pair1[1][0]].entrant].place * 10 + p.e[s1[pair1[1][1]].entrant].place, 43, "2013 sf 4th v 3rd");
        check(p.up, 1, "2013 one up");
    }

    /* P14: 2014/15, three groups of 20: ranking 2nds, 3rds, best two 4ths. */
    {
        ItaCGroup g[3] = {table(20, 80, 16), table(20, 79, 16), table(20, 78, 16)};
        g[2].points[3] = 90;     /* C's 4th has more points than A's: C 4th and A 4th go, not B 4th */
        g[1].points[3] = 10;
        ItaCPlan p;
        check(ita_c_plan(2014, T2014, g, 3, none, none, &p), 1, "2014 held");
        check(p.n, 8, "2014 clubs");
        check(p.e[0].group * 10 + p.e[0].place, 2, "2014 seed 1: A 2nd");
        check(p.e[6].group * 10 + p.e[6].place, 24, "2014 seed 7: C 4th");
        check(p.e[7].group * 10 + p.e[7].place, 4, "2014 seed 8: A 4th");
        ItaCSide s[8];
        int pair[4][2], thr[4];
        for (int i = 0; i < 8; i++) s[i].entrant = i, s[i].tie = -1;
        ita_c_pairs(&p, 0, s, 8, first, NULL, pair, thr);
        check(pair[0][0] * 10 + pair[0][1], 7, "2014 seed 1 at home v seed 8");
        check(pair[3][0] * 10 + pair[3][1], 34, "2014 seed 4 v seed 5");
    }

    /* The cup's semi-finals and final (real dates): the draw after the semi-finals, the final after the draw, all over by 8
     * May, when the groups end. */
    for (int y = 2015; y < 2028; y++) {
        ItaCCupDates d = {0};
        int ok = ita_c_cup_dates(y, &d);
        check(ok, y >= 2016, "cup dates");
        if (!ok) continue;
        static const int before[6] = {0, 0, 31, 59, 90, 120};
        int semi = before[d.semi_month] + d.semi_day, draw = before[d.draw_month] + d.draw_day, fin = before[d.month] + d.day;
        check(draw - semi - d.semi_gap, 3, "the draw 3 days after the semi-finals");
        check(fin - draw >= 2, 1, "the final after its draw");
        check(fin + d.gap <= before[5] + 8, 1, "cup final over by 8 May");
        if (y == 2018) check(d.day * 10000 + d.month * 100 + d.gap, 240414, "2018/19: 24 April and 8 May");
        if (y == 2025) check(d.day * 10000 + d.month * 100 + d.gap, 180314, "2025/26: 18 March and 1 April");
        if (y == 2025) check(d.semi_day * 10000 + d.semi_month * 100 + d.semi_gap, 140114, "2025/26: 14 and 28 January");
    }

    /* P15: 2017/18, 28 clubs, cup winner 7th of group B. */
    {
        ItaCGroup g[3] = {table(20, 80, 16), table(20, 79, 16), table(19, 78, 16)};
        ItaCCupClub cw = {1, 7};
        ItaCPlan p;
        check(ita_c_plan(2017, T2017, g, 3, cw, none, &p), 1, "2017 held");
        check(p.n, 28, "2017 clubs");
        check(p.rounds, 6, "2017 rounds");
        check(p.round[0].add * 100 + p.round[1].add * 10 + p.round[2].add, 1834, "2017 adds 18, 3, 4");
        check(p.round[3].add, 3, "2017 the 2nd in round 4");
        check(p.round[5].legs * 10 + p.round[5].home, 12, "2017 final one match, neutral");
        /* Group B's phase: 4, 5, 6, 8, 9, 10, 11 (the cup's 7th out, the 11th in). */
        int bp[7], k = 0;
        for (int i = 0; i < p.n; i++)
            if (p.e[i].kind == ITA_C_KIND_GROUP && p.e[i].group == 1) bp[k++] = p.e[i].place;
        check(k, 7, "2017 group B phase clubs");
        int has11 = 0, has7 = 0;
        for (int i = 0; i < k; i++) has11 |= bp[i] == 11, has7 |= bp[i] == 7;
        check(has11 * 10 + has7, 10, "2017 group B: the 11th in, the 7th out");
        int cup = -1;
        for (int i = 0; i < p.n; i++)
            if (p.e[i].kind == ITA_C_KIND_CUP) cup = i;
        check(cup >= 0 ? p.e[cup].group * 10 + p.e[cup].place : -1, 17, "2017 cup club B 7th");
        /* Round 0 of group A: 5v10, 6v9, 7v8, the higher place at home and through. */
        ItaCSide s[18];
        int pair[9][2], thr[9];
        for (int i = 0; i < 18; i++) s[i].entrant = i, s[i].tie = -1;
        check(ita_c_pairs(&p, 0, s, 18, first, NULL, pair, thr), 9, "2017 group round 1");
        check(p.e[pair[0][0]].group * 100 + p.e[pair[0][0]].place * 10 + p.e[pair[0][1]].place % 10, 50,
              "2017 A 5th v 10th");
        check(thr[0], 0, "2017 the 5th through on a level score");
        /* Round 1: winners 5, 6, 7 of A and the 4th: 4th v 7th, 5th v 6th. */
        ItaCSide s1[12];
        int n1 = sides(&p, 1, pair, s, 9, s1), pair1[6][2];
        check(ita_c_pairs(&p, 1, s1, n1, first, NULL, pair1, thr), 6, "2017 group round 2");
        check(p.e[s1[pair1[0][0]].entrant].place * 10 + p.e[s1[pair1[0][1]].entrant].place, 47, "2017 A 4th v 7th");
        /* Round 2: seeds the 3rds, the cup club and the best winner (A 4th); seeds at home second. */
        ItaCSide s2[10];
        int n2 = sides(&p, 2, pair1, s1, 6, s2), pair2[5][2];
        check(ita_c_pairs(&p, 2, s2, n2, first, NULL, pair2, thr), 5, "2017 national round 1");
        int seeds_home2 = 0;
        for (int t = 0; t < 5; t++) {
            const ItaCEntrant *e = &p.e[s2[pair2[t][1]].entrant];
            seeds_home2 += e->kind == ITA_C_KIND_THIRD || e->kind == ITA_C_KIND_CUP ||
                           (e->kind == ITA_C_KIND_GROUP && e->group == 0 && e->place == 4);
            check(thr[t], 1, "2017 the seed through on a level aggregate");
        }
        check(seeds_home2, 5, "2017 the five seeds at home in the second leg");
    }

    /* Cup winner 2nd and runner-up 1st: 2017/18 the best 4th (A), 2018/19 on the 4th of the winner's group (C). */
    {
        ItaCGroup g[3] = {table(20, 80, 16), table(20, 79, 16), table(20, 78, 16)};
        ItaCCupClub cw = {2, 2}, ru = {0, 1};
        ItaCPlan p;
        ita_c_plan(2017, T2017, g, 3, cw, ru, &p);
        int cup = -1;
        for (int i = 0; i < p.n; i++)
            if (p.e[i].kind == ITA_C_KIND_CUP) cup = i;
        check(cup >= 0 ? p.e[cup].group * 10 + p.e[cup].place : -1, 4, "2017 cup slot: the best 4th, A");
        for (int y = 2018; y < 2028; y++) {
            ita_c_plan(y, T2017, g, 3, cw, ru, &p);
            cup = -1;
            for (int i = 0; i < p.n; i++)
                if (p.e[i].kind == ITA_C_KIND_CUP) cup = i;
            check(cup >= 0 ? p.e[cup].group * 10 + p.e[cup].place : -1, 24, "cup slot: C 4th");
        }
        /* No cup (2020/21): the best 4th, and the 11th of its group in the group phase. */
        ita_c_plan(2020, T2017, g, 3, none, none, &p);
        int has11 = -1;
        cup = -1;
        for (int i = 0; i < p.n; i++) {
            if (p.e[i].kind == ITA_C_KIND_CUP) cup = i;
            if (p.e[i].place == 11) has11 = p.e[i].group;
        }
        check(cup >= 0 ? p.e[cup].group * 10 + p.e[cup].place : -1, 4, "2020 no cup: the best 4th, A");
        check(has11, 0, "2020 no cup: A's 11th");
    }

    /* 2018/19: no final, two up; 2019/20 one-match national rounds; 2020/21 two-leg final. */
    {
        ItaCGroup g[3] = {table(20, 80, 18), table(20, 79, 18), table(19, 78, 18)};
        ItaCPlan p;
        ita_c_plan(2018, T2017, g, 3, none, none, &p);
        check(p.rounds * 10 + p.up, 52, "2018 five rounds, two up");
        check(p.intergroup, 1, "2018 the play-out between groups");
        ita_c_plan(2019, T2017, g, 3, none, none, &p);
        check(p.round[2].legs * 10 + p.round[5].legs, 11, "2019 one match");
        ita_c_plan(2020, T2017, g, 3, none, none, &p);
        check(p.round[5].legs * 10 + p.intergroup, 20, "2020 final two legs");
    }

    /* The national phase, the cup's club (B 9th, a seed, at home second) v a better place: in 2018/19 the better place
     * goes through on a level aggregate, in the other seasons the seed. */
    for (int y = 2017; y < 2024; y++) {
        if (y == 2019) continue;
        ItaCGroup g[3] = {table(20, 80, 18), table(20, 79, 18), table(20, 78, 18)};
        ItaCCupClub cw = {1, 9};
        ItaCPlan p;
        check(ita_c_plan(y, T2017, g, 3, cw, none, &p), 1, "cup club plan");
        ItaCSide s[18], s1[12], s2[10];
        int pair[9][2], pair1[6][2], pair2[5][2], thr[9], cup_thr = -1, others = 0;
        for (int i = 0; i < 18; i++) s[i].entrant = i, s[i].tie = -1;
        ita_c_pairs(&p, 0, s, 18, first, NULL, pair, thr);
        ita_c_pairs(&p, 1, s1, sides(&p, 1, pair, s, 9, s1), first, NULL, pair1, thr);
        ita_c_pairs(&p, 2, s2, sides(&p, 2, pair1, s1, 6, s2), first, NULL, pair2, thr);
        for (int t = 0; t < 5; t++) {
            if (p.e[s2[pair2[t][1]].entrant].kind == ITA_C_KIND_CUP) cup_thr = thr[t];
            else others += thr[t];
        }
        check(cup_thr, y == 2018 ? 0 : 1, "cup club level");
        check(others, 4, "the other seeds through");
        check(p.round[3].level, y == 2018 ? ITA_C_LEVEL_RANK : ITA_C_LEVEL_HIGH, "second national round level");
    }

    /* 2016/17: 3rd to 10th, the fixed ties of round 2. */
    {
        ItaCGroup g[3] = {table(20, 80, 16), table(20, 79, 16), table(20, 78, 16)};
        ItaCCupClub cw = {0, 12};
        ItaCPlan p;
        check(ita_c_plan(2016, T2016, g, 3, cw, none, &p), 1, "2016 held");
        check(p.n * 10 + p.rounds, 285, "2016 28 clubs, 5 rounds");
        ItaCSide s[24];
        int pair[12][2], thr[12];
        for (int i = 0; i < 24; i++) s[i].entrant = i, s[i].tie = -1;
        check(ita_c_pairs(&p, 0, s, 24, first, NULL, pair, thr), 12, "2016 round 1");
        ItaCSide s1[16];
        int n1 = sides(&p, 1, pair, s, 12, s1), pair1[8][2];
        check(ita_c_pairs(&p, 1, s1, n1, first, NULL, pair1, thr), 8, "2016 round 2");
        /* Tie 0: 2nd A (home second) v the winner of C 5th v 8th (C 5th). */
        const ItaCEntrant *h = &p.e[s1[pair1[0][1]].entrant], *a = &p.e[s1[pair1[0][0]].entrant];
        check(h->group * 10 + h->place, 2, "2016 2nd A at home second");
        check(a->group * 10 + a->place, 25, "2016 v C 5th");
    }

    /* 2016/17: a cup winner in 3rd place enters round 2 itself; its group phase takes the 4th to the 11th. */
    {
        ItaCGroup g[3] = {table(20, 80, 16), table(20, 79, 16), table(20, 78, 16)};
        ItaCCupClub cw = {1, 3}, ru = {0, 5};
        ItaCPlan p;
        check(ita_c_plan(2016, T2016, g, 3, cw, ru, &p), 1, "2016 cup 3rd held");
        int cup = -1, b11 = 0, b3 = 0;
        for (int i = 0; i < p.n; i++) {
            if (p.e[i].kind == ITA_C_KIND_CUP) cup = i;
            if (p.e[i].kind == ITA_C_KIND_GROUP && p.e[i].group == 1) b11 |= p.e[i].place == 11, b3 |= p.e[i].place == 3;
        }
        check(cup >= 0 ? p.e[cup].group * 10 + p.e[cup].place : -1, 13, "2016 cup club B 3rd");
        check(b11 * 10 + b3, 10, "2016 group B phase 4th to 11th");
    }

    if (!fails) printf("PASS season_ita_c_plan\n");
    return fails ? 1 : 0;
}

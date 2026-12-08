/* The finals series and title play-offs of 0.7.4 slice 19: season_finals_plan.c. The worked checks are real seasons
 * (their pages are in the comments of the rules rows and of season_aus_finals.c, season_kor_stages.c and
 * season_jap_title.c). */
#include "season_finals_plan.h"

#include <stdio.h>
#include <string.h>

static int failed;

static void same(const char *what, int got, int want)
{
    if (got == want) return;
    fprintf(stderr, "FAIL %s: got %d, want %d\n", what, got, want);
    failed = 1;
}

/* Tie t of plan p is the list home v away with the results so far. */
static void tie(const char *what, const FinPlan *p, int t, const int *win, const int *lose, int home, int away,
                int legs)
{
    int out[2] = {-9, -9};
    char at[128];
    snprintf(at, sizeof at, "%s, tie %d listed", what, t);
    same(at, fin_tie_list(p, t, win, lose, out), 1);
    snprintf(at, sizeof at, "%s, tie %d first home", what, t);
    same(at, out[0], home);
    snprintf(at, sizeof at, "%s, tie %d away", what, t);
    same(at, out[1], away);
    snprintf(at, sizeof at, "%s, tie %d legs", what, t);
    same(at, p->tie[t].legs, legs);
}

int main(void)
{
    FinPlan p;
    int win[FIN_TIES_MAX], lose[FIN_TIES_MAX];

    /* NSL 2001/02: Perth 0, Newcastle 1, Olympic 2, Brisbane 3, South Melbourne 4, Melbourne Knights 5. Olympic won the
     * grand final at Perth. */
    same("nsl 2001/02 form", fin_plan_aus("top six to a finals series (elimination finals, semi-finals, preliminary "
                                          "final, grand final)", 2001, &p), 1);
    same("nsl 2001/02 ties", p.n, 6);
    memset(win, -1, sizeof win);
    memset(lose, -1, sizeof lose);
    same("nsl 2001/02 batch 1", fin_batch_end(&p, 0), 3);
    tie("nsl 2001/02", &p, 0, win, lose, 0, 1, 2);     /* the 1st has the first leg of the major semi-final */
    tie("nsl 2001/02", &p, 1, win, lose, 5, 2, 2);     /* the worse place has the first leg */
    tie("nsl 2001/02", &p, 2, win, lose, 4, 3, 2);
    win[0] = 0, lose[0] = 1, win[1] = 2, lose[1] = 5, win[2] = 4, lose[2] = 3;
    same("nsl 2001/02 batch 2", fin_batch_end(&p, 3), 4);
    tie("nsl 2001/02", &p, 3, win, lose, 2, 4, 1);     /* minor semi-final at Olympic */
    win[3] = 2, lose[3] = 4;
    tie("nsl 2001/02", &p, 4, win, lose, 1, 2, 1);     /* preliminary final at Newcastle */
    win[4] = 2, lose[4] = 1;
    tie("nsl 2001/02", &p, 5, win, lose, 0, 2, 1);     /* grand final at Perth */

    /* NSL 2002/03 keeps the class's series of six. */
    same("nsl 2002/03 class", fin_plan_aus("top six play a home-and-away championship series; top two meet in the "
                                           "grand final", 2002, &p), 0);
    same("unknown", fin_plan_aus("unknown", 2027, &p), 0);

    /* NSL 2003/04: Perth 0, Parramatta 1, Adelaide 2, Marconi 3, South Melbourne 4, Brisbane 5 (the page of the
     * season): legs at Parramatta then Perth, at Adelaide then Brisbane, at Marconi then South Melbourne; one match in
     * the minor semi-final (at Adelaide), the preliminary final at Perth, the grand final at Parramatta. */
    same("nsl 2003/04 form", fin_plan_aus("top six to a finals series (elimination finals and major semi-final of two "
                                          "legs, minor semi-final of one match, preliminary final, grand final)", 2003,
                                          &p), 1);
    memset(win, -1, sizeof win);
    memset(lose, -1, sizeof lose);
    tie("nsl 2003/04", &p, 0, win, lose, 1, 0, 2);
    tie("nsl 2003/04", &p, 1, win, lose, 2, 5, 2);
    tie("nsl 2003/04", &p, 2, win, lose, 3, 4, 2);
    win[0] = 1, lose[0] = 0, win[1] = 2, lose[1] = 5, win[2] = 4, lose[2] = 3;
    tie("nsl 2003/04", &p, 3, win, lose, 2, 4, 1);
    win[3] = 2, lose[3] = 4;
    tie("nsl 2003/04", &p, 4, win, lose, 0, 2, 1);
    win[4] = 0, lose[4] = 2;
    tie("nsl 2003/04", &p, 5, win, lose, 1, 0, 1);

    /* A-League 2005/06 to 2008/09: the Page system of four. */
    same("a-league page", fin_plan_aus("top four, page play-off system, grand final", 2005, &p), 1);
    same("a-league page clubs", p.clubs, 4);
    memset(win, -1, sizeof win);
    memset(lose, -1, sizeof lose);
    same("a-league page batch", fin_batch_end(&p, 0), 2);
    tie("a-league page 2005/06", &p, 0, win, lose, 0, 1, 2);   /* first leg at Adelaide, the 1st */
    tie("a-league page 2005/06", &p, 1, win, lose, 3, 2, 2);   /* first leg at Newcastle, the 4th */
    /* 2005/06: Sydney (1) beat Adelaide (0), Central Coast (2) beat Newcastle (3), Central Coast won at Adelaide,
     * Sydney won the grand final at home. */
    win[0] = 1, lose[0] = 0, win[1] = 2, lose[1] = 3;
    tie("a-league page", &p, 2, win, lose, 0, 2, 1);
    win[2] = 2, lose[2] = 0;
    tie("a-league page", &p, 3, win, lose, 1, 2, 1);

    /* 2006/07 and 2008/09: the better place has both second legs; 2007/08: first legs at Newcastle (2nd) and Sydney
     * (3rd). */
    memset(win, -1, sizeof win);
    memset(lose, -1, sizeof lose);
    for (int y = 2006; y <= 2008; y++) {
        fin_plan_aus("top four, page play-off system, grand final", y, &p);
        tie("a-league page 2006 to 2008", &p, 0, win, lose, 1, 0, 2);
        tie("a-league page 2006 to 2008", &p, 1, win, lose, y == 2007 ? 2 : 3, y == 2007 ? 3 : 2, 2);
        /* Issue 192: the 2007/08 grand final at the Sydney Football Stadium, a neutral ground. */
        same("a-league page grand final ground", p.tie[3].host, y == 2007 ? FIN_NEUTRAL : FIN_HOST_A);
    }

    /* A-League 2009/10 to 2011/12: the double chance of six with one-match elimination finals. */
    same("a-league double", fin_plan_aus("top six, four weeks, double chance, grand final", 2009, &p), 1);
    same("a-league double ties", p.n, 6);
    same("a-league double elimination legs", p.tie[1].legs, 1);

    /* A-League 2012/13 to 2020/21 ("no double chance" holds "double chance"). */
    same("a-league top six", fin_plan_aus("top six, three weeks, no double chance, grand final", 2012, &p), 1);
    same("a-league top six ties", p.n, 5);
    same("a-league top six semi legs", p.tie[2].legs, 1);

    /* A-League 2021/22: Melbourne City 0, Melbourne Victory 1, Western United 2, Adelaide 3, Central Coast 4,
     * Wellington 5. Western United won the grand final at City. */
    same("a-league 2021/22", fin_plan_aus("top six; 3rd to 6th play single-leg elimination finals; two-legged "
                                          "semi-finals; grand final", 2021, &p), 1);
    memset(win, -1, sizeof win);
    memset(lose, -1, sizeof lose);
    same("a-league 2021/22 batch 1", fin_batch_end(&p, 0), 2);
    tie("a-league 2021/22", &p, 0, win, lose, 2, 5, 1);
    tie("a-league 2021/22", &p, 1, win, lose, 3, 4, 1);
    win[0] = 2, lose[0] = 5, win[1] = 3, lose[1] = 4;
    same("a-league 2021/22 batch 2", fin_batch_end(&p, 2), 4);
    tie("a-league 2021/22", &p, 2, win, lose, 3, 0, 2);   /* the 1st v the worse placed winner, second leg at City */
    tie("a-league 2021/22", &p, 3, win, lose, 2, 1, 2);
    win[2] = 0, lose[2] = 3, win[3] = 2, lose[3] = 1;
    tie("a-league 2021/22", &p, 4, win, lose, 0, 2, 1);

    same("a-league 2021/22 final ground", p.tie[4].host, FIN_HOST_HIGH);
    /* 2022/23: the grand final at a neutral ground, the better place listed first. */
    fin_plan_aus("top six; 3rd to 6th play single-leg elimination finals; two-legged semi-finals; grand final", 2022, &p);
    same("a-league 2022/23 final ground", p.tie[4].host, FIN_NEUTRAL);
    win[2] = 1, win[3] = 0;
    tie("a-league 2022/23", &p, 4, win, lose, 0, 1, 1);
    fin_plan_aus("top six; 3rd to 6th play single-leg elimination finals; two-legged semi-finals; grand final", 2023, &p);
    same("a-league 2023/24 final ground", p.tie[4].host, FIN_HOST_HIGH);

    /* K League 2007 to 2011. 2009: Jeonbuk (1st) had the second leg of the final against Seongnam. */
    fin_plan_kor_six(&p);
    memset(win, -1, sizeof win);
    memset(lose, -1, sizeof lose);
    same("k league batch 1", fin_batch_end(&p, 0), 2);
    tie("k league", &p, 0, win, lose, 2, 5, 1);
    tie("k league", &p, 1, win, lose, 3, 4, 1);
    win[0] = 5, lose[0] = 2, win[1] = 3, lose[1] = 4;
    tie("k league", &p, 2, win, lose, 3, 5, 1);           /* the better placed winner at home */
    win[2] = 5, lose[2] = 3;
    tie("k league", &p, 3, win, lose, 1, 5, 1);
    win[3] = 5, lose[3] = 1;
    tie("k league", &p, 4, win, lose, 5, 0, 2);           /* the 1st has the second leg */

    char text[128];
    fin_plan_text(&p, text, sizeof text);
    same("k league text", strcmp(text, "3v6.1a,4v5.1a,W1vW2.1h,2vW3.1a,1vW4.2a"), 0);

    /* J1 2015: Hiroshima 0 (second stage), Urawa 1 (first stage), Gamba 2. Gamba won at Urawa, Hiroshima won the final
     * with the second leg at home. */
    int q[5];
    same("j1 2015 clubs", fin_plan_j1(2015, 18, 1, 0, q, &p), 3);
    same("j1 2015 q", q[0] * 100 + q[1] * 10 + q[2], 12);
    memset(win, -1, sizeof win);
    memset(lose, -1, sizeof lose);
    tie("j1 2015", &p, 0, win, lose, 1, 2, 1);
    win[0] = 2, lose[0] = 1;
    same("j1 2015 batch", fin_batch_end(&p, 1), 2);
    tie("j1 2015", &p, 1, win, lose, 2, 0, 2);
    same("j1 2015 final", p.n, 2);
    same("j1 2015 level", p.tie[0].level + p.tie[1].level, 0);
    /* 2016: Urawa 0 (second stage), Kawasaki 1, Kashima 2 (first stage): at Kawasaki, the better place. 2015's rule
     * gives the match to the 3rd, a stage winner. */
    same("j1 2016 clubs", fin_plan_j1(2016, 18, 2, 0, q, &p), 3);
    tie("j1 2016", &p, 0, win, lose, 1, 2, 1);
    same("j1 2016 semi level", p.tie[0].level, FIN_LEVEL_HOME);
    same("j1 2016 final level", p.tie[1].level, FIN_LEVEL_AWAY_HOST);
    fin_plan_j1(2015, 18, 2, 0, q, &p);
    tie("j1 2015, the 3rd a stage winner", &p, 0, win, lose, 2, 1, 1);

    /* The plans of the official outlines as text (places in the list of the clubs that take part). */
    static const struct { int year, p1, p2, k; const char *text; } J1[] = {
        /* 5 clubs: 3rd v better stage winner, 2nd v the other; 2015 at the stage winners, 2016 at the 2nd and 3rd */
        {2015, 5, 4, 5, "4v3.1a,5v2.1a,W1vW2.1h,1vW3.2a"},
        {2016, 5, 4, 5, "3v4.1ar,2v5.1ar,W1vW2.1hr,1vW3.2ag"},
        /* 4 clubs, 2015: the stage winner of the three has the bye, with two the better */
        {2015, 0, 6, 4, "2v3.1a,4vW1.1h,1vW2.2a"},
        {2015, 1, 6, 4, "4v3.1a,2vW1.1h,1vW2.2a"},
        {2015, 6, 2, 4, "4v2.1a,3vW1.1h,1vW2.2a"},
        {2015, 6, 6, 4, "2v3.1a,4vW1.1h,1vW2.2a"},
        /* 4 clubs, 2016: the 2nd has the bye, the 3rd v the stage winner */
        {2016, 0, 6, 4, "3v4.1ar,2vW1.1hr,1vW2.2ag"},
        {2016, 2, 6, 4, "3v4.1ar,2vW1.1hr,1vW2.2ag"},
        /* 3 clubs */
        {2015, 0, 0, 3, "2v3.1a,1vW1.2a"},
        {2015, 2, 2, 3, "3v2.1a,1vW1.2a"},
        {2015, 2, 1, 3, "2v3.1a,1vW1.2a"},
        {2016, 2, 2, 3, "2v3.1ar,1vW1.2ag"},
        /* 2015: a stage winner that goes down does not take part */
        {2015, 0, 15, 3, "2v3.1a,1vW1.2a"},
        {2015, 0, 14, 4, "2v3.1a,4vW1.1h,1vW2.2a"},
    };
    for (unsigned i = 0; i < sizeof J1 / sizeof J1[0]; i++) {
        same("j1 row clubs", fin_plan_j1(J1[i].year, 18, J1[i].p1, J1[i].p2, q, &p), J1[i].k);
        fin_plan_text(&p, text, sizeof text);
        if (strcmp(text, J1[i].text)) {
            fprintf(stderr, "FAIL j1 row %u: got %s, want %s\n", i, text, J1[i].text);
            failed = 1;
        }
    }

    char forms[220];
    same("j1 2016 forms", fin_plan_j1_forms(2016, 18, forms, sizeof forms), 1);
    same("j1 2016 forms text", strcmp(forms, "2v3.1ar,1vW1.2ag|3v4.1ar,2vW1.1hr,1vW2.2ag|"
                                             "3v4.1ar,2v5.1ar,W1vW2.1hr,1vW3.2ag"), 0);
    same("j1 2015 forms", fin_plan_j1_forms(2015, 18, forms, sizeof forms), 1);

    if (failed) return 1;
    printf("season_finals_plan: all checks pass\n");
    return 0;
}

/* Finals series and title play-offs of a few clubs (season_finals_plan.h). Pure. */
#include "season_finals_plan.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

int fin_side_seed(const FinSide *s, const int *win, const int *lose)
{
    switch (s->kind) {
    case FIN_SEED:
        return s->ref;
    case FIN_WIN:
        return win[s->ref];
    case FIN_LOSE:
        return lose[s->ref];
    case FIN_HIGH:
    case FIN_LOW: {
        int x = win[s->ref], y = win[s->ref2];
        if (x < 0 || y < 0) return -1;
        int high = x < y ? x : y, low = x < y ? y : x;
        return s->kind == FIN_HIGH ? high : low;
    }
    }
    return -1;
}

int fin_tie_list(const FinPlan *p, int t, const int *win, const int *lose, int out[2])
{
    if (t < 0 || t >= p->n) return 0;
    const FinTie *tie = &p->tie[t];
    int a = fin_side_seed(&tie->a, win, lose), b = fin_side_seed(&tie->b, win, lose);
    if (a < 0 || b < 0) return 0;
    int high = tie->host == FIN_HOST_HIGH || tie->host == FIN_NEUTRAL;
    int host = high ? (a < b ? a : b) : a, other = host == a ? b : a;
    if (tie->host == FIN_A_FIRST || tie->legs != 2) {
        /* one match at the host's ground; FIN_A_FIRST: side a has the first leg */
        out[0] = tie->host == FIN_A_FIRST ? a : host;
        out[1] = tie->host == FIN_A_FIRST ? b : other;
    } else {
        /* two legs, the host has the second */
        out[0] = other;
        out[1] = host;
    }
    return 1;
}

static int needs(const FinSide *s, int start)
{
    if (s->kind == FIN_SEED) return 0;
    if (s->ref >= start) return 1;
    return (s->kind == FIN_HIGH || s->kind == FIN_LOW) && s->ref2 >= start;
}

int fin_batch_end(const FinPlan *p, int start)
{
    int t = start;
    while (t < p->n && !needs(&p->tie[t].a, start) && !needs(&p->tie[t].b, start)) t++;
    return t;
}

static FinSide seed(int k) { return (FinSide){FIN_SEED, k, 0}; }
static FinSide won(int t) { return (FinSide){FIN_WIN, t, 0}; }
static FinSide lost(int t) { return (FinSide){FIN_LOSE, t, 0}; }

static void add(FinPlan *p, FinSide a, FinSide b, int legs, int host)
{
    if (p->n < FIN_TIES_MAX) p->tie[p->n++] = (FinTie){a, b, legs, host, FIN_LEVEL_PENALTIES};
}

void fin_plan_kor_six(FinPlan *p)
{
    memset(p, 0, sizeof *p);
    p->clubs = 6;
    add(p, seed(2), seed(5), 1, FIN_HOST_A);
    add(p, seed(3), seed(4), 1, FIN_HOST_A);
    add(p, won(0), won(1), 1, FIN_HOST_HIGH);
    add(p, seed(1), won(2), 1, FIN_HOST_A);
    add(p, seed(0), won(3), 2, FIN_HOST_A);
}

/* The double chance of six: the major semi-final of the top two (its loser plays the preliminary final), the
 * elimination finals 3rd v 6th and 4th v 5th, the minor semi-final of their winners, the preliminary final and the
 * grand final at the major semi-final's winner. major, elim: the grounds. */
static void double_six(FinPlan *p, int major, int elim_legs, int elim)
{
    p->clubs = 6;
    add(p, seed(0), seed(1), 2, major);
    add(p, seed(2), seed(5), elim_legs, elim);
    add(p, seed(3), seed(4), elim_legs, elim);
    add(p, won(1), won(2), 1, FIN_HOST_HIGH);
    add(p, lost(0), won(3), 1, FIN_HOST_A);
    add(p, won(0), won(4), 1, FIN_HOST_A);
}

/* The top six of one week of elimination finals: 3rd v 6th and 4th v 5th, the 1st v the worse placed winner and the
 * 2nd v the better placed, then the grand final at the better placed finalist. */
static void top_six(FinPlan *p, int semi_legs, int final)
{
    p->clubs = 6;
    add(p, seed(2), seed(5), 1, FIN_HOST_A);
    add(p, seed(3), seed(4), 1, FIN_HOST_A);
    add(p, seed(0), (FinSide){FIN_LOW, 0, 1}, semi_legs, FIN_HOST_A);
    add(p, seed(1), (FinSide){FIN_HIGH, 0, 1}, semi_legs, FIN_HOST_A);
    add(p, won(2), won(3), 1, final);
}

int fin_plan_aus(const char *text, int season, FinPlan *p)
{
    memset(p, 0, sizeof *p);
    if (!text) return 0;
    if (strstr(text, "page play-off system")) {
        /* The modified Page system of four: two-leg semi-finals 1st v 2nd (major) and 3rd v 4th (minor), the
         * preliminary final at the major's loser, the grand final at the major's winner. The better place has the
         * second leg (the pages of 2006/07 to 2008/09); in 2005/06 the 1st (Adelaide) had the first leg of the major
         * semi-final, and in 2007/08 the 3rd (Sydney) the first leg of the minor. The 2007/08 grand final (Central
         * Coast v Newcastle) was at the Sydney Football Stadium, a neutral ground (issue 192, research r7). */
        p->clubs = 4;
        add(p, seed(0), seed(1), 2, season == 2005 ? FIN_A_FIRST : FIN_HOST_A);
        add(p, seed(2), seed(3), 2, season == 2007 ? FIN_A_FIRST : FIN_HOST_A);
        add(p, lost(0), won(1), 1, FIN_HOST_A);
        add(p, won(0), won(2), 1, season == 2007 ? FIN_NEUTRAL : FIN_HOST_A);
        return 1;
    }
    if (strstr(text, "no double chance")) {
        top_six(p, 1, FIN_HOST_HIGH);
        return 1;
    }
    if (strstr(text, "double chance")) {
        double_six(p, FIN_HOST_A, 1, FIN_HOST_A);
        return 1;
    }
    if (strstr(text, "two-legged semi-finals")) {
        /* 2022/23: the grand final at CommBank Stadium, Sydney, for Melbourne City (1st) v Central Coast (2nd). */
        top_six(p, 2, season == 2022 ? FIN_NEUTRAL : FIN_HOST_HIGH);
        return 1;
    }
    if (strstr(text, "elimination finals, semi-finals, preliminary final")) {
        /* NSL 2001/02: the worse places (South Melbourne 5th, Knights 6th) had the first leg of the elimination
         * finals, the 1st (Perth) the first leg of the major semi-final. */
        double_six(p, FIN_A_FIRST, 2, FIN_HOST_A);
        return 1;
    }
    if (strstr(text, "elimination finals and major semi-final of two legs, minor semi-final of one match")) {
        /* NSL 2003/04: the 3rd and 4th (Adelaide, Marconi) had the first leg of the elimination finals, the 2nd
         * (Parramatta) the first leg of the major semi-final (Perth were 1st). */
        double_six(p, FIN_HOST_A, 2, FIN_A_FIRST);
        return 1;
    }
    return 0;
}

#define J1_2016 2016
#define J1_DOWN 3

static FinTie *last_tie(FinPlan *p) { return &p->tie[p->n - 1]; }

int fin_plan_j1(int year, int n, int place1, int place2, int *q, FinPlan *p)
{
    memset(p, 0, sizeof *p);
    if (year < J1_2016) {       /* a stage winner that goes down does not take part */
        if (place1 >= n - J1_DOWN) place1 = -1;
        if (place2 >= n - J1_DOWN) place2 = -1;
    }
    int cand[5] = {place1, place2, 0, 1, 2}, k = 0;
    for (int i = 0; i < 5; i++) {
        if (cand[i] < 0) continue;
        int seen = 0;
        for (int j = 0; j < k; j++) seen |= q[j] == cand[i];
        if (!seen) q[k++] = cand[i];
    }
    for (int i = 1; i < k; i++)
        for (int j = i; j > 0 && q[j] < q[j - 1]; j--) {
            int t = q[j];
            q[j] = q[j - 1];
            q[j - 1] = t;
        }
    p->clubs = k;
    int y16 = year >= J1_2016, level = y16 ? FIN_LEVEL_HOME : FIN_LEVEL_PENALTIES, win1[5];
    for (int i = 0; i < k; i++) win1[i] = q[i] == place1 || q[i] == place2;      /* a stage winner */
    if (k == 5) {
        /* The 3rd v the better stage winner (4th of the list), the 2nd v the other (5th). */
        for (int i = 2; i >= 1; i--) {
            if (y16) add(p, seed(i), seed(i == 2 ? 3 : 4), 1, FIN_HOST_A);
            else add(p, seed(i == 2 ? 3 : 4), seed(i), 1, FIN_HOST_A);
            last_tie(p)->level = level;
        }
        add(p, won(0), won(1), 1, FIN_HOST_HIGH);
    } else if (k == 4) {
        /* The bye to the semi-final; a and b, the better first, play round 1. */
        int bye = 1;
        for (int i = 3; !y16 && i >= 1; i--)
            if (win1[i]) bye = i;
        int a = bye == 1 ? 2 : 1, b = bye == 3 ? 2 : 3;
        if (!y16 && win1[b] && !win1[a]) add(p, seed(b), seed(a), 1, FIN_HOST_A);
        else add(p, seed(a), seed(b), 1, FIN_HOST_A);
        last_tie(p)->level = level;
        add(p, seed(bye), won(0), 1, FIN_HOST_HIGH);
    } else {
        int third = !y16 && win1[2] && !win1[1];
        add(p, seed(third ? 2 : 1), seed(third ? 1 : 2), 1, FIN_HOST_A);
    }
    last_tie(p)->level = level;
    add(p, seed(0), won(p->n - 1), 2, FIN_HOST_A);
    if (y16) last_tie(p)->level = FIN_LEVEL_AWAY_HOST;
    return k;
}

static int side_text(const FinSide *s, char *out, int size)
{
    switch (s->kind) {
    case FIN_WIN: return snprintf(out, (size_t)size, "W%d", s->ref + 1);
    case FIN_LOSE: return snprintf(out, (size_t)size, "L%d", s->ref + 1);
    case FIN_HIGH: return snprintf(out, (size_t)size, "H%d%d", s->ref + 1, s->ref2 + 1);
    case FIN_LOW: return snprintf(out, (size_t)size, "B%d%d", s->ref + 1, s->ref2 + 1);
    }
    return snprintf(out, (size_t)size, "%d", s->ref + 1);
}

void fin_plan_text(const FinPlan *p, char *out, int size)
{
    int at = 0;
    if (size > 0) out[0] = 0;
    for (int t = 0; t < p->n; t++) {
        const FinTie *f = &p->tie[t];
        char a[8], b[8];
        side_text(&f->a, a, sizeof a);
        side_text(&f->b, b, sizeof b);
        int w = at < size ? snprintf(out + at, (size_t)(size - at), "%s%sv%s.%d%c%s", t ? "," : "", a, b, f->legs,
                                     "ahfn"[f->host & 3], f->level == FIN_LEVEL_HOME ? "r" :
                                     f->level == FIN_LEVEL_AWAY_HOST ? "g" : "") : 0;
        at += w;
    }
}

int fin_plan_j1_forms(int year, int n, char *out, int size)
{
    int at = 0;
    if (size < 1) return 0;
    out[0] = 0;
    for (int a = 0; a < n; a++)
        for (int b = 0; b < n; b++) {
            FinPlan p;
            int q[5];
            char text[64];
            fin_plan_j1(year, n, a, b, q, &p);
            fin_plan_text(&p, text, sizeof text);
            size_t len = strlen(text);
            int seen = 0;
            for (const char *s = out; *s && !seen;) {
                size_t k = strcspn(s, "|");
                seen = k == len && !strncmp(s, text, k);
                s += k + (s[k] == '|');
            }
            if (seen) continue;
            int w = snprintf(out + at, (size_t)(size - at), "%s%s", at ? "|" : "", text);
            if (w < 0 || w >= size - at) return 0;
            at += w;
        }
    return 1;
}

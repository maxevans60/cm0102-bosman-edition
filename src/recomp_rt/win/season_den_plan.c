/* The Superliga's play-offs after its split: the plan (season_den_plan.h). */
#include "season_den_plan.h"

#include <stdio.h>
#include <string.h>

#define E2(a, b, s) {(a), (b), 2, (s), DEN_EUROPE}
#define R2(a, b, s) {(a), (b), 2, (s), DEN_RELEGATION}
#define X1(b) {DEN_X, (b), 1, 0, DEN_EUROPE}

/* A tie stands after the ties that it needs, and the ties that the end of the groups starts stand first: the game makes
 * a stage as soon as its clubs are known, so a tie does not wait for one that it does not need. */
static const DenPlan PLAN_2016 = {                                  /* 2016/17 and 2017/18 */
    10,
    {E2(DEN_B + 1, DEN_A + 0, 0), E2(DEN_A + 1, DEN_B + 0, 0),      /* 0, 1: the runner-up at home first */
     R2(DEN_A + 3, DEN_B + 2, 0), R2(DEN_B + 3, DEN_A + 2, 0),      /* 2, 3: the 4th at home first */
     E2(DEN_W + 0, DEN_W + 1, 1),                                   /* 4 */
     R2(DEN_W + 2, DEN_W + 3, 1),                                   /* 5: the loser plays on */
     R2(DEN_L + 2, DEN_L + 3, 1),                                   /* 6: the loser goes down */
     X1(DEN_W + 4),                                                 /* 7 */
     R2(DEN_F3, DEN_L + 5, 0),                                      /* 8 */
     R2(DEN_W + 6, DEN_F2, 0)},                                     /* 9 */
    7, 3, {DEN_L + 6, DEN_L + 8, DEN_L + 9}};
static const DenPlan PLAN_2018 = {                                  /* 2018/19 */
    8,
    {E2(DEN_B + 1, DEN_A + 0, 0), E2(DEN_A + 1, DEN_B + 0, 0),
     R2(DEN_B + 2, DEN_A + 2, 1),                                   /* 2: the loser plays on */
     R2(DEN_B + 3, DEN_A + 3, 1),                                   /* 3: the loser goes down */
     E2(DEN_W + 0, DEN_W + 1, 1),                                   /* 4 */
     X1(DEN_W + 4),                                                 /* 5 */
     R2(DEN_F3, DEN_L + 2, 0),                                      /* 6 */
     R2(DEN_W + 3, DEN_F2, 0)},                                     /* 7 */
    5, 3, {DEN_L + 3, DEN_L + 6, DEN_L + 7}};
static const DenPlan PLAN_2019 = {                                  /* 2019/20 */
    5,
    {E2(DEN_B + 1, DEN_A + 0, 0), E2(DEN_A + 1, DEN_B + 0, 0),
     R2(DEN_B + 2, DEN_A + 2, 1),                                   /* 2: the loser goes down */
     E2(DEN_W + 0, DEN_W + 1, 1), X1(DEN_W + 3)},
    4, 3, {DEN_A + 3, DEN_B + 3, DEN_L + 2}};
static const DenPlan PLAN_2020 = {1, {X1(DEN_P7)}, 0, 0, {0}};       /* 2020/21 on */

int season_den_plan(int season, int n, DenPlan *p)
{
    const DenPlan *from = NULL;
    if (season >= 2020 && n == 12) from = &PLAN_2020;
    else if (n == DEN_CLUBS_2016 && season >= 2016 && season <= 2019)
        from = season <= 2017 ? &PLAN_2016 : season == 2018 ? &PLAN_2018 : &PLAN_2019;
    if (!from) return 0;
    *p = *from;
    return 1;
}

static void source_text(int src, char *out, size_t size)
{
    if (src >= DEN_L) snprintf(out, size, "L%d", src - DEN_L);
    else if (src >= DEN_W) snprintf(out, size, "W%d", src - DEN_W);
    else if (src == DEN_F2 || src == DEN_F3) snprintf(out, size, "F%d", src == DEN_F2 ? 2 : 3);
    else if (src == DEN_X) snprintf(out, size, "X");
    else if (src == DEN_P7) snprintf(out, size, "7");
    else snprintf(out, size, "%c%d", src >= DEN_B ? 'B' : 'A', src % 4 + 1);
}

const char *season_den_text(const DenPlan *p, char *out, size_t size)
{
    size_t at = 0;
    out[0] = 0;
    for (int t = 0; t < p->n; t++) {
        char a[8], b[8];
        source_text(p->t[t].first, a, sizeof a);
        source_text(p->t[t].second, b, sizeof b);
        int w = snprintf(out + at, size - at, "%s%d=%sv%s.%d%s", at ? "," : "", t, a, b, p->t[t].legs,
                         p->t[t].better_second ? "s" : "");
        if (w < 0 || (size_t)w >= size - at) break;
        at += (size_t)w;
    }
    return out;
}

int season_den_clubs(const DenPlan *p, int kind)
{
    int n = 0;
    for (int t = 0; t < p->n; t++) {
        if (p->t[t].kind != kind) continue;
        n += p->t[t].first <= DEN_P7;
        n += p->t[t].second <= DEN_P7;
    }
    return n;
}

unsigned season_den_source(const DenSide *s, const DenState *st, int src)
{
    if (src >= DEN_L) return st->lose[src - DEN_L];
    if (src >= DEN_W) return st->win[src - DEN_W];
    return s->club(s->ctx, src);
}

/* 1 when a source can have no club: none, or the winner or loser of a tie that is not played for want of a club. */
static int never(const DenState *st, int src, unsigned club)
{
    int t = src >= DEN_L ? src - DEN_L : src >= DEN_W ? src - DEN_W : -1;
    return club == DEN_NONE || (t >= 0 && st->slot[t] == -2 && !club);
}

/* 1 for a source whose club never changes once it is known: a place of a group, or the result of a tie. */
static int fixed(int src) { return src < DEN_X || src >= DEN_W; }

/* The slot of the stage of tie k, not taken yet, or -1. */
static int made_slot(const DenSide *s, const DenTie *k, unsigned a, unsigned b, const char *taken)
{
    int fa = fixed(k->first), fb = fixed(k->second);
    if ((fa && !a) || (fb && !b)) return -1;
    for (int slot = 0; slot < DEN_TIES_MAX; slot++) {
        unsigned x, y;
        if (taken[slot] || !s->at(s->ctx, slot, &x, &y)) continue;
        if ((!fa || a == x || a == y) && (!fb || b == x || b == y)) return slot;
    }
    return -1;
}

void season_den_walk(const DenPlan *p, const DenSide *s, DenState *st)
{
    char taken[DEN_TIES_MAX] = {0};
    memset(st, 0, sizeof *st);
    st->next = -1;
    for (int t = 0; t < p->n; t++) st->slot[t] = -1;
    for (int t = 0; t < p->n; t++) {
        const DenTie *k = &p->t[t];
        unsigned a = fixed(k->first) ? season_den_source(s, st, k->first) : 0;
        unsigned b = fixed(k->second) ? season_den_source(s, st, k->second) : 0;
        int slot = made_slot(s, k, a, b, taken);
        if (slot >= 0) {
            taken[slot] = 1;
            st->slot[t] = slot;
            st->slots++;
            if (!s->result(s->ctx, slot, &st->win[t], &st->lose[t])) st->win[t] = st->lose[t] = 0;
            continue;
        }
        if (!fixed(k->first)) a = s->club(s->ctx, k->first);
        if (!fixed(k->second)) b = s->club(s->ctx, k->second);
        if (never(st, k->first, a) || never(st, k->second, b)) {
            st->slot[t] = -2;
            continue;
        }
        /* The cup winner has its own European place: it leaves the European play-offs and the other club goes on. */
        if (k->kind == DEN_EUROPE && a && b && (s->out(s->ctx, a) || s->out(s->ctx, b))) {
            int first_out = s->out(s->ctx, a);
            st->slot[t] = -2;
            st->win[t] = first_out ? b : a;
            st->lose[t] = first_out ? a : b;
            continue;
        }
        st->open++;
        if (st->next < 0 && a && b) st->next = t, st->a = a, st->b = b;
    }
}

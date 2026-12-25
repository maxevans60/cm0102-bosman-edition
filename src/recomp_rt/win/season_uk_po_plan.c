/* The play-offs of Northern Ireland, the Republic of Ireland and Wales by season (season_uk_po_plan.h). Pure. */
#include "season_uk_po_plan.h"

#include <stdio.h>
#include <string.h>

static FinSide seed(int k) { return (FinSide){FIN_SEED, k, 0}; }
static FinSide won(int t) { return (FinSide){FIN_WIN, t, 0}; }

static void add(FinPlan *p, FinSide a, FinSide b, int legs, int host)
{
    if (p->n < FIN_TIES_MAX) p->tie[p->n++] = (FinTie){a, b, legs, host, FIN_LEVEL_PENALTIES};
}

/* ---- The European play-offs ---- Wales. */
int uk_euro_form(const char *file, int season, UkEuroForm *f)
{
    *f = (UkEuroForm){0};
    if (!file || season == 2019) return 0;
    f->last = 7;
    f->prize = 1;
    if (!strcmp(file, "wel_first")) {
        if (season < 2010) return 0;
        if (season <= 2012) f->last = 8;
        if (season == 2021) f->prize = 0;
        f->six = 1;
        return 1;
    }
    if (strcmp(file, "nir_prm") || season < 2015) return 0;
    f->ticket = season >= 2025;
    return 1;
}

int uk_prm_no_tie(const char *playoffs)
{
    if (!strcmp(playoffs, "none")) return 1;
    return strstr(playoffs, "European play-off") && !strstr(playoffs, "relegation play-off") &&
           !strstr(playoffs, "Championship");
}

int uk_euro_pick(const UkEuroForm *f, int places, int cup_row, int rows, int out[UK_EURO_MAX])
{
    int direct = f->prize ? places - 1 : places, n = 0, taken = 0;
    if (direct < 0) return 0;
    for (int row = 0; row < rows && row < f->last && n < UK_EURO_MAX; row++) {
        if (row == cup_row) continue;
        if (taken < direct) taken++;
        else out[n++] = row;
    }
    return n >= 2 ? n : 0;
}

int uk_euro_bye(const UkEuroForm *f, int places, const int *row, int n)
{
    int direct = f->prize ? places - 1 : places;
    /* A full bracket has `last` - 1 clubs, from the 2nd on: the five are the 2nd to the 7th less one club. */
    return f->six && f->last == 7 && n == 5 && direct == 1 && !(row[0] == 1 && row[1] == 2);
}

static int plan(int n, int bye, FinPlan *p)
{
    memset(p, 0, sizeof *p);
    p->clubs = n;
    switch (n) {
    case 2:
        add(p, seed(0), seed(1), 1, FIN_HOST_A);
        return 1;
    case 3:
        add(p, seed(1), seed(2), 1, FIN_HOST_A);
        add(p, seed(0), won(0), 1, FIN_HOST_A);
        return 1;
    case 4:
        add(p, seed(0), seed(3), 1, FIN_HOST_A);
        add(p, seed(1), seed(2), 1, FIN_HOST_A);
        add(p, won(0), won(1), 1, FIN_HOST_HIGH);
        return 1;
    case 5:
        if (bye) {
            add(p, seed(1), seed(4), 1, FIN_HOST_A);
            add(p, seed(2), seed(3), 1, FIN_HOST_A);
            add(p, won(0), won(1), 1, FIN_HOST_HIGH);
            add(p, seed(0), won(2), 1, FIN_HOST_A);
        } else {
            add(p, seed(3), seed(4), 1, FIN_HOST_A);
            add(p, seed(0), won(0), 1, FIN_HOST_A);
            add(p, seed(1), seed(2), 1, FIN_HOST_A);
            add(p, won(1), won(2), 1, FIN_HOST_HIGH);
        }
        return 1;
    case 6:
        add(p, seed(2), seed(5), 1, FIN_HOST_A);
        add(p, seed(3), seed(4), 1, FIN_HOST_A);
        add(p, seed(0), (FinSide){FIN_LOW, 0, 1}, 1, FIN_HOST_A);
        add(p, seed(1), (FinSide){FIN_HIGH, 0, 1}, 1, FIN_HOST_A);
        add(p, won(2), won(3), 1, FIN_HOST_HIGH);
        return 1;
    }
    return 0;
}

static void remap(FinSide *s, int ticket)
{
    if (s->kind == FIN_SEED && s->ref >= ticket) s->ref++;
}

int uk_euro_plan(int n, int bye, int ticket, FinPlan *p)
{
    if (ticket < 0) return plan(n, bye, p);
    if (ticket >= n || n > UK_EURO_MAX + 1) return 0;
    if (n == 2) return plan(2, 0, p);
    if (!plan(n - 1, 0, p)) return 0;
    for (int t = 0; t < p->n; t++) remap(&p->tie[t].a, ticket), remap(&p->tie[t].b, ticket);
    p->clubs = n;
    add(p, won(p->n - 1), seed(ticket), 1, FIN_HOST_HIGH);
    return 1;
}

static int join(char *out, int size, int *at, const char *text)
{
    int w = snprintf(out + *at, (size_t)(size - *at), "%s%s", *at ? "|" : "", text);
    if (w < 0 || w >= size - *at) return 0;
    *at += w;
    return 1;
}

int uk_euro_forms(const char *file, int season, char *out, int size)
{
    UkEuroForm f;
    int at = 0;
    if (size < 1 || !uk_euro_form(file, season, &f)) return 0;
    out[0] = 0;
    for (int n = 2; n <= UK_EURO_MAX; n++)
        for (int bye = 0; bye <= (n == 5 && f.six && f.last == 7); bye++) {
            FinPlan p;
            char text[64];
            if (!plan(n, bye, &p)) return 0;
            fin_plan_text(&p, text, sizeof text);
            if (!join(out, size, &at, text)) return 0;
        }
    /* The League Cup winner in the final: the other clubs play one of the forms above, and their winner meets it. */
    for (int n = 3; f.ticket && n <= UK_EURO_MAX + 1; n++)
        for (int ticket = 0; ticket < n; ticket++) {
            FinPlan p;
            char text[64];
            if (n == UK_EURO_MAX + 1 && ticket < n - 1) continue;   /* seven: a club below the six */
            if (!uk_euro_plan(n, 0, ticket, &p)) return 0;
            fin_plan_text(&p, text, sizeof text);
            if (!join(out, size, &at, text)) return 0;
        }
    return 1;
}

/* ---- The promotion and relegation ties ---- The League of Ireland. */
int uk_tie_plan(const char *file, int season, FinPlan *p, int *places)
{
    memset(p, 0, sizeof *p);
    if (!file) return 0;
    if (!strcmp(file, "ire_first")) {
        if (season == 2002) {
            add(p, seed(1), seed(2), 2, FIN_HOST_A);
            add(p, seed(0), seed(3), 2, FIN_HOST_A);
            add(p, won(0), won(1), 2, FIN_HOST_HIGH);
            *places = 3;
        } else if (season == 2006 || season == 2008 || season == 2009) {
            add(p, seed(1), seed(2), 1, FIN_HOST_A);
            add(p, seed(0), won(0), 2, FIN_HOST_A);
            *places = 2;
        } else if (season >= 2011 && season <= 2015) {
            add(p, seed(1), seed(2), 2, FIN_HOST_A);
            add(p, seed(0), won(0), 2, FIN_A_FIRST);
            *places = 2;
        } else if (season == 2017 || season == 2018) {
            add(p, seed(2), seed(3), 2, FIN_HOST_A);
            add(p, seed(1), won(0), 2, FIN_HOST_A);
            add(p, seed(0), won(1), 2, FIN_HOST_A);
            *places = 3;
        } else {
            return 0;
        }
    } else if (!strcmp(file, "nir_first") && season >= 2016 && season <= 2018) {
        add(p, seed(1), seed(2), season == 2018 ? 1 : 2, FIN_HOST_A);
        add(p, seed(0), won(0), 2, FIN_HOST_A);
        *places = 2;
    } else {
        return 0;
    }
    p->clubs = *places + 1;
    return 1;
}

/* "2010 League of Ireland Premier Division". */
int uk_playout_season(const char *file, int season)
{
    return file && !strcmp(file, "ire_prm") && (season == 2008 || season == 2009);
}

void uk_playout_plan(FinPlan *p)
{
    memset(p, 0, sizeof *p);
    add(p, seed(0), seed(1), 1, FIN_HOST_A);
    p->clubs = 2;
}

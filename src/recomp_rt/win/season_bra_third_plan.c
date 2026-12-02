/* The forms of the Série C by season (0.7.4 slice 21b, S16). Pure: no game memory (ctest season_bra_third).
 *
 * Every form is the form of its pt.wikipedia.org season page "Campeonato Brasileiro de Futebol de <year> - Série C" (2002
 * to 2026 read; docs/research/2026-12-02-brazil-serie-c.md gives the evidence of each field), 2027 and 2028 the rules row
 * bra-107 and bra-108. A row holds the real season of the next year. */
#include "season_bra_third.h"

#include <stdio.h>
#include <string.h>

#define TIES(n, pair, up) {BRA_PH_TIES, n, 2, pair, up, 0}
#define LUCKY(n) {BRA_PH_TIES, n, 2, BRA_PAIR_NEXT, 0, 1}
#define GROUPS(k, n, pair, up) {BRA_PH_GROUPS, k, n, pair, up, 0}

const BraThirdForm season_bra_third_forms[] = {
    /* 2002: 16 groups of 3 to 5; ties of 32, 16 and 8 clubs with no away goals; four clubs in the final group. */
    {2001, 2001, 16, 2, 2, {0, 0}, 0,
     {TIES(16, BRA_PAIR_NEXT, 0), TIES(8, BRA_PAIR_NEXT, 0), TIES(4, BRA_PAIR_NEXT, 0), GROUPS(1, 4, BRA_PAIR_ALL, 2)}},
    /* 2003: 28 groups; ties of 56, 28 and 14 clubs; the best loser of the 14 plays on in the ties of 8. */
    {2002, 2002, 28, 2, 2, {0, 0}, 1,
     {TIES(28, BRA_PAIR_NEXT, 0), TIES(14, BRA_PAIR_NEXT, 0), TIES(7, BRA_PAIR_NEXT, 0), LUCKY(4),
      GROUPS(1, 4, BRA_PAIR_ALL, 2)}},
    /* 2004 and 2005. */
    {2003, 2004, 16, 2, 2, {0, 0}, 1,
     {TIES(16, BRA_PAIR_NEXT, 0), TIES(8, BRA_PAIR_NEXT, 0), TIES(4, BRA_PAIR_NEXT, 0), GROUPS(1, 4, BRA_PAIR_ALL, 2)}},
    /* 2006 to 2008: 16 groups, 8 groups of 4, 4 groups of 4, a group of 8. */
    {2005, 2007, 16, 2, 2, {0, 0}, 1,
     {GROUPS(8, 4, BRA_PAIR_ALTERNATE, 0), GROUPS(4, 4, BRA_PAIR_ALTERNATE, 0), GROUPS(1, 8, BRA_PAIR_ALL, 4)}},
    /* 2009 and 2010: 4 groups of 5, the semi-finalists go up, the last of each group goes down. */
    {2008, 2009, 4, 2, 2, {1, 1}, 1,
     {TIES(4, BRA_PAIR_NEXT, 1), TIES(2, BRA_PAIR_NEXT, 0), TIES(1, BRA_PAIR_NEXT, 0)}},
    /* 2011: two groups of 4 in place of the ties. */
    {2010, 2010, 4, 2, 2, {1, 1}, 1, {GROUPS(2, 4, BRA_PAIR_NEXT, 2), TIES(1, BRA_PAIR_NEXT, 0)}},
    /* 2012 to 2019: 2 groups of 10; 2013 (21 clubs): 3 of the 11 of group A go down. Away goals to 2017. */
    {2011, 2011, 2, 2, 4, {2, 2}, 1,
     {TIES(4, BRA_PAIR_2012, 1), TIES(2, BRA_PAIR_NEXT, 0), TIES(1, BRA_PAIR_NEXT, 0)}},
    {2012, 2012, 2, 2, 4, {3, 2}, 1,
     {TIES(4, BRA_PAIR_2012, 1), TIES(2, BRA_PAIR_NEXT, 0), TIES(1, BRA_PAIR_NEXT, 0)}},
    {2013, 2013, 2, 2, 4, {2, 2}, 1,
     {TIES(4, BRA_PAIR_2012, 1), TIES(2, BRA_PAIR_NEXT, 0), TIES(1, BRA_PAIR_NEXT, 0)}},
    {2014, 2016, 2, 2, 4, {2, 2}, 1,
     {TIES(4, BRA_PAIR_2015, 1), TIES(2, BRA_PAIR_NEXT, 0), TIES(1, BRA_PAIR_NEXT, 0)}},
    {2017, 2018, 2, 2, 4, {2, 2}, 0,
     {TIES(4, BRA_PAIR_2015, 1), TIES(2, BRA_PAIR_NEXT, 0), TIES(1, BRA_PAIR_NEXT, 0)}},
    /* 2020 and 2021: two second-phase groups of 4, and a final of their winners. */
    {2019, 2020, 2, 2, 4, {2, 2}, 0, {GROUPS(2, 4, BRA_PAIR_CROSS, 2), TIES(1, BRA_PAIR_NEXT, 0)}},
    /* 2022 to 2027: one table, one meeting. Four go down to 2025, two from 2026. */
    {2021, 2024, 1, 1, 8, {4, 4}, 0, {GROUPS(2, 4, BRA_PAIR_SEEDS, 2), TIES(1, BRA_PAIR_NEXT, 0)}},
    {2025, 2026, 1, 1, 8, {2, 2}, 0, {GROUPS(2, 4, BRA_PAIR_SEEDS, 2), TIES(1, BRA_PAIR_NEXT, 0)}},
    /* 2028 on (CBF announcement in the rules row bra-108): 2 groups of 14, the last phase in the model of 2027. */
    {2027, 2199, 2, 2, 4, {3, 3}, 0, {GROUPS(2, 4, BRA_PAIR_CROSS, 2), TIES(1, BRA_PAIR_NEXT, 0)}},
};
const int season_bra_third_form_count = (int)(sizeof season_bra_third_forms / sizeof season_bra_third_forms[0]);

const BraThirdForm *season_bra_third_form(int season)
{
    for (int i = 0; i < season_bra_third_form_count; i++)
        if (season >= season_bra_third_forms[i].first && season <= season_bra_third_forms[i].last)
            return &season_bra_third_forms[i];
    return NULL;
}

void season_bra_third_text(const BraThirdForm *f, char *out, int size)
{
    static const char *const pairs[] = {"next", "2012", "2015", "alternate", "cross", "seeds", "all"};
    int n = snprintf(out, (size_t)size, "%dg.%dm.q%d", f->groups, f->meetings, f->through);
    if (f->down[0] != f->down[1])
        n += snprintf(out + n, n < size ? (size_t)(size - n) : 0, ".d%d+%d", f->down[0], f->down[1]);
    else if (f->down[0])
        n += snprintf(out + n, n < size ? (size_t)(size - n) : 0, ".d%d", f->down[0]);
    for (int i = 0; i < BRA_THIRD_PHASES && f->phase[i].kind && n < size; i++) {
        const BraThirdPhase *p = &f->phase[i];
        if (p->kind == BRA_PH_TIES)
            n += snprintf(out + n, (size_t)(size - n), ">t%d.2%s.%s%s", p->count * 2, f->away ? "a" : "p",
                          pairs[p->pair], p->lucky ? ".lucky" : "");
        else
            n += snprintf(out + n, (size_t)(size - n), ">%dg%d.2m.%s", p->count, p->size, pairs[p->pair]);
        if (p->up && n < size) n += snprintf(out + n, (size_t)(size - n), ".u%d", p->count * p->up);
    }
}

/* The real group sizes of the seasons whose groups are not as even as they can be, from the group tables of the pages. */
static const struct { int season, n, size[16]; } REAL_SIZES[] = {
    {2001, 61, {5, 4, 3, 3, 4, 4, 4, 3, 4, 3, 4, 4, 4, 4, 4, 4}},
    {2003, 60, {3, 2, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4}},
};

int season_bra_third_sizes(const BraThirdForm *f, int season, int n, int *size)
{
    int g = f->groups, sum = 0;
    for (int k = 0; k < g; k++) size[k] = n / g + (k < n % g);
    for (size_t i = 0; i < sizeof REAL_SIZES / sizeof REAL_SIZES[0]; i++) {
        if (REAL_SIZES[i].season != season || g != 16 || n > REAL_SIZES[i].n) continue;
        for (int k = 0; k < g; k++) sum += size[k] = REAL_SIZES[i].size[k];
        /* Fewer clubs (the database lacks some, L28): the largest group gives one, the last of them first. */
        while (sum > n) {
            int big = 0;
            for (int k = 0; k < g; k++)
                if (size[k] >= size[big]) big = k;
            size[big]--, sum--;
        }
    }
    for (int k = 0; k < g; k++)
        if (size[k] < f->through || size[k] < 2) return 0;
    return 1;
}

int season_bra_third_ties(const BraThirdForm *f, const BraThirdPhase *p, int *out)
{
    /* group * 8 + place - 1, group A 0 to 3 and group B 8 to 11 */
    static const int t2012[8] = {3, 8, 2, 9, 10, 1, 11, 0}, t2015[8] = {11, 0, 2, 9, 3, 8, 10, 1};
    int n = 0;
    if (p->pair == BRA_PAIR_2012 || p->pair == BRA_PAIR_2015) {
        memcpy(out, p->pair == BRA_PAIR_2012 ? t2012 : t2015, sizeof t2012);
        return 8;
    }
    for (int g = 0; g + 1 < f->groups; g += 2) {
        out[n++] = g * 8 + 1, out[n++] = (g + 1) * 8;
        out[n++] = (g + 1) * 8 + 1, out[n++] = g * 8;
    }
    return n;
}

int season_bra_third_groups(const BraThirdPhase *p, int before, int *out)
{
    int n = 0;
    static const int cross[8] = {0, 2, 9, 11, 1, 3, 8, 10}, seeds[8] = {0, 3, 4, 7, 1, 2, 5, 6};
    if (p->pair == BRA_PAIR_CROSS || p->pair == BRA_PAIR_SEEDS) {
        memcpy(out, p->pair == BRA_PAIR_CROSS ? cross : seeds, sizeof cross);
        return 8;
    }
    if (p->pair == BRA_PAIR_ALTERNATE) {
        for (int g = 0; g + 3 < before; g += 4)
            for (int h = 0; h < 2; h++)
                for (int k = 0; k < 4; k++) out[n++] = (g + k) * 8 + ((k + h) & 1);
        return n;
    }
    for (int g = 0; g < before; g++)            /* NEXT (two groups make one of 4) and ALL */
        for (int k = 0; k < 2; k++) out[n++] = g * 8 + k;
    return n;
}

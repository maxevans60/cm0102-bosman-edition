/* Spain's third tier play-offs, the pure part (season_spa_po_plan.h). */
#include "season_spa_po_plan.h"

#include <stdio.h>
#include <string.h>

SpaPoForm season_spa_po_form(const char *t)
{
    SpaPoForm f = {FORM_NONE, 2, 0, LEVEL_AWAY, 0};
    if (!t) return f;
    if (strstr(t, "play two-legged ties for 4 places")) {
        f.form = FORM_P19;
    } else if (strstr(t, "group winners play two-legged ties, the 2 winners go up and play for the title")) {
        f.form = FORM_P20;
        f.title = 2;
    } else if (strstr(t, "single matches at neutral grounds") && strstr(t, "group winners meet for 2 places")) {
        f.form = FORM_P20;                              /* 2019/20 */
        f.legs = 1;
        f.no_playout = 1;
    } else if (strstr(t, "top 3 of each subgroup in promotion groups")) {
        f.form = FORM_S14;
        f.legs = 1;
        f.level = LEVEL_ET_HIGHER;
    } else if (strstr(t, "2nd to 5th of each group play off for 2 places")) {
        f.form = FORM_P21;
        f.legs = strstr(t, "single-match semi-finals") ? 1 : 2;
        f.title = strstr(t, "single-match final for the title") ? 1 : strstr(t, "two-legged final for the title") ? 2 : 0;
        f.level = strstr(t, "the better league position goes through") ? LEVEL_ET_HIGHER : LEVEL_NO_AWAY;
    }
    return f;
}

int season_spa_po_stages(const SpaPoForm *f)
{
    switch (f->form) {
    case FORM_P19: return 4;
    case FORM_P20: return f->title ? 4 : 3;
    case FORM_P21: return f->title ? 3 : 2;
    case FORM_S14: return 2;
    default: return 0;
    }
}

const char *season_spa_po_text(const SpaPoForm *f, char *out, size_t size)
{
    static const char *const level[3] = {"away", "pens", "place"};
    out[0] = 0;
    if (f->form != FORM_P20 && f->form != FORM_P21) return out;
    int n = snprintf(out, size, "%d.%d%s%s", f->form == FORM_P20 ? 16 : 8, f->legs, f->legs == 1 ? "n" : "",
                     f->legs == 1 && f->level == LEVEL_AWAY ? "pens" : level[f->level]);
    if (f->title && n > 0 && (size_t)n < size) snprintf(out + n, size - (size_t)n, ".title%d", f->title);
    return out;
}

int season_spa_po_first(int legs, int pa, int pb) { return legs == 1 ? pa <= pb : pa >= pb; }

typedef struct { int n, best_cost, best_same; const int *place, *group; int *out; int cur[8]; } PairSearch;

static void pair_step(PairSearch *p, unsigned used, int k, int cost, int same)
{
    if (k == p->n) {
        if (p->best_cost < 0 || cost < p->best_cost || (cost == p->best_cost && same < p->best_same)) {
            p->best_cost = cost, p->best_same = same;
            memcpy(p->out, p->cur, sizeof(int) * (size_t)p->n);
        }
        return;
    }
    int a = 0;
    while (used & 1u << a) a++;
    for (int b = a + 1; b < p->n; b++) {
        if (used & 1u << b) continue;
        int first = season_spa_po_first(1, p->place[a], p->place[b]);
        p->cur[k] = first ? a : b, p->cur[k + 1] = first ? b : a;
        pair_step(p, used | 1u << a | 1u << b, k + 2, cost + p->place[a] * p->place[b],
                  same + (p->group[a] == p->group[b]));
    }
}

void season_spa_po_pair(int n, const int *place, const int *group, int *out)
{
    /* The best v the worst, the next v the next: the pairs with the least sum of the products of their places. */
    PairSearch p = {n, -1, 0, place, group, out, {0}};
    if (n > 0 && n <= 8 && n % 2 == 0) pair_step(&p, 0, 0, 0, 0);
}

unsigned season_spa_po_one_flags(int home_place, int away_place)
{
    if (home_place == away_place) return 0x3u;
    return 0x2u | (home_place < away_place ? 0x800u : 0x1000u);
}

unsigned season_spa_po_second_flags(unsigned flags, int home_place, int away_place)
{
    return home_place == away_place ? flags | 0x1u : flags;
}

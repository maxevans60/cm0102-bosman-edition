/* See season_bra_pick.h. */
#include "season_bra_pick.h"

#include <stdlib.h>

static int rank_of(const BraPickClub *c, int known)
{
    if (known && c->down) return 3;
    if (!c->record) return 2;
    return known && !c->stayed ? 0 : 1;
}

static int by_rank0(const BraPickClub *x, const BraPickClub *y, int known)
{
    int a = rank_of(x, known), b = rank_of(y, known);
    if (a != b) return a - b;
    if (x->reputation != y->reputation) return y->reputation - x->reputation;
    return x->index - y->index;
}

static int cmp_known(const void *a, const void *b) { return by_rank0(a, b, 1); }
static int cmp_unknown(const void *a, const void *b) { return by_rank0(a, b, 0); }

void season_bra_pick_order(BraPickClub *c, int n, int known)
{
    qsort(c, (size_t)n, sizeof *c, known ? cmp_known : cmp_unknown);
}

int season_bra_pick_record(BraPickClub *c, int n, int known, int want)
{
    season_bra_pick_order(c, n, known);
    for (int i = 0; i < n; i++) c[i].record = i < want;
    return n < want ? n : want;
}

int season_bra_pick_class_acts(int have, int count, int known, int form)
{
    return have < count || (have > count && known && form);
}

int season_bra_pick_class_last(int n, int down) { return n > 0 && down >= 0 && down <= n ? n - down : -1; }

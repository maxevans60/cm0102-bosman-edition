/* Norway's play-off between the 1. divisjon and the top division: the plan (season_nor_plan.h). */
#include "season_nor_plan.h"

#include <stdio.h>

int season_nor_plan(int season, NorPlan *p)
{
    static const NorPlan three = {NOR_THREE, 3, 2, 0, {4, 2}, {2, 1}, {4, 0}, {0, 0}};
    static const NorPlan four = {NOR_FOUR, 4, 3, 0, {4, 2, 2}, {2, 1, 1}, {4, 0, 1}, {0, 0, 4}};
    static const NorPlan ladder = {NOR_LADDER, 4, 4, 0, {2, 2, 2, 2}, {1, 1, 1, 1}, {2, 1, 1, 1}, {0, 2, 3, 4}};
    if (season < 2008 || season == 2010) return 0;
    *p = season <= 2009 ? three : season <= 2017 ? four : ladder;
    p->final_better = season == 2017;
    return 1;
}

const char *season_nor_text(const NorPlan *p, int neutral, char *out, size_t size)
{
    /* U the top division's 14th, W0 the winner of the first tie; a the first club at home, h the better place, d drawn,
     * n neutral, 2a two legs with the first at the first club. */
    static const char *const first[] = {"3v6.1a,4v5.1a,W0vW1.1h", "Uv5.1a,3v4.1a,W0vW1.2a", "5v6.1a,4vW0.1a,3vW1.1a"};
    if (p->form == NOR_FOUR && !p->final_better) {
        snprintf(out, size, "3v6.1a,4v5.1a,W0vW1.1a,W2vU.2d");
        return out;
    }
    const char *last = p->form == NOR_THREE ? "" : neutral ? ",W2vU.1n" : ",W2vU.2d";
    snprintf(out, size, "%s%s", first[p->form], last);
    return out;
}

/* The pick, the cut and the fill of a state's record (0.7.4 slice 21c, season_bra_pick.h): 12 clubs in the record, a form of
 * 16, the class's 12, a form of 16 again, with two down and two up by the exchange each time. */
#include "season_bra_pick.h"

#include <stdio.h>
#include <string.h>

static int fails;
#define CHECK(x) do { if (!(x)) printf("line %d: %s\n", __LINE__, #x), fails++; } while (0)

static BraPickClub c[30];

static BraPickClub *of(uint32_t club)
{
    for (int i = 0; i < 30; i++)
        if (c[i].club == club) return &c[i];
    return NULL;
}

static int holds(void)
{
    int n = 0;
    for (int i = 0; i < 30; i++) n += c[i].record;
    return n;
}

/* The exchange: the two best of the lower record come up, then two of the record's clubs go down. */
static void exchange(uint32_t d1, uint32_t d2, uint32_t *up)
{
    for (int i = 0; i < 30; i++) c[i].stayed = c[i].record && c[i].club != d1 && c[i].club != d2, c[i].down = 0;
    for (int k = 0; k < 2; k++) {
        BraPickClub *best = NULL;
        for (int i = 0; i < 30; i++)
            if (!c[i].record && (!best || c[i].reputation > best->reputation)) best = &c[i];
        best->record = 1, up[k] = best->club;
    }
    of(d1)->record = of(d2)->record = 0;
    of(d1)->down = of(d2)->down = 1;
}

int main(void)
{
    uint32_t up[2];
    for (int i = 0; i < 30; i++)
        c[i] = (BraPickClub){.club = 100u + (uint32_t)i, .reputation = 9000 - 100 * ((i * 7) % 30), .index = i, .record = i < 12};
    /* fill: 12 to 16, the record's clubs all in */
    CHECK(season_bra_pick_record(c, 30, 0, 16) == 16 && holds() == 16);
    for (uint32_t k = 100; k < 112; k++) CHECK(of(k)->record);
    /* the best of the record goes down, two come up; cut to 12: those that came up play, the two down do not */
    uint32_t d1 = 100, d2 = 104;
    exchange(d1, d2, up);
    CHECK(holds() == 16);
    of(up[0])->reputation = 1, of(up[1])->reputation = 2;       /* the lowest: they play because they came up */
    CHECK(season_bra_pick_record(c, 30, 1, 12) == 12 && holds() == 12);
    CHECK(of(up[0])->record && of(up[1])->record && !of(d1)->record && !of(d2)->record);
    for (int i = 0; i < 30; i++)        /* the cut takes the best of those that stayed */
        for (int j = 0; j < 30; j++)
            if (c[i].stayed && c[j].stayed && c[i].record && !c[j].record) CHECK(c[i].reputation >= c[j].reputation);
    /* 12 to 16 again: the clubs that just went down are not among the four fillers while others are left */
    uint32_t e1 = up[0], e2 = 0;
    for (int i = 0; i < 30 && !e2; i++)
        if (c[i].record && c[i].club != e1) e2 = c[i].club;
    exchange(e1, e2, up);
    CHECK(season_bra_pick_record(c, 30, 1, 16) == 16 && holds() == 16);
    CHECK(!of(e1)->record && !of(e2)->record);
    /* with no other club left, they fill */
    CHECK(season_bra_pick_record(c, 30, 1, 30) == 30 && of(e1)->record && of(e2)->record);
    CHECK(season_bra_pick_record(c, 10, 1, 16) == 10);
    /* the class's edition: filled when short, cut only after a form, left alone otherwise */
    CHECK(season_bra_pick_class_acts(12, 17, 0, 0) && season_bra_pick_class_acts(12, 17, 1, 1));
    CHECK(season_bra_pick_class_acts(16, 12, 1, 1));
    CHECK(!season_bra_pick_class_acts(16, 12, 1, 0) && !season_bra_pick_class_acts(16, 12, 0, 1));
    CHECK(!season_bra_pick_class_acts(12, 12, 1, 1));
    /* its list: the last rows go down */
    CHECK(season_bra_pick_class_last(12, 2) == 10 && season_bra_pick_class_last(17, 0) == 17);
    CHECK(season_bra_pick_class_last(12, 13) == -1 && season_bra_pick_class_last(0, 0) == -1 &&
          season_bra_pick_class_last(12, -1) == -1);
    printf("season_bra_pick: %d faults\n", fails);
    return fails != 0;
}

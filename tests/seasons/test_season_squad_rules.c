/* The squad registration rules (issue 312): season_squad_rules.c. */
#include "season_squad_rules.h"

#include <stdio.h>
#include <string.h>

static int fails;
#define CHECK(x) do { if (!(x)) { printf("FAIL line %d: %s\n", __LINE__, #x); fails++; } } while (0)

static int listed(const SquadMan *m, int n, int home_grown)
{
    int c = 0;
    for (int i = 0; i < n; i++) c += m[i].listed && (home_grown < 0 || m[i].home_grown == home_grown);
    return c;
}

int main(void)
{
    int club = -1;
    CHECK(squad_uefa_minimum(2005, &club) == 0 && club == 0);
    CHECK(squad_uefa_minimum(2006, &club) == 4 && club == 2);
    CHECK(squad_uefa_minimum(2007, &club) == 6 && club == 3);
    CHECK(squad_uefa_minimum(2025, &club) == 8 && club == 4);

    CHECK(squad_under_21(1989, 2010) && !squad_under_21(1988, 2010));

    /* born March 1990: turns 21 in March 2011, season 2010. Born September 1990: season 2011. */
    CHECK(squad_youth_season(2010, 1990, 70) && !squad_youth_season(2011, 1990, 70));
    CHECK(squad_youth_season(2011, 1990, 260) && !squad_youth_season(2012, 1990, 260));
    CHECK(squad_youth_season(2004, 1990, 70) && !squad_youth_season(2003, 1990, 70));
    CHECK(squad_youth_season(2005, 1990, 260) && !squad_youth_season(2004, 1990, 260));
    CHECK(!squad_youth_season(2010, 0, 0));

    SquadYouth t = {0, 0, 0};
    squad_youth_add(&t, 2007, 1990, 70, 1, 1);
    squad_youth_add(&t, 2007, 1990, 70, 1, 1);      /* a second row of one season counts once */
    squad_youth_add(&t, 2008, 1990, 70, 1, 1);
    CHECK(!squad_home_grown(&t, 0) && !squad_club_trained(&t));
    CHECK(squad_home_grown(&t, 1));                 /* thin data: a national */
    squad_youth_add(&t, 2009, 1990, 70, 1, 0);
    CHECK(squad_home_grown(&t, 0) && !squad_club_trained(&t));
    SquadYouth away = {0, 0, 0};
    squad_youth_add(&away, 2007, 1990, 70, 0, 0);
    CHECK(!squad_home_grown(&away, 1));             /* a national trained abroad */

    /* 30 seniors, 4 home-grown with the lowest ability: 17 others and the 4. */
    SquadMan m[30];
    memset(m, 0, sizeof m);
    for (int i = 0; i < 30; i++) m[i] = (SquadMan){(uint32_t)i, i < 4 ? 50 : 100 + i, 0, i < 4, 1, 0};
    squad_list(m, 30, SQUAD_LIST, SQUAD_PL_NOT_HOME_GROWN, SQUAD_LIST);
    CHECK(listed(m, 30, -1) == 21 && listed(m, 30, 0) == 17 && listed(m, 30, 1) == 4);
    /* 30 home-grown: 25 places. */
    for (int i = 0; i < 30; i++) m[i] = (SquadMan){(uint32_t)i, 100, 0, 1, 1, 0};
    squad_list(m, 30, SQUAD_LIST, SQUAD_PL_NOT_HOME_GROWN, SQUAD_LIST);
    CHECK(listed(m, 30, -1) == 25);
    /* UEFA: association-trained players fill at most 4 of the home-grown places. */
    for (int i = 0; i < 30; i++) m[i] = (SquadMan){(uint32_t)i, 100 + i, 0, i < 10, 0, 0};
    squad_list(m, 30, SQUAD_LIST, 17, 21);
    CHECK(listed(m, 30, -1) == 21);
    /* A registered player keeps his place before a better one. */
    m[0] = (SquadMan){1, 10, 1, 1, 1, 0};
    m[1] = (SquadMan){2, 200, 0, 1, 1, 0};
    squad_list(m, 2, 1, 17, 21);
    CHECK(m[0].id == 1 && m[0].listed && !m[1].listed);

    printf("season squad rules: %s\n", fails ? "FAIL" : "PASS");
    return fails != 0;
}

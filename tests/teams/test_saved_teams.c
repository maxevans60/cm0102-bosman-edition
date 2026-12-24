/* The saved teams file of issue 67 (saved_teams_file.h): names, put and replace, the limit, and a write read back. */
/* The checks and their calls both sit in assert. A Release build (-DNDEBUG) must not drop them, so keep assert on. */
#undef NDEBUG
#include <assert.h>
#include "saved_teams_file.h"

#include <assert.h>
#include <stdio.h>

static SavedTeam team(const char *name, int club, int team_index, int first)
{
    SavedTeam t;
    memset(&t, 0, sizeof t);
    st_clean_name(name, t.name);
    t.club = club;
    t.team = team_index;
    t.captain = 3;
    for (int s = 0; s < ST_SLOTS; s++) t.staff[s] = s < 16 ? first + s : -1;
    return t;
}

int main(void)
{
    char n[ST_NAME];
    st_clean_name("  First\tXI \n", n);
    assert(!strcmp(n, "First XI"));
    st_clean_name("   ", n);
    assert(!n[0]);
    st_clean_name("Abcdefghijklmnopqrstuvwxyz", n);
    assert(strlen(n) == ST_NAME - 1);

    SavedTeams st;
    memset(&st, 0, sizeof st);
    SavedTeam a = team("First XI", 7, 0, 100), b = team("Reserve XI", 7, 0, 200), c = team("first xi", 7, 0, 300);
    assert(st_put(&st, &a) == 0 && st_put(&st, &b) == 1);
    assert(st_put(&st, &c) == 0 && st.n == 2 && st.t[0].staff[0] == 300);       /* same name, any case: replaced */
    SavedTeam other = team("First XI", 8, 0, 400);
    assert(st_put(&st, &other) == 2 && st.n == 3);                             /* another club keeps its own */
    int idx[ST_MAX];
    assert(st_of_club(&st, 7, 0, idx, ST_MAX) == 2 && idx[0] == 0 && idx[1] == 1);
    assert(st_of_club(&st, 7, 1, idx, ST_MAX) == 0);
    SavedTeam empty = team("", 7, 0, 1);
    assert(st_put(&st, &empty) < 0);

    for (int i = 2; i < ST_CLUB; i++) {                                         /* club 7 has 2: fill to ST_CLUB */
        char name[16];
        snprintf(name, sizeof name, "T%d", i);
        SavedTeam t = team(name, 7, 0, i);
        assert(st_put(&st, &t) == st.n - 1);
    }
    SavedTeam full = team("One more", 7, 0, 1), reserves = team("One more", 7, 1, 1);
    assert(st_put(&st, &full) < 0 && st.n == ST_CLUB + 1);                     /* the club and team are full */
    assert(st_put(&st, &a) == 0);                                              /* a name of theirs is still replaced */
    assert(st_put(&st, &reserves) == ST_CLUB + 1);                             /* the reserves count apart */
    st_remove(&st, ST_CLUB + 1);
    st_remove(&st, 1);
    assert(st.n == ST_CLUB && !strcmp(st.t[1].name, "First XI") && st.t[1].club == 8);
    while (st.n < ST_MAX) {                                                    /* the game's cap: other clubs */
        char name[16];
        snprintf(name, sizeof name, "C%d", st.n);
        SavedTeam t = team(name, 100 + st.n, 0, 1);
        assert(st_put(&st, &t) == st.n - 1);
    }
    SavedTeam last = team("Last", 999, 0, 1);
    assert(st_put(&st, &last) < 0 && st.n == ST_MAX);

    FILE *f = tmpfile();
    assert(f);
    st_write(f, &st);
    fputs("team\tbad line\n", f);
    fputs("team\tX\t1\t2\t0\t1 2 3\n", f);                                      /* team 2 and too few ids */
    rewind(f);
    SavedTeams back;
    assert(st_read(f, &back) == 2);
    fclose(f);
    assert(back.n == st.n);
    assert(!memcmp(&back, &st, sizeof st));

    SavedTeam cap = team("Captain", 7, 0, 100);
    cap.captain = 4;
    int32_t now[ST_SLOTS];
    for (int s = 0; s < ST_SLOTS; s++) now[s] = cap.staff[s];
    assert(st_captain_slot(&cap, now) == 4);                                   /* he plays: captain again */
    now[4] = 999;
    assert(st_captain_slot(&cap, now) == -1);                                  /* skipped: the captain stays */
    cap.captain = -1;
    assert(st_captain_slot(&cap, now) == -1);                                  /* none saved */
    cap.captain = 15;
    now[15] = cap.staff[15];
    assert(st_captain_slot(&cap, now) == 15);                                  /* a substitute may be captain */
    SavedTeam parsed;
    assert(st_parse_line("team\tC\t7\t0\t15\t1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20\n", &parsed) &&
           parsed.captain == 15);
    assert(!st_parse_line("team\tC\t7\t0\t20\t1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20\n", &parsed));

    char p[64];
    assert(st_path("/a/b/Game.sav", p, sizeof p) && !strcmp(p, "/a/b/Game.teams"));
    assert(st_path("/a/b/Game.SAV", p, sizeof p) && !strcmp(p, "/a/b/Game.teams"));
    assert(st_path("Game", p, sizeof p) && !strcmp(p, "Game.teams"));
    assert(!st_path("/a/very/long/path/name.sav", p, 8));
    printf("saved teams file: all checks pass\n");
    return 0;
}

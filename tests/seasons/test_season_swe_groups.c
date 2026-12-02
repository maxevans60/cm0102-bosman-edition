/* The plan of the Swedish third tier in two groups (issue 106, season_swe_groups_plan.c). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "season_swe_groups_plan.h"

static int fails;

static void check(int got, int want, const char *what)
{
    if (got == want) return;
    fprintf(stderr, "FAIL %s: got %d, want %d\n", what, got, want);
    fails++;
}

static void plan(const char *split, int clubs, int up, int down, int on, int size, int up_each, int down_each)
{
    SweGroupsPlan p;
    memset(&p, 0, sizeof p);
    check(season_swe_groups_plan(split, clubs, up, down, &p), on, split);
    if (!on) return;
    check(p.clubs, clubs, "clubs");
    check(p.size, size, "size");
    check(p.rounds, 2 * (size - 1), "rounds");
    check(p.up, up_each, "up of a group");
    check(p.down, down_each, "down of a group");
}

static void playoffs(const char *text, int up, int down)
{
    int u, d;
    season_swe_groups_playoffs(text, &u, &d);
    check(u, up, "runners-up play");
    check(d, down, "relegation play-off");
}

/* The form of a row of the form table. */
static void form(int season, const char *text, const char *want)
{
    char got[SWE_PO_TEXT];
    int on = season_swe_po_text(season, text, got);
    if (on == (want[0] != 0) && !strcmp(got, want)) return;
    fprintf(stderr, "FAIL form %d: got %s, want %s\n", season, got, want);
    fails++;
}

#define UP_TEXT "Runners-up play the Superettan 13th and 14th"
#define LOWER_TEXT UP_TEXT "; 13th of each group plays a relegation play-off against Division 2 clubs."

/* The form that the form table (argv[1]) gives each row of the rules table of Sweden (argv[2]). */
static void rows(const char *forms, const char *rules)
{
    static char line[16384], text[16384];
    FILE *r = fopen(rules, "r");
    int n = 0;
    while (r && fgets(line, sizeof line, r)) {
        char *c = line, *col[12];
        int k = 0;
        for (; k < 12 && c; k++) {
            col[k] = c;
            if ((c = strchr(c, '\t'))) *c++ = 0;
        }
        int season = k == 12 ? atoi(col[1]) : 0;
        if (k < 12 || strcmp(col[4], "swe_second") || season < 2005) continue;
        char want[64] = "", found[64], file[32];
        int a, b;
        FILE *f = fopen(forms, "r");
        while (f && fgets(text, sizeof text, f))
            if (sscanf(text, "%31s %d %d %63s", file, &a, &b, found) == 4 && !strcmp(file, "swe_second") && season >= a &&
                season <= b)
                strcpy(want, found);
        if (f) fclose(f);
        form(season, col[11], want);
        n++;
    }
    if (r) fclose(r);
    check(n, 23, "rows of two groups");
}

int main(int argc, char **argv)
{
    /* Audit I of 0.7.4 (M6, M7): the group of the 13th's opponent in the real 2006 and 2008 to 2025, and the ties. */
    static const char real[] = "S-NSNNNSNSNSNSNSNSNS";
    for (int i = 0; real[i]; i++)
        if (real[i] != '-') check(season_swe_po_group13(2005 + i), real[i] == 'S', "the group of the 13th's opponent");
    form(2015, UP_TEXT "; 11th of each group plays a relegation play-off.", "N2vA13.2,S2vA14.2,D2vN11.2,D2vS11.2");
    form(2016, UP_TEXT " over two legs.", "S2vA13.2,N2vA14.2");
    form(2018, LOWER_TEXT, "S2vA13.2,N2vA14.2,D2vN13.2,D2vS13.2");
    form(2019, UP_TEXT "; the 13th of the two groups play each other in a relegation play-off.",
         "N2vA13.2,S2vA14.2,S13vN13.2");
    form(2006, "none", "");
    playoffs(UP_TEXT "; the 13th of the two groups play each other in a relegation play-off.", 1, 2);
    if (argc > 2) rows(argv[1], argv[2]);
    /* 0.7.4 slice 16: the texts of rows den-swe-190, -196, -250, -256 and -322. */
    playoffs("Runners-up play the Superettan 13th and 14th over two legs.", 1, 0);
    playoffs("none", 0, 0);
    playoffs("Runners-up play the Superettan 13th and 14th; 11th of each group plays a relegation play-off.", 1, 1);
    playoffs("Runners-up play the Superettan 13th and 14th; 13th of each group plays a relegation play-off against "
             "Division 2 clubs.", 1, 1);
    playoffs("Group winners play promotion play-offs for Superettan; 10th of each group plays a relegation play-off "
             "against Division 3 clubs.", 0, 1);
    playoffs(NULL, 0, 0);
    /* Rows of the rules table: den-swe-184 (2004/05), den-swe-190, den-swe-196, den-swe-262. */
    plan("6 regional groups of 12", 72, 18, 12, 0, 0, 0, 0);
    plan("2 groups of 14 (Norra, S\xc3\xb6" "dra)", 28, 2, 6, 1, 14, 1, 3);
    plan("2 groups of 14 (Norra, S\xc3\xb6" "dra)", 28, 4, 4, 1, 14, 2, 2);
    plan("2 groups of 16 (Norra, S\xc3\xb6" "dra)", 32, 2, 6, 1, 16, 1, 3);
    /* A row that does not add up, or has no text, keeps the class's six groups. */
    plan("2 groups of 16 (Norra, S\xc3\xb6" "dra)", 28, 2, 6, 0, 0, 0, 0);
    plan("2 groups of 1", 2, 0, 0, 0, 0, 0, 0);
    plan(NULL, 28, 2, 6, 0, 0, 0, 0);
    plan("unknown", 28, 2, 6, 0, 0, 0, 0);

    /* The deal: the most northern half goes to Norra, a tie keeps the club order. */
    int north[6] = {5, -3, 40, 5, -20, 0}, group[6];
    season_swe_groups_deal(north, 6, 3, group);
    int want[6] = {0, 1, 0, 0, 1, 1};
    for (int i = 0; i < 6; i++) check(group[i], want[i], "group of a club");

    if (fails) return 1;
    puts("season_swe_groups: pass");
    return 0;
}

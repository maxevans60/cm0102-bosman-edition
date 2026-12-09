/* The plans of the Greek and Croatian play-offs (0.7.4 slice 14): season_gre_po_plan.c and season_cro_po_plan.c, against
 * the rules rows (argv[1]: docs/research/rules-0.6.0), the form table (argv[2]) and the start points of the season pages. */
#include "season_cro_po.h"
#include "season_gre_po_plan.h"
#include "season_po_plan.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failed;

static void same(const char *what, int season, int got, int want)
{
    if (got == want) return;
    fprintf(stderr, "FAIL %s %d: got %d, want %d\n", what, season, got, want);
    failed = 1;
}

static void starts(const char *what, const int *got, const int *want, int n)
{
    for (int i = 0; i < n; i++) same(what, i, got[i], want[i]);
}

static void europe(int season, int a, int b, int c, int d, int wa, int wb, int wc, int wd)
{
    int p[4] = {a, b, c, d}, w[4] = {wa, wb, wc, wd}, s[4];
    season_po_group_start(p, 4, season_gre_po_europe_divisor(season), s);
    starts("European group", s, w, 4);
}

/* Column c of a tab separated line, in place. */
static char *column(char *line, int c)
{
    while (c-- > 0 && line)
        if ((line = strchr(line, '\t'))) line++;
    return line;
}

/* The form text of a file and season in the form table, or NULL. */
static const char *wanted(const char *path, const char *file, int season)
{
    static char line[8192];
    static char form[256];
    const char *found = NULL;
    FILE *f = fopen(path, "r");
    while (f && !found && fgets(line, sizeof line, f)) {
        char name[64];
        int a, b;
        if (sscanf(line, "%63s %d %d %255s", name, &a, &b, form) != 4) continue;
        if (!strcmp(name, file) && season >= a && season <= b) found = form;
    }
    if (f) fclose(f);
    return found;
}

static void rows(const char *dir, const char *nation, const char *forms)
{
    char path[1024], line[16384];
    int held = 0, greek = !strcmp(nation, "gre");
    snprintf(path, sizeof path, "%s/%s.tsv", dir, nation);
    FILE *f = fopen(path, "r");
    if (!f) {
        fprintf(stderr, "FAIL no %s\n", path);
        failed = 1;
        return;
    }
    while (fgets(line, sizeof line, f)) {
        char copy[16384], *c;
        strcpy(copy, line);
        char *file = column(copy, 4), *text = column(line, 11);
        int season = (c = column(line, 1)) ? atoi(c) : 0;
        if (!file || !text) continue;
        file[strcspn(file, "\t")] = 0;
        text[strcspn(text, "\t")] = 0;
        char buf[GRE_PO_TEXT + CRO_PO_TEXT];
        const char *got = NULL, *want = wanted(forms, file, season);
        if (greek) {
            if (season_gre_po_text(season_gre_po_form(file, season, text), season, buf)) got = buf;
        } else if (!strncmp(file, "cro_a2", 6)) {
            if (season_cro_po_text(season, season_cro_po_form(season, text), buf)) got = buf;
        }
        held += got != NULL;
        if ((got == NULL) != (want == NULL) || (got && strcmp(got, want))) {
            fprintf(stderr, "FAIL %s %d: the plan %s, the form table %s\n", file, season, got ? got : "-", want ? want : "-");
            failed = 1;
        }
    }
    fclose(f);
    /* 10 of gre_prm; 2009 and 2010 (0.8.3), and both groups of 2013, 2014 and 2021; both groups of 2001 to 2005
     * (2005 since 0.8.3). */
    same(nation, 0, held, greek ? 18 : 10);
}

int main(int argc, char **argv)
{
    /* The start points of the European groups (the season pages). */
    europe(2007, 68, 66, 50, 45, 8, 7, 2, 0);
    europe(2008, 63, 61, 55, 49, 3, 2, 1, 0);
    europe(2009, 64, 62, 53, 46, 4, 3, 1, 0);
    europe(2010, 60, 50, 48, 47, 3, 1, 0, 0);
    europe(2011, 66, 50, 50, 48, 4, 0, 0, 0);
    europe(2012, 62, 56, 46, 44, 4, 2, 0, 0);
    europe(2013, 69, 66, 66, 58, 2, 2, 2, 0);       /* PAOK's 2 less a penalty of 3 */
    europe(2014, 66, 65, 59, 54, 2, 2, 1, 0);
    europe(2016, 61, 57, 53, 52, 2, 1, 0, 0);

    /* The second tier's groups of 4 (divisor 4): 2009/10 up and down, 2010/11, 2011/12, 2012/13. */
    static const int g4[5][2][4] = {{{62, 53, 52, 50}, {3, 1, 1, 0}}, {{41, 40, 39, 34}, {2, 2, 1, 0}},
                                    {{69, 60, 56, 52}, {4, 2, 1, 0}}, {{64, 61, 60, 57}, {2, 1, 1, 0}},
                                    {{73, 73, 71, 68}, {1, 1, 1, 0}}};
    for (int k = 0; k < 5; k++) {
        int s[4];
        season_po_group_start(g4[k][0], 4, 4, s);
        starts("group of 4", s, g4[k][1], 4);
    }
    /* The joint groups: 2013/14 North and South, 2014/15 North and South. */
    static const int j4[2][2][4] = {{{59, 56, 51, 48}, {6, 2, 0, 0}}, {{56, 48, 46, 44}, {6, 1, 0, 0}}};
    static const int j3[2][2][3] = {{{57, 45, 45}, {7, 0, 0}}, {{65, 46, 45}, {10, 0, 0}}};
    for (int k = 0; k < 2; k++) {
        int s[4];
        season_gre_po_promotion_start(j4[k][0], 4, s);
        starts("promotion round of 8", s, j4[k][1], 4);
        season_gre_po_promotion_start(j3[k][0], 3, s);
        starts("promotion round of 6", s, j3[k][1], 3);
    }
    static const int r6[2][2][6] = {{{39, 32, 30, 30, 29, 29}, {6, 2, 1, 1, 0, 0}}, {{41, 40, 35, 33, 26, 23}, {8, 6, 4, 3, 0, 0}}};
    for (int k = 0; k < 2; k++) {
        int s[6];
        season_gre_po_relegation_start(r6[k][0], 6, s);
        starts("relegation group", s, r6[k][1], 6);
    }

    /* The ties of one group: legs, ground and host. */
    static const int ties[][4] = {{2002, 1, 1, 0}, {2003, 1, 1, 0}, {2018, 2, 0, 0}, {2019, 2, 0, 1}, {2020, 2, 0, 0}};
    for (int k = 0; k < 5; k++) {
        int legs, neutral, upper;
        same("tie", ties[k][0], season_gre_po_tie(ties[k][0], &legs, &neutral, &upper), 1);
        same("legs", ties[k][0], legs, ties[k][1]);
        same("neutral", ties[k][0], neutral, ties[k][2]);
        same("upper first", ties[k][0], upper, ties[k][3]);
    }
    /* A changed text has no form. */
    same("changed text", 2013, season_gre_po_form("gre_second", 2013, "none"), GRE_PO_NONE);
    same("changed text", 2003, season_cro_po_form(2003, "none"), 0);
    /* 2005/06 (rows gre-pol-cro-356, -383): the rows give the form of 2004/05 (0.8.3, issue 156, decision P1-1), so the
     * ties are played. A row with the text "none" keeps form 3 (no ties, no form text). */
    CroPoPlan cp;
    char ct[CRO_PO_TEXT];
    same("2005/06", 2005, season_cro_po_form(2005, "none"), 3);
    same("2005/06 plan", 2005, season_cro_po_plan(2005, 3, &cp), 0);
    same("2005/06 text", 2005, season_cro_po_text(2005, 3, ct), 0);
    same("2005/06 text of 2004/05", 2005, season_cro_po_form(2005, "1st of play-off group: promotion play-off"), 2);
    same("2005/06 plan of 2004/05", 2005, season_cro_po_plan(2005, 2, &cp), 1);
    same("2005/06 form text", 2005, season_cro_po_text(2005, 2, ct), 1);
    same("2005/06 form text value", 2005, strcmp(ct, "N1vS1.2f,LvA11.2a"), 0);
    same("2010/11 play-out group", 2010,
         season_gre_po_form("gre_second", 2010, "3rd-6th: promotion play-off group (one place); 13th-16th: relegation play-out group (one place)"),
         GRE_PO_2009);
    static const int counts[] = {0, 2, 3, 3, 4, 3};
    for (int f = GRE_PO_NONE; f <= GRE_PO_2021; f++) same("stage count", f, season_gre_po_count((GrePoForm)f), counts[f]);
    /* 14 weekly rounds and the tie; 10 weekly rounds. The weekly rounds start at most 8 days after the last round. */
    same("need days 2013/14", 2013, season_gre_po_need_days(GRE_PO_2013), 8 + 91 + 2 + 1 + 4);
    same("need days 2014/15", 2014, season_gre_po_need_days(GRE_PO_2014), 8 + 63 + 2);
    same("need days 2021/22", 2021, season_gre_po_need_days(GRE_PO_2021), 0);
    if (argc > 2) {
        rows(argv[1], "gre", argv[2]);
        rows(argv[1], "cro", argv[2]);
    }
    if (!failed) printf("season_gre_cro_po: ok\n");
    return failed;
}

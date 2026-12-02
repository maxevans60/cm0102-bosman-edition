/* The plans of the Turkish third tier by season (0.7.4 slice 17b, S11): season_tur_b_plan.c against the form texts of
 * tools/seasons/play_off_forms.tsv (from the sources) and the counts of the rules rows. */
#include "season_tur_b_plan.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failed;

static void same(const char *what, int y, int got, int want)
{
    if (got == want) return;
    fprintf(stderr, "FAIL %s %d: got %d, want %d\n", what, y, got, want);
    failed = 1;
}

/* Column i of a tab line (in place), or "". */
static char *col(char *line, int i)
{
    for (; i > 0 && line; i--) {
        line = strchr(line, '\t');
        if (line) line++;
    }
    return line ? line : (char *)"";
}

static void forms(const char *path)
{
    char line[8192];
    int seen[2100] = {0};
    FILE *fp = fopen(path, "rb");
    if (!fp) { fprintf(stderr, "FAIL no %s\n", path); failed = 1; return; }
    while (fgets(line, sizeof line, fp)) {
        if (strncmp(line, "tur_second_b\t", 13)) continue;
        int a = atoi(col(line, 1)), b = atoi(col(line, 2));
        char want[128], got[128];
        snprintf(want, sizeof want, "%.*s", (int)strcspn(col(line, 3), "\t\r\n"), col(line, 3));
        for (int y = a; y <= b; y++) {
            const TurBForm *f = season_tur_b_form(y);
            if (!f) { fprintf(stderr, "FAIL no form %d\n", y); failed = 1; continue; }
            season_tur_b_text(f, got, sizeof got);
            if (strcmp(got, want)) { fprintf(stderr, "FAIL form %d: %s, want %s\n", y, got, want); failed = 1; }
            seen[y] = 1;
        }
    }
    fclose(fp);
    for (int y = 2001; y <= 2027; y++) {
        const TurBForm *f = season_tur_b_form(y);
        same("has a text", y, seen[y], f && f->kind != TUR_B_ZONES);
    }
}

/* The club count (column 8) and the first number of the down text (column 10) of each row with a form. */
static void rows(const char *path)
{
    static char line[65536];
    int n = 0;
    FILE *fp = fopen(path, "rb");
    if (!fp) { fprintf(stderr, "FAIL no %s\n", path); failed = 1; return; }
    while (fgets(line, sizeof line, fp)) {
        if (strncmp(col(line, 4), "tur_second_b\t", 13)) continue;
        int y = atoi(col(line, 1)), clubs = atoi(col(line, 8)), down = atoi(col(line, 10)), d = 0;
        const TurBForm *f = season_tur_b_form(y);
        if (!clubs) continue;
        same("clubs", y, season_tur_b_total(y), clubs);
        for (int g = 0; f && g < f->groups; g++) d += f->down[g];
        if (f) same("down", y, d, down), n++;
    }
    fclose(fp);
    same("rows", 0, n, 23);
}

int main(int argc, char **argv)
{
    same("the class's seasons", 2001, season_tur_b_form(2001) != NULL, 0);
    same("the class's seasons", 2006, season_tur_b_form(2006) != NULL, 0);
    same("the class's seasons", 2007, season_tur_b_form(2007) != NULL, 0);
    for (int y = 2001; y <= 2028; y++) {
        const TurBForm *f = season_tur_b_form(y);
        if (!f) continue;
        int first[TUR_B_PHASES], last[TUR_B_PHASES], n = season_tur_b_phases(f, first, last), next = f->groups - 1;
        for (int p = 0; p < n; p++) {
            same("a phase follows the last", y, first[p], next);
            same("a phase has a stage", y, last[p] >= first[p], 1);
            next = last[p] + 1;
        }
        same("fewer stages than the live mark", y, next < TUR_B_LIVE, 1);
        same("a later stage or none", y, n > 0, f->kind != TUR_B_ZONES);
        /* The settled count equals the zones' 2 only for the drawn knockout, which engine() tells by the stage's type. */
        if (n && next == 2) same("2 stages", y, f->draw, 8);
        /* The settled count equals the class's 11 only for the class's own layout (five groups, six stages, one). */
        if (next == 11) same("11 stages", y, f->kind == TUR_B_STAGES && f->groups == 5, 1);
        for (int g = 0; g < f->groups; g++) {
            same("group size", y, f->size[g] > 1 && f->size[g] <= TUR_B_MAX_GROUP, 1);
            same("the dates hold the rounds", y, season_tur_b_rounds(f->size[g]) <= 38, 1);
            if (f->kind == TUR_B_STAGES) {
                same("autumn rounds", y, season_tur_b_rounds(f->size[g]) <= 22, 1);
                same("spring rounds", y, season_tur_b_rounds(f->size[g] - f->top[g]) <= 18, 1);
            }
        }
        /* The clubs of the list (season_tur_b_table.c) never exceed the real group. */
        int in[TUR_B_GROUPS] = {0};
        for (int i = 0; i < season_tur_b_club_count; i++)
            if (season_tur_b_clubs[i].season == y) in[season_tur_b_clubs[i].group]++;
        for (int g = 0; g < f->groups && season_tur_b_listed(y); g++) same("listed clubs", y, in[g] > 5 && in[g] <= f->size[g], 1);
    }
    same("ladder", 2005, season_tur_b_ladder(season_tur_b_form(2005)), 16);
    same("ladder", 2009, season_tur_b_ladder(season_tur_b_form(2009)), 8);
    same("ladder", 2011, season_tur_b_ladder(season_tur_b_form(2011)), 8);
    same("ladder", 2016, season_tur_b_ladder(season_tur_b_form(2016)), 8);
    same("ladder", 2023, season_tur_b_ladder(season_tur_b_form(2023)), 10);
    same("a listed name", 2002, season_tur_b_group_of(2002, "Karsiyaka"), 0);
    same("a part of a name", 2002, season_tur_b_group_of(2002, "Karsiy"), -1);
    if (argc > 2) forms(argv[1]), rows(argv[2]);
    if (!failed) printf("ok\n");
    return failed;
}

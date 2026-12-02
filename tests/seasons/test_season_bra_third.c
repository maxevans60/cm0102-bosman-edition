/* The forms of the Serie C (0.7.4 slice 21b): season_bra_third_plan.c. The texts are those of play_off_forms.tsv (the
 * path is the argument), so the plan and the table cannot differ. */
#include "season_bra_third.h"

#include <stdio.h>
#include <string.h>

static int failed;

static void same(const char *what, int got, int want)
{
    if (got == want) return;
    fprintf(stderr, "FAIL %s: got %d, want %d\n", what, got, want);
    failed = 1;
}

static void forms_file(const char *path)
{
    FILE *f = fopen(path, "r");
    char line[1024], form[128], text[128];
    int first, last, rows = 0;
    while (f && fgets(line, sizeof line, f)) {
        if (sscanf(line, "bra_nat_third\t%d\t%d\t%127s", &first, &last, form) != 3) continue;
        for (int s = first; s <= last; s++, rows++) {
            season_bra_third_text(season_bra_third_form(s), text, sizeof text);
            if (strcmp(text, form)) {
                fprintf(stderr, "FAIL form %d: %s, the table %s\n", s, text, form);
                failed = 1;
            }
        }
    }
    if (f) fclose(f);
    same("rows 2001 to 2027", rows, 27);
}

/* The clubs through each phase fit the next. */
static void chain(int season, int n)
{
    const BraThirdForm *f = season_bra_third_form(season);
    int size[BRA_THIRD_GROUPS_MAX], sum = 0, left = f->groups * f->through, out[64], before = f->groups;
    if (f->groups > 1) {
        same("sizes", season_bra_third_sizes(f, season, n, size), 1);
        for (int g = 0; g < f->groups; g++) sum += size[g];
        same("clubs of the groups", sum, n);
    }
    for (int p = 0; p < BRA_THIRD_PHASES && f->phase[p].kind; p++) {
        const BraThirdPhase *ph = &f->phase[p];
        same("clubs of the phase", ph->count * ph->size, left + ph->lucky);
        int k = -1;
        if (ph->kind == BRA_PH_TIES && !p) k = season_bra_third_ties(f, ph, out);
        if (ph->kind == BRA_PH_GROUPS && (!p || f->phase[p - 1].kind == BRA_PH_GROUPS))
            k = season_bra_third_groups(ph, before, out);
        if (k >= 0) {
            same("places", k, ph->count * ph->size);
            for (int i = 0; i < k; i++)
                for (int j = 0; j < i; j++) same("a place twice", out[i] == out[j], 0);
        }
        before = ph->count;
        left = ph->kind == BRA_PH_TIES ? ph->count : ph->count * (p + 1 < BRA_THIRD_PHASES && f->phase[p + 1].kind ==
                                                                  BRA_PH_TIES ? 1 : 2);
    }
}

int main(int argc, char **argv)
{
    static const int clubs[27] = {61, 93, 60, 63, 63, 64, 63, 20, 20, 20, 20, 21, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20,
                                  20, 20, 24, 28};
    if (argc > 1) forms_file(argv[1]);
    for (int s = 2001; s <= 2027; s++) chain(s, clubs[s - 2001]);
    chain(2001, 54);                    /* a database that lacks clubs */
    chain(2002, 79);
    chain(2003, 47);
    int size[BRA_THIRD_GROUPS_MAX];
    season_bra_third_sizes(season_bra_third_form(2001), 2001, 61, size);
    same("2002 group 1", size[0], 5);
    same("2002 group 8", size[7], 3);
    season_bra_third_sizes(season_bra_third_form(2003), 2003, 60, size);
    same("2004 group 2", size[1], 2);
    season_bra_third_sizes(season_bra_third_form(2004), 2004, 60, size);
    same("2005 with 60 clubs", size[1], 4);
    season_bra_third_sizes(season_bra_third_form(2012), 2012, 21, size);
    same("2013 group A", size[0], 11);
    same("too few", season_bra_third_sizes(season_bra_third_form(2002), 2002, 50, size), 0);
    if (!failed) printf("ok\n");
    return failed;
}

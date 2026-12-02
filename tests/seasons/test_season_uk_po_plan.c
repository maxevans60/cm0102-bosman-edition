/* The play-offs of Wales and the two Irelands (0.7.4 slice 18): season_uk_po_plan.c. The worked checks are real seasons
 * (the pages are named in season_uk_po_plan.c); the forms are compared with play_off_forms.tsv. */
#include "season_uk_po_plan.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failed;

static void same(const char *what, int got, int want)
{
    if (got == want) return;
    fprintf(stderr, "FAIL %s: got %d, want %d\n", what, got, want);
    failed = 1;
}

/* The entrants of a season as table places, "" for none, and "bye" after them for the bye to the final. */
static void entrants(const char *file, int season, int places, int cup_place, const char *want)
{
    UkEuroForm f;
    int row[UK_EURO_MAX];
    char got[64] = "";
    if (uk_euro_form(file, season, &f)) {
        int n = uk_euro_pick(&f, places, cup_place - 1, 12, row);
        for (int i = 0; i < n; i++) sprintf(got + strlen(got), "%s%d", i ? "," : "", row[i] + 1);
        if (uk_euro_bye(&f, places, row, n)) strcat(got, " bye");
    }
    if (!strcmp(got, want)) return;
    fprintf(stderr, "FAIL %s %d: entrants '%s', want '%s'\n", file, season, got, want);
    failed = 1;
}

/* Tie t of a plan: home v away. */
static void tie(const char *what, const FinPlan *p, int t, const int *win, int home, int away)
{
    int out[2] = {-9, -9}, lose[FIN_TIES_MAX] = {-1, -1, -1, -1, -1, -1, -1, -1};
    char at[96];
    snprintf(at, sizeof at, "%s, tie %d listed", what, t + 1);
    same(at, fin_tie_list(p, t, win, lose, out), 1);
    snprintf(at, sizeof at, "%s, tie %d home", what, t + 1);
    same(at, out[0], home);
    snprintf(at, sizeof at, "%s, tie %d away", what, t + 1);
    same(at, out[1], away);
}

int main(int argc, char **argv)
{
    /* The texts of the nir_prm rows: 2020/21 has no play-off with the First Division (no club went down). */
    same("none", uk_prm_no_tie("none"), 1);
    same("2020", uk_prm_no_tie("pos 4,5,6,7: European play-off"), 1);
    same("2021", uk_prm_no_tie("pos 3,5,6,7: European play-off; pos 11: promotion/relegation play-off"), 0);
    same("2015", uk_prm_no_tie("pos 4,5,6: European play-off; pos 11: relegation play-off"), 0);
    same("2024", uk_prm_no_tie("11th: play-off with Championship runner-up; 3rd to 7th: European play-off"), 0);
    same("2002", uk_prm_no_tie("pos 12: promotion/relegation play-off"), 0);
    same("2027", uk_prm_no_tie("unknown"), 0);
    /* Wales. 2010/11: Llanelli (4th) had the cup's place. 2011/12: the taker was outside the table (Neath, 3rd, had no
     * licence, which the game does not play). 2012/13: Prestatyn 5th. 2013/14: Aberystwyth 7th. 2014/15: the champion. */
    entrants("wel_first", 2009, 3, 0, "");
    entrants("wel_first", 2010, 3, 4, "3,5,6,7,8");
    entrants("wel_first", 2011, 3, 0, "3,4,5,6,7,8");
    entrants("wel_first", 2012, 3, 5, "3,4,6,7,8");
    entrants("wel_first", 2013, 3, 7, "3,4,5,6");
    entrants("wel_first", 2014, 3, 1, "4,5,6,7");
    entrants("wel_first", 2018, 3, 3, "4,5,6,7");
    entrants("wel_first", 2019, 3, 0, "");
    entrants("wel_first", 2021, 2, 1, "4,5,6,7");
    entrants("wel_first", 2022, 3, 1, "4,5,6,7");
    entrants("wel_first", 2024, 2, 1, "3,4,5,6,7 bye");
    entrants("wel_first", 2025, 3, 4, "3,5,6,7");
    entrants("wel_first", 2026, 2, 9, "2,3,4,5,6,7");
    entrants("wel_first", 2026, 2, 6, "2,3,4,5,7");
    /* Northern Ireland. 2015/16: Glenavon 3rd. 2018/19: Crusaders 4th. 2017/18: Coleraine 2nd. 2022/23: Crusaders 5th. */
    entrants("nir_prm", 2014, 3, 0, "");
    entrants("nir_prm", 2015, 3, 3, "4,5,6,7");
    entrants("nir_prm", 2017, 3, 2, "4,5,6,7");
    entrants("nir_prm", 2018, 3, 4, "3,5,6,7");
    entrants("nir_prm", 2022, 3, 5, "3,4,6,7");
    entrants("nir_prm", 2025, 3, 2, "4,5,6,7");
    entrants("nir_prm", 2023, 3, 9, "3,4,5,6,7");

    FinPlan p;
    int places;
    int win[FIN_TIES_MAX] = {-1, -1, -1, -1, -1, -1, -1, -1};
    /* Wales 2010/11: Aberystwyth (7th) beat Airbus, Neath (3rd) beat Aberystwyth, Prestatyn (5th) beat Port Talbot. */
    same("five clubs", uk_euro_plan(5, 0, -1, &p), 1);
    tie("2010/11", &p, 0, win, 3, 4);
    win[0] = 3;
    tie("2010/11", &p, 1, win, 0, 3);
    tie("2010/11", &p, 2, win, 1, 2);
    win[1] = 0, win[2] = 1;
    tie("2010/11", &p, 3, win, 0, 1);
    /* 2024/25: 4th v 7th, 5th v 6th, the semi-final at the 4th, the 3rd in the final. */
    same("five clubs, bye", uk_euro_plan(5, 1, -1, &p), 1);
    win[0] = win[1] = win[2] = -1;
    tie("2024/25", &p, 0, win, 1, 4);
    tie("2024/25", &p, 1, win, 2, 3);
    win[0] = 1, win[1] = 2;
    tie("2024/25", &p, 2, win, 1, 2);
    win[2] = 1;
    tie("2024/25", &p, 3, win, 0, 1);
    /* 2020/21: Newtown (7th) beat Penybont (4th), Caernarfon (6th) beat Barry (5th): the final at the better placed of the winners. */
    same("four clubs", uk_euro_plan(4, 0, -1, &p), 1);
    win[0] = 3, win[1] = 2;
    tie("2020/21", &p, 2, win, 2, 3);
    /* Northern Ireland 2025/26: Linfield (4th of 4th to 7th) in the final; 6th v 7th, 5th v that winner. */
    same("League Cup winner", uk_euro_plan(4, 0, 0, &p), 1);
    win[0] = win[1] = win[2] = -1;
    same("League Cup winner, ties", p.n, 3);
    tie("2025/26", &p, 0, win, 2, 3);
    win[0] = 2;
    tie("2025/26", &p, 1, win, 1, 2);
    win[1] = 2;
    tie("2025/26", &p, 2, win, 0, 2);
    same("no plan of one club", uk_euro_plan(1, 0, -1, &p), 0);
    same("no plan of seven clubs", uk_euro_plan(7, 0, -1, &p), 0);

    /* The League of Ireland 2012: Longford (3rd) v Waterford (2nd), second leg at the 2nd; Dundalk (Premier) at home first. */
    same("2012", uk_tie_plan("ire_first", 2011, &p, &places), 1);
    same("2012 places", places, 2);
    tie("2012", &p, 0, win, 2, 1);
    win[0] = 1;
    tie("2012", &p, 1, win, 0, 1);
    /* 2018: Drogheda (4th) v Shelbourne (3rd), Drogheda v Finn Harps (2nd), Finn Harps v Limerick (Premier). */
    same("2018", uk_tie_plan("ire_first", 2017, &p, &places), 1);
    tie("2018", &p, 0, win, 3, 2);
    win[0] = 3;
    tie("2018", &p, 1, win, 3, 1);
    win[1] = 1;
    tie("2018", &p, 2, win, 1, 0);
    /* 2002-03: Galway (3rd) v Finn Harps, Cobh (4th) v Drogheda (Premier), Galway v Drogheda. */
    same("2002-03", uk_tie_plan("ire_first", 2002, &p, &places), 1);
    tie("2002-03", &p, 0, win, 2, 1);
    tie("2002-03", &p, 1, win, 3, 0);
    win[0] = 2, win[1] = 0;
    tie("2002-03", &p, 2, win, 2, 0);
    /* Northern Ireland 2016/17: Ballyclare (3rd) v Institute (2nd), Institute v Carrick (Premiership). */
    same("2016/17", uk_tie_plan("nir_first", 2016, &p, &places), 1);
    tie("2016/17", &p, 0, win, 2, 1);
    win[0] = 1;
    tie("2016/17", &p, 1, win, 1, 0);
    same("2018/19 legs", uk_tie_plan("nir_first", 2018, &p, &places) ? p.tie[0].legs : 0, 1);
    same("no ties 2016", uk_tie_plan("ire_first", 2016, &p, &places), 0);
    same("no ties 2019", uk_tie_plan("nir_first", 2019, &p, &places), 0);
    same("play-out 2010", uk_playout_season("ire_prm", 2009), 1);
    same("no play-out 2011", uk_playout_season("ire_prm", 2010), 0);

    /* Every season: the form text equals the one of the sources' table, and no text where it has none. */
    static const char *const files[] = {"wel_first", "nir_prm", "nir_first", "ire_first", "ire_prm"};
    for (int k = 0; k < 5; k++)
        for (int season = 2001; season <= 2027; season++) {
            char got[1600] = "", want[1600] = "", line[4096], file[32], form[1600];
            if (k < 2) uk_euro_forms(files[k], season, got, sizeof got);
            else if (k < 4 && uk_tie_plan(files[k], season, &p, &places)) fin_plan_text(&p, got, sizeof got);
            else if (k == 4 && uk_playout_season(files[k], season)) uk_playout_plan(&p), fin_plan_text(&p, got, sizeof got);
            FILE *t = argc > 1 ? fopen(argv[1], "r") : NULL;
            if (!t) return 2;
            while (fgets(line, sizeof line, t)) {
                int first, last;
                if (sscanf(line, "%31[^\t]\t%d\t%d\t%1599[^\t]", file, &first, &last, form) == 4 && !strcmp(file, files[k]) &&
                    first <= season && season <= last)
                    strcpy(want, !strncmp(form, "1of:", 4) ? form + 4 : form);
            }
            fclose(t);
            /* 2027/28 in Northern Ireland: the rules row is unknown, so it has no form there. */
            if (k == 1 && season == 2027) got[0] = 0;
            if (strcmp(got, want)) {
                fprintf(stderr, "FAIL %s %d: form '%s', the table has '%s'\n", files[k], season, got, want);
                failed = 1;
            }
        }
    if (!failed) printf("season_uk_po_plan: ok\n");
    return failed;
}

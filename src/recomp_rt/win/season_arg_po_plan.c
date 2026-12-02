/* The rules of the Argentine play-offs of 0.7.4 slice 20 (season_arg_po.h): pure, no game state. */
#include "season_arg_po.h"
#include "season_sizes_arg.h"

#include <stdio.h>
#include <string.h>

void season_arg_tiebreak_of(int row, int *avg, int *tab)
{
    *avg = row == 2010 || row == 2013 || row == 2014;
    *tab = row == 2022 || row >= 2024;
}

int season_arg_tiebreak_slots(int row)
{
    int avg, tab;
    season_arg_tiebreak_of(row, &avg, &tab);
    return avg || tab ? SEASON_ARG_TIEBREAK_SLOTS : 0;
}

int season_arg_tiebreak_next(int above, int down, int played)
{
    int m = above + down;
    for (int pass = 0; pass < down; pass++)
        for (int i = 0; i + 1 < m - pass; i++)
            if (played-- == 0) return i;
    return -1;
}

int season_arg_halves_of(int row, int *reducido)
{
    if (row < 2002 || row > 2006) return 0;
    *reducido = row == 2002 ? 0 : row == 2003 ? 2 : SEASON_ARG_HALVES_RED;
    return 1;
}

int season_arg_second_avg_of(int row) { return row < 2002 || row > 2011 ? 0 : row <= 2003 ? 2 : 1; }

int season_arg_second_avg_pick(int mode, const int *direct, const int *skip, int n, int down, int *out)
{
    int got = 0, has[2] = {0, 0};
    for (int k = 0; mode == 2 && k < n && got < down; k++)      /* the worst of each affiliation */
        if (!skip[k] && !has[!!direct[k]]++) out[got++] = k;
    for (int k = 0; k < n && got < down; k++) {
        int in = skip[k];
        for (int i = 0; i < got; i++) in |= out[i] == k;
        if (!in) out[got++] = k;
    }
    return got;
}

int season_arg_direct(const char *zone, const char *club)
{
    static const char *const clubs[] = {"Rosario Central", "Newell's Old Boys", "Uni\363n de Santa F", "Col\363n de Santa F"};
    for (unsigned i = 0; i < sizeof clubs / sizeof clubs[0]; i++)
        if (!strncmp(club, clubs[i], strlen(clubs[i]))) return 1;
    return !strcmp(zone, "Argentine Metropolitan Zone");
}

int season_arg_halves_stages(int reducido) { return 4 + (reducido ? reducido - 1 : 0); }

int season_arg_halves_pick(int n, int ap, int cl, int reducido, SeasonArgHalves *out)
{
    int need = 4 + (reducido ? reducido : 1);
    if (ap < 0 || cl < 0 || ap >= n || cl >= n || n < need) return 0;
    memset(out, 0, sizeof *out);
    out->twice = ap == cl;
    out->final[0] = ap < cl ? ap : cl;
    out->final[1] = ap < cl ? cl : ap;
    out->second_b = out->promo = -1;
    int next[SEASON_ARG_HALVES_RED + 4], k = 0, at = 0;
    for (int i = 0; i < n && k < SEASON_ARG_HALVES_RED + 4; i++)
        if (i != ap && i != cl) next[k++] = i;
    if (k < (out->twice ? 2 : 1) + (reducido ? reducido : 1)) return 0;
    out->second = next[at++];
    if (out->twice) out->second_b = next[at++];
    if (!reducido) out->promo = next[at++];
    for (int i = 0; i < reducido; i++) out->red[i] = next[at++];
    return 1;
}

void season_arg_liguilla_first(int tie[SEASON_ARG_LIG_FIRST][2])
{
    for (int k = 0; k < 2; k++) {
        tie[k][0] = k;
        tie[k][1] = SEASON_ARG_LIG_LIB - 1 - k;
    }
    for (int k = 0; k < 6; k++) {
        tie[2 + k][0] = SEASON_ARG_LIG_LIB + k;
        tie[2 + k][1] = SEASON_ARG_LIG_CLUBS - 1 - k;
    }
}

void season_arg_liguilla_second(const int in[8], int tie[4][2])
{
    int s[8];
    for (int i = 0; i < 8; i++) {
        int v = in[i], j = i;
        for (; j > 0 && s[j - 1] > v; j--) s[j] = s[j - 1];
        s[j] = v;
    }
    for (int k = 0; k < 4; k++) {
        tie[k][0] = s[k];
        tie[k][1] = s[7 - k];
    }
}

int season_arg_second_form_row(int row) { return row > 2025 ? 2025 : row; }

int season_arg_second_derbies(int row, int a, int b)
{
    row = season_arg_second_form_row(row);
    if ((row != 2023 && row != 2025) || a != b) return 0;
    return a & 1 ? 1 : 2;
}

/* ---- The form texts ---- */

typedef struct { char *buf; int size, at; } Text;

static void add(Text *t, const char *word)
{
    if (t->at >= t->size) return;
    t->at += snprintf(t->buf + t->at, (size_t)(t->size - t->at), "%s%s", t->at ? "," : "", word);
}

/* A Reducido: the zone winners' final and the relegation tie of a zone row, the places, then a round each: the clubs,
 * the legs, the level rule (b the better club goes through, e extra time and penalties, p penalties at once), n at a
 * neutral ground. */
static void reducido_text(const SeasonArgReducido *s, Text *out)
{
    char t[32];
    if (s->zone_last) {
        add(out, "1Av1B.1en");
        if (s->rel_tie) add(out, "down.1en");
        snprintf(t, sizeof t, "2-%dAB", s->zone_last);
    } else {
        snprintf(t, sizeof t, "2-%d", s->places + 1);
    }
    add(out, t);
    for (int r = 0; r < s->rounds; r++) {
        int last = r == s->rounds - 1, two = s->round[r].legs == 2;
        char level = last && s->final_pens == 2 ? 'p' : (last && s->final_pens) || (two && s->level_pens) ? 'e' : 'b';
        if (r == s->loser_round) add(out, "loser");
        snprintf(t, sizeof t, "%d.%d%c%s", 2 * s->round[r].ties, s->round[r].legs, level, last && s->final_one ? "n" : "");
        add(out, t);
    }
}

const char *season_arg_form_text(const char *file, int row, char *buf, int size)
{
    char t[48];
    int red, avg, tab;
    Text out = {buf, size, 0};
    buf[0] = 0;
    if (!strcmp(file, "arg_prm")) {
        season_arg_tiebreak_of(row, &avg, &tab);
        if (row == 2012 || row == 2013) add(&out, "APvCL.1en");
        if (row == 2014) {
            int f[SEASON_ARG_LIG_FIRST][2];
            season_arg_liguilla_first(f);
            for (int k = 0; k < SEASON_ARG_LIG_FIRST; k++) {
                snprintf(t, sizeof t, "%dv%d.1e", f[k][0] + 1, f[k][1] + 1);
                add(&out, t);
            }
            add(&out, "lib.2e,sud8.2e");
        }
        if (row == 2015) add(&out, "1Av1B.1en,2Av2B.1en");
        if (avg) add(&out, row <= SEASON_ARG_PROMO_LAST ? "level16v17.1en,level18v19.1en" : "levelavg.1en");
        if (tab) add(&out, "leveltab.1en");
        return buf;
    }
    row = season_arg_second_form_row(row);
    if (season_arg_halves_of(row, &red)) {
        add(&out, "APvCL.2e,LvBEST.2e");
        if (red) {
            snprintf(t, sizeof t, "next%d.2b", red);
            add(&out, t);
        }
        add(&out, red ? "17vR.2b,18vL.2b" : "17vNEXT.2b,18vL.2b");
        add(&out, season_arg_second_avg_of(row) == 2 ? "downavg.affil" : "downavg");
        return buf;
    }
    if (row == 2013) {
        add(&out, "level3v4.1en");
        return buf;
    }
    if (row >= SEASON_ARG_PROMO_FIRST && row <= SEASON_ARG_PROMO_LAST) {
        add(&out, "17v4.2b,18v3.2b,downavg");
        return buf;
    }
    SeasonArgReducido s;
    if (season_arg_reducido_of(row, &s)) {
        reducido_text(&s, &out);
        if (row == 2023) add(&out, "derbies.rest");
        if (row == 2025) add(&out, "derbies.7+25");
    }
    return buf;
}

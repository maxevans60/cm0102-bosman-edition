/* The real forms of the Turkish third tier by season (season_tur_b_plan.h). */
#include "season_tur_b_plan.h"

#include <stdio.h>
#include <string.h>

/* 2v5 and 3v4 over two legs, then the winner of 4th v 3rd at home first. */
static const TurBTie TIES_TWO_LEGS[] = {
    {0, TUR_B_PLACE(5), TUR_B_PLACE(2), 2, 0, 0},
    {0, TUR_B_PLACE(4), TUR_B_PLACE(3), 2, 0, 0},
    {1, TUR_B_WINNER(1), TUR_B_WINNER(0), 2, 0, 0},
};
/* 2019/20: the same ties, one match at a neutral ground. */
static const TurBTie TIES_ONE_MATCH[] = {
    {0, TUR_B_PLACE(5), TUR_B_PLACE(2), 1, 1, 0},
    {0, TUR_B_PLACE(4), TUR_B_PLACE(3), 1, 1, 0},
    {1, TUR_B_WINNER(1), TUR_B_WINNER(0), 1, 1, 0},
};
/* 2022/23 to 2024/25: three rounds. */
static const TurBTie TIES_THREE_ROUNDS[] = {
    {0, TUR_B_PLACE(3), TUR_B_PLACE(6), 1, 0, 0},
    {0, TUR_B_PLACE(4), TUR_B_PLACE(5), 1, 0, 0},
    {1, TUR_B_WINNER(0), TUR_B_WINNER(1), 2, 0, 1},
    {2, TUR_B_WINNER(2), TUR_B_PLACE(2), 2, 0, 0},
};
/* From 2025/26: a final of each group at a neutral ground. */
static const TurBTie TIES_GROUP_FINAL[] = {
    {0, TUR_B_PLACE(5), TUR_B_PLACE(2), 2, 0, 0},
    {0, TUR_B_PLACE(4), TUR_B_PLACE(3), 2, 0, 0},
    {1, TUR_B_WINNER(1), TUR_B_WINNER(0), 1, 1, 0},
};

/* Two groups: White (G1), Red (G2). */
#define TWO(y1, y2, white, red, dw, dr, ties, fin) \
    {y1, y2, TUR_B_PLAYOFF, 2, {white, red}, {1, 1}, {dw, dr}, 0, 0, 0, 0, fin, ties, (int)(sizeof ties / sizeof ties[0])}
#define DRAWN(y, white, red, dw, dr) \
    {y, y, TUR_B_PLAYOFF, 2, {white, red}, {1, 1}, {dw, dr}, 0, 0, 0, 8, 1, NULL, 0}

static const TurBForm FORMS[] = {
    {2002, 2002, TUR_B_ZONES, 3, {18, 17, 17}, {1, 1, 1}, {2, 2, 2}, 0, 0, 0, 0, 0, NULL, 0},
    {2003, 2004, TUR_B_ZONES, 3, {17, 17, 17}, {1, 1, 1}, {2, 2, 2}, 0, 0, 0, 0, 0, NULL, 0},
    {2005, 2005, TUR_B_STAGES, 5, {11, 10, 10, 10, 10}, {2, 2, 2, 2, 2}, {2, 2, 2, 2, 2}, 2, 6, 2, 0, 0, NULL, 0},
    {2008, 2008, TUR_B_STAGES, 5, {11, 11, 11, 11, 10}, {2, 2, 2, 2, 2}, {3, 3, 3, 3, 3}, 2, 3, 1, 0, 0, NULL, 0},
    {2009, 2009, TUR_B_STAGES, 4, {11, 11, 12, 11}, {2, 2, 3, 2}, {3, 3, 3, 3}, 2, 4, 1, 0, 0, NULL, 0},
    DRAWN(2010, 18, 18, 3, 3),
    DRAWN(2011, 17, 17, 3, 3),
    DRAWN(2012, 17, 17, 2, 2),
    TWO(2013, 2013, 18, 18, 3, 3, TIES_TWO_LEGS, 1),
    TWO(2014, 2014, 19, 18, 4, 3, TIES_TWO_LEGS, 1),
    TWO(2015, 2018, 18, 18, 3, 3, TIES_TWO_LEGS, 1),
    TWO(2019, 2019, 18, 18, 0, 0, TIES_ONE_MATCH, 1),
    TWO(2020, 2020, 19, 20, 3, 3, TIES_TWO_LEGS, 1),
    TWO(2021, 2021, 19, 20, 3, 4, TIES_TWO_LEGS, 1),
    TWO(2022, 2022, 19, 20, 3, 3, TIES_THREE_ROUNDS, 1),
    TWO(2023, 2023, 19, 19, 4, 4, TIES_THREE_ROUNDS, 1),
    TWO(2024, 2024, 18, 18, 3, 3, TIES_THREE_ROUNDS, 1),
    TWO(2025, 2025, 19, 18, 4, 3, TIES_GROUP_FINAL, 0),
    TWO(2026, 9999, 18, 17, 3, 2, TIES_GROUP_FINAL, 0),
};

const TurBForm *season_tur_b_form(int season)
{
    for (size_t i = 0; i < sizeof FORMS / sizeof FORMS[0]; i++)
        if (season >= FORMS[i].first && season <= FORMS[i].last) return &FORMS[i];
    return NULL;
}

int season_tur_b_total(int season)
{
    const TurBForm *f = season_tur_b_form(season);
    int n = 0;
    if (!f) return 50;
    for (int g = 0; g < f->groups; g++) n += f->size[g];
    return n;
}

int season_tur_b_phase_ties(const TurBForm *f, int phase, int *index)
{
    int n = 0;
    for (int t = 0; t < f->nties; t++)
        if (f->ties[t].phase == phase) index[n++] = t;
    return n;
}

int season_tur_b_phases(const TurBForm *f, int *first, int *last)
{
    int slot = f->groups - 1, n = 0, idx[8];
    if (f->kind == TUR_B_STAGES) {
        first[n] = slot, last[n++] = slot + f->groups;      /* the promotion group, one classification group a group */
        slot += f->groups + 1;
        first[n] = last[n] = slot;                          /* the knockout */
        return n + 1;
    }
    if (f->kind != TUR_B_PLAYOFF) return 0;
    if (f->draw) {
        first[0] = last[0] = slot;
        return 1;
    }
    for (int p = 0; n < TUR_B_PHASES; p++) {
        int k = season_tur_b_phase_ties(f, p, idx);
        if (!k) break;
        first[n] = slot;
        last[n++] = slot + 2 * k - 1;
        slot += 2 * k;
    }
    if (f->final && n < TUR_B_PHASES) first[n] = last[n] = slot, n++;
    return n;
}

int season_tur_b_ladder(const TurBForm *f)
{
    if (f->kind == TUR_B_STAGES) return f->promo_po + f->groups * f->class_po;
    if (f->kind != TUR_B_PLAYOFF) return 0;
    if (f->draw) return f->draw;
    int most = 0;
    for (int t = 0; t < f->nties; t++) {
        if (f->ties[t].home < 16 && f->ties[t].home > most) most = f->ties[t].home;
        if (f->ties[t].away < 16 && f->ties[t].away > most) most = f->ties[t].away;
    }
    return 2 * (most - 1);              /* the 2nd to that place of both groups */
}

static size_t put(char *out, size_t n, size_t at, const char *text)
{
    size_t k = strlen(text);
    if (at + k >= n) return at;
    memcpy(out + at, text, k + 1);
    return at + k;
}

static size_t put_side(char *out, size_t n, size_t at, int s)
{
    char b[16];
    if (s >= 16) snprintf(b, sizeof b, "W%d", s - 16 + 1);
    else snprintf(b, sizeof b, "%d", s);
    return put(out, n, at, b);
}

void season_tur_b_text(const TurBForm *f, char *out, size_t n)
{
    size_t at = 0;
    if (!n) return;
    out[0] = 0;
    if (f->kind == TUR_B_STAGES) {
        snprintf(out, n, "up%d,%d-%d+%dx%d:draw%d.1n", f->promo_up, f->promo_up + 1, f->promo_up + f->promo_po, f->groups,
                 f->class_po, season_tur_b_ladder(f));
        return;
    }
    if (f->kind != TUR_B_PLAYOFF) return;
    if (f->draw) {
        snprintf(out, n, "draw%d.1n", f->draw);
        return;
    }
    for (int t = 0; t < f->nties; t++) {
        const TurBTie *x = &f->ties[t];
        char b[16];
        if (t) at = put(out, n, at, ",");
        at = put_side(out, n, at, x->home);
        at = put(out, n, at, "v");
        at = put_side(out, n, at, x->away);
        snprintf(b, sizeof b, ".%d%s%s", x->legs, x->neutral ? "n" : "", x->lower_first ? "l" : "");
        at = put(out, n, at, b);
    }
    put(out, n, at, f->final ? ",final.1n" : ",both-up");
}

int season_tur_b_rounds(int n) { return n < 2 ? 0 : 2 * (n + (n & 1) - 1); }

int season_tur_b_listed(int season)
{
    for (int i = 0; i < season_tur_b_club_count; i++)
        if (season_tur_b_clubs[i].season == season) return 1;
    return 0;
}

int season_tur_b_group_of(int season, const char *name)
{
    size_t len = strlen(name);
    for (int i = 0; i < season_tur_b_club_count; i++) {
        if (season_tur_b_clubs[i].season != season) continue;
        for (const char *p = season_tur_b_clubs[i].names; *p;) {
            const char *e = strchr(p, '|');
            size_t k = e ? (size_t)(e - p) : strlen(p);
            if (k == len && !memcmp(p, name, k)) return season_tur_b_clubs[i].group;
            if (!e) break;
            p = e + 1;
        }
    }
    return -1;
}

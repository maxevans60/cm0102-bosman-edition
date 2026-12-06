/* The Campeonato Brasileiro Série C at its real size and stages (0.7.4 slice 21b, item S16, issue 191). */
#ifndef RECOMP_SEASON_BRA_THIRD_H
#define RECOMP_SEASON_BRA_THIRD_H

#include <stdint.h>

#define BRA_THIRD_RECORD "Brazilian National Third Division"    /* the long name in the data */
#define BRA_THIRD_PHASES 5
#define BRA_THIRD_GROUPS_MAX 28

enum { BRA_PH_END = 0, BRA_PH_TIES, BRA_PH_GROUPS };

/* How the clubs of a phase meet. */
enum {
    BRA_PAIR_NEXT,      /* ties: 2nd of group g v 1st of the next group and the other way round, or the winners of the
                         * ties next to each other. Groups of 4: the top 2 of two groups next to each other */
    BRA_PAIR_2012,      /* ties: A4 v B1, A3 v B2, then B3 v A2, B4 v A1 (the halves of the bracket) */
    BRA_PAIR_2015,      /* ties: B4 v A1, A3 v B2, then A4 v B1, B3 v A2 */
    BRA_PAIR_ALTERNATE, /* groups: 1st, 2nd, 1st, 2nd of four groups, and 2nd, 1st, 2nd, 1st */
    BRA_PAIR_CROSS,     /* groups: A1 A3 B2 B4, and A2 A4 B1 B3 */
    BRA_PAIR_SEEDS,     /* groups: 1 4 5 8 and 2 3 6 7 of one table */
    BRA_PAIR_ALL        /* one group of every club that is left */
};

typedef struct {
    int kind;
    int count;          /* the ties or the groups */
    int size;           /* the clubs of a group */
    int pair;
    int up;             /* the winners of the ties (1), or the first clubs of each group, that go up */
    int lucky;          /* 1: the losing club of the phase before with the best campaign plays on */
} BraThirdPhase;

typedef struct {
    int first, last;    /* the rules rows: 2001 is the row of 2001/02, the real 2002 */
    int groups;         /* the groups of the first phase; 1: one table */
    int meetings;
    int through;        /* the clubs of each group that play on */
    int down[2];        /* the relegation places of the first group and of every other */
    int away;           /* 1: away goals decide a level tie before the penalties */
    BraThirdPhase phase[BRA_THIRD_PHASES];
} BraThirdForm;

extern const BraThirdForm season_bra_third_forms[];
extern const int season_bra_third_form_count;

/* The form of a rules row, or NULL (tests/seasons/test_season_bra_third.c; no game memory in the pure functions). */
const BraThirdForm *season_bra_third_form(int season);

/* The form as the text of the format-row check (play_off_forms.tsv). */
void season_bra_third_text(const BraThirdForm *f, char *out, int size);

/* The clubs of each first-phase group of n clubs in a season: the real sizes, else as even as n allows. Returns 1, or
 * 0 when a group has fewer clubs than the form needs. */
int season_bra_third_sizes(const BraThirdForm *f, int season, int n, int *size);

/* The places of a ties phase straight after the groups: out[2i] (at home in the first leg) plays out[2i + 1]; a place is
 * group * 8 + (place - 1). Returns the clubs. */
int season_bra_third_ties(const BraThirdForm *f, const BraThirdPhase *p, int *out);

/* The places of the groups of a phase after `before` groups, the same way: out[g * size + i]. Returns the clubs. */
int season_bra_third_groups(const BraThirdPhase *p, int before, int *out);

/* The club count of the Série C row of a start season for the club moves (L28), or -1 (the base game, the sizes off). */
int season_bra_third_clubs(int season);

/* The rules report: the clubs of the first phase of a season made here (every group), or -1. */
int season_bra_third_report_clubs(uint32_t obj);

/* The name of a first-phase group's stage id, or NULL. */
const char *season_bra_third_name(int id);

#endif

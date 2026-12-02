/* The real forms of the Turkish third tier (2. Lig B Kategorisi, Lig B, TFF 2. Lig) by season, the part with no game
 * memory (0.7.4 slice 17b, item S11; ctest season_tur_b_plan). season_tur_groups.c plays them. */
#ifndef RECOMP_SEASON_TUR_B_PLAN_H
#define RECOMP_SEASON_TUR_B_PLAN_H

#include <stddef.h>
#include <stdint.h>

#define TUR_B_GROUPS 5                  /* the most groups of a season, the class's */
#define TUR_B_MAX_GROUP 20              /* 38 rounds: the autumn dates of stage 0 (22) and 16 of the 18 of stage 4 */
#define TUR_B_LIVE 13                   /* +0x2c while a season with later stages is open: no form has so many stages */

enum {
    TUR_B_NONE,                         /* the class's own form (2001/02, 2006/07, 2007/08), or no row */
    TUR_B_ZONES,                        /* regional groups, no later stage */
    TUR_B_STAGES,                       /* groups, then a promotion group and classification groups, then a knockout */
    TUR_B_PLAYOFF                       /* two groups and play-offs */
};

/* A side of a tie of the group play-offs: the club of a place (1 to 6), or the winner of an earlier tie of the group. */
#define TUR_B_PLACE(p) (p)
#define TUR_B_WINNER(t) (16 + (t))

typedef struct {
    int8_t phase;                       /* 0 for the first round, then 1, 2 */
    int8_t home, away;                  /* the home side of the first leg, and the other */
    int8_t legs;
    int8_t neutral;
    int8_t lower_first;                 /* 1: the side that was lower in the table is at home first */
} TurBTie;

typedef struct {
    int first, last;                    /* the start years of the seasons */
    int kind;
    int groups;
    int8_t size[TUR_B_GROUPS];          /* the real clubs of each group */
    int8_t top[TUR_B_GROUPS];           /* ZONES, PLAYOFF: the direct places up; STAGES: the clubs to the promotion group */
    int8_t down[TUR_B_GROUPS];          /* the clubs that go down of each group (STAGES: of each classification group) */
    /* STAGES */
    int8_t promo_up, promo_po;          /* the promotion group: direct places up, then play-off places */
    int8_t class_po;                    /* the first clubs of each classification group that join the play-off */
    /* PLAYOFF */
    int8_t draw;                        /* 8: the play-off clubs of both groups in one drawn knockout, one match, neutral */
    int8_t final;                       /* 1: the two group winners meet in a neutral final, one goes up; 0: both go up */
    const TurBTie *ties;                /* the ties of one group (both groups play the same), by phase */
    int nties;
} TurBForm;

/* The form of a season (its start year), or NULL (the class's own). */
const TurBForm *season_tur_b_form(int season);

/* The clubs of the division in a season: the form's, or the class's 50. */
int season_tur_b_total(int season);

/* The phases of the later stages (0 for ZONES), and the first and last stage slot of each: the groups after the own
 * table fill slots 0 to groups - 2. At most TUR_B_PHASES phases. */
#define TUR_B_PHASES 4
int season_tur_b_phases(const TurBForm *f, int *first, int *last);

/* The clubs of the play-offs (the ladder note): of the knockout of STAGES, or of both groups of PLAYOFF. 0 for ZONES. */
int season_tur_b_ladder(const TurBForm *f);

/* The ties of a phase of one group: their indexes in f->ties. Returns the count. */
int season_tur_b_phase_ties(const TurBForm *f, int phase, int *index);

/* The text of the later stages for the format-row check (form:<text>), from the plan that the game builds. */
void season_tur_b_text(const TurBForm *f, char *out, size_t n);

/* The rounds of a double round robin of n clubs (a club rests when n is odd). */
int season_tur_b_rounds(int n);

/* The clubs of the real season by group (season_tur_b_table.c), from the seasons' lists. names: the long names that
 * a database gives the club, with "|" between them (Windows-1252). */
typedef struct {
    int16_t season;
    int8_t group;
    const char *names;
} TurBClub;

extern const TurBClub season_tur_b_clubs[];
extern const int season_tur_b_club_count;

/* 1 when the table holds the clubs of a season. */
int season_tur_b_listed(int season);
/* The group of a club (its long name) in the real season, or -1. */
int season_tur_b_group_of(int season, const char *name);

#endif

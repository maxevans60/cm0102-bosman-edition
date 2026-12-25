/* The forms of the new league and regional cups (0.7.4 slice 26, items O01, O02, O04, O05, O06, O10 and O11): the
 * real form of each edition as a list of steps with the real dates. */
#ifndef RECOMP_SEASON_CUP_FORMS_H
#define RECOMP_SEASON_CUP_FORMS_H

#include <stddef.h>
#include <stdint.h>

#define CUP_FORM_STEPS 22                /* 31 at most: 5 bits of a byte (season_cup_forms_game.c) */
#define CUP_FORM_SRC 24
#define CUP_FORM_DAYS 32
#define CUP_FORM_STAGES 48
#define CUP_FORM_CLUBS 300              /* the clubs that an edition can hold (the databases: 292 of one nation at most) */
#define CUP_FORM_ROUND 800              /* the real clubs of a round (the Australia Cup of 2019: 532) */
#define CUP_FORM_GROUPS 16
#define CUP_FORM_STATES 14
#define CUP_FORM_TABLE_CLUBS 32
#define CUP_FORM_GROUP_CLUBS 16         /* a G group */

enum { CUP_LEVEL_E, CUP_LEVEL_P, CUP_LEVEL_A, CUP_LEVEL_AE, CUP_LEVEL_B };

typedef struct { int8_t day, month, year; } CupFormDay;      /* month 0 to 11, year after the edition's year */

typedef struct {
    char kind;                              /* w l g b D O U R T S N F H C */
    int8_t step;                            /* w l g b: the step, from 0; D O U R T: the division, from 1 */
    int8_t group;                           /* g: the group, from 0, or -1 all */
    int16_t from, to;                       /* g b: the place; D O U R T: the places from..to (0: all left) */
    int16_t count;                          /* b S N F: the clubs */
    char label;                             /* S N F: the label of the real clubs, 0 any */
    int8_t level;                           /* F: the entry level of a fill, 0 by strength alone */
    int8_t now;                             /* D O T: taken again at the draw of the step */
    char states[CUP_FORM_STATES][3];        /* S N */
    int8_t state_count;
    char file[24];                          /* C */
} CupFormSrc;

typedef struct {
    char kind;                              /* K G C Z S */
    int16_t clubs;                          /* the clubs of the step by its first word */
    int16_t real;                           /* the real clubs (n), clubs when all places are taken */
    int16_t code;                           /* the round code, 0: by the clubs */
    int8_t groups, size, meetings, level;
    int8_t title;                           /* win */
    char pair, home;                        /* pair 0 s d o r w q t f g n a m z y v; home 0 n s a l f */
    CupFormDay day[CUP_FORM_DAYS];
    int8_t days;
    CupFormSrc src[CUP_FORM_SRC];
    int8_t srcs;
    int8_t stage, stages;                   /* the first stage slot of the step and their count */
} CupFormStep;

typedef struct {
    int steps, stages;
    CupFormStep step[CUP_FORM_STEPS];
} CupForm;

typedef struct {
    const char *file;                       /* new_arg_cup */
    int from;                               /* the first edition (the object's year +0x40) of the form */
    int row_shift;                          /* edition E is in the rules row of season E - row_shift */
    const char *form;                       /* NULL: not played from this edition */
    const char *late;                       /* the form of a game that starts after its first rounds, or NULL */
} CupFormRow;

extern const CupFormRow season_cup_form_rows[];
extern const int season_cup_form_row_count;

/* 1 for a file with rows. */
int season_cup_form_is(const char *file);
/* The row of an edition (the latest not later), or NULL. */
const CupFormRow *season_cup_form_row(const char *file, int edition);
/* Parses a form. Returns 1, or 0 with the reason in err. */
int season_cup_form_parse(const char *text, CupForm *out, char *err, size_t n);
/* The parsed form of an edition, or NULL (none, or not played). */
const CupForm *season_cup_form(const char *file, int edition);
const CupForm *season_cup_form_at(const char *file, int edition, int late);

/* ---- The real clubs by name (L33) ---- Made by make_new_cup_forms.py from new_cup_clubs.tsv and
 * new_cup_entrants.tsv. */
typedef struct {
    char nation;                            /* A Argentina, U Australia, B Brazil, F Finland */
    const char *group;                      /* the state or the federation, "" none */
    const char *names;
} CupFormClub;
typedef struct {
    const char *file;
    int edition;
    char label;                             /* 0 none */
    int16_t real, count;                    /* the clubs on the page, and those of them in a season database */
    const int16_t *clubs;
} CupFormEntry;
extern const CupFormClub season_cup_form_clubs[];
extern const int season_cup_form_club_count;
extern const CupFormEntry season_cup_form_entries[];
extern const int season_cup_form_entry_count;

/* The index of a club by its long name in the data, or -1. */
int season_cup_form_club(char nation, const char *name);
/* The nation of a cup's file: A U B F, 0 a cup with no names. */
char season_cup_form_nation(const char *file);
/* 1 when the edition names the club (label 0: under any label). */
int season_cup_form_names(const char *file, int edition, char label, int club);
/* The clubs that the edition names, in the order of the page, at most max (each once). */
int season_cup_form_named(const char *file, int edition, char label, int *out, int max);
/* In how many editions of the cup one label names both clubs. */
int season_cup_form_together(const char *file, int a, int b);

/* 1 for a source of new clubs of the entrant list (D O U R T S N F H; C is drawn with its step). */
int season_cup_form_fresh(const CupFormSrc *s);
/* The form key of a step (the format-row check): kind, clubs, legs or meetings, level and pairing: "K16l2AEs". */
void season_cup_form_step_key(const CupFormStep *s, char *out, size_t n);

/* The stage slots of an edition: fresh[i] the new clubs of step i that the list holds. */
typedef struct {
    int slot[CUP_FORM_STEPS];
    int clubs[CUP_FORM_STEPS];              /* the clubs that each step gets */
    int stages;
} CupFormPlan;
int season_cup_form_plan(const CupForm *f, const int *fresh, CupFormPlan *out);
/* 1 when the new clubs of each step. */
int season_cup_form_can_play(const CupForm *f, const int *fresh, int n);
/* The region of a step's state places (S sources): every state that one of them names, as one source of kind S with
 * the count 0. */
int season_cup_form_region(const CupFormStep *s, CupFormSrc *out);
/* The ties of a knockout round of `want` clubs with `have`: the next round gets as many clubs as the real one, the
 * clubs that are in no tie have a bye. */
int season_cup_form_ties(int want, int have);
/* The clubs that a draw leaves out. */
/* The year of a stage whose first match is on day `first` (days from 1 January 2000) of an edition of year `edition`:
 * the year of that day when it is before the edition's (a round in the year before), else the edition's (F136). */
int season_cup_form_stage_year(long first, int edition);
int season_cup_form_leave_out(uint8_t *list, int count, int step, const uint32_t *out, int n);

/* The matches of a C, Z or S step: n clubs, club i in group season_cup_form_group_of. */
typedef struct {
    int days;
    int matches[CUP_FORM_DAYS];
    int8_t home[CUP_FORM_DAYS][CUP_FORM_TABLE_CLUBS / 2], away[CUP_FORM_DAYS][CUP_FORM_TABLE_CLUBS / 2];
} CupFormList;
int season_cup_form_list(char kind, int n, int groups, int meetings, CupFormList *out);
int season_cup_form_group_of(char kind, int groups, int i);

/* Days from 1 January 2000 of a form day in an edition, and back. */
long season_cup_form_abs(const CupFormDay *d, int edition);
void season_cup_form_date(long abs, int *year, int *month, int *day);      /* month 0 to 11 */

/* Issue 192. */
char season_cup_form_aus_zone(const char *federation, const char *name);
/* 1 for a club of New Zealand in the Australia Cup by its name (Wellington Phoenix, Auckland FC). */
int season_cup_form_aus_nz(const char *name);
/* The pairs of a draw by kind (rules a m z y): n clubs, kind[i] their kind (rule a: 0 pot A, 1 pot B, 2 the others;
 * m: 0 A-League, 1 the others; z y: the zone). */
int season_cup_form_kind_pairs(char rule, int n, const int *kind, int (*rnd)(int, void *), void *ctx, int *out);

#endif

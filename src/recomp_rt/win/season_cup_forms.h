/* The forms of the new league and regional cups (0.7.4 slice 26, items O01, O02, O04, O05, O06, O10 and O11): the real
 * form of each edition as a list of steps with the real dates. Pure: no game memory (ctest season_cup_forms). The game
 * part is season_cup_forms_game.c. Research and sources: docs/research/2026-12-02-new-cups.md.
 *
 * A form is text. Steps are separated by "|", the words of a step by a space. The first word is the kind:
 *   K16    a knockout round of 16 clubs (8 ties)
 *   G4x5   4 groups of up to 5 clubs, each a round robin of its own table
 *   C2x8   2 groups of 8, each club meets the clubs of the other group (C4x5: groups 1 and 2, 3 and 4), one table
 *   Z2x13  2 groups of 13, each club meets the clubs of its group and one club of the other group, one table
 *   S1x16  one table of 16, a round robin of a fixed list
 * then, in any order:
 *   n18    the real clubs of the step, when they are fewer than the first word says: groups of 4 and 5, or a round with
 *          byes (K24 n23: 11 ties and one bye)
 *   @d.m,d.m   the dates: one or two legs of a knockout round, the match days of a group stage. "+" after a date is the
 *              next year, "-" the year before the edition's
 *   m2         two meetings (one is the default)
 *   P E A AE B the level rule: penalties, extra time and penalties, away goals and penalties, away goals, extra time and
 *              penalties, the better club (the home club of the last leg) goes through
 *   ps pd po pr   the pairing: ps the first half of the sources against the rest by chance, pd the first against the last,
 *              po in the order of the sources, pr the best against the last by their results in the cup's group stages
 *              (points a match, goal difference; with no group stage by strength), pw in the order of the sources, the
 *              better by those results first, pq the best seed against the last (a later entry, then the order of the
 *              list), pt four pots by strength, the first against the third and the second against the fourth; none: by chance. A group stage with po takes its pots in this order,
 *              one with pf puts the clubs in the groups in turn with no draw, one with pn puts the clubs in their real
 *              groups by the names of the edition (label a is group 1), a club that the edition does not name with the
 *              clubs that it was grouped with in other editions. A round with pg pairs clubs of one federation.
 *              Issue 192, the Australia Cup: pa the pots of 2014 to 2019 (the first four A-League clubs of the
 *              sources, pot A, each meet a federation club, the other A-League clubs meet each other, the federation
 *              clubs left meet each other), pm A-League clubs and federation clubs among themselves first, pz the
 *              zones of 2021 (season_cup_form_aus_zone), py those zones with North and West as one, pv a round with
 *              byes whose ties take Victorian clubs drawn at random (the Victorian play-off of 2026)
 *   win        the step whose winner wins the cup, when it is not the last (a match for a lower place comes after it)
 *   c120       the round code (the name), when it is not the one of the clubs
 *   hn hs ha   the ground of one match: hn neutral, hs the first club of the pair, ha the second, hl the
 *              club of the lower division (by chance in one division), hf the Australia Cup (issue 192): a federation
 *              club at home against an A-League club, a club of New Zealand never at home, else by chance; none: by
 *              chance. Of
 *              two legs the first club of a pair with a p rule is at home in the second
 *   <source    in order: <w the winners of the step before, <w1 of step 1, <l1 its losers, <g1.2 the second places of
 *              the groups of step 1, <g1.2.3 that of its group 3, <b1.2x3 the best 3 second places; new clubs:
 *              <D1.1-8 places 1 to 8 of division 1 in the last season (the promoted clubs after them), <D1 the clubs of
 *              division 1 left, <U1.1-2 the clubs promoted to division 1 by their places, <R2.1-3 those relegated to
 *              division 2, <O1 the clubs of the nation in division 1 (an A-League without those of New Zealand), <T1.1-6 places 1 to 6 of the table of division 1 now, <SPE.2 two clubs
 *              of the state of Pernambuco, <NPA.AM.RR.8 8 clubs of these states, <F12 the 12 strongest clubs of the
 *              nation left, <H the holder, <Cnew_x the winner of another new cup of this season.
 *              A D, O or T source with an "n" at its end (<T1.1-8n) is taken again at the draw of its step: the table or
 *              the last season of that day. F, S and N take the real clubs of the edition first (new_cup_entrants.tsv,
 *              L33), those of a label when the source ends with one (<F18.4:d, <SBA.2:g), then fill: F the clubs of the
 *              nation from the divisions nearest to level 4 (F18.4; 1 to 3 the divisions, 4 the others), the strongest
 *              first; S and N as the words say. S takes the champion and the runner-up of the state's championship of
 *              this game first in an edition that comes after one (the second edition of a game and later).
 * A step takes the winners of the step before when it names no source. */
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
/* The parsed form of an edition, or NULL (none, or not played). Kept for the run. late: the form of a game that starts
 * after the first rounds of the edition, when the row has one. */
const CupForm *season_cup_form(const char *file, int edition);
const CupForm *season_cup_form_at(const char *file, int edition, int late);

/* ---- The real clubs by name (L33) ----
 * Made by make_new_cup_forms.py from new_cup_clubs.tsv and new_cup_entrants.tsv. A club's names are its names in the
 * season databases, in code page 1252, with ";" between them. */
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

/* The stage slots of an edition: fresh[i] the new clubs of step i that the list holds. A knockout round whose clubs are
 * no more than its winners (a field with clubs that the database does not hold, L27) is not played and has slot -1: its
 * clubs go on. Returns the stages. */
typedef struct {
    int slot[CUP_FORM_STEPS];
    int clubs[CUP_FORM_STEPS];              /* the clubs that each step gets */
    int stages;
} CupFormPlan;
int season_cup_form_plan(const CupForm *f, const int *fresh, CupFormPlan *out);
/* 1 when the new clubs of each step (fresh[i]) can play the form: each group stage gets its clubs (a step of one table
 * all of them; groups at least half and two a group), the last step is played, and there are 4 clubs or more (n), or
 * the first step takes its clubs from another cup. */
int season_cup_form_can_play(const CupForm *f, const int *fresh, int n);
/* The region of a step's state places (S sources): every state that one of them names, as one source of kind S with
 * the count 0. A state with fewer clubs in the game than its places (the Piauí of a database of 2016 holds one club,
 * the Copa do Nordeste of 2026 gives it two) fills the rest from the region. Returns its state count, 0 when the step
 * has no S source or names one state only. */
int season_cup_form_region(const CupFormStep *s, CupFormSrc *out);
/* The ties of a knockout round of `want` clubs with `have`: the next round gets as many clubs as the real one, the
 * clubs that are in no tie have a bye. */
int season_cup_form_ties(int want, int have);
/* The clubs that a draw leaves out (a step's sources give more clubs than its real count, for example a division with
 * fewer second teams after a played season) leave the edition's club list (6 bytes a club: the club, little-endian, and
 * byte +4 with the step from 1 in its low 5 bits). Only an entry of a new club of `step` (from 0) goes: a club of an
 * earlier step stays. The order of the others stays. Returns the new count. */
/* The year of a stage whose first match is on day `first` (days from 1 January 2000) of an edition of year `edition`:
 * the year of that day when it is before the edition's (a round in the year before), else the edition's (F136). */
int season_cup_form_stage_year(long first, int edition);
int season_cup_form_leave_out(uint8_t *list, int count, int step, const uint32_t *out, int n);

/* The matches of a C, Z or S step: n clubs, club i in group season_cup_form_group_of. Returns the match days, or 0
 * when the form cannot be played. */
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

/* Issue 192 (the Australia Cup, research r7 B1 to B3): the zone of 2021 of a club, 'E' 'N' 'S' 'W' or 0: a federation
 * club by its federation (East NSW, NNSW, ACT; North QLD, NT; South VIC, TAS; West SA, WA), an A-League club by its
 * name (by state; Wellington Phoenix South, Melbourne Victory West). */
char season_cup_form_aus_zone(const char *federation, const char *name);
/* 1 for a club of New Zealand in the Australia Cup by its name (Wellington Phoenix, Auckland FC). */
int season_cup_form_aus_nz(const char *name);
/* The pairs of a draw by kind (rules a m z y): n clubs, kind[i] their kind (rule a: 0 pot A, 1 pot B, 2 the others;
 * m: 0 A-League, 1 the others; z y: the zone). Rule a: each pot A club meets a club of kind 2, then each kind meets
 * itself (pot A left over as pot B). m z y: each kind meets itself. The clubs left over meet each other. rnd(k, ctx):
 * 0 to k - 1. out[2 * t] and out[2 * t + 1] are the clubs of tie t. Returns 1, or 0 when n is odd or too large. */
int season_cup_form_kind_pairs(char rule, int n, const int *kind, int (*rnd)(int, void *), void *ctx, int *out);

#endif

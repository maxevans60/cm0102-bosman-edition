/* The Superliga's play-offs after its split (0.7.4 slice 15, items P28, P34 and P35): the ties of each season. Pure
 * functions: no game memory, so ctest season_den_plan runs them alone. The game side is season_den_playoffs.c, which
 * also gives the sources. */
#ifndef RECOMP_SEASON_DEN_PLAN_H
#define RECOMP_SEASON_DEN_PLAN_H

#include <stddef.h>

#define DEN_TIES_MAX 10
#define DEN_CLUBS_2016 14           /* the Superliga of 2016/17 to 2019/20: 26 rounds, then 6 and two groups of 4 */
#define DEN_SPLIT_2016 32           /* the matches of a club of a group: 26 and 6 */
#define DEN_NONE 1u                 /* a source that will have no club: its tie is not played */

/* Where a club of a tie comes from. A1 to A4 and B1 to B4 are the places of the two groups of 4 (the table keeps group
 * A above group B: rows 6 to 9 and 10 to 13). */
enum {
    DEN_A = 0,                      /* DEN_A + 0..3: A1 to A4 */
    DEN_B = 4,                      /* DEN_B + 0..3: B1 to B4 */
    DEN_X = 8,                      /* the lowest championship-round club with a European league place */
    DEN_P7 = 9,                     /* the winner of the relegation round (the 7th; the 8th when the 7th won the cup) */
    DEN_F2 = 10,                    /* the 1st Division's 2nd */
    DEN_F3 = 11,                    /* the 1st Division's 3rd */
    DEN_W = 20,                     /* DEN_W + t: the winner of tie t */
    DEN_L = 40                      /* DEN_L + t: the loser of tie t */
};

enum { DEN_EUROPE = 1, DEN_RELEGATION = 2 };

typedef struct {
    signed char first, second;      /* the sources; the first is at home in the first leg (or in the one match) */
    signed char legs;               /* 1 or 2 */
    signed char better_second;      /* 1: the club that is better by the table's points has the second leg at home */
    signed char kind;               /* DEN_EUROPE or DEN_RELEGATION */
} DenTie;

typedef struct {
    int n;
    DenTie t[DEN_TIES_MAX];
    int final;                      /* the tie against DEN_X */
    int ndown;
    signed char down[5];            /* the sources that go down (a 1st Division club there stays in its division) */
} DenPlan;

/* The ties of the season (start year of its rules row) with n clubs in the Superliga. 1, or 0 for no play-off. */
int season_den_plan(int season, int n, DenPlan *p);

/* The form for the format-row check (tools/seasons/play_off_forms.tsv): each tie as "t=first v second.legs" without the
 * spaces, with s when the better club has the second leg at home, the last tie "X" one match at X. Returns out. */
const char *season_den_text(const DenPlan *p, char *out, size_t size);

/* The clubs of the Superliga that the kind's ties hold at their start. */
int season_den_clubs(const DenPlan *p, int kind);

/* What the walk over the ties asks: the club of a source other than DEN_W and DEN_L (0 not known yet, DEN_NONE never),
 * 1 when a club leaves the European play-offs (the cup winner), the clubs of the stage in slot (0 for no such stage), 1
 * when that stage is complete (with its winner and loser). */
typedef struct {
    void *ctx;
    unsigned (*club)(void *ctx, int src);
    int (*out)(void *ctx, unsigned club);
    int (*at)(void *ctx, int slot, unsigned *a, unsigned *b);
    int (*result)(void *ctx, int slot, unsigned *w, unsigned *l);
} DenSide;

typedef struct {
    int slot[DEN_TIES_MAX];         /* the stage slot, -1 not made, -2 no match */
    unsigned win[DEN_TIES_MAX], lose[DEN_TIES_MAX];
    int slots;                      /* the stages made */
    int open;                       /* the ties that are not made and not skipped */
    int next;                       /* the first of them whose clubs are known, or -1 */
    unsigned a, b;                  /* the clubs of tie next */
} DenState;

/* A tie is made when a stage holds its clubs. The places that a later day can read anew (DEN_X, DEN_P7, the 1st
 * Division's clubs) are not asked of a made tie: its other club, or for DEN_X v DEN_P7 the one stage, names it. So the
 * walk gives the same stages on every day and after a load, whatever the European ranks and the cup say by then. */
void season_den_walk(const DenPlan *p, const DenSide *s, DenState *st);

/* The club of a source after the walk (0 when not known). */
unsigned season_den_source(const DenSide *s, const DenState *st, int src);

#endif

/* The promotion play-offs of the Serie C1 groups and of the single Serie C (0.7.4 slice 10, items P13 to P16; spec
 * the research notes). */
#ifndef RECOMP_SEASON_ITA_C_PLAN_H
#define RECOMP_SEASON_ITA_C_PLAN_H

#define ITA_C_GROUPS 3
#define ITA_C_MAX 28
#define ITA_C_ROUNDS 6
#define ITA_C_CLUBS 24                  /* the most rows of a group that the plan reads */

enum { ITA_C_NONE = 0, ITA_C_GROUP8, ITA_C_CROSS8, ITA_C_NAT16, ITA_C_NAT };

/* How a round pairs its clubs. */
enum { ITA_C_PAIR_RANK = 0, ITA_C_PAIR_BRACKET, ITA_C_PAIR_FIXED16, ITA_C_PAIR_SEEDED, ITA_C_PAIR_FREE };
/* The ground. */
enum { ITA_C_HOME_BETTER = 0, ITA_C_HOME_DRAWN, ITA_C_HOME_NEUTRAL };
/* A level tie. */
enum { ITA_C_LEVEL_PEN = 0, ITA_C_LEVEL_HIGH, ITA_C_LEVEL_RANK };
enum { ITA_C_KIND_GROUP = 0, ITA_C_KIND_SECOND, ITA_C_KIND_THIRD, ITA_C_KIND_FOURTH, ITA_C_KIND_CUP };

typedef struct {
    int pairing, legs, level, home;
    int add, from;                      /* the new clubs of the round and their first list slot */
    int clubs, ties;
    int name;                           /* the round's code (+0x07): 10, 20, 30, 120, 130, 150 */
} ItaCRound;

typedef struct {
    int group, place;                   /* group 0 to 2 (of the plan's tables), place 1 the top */
    int points, gd, gf;
    int kind, pool;                     /* pool: the group of a group phase, 0 for the national rounds */
} ItaCEntrant;

typedef struct {
    int form, year, rounds, n;
    int up;                             /* the winners of the last round that go up: 1, or 2 (2018/19) */
    int intergroup;                     /* 1: the play-out of 2018/19 between the play-out winners of groups A and C */
    ItaCRound round[ITA_C_ROUNDS];
    ItaCEntrant e[ITA_C_MAX];           /* in list order: the new clubs of round 0, then of round 1, ... */
} ItaCPlan;

/* A group's final table: clubs, by place the points, goal difference and goals, and the first place of the play-out
 * or direct relegation rows (clubs + 1 for none). */
typedef struct {
    int clubs, first_down;
    int points[ITA_C_CLUBS], gd[ITA_C_CLUBS], gf[ITA_C_CLUBS];
} ItaCGroup;

/* A club of the Coppa Italia Serie C final: its group (-1: none, or not in a group) and place. */
typedef struct { int group, place; } ItaCCupClub;

/* The form of the rules row of season `year` (its start year) and playoffs text, and the plan's fixed parts. */
int ita_c_form(int year, const char *playoffs_text);

/* The Coppa Italia Serie C semi-finals and final of the season from `year`, in the spring of year + 1. */
typedef struct {
    int semi_day, semi_month, semi_gap, draw_day, draw_month, day, month, gap;
} ItaCCupDates;
int ita_c_cup_dates(int year, ItaCCupDates *d);

/* The plan of the season. */
int ita_c_plan(int year, const char *playoffs_text, const ItaCGroup *g, int groups, ItaCCupClub winner,
               ItaCCupClub runner_up, ItaCPlan *p);

/* 1 when entrant a ranks above b: the higher place, then more points, goal difference, goals, the group order. */
int ita_c_better(const ItaCEntrant *a, const ItaCEntrant *b);

/* A side of a round: its entrant (list slot) and the tie of the round before that it won (-1 for a new club). */
typedef struct { int entrant, tie; } ItaCSide;

/* The ties of round r from its 2k sides. */
int ita_c_pairs(const ItaCPlan *p, int r, const ItaCSide *s, int n, int (*rnd)(int n, void *ctx), void *ctx,
                int pair[][2], int *through);

#endif

/* The Belgian third tier by season (season_bel_third_plan.c). Pure: no game state. */
#ifndef RECOMP_SEASON_BEL_THIRD_PLAN_H
#define RECOMP_SEASON_BEL_THIRD_PLAN_H

/* The class's structure (two groups of 16, periods, 0x4216f0) or one of its own. */
enum { SEASON_BEL3_CLASS = 0, SEASON_BEL3_OWN = 1 };

/* The round with three fourth-tier clubs (the final of the Second Amateur Division or Division 2 play-offs). */
enum { SEASON_BEL3_NO_ROUND = 0, SEASON_BEL3_TWO_LEGS, SEASON_BEL3_ONE_MATCH };

typedef struct {
    int groups;         /* 1 one division, 2 two (A and B, from 2024/25 VV and ACFF) */
    int size[2];        /* the clubs of each */
    int meetings;       /* of division A */
    int weeks[2];       /* weeks from the first round to the last of each, 0: the class's dates (season_template.h) */
    int stages;         /* the stages after the groups (group B is stage 0 of two) */
    int up[2];          /* direct promotion places of each */
    int down[2];        /* direct relegation places of each */
    int mini;           /* clubs of the mini league for promotion (half the points, rounded up), 0 none */
    int round_place;    /* the place of division A that plays the round with the fourth tier, 0 none */
    int round;          /* SEASON_BEL3_* */
    int reform;         /* 2015/16: the rounds of 3rd to 6th for the places in the First Amateur Division */
    int acff;           /* division B: top six and bottom six groups with half the points; acff_down go down */
    int acff_down;
    int by_wing;        /* 2023/24: one relegation place for each wing, by place */
    const char *form;   /* the form piece (tools/seasons/play_off_forms.tsv), NULL none */
} SeasonBelThird;

/* SEASON_BEL3_OWN and the form for a season of the rules row, else SEASON_BEL3_CLASS (f is cleared). */
int season_bel_third_form(int season, SeasonBelThird *f);

/* 1 for 2008/09: the promotion round takes the second division's 15th, 16th and 17th (item X24). */
int season_bel_third_x24(int season);

/* The rounds of a table of n clubs. */
int season_bel_third_rounds(int n, int meetings);

/* The week (from 0) of round k of `rounds` in a season of `weeks` weeks. */
int season_bel_third_week(int k, int rounds, int weeks);

/* The best of n clubs in the group's order: more points, then a club whose start points were not rounded up; skip[i]
 * not 0: no promotion. -1 when none. */
int season_bel_third_best(const int *points, const int *half, const int *skip, int n);

/* The wing of a club by its database name: 1 ACFF, 0 VV, -1 the name does not tell (season_bel_third_wing_of). */
int season_bel_third_wing(const char *name);

/* The wing by the latitude of its city: the language border, about 50.745 degrees. */
int season_bel_third_wing_of(double latitude);

/* The fate of the lowest club of a wing in 2023/24: 1 when place (from 1, of n) goes down. wing 1 ACFF. */
int season_bel_third_wing_down(int wing, int place, int n);

#endif

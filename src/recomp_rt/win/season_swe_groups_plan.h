/* The plan of the Swedish third tier in two groups (issue 106). */
#ifndef RECOMP_SEASON_SWE_GROUPS_PLAN_H
#define RECOMP_SEASON_SWE_GROUPS_PLAN_H

typedef struct {
    int clubs;      /* the clubs of the division */
    int size;       /* the clubs of each group */
    int rounds;     /* the rounds of a group: each pair meets twice */
    int up;         /* the places up of each group */
    int down;       /* the places down of each group */
} SweGroupsPlan;

/* 1 and the plan when the row's split reads "2 groups of N" and its count is 2 x N, else 0 (the class's six groups). */
int season_swe_groups_plan(const char *split, int clubs, int up, int down, SweGroupsPlan *out);

/* The play-offs of a row's playoffs text. */
void season_swe_groups_playoffs(const char *text, int *up, int *down);

/* The values of *down above. */
enum {
    SWE_PO_NO_DOWN = 0,
    SWE_PO_LOWER,           /* the club of each group plays a club of the tier below */
    SWE_PO_EACH_OTHER       /* 2019/20: the clubs of the two groups play each other */
};

/* The group whose runner-up meets the Superettan 13th in a season of the rules table: 0 Norra, 1 Sodra. */
int season_swe_po_group13(int season);

/* The form. */
#define SWE_PO_TEXT 64
int season_swe_po_text(int season, const char *text, char out[SWE_PO_TEXT]);

/* The group of each of n clubs: 0 Norra for the `size` clubs of the highest score, 1 Sodra for the others. */
#define SWE_GROUPS_MAX_CLUBS 128
void season_swe_groups_deal(const int *north, int n, int size, int *group);

#endif

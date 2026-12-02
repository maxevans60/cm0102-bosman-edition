/* The regions and the final ties of the Japanese transition season of 2026 (0.7.4 slice 22, item S05;
 * season_jap_vision.c).
 *
 * This file is pure (no game memory): the unit test tests/seasons/test_season_jap_vision.c runs it. */
#ifndef RECOMP_SEASON_JAP_VISION_PLAN_H
#define RECOMP_SEASON_JAP_VISION_PLAN_H

#define JAP_VISION_CLUBS 40
#define JAP_VISION_GROUPS 4
#define JAP_VISION_ROUNDS 22            /* 12 clubs a group at most */
#define JAP_EAST 0
#define JAP_WEST 1

/* The place of a club's town from the north-east to the south-west of Japan by a part of its name, or -1. */
int jap_vision_place(const char *name);

/* The region of each of n clubs (n even): the n / 2 clubs whose towns come first are the East, the others the West. A
 * club whose town is not known comes after the others; level clubs by id. Returns 0 on a bad count. */
int jap_vision_regions(int n, const char *const *name, const unsigned *id, int *region);

/* The stage of the tie of rank r (0 the first places) among `ties`: the final is the last. */
int jap_vision_stage(int ties, int rank);
int jap_vision_rank(int ties, int stage);

/* The clubs of the tie of rank r in a table order with the East before the West: list[0] plays the first match (or the
 * only one) at home, list[1] the second leg. Two legs: the West has the first, the East the second (the J1 page). One
 * match: the East is at home (J2 and J3: the A group's club; with two groups here the East). */
void jap_vision_tie(int ties, int rank, int legs, int list[2]);

/* ---- J2 and J3: four groups (X22) ---- */

/* The group of 2026 (0 East A, 1 East B, 2 West A, 3 West B) of a club of the 40 by a part of its name, 4 for a club of
 * the 2026 J1, or -1. */
int jap_vision_real(const char *name);
/* The index of the club in the list of the 60 (the 40, then the J1 clubs), or -1: two records of one club share it. */
#define JAP_VISION_REAL 60
int jap_vision_slot(const char *name);
/* 1 for a second, youth, school or university team by its name. */
int jap_vision_other(const char *name);

/* The group of each of n clubs (4 k): a club of the 40 its real one, the others (the north-east first) the places left,
 * group by group. Returns k, or 0 on a bad count. */
int jap_vision_groups(int n, const char *const *name, const unsigned *id, int *group);

typedef struct {
    int rounds, count[JAP_VISION_ROUNDS];
    int home[JAP_VISION_ROUNDS][JAP_VISION_CLUBS / 2], away[JAP_VISION_ROUNDS][JAP_VISION_CLUBS / 2];
} JapVisionRounds;

/* A double round robin in each group, all groups on the same days. Returns the rounds, or 0. */
int jap_vision_rounds(int n, const int *group, JapVisionRounds *r);

/* The 4 k ties of the groups of k: first ties of rank r (side 0 East, 1 West) in stages 0 to 2 k - 1, then the second
 * ties (1 for the losers) in stages 2 k to 4 k - 1, the final last. */
int jap_vision_first(int rank, int side);
int jap_vision_second(int k, int rank, int losers);
/* The stage is a second tie: its rank and losers. */
void jap_vision_second_of(int k, int stage, int *rank, int *losers);

/* 1 when the second club's regional record (points, goal difference, goals scored) is better than the first's: the host
 * of a second tie. */
int jap_vision_better(const int a[3], const int b[3]);

const char *jap_vision_form(int k, char *out, unsigned size);

#endif

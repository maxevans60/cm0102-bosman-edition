/* The Danish 2nd Divisions by season (0.7.4 slice 15b, items S09 and P36): the groups, the second stage, the ties and
 * the places. */
#ifndef RECOMP_SEASON_DEN_SECOND_PLAN_H
#define RECOMP_SEASON_DEN_SECOND_PLAN_H

#include <stddef.h>

#define DEN2_CLUBS_MAX 32
#define DEN2_GROUPS_MAX 3
#define DEN2_ROUNDS_MAX 48
#define DEN2_PAIRS_MAX 16
#define DEN2_STAGE 12               /* the clubs of a group of the second stage */

enum { DEN2_NO_STAGE, DEN2_CARRY_MUTUAL, DEN2_CARRY_ALL };
enum { DEN2_WEST, DEN2_EAST };

typedef struct {
    int groups, size;               /* the groups and the clubs of each */
    int stage;                      /* the second stage and the points that it carries */
    int top;                        /* the clubs of each group in the promotion group */
    int up, down;                   /* the clubs that move directly: of each group, or of the promotion group and of the
                                     * relegation group */
    int promo_place, promo_first;   /* the place of the promotion tie (0 none) and the group at home first */
    int releg_place, releg_first;   /* the same for the relegation tie: its loser goes down */
} Den2Plan;

typedef struct {
    int rounds;
    int count[DEN2_ROUNDS_MAX];
    int home[DEN2_ROUNDS_MAX][DEN2_PAIRS_MAX], away[DEN2_ROUNDS_MAX][DEN2_PAIRS_MAX];
} Den2Rounds;

/* The form of a season of groups (2005/06 to 2020/21). 0 for a season of one table. */
int season_den2_plan(int season, Den2Plan *p);

/* All the clubs that go up and down directly. */
int season_den2_up(const Den2Plan *p);
int season_den2_down(const Den2Plan *p);

/* The rounds of the groups for group[] of n clubs: each group a double round robin, all on the same days. */
int season_den2_first(const Den2Plan *p, const int *group, int n, Den2Rounds *r);

/* The rounds of the second stage for section[] (0 promotion, 1 relegation) and group[] of n clubs. 0 when none. */
int season_den2_second(const Den2Plan *p, const int *group, const int *section, int n, Den2Rounds *r);

/* The most rounds of the second stage for groups of these sizes (its sections are known only after the first stage). */
int season_den2_second_rounds(const Den2Plan *p, const int *size);

/* The matches of a club in its last table: its own group (carried as the form says) and its section. */
int season_den2_matches(const Den2Plan *p, const int *group, const int *section, int n, int club);

/* The section of a place (from 0) of a group of `size` clubs. */
int season_den2_section(const Den2Plan *p, int place);

/* The ties for the format-row check (tools/seasons/play_off_forms.tsv): "W2vE2.2", the promotion tie first. */
const char *season_den2_text(const Den2Plan *p, char *out, size_t size);

/* The real group (0 to 2) of a club (the name of its record) in the first season of a game, or -1
 * (season_den_groups_table.c, made from the club lists). */
typedef struct { int season, group; const char *club; } Den2Club;
extern const Den2Club season_den2_clubs[];
extern const int season_den2_club_count;
int season_den2_real_group(int season, const char *club);

#endif

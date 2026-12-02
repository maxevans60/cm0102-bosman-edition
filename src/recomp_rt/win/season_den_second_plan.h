/* The Danish 2nd Divisions by season (0.7.4 slice 15b, items S09 and P36): the groups, the second stage, the ties and
 * the places. Pure functions: no game memory, so ctest season_den_second_plan runs them alone. The game side is
 * season_den_groups.c.
 *
 * Sources, read on 2 December 2026: en.wikipedia.org "2006-07 Danish 2nd Divisions" to "2020-21 Danish 2nd Divisions"
 * (the tables and the play-off sections), da.wikipedia.org "2. division (fodbold)", the rows of
 * docs/research/rules-0.6.0/den.tsv. No season page of 2005/06 was read: its row and the Danish page give it.
 * - 2005/06, 2006/07: 2 groups of 14; 2007/08 to 2014/15: 2 of 16; 2020/21: 2 of 14. Each club meets its group twice.
 * - 2015/16 to 2017/18: 3 groups of 8, two meetings (14 matches). The top 4 of each play the promotion group of 12, the
 *   others the relegation group of 12. "The points and goals that the teams won in the autumn group against other
 *   participants in the promotion group" are carried, and a club meets only the 8 clubs of the other groups, twice (22
 *   matches in the new table: 6 carried, 16 played).
 * - 2018/19, 2019/20: 2 groups of 12, two meetings (22 matches), then the top 6 and the bottom 6 of each in new groups
 *   of 12. The tables of 2018/19 show 33 matches and all the points, so each club meets the 11 others once more (that
 *   the 11 matches are one round robin is an inference). 2019/20 stopped after 17 matches and played 6 more: the planned
 *   form plays (L22), with the real end: 1 up, and "the number of relegation spots were reduced to two" (the page; row
 *   den-swe-112).
 * - The ties have two legs. The group at home first is that of the season's page; 2005/06 has no source and takes the
 *   side of 2006/07. Away goals counted (Hvidovre v FC Fyn 1-1 in 2007, Nordvest v Blokhus 2-2 in 2011).
 * - 2010/11 and 2011/12: the two winners play for one place in the 1st Division.
 * - 2012/13: en.wikipedia.org says that the tie of the two 14ths decided a place that a bankruptcy opened; da.wikipedia.org
 *   gives the tie of the third lowest clubs. danskfodbold.com (season 2013) calls it extraordinary too. It was played, so
 *   the game plays it. 2009/10: the loser's relegation
 *   was cancelled later for a bankruptcy. The rule plays. */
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

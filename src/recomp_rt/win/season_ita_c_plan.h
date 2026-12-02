/* The promotion play-offs of the Serie C1 groups and of the single Serie C (0.7.4 slice 10, items P13 to P16; spec
 * docs/specs/2026-12-01-release-0.7.4-spec.md). A shape that only Italy plays (L7): the game code is
 * season_ita_c_playoff.c, this is its pure part (no game memory; ctest season_ita_c_plan).
 *
 * The forms by the season of the rules row (its playoffs text must hold the form's words, so a changed row plays none):
 * - GROUP8, 2013/14 (rows ita-208, ita-209, "2nd to 9th"): in each C1 group the 2nd to the 9th; quarter-finals of one
 *   match at the higher place, 2nd v 9th, 3rd v 8th, 4th v 7th, 5th v 6th; semi-finals the winners of 2v9 and 5v6, and of
 *   3v8 and 4v7; semi-finals and final of two legs, the higher place at home in the second leg. A level tie: extra time
 *   and penalties, no away goals and no better place (it.wikipedia "Lega Pro Prima Divisione 2013-2014", Play-off:
 *   "il miglior piazzamento in classifica e i goal segnati in trasferta non favoriscono una squadra").
 * - CROSS8, 2014/15 and 2015/16 (rows ita-230 to ita-249, "two best 4th"): the 2nd and the 3rd of each of the three
 *   groups and the two best 4th, ranked by place, then points; a preliminary round of one match at the higher rank,
 *   1st v 8th, 2nd v 7th, 3rd v 6th, 4th v 5th; semi-finals the winners of 1v8 and 4v5, and of 2v7 and 3v6; semi-finals
 *   and final of two legs, the better place at home in the second leg; extra time and penalties, no away goals
 *   (en.wikipedia "2014-15 Lega Pro", the play-off bracket: Benevento (C 2nd) v Como (A 4th), Bassano (A 2nd) v Juve
 *   Stabia (C 4th), Ascoli (B 2nd) v Reggiana (B 3rd), Matera (C 3rd) v Pavia (A 3rd), then Como v Matera and Bassano v
 *   Reggiana; it.wikipedia "Lega Pro 2015-2016": "il vantaggio del fattore campo alle squadre meglio piazzate", extra
 *   time and penalties, away goals do not count). How the two best 4th are chosen is not stated: points, then goal
 *   difference, then goals (lead decision of slice 10).
 * - NAT16, 2016/17 (rows ita-264 to ita-266, "28 clubs"): the 3rd to the 10th of each group, one match at the higher
 *   place, 3rd v 10th, 4th v 9th, 5th v 8th, 6th v 7th, the higher place through on a level score; then 16 clubs in
 *   eight fixed ties of two legs with the three 2nd and the Coppa Italia Lega Pro winner, the better rank at home in the
 *   second leg and through on a level aggregate; then a drawn bracket of eight: quarter-finals of two legs, semi-finals
 *   and final of one match at a ground of the league, extra time and penalties (it.wikipedia "Lega Pro 2016-2017").
 * - NAT, 2017/18 on (rows ita-281 on, "28 clubs"): the group phase of the 4th to the 10th of each group (the 5th v the
 *   10th, the 6th v the 9th, the 7th v the 8th, then the 4th v the lowest winner and the other two winners, one match at
 *   the higher place, the higher place through on a level score), the national phase (the six winners with the three 3rd
 *   and the cup's club, then the five winners with the three 2nd: seeds at home in the second leg and through on a level
 *   aggregate, in 2018/19 the side of the better place, then points, "con l'unica eventuale eccezione della squadra
 *   qualificata a questa fase tramite la Coppa Italia Serie C", it.wikipedia "Serie C 2018-2019"; the other clubs drawn against them, the seeds the new clubs and the best-ranked winner) and the final
 *   four (drawn ties of two legs, extra time and penalties). The final: 2017/18 one match at a neutral ground (Pescara);
 *   2018/19 none, the two winners of the final four both go up; 2019/20 every national round one match at the seed's
 *   ground, the semi-finals and the final one match at the better rank's ground (the form played after the 2020 stop);
 *   from 2020/21 two legs (it.wikipedia "Serie C 2017-2018" to "Serie C 2022-2023").
 *
 * The cup's club (NAT16, NAT): the Coppa Italia Serie C winner when it ended the season 4th or lower (2016/17: 3rd
 * or lower, the source names only the 1st, the last and the play-out places as excluded) and above the play-out
 * places (it then leaves its group's phase, and the next place joins it), else the runner-up the same way,
 * else (NAT) the 4th of the winner's group, whose 11th joins the group phase (2017/18: the best 4th of the three groups,
 * it.wikipedia "Serie C 2017-2018", "in subordine, dalla migliore delle quarte classificate dei tre gironi"; the winner's
 * group from 2018/19, "Serie C 2018-2019"), or (NAT16) the best 3rd by points, whose group phase takes the 4th to the
 * 11th. With no cup result: the best 4th (NAT) or 3rd (NAT16) by points (2020/21, the cup not held: it.wikipedia "Serie C
 * 2020-2021", "la migliore squadra quarta classificata tra i tre gironi"). A winner of
 * the 2nd place in 2016/17 counts as excluded, as in the later rules (lead decision of slice 10). */
#ifndef RECOMP_SEASON_ITA_C_PLAN_H
#define RECOMP_SEASON_ITA_C_PLAN_H

#define ITA_C_GROUPS 3
#define ITA_C_MAX 28
#define ITA_C_ROUNDS 6
#define ITA_C_CLUBS 24                  /* the most rows of a group that the plan reads */

enum { ITA_C_NONE = 0, ITA_C_GROUP8, ITA_C_CROSS8, ITA_C_NAT16, ITA_C_NAT };

/* How a round pairs its clubs. RANK: within each pool, the best rank left v the worst rank left (the pools in order,
 * the ties of a pool by its best club). BRACKET: the winner of tie t of the round before v the winner of tie k - 1 - t
 * (k ties before). FIXED16: the second round of 2016/17. SEEDED: the seeds (the new clubs of the round and the
 * best-ranked winner) v the other clubs, drawn. FREE: every club drawn. */
enum { ITA_C_PAIR_RANK = 0, ITA_C_PAIR_BRACKET, ITA_C_PAIR_FIXED16, ITA_C_PAIR_SEEDED, ITA_C_PAIR_FREE };
/* The ground. BETTER: one match at the better side, two legs with the better side at home in the second; the better
 * side of a SEEDED round is its seed. DRAWN: as drawn. NEUTRAL: one match at a neutral ground. */
enum { ITA_C_HOME_BETTER = 0, ITA_C_HOME_DRAWN, ITA_C_HOME_NEUTRAL };
/* A level tie. PEN: extra time and penalties, no away goals. HIGH: the better side through (no extra time); the better
 * side of a SEEDED round is its seed. RANK: the side of the better place, then points, through, also when it is not the
 * seed (2018/19, the national phase). */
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

/* The Coppa Italia Serie C semi-finals and final of the season from `year`, in the spring of year + 1: the day and month
 * (1 to 12) of the first legs, the days to the second legs, and the day of the final's draw (3 days after the semi-finals).
 * The original's dates (semi-finals 11 and 25 April, final about 9 and 16 May) end after the groups, so the winner was not
 * known when the play-off was drawn. Real dates, it.wikipedia "Coppa Italia Lega Pro 2016-2017", "Coppa Italia Serie C
 * 2017-2018" to "2025-2026" (one date for both semi-finals; 2017/18 had 21 February and 6 March). The final of 2019/20 (one
 * match on 27 June 2020, after the stop) takes 8 and 22 April, and 2026/27 on the dates of 2025/26 (inference). 0 before
 * 2016. */
typedef struct {
    int semi_day, semi_month, semi_gap, draw_day, draw_month, day, month, gap;
} ItaCCupDates;
int ita_c_cup_dates(int year, ItaCCupDates *d);

/* The plan of the season: GROUP8 takes groups 1 (the host group's table as g[0]), the others 3. Returns 0 when the play-off
 * is not held: no form, or a group too small for its places. */
int ita_c_plan(int year, const char *playoffs_text, const ItaCGroup *g, int groups, ItaCCupClub winner,
               ItaCCupClub runner_up, ItaCPlan *p);

/* 1 when entrant a ranks above b: the higher place, then more points, goal difference, goals, the group order. */
int ita_c_better(const ItaCEntrant *a, const ItaCEntrant *b);

/* A side of a round: its entrant (list slot) and the tie of the round before that it won (-1 for a new club). */
typedef struct { int entrant, tie; } ItaCSide;

/* The ties of round r from its 2k sides: pair[t][0] at home first (or at home in one match), pair[t][1] the other,
 * each an index into s. through[t] is the side (0 or 1) that goes through on a level score in a HIGH round. rnd(n, ctx)
 * gives 0 to n - 1 for the draws. Returns k, or 0 when the sides do not fit the round. */
int ita_c_pairs(const ItaCPlan *p, int r, const ItaCSide *s, int n, int (*rnd)(int n, void *ctx), void *ctx,
                int pair[][2], int *through);

#endif

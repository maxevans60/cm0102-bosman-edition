/* The MLS of real life from 2002 (0.7.2 gap row 7): its conferences, its unbalanced schedule and its play-off.
 *
 * The game's MLS edition Y plays in calendar year Y (UsaMls::create_schedule 0x9072d0 writes year offset 0 for its
 * first round, 29 March, 0x907356..0x907367), so edition Y is the real season Y. 2001 is the original's form
 * (three divisions of 4, which is real 2001). Sources: docs/research/2026-11-15-mls-seasons.tsv (Wikipedia season
 * and play-off pages, RSSSF), read 15 November 2026.
 *
 * This file is pure (no game memory): the unit test tests/seasons/test_season_mls_plan.c runs it. */
#ifndef RECOMP_SEASON_MLS_PLAN_H
#define RECOMP_SEASON_MLS_PLAN_H

#define MLS_FIRST_SEASON 2002       /* the first season of two conferences */
#define MLS_LAST_KNOWN 2028         /* later editions keep this season's form. 2027 is the sprint season of the
                                     * calendar move (O31), 2028 the season 2027-28: five divisions, one table and a
                                     * play-off of 16 (docs/research/2026-12-06-mls-2027-format.md) */
#define MLS_MAX_CLUBS 32
#define MLS_MAX_ROUNDS 80
#define MLS_MAX_MATCHES (MLS_MAX_CLUBS * 40 / 2)

enum { MLS_EAST = 0, MLS_WEST = 1 };
#define MLS_MAX_GROUPS 5            /* the conferences (2) or the divisions (5, from 2027-28) of a season */
#define MLS_DIVISION_CLUBS 6        /* the clubs of a division of 2027-28 */

/* The regular season of a season: a club meets each club of its own conference `own` times and each club of the
 * other conference `other` times. Then extra matches against its own conference bring each club to `own_to` games,
 * and extra matches against the other conference (each `unit` matches with one club: 2 = one designated rival met
 * home and away) bring it to `games`. */
typedef struct {
    int season, own, other, own_to, games, unit;
    int divisions;                  /* 0: the groups are the two conferences. 5 (2027-28 on): the groups are the five
                                     * divisions, own the meetings in the division and other with each other club, and
                                     * a league of 5 divisions of 6 plays the real schedule (season_mls_plan) */
} MlsSchedule;

/* The play-off of a season. `east` and `west` clubs (the best of each conference table) and `wild` clubs of either
 * conference by points (the best clubs not in yet), each wild club in its own conference's bracket when that bracket
 * has room (each bracket holds (east + west + wild) / 2), else in the other. Inside a bracket each round brings the
 * clubs left down to 8, 4, 2 and then 1 (the conference champion): with c clubs left a round to t clubs has c - t
 * matches, the best club left against the worst club left, and the best clubs need no match (a bye). With `fixed` the
 * bracket is not re-seeded: the winner of a tie takes the place in the list of the better seed of that tie, so with 8
 * clubs the winners of 1 v 8 and 4 v 5 meet, and of 2 v 7 and 3 v 6 (the better seed of the two clubs is at home).
 * With `single` there are no conference brackets: the clubs of all three counts are the best of the overall order in
 * one bracket, the conference winners its first seeds, and its last two clubs play the final. legs[k] is the
 * number of legs of the round to 8, 4, 2 and 1 clubs (2: two legs on aggregate; MLS_SERIES: a best-of-three series
 * of one-match games, 0.7.4 slice 19). The final is one match: at the better club's ground from 2012, at a neutral
 * ground before (final_neutral). */
#define MLS_SERIES 3                /* legs of a round: a series of one-match games, the first to win two goes on */
#define MLS_SERIES_GAMES 3
#define MLS_POINTS_GAMES 4          /* a points series: three games, and one to decide 4 points to 4 (below) */
enum { MLS_RESEED = 0, MLS_FIXED = 1, MLS_FIXED_FROM_8 = 2 };   /* MLS_FIXED_FROM_8: re-seeded after the round to 8 */
typedef struct {
    int season, east, west, wild, legs[4], final_neutral, fixed, single;
    int points;                     /* 1: a series goes to the first club with 5 points (win 3, draw 1) */
    int divisions;                  /* 2027-28 on: one bracket (single) of the `east` division winners, each the best
                                     * club of its division in the Division Series table, and the `wild` best other
                                     * clubs of the one table, all seeded by the one table (season_mls.c brackets) */
} MlsPlayoff;

const MlsSchedule *season_mls_schedule(int season);   /* NULL before MLS_FIRST_SEASON */
const MlsPlayoff *season_mls_playoff(int season);     /* NULL before MLS_FIRST_SEASON */

/* The shape of a play-off with ne East and nw West clubs in the league: the size of each bracket (bracket[0] East,
 * bracket[1] West: the qualifiers of the conference and the wild clubs, which fill the brackets to the same size
 * when they can) and the targets of its rounds (8, 4, 2, 1: the rounds that some bracket needs). Returns the number
 * of rounds before the final. */
int season_mls_playoff_rounds(const MlsPlayoff *p, int ne, int nw, int bracket[2], int targets[4]);

/* The legs of the round to t clubs (8, 4, 2 or 1): 1, 2 or MLS_SERIES. */
int season_mls_round_legs(const MlsPlayoff *p, int t);

/* The result of a game of a points series for its side a. */
enum { MLS_GAME_NONE = 0, MLS_GAME_A = 1, MLS_GAME_B = 2, MLS_GAME_DRAW = 3 };

/* The side of a points series that goes on after `games` games: 0 (a), 1 (b), -1 not decided. The first with 5 points;
 * after the fourth game its winner. */
int season_mls_points_winner(const int *result, int games);

/* 1 when a level game of a points series goes to sudden death and penalties: the third game of clubs level on points
 * (the series is then level after it) and the fourth. Else a level game is a draw after its sudden-death period. */
int season_mls_points_decides(const int *result, int game);

/* The play-off of a save made before the series and the single bracket (0.7.3): 2002 was two conference brackets of 4
 * of two legs. stages: the league's stage count. */
const MlsPlayoff *season_mls_playoff_saved(int season, int stages);

/* The games of a series at most: 3, or 4 in a points series. */
int season_mls_series_games(const MlsPlayoff *p);

/* 1 when the clubs of a bracket are put in seed order again after the round to t clubs. */
int season_mls_reseeds(const MlsPlayoff *p, int t);

/* The form of a play-off for the shape key: "9+9+0.1311.fixed" (the counts, the legs to 8, 4, 2 and 1 clubs, 0 no such
 * round), with "top" for a single bracket, "pts" for a points series and "n" for a neutral final. */
void season_mls_form(const MlsPlayoff *p, char *out, int size);

/* The stage count of a season of the new form with ne East and nw West clubs: the two conference tables, the rounds
 * (a series round season_mls_series_games stages, those after the second only when a tie is open; the count drops by
 * one for each that is not played) and the final. */
int season_mls_stage_count(const MlsPlayoff *p, int ne, int nw);

/* The side of a series that goes on after games won wins_a and wins_b: 0 (a), 1 (b), -1 not decided. */
int season_mls_series_winner(int wins_a, int wins_b);

/* The matches of a round that brings c clubs (in seed order, 0 the best) down to t: m = c - t matches between the
 * 2m worst clubs, the best of them against the worst. pairs[2k] is the better seed, pairs[2k + 1] the worse.
 * Returns m (0 when c <= t). */
int season_mls_round_pairs(int c, int t, int *pairs);

/* The conference of a club by its name in a season: MLS_EAST, MLS_WEST, or -1 when the name is not known. From
 * 2027-28 there are no conferences; this gives the conference of 2027 (the All-Star squads of the game). */
int season_mls_conference(const char *name, int season);

/* The divisions of 2027-28 (mlssoccer.com, 3 December 2026), in this order. */
enum { MLS_NORTHEAST = 0, MLS_SOUTHEAST = 1, MLS_CENTRAL = 2, MLS_NORTHWEST = 3, MLS_SOUTHWEST = 4 };

/* The division of a club by its name: MLS_NORTHEAST to MLS_SOUTHWEST, or -1 when the name is not known. */
int season_mls_division(const char *name);

/* The group of a club in a season: its division when the schedule has divisions, else its conference. */
int season_mls_group(const char *name, int season);

/* The name of a division, for the log. */
const char *season_mls_division_name(int division);

/* The rounds of the Division Series of 2027-28 in a plan of the real schedule: five once a month before the winter
 * break (rounds 2, 6, 10, 14 and 18 of 34) and the last five. */
int season_mls_division_round(int round);

typedef struct {
    int home, away, round;
} MlsMatch;

typedef struct {
    int n;                              /* clubs */
    int groups;                         /* 2, or the divisions of the schedule */
    int real;                           /* 1: the real schedule of 5 divisions of 6 (season_mls_plan) */
    int own, other;                     /* the base meetings played (the schedule's, or fewer for more clubs) */
    int conf[MLS_MAX_CLUBS];
    int meet[MLS_MAX_CLUBS][MLS_MAX_CLUBS];
    int games[MLS_MAX_CLUBS], home[MLS_MAX_CLUBS];
    int first[MLS_MAX_CLUBS][MLS_MAX_CLUBS];   /* the home club of a pair's first meeting */
    int matches, rounds;
    MlsMatch m[MLS_MAX_MATCHES];
} MlsPlan;

/* Plans the regular season of n clubs (conf[i] MLS_EAST, MLS_WEST, or -1: the conference with fewer clubs) with
 * the schedule s. `turn` turns the club order (the edition year), so the extras differ by season. Each match gets
 * a round: no club plays twice in a round. Returns the number of rounds, or 0 (why holds the reason).
 * With divisions (2027-28 on) conf[i] is the division (0 to 4, or -1: the division with fewest clubs). Five divisions
 * of 6 play the real schedule in 34 rounds: each club of its division at home and away in the 10 rounds of
 * season_mls_division_round, the other 24 clubs once in the other 24 rounds, 12 at home, 3 of each other division at
 * home, and the home club of a pair of two divisions changes with the parity of `turn`. Other counts get the plan of
 * the conferences with the divisions as its groups. */
int season_mls_plan(const MlsSchedule *s, int n, const int *conf, int turn, MlsPlan *out, char *why, int why_size);

/* The most games of a club in the plan of these clubs (conf as season_mls_plan's), for the rows' lists: the schedule's,
 * or the round robin of a conference that has more clubs than that. */
int season_mls_row_games(const MlsSchedule *s, int n, const int *conf);

#endif

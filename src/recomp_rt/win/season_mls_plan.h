/* The MLS of real life from 2002 (0.7.2 gap row 7): its conferences, its unbalanced schedule and its play-off. */
#ifndef RECOMP_SEASON_MLS_PLAN_H
#define RECOMP_SEASON_MLS_PLAN_H

#define MLS_FIRST_SEASON 2002       /* the first season of two conferences */
#define MLS_LAST_KNOWN 2028         /* later editions keep this season's form. 2027 is the sprint season of the
                                     * calendar move (O31), 2028 the season
                                     * 2027-28: five divisions, one table and a
                                     * play-off of 16
                                     * (the research notes).
                                     * */
#define MLS_MAX_CLUBS 32
#define MLS_MAX_ROUNDS 80
#define MLS_MAX_MATCHES (MLS_MAX_CLUBS * 40 / 2)

enum { MLS_EAST = 0, MLS_WEST = 1 };
#define MLS_MAX_GROUPS 5            /* the conferences (2) or the divisions (5, from 2027-28) of a season */
#define MLS_DIVISION_CLUBS 6        /* the clubs of a division of 2027-28 */

/* The regular season of a season: a club meets each club of its own conference `own` times and each club of the other
 * conference `other` times. */
typedef struct {
    int season, own, other, own_to, games, unit;
    int divisions;                  /* 0: the groups are the two conferences. 5 (2027-28 on): the groups are the five
                                     * divisions, own the meetings in the division
                                     * and other with each other club, and a
                                     * league of 5 divisions of 6 plays the real
                                     * schedule (season_mls_plan). */
} MlsSchedule;

/* The play-off of a season. `east` and `west` clubs. */
#define MLS_SERIES 3                /* legs of a round: a series of one-match games, the first to win two goes on */
#define MLS_SERIES_GAMES 3
#define MLS_POINTS_GAMES 4          /* a points series: three games, and one to decide 4 points to 4 (below) */
enum { MLS_RESEED = 0, MLS_FIXED = 1, MLS_FIXED_FROM_8 = 2 };   /* MLS_FIXED_FROM_8: re-seeded after the round to 8 */
typedef struct {
    int season, east, west, wild, legs[4], final_neutral, fixed, single;
    int points;                     /* 1: a series goes to the first club with 5 points (win 3, draw 1) */
    int divisions;                  /* 2027-28 on. */
} MlsPlayoff;

const MlsSchedule *season_mls_schedule(int season);   /* NULL before MLS_FIRST_SEASON */
const MlsPlayoff *season_mls_playoff(int season);     /* NULL before MLS_FIRST_SEASON */

/* The shape of a play-off with ne East and nw West clubs in the league. */
int season_mls_playoff_rounds(const MlsPlayoff *p, int ne, int nw, int bracket[2], int targets[4]);

/* The legs of the round to t clubs (8, 4, 2 or 1): 1, 2 or MLS_SERIES. */
int season_mls_round_legs(const MlsPlayoff *p, int t);

/* The result of a game of a points series for its side a. */
enum { MLS_GAME_NONE = 0, MLS_GAME_A = 1, MLS_GAME_B = 2, MLS_GAME_DRAW = 3 };

/* The side of a points series that goes on after `games` games: 0 (a), 1 (b), -1 not decided. */
int season_mls_points_winner(const int *result, int games);

/* 1 when a level game of a points series goes to sudden death and penalties: the third game of clubs level on points
 * (the series is then level after it) and the fourth. */
int season_mls_points_decides(const int *result, int game);

/* The play-off of a save made before the series and the single bracket (0.7.3): 2002 was two conference brackets of 4
 * of two legs. stages: the league's stage count. */
const MlsPlayoff *season_mls_playoff_saved(int season, int stages);

/* The games of a series at most: 3, or 4 in a points series. */
int season_mls_series_games(const MlsPlayoff *p);

/* 1 when the clubs of a bracket are put in seed order again after the round to t clubs. */
int season_mls_reseeds(const MlsPlayoff *p, int t);

/* The form of a play-off for the shape key: "9+9+0.1311.fixed" (the counts, the legs to 8, 4, 2 and 1 clubs, 0 no
 * such round), with "top" for a single bracket, "pts" for a points series and "n" for a neutral final. */
void season_mls_form(const MlsPlayoff *p, char *out, int size);

/* The stage count of a season of the new form with ne East and nw West clubs. */
int season_mls_stage_count(const MlsPlayoff *p, int ne, int nw);

/* The side of a series that goes on after games won wins_a and wins_b: 0 (a), 1 (b), -1 not decided. */
int season_mls_series_winner(int wins_a, int wins_b);

/* The matches of a round that brings c clubs (in seed order, 0 the best) down to t: m = c - t matches between the 2m
 * worst clubs, the best of them against the worst. pairs[2k] is the better seed, pairs[2k + 1] the worse. */
int season_mls_round_pairs(int c, int t, int *pairs);

/* The conference of a club by its name in a season. */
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

/* Plans the regular season of n clubs (conf[i] MLS_EAST, MLS_WEST, or -1: the conference with fewer clubs) with the
 * schedule s. `turn` turns the club order (the edition year), so the extras differ by season. */
int season_mls_plan(const MlsSchedule *s, int n, const int *conf, int turn, MlsPlan *out, char *why, int why_size);

/* The most games of a club in the plan of these clubs (conf as season_mls_plan's), for the rows' lists: the
 * schedule's, or the round robin of a conference that has more clubs than that. */
int season_mls_row_games(const MlsSchedule *s, int n, const int *conf);

#endif

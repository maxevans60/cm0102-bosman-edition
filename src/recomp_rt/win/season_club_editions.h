/* The editions of the club cups of the rules table (0.6.2 slice 9a; spec
 * docs/specs/2026-10-30-future-play-0.6.2-spec.md, slice 9a). */
#ifndef RECOMP_SEASON_CLUB_EDITIONS_H
#define RECOMP_SEASON_CLUB_EDITIONS_H

#include "season_rules.h"

#define SEASON_CWC_CYCLE 4              /* the Club World Cup after the table, in years (Q3) */

/* A club cup of the table: its `comp`, 1 for one edition a calendar year (0: one a season), 1 when the dates start
 * after the first ";" of the text (ACL Two: its qualifying comes first). */
typedef struct {
    const char *comp;
    int calendar;
    int skip_first_clause;
} SeasonClubCup;

typedef struct {
    int first, last;                    /* days of the year (from 0) of `year` and `last_year` */
    int year, last_year;                /* the calendar years of the first and the last date */
    int clubs;                          /* the club count of the edition */
    int legs, final_legs;               /* 1 or 2 */
    const SeasonRule *row;              /* the table row that gives the edition */
    int open_end;                       /* 1 while the text gives no last day (see season_club_edition_in_table) */
} SeasonClubEdition;

/* Day of the year from 0, with the month starts of Date.cpp (0x9b8448, 0x9b8460) and its leap test. */
int season_club_is_leap(int y);
int season_club_day_of_year(int day, int month, int year);

/* The edition of year y (a calendar year, or a season for a cup of one edition a season) by the rules of y, with the
 * after-table rule: 1 when it is held and its dates and clubs are known. */
int season_club_edition(const SeasonClubCup *k, int y, SeasonClubEdition *e);

/* The edition of the table alone (no after-table rule). */
int season_club_edition_in_table(const SeasonClubCup *k, int y, SeasonClubEdition *e);

/* The last year with an edition of the table, 0 when none. */
int season_club_last_edition(const SeasonClubCup *k);

/* 1 when the cup continues after its last table edition: its last row is not "not held". */
int season_club_continues(const SeasonClubCup *k);

/* The first year from y on with an edition (season_club_edition), 0 when none ever comes. */
int season_club_next_edition(const SeasonClubCup *k, int y);

/* Edition e moved by `years`, with the same days and months (29 February becomes 1 March). */
void season_club_edition_move(SeasonClubEdition *e, int years);

/* The row of the Club World Cup class `file` in season s: the latest row up to s; after the table the last held row
 * every SEASON_CWC_CYCLE years from its season when the last row is not held (Q3). */
const SeasonRule *season_club_world_row(const char *file, int s);

/* A round of a club cup: its id (0x14, 0x78, 0x82, 0x96), teams, ties, new clubs, the first list index of the new
 * clubs, legs (1 or 2) and the day of its first leg (a day of the year of e->year; it may pass 365). */
typedef struct { int id, teams, ties, fresh, first, legs, match; } SeasonClubRound;

/* A knockout of n clubs with the byes in the first round: the rounds and their days, evenly from the first day to the
 * final on the last day (7 days before it for two legs). */
int season_club_plan_knockout(const SeasonClubEdition *e, int n, SeasonClubRound *r);

/* 1 when day doy of year y. */
int season_club_meets_duty(int y, int doy);

/* The rounds of an edition of comp with n clubs: the stepladder of the FIFA Intercontinental Cup, or a knockout. */
int season_club_plan_rounds(const char *comp, const SeasonClubEdition *e, int n, SeasonClubRound *r);

/* The day of the second leg after the first: 7, or for one round of two legs the days of the edition. */
int season_club_second_leg(const SeasonClubEdition *e, const SeasonClubRound *r, int count);

/* The level rule of a round of two legs of comp in calendar year y. */
void season_club_two_legs(const char *comp, int y, int *first, int *second);

/* The row of comp in season s with a "places:" text: the latest such row up to s, NULL when none. */
const SeasonRule *season_club_places_row(const char *comp, int s);

#endif

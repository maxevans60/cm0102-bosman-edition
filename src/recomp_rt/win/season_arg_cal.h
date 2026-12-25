/* The calendar of the Argentine leagues (0.7.4 slice 22b, the Argentine part of O31). */
#ifndef RECOMP_SEASON_ARG_CAL_H
#define RECOMP_SEASON_ARG_CAL_H

#include <stdint.h>
#include "season_rules.h"

/* The value of season_sizes_row_season for the transition of 2014 (the second row of season 2013): no row of the
 * table has it, so no rule of another row applies. */
#define SEASON_ARG_TRANSITION 1

typedef enum {
    SEASON_ARG_WINTER,      /* August to June: the class's calendar */
    SEASON_ARG_TRANS,       /* August to December 2014 */
    SEASON_ARG_YEAR,        /* a calendar year */
    SEASON_ARG_SHORT        /* January to June 2016 */
} SeasonArgMode;

typedef struct { int edition; SeasonArgMode mode; } SeasonArgEdition;

/* The first edition of a game. */
SeasonArgEdition season_arg_cal_first(int start_year);
/* The edition after one. */
SeasonArgEdition season_arg_cal_next(SeasonArgEdition e, int changing_rules);
/* The mode of the edition of a year in a game that began in the real calendar (a lookup of a year that is not the one
 * being played or the next). */
SeasonArgMode season_arg_cal_natural(int year, int start_year, int changing_rules);
/* 1 when the change to the edition after e comes in January of the new edition's year, 0 on 1 August. */
int season_arg_cal_january(SeasonArgEdition e, int changing_rules);
/* The rules row of an edition: its season, *n the index in that season (1 for the transition of 2014). */
int season_arg_cal_row(SeasonArgEdition e, int *n);
/* The mode that an edition's league holds: first_day its first date (from 1 January of the edition), clubs the count. */
SeasonArgMode season_arg_cal_made(int edition, int first_day, int clubs, int start_year, int changing_rules);

/* The weekly days. */
int season_arg_cal_days(SeasonArgEdition e, int window, int second, int half, int halves, int weekday, int *out, int max);

/* Days of the year (0 = 1 January) of the changes: 5 January, and the entry's update day. A change waits until both
 * leagues are complete. */
#define SEASON_ARG_JANUARY_DAY 4
#define SEASON_ARG_AUGUST_DAY 212

/* The transition of the second division: the clubs up of each zone, and the stages kept for the tie-break matches. */
#define SEASON_ARG_TRANS_UP 5
#define SEASON_ARG_TRANS_STAGES 12
/* The clubs level on points on the line of place `up` of n places: points[] best first, *from the first place of the
 * group (from 0). */
int season_arg_trans_level(const int *points, int n, int up, int *from);
/* The order of m level clubs by the matches won among them, then by their order before. order[] gets indexes. */
void season_arg_trans_order(const int *wins, int m, int *order);
/* Match k of the single round-robin of m clubs: 1 and the pair, or 0 after the last. */
int season_arg_trans_pair(int m, int k, int *a, int *b);

/* ---- The game ---- */

/* 1 in a season game with a rules table: the calendar acts only then. */
int season_arg_cal_on(void);
/* season_league_set_move_row: the row of the edition of a year of an Argentine league, or NULL. */
const SeasonRule *season_arg_cal_move_row(const char *file, int year);
/* The season that season_sizes_row_season gives for a row: SEASON_ARG_TRANSITION for the transition of 2014. */
int season_arg_cal_row_season(const char *file, const SeasonRule *r);
/* The season whose row an edition's names take (season_move_names_season). */
int season_arg_cal_names_season(const char *file, int season);
/* 1 when the league is an Argentine one (either division). */
int season_arg_cal_is(uint32_t obj);
/* The update day of a competition (day of the year): the January change of an Argentine league that has one, else the
 * entry's day that the caller read. */
int season_arg_cal_change_day(uint32_t obj, int entry_day);
/* 1 when the edition of the league (or the one being made) is the transition of 2014. */
int season_arg_cal_transition(uint32_t obj);
/* A template of the edition's calendar that copies the class's records (the caller frees it): 1, *block and *count. 0
 * when the class's dates stay. half as season_arg_cal_days. */
int season_arg_cal_template(uint32_t prm, int half, int halves, uint32_t old, int have, uint32_t *block, int *count);
/* The same for season_move_template (the second division): the days and the class record of each; 0 for none. */
int season_arg_cal_move_days(uint32_t obj, const char *file, int base, const int *days, int n, int *out_days,
                             int *out_from);

/* Each day before game_season_update_pass: ends a change and holds the leagues back on the entry's update day when
 * their change is in January or one of them is not complete; after it: releases them, and makes a change that is due.
 * */
void season_arg_cal_daily(void);
void season_arg_cal_january_day(void);
/* The hooks of kind "calendar move", before and after the start_new_season of a league. */
void season_arg_cal_before(uint32_t comp, const char *file);
void season_arg_cal_after(uint32_t comp, const char *file);
/* The competitions of a game are made or loaded: no change is open. */
void season_arg_cal_comps_made(void);

#endif

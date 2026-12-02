/* The calendar of the Argentine leagues (0.7.4 slice 22b, the Argentine part of O31). Research and sources:
 * docs/research/2026-12-02-argentina-calendar.md.
 *
 * ArgPrm and ArgSecond start a season on the update day of league table entry 8, 1 August (key_nation_build_table
 * 0x6678f6..0x667919, create_argentine_comps 0x832100 at 0x832323..0x832348), and play from August to June. Real life:
 * a transition tournament from August to December 2014, the calendar year 2015, a short season from January to June
 * 2016, seasons over two years from August 2016 to 2019/20, no league in the rest of 2020, calendar years from 2021.
 *
 * The entry and its update day stay the original's: the cups of the entry keep their days. A change in January starts
 * the two leagues alone (season_change_late_start). An edition (+0x40) is the year that its season starts in. The short
 * season of 2016 and the season 2016/17 share edition 2016. After a season over two years from 2019 the next edition is
 * Y + 2 (2019/20, then the calendar year 2021).
 *
 * The mode of the edition being played comes from what the save holds (no save field, L10): its first date and, in 2014,
 * its clubs. So an edition that 0.7.3 made plays to its end and the next one joins the real calendar. With changing
 * rules off the calendar of the start season stays.
 *
 * Pure: season_arg_cal.c. The game: season_arg_cal_game.c. */
#ifndef RECOMP_SEASON_ARG_CAL_H
#define RECOMP_SEASON_ARG_CAL_H

#include <stdint.h>
#include "season_rules.h"

/* The value of season_sizes_row_season for the transition of 2014 (the second row of season 2013): no row of the table
 * has it, so no rule of another row applies. */
#define SEASON_ARG_TRANSITION 1

typedef enum {
    SEASON_ARG_WINTER,      /* August to June: the class's calendar */
    SEASON_ARG_TRANS,       /* August to December 2014 */
    SEASON_ARG_YEAR,        /* a calendar year */
    SEASON_ARG_SHORT        /* January to June 2016 */
} SeasonArgMode;

typedef struct { int edition; SeasonArgMode mode; } SeasonArgEdition;

/* The first edition of a game. A 2014 start plays the class's calendar until August 2016 (the research has no club list
 * of the transition). A 2020 start begins with edition 2021. */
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

/* The weekly days (from 1 January of the edition) of a league in a mode that is not WINTER, on `weekday` (0 Monday).
 * window: the
 * edition whose real dates they follow (the edition, or with changing rules off the first of the game). second: the second
 * division. half: -1 one table or the Apertura, 0 the Clausura. halves: 1 for two halves. Returns the
 * count. */
int season_arg_cal_days(SeasonArgEdition e, int window, int second, int half, int halves, int weekday, int *out, int max);

/* Days of the year (0 = 1 January) of the changes: 5 January, and the entry's update day. A change waits until both
 * leagues are complete. */
#define SEASON_ARG_JANUARY_DAY 4
#define SEASON_ARG_AUGUST_DAY 212

/* The transition of the second division: the clubs up of each zone, and the stages kept for the tie-break matches. */
#define SEASON_ARG_TRANS_UP 5
#define SEASON_ARG_TRANS_STAGES 12
/* The clubs level on points on the line of place `up` of n places: points[] best first, *from the first place of the
 * group (from 0). Returns their count, 0 when the line is clear. */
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

/* Each day before game_season_update_pass: ends a change and holds the leagues back on the entry's update day when their
 * change is in January or one of them is not complete; after it: releases them, and makes a change that is due. */
void season_arg_cal_daily(void);
void season_arg_cal_january_day(void);
/* The hooks of kind "calendar move", before and after the start_new_season of a league. */
void season_arg_cal_before(uint32_t comp, const char *file);
void season_arg_cal_after(uint32_t comp, const char *file);
/* The competitions of a game are made or loaded: no change is open. */
void season_arg_cal_comps_made(void);

#endif

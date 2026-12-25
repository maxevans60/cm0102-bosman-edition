/* The League of Ireland moves to calendar years in 2003. */
#ifndef RECOMP_SEASON_CALENDAR_H
#define RECOMP_SEASON_CALENDAR_H

#include <stdint.h>

enum { SEASON_CAL_WINTER, SEASON_CAL_MOVE, SEASON_CAL_YEAR };

#define SEASON_CAL_ENTRY 20            /* Ireland's league table entry (0xb64300) */
#define SEASON_CAL_FIRST 2003          /* the first calendar season */

int season_calendar_state(int start_year, int changing_rules, int edition);

/* The day of the year (0 = 1 January) of a date, month 1 to 12. */
int season_calendar_doy(int year, int month, int day);

/* The update day of the entry in the short and calendar seasons: 20 February (day 50). */
int season_calendar_update_doy(void);

/* The entry's dates of a state for the season of year y (month 1 to 12): the start and end the entry holds (+0x2a,
 * +0x39), and the parts it keeps for the step of the next change (+0x32..+0x37, +0x41..+0x46). */
typedef struct { int day, month, year; } SeasonCalDate;
void season_calendar_dates(int state, int y, SeasonCalDate *start, SeasonCalDate *end, SeasonCalDate *part_start,
                           SeasonCalDate *part_end);

/* The days to add to each date of the league template of a calendar season (days from 1 January of base, the
 * edition): whole weeks, so that the last date falls nearest 30 November of base. */
int season_calendar_league_shift(int base, const int *days, int n);

/* The short season plans its league rounds from the class's dates before this day (from 1 January of base): 1
 * February of base + 1, so the play-off (about 10 days) ends before the update day. */
int season_calendar_move_cut(int base);

/* The day (from 1 January of base) before which a cup of the entry ends: 14 days before the update day of base + 1. */
int season_calendar_cup_cut(int base, int state);

/* The day of a cup's real final that its last date moves to (the FAI Cup: 27 October 2002, 26 October 2003), or
 * INT_MIN for a cup that only moves as far as it must. */
int season_calendar_cup_target(const char *file, int state, int base);

/* The dates of a cup. */
int season_calendar_cup_plan(const int *days, int n, int earliest, int cut, int target, int *out);

/* The day. */
void season_calendar_award(int state, int *day, int *month0);

/* 1 when the label of a season year (the start year of the season; 0: the year of the game date) keeps two years
 * though the entry has moved: a calendar state and a year up to 2002 (decision 6). */
int season_calendar_two_years(int state, int year);

/* The history label of an edition of a league or cup that moves to calendar years. */
int season_calendar_label(const char *file, int state, int edition);

/* 1 for the files of the entry's leagues (ire_prm, ire_first) and of its cups with a date plan
 * (season_calendar_game.c: ire_chal_cup, ire_munster_cup, ire_pres_cup, ire_leinster_cup). */
int season_calendar_league(const char *file);
int season_calendar_cup(const char *file);

/* The game. */
int season_calendar_template(uint32_t obj, const char *file, int base, int *days, int n, int *cut);
/* The dates of IreFirst's play-off (create_schedule of stage 0, the table in cpu.eax). */
void season_calendar_stage(uint32_t obj, const char *file, int stage, uint32_t count_at);
/* The history label of a competition object's edition (season_calendar_label), 0 for the game's own. */
int season_calendar_history_label(uint32_t obj);
/* RECOMP_CALENDAR_LOG=1: one line with the entry's fields (season.c calls it at a save and after a load). */
void season_calendar_log_entry(const char *when);
/* IrePrm's edition +0x40, 0 when Ireland is not selected. */
int season_calendar_edition(void);
/* RECOMP_CALENDAR_LOG=1: the label of a history row of an Irish league or cup (season_history.c). */
void season_calendar_log_history(uint32_t obj, int label);

#endif

/* Calendar moves of the rules table (0.7.4 slice 6, L10; spec docs/specs/2026-12-01-release-0.7.4-spec.md, the shape
 * interface the research notes, "The calendar move"). */
#ifndef RECOMP_SEASON_CALENDAR_MOVE_H
#define RECOMP_SEASON_CALENDAR_MOVE_H

#include <stdint.h>
#include "season_template.h"

enum { SEASON_MOVE_BEFORE, SEASON_MOVE_LONG, SEASON_MOVE_AFTER };

#define SEASON_MOVE_FILES 4

typedef struct {
    const char *nation;                      /* for the log */
    int entry;                               /* the nation's league table entry (0xb63d60 + entry x 0x48) */
    const char *files[SEASON_MOVE_FILES];    /* the leagues that move, the top league first; NULL ends the list */
    /* Days 1 to 31, months 1 to 12. The calendar after the move: */
    int update_day, update_month;            /* the entry's update day (+0x15) from the long season on */
    int start_day, start_month;              /* the start of the season of edition Y, in year Y */
    int end_day, end_month;                  /* its end, in year Y + 1: the last date of a template */
    int fold_day, fold_month;                /* a class date before this day of year Y moves 52 weeks on */
    int long_start_day, long_start_month;    /* the start of the long season, in its edition's year */
    const char *news;                        /* the sentence of the long season's change (season_change_news), with
                                              * %d/%02d for its season */
    /* The short kind (short_kind 1): {day, month} each. */
    int short_kind;
    int first[2], last[2], lower_last[2], break_from[2], break_to[2], short_first[2], short_last[2];
    const char *after_news;                  /* the sentence of the change to the new calendar */
    /* The winter break of the new calendar (0: none), {day, month}: the last date of its first part, in year Y, and
     * the first date of its second part, in year Y + 1. */
    int winter_last[2], winter_first[2];
} SeasonMove;

extern const SeasonMove season_moves[];
extern const int season_move_count;

/* The move of a league file, or NULL. */
const SeasonMove *season_move_of(const char *file);

/* The state of an edition: long_edition is the edition of the long season (0: none, every edition is BEFORE). */
int season_move_state(int long_edition, int start_year, int changing_rules, int edition);

/* The same for a move of either kind, on a day of the year `doy` of game_year (a short move: the date tells the
 * transition season from the first season of the new calendar). */
int season_move_state_on(const SeasonMove *m, int long_edition, int start_year, int changing_rules, int edition,
                         int game_year, int doy);

/* 1 when a change of this day (from the update day of year long_edition on) starts the second season of edition
 * long_edition of a short move (the first of the new calendar): the leagues keep their edition. */
int season_move_repeats(const SeasonMove *m, int long_edition, int start_year, int changing_rules, int edition,
                        int game_year, int doy);

/* A short move: the weekly days of a season (state SEASON_MOVE_LONG the transition season, else the new calendar) of
 * a file on the weekday that most of the class's n days have. out_from holds a class record of that weekday. */
int season_move_weekly_days(const SeasonMove *m, const char *file, int state, int base, const int *days, int n,
                            int *out_days, int *out_from);

/* A cup of the entry of a short move whose class dates begin before the new calendar's season does: the whole weeks
 * that bring the first of its n days to `from` or after it (0 when it is there). */
int season_move_cup_weeks(const int *days, int n, int from);

/* The day (from 1 January of base) of a date of year y, month 1 to 12. */
int season_move_day(int base, int y, int month, int day);

/* SEASON_MOVE_AFTER: the class's n days (from 1 January of base, the edition) in the season of the new calendar. */
int season_move_after_days(const SeasonMove *m, int base, const int *days, int n, int *out_days, int *out_from);

/* SEASON_MOVE_AFTER. */
int season_move_after_plan(const SeasonMove *m, int base, const int *days, int n, int rounds, int mode,
                           SeasonTemplateDate *out, char *why, int why_size);

/* SEASON_MOVE_LONG. */
int season_move_long_days(const SeasonMove *m, int base, const int *days, int n, int rounds, int more, int mode,
                          int earlier, SeasonTemplateDate *out, char *why, int why_size);

/* The real dates of a long season, when the table holds them for this file, edition and round counts: out gets the
 * rounds + more dates in order, each with the class record it copies. */
int season_move_real_days(const char *file, int base, const int *days, int n, int rounds, int more,
                          SeasonTemplateDate *out);

/* The entry of a state for edition y on a day of game_year. */
#define SEASON_MOVE_NO_UPDATE 0xffff
#define SEASON_MOVE_KEEP_UPDATE (-1)    /* the long season in a new game: the update day stays the original's */
typedef struct { int day, month, year; } SeasonMoveDate;
int season_move_entry(const SeasonMove *m, int state, int y, int game_year, int creating, int *update_doy,
                      SeasonMoveDate *start, SeasonMoveDate *end);

/* ---- The game (season_calendar_move_game.c) ---- */

/* The season whose names row a league of a short move takes at the change of `season` (season_names.c): the row of
 * its edition in the transition season's years, else `season`. */
int season_move_names_season(const char *file, int season);

/* Before the competitions of a game are made or loaded: the lookups of season_league.c ask the moves. */
void season_move_register(void);

/* The long season's edition of a move from the rules table (0 for none). */
int season_move_long_edition(const SeasonMove *m);

/* The state of a league object's edition (BEFORE for a file of no move, or with the sizes off). */
int season_move_state_of(uint32_t obj, const char *file);

/* season_sizes_schedule: the dates of a moving league's template. days are the class's n days, rounds the table's
 * rounds and more the rounds of the split's sections (0 for none). */
int season_move_template(uint32_t obj, const char *file, int base, const int *days, int n, int rounds, int more,
                         int mode, int earlier, int probe, int *out_days, int *out_from, int *count,
                         SeasonTemplateDate *plan);

/* After key_nation_create_all_comps 0x669180 (a new game and a load, season_calendar_game.c): the entries of the
 * moves by the edition of their top league, and the transition notes of a long season. */
void season_move_comps_made(void);

/* setup_set_game_start_date 0x830520 (season_calendar_game.c): before the call the entries of the start state (so a
 * game whose main nation has moved starts on the start of its season), after it the original's bytes again. */
void season_move_start_date_before(int start_year);
void season_move_start_date_after(void);

/* At the start of every game_season_update_pass (season_change.c): an edition of the long season or of the new
 * calendar whose last year has come gets the update day of the new calendar. */
void season_move_daily(void);

/* 1 when a league object of a move plays the split that the rules row of its edition holds, or no split is due. */
int season_move_split_allowed(uint32_t obj, const char *file, int row_calendar);

/* RECOMP_CALENDAR_LOG=1: one line per move with the entry's fields (season.c, at a save and after a load). */
void season_move_log_entries(const char *when);

#endif

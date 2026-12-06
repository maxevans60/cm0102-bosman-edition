/* Calendar moves of the rules table (0.7.4 slice 6, L10; spec docs/specs/2026-12-01-release-0.7.4-spec.md, the
 * shape interface docs/research/2026-12-01-format-shapes.md, "The calendar move").
 *
 * A league that moves its calendar plays one transition season of the real length (the long season), then the
 * seasons of its new calendar. The move takes place at the season change of the real year. The game derives the
 * calendar from the start year, the rules table and the edition (+0x40) that the save holds: no save field.
 *
 * Each move is one row of season_moves: the league table entry of the nation, its league files (the first is the top
 * league, whose start_new_season starts the others), and the calendar after the move. The rules table gives the long
 * season: the first edition whose row (season_league_edition_row of the top league) is a transition row (calendar
 * "transition" of tools/seasons/encode_leagues.py) whose real season begins in the edition's year. Russia: edition
 * 2011 plays row 2011/12 ("2011-12 (second stage, March to May 2012)"), from the change of 27 December 2010 to the
 * change of 20 June 2012: 30 rounds from March to November 2011, the split of row 2011/12 after them, and the 14
 * rounds of the two groups of 8, two of them in November 2011 and 12 from March to May 2012 (the FNL: 38 rounds, then 8 and 12). From edition 2012 each
 * season runs from July to May.
 *
 * Three states of an edition:
 *   SEASON_MOVE_BEFORE  the class's calendar (the original). Every edition of a game with changing rules off that
 *                       starts before the season after the long season, and every edition before the long one;
 *   SEASON_MOVE_LONG    the long season (changing rules on, or a game that starts in its year with changing rules on);
 *   SEASON_MOVE_AFTER   the editions after it, and every edition of a game that starts after the long season.
 * The moves need the league sizes on (season_sizes_on): their templates come from the size engine (GROWN of
 * tools/recomp/league_sizes.py).
 *
 * The short kind (0.7.4 slice 22: Japan 2026, the MLS 2027): the transition season is a short one of the spring of year
 * L, and the first season of the new calendar starts in the same year L. Both are edition L: the season change of the
 * summer of L starts the leagues again and keeps their edition (season_calendar_move_game.c, move_before), so an edition
 * is the year that its season starts in, as for every league of two years, and the rules rows "2026" and "2026/27" are
 * both played. The date tells the two editions L apart: SEASON_MOVE_LONG before the update day of year L,
 * SEASON_MOVE_AFTER from it. A game that starts in year L or later starts in the new calendar. The dates of both come
 * from weeks, not from the class's dates (season_move_weekly_days).
 *
 * The Irish move of 2003 (0.7.2, season_calendar.h) keeps its own code: it moves the other way (to calendar years)
 * and its short season is cut, not long.
 *
 * This file is pure: the table, the states and the dates. season_calendar_move_game.c applies them to the game. */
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
    /* The short kind (short_kind 1): {day, month} each. The template runs weekly from first to last of the season (the
     * transition season: short_first to short_last), without the weeks of the winter break; lower_last is the last
     * date of the leagues after the first. */
    int short_kind;
    int first[2], last[2], lower_last[2], break_from[2], break_to[2], short_first[2], short_last[2];
    const char *after_news;                  /* the sentence of the change to the new calendar */
    /* The winter break of the new calendar (0: none), {day, month}: the last date of its first part, in year Y, and
     * the first date of its second part, in year Y + 1. Rounds that the gaps cannot hold go weekly into the break
     * (season_move_after_plan); a season of the new calendar never starts earlier. */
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

/* 1 when a change of this day (from the update day of year long_edition on) starts the second season of edition long_edition of a short move (the first of the new
 * calendar): the leagues keep their edition. */
int season_move_repeats(const SeasonMove *m, int long_edition, int start_year, int changing_rules, int edition,
                        int game_year, int doy);

/* A short move: the weekly days of a season (state SEASON_MOVE_LONG the transition season, else the new calendar) of a
 * file on the weekday that most of the class's n days have. out_from holds a class record of that weekday. Returns the
 * count. */
int season_move_weekly_days(const SeasonMove *m, const char *file, int state, int base, const int *days, int n,
                            int *out_days, int *out_from);

/* A cup of the entry of a short move whose class dates begin before the new calendar's season does: the whole weeks
 * that bring the first of its n days to `from` or after it (0 when it is there). */
int season_move_cup_weeks(const int *days, int n, int from);

/* The day (from 1 January of base) of a date of year y, month 1 to 12. */
int season_move_day(int base, int y, int month, int day);

/* SEASON_MOVE_AFTER: the class's n days (from 1 January of base, the edition) in the season of the new calendar. A
 * day before the fold of base moves 52 weeks on (its weekday stays); a day after the end of base + 1 is left out.
 * out_days and out_from (the class's index of each day) hold the days kept; returns their count. */
int season_move_after_days(const SeasonMove *m, int base, const int *days, int n, int *out_days, int *out_from);

/* SEASON_MOVE_AFTER: the plan of `rounds` dates (season_template_plan_from in mode) from the class's n days moved into
 * the season of the new calendar (season_move_after_days), with no earlier start: an earlier start would come before
 * 1 July, and before the change of 20 June that starts the season. When the gaps cannot hold the rounds, the plan
 * takes weekly dates in the winter break, one after the last date of the first part and one before the first date
 * of the second part in turn, up to the break's limits (winter_last, winter_first). Each new date copies the class
 * record of the date it is a whole number of weeks from (its weekday). out gets the dates with the class's indexes;
 * returns rounds, or 0 when the break has no more room (why then says why). */
int season_move_after_plan(const SeasonMove *m, int base, const int *days, int n, int rounds, int mode,
                           SeasonTemplateDate *out, char *why, int why_size);

/* SEASON_MOVE_LONG: the `rounds` dates of the first stage, planned from the class's n days (season_template_plan_from
 * in mode, with at most `earlier` earlier starts), then the `more` dates of the second stage (the split's sections):
 * planned from the class's days before the fold, 52 weeks on, that fall after the first stage and on or before the end
 * of base + 1. out gets the rounds + more dates in order (day, the class's index, added); returns that count, or 0
 * when either plan has no room (why then says why). */
int season_move_long_days(const SeasonMove *m, int base, const int *days, int n, int rounds, int more, int mode,
                          int earlier, SeasonTemplateDate *out, char *why, int why_size);

/* The real dates of a long season, when the table holds them for this file, edition and round counts: out gets the
 * rounds + more dates in order, each with the class record it copies. Returns rounds + more, or 0 (season_move_long_days
 * then plans the dates from the class's). */
int season_move_real_days(const char *file, int base, const int *days, int n, int rounds, int more,
                          SeasonTemplateDate *out);

/* The entry of a state for edition y on a day of game_year (creating: in a new game, before its run to the start
 * date): the update day (day of the year 0..365 of a date in 2001, as key_nation_build_table 0x667150 writes it), and
 * the start and end dates of the season. BEFORE gives 0. Outside a new game the long season and an edition of the new
 * calendar have SEASON_MOVE_NO_UPDATE up to the end of the edition's year (each ends in the year after it; the change
 * that starts it comes in that year or in December of the year before), then the update day of the new calendar. game_season_update_pass compares the
 * game day (movsx) with the u16 update day (movzx, 0x5d5bbc..0x5d5bd7), so 0xffff never comes; key_nation_format_
 * comp_season 0x6697c0 then takes the year before (0x669839..0x669850), as before an update day of 27 December. */
#define SEASON_MOVE_NO_UPDATE 0xffff
#define SEASON_MOVE_KEEP_UPDATE (-1)    /* the long season in a new game: the update day stays the original's */
typedef struct { int day, month, year; } SeasonMoveDate;
int season_move_entry(const SeasonMove *m, int state, int y, int game_year, int creating, int *update_doy,
                      SeasonMoveDate *start, SeasonMoveDate *end);

/* ---- The game (season_calendar_move_game.c) ---- */

/* The season whose names row a league of a short move takes at the change of `season` (season_names.c): the row of its
 * edition in the transition season's years, else `season`. */
int season_move_names_season(const char *file, int season);

/* Before the competitions of a game are made or loaded: the lookups of season_league.c ask the moves. */
void season_move_register(void);

/* The long season's edition of a move from the rules table (0 for none). */
int season_move_long_edition(const SeasonMove *m);

/* The state of a league object's edition (BEFORE for a file of no move, or with the sizes off). */
int season_move_state_of(uint32_t obj, const char *file);

/* season_sizes_schedule: the dates of a moving league's template. days are the class's n days, rounds the table's
 * rounds and more the rounds of the split's sections (0 for none). Returns
 *   0  the class's days stay (BEFORE, or a file of no move);
 *   1  SEASON_MOVE_AFTER of a short move, or with no room (season_move_after_plan): out_days and out_from (*count
 *      days, with their class index) replace the class's days for the plan;
 *   2  SEASON_MOVE_LONG, or SEASON_MOVE_AFTER of a long move (season_move_after_plan, F133): plan holds the whole
 *      template (rounds + more dates, *count);
 *  -1  SEASON_MOVE_LONG with no room: the engine keeps the class's template (the log says why).
 * probe: the split's call for its dates (no log, no notes). */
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

/* 1 when a league object of a move plays the split that the rules row of its edition holds, or no split is due
 * (season_split.c): a transition row's split is the long season's, so another state of the edition (a game with
 * changing rules off that starts in the long season's year) plays the class's one table. */
int season_move_split_allowed(uint32_t obj, const char *file, int row_calendar);

/* RECOMP_CALENDAR_LOG=1: one line per move with the entry's fields (season.c, at a save and after a load). */
void season_move_log_entries(const char *when);

#endif

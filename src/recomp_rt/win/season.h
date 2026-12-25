/* The season of a game (0.6.0 slice 11): its start year and its changing rules switch. */
#ifndef RECOMP_SEASON_H
#define RECOMP_SEASON_H

#define SEASON_FIRST_YEAR 2001       /* the start year of the original, the base game */
/* The year limits (0.6.2 slice 1, season_years.c). */
#define SEASON_NEW_GAME_LAST 2099    /* the latest start year of a new game (season_set_new_game, RECOMP_START_SEASON) */
#define SEASON_JUMP_LAST 2300        /* the latest start year of a date jump (the date jump switch) */
#define SEASON_YEAR_MAX 32767        /* the largest year of the game date (s16 at 0xae2c92): the only upper limit of a
                                      * season in the season hooks, a season part
                                      * and its news (no year limit). */

/* The date jump switch RECOMP_DATE_JUMP=1: a new game starts up to SEASON_JUMP_LAST. Read once at
 * the start (season_init). */
int season_date_jump(void);

/* The latest start year of a new game: SEASON_JUMP_LAST with the date jump switch, else SEASON_NEW_GAME_LAST. */
int season_last_start_year(void);

/* 1 for a season that a season part, its news and the season hooks take: SEASON_FIRST_YEAR to SEASON_YEAR_MAX. */
int season_year_ok(int y);

/* The season whose rules a competition with year field y takes: the start year with changing rules off, else y, or
 * the start year for a field that holds no season (below SEASON_FIRST_YEAR). */
int season_rule_year(int y);

/* 1 when the season hooks of season run on its update days (season_change.c): the start season, unless it is 2001
 * (the base game's data), and with changing rules on every later season, with no end year (0.6.2 fault 6). */
int season_hooks_due(int season);

/* 0 with the test switch RECOMP_SEASON_CODE=off: the season code does nothing (season.c). */
int season_code_on(void);

/* 1 from a made or loaded game to its end (free_game_data 0x82ff40): a game runs. */
int season_game_on(void);
int season_game_seen(void);    /* 1 once a game was made or loaded in this run, also after it ended */

/* Reads the test variable RECOMP_START_SEASON. Call it once at start, before the game runs. */
void season_init(void);

/* The start year of the game that runs, or of the next new game on the start screen. */
int season_start_year(void);
/* 1 while today's season keeps the original's international calendar (the start season of a 2001 start, O405;
 * season_friendly_dates.c keeps_original). */
int season_friendly_keeps_original_now(void);

/* 1 when the season rules of the game that runs change each July (option changing_rules of that game). */
int season_changing_rules(void);

/* The changing rules that the next new game gets (slice 26: the records of new competitions at the data load). */
int season_next_rules(void);

/* Sets the season of the next new game. */
int season_set_new_game(int start_year, int changing_rules);

/* The start year of the save file at the host path, for the star of the Choose Season screen (slice 13). year gets
 * 2001 for a save without a season part. */
int season_of_save(const char *host, int *year);
int season_save_refused(const char *winpath, int full);   /* 1 when the load of the save would be refused (slice 19) */

/* At each human turn (testrun.c): the test log of RECOMP_SEASON_LOG=1. */
void season_log_turn(void);

/* A message box of the game with plain words for the player (0x5e8290), from runtime memory. At most 400 bytes of
 * text. */
void season_message_box(const char *title, const char *text);

#endif

/* Promotion play-offs in leagues whose class has none (0.6.0 slice 19). See season_playoffs.c. */
#ifndef RECOMP_SEASON_PLAYOFFS_H
#define RECOMP_SEASON_PLAYOFFS_H

#include <stdint.h>

/* The wrap of the empty function 0x5a8f60 (advance_stage, season_uefa_cup.c) calls it first: 1 when obj is a league
 * of this kind whose table is complete and the play-off stage is built now (the wrap then returns). */
int season_playoffs_advance(uint32_t obj);
/* The same play-off for a league whose class has its own play-off code (the I liga's own play-off, season_pol_first.c). */
int season_playoffs_build_for(uint32_t obj);

/* 1 when the rules row of file and season gives a play-off that this kind plays (4 places in a row just below the
 * direct places); *direct (may be NULL) gets the direct promotion places. */
int season_playoffs_shape(const char *file, int season, int *direct);
/* The draw and match days of a round of a stage, in days from today (season_ned_playoff.c). */
void season_playoffs_round_dates(uint32_t table, int round, int draw_in, int match_in, uint32_t a7, uint32_t venue,
                                 uint32_t year);
/* For the ladder of season_ladder.c. */
int season_playoffs_days_left(uint32_t obj);
int season_playoffs_rows(uint32_t obj, int first, int rows[], int want);
int season_playoffs_balanced(uint32_t obj, int direct);
int season_playoffs_season_now(uint32_t obj, const char *file);
int season_playoffs_on(void);
/* The semi-finals of the play-off of six before Cup::draw_round 0x51c410 builds them (item 273). */
void season_playoffs_draw_round(uint32_t cup, int round);
/* Before Cup::draw_round 0x51c410: 1 when a round of a play-off stage of this kind waits a day for the ties of the
 * round before (F327); its dates and those of the later rounds are a day on, and the draw must not run today. */
int season_playoffs_round_waits(uint32_t cup, int round);

/* The play-off winners that the rules row of file and season sends up although this kind plays no play-off for them.
 * */
int season_playoffs_winners_up(const char *file, int season);

/* 2 when the rules row of file and season sends the two finalists of a play-off of its top 8 up and has no direct
 * places beyond them. */
int season_playoffs_finalists_up(const char *file, int season);

/* The club of the Segunda Liga that played the tie with the Primeira Liga in an edition, from the rows of its last
 * table in order (club, n), or 0 when that edition has no tie. */
uint32_t season_playoffs_tie_club(uint32_t lower, int edition, const uint32_t *club, int n);

/* One tie between two divisions whose lower division's stages are the ladder's. */
int season_playoffs_upper_tie_shape(uint32_t lower);
int season_playoffs_upper_tie(uint32_t lower, uint32_t *club);
void season_playoffs_upper_tie_won(uint32_t lower);
/* The clubs that the chain (league_promote_and_relegate 0x689c80) moves out of league in a season of such a tie: up 1
 * the rows of status 0 or 5 of the lower division, up 0 the rows of status 3 of the upper division. */
int season_playoffs_tie_moves(uint32_t league, int up);

/* After set_up_rules of a league (season_sizes_rules calls it): the places and the stage count of the play-off
 * of the season, or none. */
void season_playoffs_rules(uint32_t obj);

/* 1 when a league's own table is complete (0.7.4 slice 14). */
int season_playoffs_table_done(uint32_t league);

/* The longest wait of a season change for a play-off, in days after the update day. */
#define SEASON_PLAYOFFS_WAIT_DAYS 60

/* The tie between two divisions for a lower division whose set_up_rules season_sizes_rules does not see (the 3. */
int season_playoffs_tie_rules(uint32_t obj);
/* 1 when the division below upper plays the tie with it this season (upper keeps 1 relegation play-off place). */
int season_playoffs_tie_below(uint32_t upper);

/* Around game_season_update_pass 0x5d5ae0 (season_change.c): an entry whose play-off stage is not complete waits for
 * it (season_playoffs.c). hold returns 1 when it changed an update day; release puts it back. */
int season_playoffs_hold(void);
void season_playoffs_release(int held);
/* The update day of the entry that holds a competition (its own day while the entry waits), or -1; and the most days
 * that an entry waits for a play-off after its update day (0.7.4 slice 12). */
int season_playoffs_update_day(uint32_t obj);
int season_playoffs_wait_days(void);
/* 1 when a club of a league is a reserve side that may not go up into the division above (its senior club plays
 * there, or its nation's reserve-side rule bars it: season_second_barred). */
int season_playoffs_barred(uint32_t obj, uint32_t club);

/* Before the European places (collect_european_clubs 0x904040, season_uefa_seeding.c), open item 94. */
void season_playoffs_final_places(void);

#endif

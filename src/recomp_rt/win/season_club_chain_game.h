/* The game part of the club cup chains (season_club_chain.h, 0.7.4 slice 27): a Cup object plays the steps of its
 * chain in its stages. Evidence: docs/research/2026-12-02-afc-conmebol-cups.md section 1. */
#ifndef RECOMP_SEASON_CLUB_CHAIN_GAME_H
#define RECOMP_SEASON_CLUB_CHAIN_GAME_H

#include <stdint.h>

#include "season_club_chain.h"

/* The chain of a cup object of this file in its year (+0x40; with changing rules off the start season's row), or
 * NULL: no season game, no row. start_plus: the row year with changing rules off is the start year plus this. */
const SeasonChain *season_chain_for(uint32_t cup, const char *file);
/* The same, when the object holds the chain's stages (season_chain_set_up ran). */
const SeasonChain *season_chain_playing(uint32_t cup, const char *file);
/* The row year of an object: +0x40, or the start year with changing rules off. */
int season_chain_year(uint32_t cup);

int season_chain_on(void);              /* the chains play in this game */

/* At a set-up of the season's rounds: the stages of the chain (or none, count then gives the class's count). */
void season_chain_set_up(uint32_t cup, const SeasonChain *c, int class_stages);
/* Slot 10 (advance_stage) of a cup that plays its chain: draws the next phase when its day has come. */
void season_chain_advance(uint32_t cup, const SeasonChain *c);
/* The last stage once it is drawn (honours), or 0. */
uint32_t season_chain_last(uint32_t cup, const SeasonChain *c);
void season_chain_reset(void);          /* season_change_reset */

/* The first match day of the chain of file in year y, days since 1970, or 0 (no chain). */
long season_chain_first_day(const char *file, int y);
/* The game's day, days since 1970. */
long season_chain_today(void);

/* The winners (won 1) or losers (won 0) of the ties of phase ph of a cup's chain, in order of the ties; the count. */
int season_chain_result(uint32_t cup, const SeasonChain *c, int ph, int won, uint32_t *out, int max);
/* The losers of the two-legged ties of the first step of phase ph, the best record of the tie first: points, goal
 * difference, goals, away goals (W 2017 Copa Libertadores qualifying stages). */
int season_chain_losers_ranked(uint32_t cup, const SeasonChain *c, int ph, uint32_t *out, int max);
/* Slice 28c: the same with the ties that have an empty place (L28), whose other club is through; and 1 when every tie of
 * phase ph that is played has a winner. The winners are one a tie, 0 for a tie of two empty places. */
int season_chain_through(uint32_t cup, const SeasonChain *c, int ph, int won, uint32_t *out, int max);
int season_chain_decided(uint32_t cup, const SeasonChain *c, int ph);
/* The club at a place (from 0) of group g of a step; 0 when there is none. */
uint32_t season_chain_table_club(uint32_t cup, const ChainStep *s, int g, int place);

/* The zone of an Asian club ('W' or 'E') in row year y: the nations of select_qualified_clubs 0x40b950; 0 for a club
 * of another continent. */
char season_chain_zone(uint32_t club, int y);
/* The record address of a nation by the code of a row (ARG, BRA), or 0. */
uint32_t season_chain_nation(const char *code);

/* Points a match, goal difference and goals of a table row, as one number. */
double season_chain_row_score(uint32_t stage, uint32_t row);
/* Slot 17 (update_staff_records_for_status) of a cup that plays its chain: 1 when it did the call. */
int season_chain_staff_records(uint32_t self, const SeasonChain *c);

/* ---- Given by the cups (season_club_cups.c) ---- */

/* The clubs of another competition for a source (X, Q, A) or the holder (H), at most max into out; the count. */
int season_chain_outside(uint32_t cup, char kind, uint32_t *out, int max);
/* The note of the format-row check for a chain that did not get its clubs, in the season of its row. */
void season_chain_note(uint32_t cup, const char *text);
/* A club for a place that nothing fills: not in skip[0..n); zone 0, 'W' or 'E'. */
uint32_t season_chain_spare(uint32_t cup, char zone, const uint32_t *skip, int n);

/* Fills the club list out[0..n) of the AFC Champions League or ACL Two by the nations' places of the chain (0: an empty
 * place, L28), never holder. Returns the count. */
int season_chain_fill_afc(uint32_t obj, const SeasonChain *c, int y, uint32_t holder, uint32_t *out, int n);
/* Starts the next edition of a cup on its own day; 1 when the pass must not start it yet. */
void season_chain_start(uint32_t obj, const char *file);
int season_chain_waits(uint32_t obj, const char *file);

#endif

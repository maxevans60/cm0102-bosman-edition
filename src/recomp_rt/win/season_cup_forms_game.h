/* The game part of the forms of the new cups (season_cup_forms_game.c, 0.7.4 slice 26). Each call does nothing for a cup
 * with no rows in season_cup_forms.h. */
#ifndef RECOMP_SEASON_CUP_FORMS_GAME_H
#define RECOMP_SEASON_CUP_FORMS_GAME_H

#include <stdint.h>

/* Days from 1 January 2000: the first match of an edition (-1: not played) and today. */
long season_cup_forms_first_match(const char *file, int edition);
long season_cup_forms_today(void);
/* Days from 1 January 2000 of a day of the year (0 = 1 January) of a year, as season_cup_forms_today counts them. */
long season_cup_forms_day_of(int year, int day0);
/* 1 when the game holds clubs for the edition (4 or more). */
int season_cup_forms_ready(const char *file, int edition, uint32_t rec);
/* F391: the clubs of the state uf that the edition would take (its pick, in order), at most max; 0 for a cup with no form. */
int season_cup_forms_state_clubs(const char *file, int edition, const char *uf, uint32_t *out, int max);
/* After the class's picker: the club list. After create_round_table (the table in cpu.eax): the edition's set-up. */
int season_cup_forms_teams(uint32_t cup, const char *file);
int season_cup_forms_rounds(uint32_t cup, const char *file, uint32_t count_ptr);
/* The stage array before a load; slot 10 of the cup (1 when it is one of these); the last stage once drawn, or 0. */
void season_cup_forms_load(uint32_t cup);
int season_cup_forms_advance(uint32_t cup);
uint32_t season_cup_forms_last(uint32_t cup);
int season_cup_forms_owns(uint32_t cup);
/* 1 for such a cup whose last stage is not there: it has no honours to record. */
int season_cup_forms_void(uint32_t cup);
/* The vtable copy of the cup: start_new_season only on the edition's own day. */
void season_cup_forms_slots(uint32_t vtable);
/* Each day. */
void season_cup_forms_day(void);
/* The edition of the news of season s of the cup's entry (Q258), and 1 while a cup starts on its own day. */
int season_cup_forms_news_edition(const char *file, int s);
int season_cup_forms_starting(void);

/* 0.8.3 (issue 173): the age tie-break of the Taça da Liga groups (season_cup_ages.c). */
void season_cup_ages_reset(void);
int season_cup_ages_needed(void);
void season_cup_ages_match(uint32_t fixture, uint32_t md);
void season_cup_ages_sort(uint32_t stage);
double season_cup_ages_mean(uint32_t stage, uint32_t club);
int season_cup_ages_write(const char *host);
int season_cup_ages_read(const char *host);

#endif

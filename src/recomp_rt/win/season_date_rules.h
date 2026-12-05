/* The year rules of the date shifts of a new game (season_dates.c), apart so that a unit test can check them
 * (tests/seasons/test_season_date_rules.c). */
#ifndef SEASON_DATE_RULES_H
#define SEASON_DATE_RULES_H

/* A label year of the competition history (+0x08 of a row of [0xae23d4]) or of a staff career (+0x08 of a row of
 * [0xae23cc]) after a shift of s years. */
int season_date_rules_history(int y, int s);

/* The year of birth of a staff row (+0x18, s16) after a shift of s years. */
int season_date_rules_birth_field(int y, int s);

#endif

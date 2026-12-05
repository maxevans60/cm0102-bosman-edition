/* The year rules of the date shifts of a new game (season_dates.c), apart so that a unit test can check them
 * (tests/seasons/test_season_date_rules.c). */
#ifndef SEASON_DATE_RULES_H
#define SEASON_DATE_RULES_H

/* A label year of the competition history (+0x08 of a row of [0xae23d4]) or of a staff career (+0x08 of a row of
 * [0xae23cc]) after a shift of s years. */
int season_date_rules_history(int y, int s);

/* The year of birth of a staff row (+0x18, s16) after a shift of s years. */
int season_date_rules_birth_field(int y, int s);

/* A fixed year of the player set-up 0x535a80 (tools/recomp/setup_years.py) in a game that starts in start_year: the
 * year moves by start_year - 2001, so the set-up gives the ages and contract ends of a 2001 start. */
int season_date_rules_setup_year(int year, int start_year);

#endif

/* The clubs of the AFC club cups by nation and place, and their names in the databases (0.7.4 slice i1, C24 and C25). */
#ifndef RECOMP_SEASON_AFC_CLUBS_H
#define RECOMP_SEASON_AFC_CLUBS_H

#include <stddef.h>

/* cup: 'A' the AFC Champions League, 'B' ACL Two. code: the nation ("IRN"). y: the object's year. */

/* The club at a place (from 0) of a nation in year y, a text that ends at ';', '|' or 0; NULL when the row has none. */
const char *season_afc_club(char cup, const char *code, int y, int place);
/* The last year up to y in which a nation has clubs, or 0. */
int season_afc_last_year(char cup, const char *code, int y);
/* The clubs of a row, 0 when the year has no row. */
int season_afc_clubs(char cup, int y);

/* 1 when a club of the database with these names is the club of the table. */
int season_afc_match(const char *code, const char *club, const char *long_name, const char *short_name);
/* A name in lower-case letters and digits only. */
void season_afc_plain(const char *name, char *out, size_t n);

/* The place (from 0) that the winner of the nation's cup has, or -1. */
int season_afc_cup_place(char cup, const char *code, int y);

/* The zone of a club that played outside its nation's zone in the edition of year y ('E' or 'W'), else 0. F385: India
 * played in the West of the qualifying of the editions 2008 to 2010 (2009 to 2011). */
char season_afc_moved(const char *code, const char *long_name, const char *short_name, int y);

#endif

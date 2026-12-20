/* Squad registration rules without game memory (season_squad_rules.c). Issue 312.
 *
 * - Premier League, 2010/11 on: a named squad of 25, at most 17 of them not home-grown. Under-21 players (born on
 *   or after 1 January of the season's first year less 21) need no place.
 * - UEFA club competitions: home-grown places in the list of 25: 4 in 2006/07 (2 club-trained), 6 in 2007/08 (3),
 *   8 from 2008/09 (4). A shortfall makes the list shorter.
 * - Home-grown: three seasons or more before 21 at clubs of the association; club-trained: at the club itself. */
#ifndef RECOMP_SEASON_SQUAD_RULES_H
#define RECOMP_SEASON_SQUAD_RULES_H

#include <stdint.h>

#define SQUAD_PL_FIRST 2010         /* seasons by their first year */
#define SQUAD_UEFA_FIRST 2006
#define SQUAD_LIST 25
#define SQUAD_PL_NOT_HOME_GROWN 17
#define SQUAD_MATCH_FLOOR 18        /* players who can play, else the rule gives way for the best of the others */

/* The home-grown places of a UEFA list in the season; club gets the club-trained part. 0 before 2006/07. */
int squad_uefa_minimum(int season, int *club);

/* 1 when a career season y (first year) counts for a player born on day (of the year) of year born: the season in
 * which he turns 21 and the six before it. */
int squad_youth_season(int y, int born, int born_day);

/* 1 for a Premier League under-21 player of the season. */
int squad_under_21(int born, int season);

/* The youth seasons of one player: years where he was at a club of the association, at the club, and outside the
 * association. Each year counts once. */
typedef struct { uint32_t assoc, club, away; } SquadYouth;
void squad_youth_add(SquadYouth *t, int y, int born, int born_day, int in_assoc, int at_club);
/* Home-grown: three youth seasons in the association, or (thin data) a national of it with no youth season at a
 * club outside it. */
int squad_home_grown(const SquadYouth *t, int national);
int squad_club_trained(const SquadYouth *t);

/* Registration points. A window holds the days and months (1 to 12) of a transfer window of the club's nation. */
typedef struct { int sd, sm, ed, em; } SquadWindow;

/* The month (1 to 12) and day of a day of the year, 0 for 1 January. */
void squad_month_day(int yday, int year, int *month, int *day);

/* The date, as year * 10000 + month * 100 + day, of the last registration point up to today: 1 July (the start of
 * the season) and the last day of each transfer window. */
int squad_last_point(const SquadWindow *w, int n, int year, int month, int day);

/* 1 while a window is open: from its first day to the day before its last, on which the list is made. With summer
 * 1, only the windows that end from July to September: the first list of a season is not final before they close. */
int squad_window_open(const SquadWindow *w, int n, int month, int day, int summer);

typedef struct {
    uint32_t id;
    int ability;
    uint8_t first;          /* goes into the list before those without it (a player already registered) */
    uint8_t home_grown, club_trained;
    uint8_t listed;         /* out */
} SquadMan;

/* Fills the list: the men with first, then by ability, then by id; at most max_list, max_other that are not
 * home-grown and max_not_club that are not club-trained. It sorts m into that order. */
void squad_list(SquadMan *m, int n, int max_list, int max_other, int max_not_club);

/* What a hand-chosen list holds: players in it, those not home-grown, those not club-trained. */
typedef struct { int in, other, not_club; } SquadCount;

/* 1 when the list after a change breaks a limit that it broke less, or not at all, before it. A list that is already
 * over a limit can still lose players. */
int squad_over_limit(SquadCount before, SquadCount after, int max_list, int max_other, int max_not_club);

#endif

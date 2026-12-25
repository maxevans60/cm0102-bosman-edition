/* Closed leagues: the clubs that fold and join in their real seasons (0.7.3 slice 6, issue 157, decision L7). */
#ifndef RECOMP_SEASON_CLOSED_H
#define RECOMP_SEASON_CLOSED_H

/* One club of the league's nation, as the runtime reads it. */
typedef struct {
    const char *name;
    int in_league;      /* 1 when the club plays in the league in the season that ended */
    int human;          /* 1 when a human manages it: it keeps its league */
    int reserve;        /* 1 for a reserve or B side: it never joins */
    int reputation;
    const char *short_name;     /* NULL when the caller has none */
    int all_star;       /* 1 for an MLS All-Star side (season_closed_all_star): it never takes a place */
} ClosedClub;

enum { CLOSED_STAY = 0, CLOSED_JOIN = 1, CLOSED_FOLD = 2, CLOSED_CUT = 3 };

typedef struct {
    int joined, folded, cut;
    int human_stays;    /* clubs that the table folds and that stay because a human manages them */
    int missing;        /* clubs of the season that no club of the data can stand for */
    int count;          /* the clubs of the league after the plan */
} ClosedResult;

/* The closed league of a database division ("usa_mls" for "American Major League", "aus_nsl" for "Australian National
 * Soccer League"), or NULL. The key is the league's file in the rules table. */
const char *season_closed_league(const char *division);

/* 1 when the table decides the clubs of the league in the season. */
int season_closed_active(const char *league, int season);

/* 1 for a club of the league from another nation (New Zealand in the A-League). */
int season_closed_abroad(const char *league, const char *name, const char *short_name);

/* 1 when a closed league's table names the club for other seasons only: its record has no division until it joins. */
int season_closed_waits(const char *name, const char *short_name, int season);

/* The table row that has this name of a club, or -1. Two names of one club give the same row. */
int season_closed_row(const char *league, const char *name);

/* The table row of a club of a database. */
int season_closed_club(const char *league, const char *name, const char *short_name);

/* The real name of the club that season_closed_club finds, or name when the table does not name it. */
const char *season_closed_real_name(const char *league, const char *name, const char *short_name);

/* 1 when the club plays in the league in the season, 0 when the table names it for other seasons only, -1 when the
 * table does not name it. short_name can be NULL. */
int season_closed_member(const char *league, const char *name, const char *short_name, int season);

/* The clubs that the table names for the season. */
int season_closed_count(const char *league, int season);

/* The real name of table row i of the league, or NULL after the last row. */
const char *season_closed_real(const char *league, int i);

/* The season that row i of the league joins (its first season), 0 after the last row. */
int season_closed_first(const char *league, int i);

/* The plan of a season change. actions[i] takes the CLOSED_ value of clubs[i]. want is the count of the league's row
 * (0 or less: no count). */
void season_closed_plan(const char *league, int season, int want, const ClosedClub *clubs, int n, int *actions,
                        ClosedResult *result);

/* The clubs that take the places of the clubs that join (s073-16). */
int season_closed_places(const ClosedClub *clubs, const int *actions, const unsigned *from, const int *pool, int n,
                         unsigned *to);

#endif

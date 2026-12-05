/* Careers that a season database left a season behind, and joined dates from the careers (data reports of
 * 5 December 2026; evidence tests/audit/cross_season.py, tools/seasons/career_rows.py, docs/research/careers-2007/).
 *
 * The November 2007 database (2007/08) holds many careers as the 2006 data wrote them: they end with 2005/06, and the
 * year shift of season_dates.c (+6) shows them a year late with no 2006/07 row (Ballack: "2006 FC Bayern München",
 * which is 2005/06; his 2006/07 at Chelsea is missing). September 2008 (2008/09) does the same with 2007/08. The
 * later Update Team databases (September 2008 to September 2012) hold most of those careers with the missing season.
 * season_careers_table.c gives the career of each such person per database, in real start years, never past the
 * season before the database's season (tools/seasons/career_rows.py).
 *
 * The Update Team databases from November 2007 on hold day 200 or 201 of 2000 as the joined date of almost every
 * person, so after the shift nearly every player joined his club in the season before the start. The joined year
 * becomes the first season of the last run of career rows at his club.
 *
 * When: at the end of season_history_fill, after the year shifts of the load (season_dates.c shift_for), in every
 * start year but 2001 (no shift there). The undo runs first in season_history_undo, before season_dates.c gives back
 * the stored years. The careers go into a new block; the block of the load stays as it is, so the year journal of
 * season_dates.c keeps its addresses. Nothing happens in the base game (no shift plan, no database name). */
#ifndef RECOMP_SEASON_CAREERS_H
#define RECOMP_SEASON_CAREERS_H

#include <stdint.h>

typedef struct {
    int16_t year;       /* real start year of the season (2006 = 2006/07) */
    int32_t club;       /* club id of the database, -1 for none */
    uint8_t loan, apps, goals;
} SeasonCareerRow;

typedef struct {
    int32_t staff;      /* staff id of the database */
    uint32_t first, count;
} SeasonCareerPerson;

typedef struct {
    const char *db;     /* the neutral name of seasons_known_dbs */
    int season;         /* its data season D */
    const SeasonCareerPerson *people;
    uint32_t n_people;
    const SeasonCareerRow *rows;
    uint32_t n_rows;
} SeasonCareerTable;

extern const SeasonCareerTable season_careers_tables[];    /* season_careers_table.c */
extern const int season_careers_tables_count;

/* After the shift of database `name` for start year N: the careers of its table and the joined dates. */
void season_careers_apply(const char *name, int N);
/* Gives back the career block and the joined dates of the load (before season_dates.c restores its years). */
void season_careers_undo(void);
/* A new load: the saved state no longer belongs to memory. */
void season_careers_forget(void);

#endif

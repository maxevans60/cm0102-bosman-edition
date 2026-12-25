/* Careers that a season database left a season behind, and joined dates from the careers (data reports of 5 December
 * 2026; evidence tests/audit/cross_season.py, tools/seasons/career_rows.py, docs/research/careers-2007/). */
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

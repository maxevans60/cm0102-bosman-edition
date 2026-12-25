/* The real UEFA season coefficients of the season databases (0.6.2 open item 106). */
#ifndef RECOMP_SEASON_COEFFS_H
#define RECOMP_SEASON_COEFFS_H

#include <stdint.h>

typedef struct {
    uint16_t id;                    /* the nation id (the record index) in the database */
    const char *nation;             /* its name in the database, for the log */
    double found[6];                /* the database's six values at +0xe0..+0x108 */
    double real[6];                 /* the real values of the six seasons */
} SeasonCoeff;

typedef struct {
    const char *db;                 /* the neutral name of the database (seasons_db.h) */
    const SeasonCoeff *rows;
    int n_rows;
} SeasonCoeffDb;

extern const SeasonCoeffDb season_coeff_dbs[];          /* season_coeffs_table.c */
extern const int season_coeff_dbs_count;

/* After the shift of a database load (season_dates.c): the rows of database `name` (NULL: none). */
void season_coeffs_fill(const char *name);

/* Before a new shift (season_dates.c): gives back the values of the last fill. */
void season_coeffs_undo(void);

/* When the loaded data no longer comes from a database load (season_dates_forget): drops the undo record. */
void season_coeffs_forget(void);

#endif

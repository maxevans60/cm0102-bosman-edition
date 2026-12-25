/* Competition history between 2001 and the start season. */
#ifndef RECOMP_SEASON_HISTORY_H
#define RECOMP_SEASON_HISTORY_H

#include <stdint.h>

/* from, to: the start years for which a row of an official data set holds (plan-official.tsv; to 0xffff: every later
 * start year). to 0: the row holds for the start year of its entry (plan.tsv, new_comp_rows). */
typedef struct {
    const char *comp;               /* competition name (Latin-1, as the data writes it) */
    uint16_t label;                 /* label year whose rows the database loses */
    uint16_t from, to;
} SeasonHistClear;

typedef struct {
    const char *comp;
    uint16_t label;
    const char *place[4];           /* first, second, third, host: full club or national side names, "" for none */
    const char *nation[4];          /* the nation of each, to choose between clubs of the same name */
    uint16_t from, to;
} SeasonHistRow;

typedef struct {
    const char *db;                 /* the neutral name of the database (seasons_db.h, season_dates.h) */
    uint16_t start;                 /* the start year that the rows are for: the season of the database */
    uint16_t last;                  /* 0: start only; else the entry holds for start to last (an official data set,
                                     * open item 149), and each row for its own
                                     * from and to. */
    const SeasonHistClear *clears;
    uint32_t n_clears;
    const SeasonHistRow *rows;
    uint32_t n_rows;
} SeasonHistDb;

extern const SeasonHistDb season_history_dbs[];          /* season_history_table.c */
extern const int season_history_dbs_count;

/* The corrected rows of issues 145 and 165 (docs/research/history-rows/, season_history_rows_table.c). */
typedef struct {                    /* lists.tsv: the whole history of a competition */
    const char *comp;
    uint16_t label;
    uint16_t from;                  /* the first start year that holds the row: the game plays earlier editions */
    const char *place[4];           /* first, second, third, host */
} SeasonHistListRow;

typedef struct {                    /* corrections.tsv: one field of one edition */
    const char *comp;
    uint16_t label;
    uint8_t field;                  /* 0 first, 1 second, 2 third, 3 host */
    const char *guard;              /* the winner that the row must hold */
    const char *accept;             /* the field stays when it holds one of these names */
    const char *write;              /* "": the field becomes empty */
} SeasonHistRowFix;

typedef struct {                    /* clears.tsv: rows of editions that never took place */
    const char *comp;
    uint16_t from_label;
} SeasonHistClearFrom;

extern const SeasonHistListRow season_history_list_rows[];
extern const int season_history_list_rows_count;
extern const SeasonHistRowFix season_history_row_fixes[];
extern const int season_history_row_fixes_count;
extern const SeasonHistClearFrom season_history_clears_from[];
extern const int season_history_clears_from_count;

/* After the shift of a database load or a new shift. */
void season_history_fill(const char *name, int N, int duplicates);

/* At the creation of a new game, after the shift and the fill: clears every row with a label after S (above), and
 * with official (the 3.9.60, 3.9.65 or 3.9.68 data) the rows of S of a split season. */
void season_history_drop_after_start(int S, int official);

/* 1 when the rows after the start go (the head): the season code is on (and, with FIX_BASE_GAME 0, the game is
 * not the base game). */
int season_history_after_start_on(void);

/* Before a new shift (season_dates.c): gives back the rows and the row count of the last fill. */
void season_history_undo(void);

/* When the loaded data no longer comes from a database load (season_dates_forget): drops the undo record. */
void season_history_forget(void);

/* The number of rows that the last fill added and cleared (a test reads them). */
void season_history_counts(uint32_t *added, uint32_t *cleared, uint32_t *unmatched);

/* At the creation of a new game, after the drop (season_dates.c): the test log of RECOMP_HISTORY_LOG, before the game
 * keeps only the rows of the selected nations. */
void season_history_log_create(void);

/* At each human turn (testrun.c): the test log of RECOMP_HISTORY_LOG=<competition>;... (season_history.c). */
void season_history_log_turn(void);

#endif

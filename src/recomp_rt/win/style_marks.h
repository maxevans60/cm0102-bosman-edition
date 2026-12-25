/* Researched style marks (issue 289, spec docs/specs/2026-12-16-manager-style-fix-spec.md, slice 1): for each
 * non-player record and style attribute, whether the database gives the value. */
#ifndef RECOMP_STYLE_MARKS_H
#define RECOMP_STYLE_MARKS_H

#include <stddef.h>
#include <stdint.h>

#define STYLE_ATTRS 4
#define STYLE_ALL 0x0fu
#define STYLE_ROW 0x44u             /* a non-player record, in the game and in the database file */
#define STYLE_NAME 51               /* the text of a name record (first_names.dat, second_names.dat) */

/* The first-day list: one person, the manager of a club when a new game starts, with
 * his club's reputation band (style_band) and his three style values after the load. */
#define STYLE_BANDS 10
typedef struct { uint8_t band; int8_t attacking, directness, pressing; } StyleFirstDay;
/* The band of a club's reputation (+0x80): 1000 each, 9000 and over band 9, under 0 band 0. */
static inline int style_band(int reputation) { return reputation < 0 ? 0 : reputation >= 9000 ? 9 : reputation / 1000; }

/* The offsets in a non-player record, by bit: Attacking +0x0e, Directness +0x13, Motivating +0x1b, Pressing +0x1f. */
extern const uint8_t style_offsets[STYLE_ATTRS];

enum { STYLE_FROM_NEW_GAME = 1, STYLE_FROM_DATABASE = 2 };

/* The marks of one non-player record as the database gives it: a bit for each value from 1 to 20. */
uint8_t style_marks_of_row(const uint8_t *row);

void style_marks_reset(void);
/* count records, all with no mark; 0 when there is no memory. */
int style_marks_start(uint32_t count, uint32_t source);
/* The marks of count records of stride bytes each (a new game: the game's own table before the load fills it). */
int style_marks_from_rows(const uint8_t *rows, uint32_t count, size_t stride);
uint32_t style_marks_count(void);
uint32_t style_marks_source(void);
uint8_t style_marks_get(uint32_t record);
void style_marks_set(uint32_t record, uint8_t marks);
/* The record now holds a new person: no mark. The marks it had. */
uint8_t style_marks_clear(uint32_t record);
/* The records with a mark of the attribute (bit). */
uint32_t style_marks_total(int bit);

int style_marks_needed(void);
void style_marks_drop(void);               /* the marks only: the game has no marks, the first-day list stays */

/* The first-day list. style_marks_reset clears it too; style_marks_start and style_marks_drop do not. */
int style_list_set(const StyleFirstDay *list, uint32_t n, uint32_t source);
const StyleFirstDay *style_list(uint32_t *n);
uint32_t style_list_source(void);          /* 0: the game has no list */
int style_marks_write(const char *host);       /* 0 on success */
/* Takes the part of the save. 1 read, 0 no part or a later version (no mark taken), -1 damaged (no mark taken). */
int style_marks_read(const char *host);

/* The people of the database files, for a save without the part: each person with a non-player record, by first and
 * second name, with the day of birth and the marks of the record. */
typedef struct StyleDb StyleDb;
/* Each file comes from dir, else from base (NULL: no other folder). */
StyleDb *style_db_read(const char *dir, const char *base, char *why, size_t room);
uint32_t style_db_people(const StyleDb *db);
/* The marks of the person (names of STYLE_NAME bytes, text up to the first 0). */
uint8_t style_db_marks(const StyleDb *db, const uint8_t *first, const uint8_t *second, int16_t day, int *found);
/* The first-day list of the database files. */
const StyleFirstDay *style_db_list(const StyleDb *db, uint32_t *n);
void style_db_free(StyleDb *db);

/* Which database files belong to a save without its own first-day list (0.8.11). */
#define STYLE_DB_MIN_COMPARED 30u
#define STYLE_DB_MIN_PERCENT 50u
typedef struct { uint32_t compared, agree; } StyleDbScore;
/* Adds the person (names of STYLE_NAME bytes, day of birth, his non-player record of the save) to the score. */
void style_db_score(const StyleDb *db, const uint8_t *first, const uint8_t *second, int16_t day,
                    const uint8_t *record, StyleDbScore *score);
int style_db_fits(const StyleDbScore *s);
/* 1 when a fits and has a higher share than b, or b does not fit. */
int style_db_better(const StyleDbScore *a, const StyleDbScore *b);
/* The fitting score with the highest share, the first of equal shares; -1 when none fits. */
int style_db_choose(const StyleDbScore *scores, int n);

/* The game side (style_marks_game.c). The wrap of 0x535a80 sets the marks of a new game. */
void style_marks_reused(uint32_t staff);    /* after 0x7ab340 gave the staff row a new person */
/* Whether the id is in the list of spare non-player records of the PLAYER_REGEN (+0x1c rows of 16 bytes, the id
 * first; +0x20 count), as remove_spare_non_player_record 0x7a82b0 looks for it. */
int style_marks_spare(uint32_t regen, uint32_t id);
void style_marks_spare_taken(uint32_t id);  /* after 0x7a82b0 took the spare record id for a new person */
/* After a load: part is the result of style_marks_read (0 when the save was not read). */
void style_marks_loaded(int part);

#endif

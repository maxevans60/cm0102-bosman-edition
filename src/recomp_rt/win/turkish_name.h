/* The Turkish names (data/turkish: people.tsv, places.tsv, words.tsv). */
#ifndef RECOMP_TURKISH_NAME_H
#define RECOMP_TURKISH_NAME_H

#include <stddef.h>
#include <stdint.h>

/* One Turkish person: the stored first, second and common name, the birth date (day of the year from 0, and year),
 * and the Turkish spelling of the three names. */
struct TurkishPerson {
    const char *first, *second, *common;
    uint16_t day, year;
    const char *new_first, *new_second, *new_common;
};

/* One Turkish club or stadium name: as stored, and as shown. Both have the same length. */
struct TurkishPlace { const char *stored, *shown; };

/* The Turkish people of one database, as the build makes them (tools/turkish/make_people.py): a sorted index of
 * offsets into a block of records. */
struct TurkishPeople {
    const char *database;           /* the name of seasons_db.h: "December 2025", "3.9.68" */
    const uint32_t *index;
    const unsigned char *records;
    size_t count;
};

/* The table of a database by its name, else NULL. */
const struct TurkishPeople *tr_people_table(const struct TurkishPeople *tables, size_t count, const char *database);

/* The person with these stored names and birth date (day of the year from 0, stored year) in one table, else 0. */
int tr_person(const struct TurkishPeople *table, const char *first, const char *second, const char *common,
              uint16_t day, uint16_t year, struct TurkishPerson *out);

/* A game whose dates of birth were moved. */
int tr_person_shifted(const struct TurkishPeople *table, const char *first, const char *second, const char *common,
                      uint16_t day, uint16_t year, int shift, struct TurkishPerson *out);

/* One vote for the shift of a game from one person. */
#define TR_SHIFT_MAX 120
void tr_person_vote(const struct TurkishPeople *table, const char *first, const char *second, const char *common,
                    uint16_t day, uint16_t year, unsigned votes[TR_SHIFT_MAX + 1]);

/* The shift that most of the votes name: it must hold at least 3 votes and more than half of all, else 0. */
int tr_shift_of_votes(const unsigned votes[TR_SHIFT_MAX + 1]);

/* Puts the Turkish spelling of each whole stored name of places in s, in place; the length stays. places is ordered
 * longest first. */
int tr_places(char *s, const struct TurkishPlace *places, size_t count);

/* The same for names whose Turkish form has another length (nations, competitions). s holds room bytes. */
int tr_names(char *s, size_t room, const struct TurkishPlace *names, size_t count);

/* Club names whole and the names of a table outside them, in one pass (see turkish_name.c). Returns 1 when s changed. */
int tr_places_names(char *s, size_t room, const struct TurkishPlace *places, size_t place_count,
                    const struct TurkishPlace *names, size_t name_count);

#endif

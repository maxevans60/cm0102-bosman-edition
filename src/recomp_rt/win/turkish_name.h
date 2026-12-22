/* The Turkish names (data/turkish: people.tsv, places.tsv, words.tsv). Pure: no game memory. All strings are
 * game bytes (turkish_text.h). Only the shown text changes: no record of the game keeps a Turkish name. */
#ifndef RECOMP_TURKISH_NAME_H
#define RECOMP_TURKISH_NAME_H

#include <stddef.h>
#include <stdint.h>

/* One Turkish person: the stored first, second and common name, the birth date (day of the year from 0, and
 * year), and the Turkish spelling of the three names. */
struct TurkishPerson {
    const char *first, *second, *common;
    uint16_t day, year;
    const char *new_first, *new_second, *new_common;
};

/* One Turkish club or stadium name: as stored, and as shown. Both have the same length. */
struct TurkishPlace { const char *stored, *shown; };

/* The person with these stored names and birth date, else NULL. people is sorted by first, second, common
 * (byte order), year and day. */
const struct TurkishPerson *tr_person(const struct TurkishPerson *people, size_t count, const char *first,
                                      const char *second, const char *common, uint16_t day, uint16_t year);

/* Puts the Turkish spelling of each whole stored name of places in s, in place; the length stays. places is
 * ordered longest first. Returns the number of names that changed. */
int tr_places(char *s, const struct TurkishPlace *places, size_t count);

/* The same for names whose Turkish form has another length (nations, competitions). s holds room bytes. A name
 * that would not fit stays. Returns the number of names that changed. */
int tr_names(char *s, size_t room, const struct TurkishPlace *names, size_t count);

#endif

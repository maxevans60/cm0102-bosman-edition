/* Our Turkish text, made at build time from data/turkish (tools/turkish/make_tables.py), in game bytes. */
#ifndef RECOMP_TURKISH_DATA_H
#define RECOMP_TURKISH_DATA_H

#include "turkish_name.h"
#include "turkish_screen.h"
#include "turkish_text.h"

extern const struct TurkishText turkish_texts[];    /* sorted by key */
extern const size_t turkish_text_count;
extern const struct TurkishEvent turkish_events[];  /* sorted by event, block, kind */
extern const size_t turkish_event_count;
extern const struct TurkishPerson turkish_people[];
extern const size_t turkish_people_count;
extern const struct TurkishPlace turkish_places[];  /* longest stored name first */
extern const size_t turkish_place_count;
extern const struct TurkishPlace turkish_nations[];  /* nations, continents, competitions; longest first */
extern const size_t turkish_nation_count;
extern const struct TurkishPlace turkish_sound_words[];  /* each word of a place name that changes */
extern const size_t turkish_sound_word_count;
extern const struct TurkishScreenTable turkish_screen_table;   /* data/turkish/texts.tsv */
extern const char *const turkish_upper_words[];     /* words of Turkish names with i */
extern const size_t turkish_upper_word_count;

#endif

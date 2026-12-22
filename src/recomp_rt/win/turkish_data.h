/* Our Turkish text, made at build time from data/turkish (tools/turkish/make_tables.py), in game bytes. */
#ifndef RECOMP_TURKISH_DATA_H
#define RECOMP_TURKISH_DATA_H

#include "turkish_text.h"

extern const struct TurkishText turkish_texts[];    /* sorted by key */
extern const size_t turkish_text_count;
extern const struct TurkishEvent turkish_events[];  /* sorted by event, block, kind */
extern const size_t turkish_event_count;

#endif

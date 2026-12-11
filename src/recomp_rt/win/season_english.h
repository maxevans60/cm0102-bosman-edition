/* The English names of the records (season_english.c), for every lookup of a nation, club or competition by name. */
#ifndef SEASON_ENGLISH_H
#define SEASON_ENGLISH_H

#include <stddef.h>
#include <stdint.h>

/* The English text of a name field of a record: +4 long name, +0x38 short name, and for a nation +0x53 code and
 * +0x57 adjective. record: a club, nation or competition record. With the English names ([0x9b5984] 0, 1, 11 or 12) this
 * is the record's own field. The result stays valid until the next data load. */
const char *season_english_field(uint32_t record, uint32_t field);
static inline const char *season_english_name(uint32_t record) { return season_english_field(record, 4u); }
static inline const char *season_english_short(uint32_t record) { return season_english_field(record, 0x38u); }

/* Drops the cached eng.lng (a data load writes the file again). */
void season_english_reset(void);

/* The entry of a row of eng.lng (data, size): section is the file's order (clubs, continents, nation comps,
 * nations, stadiums, cities, staff comps, club comps). 0 when the file is cut or has no such row. */
const uint8_t *season_english_entry(const uint8_t *data, size_t size, int section, int row, uint32_t *entry_size);

#endif

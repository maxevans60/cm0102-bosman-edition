/* The format file of a database folder in a game (Bosman Editor slice G3; contract docs/format-file.md).
 *
 * A new game reads formats.tsv of the folder of its data (the data set of files.c, or the game's own Data) at the data
 * load 0x524d50 and applies it to the rules table from the game's start year (season_rules.h). create_game applies it
 * again from the year of the game it makes. The save keeps the text and its year in the part bosman_formats.dat, and a
 * loaded game takes the formats of its save, never the folder's file. Without a file, nothing of the game changes. */
#ifndef RECOMP_SEASON_FORMATS_H
#define RECOMP_SEASON_FORMATS_H

#include <stdint.h>

#include "season_format_db.h"
#include "season_rules.h"

/* Before the data load of a new game: reads the file of dir ("" for the game's own Data) and applies it from year. A
 * game of 2001/02 with changing rules off reads no rule row, so the file does not count there. */
void season_formats_data_load(const char *dir, int year, int changing_rules);
/* At create_game: the file of the last data load, from the year of the new game. */
void season_formats_create(int year, int changing_rules);
/* The end of a game, a failed create or load: the rules table alone. The file of the last data load stays for
 * create_game. */
void season_formats_reset(void);
/* A load that succeeded: the data of the last data load is gone, and its file with it. */
void season_formats_forget(void);

/* G6-2: the record of a row of a created competition (season_rules_formats_user_row) in the game's data: the one record
 * whose nation and long name (before any rename) are those of the row. 0 when the data holds none, or two. */
uint32_t season_formats_user_record(const SeasonRule *r);

/* Adds to db the names that a created competition's record may not have (G6-D9): the names of the club comp chain of
 * set_key_ids 0x601a40, each the text at its address of cm0102.exe that name_at gives, and the record names of the
 * game's own new competitions. 0 when out of memory or when name_at gives no text for an address. */
int season_formats_refuse_names(SeasonFormatDb *db, const char *(*name_at)(uint32_t));

int season_formats_part_needed(void);
/* Adds the part to the save at host. 0 on success. */
int season_formats_write(const char *host);
/* The part of the save at host: 1 read and applied, 0 none (the rules table alone), -1 damaged or refused. */
int season_formats_read(const char *host);

#endif

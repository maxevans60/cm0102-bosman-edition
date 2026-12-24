/* The facts of a database folder that the format check of a created competition needs (Bosman Editor G6-2; contract
 * docs/format-file.md, "The format check").
 *
 * A created competition (a row of version 3 of the format file, comp_file user_...) plays on a record that Bosman
 * Editor appends to nation_comp.dat, and a created league takes the clubs whose division (club +0x57) is that record.
 * The check finds the record by its nation and long name and counts its clubs. It reads the files of the folder with
 * host file calls and never the game's memory, so the command line (--check-formats --database) and a new game (the
 * folder of its data, season_formats.c) read the same bytes.
 *
 * The layout is that of packaging/schema.json: index.dat holds 8 bytes and then entries of 67 bytes (file name 51,
 * table id +51, count +55, byte offset +59, format +63). Table 4 is nation.dat (290-byte records, name +4), table 12
 * club_comp.dat and table 16 nation_comp.dat (107-byte records: name +4, nation +0x5d), table 0 club.dat (581-byte
 * records: name +4, division +0x57, group or zone tag +0x60). The competition records are the club comps and then the
 * nation comps: nation comp k has the place club comps + k, the id that the editor writes into its +0 and into club
 * +0x57 (the id pass 0x5315a0 turns those ids into record pointers at a load).
 *
 * The names that a created competition's record may not have (G6-D9) are given by the caller: the names that
 * set_key_ids 0x601a40 matches (its loop 0x604241..0x604273, the needed names of the schema) and the record names of the
 * game's built-in new competitions (season_comps.c). */
#ifndef RECOMP_SEASON_FORMAT_DB_H
#define RECOMP_SEASON_FORMAT_DB_H

#include <stddef.h>
#include <stdint.h>

#define SEASON_FORMAT_DB_NAME 52     /* a name of 51 bytes in code page 1252 and its end */

typedef struct {
    int place;                       /* in the competition records: club comps first, then the nation comps */
    int32_t nation;                  /* +0x5d: the nation's row of nation.dat, or another value for none */
    char name[SEASON_FORMAT_DB_NAME];
} SeasonFormatDbRecord;

typedef struct {
    int club_comps;                  /* the club comp records */
    int nrecords;                    /* the nation comp records */
    SeasonFormatDbRecord *records;
    int nnations;
    char (*nations)[SEASON_FORMAT_DB_NAME];
    int nclubs;
    int32_t *club_division;          /* +0x57 */
    int32_t *club_tag;               /* +0x60 */
    char (*club_names)[SEASON_FORMAT_DB_NAME];
    int nrefused, refused_room;
    char (*refused)[SEASON_FORMAT_DB_NAME];   /* code page 1252, compared with A to Z as a to z */
} SeasonFormatDb;

/* Reads the folder (the one that holds index.dat). 0 on success; else -1 with why. Free with season_format_db_free. */
int season_format_db_read(const char *folder, SeasonFormatDb *db, char *why, size_t room);
void season_format_db_free(SeasonFormatDb *db);
/* Adds a name that a created competition's record may not have (code page 1252). 0 when out of memory. */
int season_format_db_refuse(SeasonFormatDb *db, const char *cp1252);
/* 1 when the name (code page 1252) is a refused name, with A to Z equal to a to z (_stricmp of the C locale, as
 * set_key_ids matches). */
int season_format_db_refused(const SeasonFormatDb *db, const char *cp1252);
/* The row of nation.dat whose name is the name (code page 1252, exact), or -1. */
int season_format_db_nation(const SeasonFormatDb *db, const char *cp1252);

/* A UTF-8 text as code page 1252 in out (room bytes with the end). 0 when a character is not in the code page (the five
 * bytes that 1252 does not define included), the text is not UTF-8, or it does not fit. */
int season_format_cp1252(const char *utf8, char *out, size_t room);

#endif

/* The facts of a database folder that the format check of a created competition needs (Bosman Editor G6-2; contract
 * docs/format-file.md, "The format check"). */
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

/* A UTF-8 text as code page 1252 in out (room bytes with the end). 0 when a character is not in the code page (the
 * five bytes that 1252 does not define included), the text is not UTF-8, or it does not fit. */
int season_format_cp1252(const char *utf8, char *out, size_t room);

#endif

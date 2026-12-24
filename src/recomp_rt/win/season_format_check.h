/* The format check of a format file (Bosman Editor slice G4; contract docs/format-file.md, "The format check").
 *
 * A format file (season_rules.h, season_formats.h) passes the reader's checks of a new game (season_rules_formats_apply,
 * strict) and then the shape checks of the build-time tool tools/seasons/make_format_table.py: a league keeps its tier,
 * holds 2 clubs or more and no more than its class holds, keeps the shape that the game plays from the start year, and
 * has room for its promotion and relegation places, its zones and its split. The game plays the structure of the rules
 * table's row in force at the start year (season_rules_structure_season), so a row whose texts ask for another shape
 * cannot be played. The C checker knows a row's shape by its texts: the shape texts of the row (make_format_table.py
 * shape_texts) must be those of a league row of its file in the rules table; the build gives the key of those texts in
 * each season (season_format_texts, made by make_format_table.py --shapes-c). Cups and other competitions keep the forms of
 * their build-time tables, so for them only the tier counts.
 *
 * A nation row of version 2 (G5) gets only the codes nation (a nation whose foreign player rules the game does not hold)
 * and kind (a match squad number of a kind that the game's rule of the nation does not hold).
 *
 * A row of a created competition (version 3, G6-2; comp_file user_...) gets the codes user (its key, nation, tier, record
 * column, league columns and the rules of its rows), size and cap (a created league holds 2 to SEASON_USER_LEAGUE_CAP
 * clubs), and with a database (season_format_db.h) name (a refused record name) and record (the record and the clubs of
 * the database). Without a database the checks name and record do not run.
 *
 * Each fault has a code word, stable for the editor: file, tier, size, cap, text, shape, places, zones, split, nation,
 * kind, user, record, name. A file fault (a fault of the reader) stops the check; the other checks report every fault of
 * every row.
 *
 * A new game runs the check on the file of its database folder and refuses the whole file with a message box when a
 * fault is found (season_formats.c). The command line runs it too (season_format_report, main.c). It never stops the
 * load of a save. */
#ifndef RECOMP_SEASON_FORMAT_CHECK_H
#define RECOMP_SEASON_FORMAT_CHECK_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "season_format_db.h"

/* A league row of the rules table (season_format_shapes.c, made by make_format_table.py --shapes-c), sorted by id
 * (strcmp): the facts of the structure that the game plays when the row is T of a row of the file. */
typedef struct {
    const char *id;
    const char *key;             /* its shape key (season_shape.h) */
    int exact;                   /* 1: the tool read its play-off text whole */
    int up_last;                 /* its last promotion play-off place, 0 for none */
    int up_n, down_n;            /* its promotion and relegation play-off places */
    int split;                   /* the clubs of the sections of its split, 0 for none */
    int zones;                   /* the clubs of its zones, 0 for none */
} SeasonFormatShape;
extern const SeasonFormatShape season_format_shapes[];
extern const int season_format_shape_count;

/* The shape key of a row by its shape texts: for each set of shape texts that a league row of the table holds, the
 * key that the build-time tool gives a row with those texts in the seasons first to last (make_format_table.py
 * text_keys). Sorted by file (strcmp), hash and first. */
typedef struct {
    const char *file;
    uint64_t hash;               /* season_format_shape_hash of the texts */
    int first, last;
    /* The key when the up and down texts name a play-off or not (season_format_text_playoff): index up + 2 * down.
     * The up and down texts are not in the hash. */
    const char *key[4];
} SeasonFormatTexts;
extern const SeasonFormatTexts season_format_texts[];
extern const int season_format_text_count;

/* The rows whose season is a transition by their id (encode_leagues.py SHORT_TRANSITIONS). */
extern const char *const season_format_short_transitions[];
extern const int season_format_short_transition_count;

/* The largest count of clubs of a league class (tools/recomp/league_sizes.py CAPS, as season_size_caps). */
typedef struct {
    const char *file;
    int cap;
} SeasonFormatCap;
extern const SeasonFormatCap season_format_caps[];
extern const int season_format_cap_count;

/* One fault: line is the line of the file (0 for the whole file), id the row's id ("-" for none), code the code word. */
typedef void (*SeasonFormatFault)(void *ctx, int line, const char *id, const char *code, const char *text);

/* Checks the text of a format file for a new game from year: the reader's checks, then the shape checks and the checks
 * of created competitions (db NULL: without name and record). The rules table must be loaded. The table is as before
 * the call when it returns (no format file counts). Returns the number of faults, each given to fn (fn may be NULL). */
int season_format_check(const char *text, size_t len, int year, const SeasonFormatDb *db, SeasonFormatFault fn,
                        void *ctx);

/* The checks of the format file that counts now (season_rules_formats_on): the number of faults. */
int season_format_check_applied(const SeasonFormatDb *db, SeasonFormatFault fn, void *ctx);

/* The hash of the shape texts of a row (make_format_table.py shape_hash): calendar is its calendar word
 * (season_format_calendar). */
uint64_t season_format_shape_hash(const char *comp_file, const char *playoffs, const char *playoffs_text,
                                  const char *split, const char *split_text, const char *calendar, int held,
                                  int not_played, int unknown, int clubs_unknown);
/* "calendar", "split" or "transition": the calendar of a row by its id and real season (encode_leagues.py
 * encode_calendar). */
const char *season_format_calendar(const char *id, const char *real_season);
/* 1 when the text names a play-off or play-out (make_format_table.py TEXT_PLAYOFF). */
int season_format_text_playoff(const char *text);
/* 1 when the shape key game plays the shape key table (make_format_table.py same). */
int season_format_same(const char *table, const char *game);

/* The report of the command line (docs/format-file.md): "#bosman-format-check<TAB>1", a line
 * "fault<TAB>line<TAB>id<TAB>code<TAB>text" for each fault, then "result<TAB>pass|refused<TAB><faults>". Returns the
 * number of faults. */
int season_format_report(FILE *out, const char *text, size_t len, int year, const SeasonFormatDb *db);

#endif

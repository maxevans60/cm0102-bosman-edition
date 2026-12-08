/* The shape interface of the format-row check (0.7.4 slice 1, L4 and L17; docs/research/2026-12-01-format-shapes.md).
 *
 * A shape key says how a competition plays one season: its table structure and its play-offs. The rules table gives
 * the key of each format row (tools/seasons/make_format_table.py); the game gives the key that it built, and the
 * format-row check (tests/seasons/rules_report_check.py --formats) compares the two. A key is one structure word,
 * then pieces, each word or "word:N":
 *
 *   structure   table          one table (a league), cup (a cup), comp (another competition)
 *               split:A+B[+C]  a split of the table into sections of A, B (and C) clubs
 *               stages         a season of two or more stages or tournaments (Apertura and Clausura)
 *               zones          zones of one division
 *               groups         groups of one division
 *   pieces      ladder:N       a promotion play-off of N clubs of the division (slice 2)
 *               playout:N      a relegation play-off or play-out of N clubs of the division (slice 2)
 *               europe:N       a play-off of N clubs for a continental place (slice 3)
 *               group:N        a play-off group of N clubs, a mini-league after the season (slice 4)
 *               final:N        a final or play-off of N stage or zone winners (slice 4)
 *               title:N        a title play-off or finals series of N clubs (slice 4)
 *               tiebreak       a match between clubs level on points
 *               form:<text>    the ties of a play-off: clubs, legs, grounds and level rule (slice 19b, the leagues of
 *                              tools/seasons/play_off_forms.tsv)
 *               transition     a season of another length when the calendar moves (slice 6)
 *               rounds:N       a cup of N rounds by season (slice 5)
 *               cupgroups:N    a cup with a group stage of N groups (slice 5)
 *
 * The game's key. At each start and end of the rules report (season_report.c) the report writes one "format" line
 * per competition object. Without a note the game reads the key from the object: a league gives "table", or
 * "split:A+B" while season_split_of plays a split; its promotion play-off places (+0xbf) give "ladder:N" and its
 * relegation play-off places (+0xc0) "playout:N". A cup gives "cup", any other competition "comp".
 *
 * The calls below are the notes. The code that sets up a shape calls one when it sets up a competition's edition
 * (set_up_rules, a kind's rules step), with the start year of the rules row that it plays (for a league
 * season_sizes_row_season). A structure note replaces the structure that the game reads; a ladder or playout note
 * replaces the places piece of its word; a group note replaces the ladder piece of the places (the promotion play-off
 * places play the group, slice 4); every other note adds a piece. A note is kept for the run only (not in the
 * save) and costs nothing outside a run with RECOMP_RULES_REPORT. */
#ifndef RECOMP_SEASON_SHAPE_H
#define RECOMP_SEASON_SHAPE_H

#include <stddef.h>
#include <stdint.h>

void season_shape_structure(uint32_t comp, int season, const char *word);   /* stages, zones, groups, split:A+B */
void season_shape_ladder(uint32_t comp, int season, int clubs);
void season_shape_playout(uint32_t comp, int season, int clubs);
void season_shape_europe(uint32_t comp, int season, int clubs);
void season_shape_group(uint32_t comp, int season, int clubs);
void season_shape_final(uint32_t comp, int season, int clubs);
void season_shape_title(uint32_t comp, int season, int clubs);
void season_shape_tiebreak(uint32_t comp, int season);
void season_shape_transition(uint32_t comp, int season);
void season_shape_form(uint32_t comp, int season, const char *form);         /* form:<text>; NULL drops the note */
void season_shape_cup(uint32_t comp, int season, int rounds, int groups);   /* groups 0: no group stage */
/* 0.7.4 slice 27: the whole form of a club cup chain (season_club_chain_form), as the piece form:TEXT, which the
 * check compares as it is. */
/* A form that was noted but not played (a draw that failed or got too few clubs after the season's end line): the next
 * report line fails the check, as for notes that were not kept. */
void season_shape_fail(void);
const char *season_shape_form_of(uint32_t comp, int season);    /* the noted form, or "" */

/* The notes that were not kept (more than the cap) and the keys that were cut short: season_report.c writes a
 * "formatlost" line while it is not 0, and the format-row check fails on it. */
int season_shape_lost(void);

/* The notes across a save and its load, for a run that loads a checkpoint (tests/seasons/sweep.py, fanout_run.py).
 * The notes are kept by object address, and a load makes new objects, so a loaded game had none: every piece that a
 * set-up noted before the save was missing from its report. While the rules report runs, season_shape_save writes the
 * notes of the objects of the report to <save>.shapes, by slot (season_report_each_object), and season_shape_load drops
 * every note and reads that file back after a load, onto the objects of the same slots. The save itself is unchanged.
 * A file that names a slot with no object counts as lost (the check fails). host is the host path of the save. */
void season_shape_save(const char *host);
void season_shape_load(const char *host);

/* 1 while the rules report runs (RECOMP_RULES_REPORT): the notes are kept only then. */
int season_shape_on(void);
void season_shape_set_on(int on);

/* The key that the game built for a competition object in a season (season_report.c). kind is that of
 * SeasonCompKind (season_rules.h). */
void season_shape_key(uint32_t comp, const char *file, int kind, int season, char *out, size_t n);
/* 1 when the object has a note of that season (F379: the report writes the key of each noted season of a cup). */
int season_shape_has(uint32_t comp, int season);

#endif

/* The shape interface of the format-row check (0.7.4 slice 1, L4 and L17; docs/research/2026-12-01-format-shapes.md).
 * */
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
/* A form that was noted but not played (a draw that failed or got too few clubs after the season's end line): the
 * next report line fails the check, as for notes that were not kept. */
void season_shape_fail(void);
const char *season_shape_form_of(uint32_t comp, int season);    /* the noted form, or "" */

/* The notes that were not kept (more than the cap) and the keys that were cut short: season_report.c writes a
 * "formatlost" line while it is not 0, and the format-row check fails on it. */
int season_shape_lost(void);

/* The notes across a save and its load, for a run that loads a checkpoint (tests/seasons/sweep.py, fanout_run.py). */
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

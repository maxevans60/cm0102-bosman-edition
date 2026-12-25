/* Competition names of each season. */
#ifndef RECOMP_SEASON_NAMES_H
#define RECOMP_SEASON_NAMES_H

#include <stddef.h>
#include <stdint.h>

/* Reads the names table once at the start: names.tsv in the folder of RECOMP_RULES_TABLE (test runs) or
 * Seasons/names.tsv of the game folder. */
int season_names_init(const char *game_dir);
int season_names_load(const char *path);          /* also for tests; a later call replaces the table */

/* The long name of the n-th competition object (from 0) of a file (eng_first) in a season (start year). */
const char *season_names_get_object(const char *comp_file, int season, int n);

/* season_names_get_object for object 0: the agreed call of slice 16. */
const char *season_names_get(const char *comp_file, int season);

/* The long and short name of the n-th object (from 0) of a file in a season, from the table only. */
const char *season_names_get_nth(const char *comp_file, int season, int n, const char **short_name);

/* The season whose competition names the game shows now: the season of the game date with changing rules on, else the
 * start season. */
int season_names_shown_season(void);

/* The file key of the competition ("eng_prm") whose record holds the text at addr (its long or short name), or NULL
 * for any other address. */
const char *season_names_file_of_text(uint32_t addr);

/* 1 when the game holds a competition of that file key (a nation of that league is loaded). */
int season_names_file_loaded(const char *file);

/* Gives every competition object of the game the names of that season. */
int season_names_apply(int season);

/* The names kind of slice 16 (season_kind_names.c): gives the competition object obj the long and short name of the
 * season, as season_names_apply does for every object. old gets the long name before (room bytes). */
int season_names_rename_object(uint32_t obj, int season, char *old, size_t room);

/* The competition objects of the game in the order of the rules report: the slots of g_comp_object_table [0xadadfc],
 * then the arrays of the 35 league table entries at 0xb63d60, each object once. */
int season_comp_objects(uint32_t *out, int max);

/* The path of a file of the season data: next to RECOMP_RULES_TABLE in test runs, else Seasons/<name> of the
 * game folder. */
void season_data_path(const char *game_dir, const char *name, char *out, size_t size);

/* 1 in a season game (see the top). */
int season_game_changes(void);

#endif

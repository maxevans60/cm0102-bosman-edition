/* New competitions (0.6.0, shared by slices 20, 21, 24, 26, 28 and 29; owner slice 26). */
#ifndef RECOMP_SEASON_COMPS_H
#define RECOMP_SEASON_COMPS_H

#include <stdint.h>

#include "season_change.h"

typedef struct SeasonCompDef SeasonCompDef;

struct SeasonCompDef {
    const char *comp;          /* the rules table `comp` of its rows (comp_file "new"): "sudamericana" */
    const char *file;          /* its name in the rules report and the logs: "new_sudamericana" */
    const char *record;        /* the long name in the data of the record it takes (see above) */
    int entry;                 /* the league table entry whose array holds it, 0 to 34 */
    /* Makes the object in the game's heap for season year `year` with the record at `rec`. */
    uint32_t (*make)(const SeasonCompDef *d, uint32_t rec, int year, int loading);
    /* A new record when the data has no record `record` (NULL: the def takes a record of the data). */
    const char *like;
    const char *short_name;
    int level;
    /* Slice 28. */
    int early;
    /* Slice 21c: the rule of season S of the entry hook, 1 held, 0 not held, -1 no row; NULL: the table by `comp`
     * (season_comps_held). */
    int (*held)(const SeasonCompDef *d, int season);
};

/* The competitions. */
int season_comps_def_count(void);
const SeasonCompDef *season_comps_def(int i);

/* The def of this game whose `file` is file, or NULL. */
const SeasonCompDef *season_comps_def_of_file(const char *file);

/* The most runtime defs of one run: a format file creates at most 16 competitions. */
#define SEASON_COMPS_MAX_RUNTIME 16

/* Lists d after every def and returns its index; -1, with a log line, when d has no file or no make, is listed
 * already, has the file or the record of another def of this game, or the list is full. */
int season_comps_add_def(const SeasonCompDef *d);

/* 1 in a season game (see above). */
int season_comps_on(void);
/* The comp records that the module added to the data (they come last, before the friendly records). */
int season_comps_added_records(void);

/* The rules of a competition of the table by its `comp` (any comp_file): 1 when the table holds it in season s, 0
 * when it is not held, -1 with no row. */
int season_comps_held(const char *comp, int s);

/* The first season from s on that the table holds the competition, 2999 when none, 0 with no row. */
int season_comps_next_edition(const char *comp, int s);

/* Makes a def's object outside the entry hook (0.7.4 slice 14: the Greek second group, in GrePrm's start_new_season,
 * once the clubs of both groups are known), with its name. 0 when it is made already or make gives none. */
uint32_t season_comps_make_late(const SeasonCompDef *d, int season);

/* F400. */
uint32_t season_comps_make_start(const SeasonCompDef *d, int season);

/* The season whose change made the object. */
int season_comps_made_in(uint32_t comp);

/* The object of a def in the game that runs, or 0 (not made, or the game has none). */
uint32_t season_comps_object(const SeasonCompDef *d);
/* The record of a def's competition: its object's, or at a load before the objects exist, the record whose saved file
 * the load extracted (0.6.2 open item 91); 0 when the game has none. */
uint32_t season_comps_record_of(const SeasonCompDef *d);

/* Slice 24. */
const char *season_comps_file(uint32_t obj);

/* The club of the highest reputation (club +0x80) of a continent (key id global, for example 0x9cfa0c for Asia) that
 * is not in skip[0..n), or 0. */
uint32_t season_comps_top_club(uint32_t continent_key, const uint32_t *skip, int n);

/* 1 when rec (a record address) is the record of a def of this game: a slice's constructor wrap then leaves the
 * object's year alone (season_kind_club_world.c, the new cups on the World_Club_Cup class). */
int season_comps_is_def_record(uint32_t rec);

/* The address of a competition record by its long name in the data (the name before any season_change_rename),
 * or 0. */
uint32_t season_comps_record(const char *name);

/* The copy of a class's vtable in runtime memory for def d, so a new competition can take an original class and
 * change some slots. */
uint32_t season_comps_vtable(const SeasonCompDef *d, uint32_t vtable, int slots);

/* Slice 21c. */
uint32_t season_comps_def_vtable(const SeasonCompDef *d, uint32_t vtable, int slots);

/* The file of a def for an object with a def's vtable copy, or NULL. */
const char *season_comps_file_of(uint32_t obj);

/* The class vtable of a def's vtable copy, or 0. */
uint32_t season_comps_base_vtable(uint32_t vtable);

/* 1 when the def holds its competition in season s (its `held`, else the table by comp), 0 not, -1 no row. */
int season_comps_def_held(const SeasonCompDef *d, int s);

/* Slice 28: the class of a vtable copy (the original class and kind, the def's file), or NULL for another vtable. */
#include "season_rules.h"
const SeasonCompClass *season_comps_class(uint32_t vtable);

/* Points slot `slot` of a vtable copy at a runtime function (rt_host_fn gives it a game address). */
void season_comps_set_slot(uint32_t vtable, int slot, const char *name, void (*fn)(void));

/* The rule kind "comps" (entry and loaded hooks). season_change.c lists it first in season_rule_kinds, so a slice's
 * own kind meets the object in the same season. */
extern const SeasonRuleKind season_kind_comps;

/* 1 when the records that the module added at the last database load of a new game differ from those that the next
 * new game needs (another season or changing rules). */
int season_comps_records_stale(void);

/* season_change_reset calls it: before a new game, a load and the end of a game. */
void season_comps_reset(void);

/* The load step of build_comp_object_table 0x8386f0 (each def's object made again from its save file). */
void season_comps_before_comp_table(void);

#endif

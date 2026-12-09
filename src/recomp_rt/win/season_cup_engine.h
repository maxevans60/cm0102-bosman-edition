/* The parts of the cup engine (season_cup_engine.c) that its phases (season_cup_phases.c, 0.7.4 slice 23) share.
 * Game code: these read and write the game's memory. The row format: docs/research/2026-12-01-format-shapes.md. */
#ifndef RECOMP_SEASON_CUP_ENGINE_H
#define RECOMP_SEASON_CUP_ENGINE_H

#include <stdint.h>

#include "season_cups.h"

#define CUP_ENGINE_MAX_CLUBS 512
#define CUP_ENGINE_ROUND_SIZE 0x68u
/* The stage slots of an object that plays phases: the most stages a row may have (season_cup_phases refuses more) and
 * more than the knockout slot of any League class (ItaCCup 0xf). */
#define CUP_ENGINE_STAGE_SLOTS SEASON_CUP_STAGE_MAX

/* A League class of a cup that the engine builds (ItaCup, HolCup, ItaCCup, GreCup). */
typedef struct {
    const char *file;
    uint32_t vtable;
    int ko_slot;                    /* the stage slot of the class's knockout */
    int slots;                      /* the class's stage count (+0x2c) */
    uint32_t table_size;            /* the bytes of the object's own group table (malloc in its first group) */
} SeasonLeagueCup;

int season_cup_engine_readable(uint32_t p);
int season_cup_engine_on(void);
/* season_cups_row, but an engine row gives NULL when the game has no rules table: nothing is known then, and the base
 * game stays the original (L2). A type row (0.7.3) is as it was. */
const SeasonCupRow *season_cup_engine_lookup(const char *file, int season);
/* The engine row of the cup's season (its +0x40 year with changing rules on), or NULL. */
const SeasonCupRow *season_cup_engine_row_of(uint32_t cup);
const SeasonLeagueCup *season_cup_engine_league(uint32_t obj);
uint32_t season_cup_engine_call(uint32_t fn, uint32_t self, int nargs, const uint32_t *args);
uint32_t season_cup_engine_malloc(uint32_t size);
void season_cup_engine_free(uint32_t p);
/* Below 0 when club a is weaker than b: the lower division level, then the lower reputation. */
int season_cup_engine_strength(uint32_t a, uint32_t b);
void season_cup_engine_sort(uint32_t *clubs, int n, int strongest_first);
/* clubs[0..n-1] (no duplicate is added), then the strongest clubs of the nation of clubs[0] that are no
 * second team, the highest division first, up to want (a short squad plays, season_cup_engine.c). Returns the count. */
int season_cup_engine_more(uint32_t *clubs, int n, int want);
/* The real field of a cup of the field table (L33, season_cup_engine.c "The field"): clubs[0..n-1] is the class's list,
 * and gets at most `want` clubs, the strongest first. Returns the clubs, or 0 for a cup with no field. */
int season_cup_engine_field(uint32_t cup, uint32_t *clubs, int n, int want);
/* The field of n clubs that season_cup_engine_field gave, cut to `total` clubs: its places go by the same order, so a fill
 * goes out before a named club. */
int season_cup_engine_field_fit(uint32_t cup, uint32_t *clubs, int n, int total);
int season_cup_engine_has_field(uint32_t cup);
int season_cup_engine_report_clubs(uint32_t obj);
void season_cup_engine_turn(uint32_t *clubs, int n);
void season_cup_engine_log(uint32_t cup, const char *what);
/* The day of a round record (+0 the draw, +3 the first match) as a serial day, and the other way. */
int season_cup_engine_when_of(uint32_t rec, uint32_t day_at, int year);
void season_cup_engine_set_when(uint32_t rec, uint32_t day_at, int serial, int year);
/* 1 while the engine asks a class for its own table (the template): the wraps leave the table as the class makes it. */
extern int season_cup_engine_template;

/* ---- The phases (season_cup_phases.c) ---- */

/* A Cup class: after its create_round_table of stage -1 (season_cup_engine_table, the class table in cpu.eax): an
 * engine row with group stages. Returns 1 when it gave the own table of the season (cpu.eax, *count_ptr). */
int season_cup_phases_table(uint32_t cup, uint32_t count_ptr, const SeasonCupRow *row);
/* A League class: in place of its own first group (the object's own group). Returns 1 when it built the season. */
int season_cup_phases_league_start(uint32_t self, const SeasonLeagueCup *k);
/* The kind of stage slot s of an object that plays phases: 'K' a knockout, 'G' a group, 0 none. */
int season_cup_phases_stage_kind(uint32_t obj, int s);
/* 1 when the first round of knockout stage s is drawn between the weaker and the stronger half of its list (pair). */
int season_cup_phases_paired(uint32_t obj, int s);
/* 0.8.3 (X29): 1 + the bracket round of knockout stage s (its list: the home sides, then their opponents in the same
 * order), 0 for another stage; the pens of group stage s (1: the bonus point of a shoot-out). */
int season_cup_phases_bracket(uint32_t obj, int s);
int season_cup_phases_pens(uint32_t obj, int s);
/* The last stage (the final knockout, or a title table), or 0. */
uint32_t season_cup_phases_final(uint32_t obj);
/* After a load: the stage array of a League class that plays phases gets CUP_ENGINE_STAGE_SLOTS slots. */
void season_cup_phases_after_load(uint32_t self);

#endif

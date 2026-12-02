/* New divisions (0.6.0 slice 20, spec docs/specs/2026-10-16-seasons-0.6.0-spec.md, Q290, Q291, Q331, Q363).
 * Research and evidence: docs/research/2026-10-20-new-divisions.md.
 *
 * A new division that replaces a division of the original lives in the object of that division (Q363: it takes
 * the extra division flag of the division it replaces). Only a season game (season_game_changes) gets any of
 * it. The base game and RECOMP_SEASON_CODE=off keep the original. RECOMP_NEW_DIVISIONS=off turns it off in a
 * season game (a test switch).
 *
 * Germany (20a): from 2008/09 the German Regional object (GerRegional, made only with the extra division flag,
 * create_german_comps 0x8343f0 at 0x8344d5) holds the 3. Liga: one table of 20 clubs, no South group. */
#ifndef RECOMP_SEASON_DIVISIONS_H
#define RECOMP_SEASON_DIVISIONS_H

#include <stdint.h>

/* The club count that GerRegional::create_table stores (0x5dd801, 0x5dd809; rt.h declares it for the
 * translated code). */
uint32_t rt_ger_regional_clubs(uint32_t obj, uint32_t original);

/* After the set_up_rules of a league (season_sizes_rules): the places towards a new division. */
void season_divisions_rules(uint32_t obj);
/* After League::load: a 3. Liga object gets its cleared stage slot again (season_load.c, load sweep). */
void season_divisions_loaded(uint32_t obj);

/* Club moves at a new game (season_clubs.c). The count of a database division in a season, or -1 for the
 * class count of season_clubs.c (0 empties the division: its clubs go to no division, Q290). */
int season_divisions_class_size(const char *division, int season);
/* Test switch RECOMP_TEST_EXTRA=spain,portugal (names: germany, italy, spain, portugal, sweden; the nation ids at 0x9cf314, 0x9cf360, 0x9cf488, 0x9cf434 and
 * 0x9cf4a8): at the start of create_game 0x828110 it does what the click on the extra division box of the Select
 * League(s) screen does (id 0x38): a nation that is not selected becomes selected, then its extra division flag
 * (nation +0x11c bit 0x04) goes on (item 226). The rules report runs of Spain and Portugal use this. A test switch
 * only: the player sets the flag on the screen. */
void season_divisions_test_extra(void);
/* 1 for the name of a record that the module adds (a division with no club in the database). */
int season_divisions_new_record(const char *division);
/* The record of the second Greek group (20d): a new record of slice 26's module. */
#define SEASON_DIV_GRE_RECORD "Greek Second Division Group 2"
/* 1 when the club list of a division in a season applies (the 3. Liga list only with the extra division flag). */
int season_divisions_list_on(const char *division, int season);
/* The division that a club of database division db_division goes to when the club moves of a new game leave it out of
 * its division (a group division of a tier in its new form: the tier's division of relegated clubs), or 0 for none. */
uint32_t season_divisions_leaver_division(uint32_t db_division, int season);
/* 1 when a tier 3 object of Spain or Portugal plays the new form of its season (two groups: its own table and stage
 * slot 0; 0.7.4 slice 12 reads it for Liga 3). */
int season_divisions_group_form(uint32_t obj);
/* Portugal's tier 3 in a season: 0 with no extra division (no flag), 1 the class's zones, 2 the two groups of the new
 * form (Liga 3). The Segunda Liga reads it at its set_up_rules, before the tier's object exists in a new game. */
int season_divisions_por_tier(int season);
/* Portugal's real series of a season (0.7.4 slice 12c): the count and the clubs of each, or 0 (the class's three zones,
 * Liga 3, changing rules off or no extra division). And the count when an object plays that layout now. */
int season_divisions_por_series(int season, int *sizes);
int season_divisions_por_layout(uint32_t obj);
/* The series that an object builds now: the real sizes less the clubs that the database lacks (L28). Only for the code
 * that runs in its constructor or start_new_season. */
int season_divisions_por_built(uint32_t obj, int *sizes);
/* L28: the least clubs of a division that plays with the real clubs of its list alone at a new game (no stand-in for a
 * club that the database lacks), or -1 for any other division. */
int season_divisions_real_least(const char *division, int season);
/* The real clubs that a new game's lists of such divisions found: with too few for one table (2; Liga 3: 4) the extra
 * division of Portugal is not played. */
void season_divisions_real_total(int season, int total);
/* Around the reserve sides' season change of PorPrm (0x7d0320): 1 before, 0 after. */
void season_divisions_por_swap(int begin);

#include "season_change.h"
extern const SeasonRuleKind season_kind_divisions;

struct SeasonCompDef;
/* 1 for the def of the second Greek group while its object waits for GrePrm's start_new_season of this pass (gre_make
 * gave none; gre_swap makes it with the clubs of both groups, 0.7.4 slice 14). */
int season_divisions_gre_waits(const struct SeasonCompDef *d);

/* 1 when the new divisions play (season games, RECOMP_NEW_DIVISIONS not off). */
int season_divisions_on(void);

#endif

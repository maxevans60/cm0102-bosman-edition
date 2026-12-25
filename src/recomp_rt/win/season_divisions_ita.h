/* Italy's single Serie C of three groups, 2014/15 on.
 * */
#ifndef RECOMP_SEASON_DIVISIONS_ITA_H
#define RECOMP_SEASON_DIVISIONS_ITA_H

#include <stdint.h>

/* 1 when competition object obj plays a group of the Serie C in its season (its rules season has the rows). */
int season_ita_serie_c(uint32_t obj);

/* The group (0 A, 1 B, 2 C) of an object of the Serie C era, or -1. */
int season_ita_group(uint32_t obj);

/* The largest club count of a class of slice 18's size table for obj: 20 for C1/A and C1/B in the Serie C era,
 * else cap (season_sizes.c). */
int season_ita_cap(uint32_t obj, int cap);

/* The club count of a database division in the club moves of a new game in season. */
int season_ita_division_size(const char *name, int season);

/* The patched instructions (tools/recomp/new_divisions.py; rt.h declares them for the translated code). */
uint32_t rt_ita_table_bytes(uint32_t obj, uint32_t original);   /* push 0x426 of create_table */
uint32_t rt_ita_c2a_clubs(uint32_t obj, uint32_t original);     /* ItaSerC2a::create_table count store */
uint32_t rt_ita_c2_end_clubs(uint32_t obj, uint32_t original);  /* C2/B create_table count store */
uint32_t rt_ita_c2_none(uint32_t group);                        /* create_italian_comps: no league for an ended C2 */
uint32_t rt_ita_tier_c2(uint32_t c2a);                          /* 0x6418d5: the C2a object of the tier block */
uint32_t rt_ita_tier_last(uint32_t obj);                        /* 0x641936: the last tier call (C2/C or C1/B) */
uint32_t rt_ita_cup_c1b(uint32_t id, uint32_t c1b);             /* ItaCup: group C counts as C1 */
uint32_t rt_ita_cup_fill(uint32_t esp, uint32_t count, uint32_t position);  /* ItaCup: an end to its loop */
uint32_t rt_ita_ccup_group(uint32_t cup, uint32_t original);       /* Coppa Italia Serie C: group size */
uint32_t rt_ita_ccup_days(uint32_t cup, uint32_t original);        /* Coppa Italia Serie C: match days of a group */
uint32_t rt_ita_ccup_seconds(uint32_t cup, uint32_t original);     /* its knockout: bytes of the runners-up rows */
uint32_t rt_ita_ccup_first_seed(uint32_t cup, uint32_t original);  /* its knockout: the place of the first seed */
uint32_t rt_ita_ccup_seed_slot(uint32_t cup, uint32_t list, uint32_t first);  /* its knockout: the slot of the first seed */
uint32_t rt_ita_start_c2(uint32_t c2a);                         /* 0x641986: the C2a object of the start block */

/* 1 when League. */
int season_ita_no_fixtures(uint32_t league);

#endif

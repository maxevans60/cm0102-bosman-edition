/* The Argentine second division at its real size (0.7.2 league sizes, slice 16; spec
 * docs/specs/2026-11-13-league-sizes-0.7.2-spec.md, D10 and D22). */
#ifndef RECOMP_SEASON_SIZES_ARG_SECOND_H
#define RECOMP_SEASON_SIZES_ARG_SECOND_H

#include <stdint.h>

/* 1 when an edition of the second division plays one table (its row's form), 0 for the class or any other league. */
int season_arg_second_one_table(uint32_t obj);

/* The meetings of the one table of the second division, else meetings. */
int season_arg_second_meetings(uint32_t obj, int meetings);

/* After season_sizes_rules of the second division (set_up_rules 0x407e50): the places and the stage count of the
 * edition. */
void season_arg_second_rules(uint32_t obj);

/* season_sizes_schedule, stage -1: the dates of both class templates for one table (template in eax, its count at
 * count_at). */
int season_arg_second_join(uint32_t self, uint32_t count_at);

/* 1 when the second division has no stage this edition (one table). */
int season_arg_second_no_stage(uint32_t obj);

/* tools/recomp/arg_second.py: the count at which fill_league_table adds its fixed club (24, 0x407dc0). */
uint32_t rt_arg_second_fixed_at(uint32_t obj, uint32_t original);

/* The promotion places of a rules row of the second division, or -1 (item 291). */
int season_arg_second_row_up(int row);
int season_arg_second_row_down(int row);

/* Audit H of 0.7.4: rows 2002 to 2011 relegate by the averages (season_arg_second_avg_of). */
int season_arg_second_averages_mode(uint32_t obj);
void season_arg_second_averages_down(uint32_t obj);
void season_arg_second_averages_draw(uint32_t obj);

#endif

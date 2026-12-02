/* The subgroups shape (0.7.4 slice 11, item S14; docs/research/2026-12-01-format-shapes.md, "The subgroups").
 *
 * A group of clubs (a league object, or a League_Stage group of a tier of groups) plays its season in two phases in
 * its one table:
 * - phase 1: the clubs split into subgroups, and each subgroup plays a round robin of its own;
 * - phase 2: the clubs split into sections by their place in their subgroup (places 1 to cut[0], then to cut[1], ...),
 *   and in each section every club meets each club of the other subgroup (not of its own), home and away.
 * The clubs keep every point and goal of phase 1 (one table), and the table keeps each subgroup (phase 1) or section
 * (phase 2) together. The real form: the Segunda División B 2020/21 (rows spa-156; RFEF bases, "comenzando cada equipo
 * su fase específica con los puntos y goles obtenidos"). What the sections lead to (promotion, a play-off, relegation)
 * is the nation's code.
 *
 * Pure part (season_subgroups_plan.c, ctest season_subgroups): the rows, the subgroups and sections, and the match
 * plans. Game part (season_subgroups.c): the fixtures, the table order, the end of the table, the state. */
#ifndef RECOMP_SEASON_SUBGROUPS_H
#define RECOMP_SEASON_SUBGROUPS_H

#include <stdint.h>

#define SUBGROUPS_CLUBS_MAX 24          /* the clubs of a group */
#define SUBGROUPS_SECTIONS_MAX 4
#define SUBGROUPS_ROUNDS_MAX 48         /* the match days of one phase */
#define SUBGROUPS_TIES_MAX (SUBGROUPS_CLUBS_MAX / 2)

typedef struct {
    const char *file;           /* comp_file of the division (spa_second_b) */
    int first, last;            /* the seasons (start years) of the rules rows; last 0: every later row */
    const char *text;           /* a part of the row's split text: a row with another text plays no subgroups */
    int meetings1;              /* phase 1: the meetings of two clubs of a subgroup (2: home and away) */
    int meetings2;              /* phase 2: the meetings of two clubs of a section from different subgroups */
    int sections;               /* the sections of phase 2 (2 to SUBGROUPS_SECTIONS_MAX) */
    int cut[SUBGROUPS_SECTIONS_MAX - 1];    /* section k holds the subgroup places cut[k-1] + 1 to cut[k] (1-based) */
    int base;                   /* a subgroup of more clubs has that many more in its second section (0: never) */
} SeasonSubgroups;

extern const SeasonSubgroups season_subgroups_rows[];
extern const int season_subgroups_row_count;

/* The row of a file in a season: the row of season_subgroups_rows whose file is file, whose seasons hold the season of
 * the rules row that the season plays (season_rules_row_of) and whose text is in that row's split text. NULL when
 * none. Host code: reads only the tables. */
const SeasonSubgroups *season_subgroups_find(const char *file, int season);

/* The section (0-based) of subgroup place `place` (0-based) in a subgroup of `size` clubs. */
int season_subgroups_section(const SeasonSubgroups *s, int place, int size);

/* The sizes of the 2 subgroups of n clubs: the first takes the odd club. */
void season_subgroups_sizes(int n, int size[2]);

/* A match plan: rounds[r] holds count[r] matches, each a home and an away index (0 to n - 1). */
typedef struct {
    int rounds;
    int count[SUBGROUPS_ROUNDS_MAX];
    signed char home[SUBGROUPS_ROUNDS_MAX][SUBGROUPS_TIES_MAX], away[SUBGROUPS_ROUNDS_MAX][SUBGROUPS_TIES_MAX];
} SubgroupsPlan;

/* Phase 1 of n clubs whose subgroup (0 or 1) is sub[i]: each subgroup a round robin of `meetings` (the second half
 * the first with home and away swapped), all subgroups on the same match days. Returns the rounds, 0 on a bad input. */
int season_subgroups_plan1(int n, const int *sub, int meetings, SubgroupsPlan *p);

/* Phase 2: section[i] (0-based, -1 none) and sub[i] of each club. In a section of a clubs of subgroup 0 and b of
 * subgroup 1, every club meets each club of the other subgroup `meetings` times: max(a, b) rounds a meeting (a club
 * of the smaller side rests in some), the second meeting with home and away swapped. All sections on the same days.
 * Returns the rounds, 0 on a bad input. */
int season_subgroups_plan2(int n, const int *sub, const int *section, int meetings, SubgroupsPlan *p);

/* The matches of club i in a plan. */
int season_subgroups_matches(const SubgroupsPlan *p, int i);

/* The match days of the two phases among the `dates` dates of a season's template: phase 2 on the last r2 dates,
 * phase 1 on r1 dates spread over the dates before them (day1[k] for round k). 0 when they do not fit. */
int season_subgroups_days(int dates, int r1, int r2, int *day1, int *day2);

/* ---- Game part (season_subgroups.c) ---- */

/* The wrap of League::create_fixtures 0x6835c0 (season_uefa_league.c), when +0xea holds no list: the fixed list of
 * phase 1 for a group of a subgroups season (byes are entries with one club twice), else 0. */
uint32_t season_subgroups_fixtures(uint32_t league);
void season_subgroups_fixtures_end(void);
/* FIXTURE_MANAGER::add_fixture 0x5aa680 (fixture_season_end.c): 1 for a bye of the list being played. */
int season_subgroups_drop_fixture(uint32_t fixture);
/* After League::update_for_date 0x6847c0 (season_split.c): phase 2 once every club of a group has played phase 1. */
void season_subgroups_update(uint32_t league);
/* League::check_complete 0x689ad0 (rt_league_played_target, season_split.c): 0 when every club of a subgroups
 * group played its own matches, original while it has not, or original for any other league. */
uint32_t season_subgroups_played_target(uint32_t obj, uint32_t original);
/* The table order (+0xa3) and the comparators' global (rt_split_sort_order): 1 when obj is a subgroups group. */
int season_subgroups_sort_order(uint32_t obj);
/* After League::load 0x687b10 (season_load.c): the table order of the league and of its group stages. */
void season_subgroups_loaded(uint32_t league);
/* A load or a new game (season_change_reset): the caches. */
void season_subgroups_reset(void);

/* A builder of League_Stage groups (season_divisions.c, 0x857210) names their league while it runs (0 after): at a new
 * game the competition table is not filled yet. */
void season_subgroups_owner_hint(uint32_t league);
/* 1 when `group` plays a subgroups season whose phase 1 this file made (not a save of an earlier build). */
int season_subgroups_live(uint32_t group);

/* 1 in a season game with play-offs on and RECOMP_SUBGROUPS not off (tests). */
int season_subgroups_on(void);

/* For the nation's code: 1 when `group` (a league object or a League_Stage of a tier) plays a subgroups season and
 * its phase 2 is made; then section[i] of each table row i (the table's current order). */
int season_subgroups_sections(uint32_t group, int *section, int max);
/* The section (0-based) of a club in its group, or -1. */
int season_subgroups_section_of(uint32_t group, uint32_t club);

#endif

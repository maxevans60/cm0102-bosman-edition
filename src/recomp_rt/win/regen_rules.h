/* The regen rule options without game memory (regen_rules_rule.c). */
#ifndef RECOMP_REGEN_RULES_H
#define RECOMP_REGEN_RULES_H

#include <stdint.h>

typedef int (*RegenRandom)(int n);     /* 0 to n - 1 */

/* Positioning (player +0x39) of a new player with these positions (player +0xf to +0x12), from the spread of the
 * 2001 data. Two draws. */
int regen_positioning(int gk, int sweeper, int defender, int anchor, RegenRandom random);

/* The group of that spread: 0 keepers (+0xf 15 or more), 1 sweepers, defenders and anchors (15 or more), 2 the others. */
int regen_positioning_group(int gk, int sweeper, int defender, int anchor);

/* RULE_REGEN_FRESH_SKILLS. */
typedef struct { int8_t anticipation, decisions, reflexes, handling; int keeper; } FreshSkills;
FreshSkills regen_fresh_skills(int gk, int age, int keepers_apart, RegenRandom random);
/* The group of that spread: 0 outfield 18 or less, 1 outfield 19 to 23, 2 outfield 24 or more, 3 keepers. */
int regen_fresh_group(int gk, int age);

/* Long game repair (RULE_LONG_GAME_REPAIR, issue 115). */
#define REPAIR_REFERENCE 11
extern const uint8_t repair_reference[REPAIR_REFERENCE];
int positioning_reference(const int8_t *values);
/* d (Positioning - reference) for the player of this rank in d (0 the lowest) among count players of his group, at
 * the same place in the spread of d of a new game. */
int positioning_repair_value(int group, int rank, int count);
/* The players of one group: sorts them by d, then by row, and gives each value = ref + the d of his place, in
 * -125..125. */
typedef struct { int16_t d, ref; int32_t row; int8_t value; } RepairRow;
void positioning_repair_rows(int group, RepairRow *rows, int count);

/* 1 when a nation of this reputation (nation +0x8e) is a strong one. */
int regen_strong(int reputation);

/* Retirements. */
int regen_keeps_playing(int retirements, int player, int kind, int age, int goalkeeper);

/* RULE_ANY_AGE: 1 when a retirement of age stays out, a player of 46 to 60 or other staff of 76 to 90. */
int regen_any_age_stays(int player, int kind, int age);

/* More regens at a new game: the count of made-up players. original is the original's count, level 1 to 3 (1.3, 1.5,
 * 1.9 times) or 0. rows, players and preferences are the rows of the loaded tables, kept the rows of each that stay.
 * */
int regen_new_game_count(int level, int original, int rows, int rows_kept, int players, int players_kept,
                         int preferences, int preferences_kept);

#define REGEN_TALENT 120            /* the potential from which an older regen goes to a strong nation */

/* The yearly renewal of old referees (issue 318). */
void officials_renew_day(void);

#endif

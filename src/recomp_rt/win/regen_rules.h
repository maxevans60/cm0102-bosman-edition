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

/* RULE_REGEN_FRESH_SKILLS (issue 115): the stored Anticipation (+0x1e) and Decisions (+0x24) of a new player of this
 * age, and for a keeper (+0xf 15 or more) also Reflexes (+0x3a) and Handling (+0x2a, the negative of Reflexes), from
 * the spread of the 2001 data. Two draws a value: Anticipation, Decisions, then Reflexes of a keeper, then his
 * Handling when keepers_apart (RULE_KEEPERS on), else Handling is the negative of Reflexes. */
typedef struct { int8_t anticipation, decisions, reflexes, handling; int keeper; } FreshSkills;
FreshSkills regen_fresh_skills(int gk, int age, int keepers_apart, RegenRandom random);
/* The group of that spread: 0 outfield 18 or less, 1 outfield 19 to 23, 2 outfield 24 or more, 3 keepers. */
int regen_fresh_group(int gk, int age);

/* Long game repair (RULE_LONG_GAME_REPAIR, issue 115). The reference of a player: the mean (toward zero) of the 11
 * CA-relative attributes at the player offsets of repair_reference (Crossing, Dribbling, Finishing, Heading, Long
 * Shots, Marking, Off The Ball, Passing, Penalties, Tackling, Vision). */
#define REPAIR_REFERENCE 11
extern const uint8_t repair_reference[REPAIR_REFERENCE];
int positioning_reference(const int8_t *values);
/* d (Positioning - reference) for the player of this rank in d (0 the lowest) among count players of his group, at the
 * same place in the spread of d of a new game. No random numbers. */
int positioning_repair_value(int group, int rank, int count);
/* The players of one group: sorts them by d, then by row, and gives each value = ref + the d of his place, in
 * -125..125. */
typedef struct { int16_t d, ref; int32_t row; int8_t value; } RepairRow;
void positioning_repair_rows(int group, RepairRow *rows, int count);

/* 1 when a nation of this reputation (nation +0x8e) is a strong one. */
int regen_strong(int reputation);

/* Retirements (retirements, RULE_RETIREMENTS: 1 fewer, 2 none): 1 when a new entry of the retirement list stays out.
 * kind is entry +0x18: 1 and 2 of age or ability, 0x10 of a year without a club, 8 of an injury, 0x20 of the database
 * or of staff who do not play. player is 1 for staff with player data. */
int regen_keeps_playing(int retirements, int player, int kind, int age, int goalkeeper);

/* RULE_ANY_AGE: 1 when a retirement of age stays out, a player of 46 to 60 or other staff of 76 to 90. */
int regen_any_age_stays(int player, int kind, int age);

/* More regens at a new game: the count of made-up players. original is the original's count, level 1 to 3 (1.3, 1.5,
 * 1.9 times) or 0. rows, players and preferences are the rows of the loaded tables, kept the rows of each that stay. */
int regen_new_game_count(int level, int original, int rows, int rows_kept, int players, int players_kept,
                         int preferences, int preferences_kept);

#define REGEN_TALENT 120            /* the potential from which an older regen goes to a strong nation */

/* The yearly renewal of old referees (issue 318). */
void officials_renew_day(void);

#endif

/* The regen rule options without game memory (regen_rules_rule.c). */
#ifndef RECOMP_REGEN_RULES_H
#define RECOMP_REGEN_RULES_H

#include <stdint.h>

typedef int (*RegenRandom)(int n);     /* 0 to n - 1 */

/* Positioning (player +0x39) of a new player with these positions (player +0xf to +0x12), from the spread of the
 * 2001 data. Two draws. */
int regen_positioning(int gk, int sweeper, int defender, int anchor, RegenRandom random);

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

#endif

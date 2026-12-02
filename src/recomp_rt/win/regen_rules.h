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

#endif

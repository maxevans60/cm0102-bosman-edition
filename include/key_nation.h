#ifndef KEY_NATION_H
#define KEY_NATION_H

#include "database.h"

/* The league table of key_nation.cpp: the 35 competitions that a new game can run, with their order on "Select
 * League(s)" and the text of the extra division. */

#define LEAGUE_COUNT 35

/*
 * One entry, 0x48 bytes in the original (0xb63d60). The port keeps the
 * fields that "Select League(s)" and the sort read, and +0x17.
 */
typedef struct {
    nation_t *nation;        /* +0x00 NULL for entries 0..7 */
    continent_t *continent;  /* +0x04 set for entries 3..7 */
    u32 setup;               /* +0x08 address of the function of the original that sets the league up (inference). */
    s32 two_years;           /* +0x17 1 when a season spans two years
                                (inference from "Select Start Season") */
} league_t;

extern league_t g_leagues[LEAGUE_COUNT];

/* FUN_00667150 for the fields above. */
bool league_table_build(void);

/* FUN_0066a0c0. */
const u8 *league_order(s32 by_second_name);

/* FUN_00669f50. */
s32 league_extra_division(const nation_t *n, char *buf, s32 size);

#endif

#ifndef FULLPLAY_H
#define FULLPLAY_H

#include <stdint.h>

/* RECOMP_FULL_PLAY (fullplay.c): 1 when the season jump keeps the match engine. */
int fullplay_on(void);
/* The answer of match_day_can_quick_simulate 0x6b66a0 for the fixture, counted (and, by level, changed). */
uint32_t fullplay_quick(uint32_t fixture, uint32_t quick);

#endif

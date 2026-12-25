/* A Copa Libertadores winner from outside CONMEBOL (item 219): season_liber_guest.c. */
#ifndef SEASON_LIBER_GUEST_H
#define SEASON_LIBER_GUEST_H

#include <stdint.h>

/* 1 when the rule acts: season code on and changing rules on. */
int season_liber_rule_on(void);

/* 1 when `club` is a club of a nation outside CONMEBOL (a guest, as the Mexican clubs of 2000 to 2016), with the rule
 * on. */
int season_liber_guest(uint32_t club);

/* 1 when `club` is a club of a CONMEBOL nation. */
int season_liber_conmebol(uint32_t club);

/* The club at `place`. */
uint32_t season_liber_latest(uint32_t rec, int place);

/* The log line of each time the rule acts: `cup` of `year` gets `club` in place of the guest winner `guest`. */
void season_liber_guest_log(const char *cup, int year, uint32_t guest, uint32_t club);

#endif

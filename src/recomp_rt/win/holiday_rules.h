/* The holiday rule options (holiday_rules.c, holiday_next.c). */
#ifndef HOLIDAY_RULES_H
#define HOLIDAY_RULES_H
#include <stdint.h>

int holiday_keep_squad(uint32_t club);                       /* 1: the option is on and the club's manager is on holiday */
int holiday_keep_after_match(uint32_t ret, uint32_t club);   /* 1: hold back the toggle at 0x4cb02b */
int holiday_player_listed(uint32_t player);
int holiday_sell_listed_only(void);
int holiday_loan_listed(uint32_t club);                      /* 1: the option is on and the club's manager is on holiday */
void holiday_national_pick(uint32_t nation, int slot);
void holiday_box_text_before(void);                          /* greys a setting line of "Go on holiday ?" */
void holiday_end(uint32_t manager);                          /* ends the holiday as Return from holiday does */

#endif

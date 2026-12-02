/* Season ticket money in the first season (ticket_money.c): the rule, without game memory. */
#ifndef TICKET_MONEY_H
#define TICKET_MONEY_H

#include <stdint.h>

/* 1 when a weekly sale books its season ticket money. past_first: the flag of 0x59b4c0. holders: the season ticket
 * holders before the sale. this_year and last_year: the Season Tickets slots of the finance record. */
int ticket_money_books(int past_first, int32_t holders, int32_t this_year, int32_t last_year);

#endif

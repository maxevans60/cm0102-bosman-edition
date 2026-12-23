/* Routine international news of a human manager's players (intl_news.c). */
#ifndef RECOMP_INTL_NEWS_H
#define RECOMP_INTL_NEWS_H

#include <stdint.h>

void intl_news_goal(uint32_t staff);                        /* this staff record scored for his nation today */
int intl_news_hidden(uint32_t item, uint32_t club);         /* 1: hide_international_news keeps the item back */

#endif

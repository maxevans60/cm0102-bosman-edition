/* Squad registration rules in the game (issue 312, season_squads.c). */
#ifndef RECOMP_SEASON_SQUADS_H
#define RECOMP_SEASON_SQUADS_H

#include <stdint.h>

void season_squads_reset(void);      /* the game ends, or a load or a new game begins */
void season_squads_day(void);        /* the end of a day: the registration points */

/* The squad lists in the save (part bosman_squads.dat). */
int season_squads_needed(void);
int season_squads_write(const char *host);          /* 0 on success */
int season_squads_read(const char *host);           /* 1 read, 0 no part, -1 damaged */

/* The news item of a list: 1 when the item is one; the text is then written. */
int season_squads_is_news(uint32_t item);
void season_squads_news(uint32_t item, uint32_t text, int full);
/* NewsItem::get_action_button for an item with the "Respond" button: 1 when the label and handler are written. */
int season_squads_button(uint32_t item, uint32_t manager, uint32_t label, uint32_t handler);

#endif

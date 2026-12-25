/* The marks of the player search (0.8.0 slice 30, issue 220), without game memory, so that tests/extras can test
 * them (search_marks.c). */
#ifndef RECOMP_SEARCH_MARK_H
#define RECOMP_SEARCH_MARK_H

#include <stdint.h>

#define SEARCH_GOOD 15               /* a rating of 15 to 20: brighter */
#define SEARCH_WEAK 8                /* a rating of 1 to 8: greyer */
#define SEARCH_BRIGHT 0xFFFFu        /* white, RGB565 */
#define SEARCH_GREY 0x9CD3u          /* (152, 152, 152): between the pale grey of a name (224) and the grey of text
                                      * that the original greys out (128). */

/* The text colour of a name: normal is the original's colour of a name, rating 1 to 20 or 0 for none. */
static inline uint32_t search_mark_colour(uint32_t normal, int rating)
{
    if (rating >= SEARCH_GOOD) return SEARCH_BRIGHT;
    if (rating >= 1 && rating <= SEARCH_WEAK) return SEARCH_GREY;
    return normal;
}

#endif

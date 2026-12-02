/* Load every player (load_all.c). */
#ifndef LOAD_ALL_H
#define LOAD_ALL_H

#include <stdint.h>

#define LOAD_ALL_ROWS 16384u     /* room for the virtual players: 2 % of 819,200 staff, and the largest database has 185,164 */
#define LOAD_ALL_SPARE 1325u     /* the spare rows that the trim leaves at the end of the staff table (0x525f9b) */

uint32_t load_all_reserve_extra(void);    /* the blank staff rows that the load makes more */

#endif

/* The button Restore Last Saved Game on Setup Game (0.8.0 slice 19, issue 77): save_last.c. */
#ifndef RECOMP_SAVE_LAST_H
#define RECOMP_SAVE_LAST_H

#include <stdint.h>

#define SAVE_LAST_ID 0x7d50     /* the action id of the item; the original uses no such id */

/* Fills the menu item of the button (0xd4 bytes in game memory): its text, and the id SAVE_LAST_ID, or the grey
 * text and id 0 when the save folder holds no saved game that can be loaded (as Network Play is greyed). */
void save_last_item(uint32_t item);

/* The click, inside the wrap of the Setup Game input 0x81bd70. It queues the newest save as the original queues the
 * choice of the Restore Saved Game list, and runs the original input as for the screen's return from that list.
 * Returns 1 when it did, 0 when no save can be loaded (nothing happens). */
int save_last_click(void);

#endif

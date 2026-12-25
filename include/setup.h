#ifndef SETUP_H
#define SETUP_H

#include "cm_types.h"

/*
 * The start screen "Setup Game" of Setup.cpp: its menu, the side bar and the
 * Back and Next bar.
 */

/* The push of FUN_0081b890: the start screen on g_screen_stack, with no leave or exit function and no flag. */
void setup_push_start_screen(void);

/* FUN_00839570. Formats "Championship Manager 2001/02" into g_title_buffer. */
const char *setup_title(void);

/* FUN_0081bab0. */
void setup_build(void);

/* FUN_0081bd70 for a plain start. "Start New Game" (id 1) runs setup_start_new_game and returns SCREEN_REBUILD, or
 * SCREEN_QUIT when the database does not load, where the original ends the program. */
s32 setup_input(s32 clicked);

/* The two options of "Select League(s)". Both are 1 in the file. */
extern u8 g_real_players;        /* DAT_009b5981, "Use Real Players" */
extern u8 g_attribute_masking;   /* DAT_009cc270, "Attribute Masking" */

/* FUN_0081ce00, "Start New Game". */
bool setup_start_new_game(void);

/* Build 0x81d010 of "Select League. */
void select_leagues_build(void);

/* Input 0x81dc30 for a new game. */
s32 select_leagues_input(s32 clicked);

struct nation;

/* The league choice of a new game. */
extern s32 g_leagues_to_load;              /* DAT_00ae2d00 */
extern s32 g_selected_nations;             /* DAT_00ae2d04 */
extern struct nation *g_first_selected;    /* DAT_00ae2d08 */

/* FUN_00827d50. */
bool setup_default_leagues(void);

#endif

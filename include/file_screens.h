#ifndef FILE_SCREENS_H
#define FILE_SCREENS_H

#include "cm_types.h"

/* The "Please Confirm" screen of file_screens.cpp: a question with "No" and "Yes", or "Ok" alone. */

extern s32 g_dialog_code;   /* DAT_00dd6be0, says which question it was */
extern s32 g_dialog_button; /* DAT_00dd6be4, 1 = No, 2 = Yes, 3 = Ok */

/* FUN_00591840. */
void confirm_push(const char *title, const char *heading, const char *text,
                  s32 buttons, u16 text_colour, u16 colour, s32 code);

/* FUN_00591b70. */
void confirm_build(void);

/* FUN_00591dc0. */
s32 confirm_input(s32 clicked);

#endif

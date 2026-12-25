#ifndef PROGRESS_BOX_H
#define PROGRESS_BOX_H

#include "screen_stack.h"

/* The progress and message box of the original. */

/* FUN_005e76f0. */
s32 gui_progress_box(const char *text, s32 step, s32 total);

/* FUN_00802f80, the part that a game with one local player runs: opcode 7 applied to the screen manager of the
 * record. */
void screen_stack_progress(screen_stack_t *st, const char *text, s32 step,
                           s32 total, s16 channel);

#endif

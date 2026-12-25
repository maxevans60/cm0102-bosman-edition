#ifndef SCRMAN_INPUT_H
#define SCRMAN_INPUT_H

#include "scrman.h"

/*
 * The mouse state of the original. Its window procedure sets these from the
 * Windows messages. The port sets them from SDL events.
 */
extern s32 g_mouse_x;          /* DAT_00b67a20 */
extern s32 g_mouse_y;          /* DAT_00b67a14 */
extern s32 g_left_held;        /* DAT_00b67a34 */
extern s32 g_right_held;       /* DAT_00b67a38 */
extern s32 g_left_clicked;     /* DAT_00b67a0c, set when the button goes down */
extern s32 g_right_clicked;    /* DAT_00b67a1c */
extern s32 g_key_code;         /* DAT_00b67a04, the Windows key code of the last key */
extern u8 g_key_char;          /* DAT_00b67a24, the last character typed */
extern s32 g_cursor_kind;      /* DAT_009c36e8, 2 = over a button */

/*
 * DAT_00b67a3c. The frames that a click of the keys or the wheel lasts. While
 * it is not 0, the window procedure ignores the mouse.
 */
extern s32 g_click_frames;

/* FUN_00560490, the hit test of mode 0. */
s16 scrman_hit_test(scrman_t *sm);

/* FUN_005617c0. */
bool scrman_text_entry(scrman_t *sm, s16 index);

/* FUN_00561050, the thumb drag of mode 2. */
s16 scrman_scrollbar_drag(scrman_t *sm);

/* FUN_0055f620. */
s16 scrman_poll(scrman_t *sm);

/* FUN_00803390, which only calls FUN_005621f0. */
void scrman_scroll_key(s32 mode, s32 frames);

/*
 * The start of the message pump FUN_0068d520: counts g_click_frames down and
 * lets the button go when it reaches 0.
 */
void scrman_count_click_frame(void);

#endif

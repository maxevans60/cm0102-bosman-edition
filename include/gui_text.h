#ifndef GUI_TEXT_H
#define GUI_TEXT_H

#include "cm_types.h"

/* Text flags. Without a flag the text is centred both ways. */
#define GUI_TEXT_LEFT     0x00000001
#define GUI_TEXT_TOP      0x00000002
#define GUI_TEXT_EMBOSS   0x00000020 /* two shades of the pixel in the box centre */
#define GUI_TEXT_RIGHT    0x00000040
#define GUI_TEXT_PASSWORD 0x00000080 /* a star for each character */
#define GUI_TEXT_WRAP     0x00000100 /* a line that is too wide goes on below */

/* FUN_005e6d80. */
void gui_text(s32 x1, s32 y1, s32 x2, s32 y2, u32 flags, s16 font, u16 colour,
              const char *text, s32 cursor);

#endif

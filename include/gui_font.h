#ifndef GUI_FONT_H
#define GUI_FONT_H

#include "cm_types.h"

/* The bitmap fonts of the original, from the functions at 0x5e4a60 and 0x5e4ba0. */

#define GUI_FONT_COUNT      8
#define GUI_FONT_FIRST_CHAR 0x20
#define GUI_FONT_CHARS      256

typedef struct {
    s32 width;      /* 0x00 */
    s32 row_bytes;  /* 0x04, bytes in one pixel row, 0 for a glyph with no rows */
    s32 left;       /* 0x08, taken off the gap before the glyph */
    s32 right;      /* 0x0c, taken off the gap after the glyph */
    u8 *rows;       /* 0x10, two pixels per byte, high half first */
} gui_glyph_t;

typedef struct {
    s32 height;                          /* 0x00 */
    gui_glyph_t glyphs[GUI_FONT_CHARS];  /* 0x04 */
} gui_font_t;

/* DAT_00ae1dac. */
extern gui_font_t g_fonts[GUI_FONT_COUNT];

/* FUN_005e4ba0. */
bool gui_font_load(s32 font, const char *path);

/* The bitmap font part of FUN_005e4a60: loads the seven files of the original. */
bool gui_fonts_load(const char *data_dir);

/* Text rules of the original, for both functions below. "#xxxx#" with four hex digits stands for the character with
 * that code. "|" counts as a space. */

/* FUN_005e5ad0. Width of the text in pixels. */
s32 gui_line_width(s16 font, const char *text);

/* FUN_005e5160. */
void gui_draw_line(s32 x, s32 y, s16 font, u16 colour, const char *text,
                   s32 cursor);

#endif

/* A small pixel font of the runtime for the version mark (issue 252, version_mark.c).
 *
 * The glyphs are our own: 7 pixels high, most 5 wide, one pixel apart. The font holds only what a version
 * line needs: "Bosman", the digits, the point, the hyphen and the letters of "dev". Another character
 * draws as a space. Each pixel is one colour, with no blend, so the picture gets no new colour (the fade
 * 0x5e30e0 makes a brightness table for each colour it meets on the screen, database.c). */
#ifndef RECOMP_VERSION_FONT_H
#define RECOMP_VERSION_FONT_H

#include "draw.h"

#define VERSION_FONT_H 7            /* the height of a glyph at scale 1, pixels */

/* The width of text at scale (1 or more), pixels. */
int version_font_width(const char *text, int scale);

/* Draws text with its top left corner at (x, y), each font pixel a square of scale pixels, in colour.
 * Clips to the target. Returns the number of pixels set. */
int version_font_draw(const DrawTarget *t, int x, int y, int scale, const char *text, uint16_t colour);

#endif

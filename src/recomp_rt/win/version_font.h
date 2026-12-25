/* A small pixel font of the runtime for the version mark (issue 252, version_mark.c). */
#ifndef RECOMP_VERSION_FONT_H
#define RECOMP_VERSION_FONT_H

#include "draw.h"

#define VERSION_FONT_H 7            /* the height of a glyph at scale 1, pixels */

/* The width of text at scale (1 or more), pixels. */
int version_font_width(const char *text, int scale);

/* Draws text with its top left corner at (x, y), each font pixel a square of scale pixels, in colour. */
int version_font_draw(const DrawTarget *t, int x, int y, int scale, const char *text, uint16_t colour);

#endif

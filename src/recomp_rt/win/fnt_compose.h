/* Letters of code page 1252 that the Traditional fonts (.fnt) do not have, made from letters that they have. */
#ifndef RECOMP_FNT_COMPOSE_H
#define RECOMP_FNT_COMPOSE_H

#include <stdint.h>

#define FNT_WIDTH_MAX 64        /* the widest glyph of the seven fonts is under 40 */
#define FNT_HEIGHT_MAX 64       /* the highest font has 45 rows */

/* A glyph as the fonts hold it: height rows of (w + 1) / 2 bytes, 4 bits a pixel, the left pixel high. */
typedef struct { int w; const uint8_t *px; } FntGlyph;

/* 1 for a hollow rectangle, the picture that the fonts give a character that they do not have. Its size is not
 * the same from one character to the next. */
int fnt_is_box(FntGlyph g, int height);

/* base with the mark of marked above it, such as z with the caron of s with caron: plain is marked without its
 * mark. out has room for (FNT_WIDTH_MAX + 1) / 2 * height bytes. Returns the width of out, or 0 for no result. */
int fnt_mark(uint8_t *out, FntGlyph base, FntGlyph marked, FntGlyph plain, int height);

/* left and right as one letter, such as o and e as the ligature oe: right starts on the last stem of left. */
int fnt_join(uint8_t *out, FntGlyph left, FntGlyph right, int height);

#endif

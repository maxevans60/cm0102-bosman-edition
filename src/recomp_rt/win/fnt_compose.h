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

/* The marks of the Turkish letters, which no byte of code page 1252 has. Each makes out as above. */

/* base with one dot above it: the left dot of dotted (I with diaeresis), whose letter without dots is plain. */
int fnt_dot(uint8_t *out, FntGlyph base, FntGlyph dotted, FntGlyph plain, int height);

/* g from the top of the small letter x down: the dotless i from i. */
int fnt_dotless(uint8_t *out, FntGlyph g, FntGlyph x, int height);

/* base with a breve: the lower half of the ring of ringed (a with ring) over plain, at the height of the mark of
 * accented (o with circumflex) over unaccented. */
int fnt_breve(uint8_t *out, FntGlyph base, FntGlyph ringed, FntGlyph plain, FntGlyph accented, FntGlyph unaccented,
              int height);

/* base with the cedilla of marked below it (C with cedilla), whose letter without it is plain. */
int fnt_cedilla(uint8_t *out, FntGlyph base, FntGlyph marked, FntGlyph plain, int height);

/* left and right as one letter, such as o and e as the ligature oe: right starts on the last stem of left. */
int fnt_join(uint8_t *out, FntGlyph left, FntGlyph right, int height);

#endif

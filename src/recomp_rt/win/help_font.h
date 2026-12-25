/* A small pixel font of the runtime for the option description line of the Options box (option_help.c). */
#ifndef RECOMP_HELP_FONT_H
#define RECOMP_HELP_FONT_H

#define HELP_FONT_H 8               /* the height of a glyph, pixels */
#define HELP_FONT_LINE 10           /* from the top of one line to the top of the next, pixels */

/* The width of n characters of text (n < 0: all of it), pixels, with one pixel between characters. */
int help_font_width(const char *text, int n);

/* Draws n characters of text (n < 0: all of it) with its top left corner at (x, y). Calls pixel for each pixel
 * that the text sets. */
void help_font_draw(int x, int y, const char *text, int n, void (*pixel)(void *ctx, int x, int y), void *ctx);

/* Splits text into lines of at most width pixels, at spaces. starts[i] and lengths[i] get line i, without the space
 * at its end. */
int help_font_wrap(const char *text, int width, int max, int *starts, int *lengths);

/* 1 when every character of text is in the font. */
int help_font_has_all(const char *text);

#endif

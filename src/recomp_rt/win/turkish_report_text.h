/* The pure parts of "Report a bad line" (turkish_report.c): which of our Turkish texts are on a screen, which
 * drawn texts hold a folder path, and a PNG file. No game memory. Texts are game bytes (turkish_text.h). */
#ifndef RECOMP_TURKISH_REPORT_TEXT_H
#define RECOMP_TURKISH_REPORT_TEXT_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* A text for the search: capitals and Turkish letters to plain small letters, each run of spaces and line ends
 * to one space. */
void tr_report_fold(const char *in, char *out, size_t room);

/* The number of letters of a template that a screen holds, 0 when the screen does not show it. The template is a
 * line of data/turkish: its fields ("[1]", "%s"), tags ("<p1>") and markers ("{dat}") stand for any short text.
 * screen is folded (tr_report_fold). The fixed parts must follow one another in order, close together. A
 * template with fewer than 4 fixed bytes never counts. */
int tr_report_shows(const char *template_text, const char *screen);

/* 1 when a drawn text holds a folder of this computer: one of folders (UTF-8, as the system gives them), the
 * start of a Windows path ("C:"), any backslash, "/Users/", "/home/" or a shortened path ("..." and a slash). */
int tr_report_has_path(const char *text, const char *const *folders, size_t count);

/* A 24-bit PNG of width x height pixels, rows of pitch bytes, red first. 0 on success. The pixels are stored as
 * they are, without compression. */
int tr_report_png(FILE *f, const uint8_t *rgb, int width, int height, int pitch);

#endif

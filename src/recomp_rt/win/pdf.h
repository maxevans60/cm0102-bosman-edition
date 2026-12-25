/* A small PDF writer for printouts (#33). */
#ifndef RECOMP_PDF_H
#define RECOMP_PDF_H

#include <stddef.h>

/* Builds a PDF from text (len bytes). */
char *pdf_build(const char *text, size_t len, int lines_per_page, size_t *out_len);

/* The file name of a printout: "<kind> - <club> <yyyy>-<mm>-<dd>.pdf". */
int pdf_file_name(char *out, size_t room, const char *kind, const char *club, int year, int month, int day);

#endif

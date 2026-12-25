#ifndef LANGLIB_H
#define LANGLIB_H

#include "cm_types.h"
#include <stddef.h>

/* Text of the original, from Langlib.cpp. */

/* DAT_009eb2dc, the language index. */
extern s32 g_language_index;

/* Scratch buffers that many screens of the original format their text into. */
extern char g_text_buffer[0x834];   /* DAT_00de1f64 */
extern char g_title_buffer[0x70];   /* DAT_00dd70a8 */

/* FUN_0090d130. The version that the side bar shows. */
const char *langlib_version(void);

/* FUN_0066f4e0, the plain path. */
char *text_format(char *dst, size_t size, const char *format, ...)
    __attribute__((format(printf, 3, 4)));

#endif

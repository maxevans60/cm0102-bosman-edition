#ifndef UTILS_H
#define UTILS_H

#include "cm_types.h"

/* The Pictures folder of the original. The app sets it. */
extern const char *g_pictures_dir;

/* FUN_0090bde0. */
const char *utils_path(const char *folder, const char *name);

/* FUN_0090c1d0. */
s32 utils_name_compare(const char *a, const char *b, s32 keep_case, u32 max_len);

#endif

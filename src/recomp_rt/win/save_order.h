/* The order of saved games on the front screen (0.8.0 slice 19, issues 77 and 78), as pure functions that
 * tests/savename can run on their own.
 *
 * The load list of the original (the file dialog build 0x58f7c0) shows the files in the order of its directory
 * search (file_find_first 0x4c0aa0, which calls FindFirstFileA). The runtime puts the find of a *.sav mask in
 * this order: the newest save first. The button Restore Last Saved Game takes the first save of the same find
 * that can be loaded: not temp_save_file.sav, which the game writes first and renames, and not a folder. */
#ifndef RECOMP_SAVE_ORDER_H
#define RECOMP_SAVE_ORDER_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <strings.h>

typedef struct {
    const char *name;           /* the file name, UTF-8 */
    int64_t mtime, mtime_ns;    /* seconds and 0 to 999999999 */
} SaveEntry;

/* Newer first. Two saves of the same time go by name without regard to case, then by the bytes of the name, so
 * that the order does not depend on the order of the folder. */
static inline int save_order_cmp(const SaveEntry *a, const SaveEntry *b)
{
    if (a->mtime != b->mtime) return a->mtime > b->mtime ? -1 : 1;
    if (a->mtime_ns != b->mtime_ns) return a->mtime_ns > b->mtime_ns ? -1 : 1;
    int c = strcasecmp(a->name, b->name);
    return c ? c : strcmp(a->name, b->name);
}

/* 1 when the name ends in .sav (any case). */
static inline int save_has_ending(const char *name)
{
    size_t n = strlen(name);
    return n >= 4 && !strcasecmp(name + n - 4, ".sav");
}

/* 1 when the button may load the file of this name: a .sav that is not the game's temporary file, and a name that
 * with the folder fits the path buffer of the file dialog (0x104 bytes with the end, 0x58f556). */
static inline int save_loadable_name(const char *folder, const char *name)
{
    if (!save_has_ending(name) || !strcasecmp(name, "temp_save_file.sav")) return 0;
    return strlen(folder) + strlen(name) < 0x104;
}

#endif

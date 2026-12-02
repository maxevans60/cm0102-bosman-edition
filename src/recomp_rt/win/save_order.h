/* The order of saved games on the front screen (0.8.0 slice 19, issues 77 and 78), as pure functions that
 * tests/savename can run on their own.
 *
 * The load list of the original (the file dialog build 0x58f7c0) shows the files in the order of its directory
 * search (file_find_first 0x4c0aa0, which calls FindFirstFileA). The runtime puts the find of a *.sav mask in
 * this order: the newest save first. The button Restore Last Saved Game takes the first save of the same find
 * that the list would accept and that the load would not refuse: a .sav with the archive header, not
 * temp_save_file.sav (which the game writes first and renames), not a folder. */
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

/* 1 when the button may load the file of this name: a .sav that is not the game's temporary file. */
static inline int save_loadable_name(const char *name)
{
    return save_has_ending(name) && strcasecmp(name, "temp_save_file.sav");
}

/* The path of a name in a folder, as _makepath 0x945b13 joins them (0x59087e): one backslash between them, none
 * when the folder is empty or ends in a backslash or slash. 1 when the result is shorter than max bytes (the path
 * string of the file dialog has 0x104 with the end) and fits room. */
static inline int save_join(char *out, size_t room, size_t max, const char *folder, const char *name)
{
    size_t fl = strlen(folder), nl = strlen(name);
    int sep = fl && folder[fl - 1] != '\\' && folder[fl - 1] != '/';
    size_t total = fl + (size_t)sep + nl;
    if (total >= max || total >= room) return 0;
    memcpy(out, folder, fl);
    if (sep) out[fl] = '\\';
    memcpy(out + fl + sep, name, nl + 1);
    return 1;
}

#define SAVE_ARCHIVE_ID 0x16
/* The test of the list (check_saved_game_file 0x838e10, 0x9331c0 zget_archive_id): the file starts with 12 bytes,
 * the first dword is 1 to 4 (1 and 2 are read as 3 and 4) and the second is the archive id of a saved game, 0x16.
 * A file with fewer than 12 bytes, a zero-byte file and a file of another kind fail. got is the bytes read. */
static inline int save_header_ok(const unsigned char *h, size_t got)
{
    if (got < 12) return 0;
    uint32_t form = (uint32_t)h[0] | (uint32_t)h[1] << 8 | (uint32_t)h[2] << 16 | (uint32_t)h[3] << 24;
    uint32_t id = (uint32_t)h[4] | (uint32_t)h[5] << 8 | (uint32_t)h[6] << 16 | (uint32_t)h[7] << 24;
    return form >= 1 && form <= 4 && id == SAVE_ARCHIVE_ID;
}

#endif

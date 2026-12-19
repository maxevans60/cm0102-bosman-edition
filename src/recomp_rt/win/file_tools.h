/* File work of the two buttons of the options box (issues 315 and 316): a zip for "Report a problem" and the
 * copy of "Import old files". Host files only, no game state. */
#ifndef RECOMP_FILE_TOOLS_H
#define RECOMP_FILE_TOOLS_H

#include <stddef.h>

/* A zip being written. Entries are deflate (fixed codes) or stored, when that is smaller. */
typedef struct Zip Zip;
Zip *zip_create(const char *path);                                      /* NULL when path cannot be written */
int zip_add(Zip *z, const char *name, const void *data, size_t n);      /* 1 on success */
int zip_close(Zip *z);                                                  /* 1 when the whole zip was written */

/* The bytes of a file, with a 0 after them; free() them. NULL when it cannot be read or is over 512 MB. */
char *file_read_all(const char *path, size_t *n);

/* A copy of a text with "<user>" for each folder part that is the last part of the home folder, in any case and
 * with "/" or "\", and without the value of game_password. free() it. */
char *text_scrub(const char *text, const char *home);

/* The same in a saved game, in place and with no change of length: each folder part of a path that is the last part
 * of the home folder becomes "x" as many times. */
void bytes_scrub(char *b, size_t n, const char *home);

typedef struct {
    int saves, tactics, databases;          /* copied */
    int there;                              /* left out: the same file or database is there already */
    int renamed;                            /* copied under a new name: another file has its name */
    int failed;
    char names[512];                        /* the first names that were copied, one a line */
} Import;

/* Copies the saved games (*.sav), tactic files (*.tct) and database folders below from (four levels) into
 * save_dir, tactics_dir and databases_dir/Databases. A Data folder counts as a database when it differs from
 * own_data, the game's own. Never writes over a file. pump (may be NULL) is called between copies. */
void import_old(const char *from, const char *save_dir, const char *tactics_dir, const char *databases_dir,
                const char *own_data, void (*pump)(void), Import *out);

/* Copies one file into dir under its name, else "name (2)" and so on. 1 copied, 2 copied under a new name,
 * 0 the same bytes are there, -1 failed. */
int file_copy_new(const char *from, const char *dir, const char *name);

#endif
